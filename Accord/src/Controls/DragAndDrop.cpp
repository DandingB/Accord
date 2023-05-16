#include "DragAndDrop.h"
#include "Audio/AudioClipManager.h"



// Drag drop helpers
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
        //pdi->ptOffset.x = ptDrag.x - rc.left;
        //pdi->ptOffset.y = ptDrag.y - rc.top;
        pdi->ptOffset.x = bm.bmWidth/2;
        pdi->ptOffset.y = bm.bmHeight/2;
    }
}

CLIPFORMAT GetClipboardFormat(CLIPFORMAT* pcf, PCWSTR pszForamt)
{
    if (*pcf == 0)
    {
        *pcf = (CLIPFORMAT)RegisterClipboardFormat(pszForamt);
    }
    return *pcf;
}

HRESULT SetBlob(IDataObject* pdtobj, CLIPFORMAT cf, const void* pvBlob, UINT cbBlob)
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

void SetDropTip(IDataObject* pdtobj, DROPIMAGETYPE type, PCWSTR pszMsg, PCWSTR pszInsert)
{
    DROPDESCRIPTION dd = { type };
    StringCchCopyW(dd.szMessage, ARRAYSIZE(dd.szMessage), pszMsg);
    StringCchCopyW(dd.szInsert, ARRAYSIZE(dd.szInsert), pszInsert ? pszInsert : L"");

    static CLIPFORMAT s_cfDropDescription = 0;
    SetBlob(pdtobj, GetClipboardFormat(&s_cfDropDescription, CFSTR_DROPDESCRIPTION), &dd, sizeof(dd));
}

void ClearDropTip(IDataObject* pdtobj)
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







class CDataObject : public IDataObject
{
public:
    CDataObject(AudioClip* clip) : _cRef(1), _pdtobjShell(NULL), clip(clip)
    {
        //DllAddRef();
    }

    // IUnknown
    IFACEMETHODIMP QueryInterface(REFIID riid, void** ppv)
    {
        static const QITAB qit[] = {
            QITABENT(CDataObject, IDataObject),
            { 0 },
        };
        return QISearch(this, qit, riid, ppv);
    }

    IFACEMETHODIMP_(ULONG) AddRef()
    {
        return InterlockedIncrement(&_cRef);
    }

    IFACEMETHODIMP_(ULONG) Release()
    {
        long cRef = InterlockedDecrement(&_cRef);
        if (0 == cRef)
        {
            delete this;
        }
        return cRef;
    }

    // IDataObject
    IFACEMETHODIMP GetData(FORMATETC* pformatetcIn, STGMEDIUM* pmedium);

    IFACEMETHODIMP GetDataHere(FORMATETC* /* pformatetc */, STGMEDIUM* /* pmedium */)
    {
        return E_NOTIMPL;
    }

    IFACEMETHODIMP QueryGetData(FORMATETC* pformatetc);

    IFACEMETHODIMP GetCanonicalFormatEtc(FORMATETC* pformatetcIn, FORMATETC* pFormatetcOut)
    {
        *pFormatetcOut = *pformatetcIn;
        pFormatetcOut->ptd = NULL;
        return DATA_S_SAMEFORMATETC;
    }
    IFACEMETHODIMP SetData(FORMATETC* pformatetc, STGMEDIUM* pmedium, BOOL fRelease);
    IFACEMETHODIMP EnumFormatEtc(DWORD dwDirection, IEnumFORMATETC** ppenumFormatEtc);

    IFACEMETHODIMP DAdvise(FORMATETC* /* pformatetc */, DWORD /* advf */, IAdviseSink* /* pAdvSnk */, DWORD* /* pdwConnection */)
    {
        return E_NOTIMPL;
    }

    IFACEMETHODIMP DUnadvise(DWORD /* dwConnection */)
    {
        return E_NOTIMPL;
    }

