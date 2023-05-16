#include "Pane.h"
#include <dwmapi.h>

BOOL PaneBase::m_bIsRegistered = PaneBase::RegisterWndClass();

PaneBase::PaneBase()
{
	m_hMainWnd = NULL;
	m_hWnd = NULL;
	ID = 0;
}

PaneBase::PaneBase(HWND parent, HINSTANCE hInstance, std::wstring text, UINT width, UINT height, int id)
{
	m_hMainWnd = NULL;
	m_hWnd = CreateWindowExW(NULL, PANE_CLASS, text.c_str(), WS_POPUPWINDOW | WS_CAPTION | WS_VISIBLE | WS_THICKFRAME | WS_CLIPCHILDREN , CW_USEDEFAULT, CW_USEDEFAULT, width, height, parent, NULL, hInstance, this);
	ID = id;
}

PaneBase::~PaneBase()
{
}

void PaneBase::SetPosition(UINT x, UINT y, UINT width, UINT height)
{
	SetWindowPos(m_hWnd, NULL, x, y, width, height, NULL);
}


void PaneBase::OnCreate(HWND hWnd)
{
}

void PaneBase::OnSize(RECT rc)
{
}

void PaneBase::OnClose()
{
}

void PaneBase::OnPaint(PaneBase* pane, HDC hDC, RECT* prcDirty, BOOL bErase)
{
	RECT rect;
	GetClientRect(m_hWnd, &rect);

	HBRUSH brush = CreateSolidBrush(RGB(40, 40, 40));
	FillRect(hDC, prcDirty, brush);

	SelectObject(hDC, brush);
	DeleteObject(brush);
}

BOOL PaneBase::RegisterWndClass()
{
	// Register the color box window class.
	WNDCLASSEX wcex;
	ZeroMemory(&wcex, sizeof(WNDCLASSEX));

	wcex.cbSize = sizeof(WNDCLASSEX);
	wcex.lpfnWndProc = WndProc;
	wcex.cbWndExtra = sizeof(PaneBase*);
	wcex.hIcon = LoadIcon(GetModuleHandle(NULL), (LPCTSTR)IDI_ICON1);
	wcex.hCursor = LoadCursor(NULL, IDC_ARROW);
	wcex.lpszClassName = PANE_CLASS;
	if (0 == RegisterClassEx(&wcex))
	{
		OutputDebugString(TEXT("Failed to register the custom window class!"));
		return FALSE;
	}
	return TRUE;

}

LRESULT CALLBACK PaneBase::WndProc(HWND hWnd, UINT msg, WPARAM wp, LPARAM lp)
{
	// Get the class that the window handler sits on
	PaneBase* pane = (PaneBase*)GetWindowLongPtr(hWnd, 0);

	switch (msg)
	{
		case WM_ERASEBKGND:
			return TRUE;
		case WM_CREATE:
		{
			CREATESTRUCT* CrtStrPtr = (CREATESTRUCT*)lp;
			PaneBase* pane = (PaneBase*)(CrtStrPtr->lpCreateParams);
			SetWindowLongPtr(hWnd, 0, (LONG_PTR)pane);

			pane->OnCreate(hWnd);

			// Set title to dark mode
			BOOL value = TRUE;
			DwmSetWindowAttribute(hWnd, 20, &value, sizeof(value));

			return 0;
		}
		case WM_COMMAND:
		{
			SendMessage(pane->m_hMainWnd, msg, wp, lp);
			return 0;
		}
		case WM_CLOSE:
		{
			pane->OnClose();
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
				pane->OnSize(rc);
			}
			RedrawWindow(hWnd, NULL, NULL, RDW_INVALIDATE);
			UpdateWindow(hWnd);
			return 0;
		}
		case WM_PAINT:
		{
			PAINTSTRUCT ps;
			BeginPaint(hWnd, &ps);
			pane->OnPaint(pane, ps.hdc, &ps.rcPaint, ps.fErase);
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
			return 0;
		}
	}

	return DefWindowProc(hWnd, msg, wp, lp);

}
