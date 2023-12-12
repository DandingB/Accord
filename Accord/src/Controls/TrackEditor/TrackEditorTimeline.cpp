#include "Controls/TrackEditor/TrackEditorTimeline.h"

BOOL TrackEditorTimeline::m_bIsRegistered = TrackEditorTimeline::RegisterWndClass();

TrackEditorTimeline::TrackEditorTimeline(HWND parent, std::wstring text, UINT x, UINT y, UINT width, UINT height)
{
	m_TrackEditorRef = nullptr;

	m_hWnd = CreateWindowW(TTEditor, text.c_str(), WS_VISIBLE | WS_CHILD | WS_TABSTOP, x, y, width, height, parent, NULL, NULL, this);
	SetWindowLongPtr(m_hWnd, GWLP_USERDATA, (LONG_PTR)this);

	hdcmem = CreateCompatibleDC(GetDC(m_hWnd));
	hbmBackBuffer = CreateCompatibleBitmap(GetDC(m_hWnd), width, height);
	hbmOldBitmap = NULL;

	m_bThumb = (HBITMAP)LoadImageA(GetModuleHandle(NULL), "resources//thumb.bmp", IMAGE_BITMAP, 0, 0, LR_LOADFROMFILE);
	m_bThumb_Dn = (HBITMAP)LoadImageA(GetModuleHandle(NULL), "resources//thumb_dn.bmp", IMAGE_BITMAP, 0, 0, LR_LOADFROMFILE);
}

TrackEditorTimeline::~TrackEditorTimeline()
{
	DeleteObject(m_bThumb);
	DeleteObject(m_bThumb_Dn);

	SelectObject(hdcmem, hbmOldBitmap); DeleteObject(hbmOldBitmap);
	SelectObject(hdcmem, hbmBackBuffer); DeleteObject(hbmBackBuffer);
	DeleteDC(hdcmem);
}

void TrackEditorTimeline::SetPosition(UINT x, UINT y, UINT width, UINT height)
{
}

