#pragma once
#include "..\..\resource.h"

#include <Windows.h>
#include <tchar.h>
#include <string>

#define PANE_CLASS  _T("PaneClass")

class PaneBase
{
public:
	static BOOL		m_bIsRegistered;
	HWND			m_hWnd;
	HWND			m_hMainWnd;

	int ID;

public:
	PaneBase();
	PaneBase(HWND parent, HINSTANCE hInstance, std::wstring text, UINT width, UINT height, int id);
	~PaneBase();

	void SetPosition(UINT x, UINT y, UINT width, UINT height);

protected:
	static BOOL RegisterWndClass();
	static LRESULT CALLBACK WndProc(HWND hWnd, UINT msg, WPARAM wp, LPARAM lp);

	static PaneBase* GetPane(HWND hWnd) { return (PaneBase*)GetWindowLongPtr(hWnd, 0); }
	static void  SetPane(HWND hWnd, PaneBase* pWI) { SetWindowLongPtr(hWnd, 0, (LONG_PTR)pWI); }

	virtual void OnCreate(HWND hWnd);
	virtual void OnPaint(PaneBase* pane, HDC hDC, RECT* prcDirty, BOOL bErase);
	virtual void OnSize(RECT rc);
	virtual void OnClose();

};