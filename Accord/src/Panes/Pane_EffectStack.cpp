#include "Pane_EffectStack.h"

Pane_EffectStack::Pane_EffectStack(HWND parent, HINSTANCE hInstance, std::wstring text, UINT width, UINT height, int id)
    : m_cRef(1), _pdtobj(NULL)
{
    m_hWnd = CreateWindowExW(NULL, PANE_CLASS, text.c_str(), WS_POPUPWINDOW | WS_CAPTION | WS_THICKFRAME | WS_CLIPCHILDREN, CW_USEDEFAULT, CW_USEDEFAULT, width, height, parent, NULL, hInstance, this);
    m_hMainWnd = parent;
    ID = id;

    if (CoCreateInstance(CLSID_DragDropHelper, NULL, CLSCTX_INPROC, IID_PPV_ARGS(&_pdth)) != S_OK)
        OutputDebugString(L"CoCreateInstance could not create a IDropTargetHelper");

}

Pane_EffectStack::~Pane_EffectStack()
{
    if (_pdth)
    {
        _pdth->Release();
        _pdth = NULL;
    }

    delete m_EffectStackEditor;
}

void Pane_EffectStack::OnCreate(HWND hWnd)
{
    m_EffectStackEditor = new EffectStackEditor(hWnd, L"EffEdit", 0, 0, 10, 10);
    RegisterDragDrop(m_EffectStackEditor->m_hWnd, this);
}

void Pane_EffectStack::OnSize(RECT rc)
{
    InflateRect(&rc, -1, -1);
    SetWindowPos(m_EffectStackEditor->m_hWnd, NULL, rc.left, rc.top, rc.right - rc.left, rc.bottom - rc.top, NULL);
}


// IDropTarget methods
HRESULT STDMETHODCALLTYPE Pane_EffectStack::DragEnter(IDataObject* pDataObj, DWORD grfKeyState, POINTL pt, DWORD* pdwEffect)
{
    // Determine if the data can be dropped
    // and set *pdwEffect to the appropriate value
    //*pdwEffect = DROPEFFECT_COPY;

    // Set the drop helper image
    if (_pdth)
    {
        POINT ptT = { pt.x, pt.y };
        _pdth->DragEnter(m_hWnd, pDataObj, &ptT, *pdwEffect);
    }
    //SetInterface(&_pdtobj, pDataObj);

    //bool bWrongFormat = true;

    //FORMATETC fmtetc = { CF_HDROP, NULL, DVASPECT_CONTENT, -1, TYMED_HGLOBAL };
    //STGMEDIUM stgmedium;
    //HRESULT res = pDataObj->GetData(&fmtetc, &stgmedium);
    //// Retrieve the list of file names being dragged
    //if (pDataObj->GetData(&fmtetc, &stgmedium) == S_OK)
    //{
    //    HDROP hDrop = (HDROP)stgmedium.hGlobal;
    //    UINT count = DragQueryFile(hDrop, 0xFFFFFFFF, NULL, 0);
    //    for (UINT i = 0; i < count; i++)
    //    {
    //        TCHAR szFileName[MAX_PATH];
    //        DragQueryFile(hDrop, i, szFileName, MAX_PATH);

    //        std::wstring path(szFileName);

    //        if (path.substr(path.size() - 4) == L".wav")
    //            bWrongFormat = false;
    //    }


    //    IShellItem* psi;
    //    HRESULT hr = CreateItemFromObject(pDataObj, IID_PPV_ARGS(&psi));
    //    if (SUCCEEDED(hr))
    //    {
    //        PWSTR pszName;
    //        hr = psi->GetDisplayName(SIGDN_NORMALDISPLAY, &pszName);
    //        if (SUCCEEDED(hr))
    //        {
    //            SetDropTip(pDataObj, bWrongFormat ? DROPIMAGE_NONE : DROPIMAGE_COPY, bWrongFormat ? L"No" : L"Import %1", pszName);
    //            CoTaskMemFree(pszName);
    //        }
    //        psi->Release();
    //    }
    //    else
    //    {
    //        SetDropTip(pDataObj, bWrongFormat ? DROPIMAGE_NONE : DROPIMAGE_COPY, bWrongFormat ? L"No" : L"Import files", L"");
    //    }

    //    ReleaseStgMedium(&stgmedium);
    //}
    //else // Wrong format or medium
    //{
    //    SetDropTip(pDataObj, DROPIMAGE_NONE, L"No", L"");
    //}
    return S_OK;
}

HRESULT STDMETHODCALLTYPE Pane_EffectStack::DragOver(DWORD grfKeyState, POINTL pt, DWORD* pdwEffect)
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

HRESULT STDMETHODCALLTYPE Pane_EffectStack::DragLeave()
{
    // Remove the drop target highlight
    // (e.g., by restoring the original background color)

    if (_pdth)
    {
        _pdth->DragLeave();
    }
    //ClearDropTip(_pdtobj);
    //SafeRelease(&_pdtobj);

    return S_OK;
}

HRESULT STDMETHODCALLTYPE Pane_EffectStack::Drop(IDataObject* pDataObj, DWORD grfKeyState, POINTL pt, DWORD* pdwEffect)
{

    if (_pdth)
    {
        POINT ptT = { pt.x, pt.y };
        _pdth->Drop(pDataObj, &ptT, *pdwEffect);
    }

    FORMATETC fmtetc = { CF_HDROP, NULL, DVASPECT_CONTENT, -1, TYMED_HGLOBAL };
    STGMEDIUM stgmedium;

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

            int selTrack = GetDoc().m_SelTrack;
            if (selTrack >= 0 and selTrack < GetDoc().m_Tracks.size())
            {
                // ATT: Multithread sensitive
                if (path.substr(path.size() - 5) == L".vst3")
                    GetDoc().m_Tracks[GetDoc().m_SelTrack].m_Effects.push_back(new PluginEffect(g_hMainWnd, std::string(path.begin(), path.end())));
            }
        }
        ReleaseStgMedium(&stgmedium);
    }

    InvalidateRect(m_EffectStackEditor->m_hWnd, NULL, FALSE);
    return S_OK;
}

// IUnknown methods
ULONG STDMETHODCALLTYPE Pane_EffectStack::AddRef()
{
    return InterlockedIncrement(&m_cRef);
}

ULONG STDMETHODCALLTYPE Pane_EffectStack::Release()
{
    ULONG cRef = InterlockedDecrement(&m_cRef);
    if (cRef == 0)
        delete this;

    return cRef;
}

HRESULT STDMETHODCALLTYPE Pane_EffectStack::QueryInterface(REFIID riid, void** ppv)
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
