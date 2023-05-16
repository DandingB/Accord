#include "DerivedPane.h"
#include "Audio/AudioClipManager.h"

DerivedPane::DerivedPane(HWND parent, HINSTANCE hInstance, std::wstring text, UINT width, UINT height, int id)
    : m_Scrollbar(nullptr), m_ListView(nullptr), m_cRef(1)
{
	m_hWnd = CreateWindowExW(NULL, PANE_CLASS, text.c_str(), WS_POPUPWINDOW | WS_CAPTION | WS_THICKFRAME | WS_CLIPCHILDREN, CW_USEDEFAULT, CW_USEDEFAULT, width, height, parent, NULL, hInstance, this);
	m_hMainWnd = parent;
	ID = id;

    if (CoCreateInstance(CLSID_DragDropHelper, NULL, CLSCTX_INPROC, IID_PPV_ARGS(&_pdth)) != S_OK)
        OutputDebugString(L"CoCreateInstance could not create a IDropTargetHelper");

}

DerivedPane::~DerivedPane()
{
    if (_pdth)
    {
        _pdth->Release();
        _pdth = NULL;
    }

	delete m_Scrollbar;
	delete m_ListView;
}

void DerivedPane::OnCreate(HWND hWnd)
{
	m_Scrollbar = new ScrollBar(hWnd, 0, 0, 10, 10);
	m_ListView = new ListView(hWnd, L"Test", 20, 20, 200, 200, m_Scrollbar);

	m_ListView->m_Columns.push_back({ L"Filename", 100 });
	m_ListView->m_Columns.push_back({ L"Samplerate", 150 });
	m_ListView->m_Columns.push_back({ L"Bit depth", 80 });

    m_ListView->m_ItemDragCallback = std::bind(&DerivedPane::AudioClipDrag, this);

    RegisterDragDrop(m_ListView->m_hWnd, this);
}

void DerivedPane::OnSize(RECT rc)
{
	InflateRect(&rc, -1, -1);
	SetWindowPos(m_ListView->m_hWnd, NULL, rc.left, rc.top, rc.right - rc.left - 15, rc.bottom - rc.top, NULL);
	SetWindowPos(m_Scrollbar->m_hWnd, NULL, rc.right - 15, rc.top, 15, rc.bottom - rc.top, NULL);

	m_Scrollbar->nPage = m_ListView->nPage;
}

void DerivedPane::UpdateClipList()
{
	m_ListView->Clear();

	for (AudioClip* clip : AudioClipManager::GetClips())
	{
		// Add audio clip to listview
		Item file;
		file.subitems.push_back(clip->m_Name);
		file.subitems.push_back(L"Test");
		file.subitems.push_back(L"Test");
		m_ListView->AddItem(file);
	}

}

void DerivedPane::AudioClipDrag()
{
    // Create a drop drop helper
    IDragSourceHelper2* pdsh;
    if (CoCreateInstance(CLSID_DragDropHelper, NULL, CLSCTX_INPROC, IID_PPV_ARGS(&pdsh)) != S_OK)
        OutputDebugString(L"CoCreateInstance could not create a IDropSourceHelper");


    // Create data object
    IDataObject* pdtobj;
    HRESULT hr = CDataObject_CreateInstance(IID_PPV_ARGS(&pdtobj), AudioClipManager::GetClips()[m_ListView->selectedItem]);

    // Load drag bitmap
    SHDRAGIMAGE di;
    HBITMAP hbmp = (HBITMAP)LoadImage(NULL, L"resources/wave.bmp", IMAGE_BITMAP, 0, 0, LR_LOADFROMFILE);
    InitializeDragImageFromWindow(m_ListView->m_hWnd, hbmp, &di);

    pdsh->SetFlags(DSH_ALLOWDROPDESCRIPTIONTEXT);
    pdsh->InitializeFromBitmap(&di, pdtobj);

    DWORD dwEffectResult;
    hr = SHDoDragDrop(m_ListView->m_hWnd, pdtobj, NULL, DROPEFFECT_MOVE, &dwEffectResult);

    pdtobj->Release();
    pdsh->Release();
}



