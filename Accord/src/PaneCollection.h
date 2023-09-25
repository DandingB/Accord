#pragma once
#include "Panes/DerivedPane.h"
#include "Panes/Pane_TrackEditor.h"
#include "Panes/Pane_Waveform.h"
#include "Panes/Pane_EffectStack.h"
#include "Panes/Pane_NoteEditor.h"

BOOL MakeDockable(HWND hWnd, HWND hDockHost, int resizability);
void ImportAudioClip(std::wstring filename);

void InvalidateTrackEditor();
Document& GetDoc();

class PaneCollection
{
public:
	static DerivedPane* m_Pane;
	static Pane_TrackEditor* m_Pane_TrackEditor;
	static Pane_EffectStack* m_Pane_EffectStack;
	static Pane_NoteEditor* m_Pane_NoteEditor;
	static Pane_Waveform* m_pWaveform;


	static void CreatePanes(HWND parent, HWND dockHost, HINSTANCE hInstance);
	static void ReleaseAll();
};