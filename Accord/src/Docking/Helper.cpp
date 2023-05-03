#include "Helper.h"

BOOL CALLBACK EnumChildProc(HWND hwnd, LPARAM lParam)
{
	bool* isFocus = (bool*)lParam;
	if (GetFocus() == hwnd)
		*isFocus = true;
	return TRUE;
}

bool IsWindowFocus(HWND hWnd)
{
	bool isFocus = false;
	EnumChildWindows(hWnd, EnumChildProc, (LPARAM)(&isFocus));

	if (GetFocus() == hWnd)
		isFocus = true;

	return isFocus;
}