#include "Pane_NoteEditor.h"


Pane_NoteEditor::Pane_NoteEditor(HWND parent, HINSTANCE hInstance, std::wstring text, UINT width, UINT height, int id)
{
    m_hWnd = CreateWindowExW(NULL, PANE_CLASS, text.c_str(), WS_POPUPWINDOW | WS_CAPTION | WS_THICKFRAME | WS_CLIPCHILDREN, CW_USEDEFAULT, CW_USEDEFAULT, width, height, parent, NULL, hInstance, this);
    m_hMainWnd = parent;
    ID = id;
}

Pane_NoteEditor::~Pane_NoteEditor()
{
   
}

void Pane_NoteEditor::OnCreate(HWND hWnd)
{
    m_NoteEditor = new NoteEditor(hWnd, L"NoteEdit", 0, 0, 10, 10);
}

void Pane_NoteEditor::OnSize(RECT rc)
{
    InflateRect(&rc, -1, -1);
    SetWindowPos(m_NoteEditor->m_hWnd, NULL, rc.left, rc.top, rc.right - rc.left, rc.bottom - rc.top, NULL);
}

void Pane_NoteEditor::Release()
{
    delete m_NoteEditor;
}
