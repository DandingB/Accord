#include "Button.h"

BOOL Button::m_bIsRegistered = Button::RegisterWndClass();

BOOL Button::RegisterWndClass()
{
	WNDCLASS wc = { 0 };

	wc.style = CS_GLOBALCLASS | CS_HREDRAW | CS_VREDRAW;
	wc.lpfnWndProc = WndProc;
	wc.hCursor = LoadCursor(NULL, IDC_ARROW);
	wc.lpszClassName = CTRLCLASS_BUTTON;

	return RegisterClass(&wc);
}

void Button::Paint(HWND hwnd, ButtonData* data)
{
	PAINTSTRUCT ps;
	HDC hdc = BeginPaint(hwnd, &ps);

	RECT rect;
	GetClientRect(hwnd, &rect);

	HFONT hFont = CreateFontW(16, 0, 0, 0, FW_DONTCARE, FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_OUTLINE_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, VARIABLE_PITCH, TEXT("Segoe UI"));
	SelectObject(hdc, hFont);

	if (data->event == BTN_EVENT::BTN_DOWN)
	{
		HBRUSH brush = CreateSolidBrush(RGB(GetRValue(data->color) / 2, GetGValue(data->color) / 2, GetBValue(data->color) / 2));
		FillRect(hdc, &rect, brush);
		DeleteObject(brush);
	}
	else
	{
		HBRUSH brush = CreateSolidBrush(data->color);
		FillRect(hdc, &rect, brush);
		DeleteObject(brush);
	}

	if (GetFocus() == hwnd)
	{
		HBRUSH brush = CreateSolidBrush(RGB(0, 122, 204));
		FrameRect(hdc, &rect, brush);
		DeleteObject(brush);
	}
	else
	{
		HBRUSH brush = CreateSolidBrush(RGB(80, 80, 80));
		FrameRect(hdc, &rect, brush);
		DeleteObject(brush);
	}

	SetTextColor(hdc, RGB(255, 255, 255));
	SetBkMode(hdc, TRANSPARENT);

	wchar_t str[100] = { 0 };
	GetWindowTextW(hwnd, str, 100);
	DrawTextW(hdc, str, -1, &rect, DT_SINGLELINE | DT_CENTER | DT_VCENTER);

	DeleteObject(hFont);
	EndPaint(hwnd, &ps);
}

LRESULT CALLBACK Button::WndProc(HWND hWnd, UINT msg, WPARAM wp, LPARAM lp)
{
	LONG_PTR lpUserData = GetWindowLongPtr(hWnd, GWLP_USERDATA);
	ButtonData* btnEvent = (ButtonData*)lpUserData;

	switch (msg)
	{
	case WM_CREATE:
	{
		ButtonData* btn = new ButtonData;
		btn->event = BTN_EVENT::BTN_NORMAL;
		SetWindowLongPtr(hWnd, GWLP_USERDATA, (LONG_PTR)btn);

		return 0;
	}
	case WM_DESTROY:
	{
		delete btnEvent;
		return 0;
	}
	case WM_PAINT:
	{
		Paint(hWnd, btnEvent);
		return 0;
	}
	case WM_LBUTTONDOWN:
	{
		btnEvent->event = BTN_EVENT::BTN_DOWN;
		SetFocus(hWnd);
		InvalidateRect(hWnd, NULL, TRUE);
		return 0;
	}
	case WM_LBUTTONUP:
	{
		btnEvent->event = BTN_EVENT::BTN_NORMAL;
		PostMessageW(GetParent(hWnd), WM_COMMAND, GetDlgCtrlID(hWnd), (LPARAM)hWnd);
		InvalidateRect(hWnd, NULL, TRUE);
		return 0;
	}
	case WM_MOUSELEAVE:
	{
		btnEvent->event = BTN_EVENT::BTN_NORMAL;
		InvalidateRect(hWnd, NULL, TRUE);
		return 0;
	}
	case WM_MOUSEMOVE:
	{
		TRACKMOUSEEVENT tme;
		tme.cbSize = sizeof(TRACKMOUSEEVENT);
		tme.dwFlags = TME_LEAVE;
		tme.hwndTrack = hWnd;

		TrackMouseEvent(&tme);
		return 0;
	}
	case WM_KILLFOCUS:
	{
		//HideCaret(hWnd);
		//DestroyCaret();

		PostMessageW(GetParent(hWnd), WM_KILLFOCUS, NULL, NULL);
		InvalidateRect(hWnd, NULL, TRUE);
		return 0;
	}
	case WM_SETFOCUS:
	{
		//RECT r;
		//GetClientRect(hWnd, &r);
		//// Create a solid black caret. 
		//CreateCaret(hWnd, (HBITMAP)NULL, 2, r.bottom - r.top);

		//ShowCaret(hWnd);

		PostMessageW(GetParent(hWnd), WM_SETFOCUS, NULL, NULL);
		//InvalidateRect(hWnd, NULL, TRUE);
		return 0;
	}
	}

	return DefWindowProc(hWnd, msg, wp, lp);

}
