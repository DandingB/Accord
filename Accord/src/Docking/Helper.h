#pragma once
#include <Windows.h>

BOOL CALLBACK EnumChildProc(HWND hwnd, LPARAM lParam);

bool IsWindowFocus(HWND hWnd);