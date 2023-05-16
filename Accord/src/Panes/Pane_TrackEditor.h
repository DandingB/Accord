#pragma once

#include "Pane.h"
#include "Controls/TrackEditor/TrackEditor.h"
#include "Controls/TrackEditor/TrackEditorTimeline.h"
#include "Controls/TrackEditor/TrackEditorTracks.h"
#include "Controls/TrackEditor/TrackEditorTime.h"
#include "Controls/DragAndDrop.h"

void InvalidateTrackEditor();

class Pane_TrackEditor : public PaneBase, public IDropTarget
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

	// IDropTarget
public:
	LONG m_cRef;
	IDropTargetHelper* _pdth;
	IDataObject* _pdtobj;

	int m_DropClipOnTrack = 0; // The ongoing dropping clip is on this track, but always the last in the track array

	// IDropTarget methods
	HRESULT STDMETHODCALLTYPE DragEnter(IDataObject* pDataObj, DWORD grfKeyState, POINTL pt, DWORD* pdwEffect);
	HRESULT STDMETHODCALLTYPE DragOver(DWORD grfKeyState, POINTL pt, DWORD* pdwEffect);
	HRESULT STDMETHODCALLTYPE DragLeave();
	HRESULT STDMETHODCALLTYPE Drop(IDataObject* pDataObj, DWORD grfKeyState, POINTL pt, DWORD* pdwEffect);

	// IUnknown methods
	ULONG STDMETHODCALLTYPE AddRef();
	ULONG STDMETHODCALLTYPE Release();
	HRESULT STDMETHODCALLTYPE QueryInterface(REFIID riid, void** ppv);

};