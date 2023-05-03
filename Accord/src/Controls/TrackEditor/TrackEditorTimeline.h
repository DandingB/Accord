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

#define TTEditor  _T("TTEditor")

class TrackEditorTimeline
{
public:
	static BOOL	m_bIsRegistered;
	HWND		m_hWnd;

	TrackEditor* m_TrackEditorRef;

	HBITMAP m_bThumb;
	HBITMAP m_bThumb_Dn;

	bool m_DragMoveThumb = false;
	unsigned m_mLastPosX = 0;


public:
	TrackEditorTimeline(HWND parent, std::wstring text, UINT x, UINT y, UINT width, UINT height);
	~TrackEditorTimeline();

	void SetPosition(UINT x, UINT y, UINT width, UINT height);
	void UpdateGraphics();

	inline Document& Doc();

protected:
	static BOOL RegisterWndClass();
	static LRESULT CALLBACK WndProc(HWND hWnd, UINT msg, WPARAM wp, LPARAM lp);

	void PaintTimeline(HDC hDC, RECT* client, RECT* prcDirty, BOOL bErase);
	void Paint(HWND hWnd);


	HDC hdcmem;
	HBITMAP hbmBackBuffer;
	HBITMAP hbmOldBitmap;

};