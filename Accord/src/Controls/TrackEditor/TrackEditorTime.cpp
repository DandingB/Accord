#include "Controls/TrackEditor/TrackEditorTime.h"

BOOL TrackEditorTime::m_bIsRegistered = TrackEditorTime::RegisterWndClass();

TrackEditorTime::TrackEditorTime(HWND parent, std::wstring text, UINT x, UINT y, UINT width, UINT height)
{
	m_hWnd = CreateWindowW(TTMEditor, text.c_str(), WS_VISIBLE | WS_CHILD | WS_TABSTOP, x, y, width, height, parent, NULL, NULL, this);
	SetWindowLongPtr(m_hWnd, GWLP_USERDATA, (LONG_PTR)this);

	hdcmem = CreateCompatibleDC(GetDC(m_hWnd));
	hbmBackBuffer = CreateCompatibleBitmap(GetDC(m_hWnd), width, height);
	hbmOldBitmap = NULL;

	m_bThumb = (HBITMAP)LoadImageA(GetModuleHandle(NULL), "thumb.bmp", IMAGE_BITMAP, 0, 0, LR_LOADFROMFILE);
}

TrackEditorTime::~TrackEditorTime()
{
	SelectObject(hdcmem, hbmOldBitmap); DeleteObject(hbmOldBitmap);
	SelectObject(hdcmem, hbmBackBuffer); DeleteObject(hbmBackBuffer);
	DeleteDC(hdcmem);
}

void TrackEditorTime::PaintTimeline(HDC hDC, RECT* client, RECT* prcDirty, BOOL bErase)
{
	HBRUSH hBG1 = CreateSolidBrush(RGB(14, 14, 14));
	HBRUSH hBGRec = CreateSolidBrush(RGB(117, 46, 46));
	HBRUSH bLine = CreateSolidBrush(RGB(60, 60, 60));
	FillRect(hdcmem, prcDirty, m_Recording ? hBGRec : hBG1);


	HFONT hFont = CreateFontW(20, 0, 0, 0, FW_DONTCARE, FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_OUTLINE_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, VARIABLE_PITCH, TEXT("Segoe UI"));
	SetBkMode(hDC, TRANSPARENT);
	SetTextColor(hDC, RGB(255, 255, 255));
	SelectObject(hDC, hFont);


	int ms = static_cast<int>(m_Time * 1000.);

	int h = ms / (1000 * 60 * 60);
	ms -= h * (1000 * 60 * 60);
	std::wstring str_h = std::wstring(2 - min(2, std::to_wstring(h).length()), '0') + std::to_wstring(h);


	int m = ms / (1000 * 60);
	ms -= m * (1000 * 60);
	std::wstring str_m = std::wstring(2 - min(2, std::to_wstring(m).length()), '0') + std::to_wstring(m);

	int s = ms / 1000;
	ms -= s * 1000;
	std::wstring str_s = std::wstring(2 - min(2, std::to_wstring(s).length()), '0') + std::to_wstring(s);
	std::wstring str_ms = std::wstring(3 - min(3, std::to_wstring(ms).length()), '0') + std::to_wstring(ms);


	std::wstring bb = str_h + L":" + str_m + L":" + str_s + L":" + str_ms;

	RECT rText = { client->left + 10, client->top, client->right, client->bottom };
	DrawText(hDC, bb.c_str(), -1, &rText, DT_VCENTER | DT_SINGLELINE);

	SelectObject(hDC, hFont); DeleteObject(hFont);
	SelectObject(hdcmem, hBG1); DeleteObject(hBG1);
	SelectObject(hdcmem, hBGRec); DeleteObject(hBGRec);
	SelectObject(hdcmem, bLine); DeleteObject(bLine);
}

void TrackEditorTime::Paint(HWND hWnd)
{
	RECT rClient;
	GetClientRect(m_hWnd, &rClient);

	PAINTSTRUCT ps;
	BeginPaint(hWnd, &ps);
	HDC hDC = ps.hdc;

	// Select backbuffer
	hbmOldBitmap = (HBITMAP)SelectObject(hdcmem, hbmBackBuffer);

	PaintTimeline(hdcmem, &rClient, &ps.rcPaint, ps.fErase);
	BitBlt(hDC, 0, 0, rClient.right, rClient.bottom, hdcmem, 0, 0, SRCCOPY);

	EndPaint(hWnd, &ps);
}

