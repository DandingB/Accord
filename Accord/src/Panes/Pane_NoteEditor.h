#pragma once
#include "Pane.h"
#include "Controls/NoteEditor/NoteEditor.h"

class Pane_NoteEditor : public PaneBase
{
public:
	NoteEditor* m_NoteEditor;

public:
	Pane_NoteEditor(HWND parent, HINSTANCE hInstance, std::wstring text, UINT width, UINT height, int id);
	~Pane_NoteEditor();

	void OnCreate(HWND hWnd) override;
	void OnSize(RECT rc) override;

	void Release();
};