#pragma once

#include "Pane.h"
#include "Controls/TrackEditor/TrackEditor.h"
#include "Controls/TrackEditor/TrackEditorTimeline.h"
#include "Controls/TrackEditor/TrackEditorTracks.h"
#include "Controls/TrackEditor/TrackEditorTime.h"

#include "Controls/TrackEditor/Document.h"


class Pane_TrackEditor : public PaneBase
{
public:
	TrackEditor*			m_TrackEditor; // Main track editor control
	TrackEditorTimeline*	m_Timeline;	   // Timeline control on the top
	TrackEditorTracks*		m_TrackPanel;  // Track configuration panel on the left
	TrackEditorTime*		m_Timer;	   // Timer

public:
	Pane_TrackEditor(HWND parent, HINSTANCE hInstance, std::wstring text, UINT width, UINT height, int id);
	~Pane_TrackEditor();

	void OnCreate(HWND hWnd) override;
	void OnSize(RECT rc) override;
	void OnClose() override;
};