void TrackEditorTime::SetTime(double time, bool record)
{
	m_Time = time;
	m_Recording = record;
	InvalidateRect(m_hWnd, NULL, FALSE);
}

BOOL TrackEditorTime::RegisterWndClass()
{
	WNDCLASS wc = { 0 };

	wc.style = CS_GLOBALCLASS;
	wc.lpfnWndProc = WndProc;
	wc.hCursor = LoadCursor(NULL, IDC_ARROW);
	wc.lpszClassName = TTMEditor;

	return RegisterClass(&wc);
}

LRESULT CALLBACK TrackEditorTime::WndProc(HWND hWnd, UINT msg, WPARAM wp, LPARAM lp)
{
	// Get the class that the window handle sits on
	TrackEditorTime* control = (TrackEditorTime*)GetWindowLongPtr(hWnd, GWLP_USERDATA);

	switch (msg)
	{
	case WM_CREATE:
	{
		CREATESTRUCT* CrtStrPtr = (CREATESTRUCT*)lp;
		TrackEditorTime* control = (TrackEditorTime*)(CrtStrPtr->lpCreateParams);
		SetWindowLongPtr(hWnd, GWLP_USERDATA, (LONG_PTR)control);
		control->m_hWnd = hWnd;
		return 0;
	}
	case WM_ERASEBKGND:
		return 1;

	case WM_PAINT:
	{
		control->Paint(hWnd);
		return 0;
	}
	case WM_SIZE:
	{
		HDC hDC = GetDC(hWnd);

		SelectObject(hDC, control->hbmOldBitmap); DeleteObject(control->hbmOldBitmap);
		SelectObject(hDC, control->hbmBackBuffer); DeleteObject(control->hbmBackBuffer);

		control->hbmBackBuffer = CreateCompatibleBitmap(hDC, LOWORD(lp), HIWORD(lp));
		DeleteDC(hDC);

		return 0;
	}
	case WM_LBUTTONDOWN:
	{
		// Get mouse click position
		short mX, mY;
		mX = GET_X_LPARAM(lp);
		mY = GET_Y_LPARAM(lp);

		return 0;
	}
	case WM_LBUTTONUP:
	{
		short mX, mY;
		mX = GET_X_LPARAM(lp);
		mY = GET_Y_LPARAM(lp);

		InvalidateRect(hWnd, NULL, FALSE);

		return 0;
	}
	case WM_RBUTTONDOWN:
	{
		short mX, mY;
		mX = GET_X_LPARAM(lp);
		mY = GET_Y_LPARAM(lp);

		return 0;
	}
	case WM_RBUTTONUP:
	{
		return 0;
	}
	case WM_MOUSEMOVE:
	{
		// Get mouse click position
		short mX, mY;
		mX = GET_X_LPARAM(lp);
		mY = GET_Y_LPARAM(lp);

		return 0;
	}
	case WM_MOUSELEAVE:
	{

		InvalidateRect(hWnd, NULL, FALSE);

		//control->OnMouseUp(0, 0);
		return 0;
	}
	case WM_MOUSEWHEEL:
	{
		RECT rClient;
		GetClientRect(hWnd, &rClient);

		double wheel = (SHORT)-HIWORD(wp);

		return 0;
	}
	case WM_KILLFOCUS:
	{
		PostMessageW(GetParent(hWnd), WM_KILLFOCUS, NULL, NULL);
		//InvalidateRect(hWnd, NULL, TRUE);
		return 0;
	}
	case WM_SETFOCUS:
	{
		PostMessageW(GetParent(hWnd), WM_SETFOCUS, NULL, NULL);
		//InvalidateRect(hWnd, NULL, TRUE);
		return 0;
	}
	}

	return DefWindowProc(hWnd, msg, wp, lp);

}
