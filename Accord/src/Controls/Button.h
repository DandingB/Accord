#pragma once
#include "Common.h"

#include <Windows.h>
#include <tchar.h>
#include <string>

#define CTRLCLASS_BUTTON  _T("BtnControl")

enum class BTN_EVENT
{
	BTN_NORMAL,
	BTN_HOVER,
	BTN_DOWN
};

struct ButtonData
{
	BTN_EVENT event;
	COLORREF color = RGB(60, 60, 60);
};

class Button
{
public:
	static BOOL	m_bIsRegistered;

protected:
	static BOOL RegisterWndClass();
	static LRESULT CALLBACK WndProc(HWND hWnd, UINT msg, WPARAM wp, LPARAM lp);

	static void Paint(HWND hWnd, ButtonData* event);
};