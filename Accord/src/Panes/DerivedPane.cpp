#include "DerivedPane.h"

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




// Dag drop helpers
void InitializeDragImageFromWindow(HWND hwndDragBegin, HBITMAP hbmp, SHDRAGIMAGE* pdi)
{
    ZeroMemory(pdi, sizeof(pdi));

    pdi->crColorKey = CLR_NONE;   // assume alpha image, no need for color key
    pdi->hbmpDragImage = hbmp;
    BITMAP bm;
    if (GetObject(hbmp, sizeof(bm), &bm))
    {
        pdi->sizeDragImage.cx = bm.bmWidth;
        pdi->sizeDragImage.cy = bm.bmHeight;
    }

    RECT rc;
    POINT ptDrag;
    if (GetWindowRect(hwndDragBegin, &rc) && GetCursorPos(&ptDrag))
    {
        pdi->ptOffset.x = ptDrag.x - rc.left;
        pdi->ptOffset.y = ptDrag.y - rc.top;
    }
}

__inline CLIPFORMAT GetClipboardFormat(CLIPFORMAT* pcf, PCWSTR pszForamt)
{
    if (*pcf == 0)
    {
        *pcf = (CLIPFORMAT)RegisterClipboardFormat(pszForamt);
    }
    return *pcf;
}

__inline HRESULT SetBlob(IDataObject* pdtobj, CLIPFORMAT cf, const void* pvBlob, UINT cbBlob)
{
    void* pv = GlobalAlloc(GPTR, cbBlob);
    HRESULT hr = pv ? S_OK : E_OUTOFMEMORY;
    if (SUCCEEDED(hr))
    {
        CopyMemory(pv, pvBlob, cbBlob);

        FORMATETC fmte = { cf, NULL, DVASPECT_CONTENT, -1, TYMED_HGLOBAL };

        // The STGMEDIUM structure is used to define how to handle a global memory transfer.
        // This structure includes a flag, tymed, which indicates the medium
        // to be used, and a union comprising pointers and a handle for getting whichever
        // medium is specified in tymed.
        STGMEDIUM medium = {};
        medium.tymed = TYMED_HGLOBAL;
        medium.hGlobal = pv;

        hr = pdtobj->SetData(&fmte, &medium, TRUE);
        if (FAILED(hr))
        {
            GlobalFree(pv);
        }
    }
    return hr;
}

__inline void SetDropTip(IDataObject* pdtobj, DROPIMAGETYPE type, PCWSTR pszMsg, PCWSTR pszInsert)
{
    DROPDESCRIPTION dd = { type };
    StringCchCopyW(dd.szMessage, ARRAYSIZE(dd.szMessage), pszMsg);
    StringCchCopyW(dd.szInsert, ARRAYSIZE(dd.szInsert), pszInsert ? pszInsert : L"");

    static CLIPFORMAT s_cfDropDescription = 0;
    SetBlob(pdtobj, GetClipboardFormat(&s_cfDropDescription, CFSTR_DROPDESCRIPTION), &dd, sizeof(dd));
}

__inline void ClearDropTip(IDataObject* pdtobj)
{
    SetDropTip(pdtobj, DROPIMAGE_INVALID, L"", NULL);
}

HRESULT CreateItemFromObject(IUnknown* punk, REFIID riid, void** ppv)
{
    *ppv = NULL;

    PIDLIST_ABSOLUTE pidl;
    HRESULT hr = SHGetIDListFromObject(punk, &pidl);
    if (SUCCEEDED(hr))
    {
        hr = SHCreateItemFromIDList(pidl, riid, ppv);
        ILFree(pidl);
    }
    else
    {
        // perhaps the input is from IE and if so we can construct an item from the URL
        IDataObject* pdo;
        hr = punk->QueryInterface(IID_PPV_ARGS(&pdo));
        if (SUCCEEDED(hr))
        {
            static CLIPFORMAT g_cfURL = 0;

            FORMATETC fmte = { GetClipboardFormat(&g_cfURL, CFSTR_SHELLURL), NULL, DVASPECT_CONTENT, -1, TYMED_HGLOBAL };
            STGMEDIUM medium;
            hr = pdo->GetData(&fmte, &medium);
            if (SUCCEEDED(hr))
            {
                PCSTR pszURL = (PCSTR)GlobalLock(medium.hGlobal);
                if (pszURL)
                {
                    WCHAR szURL[2048];
                    SHAnsiToUnicode(pszURL, szURL, ARRAYSIZE(szURL));
                    hr = SHCreateItemFromParsingName(szURL, NULL, riid, ppv);
                    GlobalUnlock(medium.hGlobal);
                }
                ReleaseStgMedium(&medium);
            }
            pdo->Release();
        }
    }
    return hr;
}






// IDropTarget methods
HRESULT STDMETHODCALLTYPE DerivedPane::DragEnter(IDataObject* pDataObj, DWORD grfKeyState, POINTL pt, DWORD* pdwEffect)
{
    // Determine if the data can be dropped
    // and set *pdwEffect to the appropriate value
    //*pdwEffect = DROPEFFECT_COPY;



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
        ReleaseStgMedium(&stgmedium);
    }

    // leave *pdwEffect unchanged, we support all operations
    if (_pdth)
    {
        POINT ptT = { pt.x, pt.y };
        _pdth->DragEnter(m_ListView->m_hWnd, pDataObj, &ptT, *pdwEffect);
    }
    //SetInterface(&_pdtobj, pDataObj);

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

            std::wstring path(&szFileName[0]); 
            m_FileDropCallback(path);
        }
        ReleaseStgMedium(&stgmedium);
    }

    // Indicate the result of the drop operation
    //*pdwEffect = DROPEFFECT_COPY;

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