    IFACEMETHODIMP EnumDAdvise(IEnumSTATDATA** /* ppenumAdvise */)
    {
        return E_NOTIMPL;
    }

private:
    ~CDataObject()
    {
        if (_pdtobjShell)
        {
            _pdtobjShell->Release();
            _pdtobjShell = NULL;
        }
        //DllRelease();
    }

    HRESULT _EnsureShellDataObject()
    {
        // the shell data object imptlements ::SetData() in a way that will store any format
        // this code delegates to that implementation to avoid having to implement ::SetData()
        return _pdtobjShell ? S_OK : SHCreateDataObject(NULL, 0, NULL, NULL, IID_PPV_ARGS(&_pdtobjShell));
    }

    long _cRef;

    IDataObject* _pdtobjShell;

    AudioClip* clip;
};

STDMETHODIMP CDataObject::GetData(FORMATETC* pformatetcIn, STGMEDIUM* pmedium)
{
    ZeroMemory(pmedium, sizeof(*pmedium));

    HRESULT hr = DATA_E_FORMATETC;
    if (pformatetcIn->cfFormat == DROPTYPE_AUDIOCLIP)
    {
        if (pformatetcIn->tymed & TYMED_HGLOBAL)
        {
            int i = sizeof(AudioClip*);
            HGLOBAL h = GlobalAlloc(GPTR, sizeof(AudioClip*));
            hr = h ? S_OK : E_OUTOFMEMORY;
            if (SUCCEEDED(hr))
            {
                //StringCbCopy((PWSTR)h, cb, c_szText);
                //Clip test;
                memcpy(h, &clip, sizeof(AudioClip*));
                pmedium->hGlobal = h;
                pmedium->tymed = TYMED_HGLOBAL;
            }
        }
    }
    else if (SUCCEEDED(_EnsureShellDataObject()))
    {
        hr = _pdtobjShell->GetData(pformatetcIn, pmedium);
    }
    return hr;
}

IFACEMETHODIMP CDataObject::SetData(FORMATETC* pformatetc, STGMEDIUM* pmedium, BOOL fRelease)
{
    HRESULT hr = _EnsureShellDataObject();
    if (SUCCEEDED(hr))
    {
        hr = _pdtobjShell->SetData(pformatetc, pmedium, fRelease);
    }
    return hr;
}

STDMETHODIMP CDataObject::QueryGetData(FORMATETC* pformatetc)
{
    HRESULT hr = S_FALSE;
    if (pformatetc->cfFormat == DROPTYPE_AUDIOCLIP)
    {
        hr = S_OK;
    }
    else if (SUCCEEDED(_EnsureShellDataObject()))
    {
        hr = _pdtobjShell->QueryGetData(pformatetc);
    }
    return hr;
}

STDMETHODIMP CDataObject::EnumFormatEtc(DWORD dwDirection, IEnumFORMATETC** ppenumFormatEtc)
{
    *ppenumFormatEtc = NULL;
    HRESULT hr = E_NOTIMPL;
    if (dwDirection == DATADIR_GET)
    {
        FORMATETC rgfmtetc[] =
        {
            // the order here defines the accuarcy of rendering
            { CF_UNICODETEXT,          NULL, 0,  0, TYMED_HGLOBAL },
        };
        hr = SHCreateStdEnumFmtEtc(ARRAYSIZE(rgfmtetc), rgfmtetc, ppenumFormatEtc);
    }
    return hr;
}

STDAPI CDataObject_CreateInstance(REFIID riid, void** ppv, AudioClip* clip)
{
    *ppv = NULL;
    //CDataObject* p = new (std::nothrow) CDataObject();
    CDataObject* p = new CDataObject(clip);
    HRESULT hr = p ? S_OK : E_OUTOFMEMORY;
    if (SUCCEEDED(hr))
    {
        hr = p->QueryInterface(riid, ppv);
        p->Release();
    }
    return hr;
}
