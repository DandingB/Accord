#pragma once
#include "Common.h"

#include <Windows.h>
#include <windowsx.h>
#include <tchar.h>
#include <map>
#include <unordered_map>
#include <fstream>
#include <string>

#define CTRLCLASS_TEXTBOX  _T("TextControl")

struct TextboxData
{
	std::wstring text = L"";
	int cursor = 0;
	int lastcursor = 0;
	int select = 0;
	bool selecting = false;
};

class Textbox
{
public:
	static BOOL	m_bIsRegistered;

protected:
	static BOOL RegisterWndClass();
	static LRESULT CALLBACK WndProc(HWND hWnd, UINT msg, WPARAM wp, LPARAM lp);

	static void Paint(HWND hWnd, TextboxData data);
	static int GetCharFromPoint(POINT pt, std::wstring str, HWND hWnd);
};