// IDropTarget methods
HRESULT STDMETHODCALLTYPE DerivedPane::DragEnter(IDataObject* pDataObj, DWORD grfKeyState, POINTL pt, DWORD* pdwEffect)
{
    // Determine if the data can be dropped
    // and set *pdwEffect to the appropriate value
    //*pdwEffect = DROPEFFECT_COPY;

    // Set the drop helper image
    if (_pdth)
    {
        POINT ptT = { pt.x, pt.y };
        _pdth->DragEnter(m_ListView->m_hWnd, pDataObj, &ptT, *pdwEffect);
    }
    SetInterface(&_pdtobj, pDataObj);

    bool bWrongFormat = true;

    FORMATETC fmtetc = { CF_HDROP, NULL, DVASPECT_CONTENT, -1, TYMED_HGLOBAL };
    STGMEDIUM stgmedium;
    HRESULT res = pDataObj->GetData(&fmtetc, &stgmedium);
    // Retrieve the list of file names being dragged
    if (pDataObj->GetData(&fmtetc, &stgmedium) == S_OK)
    {
        HDROP hDrop = (HDROP)stgmedium.hGlobal;
        UINT count = DragQueryFile(hDrop, 0xFFFFFFFF, NULL, 0);
        for (UINT i = 0; i < count; i++)
        {
            TCHAR szFileName[MAX_PATH];
            DragQueryFile(hDrop, i, szFileName, MAX_PATH);

            std::wstring path(szFileName);

            if (path.substr(path.size() - 4) == L".wav")
                bWrongFormat = false;
        }


        IShellItem* psi;
        HRESULT hr = CreateItemFromObject(pDataObj, IID_PPV_ARGS(&psi));
        if (SUCCEEDED(hr))
        {
            PWSTR pszName;
            hr = psi->GetDisplayName(SIGDN_NORMALDISPLAY, &pszName);
            if (SUCCEEDED(hr))
            {
                SetDropTip(pDataObj, bWrongFormat ? DROPIMAGE_NONE : DROPIMAGE_COPY, bWrongFormat ? L"No" : L"Import %1", pszName);
                CoTaskMemFree(pszName);
            }
            psi->Release();
        }
        else
        {
            SetDropTip(pDataObj, bWrongFormat ? DROPIMAGE_NONE : DROPIMAGE_COPY, bWrongFormat ? L"No" : L"Import files", L"");
        }

        ReleaseStgMedium(&stgmedium);
    }
    else // Wrong format or medium
    {
        SetDropTip(pDataObj, DROPIMAGE_NONE, L"No", L"");
    }
    return S_OK;
}

HRESULT STDMETHODCALLTYPE DerivedPane::DragOver(DWORD grfKeyState, POINTL pt, DWORD* pdwEffect)
{
    // Determine if the data can be dropped
    // and set *pdwEffect to the appropriate value
    //*pdwEffect = DROPEFFECT_COPY;

    // Update the drop target highlight
    // (e.g., by moving a cursor or updating the background color)
    // ...

    if (_pdth)
    {
        POINT ptT = { pt.x, pt.y };
        _pdth->DragOver(&ptT, *pdwEffect);
    }
    return S_OK;
}

HRESULT STDMETHODCALLTYPE DerivedPane::DragLeave()
{
    // Remove the drop target highlight
    // (e.g., by restoring the original background color)

    if (_pdth)
    {
        _pdth->DragLeave();
    }
    ClearDropTip(_pdtobj);
    SafeRelease(&_pdtobj);

    return S_OK;
}

HRESULT STDMETHODCALLTYPE DerivedPane::Drop(IDataObject* pDataObj, DWORD grfKeyState, POINTL pt, DWORD* pdwEffect)
{
    if (_pdth)
    {
        POINT ptT = { pt.x, pt.y };
        _pdth->Drop(pDataObj, &ptT, *pdwEffect);
    }

    FORMATETC fmtetc = { CF_HDROP, NULL, DVASPECT_CONTENT, -1, TYMED_HGLOBAL };
    STGMEDIUM stgmedium;

    //HRESULT res = pDataObj->GetData(&fmtetc, &stgmedium);

    // Retrieve the list of file names being dragged
    if (pDataObj->GetData(&fmtetc, &stgmedium) == S_OK)
    {
        HDROP hDrop = (HDROP)stgmedium.hGlobal;
        UINT count = DragQueryFile(hDrop, 0xFFFFFFFF, NULL, 0);
        for (UINT i = 0; i < count; i++)
        {
            TCHAR szFileName[MAX_PATH];
            DragQueryFile(hDrop, i, szFileName, MAX_PATH);

            std::wstring path(&szFileName[0]); 
            m_FileDropCallback(path);
        }
        ReleaseStgMedium(&stgmedium);
    }

    return S_OK;
}

// IUnknown methods
ULONG STDMETHODCALLTYPE DerivedPane::AddRef()
{
    return InterlockedIncrement(&m_cRef);
}

ULONG STDMETHODCALLTYPE DerivedPane::Release()
{
    ULONG cRef = InterlockedDecrement(&m_cRef);
    if (cRef == 0)
        delete this;

    return cRef;
}

HRESULT STDMETHODCALLTYPE DerivedPane::QueryInterface(REFIID riid, void** ppv)
{
    if (riid == IID_IUnknown || riid == IID_IDropTarget) {
        *ppv = static_cast<IDropTarget*>(this);
    }
    else {
        *ppv = nullptr;
        return E_NOINTERFACE;
    }

    reinterpret_cast<IUnknown*>(*ppv)->AddRef();
    return S_OK;
}

