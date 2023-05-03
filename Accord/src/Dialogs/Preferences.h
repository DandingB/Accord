#pragma once
#include "..\..\resource.h"

#include <Windows.h>
#include <tchar.h>
#include <string>

#include "Controls/Button.h"
#include "Controls/Textbox.h"
#include "Controls/ListView.h"
#include "PaneCollection.h"

#define PREFDIAG_CLASS  _T("PrefDialogClass")

#define CMD_OK 100

class Dialog_Preferences
{
public:
	static BOOL	m_bIsRegistered;

	HWND m_hWnd;
	HWND m_hWndParent;

	HWND m_BtnOK;
	HWND m_hDeviceOptionText;
	HWND m_hDeviceOption;

	HWND m_hLengthText;
	HWND m_hLength;

	HWND m_hBPMText;
	HWND m_hBPM;	

	HWND m_hTSText;
	HWND m_hTS;

	HWND m_hTextBox;



public:
	Dialog_Preferences(HWND parent, HINSTANCE hInstance, std::wstring text, UINT width, UINT height);
	~Dialog_Preferences();

protected:
	static BOOL RegisterWndClass();
	static LRESULT CALLBACK WndProc(HWND hWnd, UINT msg, WPARAM wp, LPARAM lp);

	void OnCreate(HWND hWnd);
	void OnPaint(HDC hDC, RECT* prcDirty, BOOL bErase);
};