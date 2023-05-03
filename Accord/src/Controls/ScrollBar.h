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

#define SCROLL_CLASS  _T("ScrollControl")

class ScrollBar
{
public:
	static BOOL	m_bIsRegistered;
	HWND	m_hWnd;
	HWND	m_ScrollWnd;
	bool	mOver = false;
	bool	m_bDragging = false;
	POINT	m_lastPos;

	int	nMin = 0;
	int	nMax = 100;
	int	nPage = 10;
	int	nPos = 0;

public:
	ScrollBar(HWND parent, UINT x, UINT y, UINT width, UINT height);
	~ScrollBar();

	void SetPosition(UINT x, UINT y, UINT width, UINT height);
	void SetScrollWindow(HWND hWnd);
	void Scroll(int delta);

	RECT GetThumbRect();

protected:
	static BOOL RegisterWndClass();
	static LRESULT CALLBACK WndProc(HWND hWnd, UINT msg, WPARAM wp, LPARAM lp);

	static void Paint(ScrollBar* scrollbar, HDC hDC, RECT* prcDirty, BOOL bErase);

};