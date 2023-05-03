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

#define TTMEditor  _T("TTMEditor")

class TrackEditorTime
{
public:
	static BOOL	m_bIsRegistered;
	HWND		m_hWnd;

	double m_Time = 0.0;
	bool m_Recording = false;

	HBITMAP m_bThumb;

public:
	TrackEditorTime(HWND parent, std::wstring text, UINT x, UINT y, UINT width, UINT height);
	~TrackEditorTime();

	void SetTime(double time, bool record);

protected:
	static BOOL RegisterWndClass();
	static LRESULT CALLBACK WndProc(HWND hWnd, UINT msg, WPARAM wp, LPARAM lp);

	void PaintTimeline(HDC hDC, RECT* client, RECT* prcDirty, BOOL bErase);
	void Paint(HWND hWnd);


	HDC hdcmem;
	HBITMAP hbmBackBuffer;
	HBITMAP hbmOldBitmap;
};