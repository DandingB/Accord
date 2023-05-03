#include "Pane_Waveform.h"

BOOL Pane_Waveform::m_bIsRegistered = Pane_Waveform::RegisterWndClass();

Pane_Waveform::Pane_Waveform(HWND parent, HINSTANCE hInstance, std::wstring text, UINT width, UINT height, int id)
{
	m_Editor = nullptr;

	m_hWnd = CreateWindowExW(NULL, PANEW_CLASS, text.c_str(), WS_POPUPWINDOW | WS_CAPTION | WS_THICKFRAME | WS_CLIPCHILDREN, CW_USEDEFAULT, CW_USEDEFAULT, width, height, parent, NULL, hInstance, this);
	ID = id;
}

Pane_Waveform::~Pane_Waveform()
{
	delete m_Editor;
}

void Pane_Waveform::SetPosition(UINT x, UINT y, UINT width, UINT height)
{
	SetWindowPos(m_hWnd, NULL, x, y, width, height, NULL);
}

BOOL Pane_Waveform::RegisterWndClass()
{
	// Register the color box window class.
	WNDCLASSEX wcex;
	ZeroMemory(&wcex, sizeof(WNDCLASSEX));

	wcex.cbSize = sizeof(WNDCLASSEX);
	wcex.lpfnWndProc = WndProc;
	wcex.cbWndExtra = sizeof(Pane_Waveform*);
	wcex.hIcon = LoadIcon(GetModuleHandle(NULL), (LPCTSTR)IDI_ICON1);
	wcex.hCursor = LoadCursor(NULL, IDC_ARROW);
	wcex.lpszClassName = PANEW_CLASS;
	if (0 == RegisterClassEx(&wcex))
	{
		OutputDebugString(TEXT("Failed to register the custom window class!"));
		return FALSE;
	}
	return TRUE;

}

void Pane_Waveform::Paint(Pane_Waveform* pane, HDC hDC, RECT* prcDirty, BOOL bErase)
{
}

LRESULT CALLBACK Pane_Waveform::WndProc(HWND hWnd, UINT msg, WPARAM wp, LPARAM lp)
{
	// Get the class that the window handler sits on
	Pane_Waveform* pane = (Pane_Waveform*)GetWindowLongPtr(hWnd, 0);

	switch (msg)
	{
	case WM_ERASEBKGND:
		return TRUE;
	case WM_CREATE:
	{
		CREATESTRUCT* CrtStrPtr = (CREATESTRUCT*)lp;
		Pane_Waveform* pane = (Pane_Waveform*)(CrtStrPtr->lpCreateParams);

		SetWindowLongPtr(hWnd, 0, (LONG_PTR)pane);

		pane->m_Editor = new WaveformEditor(hWnd, L"WEdit", 0, 0, 10, 10);

		return 0;
	}
	case WM_CLOSE:
	{
		ShowWindow(hWnd, SW_HIDE);
		//DestroyWindow(hWnd);
		return 0;
	}
	case WM_LBUTTONDOWN:
	{
		SetFocus(hWnd);
		return 0;
	}
	case WM_SIZE:
	{
		if (wp != SIZE_MINIMIZED)
		{
			RECT rc = { 0, 0, LOWORD(lp), HIWORD(lp) };
			//InflateRect(&rc, -1, -1);
			SetWindowPos(pane->m_Editor->m_hWnd, NULL, rc.left, rc.top, rc.right - rc.left, rc.bottom - rc.top, NULL);
		}
		RedrawWindow(hWnd, NULL, NULL, RDW_INVALIDATE | RDW_NOCHILDREN);
		UpdateWindow(hWnd);
		return 0;
	}
	case WM_PAINT:
	{
		PAINTSTRUCT ps;
		BeginPaint(hWnd, &ps);
		Paint(pane, ps.hdc, &ps.rcPaint, ps.fErase);
		EndPaint(hWnd, &ps);
		return 0;
	}
	case WM_SETFOCUS:
	{
		PostMessageW(GetParent(hWnd), WM_SETFOCUS, NULL, NULL);
		UpdateWindow(hWnd);
		return 0;
	}
	case WM_KILLFOCUS:
	{
		PostMessageW(GetParent(hWnd), WM_KILLFOCUS, NULL, NULL);
		//UpdateWindow(hWnd);
		//InvalidateRect(hWnd, NULL, FALSE);
		return 0;
	}
	}

	return DefWindowProc(hWnd, msg, wp, lp);

}
