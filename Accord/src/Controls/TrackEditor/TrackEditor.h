#pragma once
#include "../resource.h"
#include "Common.h"

#include <Windows.h>
#include <windowsx.h>
#include <gdiplus.h>
#include <tchar.h>
#include <map>
#include <unordered_map>
#include <fstream>
#include <string>
#include <vector>
#include <format>

#include "Audio/AudioClipManager.h"
#include "Audio/AudioDeviceDocument.h"
#include "MIDI/MIDIEventRecorder.h";
#include "Controls/TrackEditor/Document.h"
#include "Controls/TrackEditor/TrackEditorTime.h"
#include "Controls/TrackingToolTip.h"


#define TEditor  _T("TEditor")
#define SECOND_TIMER 10

enum class DragOperation { NO_OP, MOVE, RESIZE_FRONT, RESIZE_BACK, MOVE_KEY };

struct DragData
{
	int m_iTrack = -1; // Dragging Clip or Key is on this track
	int m_iClip = -1; // Dragging this Clip or key
	DragOperation m_Mode = DragOperation::NO_OP;
};

class TrackEditor
{
public:
	static BOOL	m_bIsRegistered;
	HWND		m_hWnd;

	// Document data
	Document m_Document;

	// Playback and recording device context
	AudioData m_PlaybackData;
	//AudioDeviceContext* m_AudioContext;
	AudioDeviceDocument* m_AudioContext;
	AudioRecDevice* m_RecDevice;
	MIDIEventRecorder m_MIDIRec;

	// Metronome variables
	bool m_Metronome = true;
	AudioData* m_MetronomeUp;
	AudioData* m_MetronomeDown;

	double m_PlayThumbPos = 0.0;
	bool m_Playing = false;

	// Recording variables
	bool m_Recording = false;
	std::vector<Clip*> m_RecordingClips;

	bool m_MouseMove = false; // Canvas move in progress
	bool m_MouseMoved = false; // Did it actually move

	// Information about a dragging operation
	DragData m_DragData;

	// Move operation offsets
	int m_DragOffset = 0; // Mouse offset in pixel space
	double m_DragClipOffset = 0; // Clip offset, differs from m_DragOffset when snapping

	// Last mouse position
	unsigned m_mLastPosX = 0;
	unsigned m_mLastPosY = 0;

	// Available snap points
	std::vector<double> m_SnapPoints;
	double m_CurrentSnapPoint = -1;

	// Selection rectangle variables
	bool m_Selection = false;
	POINT m_SelectionPoint = { 0,0 };
	RECT m_SelectionRect = { 0,0,0,0 };

	// Tooltip, for displaying contextual infomation
	TrackingToolTip m_ToolTip;

public:
	// Cursors
	HCURSOR hCursorArrow;
	HCURSOR hCursorResizeFront;
	HCURSOR hCursorResizeBack;
	HCURSOR hCursorMove;
	HCURSOR hCursorKeyMove;

	// References to other controls
	TrackEditorTime* m_TimeEditRef;
	HWND m_Timeline;
	HWND m_TrackPanel;

public:
	TrackEditor(HWND parent, std::wstring text, UINT x, UINT y, UINT width, UINT height);
	~TrackEditor();

	void SetPosition(UINT x, UINT y, UINT width, UINT height);
	void SetUICursor(UICursor cursor);
	void SetUICursorByPosition(short mX, short mY);
	void Invalidate();
	void InvalidateTrack(int track);


	void AddClip(Clip clip, int onTrack);
	void Play();
	void StopRec();
	void StartRecording();
	void ClearAllSelection();

	inline Document& Doc();

	void RenderAudio();

protected:
	static BOOL RegisterWndClass();
	static LRESULT CALLBACK WndProc(HWND hWnd, UINT msg, WPARAM wp, LPARAM lp);

	void PaintBackground(HDC hDC, RECT* client, RECT* prcDirty, BOOL bErase);
	void PaintGrid(HDC hDC, RECT* client, RECT* prcDirty, BOOL bErase);
	void PaintClips(HDC hDC, RECT* client, RECT* prcDirty, BOOL bErase);
	void Paint(HWND hWnd);

	void OnMouseDown(short mX, short mY, bool CtrlDown, bool ShiftDown, bool DblClick);
	void OnMouseUp(short mX, short mY);
	void OnMouseMove(short mX, short mY, bool Shift, bool Ctrl);
	bool OnCommand(UINT cmd);

	bool IsClipSelected(int track, int clip);
	void InvalidateSelectedTracks();

	void CalculateSnapPoints(RECT screenBounds);
	void SnapClips();
	void SnapResize();


	HDC hdcmem;
	HBITMAP hbmBackBuffer;
	HBITMAP hbmOldBitmap;

};