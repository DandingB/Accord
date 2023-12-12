#include "Pane_TrackEditor.h"

Pane_TrackEditor::Pane_TrackEditor(HWND parent, HINSTANCE hInstance, std::wstring text, UINT width, UINT height, int id) : m_cRef(1), _pdtobj(nullptr)
{
	m_TrackEditor = nullptr;
	m_Timeline = nullptr;
	m_TrackPanel = nullptr;
	m_Timer = nullptr;

	m_hWnd = CreateWindowExW(NULL, PANE_CLASS, text.c_str(), WS_POPUPWINDOW | WS_CAPTION | WS_THICKFRAME | WS_CLIPCHILDREN, CW_USEDEFAULT, CW_USEDEFAULT, width, height, parent, NULL, hInstance, this);
	m_hMainWnd = parent;
	ID = id;

    if (CoCreateInstance(CLSID_DragDropHelper, NULL, CLSCTX_INPROC, IID_PPV_ARGS(&_pdth)) != S_OK)
        OutputDebugString(L"CoCreateInstance could not create a IDropTargetHelper");
}

Pane_TrackEditor::~Pane_TrackEditor()
{
    if (_pdth)
    {
        _pdth->Release();
        _pdth = NULL;
    }

    if (m_TrackEditor)
        delete m_TrackEditor;

    if (m_Timeline)
        delete m_Timeline;

    if (m_TrackPanel)
        delete m_TrackPanel;

    if (m_Timer)
        delete m_Timer;
}

void Pane_TrackEditor::OnCreate(HWND hWnd)
{
	m_TrackEditor = new TrackEditor(hWnd, L"TEdit", 0, 0, 10, 10);
	m_Timeline = new TrackEditorTimeline(hWnd, L"TTEdit", 0, 0, 10, 10);
	m_TrackPanel = new TrackEditorTracks(hWnd, L"TTREdit", 0, 0, 10, 10);
	m_Timer = new TrackEditorTime(hWnd, L"TTMEdit", 0, 0, 200, 25);

	m_TrackEditor->m_TimeEditRef = m_Timer;
	m_TrackEditor->m_Timeline = m_Timeline->m_hWnd;
	m_TrackEditor->m_TrackPanel = m_TrackPanel->m_hWnd;

	m_Timeline->m_TrackEditorRef = m_TrackEditor;
	m_TrackPanel->m_TrackEditorRef = m_TrackEditor;

    RegisterDragDrop(m_TrackEditor->m_hWnd, this);
}

void Pane_TrackEditor::OnSize(RECT rc)
{
	InflateRect(&rc, -1, -1);

	if (m_TrackEditor) SetWindowPos(m_TrackEditor->m_hWnd, NULL, rc.left + 200, rc.top + 25, rc.right - rc.left - 200, rc.bottom - rc.top - 25, NULL);
	if (m_Timeline) SetWindowPos(m_Timeline->m_hWnd, NULL, rc.left + 200, rc.top, rc.right - rc.left - 200, 25, NULL);
	if (m_TrackPanel) SetWindowPos(m_TrackPanel->m_hWnd, NULL, rc.left, 25, 200, rc.bottom - rc.top - 25, NULL);
}

void Pane_TrackEditor::OnClose()
{
	m_TrackEditor->StopRec();
}

// IDropTarget methods
HRESULT STDMETHODCALLTYPE Pane_TrackEditor::DragEnter(IDataObject* pDataObj, DWORD grfKeyState, POINTL pt, DWORD* pdwEffect)
{
    // Set the drop helper image
    SetInterface(&_pdtobj, pDataObj);

    FORMATETC fmtetc = { DROPTYPE_AUDIOCLIP, NULL, DVASPECT_CONTENT, -1, TYMED_HGLOBAL };
    STGMEDIUM stgmedium;
    // Retrieve the list of file names being dragged
    if (pDataObj->GetData(&fmtetc, &stgmedium) == S_OK)
    {
        AudioClip* audioClip = *(AudioClip**)stgmedium.hGlobal;
        std::wstring tip = L"Insert " + audioClip->m_Name;

        SetDropTip(pDataObj, DROPIMAGE_MOVE, tip.c_str(), NULL);

        Clip newClip;
        newClip.m_Type = ClipType::CLIP_AUDIO;
        newClip.m_StartPos = 0.0;
        newClip.m_Length = audioClip->m_Data->m_Length;
        newClip.m_AudioStartPos = 0.0;
        newClip.m_RecordingClip = false;
        newClip.m_Text = audioClip->m_Name;
        newClip.m_Audio = audioClip;
        m_TrackEditor->AddClip(newClip, m_DropClipOnTrack);


        ReleaseStgMedium(&stgmedium);

        if (_pdth)
        {
            POINT ptT = { pt.x, pt.y };
            _pdth->DragEnter(m_TrackEditor->m_hWnd, pDataObj, &ptT, *pdwEffect);
        }

    }
    else // Wrong format or medium
    {
        //SetDropTip(pDataObj, DROPIMAGE_NONE, L"No", L"");
        *pdwEffect = DROPEFFECT_NONE;
    }

    return S_OK;
}

