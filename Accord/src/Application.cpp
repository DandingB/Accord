#include "Application.h"


HWND g_hMainWnd = NULL;
HWND g_hDockHost = NULL;

ULONG_PTR gdiplusToken;
Gdiplus::GdiplusStartupInput gdiplusStartupInput;

//Plugin_VST3 plugin;

INT Application::Application(HINSTANCE hInstance)
{
	if (!Application::Initialize(hInstance))
		return FALSE;

	ShowWindow(g_hMainWnd, SW_SHOW);
	UpdateWindow(g_hMainWnd);

	HACCEL hAccelTable = LoadAccelerators(hInstance, MAKEINTRESOURCE(IDR_ACCELERATOR1));

	MSG uMsg = {};
	while (GetMessage(&uMsg, NULL, 0, 0))
	{
		if (!TranslateAccelerator(uMsg.hwnd, hAccelTable, &uMsg))
		{
			TranslateMessage(&uMsg);
			DispatchMessage(&uMsg);
		}
	}

	DockHost_Uninit(hInstance);
	UnregisterClass(MAIN_WND_CLASS, hInstance);

	Application::Shutdown();
	return (INT)uMsg.wParam;

}

BOOL Application::Initialize(HINSTANCE hInstance)
{
	//SetThreadDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);

	if (OleInitialize(NULL) != S_OK)
		OutputDebugString(L"OleInitialize failed!");

	// Register main window class
	if (!RegisterWindowClass(hInstance))
		return FALSE;

	// Register docking control
	if (!DockHost_Init(hInstance))
		return FALSE;

	// Initialize GDI+.
	Gdiplus::GdiplusStartup(&gdiplusToken, &gdiplusStartupInput, NULL);

	// Create main window.
	g_hMainWnd = CreateWindowEx(NULL,
		MAIN_WND_CLASS,		 // Class name.
		TEXT("Accord"),		 // Window text.
		WS_OVERLAPPEDWINDOW, // Window styles.
		CW_USEDEFAULT, CW_USEDEFAULT, 1200, 800, // Position and size.
		NULL, NULL, hInstance, NULL);

	//UINT uDpi = GetDpiForWindow(g_hMainWnd);
	//int uDpi2 = (int)(23.f * ((float)GetDpiForSystem() / 96.f));

	if (g_hMainWnd == NULL)
		return FALSE;

	//BOOL value = TRUE;
	//DwmSetWindowAttribute(g_hMainWnd, 20, &value, sizeof(value));

	// Create docking control inside main window.
	g_hDockHost = CreateWindowEx(0, WC_DOCKHOST, TEXT(""), WS_CHILD | WS_CLIPCHILDREN, 0, 0, 0, 0, g_hMainWnd, NULL, hInstance, NULL);
	if (g_hDockHost == NULL)
		return FALSE;

	SendMessage(g_hMainWnd, WM_SIZE, 0, 0);
	ShowWindow(g_hDockHost, SW_SHOW);
	SetFocus(g_hMainWnd);

	PaneCollection::CreatePanes(g_hMainWnd, g_hDockHost, hInstance);

	return TRUE;
}

LRESULT CALLBACK Application::WindowProc(HWND hWnd, UINT Msg, WPARAM wParam, LPARAM lParam)
{
	switch (Msg)
	{
	case WM_PAINT:
	{
		PAINTSTRUCT ps;
		BeginPaint(hWnd, &ps);
		HBRUSH hBackbrush = CreateSolidBrush(RGB(40, 40, 40));

		RECT rClient;
		GetClientRect(hWnd, &rClient);

		rClient.top = rClient.bottom - 21;
		FillRect(ps.hdc, &ps.rcPaint, hBackbrush);

		DeleteObject(hBackbrush);
		hBackbrush = CreateSolidBrush(RGB(20, 20, 20));

		rClient.bottom = rClient.bottom - 19;
		FillRect(ps.hdc, &rClient, hBackbrush);

		DeleteObject(hBackbrush);
		EndPaint(hWnd, &ps);
		return 0;
	}
	case WM_ERASEBKGND:
		return TRUE;
	case WM_CLOSE:
		PaneCollection::m_Pane_TrackEditor->m_TrackEditor->Stop();
		PostQuitMessage(0);
		break;
	case WM_SIZE:
		if (g_hDockHost)
		{
			RECT rClient;
			GetClientRect(hWnd, &rClient);
			MoveWindow(g_hDockHost, 0, 0, RectWidth(rClient), RectHeight(rClient) - 21, TRUE);
		}
		break;
	case WM_COMMAND:
		if (0 == Commands::OnCommand(hWnd, LOWORD(wParam)))
			return 0;
		break;
	}
	return DefWindowProc(hWnd, Msg, wParam, lParam);
}

BOOL Application::RegisterWindowClass(HINSTANCE hInstance)
{
	WNDCLASSEX wcex;

	wcex.lpszClassName = TEXT("MAIN_WINDOW");
	wcex.cbSize = sizeof(WNDCLASSEX);
	wcex.style = CS_HREDRAW | CS_VREDRAW;
	wcex.lpfnWndProc = WindowProc;
	wcex.hInstance = hInstance;
	wcex.hIcon = LoadIcon(hInstance, (LPCTSTR)IDI_ICON1);
	wcex.hIconSm = NULL;//LoadIcon(hInstance, (LPCTSTR)IDI_DIRECTX_ICON);
	wcex.hCursor = LoadCursor(NULL, IDC_ARROW);
	wcex.hbrBackground = (HBRUSH)GetStockObject(BLACK_BRUSH);
	wcex.lpszMenuName = MAKEINTRESOURCE(IDR_MAIN_MENU);//NULL;
	wcex.cbClsExtra = 0;
	wcex.cbWndExtra = 0;

	if (!RegisterClassEx(&wcex))
		return FALSE;

	return TRUE;
}

void Application::Shutdown()
{
	for (Track& track : GetDoc().m_Tracks)
	{
		for (Effect* effect : track.m_Effects)
		{
			effect->Close();
			delete effect;
		}
	}

	PaneCollection::ReleaseAll();
	AudioClipManager::Release();

	Gdiplus::GdiplusShutdown(gdiplusToken);
	OleUninitialize();
}
