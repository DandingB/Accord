#pragma once
#include "..\..\resource.h"

#include <Windows.h>
#include <tchar.h>
#include <string>

#include "Controls/Button.h"
#include "Controls/Textbox.h"
#include "Controls/TrackEditor/Document.h"

#define TRACKPROPDIAG_CLASS  _T("TrackPropDialogClass")

// Command action defines
#define CMD_OK 100
#define CMD_PICKCOLOR 101

void InvalidateTrackEditor();

// Global main window handle
extern HWND g_hMainWnd;

class Dialog_TrackProperties
{
public:
	static BOOL	m_bIsRegistered;
	HWND m_hWnd;
	HWND m_MainWnd;

	HWND m_BtnOK;	// Button
	HWND m_hTrackName; // Textbox
	HWND m_hTrackColor; // Buttom

	TrackColor color; // Temporay color

	Track* trackRef;

public:
	Dialog_TrackProperties(HINSTANCE hInstance, Track* track);
	~Dialog_TrackProperties();

protected:
	static BOOL RegisterWndClass();
	static LRESULT CALLBACK WndProc(HWND hWnd, UINT msg, WPARAM wp, LPARAM lp);

	void OnCreate(HWND hWnd);
	void OnPaint(HDC hDC, RECT* prcDirty, BOOL bErase);
};