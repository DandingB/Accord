#include "PaneCollection.h"

#include "Docking/CSTB/Win32Util.h"
#include "Docking/DockHost.h"

DerivedPane* PaneCollection::m_Pane;
Pane_TrackEditor* PaneCollection::m_Pane_TrackEditor;
Pane_EffectStack* PaneCollection::m_Pane_EffectStack;
Pane_NoteEditor* PaneCollection::m_Pane_NoteEditor;
Pane_Waveform* PaneCollection::m_pWaveform;


void ImportAudioClip(std::wstring filename)
{
	AudioClip* clip = new AudioClip;
	if (!clip->LoadAudioFile(filename))
	{
		MessageBox(NULL, TEXT("Non-supported format."), TEXT("Error"), MB_ICONERROR);
		delete clip;
		return;
	}

	LPWSTR filename2 = NULL;
	filename2 = PathFindFileNameW(filename.c_str());
	clip->m_Name = std::wstring(filename2);

	AudioClipManager::AddClip(clip);
	PaneCollection::m_Pane->UpdateClipList();

	//PaneCollection::m_Pane_TrackEditor->m_TrackEditor->AddClip({ 1,((float)clip->m_Data->m_Data[0].size() / (float)clip->m_Data->m_SampleRate),1, clip->m_Name, false, clip }, 0);
}

void InvalidateTrackEditor()
{
	PaneCollection::m_Pane_TrackEditor->m_TrackEditor->Invalidate();
}

void InvalidateEffectStackEditor()
{
	InvalidateRect(PaneCollection::m_Pane_EffectStack->m_EffectStackEditor->m_hWnd, NULL, FALSE);
}

Document& GetDoc()
{
	return PaneCollection::m_Pane_TrackEditor->m_TrackEditor->Doc();
}


void PaneCollection::CreatePanes(HWND parent, HWND dockHost, HINSTANCE hInstance)
{
	int resizability = DH_DEFAULT_RESIZABILITY + 1;

	m_Pane_TrackEditor = new Pane_TrackEditor(parent, hInstance, TEXT("Track Editor"), 300, 300, 0);
	MakeDockable(m_Pane_TrackEditor->m_hWnd, dockHost, resizability);
	ShowWindow(m_Pane_TrackEditor->m_hWnd, SW_SHOWNORMAL);
	HDHNODE hTrackEditorNode = DockHost_Dock(dockHost, m_Pane_TrackEditor->m_hWnd, DH_CENTER);

	DockHost_SetNodeResizability(hTrackEditorNode, resizability, TRUE);


	// Create the solution explorer and dock it to the left.
	resizability = DH_DEFAULT_RESIZABILITY;

	m_Pane = new DerivedPane(parent, hInstance, TEXT("Audio Clips"), 300, 300, 0);
	MakeDockable(m_Pane->m_hWnd, dockHost, resizability);
	ShowWindow(m_Pane->m_hWnd, SW_SHOWNORMAL);
	DockHost_Dock(dockHost, m_Pane->m_hWnd, DH_LEFT);

	m_Pane->m_FileDropCallback = ImportAudioClip;

	m_pWaveform = new Pane_Waveform(parent, hInstance, TEXT("Waveform"), 500, 180, 0);
	MakeDockable(m_pWaveform->m_hWnd, dockHost, resizability);
	//ShowWindow(m_pWaveform->m_hWnd, SW_SHOWNORMAL);
	//HDHNODE hClassViewNode = DockHost_Dock(dockHost, m_pWaveform->m_hWnd, DH_BOTTOM);


	m_Pane_EffectStack = new Pane_EffectStack(parent, hInstance, TEXT("Effect Stack"), 500, 180, 0);
	MakeDockable(m_Pane_EffectStack->m_hWnd, dockHost, resizability);
	ShowWindow(m_Pane_EffectStack->m_hWnd, SW_SHOWNORMAL);
	DockHost_Dock(dockHost, m_Pane_EffectStack->m_hWnd, DH_CBOTTOM, hTrackEditorNode);


	m_Pane_NoteEditor = new Pane_NoteEditor(parent, hInstance, TEXT("Note Editor"), 500, 180, 0);
	MakeDockable(m_Pane_NoteEditor->m_hWnd, dockHost, resizability);

}

void PaneCollection::ReleaseAll()
{
	delete m_pWaveform;
	m_Pane_TrackEditor->Release(); // COM object
	m_Pane_EffectStack->Release(); // COM object
	m_Pane->Release(); // COM object

	if (m_Pane_NoteEditor)
	{
		m_Pane_NoteEditor->Release();
		delete m_Pane_NoteEditor;
	}

	HINSTANCE hInstance = GetModuleHandle(NULL);
	UnregisterClass(PANE_CLASS, hInstance);
}
