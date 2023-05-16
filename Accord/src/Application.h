#pragma once
#pragma comment(linker,"/manifestdependency:\"type='win32' name='Microsoft.Windows.Common-Controls' version='6.0.0.0' processorArchitecture='*' publicKeyToken='6595b64144ccf1df' language='*'\"") // Import commctrl for tooltips
#pragma comment (lib, "Gdiplus.lib")
#pragma comment (lib, "comdlg32.lib")
#pragma comment(lib, "shlwapi.lib")
#pragma comment (lib, "Dwmapi")

#include "../resource.h"

#include <Windows.h>
#include <objidl.h>
#include <gdiplus.h>
#include <dwmapi.h>

#include "Docking/CSTB/Win32Util.h"
#include "Docking/DockHost.h"

#include "Audio/AudioClipManager.h"

#include "PaneCollection.h"
#include "Commands.h"
#include "VST3/Plugin.h"

#define MAIN_WND_CLASS TEXT("MAIN_WINDOW")

namespace Application
{
	INT  Application(HINSTANCE hInstance);
	BOOL Initialize(HINSTANCE hInstance);

	LRESULT CALLBACK WindowProc(HWND, UINT, WPARAM, LPARAM);

	BOOL RegisterWindowClass(HINSTANCE hInstance);

	void Shutdown();
}