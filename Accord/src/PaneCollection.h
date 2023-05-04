#pragma once

#include <shlwapi.h>
#pragma comment(lib, "shlwapi.lib")

#include "Docking/CSTB/Win32Util.h"
#include "Docking/DockHost.h"

#include "Panes/DerivedPane.h"
#include "Panes/Pane_TrackEditor.h"
#include "Panes/Pane_Waveform.h"

BOOL MakeDockable(HWND hWnd, HWND hDockHost, int resizability);
void ImportAudioClip(std::wstring filename);

void InvalidateTrackEditor();

class PaneCollection
{
public:
	static DerivedPane* m_Pane;
	static Pane_TrackEditor* m_Pane_TrackEditor;
	static Pane_Waveform* m_pWaveform;

	static void CreatePanes(HWND parent, HWND dockHost, HINSTANCE hInstance);
	static void ShowTrackEditor(HWND parent, HWND dockHost, HINSTANCE hInstance);
	static void ReleaseAll();
};