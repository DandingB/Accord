#include "Pane_TrackEditor.h"

Pane_TrackEditor::Pane_TrackEditor(HWND parent, HINSTANCE hInstance, std::wstring text, UINT width, UINT height, int id)
{
	m_TrackEditor = nullptr;
	m_Timeline = nullptr;
	m_TrackPanel = nullptr;
	m_Timer = nullptr;

	m_hWnd = CreateWindowExW(NULL, PANE_CLASS, text.c_str(), WS_POPUPWINDOW | WS_CAPTION | WS_THICKFRAME | WS_CLIPCHILDREN, CW_USEDEFAULT, CW_USEDEFAULT, width, height, parent, NULL, hInstance, this);
	m_hMainWnd = parent;
	ID = id;
}

Pane_TrackEditor::~Pane_TrackEditor()
{
	delete m_TrackEditor;
	delete m_Timeline;
	delete m_TrackPanel;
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
	m_TrackEditor->Stop();
}
