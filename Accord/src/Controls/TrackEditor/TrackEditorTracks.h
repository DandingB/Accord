#pragma once
#include "Common.h"

#include <Windows.h>
#include <windowsx.h>
#include <tchar.h>
#include <map>
#include <unordered_map>
#include <fstream>
#include <string>
#include <vector>

#include "Controls/TrackEditor/TrackEditor.h"
#include "Controls/TrackEditor/TrackControls.h"

#define TTREditor  _T("TTREditor")

#define CMD_DELETETRACK 1
#define CMD_TRACKUP 2
#define CMD_TRACKDN 3
#define CMD_TRACKPROPS 4



class TrackEditorTracks
{
public:
	static BOOL	m_bIsRegistered;
	HWND		m_hWnd;

	HWND m_hwndTrackingTT;
	TOOLINFO m_toolItem = { 0 };
	bool m_TrackingMouse = false;

	// Last mouse position
	unsigned m_mLastPosX = 0;
	unsigned m_mLastPosY = 0;

	bool m_Resizing = false;
	unsigned m_ResizingTrack = 0;

	std::vector<TrackControl*> m_TrackControls;
	int m_MouseOverTrack = -1; // Keep an eye on what track the mouse is over
	int m_MouseOverControl = -1; // Keep an eye out on what control the mouse is over

	HCURSOR m_CursorSize;
	TrackEditor* m_TrackEditorRef;

public:
	TrackEditorTracks(HWND parent, std::wstring text, UINT x, UINT y, UINT width, UINT height);
	~TrackEditorTracks();

	inline Document& Doc();

protected:
	static BOOL RegisterWndClass();
	static LRESULT CALLBACK WndProc(HWND hWnd, UINT msg, WPARAM wp, LPARAM lp);

	void PaintTracks(HDC hDC, RECT* client, RECT* prcDirty, BOOL bErase);
	void Paint(HWND hWnd);

	void OnMouseDown(short mX, short mY, bool rClick);
	void OnMouseMove(short mX, short mY);

	void OnTrackDown(short mX, short mY, int track);
	void OnTrackMove(short mX, short mY, int track);

	void OnCommand(short cmd);

	HDC hdcmem;
	HBITMAP hbmBackBuffer;
	HBITMAP hbmOldBitmap;

};