HRESULT STDMETHODCALLTYPE Pane_TrackEditor::DragOver(DWORD grfKeyState, POINTL pt, DWORD* pdwEffect)
{

    FORMATETC fmtetc = { DROPTYPE_AUDIOCLIP, NULL, DVASPECT_CONTENT, -1, TYMED_HGLOBAL };
    if (_pdtobj->QueryGetData(&fmtetc) == S_OK)
    {
        POINT p(pt.x, pt.y);
        ScreenToClient(m_TrackEditor->m_hWnd, &p);

        int height = 0;
        int iTrack = 0;
        for (Track& track : m_TrackEditor->Doc().m_Tracks)
        {
            if (p.y > height - m_TrackEditor->Doc().m_VertPos and p.y < height + track.m_TrackHeight - m_TrackEditor->Doc().m_VertPos)
            {
                if (iTrack != m_DropClipOnTrack)
                {
                    Clip clip = m_TrackEditor->Doc().m_Tracks[m_DropClipOnTrack].m_Clips.back();
                    m_TrackEditor->Doc().m_Tracks[m_DropClipOnTrack].m_Clips.pop_back();
                    m_TrackEditor->Doc().m_Tracks[iTrack].m_Clips.push_back(clip);

                    m_TrackEditor->InvalidateTrack(m_DropClipOnTrack);

                    m_DropClipOnTrack = iTrack;
                }
            }

            height += track.m_TrackHeight;
            iTrack++;
        }


        m_TrackEditor->Doc().m_Tracks[m_DropClipOnTrack].m_Clips.back().m_StartPos = (double)p.x * m_TrackEditor->Doc().m_Zoom + m_TrackEditor->Doc().m_HorzPos;
        m_TrackEditor->Doc().m_Tracks[m_DropClipOnTrack].m_Clips.back().m_AudioStartPos = (double)p.x * m_TrackEditor->Doc().m_Zoom + m_TrackEditor->Doc().m_HorzPos;

        m_TrackEditor->InvalidateTrack(m_DropClipOnTrack);

        if (_pdth)
        {
            POINT ptT = { pt.x, pt.y };
            _pdth->DragOver(&ptT, *pdwEffect);
        }

    }
    else
    {
        *pdwEffect = DROPEFFECT_NONE;
    }

    return S_OK;
}

HRESULT STDMETHODCALLTYPE Pane_TrackEditor::DragLeave()
{
    FORMATETC fmtetc = { DROPTYPE_AUDIOCLIP, NULL, DVASPECT_CONTENT, -1, TYMED_HGLOBAL };
    if (_pdtobj->QueryGetData(&fmtetc) == S_OK)
    {
        m_TrackEditor->Doc().m_Tracks[m_DropClipOnTrack].m_Clips.pop_back();
        m_TrackEditor->InvalidateTrack(m_DropClipOnTrack);

        if (_pdth)
        {
            _pdth->DragLeave();
        }
        ClearDropTip(_pdtobj);
    }

    SafeRelease(&_pdtobj);

    return S_OK;
}

HRESULT STDMETHODCALLTYPE Pane_TrackEditor::Drop(IDataObject* pDataObj, DWORD grfKeyState, POINTL pt, DWORD* pdwEffect)
{
    if (_pdth)
    {
        POINT ptT = { pt.x, pt.y };
        _pdth->Drop(pDataObj, &ptT, *pdwEffect);
    }

    FORMATETC fmtetc = { DROPTYPE_AUDIOCLIP, NULL, DVASPECT_CONTENT, -1, TYMED_HGLOBAL };
    STGMEDIUM stgmedium;

    if (pDataObj->GetData(&fmtetc, &stgmedium) == S_OK)
    {
        unsigned clip = (unsigned)m_TrackEditor->Doc().m_Tracks[m_DropClipOnTrack].m_Clips.size() - 1;
        m_TrackEditor->ClearAllSelection();
        m_TrackEditor->Doc().m_Tracks[m_DropClipOnTrack].m_SelClips.push_back(clip);
        InvalidateTrackEditor();
        ReleaseStgMedium(&stgmedium);
    }

    return S_OK;
}

// IUnknown methods
ULONG STDMETHODCALLTYPE Pane_TrackEditor::AddRef()
{
    return InterlockedIncrement(&m_cRef);
}

ULONG STDMETHODCALLTYPE Pane_TrackEditor::Release()
{
    ULONG cRef = InterlockedDecrement(&m_cRef);
    if (cRef == 0)
        delete this;

    return cRef;
}

HRESULT STDMETHODCALLTYPE Pane_TrackEditor::QueryInterface(REFIID riid, void** ppv)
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

