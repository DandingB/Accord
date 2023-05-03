#pragma once
#include "Pane.h"

#include "Controls/ListView.h"
#include "Controls/ScrollBar.h"

#include "Audio/AudioClipManager.h"

class DerivedPane : public PaneBase
{
public:
	ListView*	m_ListView;
	ScrollBar*	m_Scrollbar;

public:
	DerivedPane(HWND parent, HINSTANCE hInstance, std::wstring text, UINT width, UINT height, int id);
	~DerivedPane();

	void OnCreate(HWND hWnd) override;
	void OnSize(RECT rc) override;

	void UpdateClipList();
};