void TrackEditorTimeline::PaintTimeline(HDC hDC, RECT* client, RECT* prcDirty, BOOL bErase)
{
	HBRUSH hBG1 = CreateSolidBrush(RGB(40, 40, 40));
	HBRUSH bLine = CreateSolidBrush(RGB(60, 60, 60));
	FillRect(hdcmem, prcDirty, hBG1);

	HFONT hFont = CreateFontW(14, 0, 0, 0, FW_DONTCARE, FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_OUTLINE_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, VARIABLE_PITCH, TEXT("Segoe UI"));
	SetBkMode(hDC, TRANSPARENT);
	SetTextColor(hDC, RGB(255, 255, 255));
	SelectObject(hDC, hFont);

	switch (Doc().m_TimeDisplay)
	{
	case TimeDisplay::DECIMAL:

		// Draw time display in decimal
		for (unsigned i = 0; i < Doc().m_TimeLength; i++)
		{
			double hPos = std::round(i * (1 / Doc().m_Zoom) - (Doc().m_HorzPos / Doc().m_Zoom));

			std::wstring bb = std::to_wstring(i / 60) + L":" + std::to_wstring(i % 60);

			RECT text = { hPos - 10, 2, hPos + 11, 22 };
			RECT textCropped; // Crop the line to dirtyRect for better performance
			bool intersect = IntersectRect(&textCropped, &text, prcDirty);

			if (Doc().m_Zoom < 0.02)
			{
				if (intersect)
					DrawText(hDC, bb.c_str(), -1, &text, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
			}
			if (Doc().m_Zoom > 0.02)
			{
				if (intersect && i % 60 == 0)
					DrawText(hDC, bb.c_str(), -1, &text, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
			}
		}

		break;

	case TimeDisplay::BEATS_AND_BARS:
	
		// Draw time display in beats and bars
		for (unsigned i = 0; i < (unsigned)Doc().m_BPM * (Doc().m_TimeLength / 60); i++)
		{
			int hPos = std::round((i / (Doc().m_BPM / 60.f)) * (1 / Doc().m_Zoom) - (Doc().m_HorzPos / Doc().m_Zoom));

			RECT text = { hPos - 10, 2, hPos + 11, 22 };
			RECT textCropped; // Crop the line to dirtyRect for better performance
			bool intersect = IntersectRect(&textCropped, &text, prcDirty);

			std::wstring bb = std::to_wstring(i / Doc().m_TimeSignatureNom) + L":" + std::to_wstring((i % Doc().m_TimeSignatureNom) + 1);

			if (Doc().m_Zoom < 0.01)
			{
				if (intersect)
					DrawText(hDC, bb.c_str(), -1, &text, DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_NOCLIP);
			}
			else
			{
				if ((i % Doc().m_TimeSignatureNom) == 0)
				{
					if (intersect)
						DrawText(hDC, bb.c_str(), -1, &text, DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_NOCLIP);
				}
			}
		}

		break;
	}


	BITMAP bitmap;
	HDC memdc = CreateCompatibleDC(hDC);
	GetObject(m_bThumb, sizeof(bitmap), &bitmap);

	int hPos = std::round(m_TrackEditorRef->m_PlayThumbPos * (1 / Doc().m_Zoom) - (Doc().m_HorzPos / Doc().m_Zoom));
	hPos -= bitmap.bmWidth / 2;

	//if (m_DragMoveThumb)
	//{
	//	SelectObject(memdc, m_bThumb_Dn);
	//	TransparentBlt(hDC, hPos, 0, bitmap.bmWidth, bitmap.bmHeight, memdc, 0, 0, bitmap.bmWidth, bitmap.bmHeight, RGB(0, 0, 0));
	//}
	//else
	//{
	//	SelectObject(memdc, m_bThumb);
	//	TransparentBlt(hDC, hPos, 0, bitmap.bmWidth, bitmap.bmHeight, memdc, 0, 0, bitmap.bmWidth, bitmap.bmHeight, RGB(0, 0, 0));
	//}

	DeleteDC(memdc);

	SelectObject(hDC, hFont); DeleteObject(hFont);
	SelectObject(hdcmem, hBG1); DeleteObject(hBG1);
	SelectObject(hdcmem, bLine); DeleteObject(bLine);
}

void TrackEditorTimeline::Paint(HWND hWnd)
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

void TrackEditorTimeline::Invalidate()
{
}

inline Document& TrackEditorTimeline::Doc()
{
	return m_TrackEditorRef->m_Document;
}

BOOL TrackEditorTimeline::RegisterWndClass()
{
	HCURSOR hCurTimeSelector = LoadCursorFromFileW(L"resources//time_selector.cur");

	WNDCLASS wc = { 0 };

	wc.style = CS_GLOBALCLASS;
	wc.lpfnWndProc = WndProc;
	wc.hCursor = hCurTimeSelector;
	wc.lpszClassName = TTEditor;

	return RegisterClass(&wc);
}

LRESULT CALLBACK TrackEditorTimeline::WndProc(HWND hWnd, UINT msg, WPARAM wp, LPARAM lp)
{
	// Get the class that the window handle sits on
	TrackEditorTimeline* control = (TrackEditorTimeline*)GetWindowLongPtr(hWnd, GWLP_USERDATA);

	switch (msg)
	{
	case WM_CREATE:
	{
		CREATESTRUCT* CrtStrPtr = (CREATESTRUCT*)lp;
		TrackEditorTimeline* control = (TrackEditorTimeline*)(CrtStrPtr->lpCreateParams);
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
	case WM_PRINTCLIENT:
	{
		/*RECT rc;
		GetClientRect(hWnd, &rc);
		control->Paint((HDC)wp, &rc, TRUE);*/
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
		SetFocus(control->m_TrackEditorRef->m_hWnd);
		SetCapture(hWnd);

		// Get mouse click position
		short mX, mY;
		mX = GET_X_LPARAM(lp);
		mY = GET_Y_LPARAM(lp);

		// StopRec playing
		control->m_TrackEditorRef->StopRec();

		float x = (float)mX * control->Doc().m_Zoom + control->Doc().m_HorzPos;
		if (x < 0) x = 0;

		control->m_TrackEditorRef->m_PlayThumbPos = x;
		control->m_DragMoveThumb = true;

		InvalidateRect(hWnd, NULL, FALSE);
		InvalidateRect(control->m_TrackEditorRef->m_hWnd, NULL, FALSE);

		control->m_TrackEditorRef->m_TimeEditRef->SetTime(control->m_TrackEditorRef->m_PlayThumbPos, control->m_TrackEditorRef->m_Recording);

		return 0;
	}
	case WM_LBUTTONUP:
	{
		short mX, mY;
		mX = GET_X_LPARAM(lp);
		mY = GET_Y_LPARAM(lp);

		ReleaseCapture();

		control->m_DragMoveThumb = false;
		control->m_mLastPosX = 0;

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

		if (control->m_DragMoveThumb)
		{
			//short mXDiff = mX - control->m_mLastPosX;
			float x = (float)mX * control->Doc().m_Zoom + control->Doc().m_HorzPos;

			if (x < 0)
				x = 0;

			control->m_TrackEditorRef->m_PlayThumbPos = x;
			InvalidateRect(hWnd, NULL, FALSE);

			double x2 = std::round((control->m_TrackEditorRef->m_PlayThumbPos - control->Doc().m_HorzPos) / control->Doc().m_Zoom);
			RECT rThumb = { x2 - 40, 0, x2 + 40, 2000 };


			InvalidateRect(hWnd, NULL, FALSE);
			InvalidateRect(control->m_TrackEditorRef->m_hWnd, NULL, FALSE);

			//InvalidateRect(hWnd, &rThumb, FALSE);
			//InvalidateRect(control->m_TrackEditorRef->m_hWnd, &rThumb, FALSE);

			control->m_TrackEditorRef->m_TimeEditRef->SetTime(control->m_TrackEditorRef->m_PlayThumbPos, control->m_TrackEditorRef->m_Recording);


			control->m_mLastPosX = mX;
		}
		return 0;
	}
	case WM_MOUSEWHEEL:
	{
		RECT rClient;
		GetClientRect(hWnd, &rClient);

		//double wheel = (SHORT)-HIWORD(wp);

		return 0;
	}
	case WM_CAPTURECHANGED:
	{

		control->m_DragMoveThumb = false;
		control->m_mLastPosX = 0;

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
