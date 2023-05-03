#include "ScrollBar.h"

BOOL ScrollBar::m_bIsRegistered = ScrollBar::RegisterWndClass();

ScrollBar::ScrollBar(HWND parent, UINT x, UINT y, UINT width, UINT height)
{
	m_hWnd = CreateWindowW(SCROLL_CLASS, NULL, WS_VISIBLE | WS_CHILD | WS_TABSTOP, x, y, width, height, parent, NULL, NULL, this);
}

ScrollBar::~ScrollBar()
{
}

void ScrollBar::SetPosition(UINT x, UINT y, UINT width, UINT height)
{
	SetWindowPos(m_hWnd, NULL, x, y, width, height, NULL);
}

void ScrollBar::SetScrollWindow(HWND hWnd)
{
	m_ScrollWnd = hWnd;
}

RECT ScrollBar::GetThumbRect()
{
	RECT rBar;
	RECT rThumb;
	GetClientRect(m_hWnd, &rBar);

	rThumb = rBar;

	rThumb.left += 2;
	rThumb.right -= 2;

	// Calculate scrollbar thumb metrics
	UINT thumbPos = (((float)nPos - (float)nMin) / ((float)nMax - (float)nMin)) * (rBar.bottom - rBar.top);
	UINT thumbLen = ((float)nPage / ((float)nMax - (float)nMin)) * (rBar.bottom - rBar.top);

	rThumb.top = thumbPos;
	rThumb.bottom = thumbPos + thumbLen;

	return rThumb;
}

void ScrollBar::Scroll(int delta)
{
	if (nPage >= nMax - nMin)
	{
		nPos = nMin;
		return;
	}

	nPos += delta;

	if (nPos < nMin)
		nPos = nMin;
	if (nPos > nMax - nPage)
		nPos = nMax - nPage;

	InvalidateRect(m_hWnd, NULL, FALSE);

	SendMessage(m_ScrollWnd, WM_VSCROLL, nPos << 16, NULL);
}

BOOL ScrollBar::RegisterWndClass()
{
	WNDCLASS wc = { 0 };

	wc.style = CS_GLOBALCLASS;
	wc.lpfnWndProc = WndProc;
	wc.hCursor = LoadCursor(NULL, IDC_ARROW);
	wc.lpszClassName = SCROLL_CLASS;

	return RegisterClass(&wc);
}

void ScrollBar::Paint(ScrollBar* scrollbar, HDC hDC, RECT* prcDirty, BOOL bErase)
{
	HBRUSH brush = CreateSolidBrush(RGB(25, 25, 25));
	HBRUSH hBrushNormal = CreateSolidBrush(RGB(70, 70, 70));
	HBRUSH hBrushOver = CreateSolidBrush(RGB(90, 90, 90));
	HBRUSH hBrushDrag = CreateSolidBrush(RGB(100, 100, 100));
	FillRect(hDC, prcDirty, brush);
	SelectObject(hDC, brush); DeleteObject(brush);


	RECT rThumb = scrollbar->GetThumbRect();

	if (scrollbar->m_bDragging)
		FillRect(hDC, &rThumb, hBrushDrag);
	else if (scrollbar->mOver)
		FillRect(hDC, &rThumb, hBrushOver);
	else
		FillRect(hDC, &rThumb, hBrushNormal);

	SelectObject(hDC, hBrushNormal); DeleteObject(hBrushNormal);
	SelectObject(hDC, hBrushOver); DeleteObject(hBrushOver);
	SelectObject(hDC, hBrushDrag); DeleteObject(hBrushDrag);
}
LRESULT CALLBACK ScrollBar::WndProc(HWND hWnd, UINT msg, WPARAM wp, LPARAM lp)
{
	// Get the class that the window handler sits on
	ScrollBar* scrollbar = (ScrollBar*)GetWindowLongPtr(hWnd, GWLP_USERDATA);

	switch (msg)
	{
	case WM_CREATE:
	{
		CREATESTRUCT* CrtStrPtr = (CREATESTRUCT*)lp;
		ScrollBar* scroll = (ScrollBar*)(CrtStrPtr->lpCreateParams);
		SetWindowLongPtr(hWnd, GWLP_USERDATA, (LONG_PTR)scroll);

		return 0;
	}
	case WM_ERASEBKGND:
		return TRUE;
	case WM_PAINT:
	{
		PAINTSTRUCT ps;
		BeginPaint(hWnd, &ps);
		Paint(scrollbar, ps.hdc, &ps.rcPaint, ps.fErase);
		EndPaint(hWnd, &ps);
		return 0;
	}
	case WM_SIZE:
	{
		if (scrollbar->nMax - scrollbar->nMin < scrollbar->nPage)
			ShowWindow(hWnd, false);
		else
			ShowWindow(hWnd, true);

		if (scrollbar->nPos <= scrollbar->nMin)
			scrollbar->nPos = scrollbar->nMin;
		if (scrollbar->nPos >= scrollbar->nMax - scrollbar->nPage)
			scrollbar->nPos = scrollbar->nMax - scrollbar->nPage;

		if (scrollbar->nPage >= scrollbar->nMax - scrollbar->nMin)
		{
			scrollbar->nPos = scrollbar->nMin;
			return 0;
		}

		InvalidateRect(hWnd, NULL, TRUE);
		return 0;
	}
	case WM_MOUSEMOVE:
	{
		RECT rThumb = scrollbar->GetThumbRect();
		// Mouse coords
		POINT pt = { GET_X_LPARAM(lp), GET_Y_LPARAM(lp) };

		if (scrollbar->m_bDragging)
		{
			if (scrollbar->nPage >= scrollbar->nMax - scrollbar->nMin)
			{
				scrollbar->nPos = scrollbar->nMin;
				return 0;
			}

			float thumbRatio = (float)scrollbar->nPage / ((float)scrollbar->nMax - (float)scrollbar->nMin);
			float posAdd = (pt.y - scrollbar->m_lastPos.y) / thumbRatio;

			scrollbar->nPos += (int)posAdd;
			scrollbar->m_lastPos = pt;

			if (scrollbar->nPos < scrollbar->nMin)
				scrollbar->nPos = scrollbar->nMin;
			if (scrollbar->nPos > scrollbar->nMax - scrollbar->nPage)
				scrollbar->nPos = scrollbar->nMax - scrollbar->nPage;

			InvalidateRect(hWnd, &rThumb, FALSE);

			SendMessage(scrollbar->m_ScrollWnd, WM_VSCROLL, scrollbar->nPos << 16, NULL);

			return 0;
		}

		//if (pt.y > rThumb.top && pt.y < rThumb.bottom && pt.x > rThumb.left && pt.x < rThumb.right)
		//{
		//	scrollbar->mOver = true;
		//	InvalidateRect(hWnd, NULL, TRUE);
		//}
		//else
		//{
		//	scrollbar->mOver = false;
		//	InvalidateRect(hWnd, NULL, TRUE);
		//}
		return 0;
	}
	case WM_MOUSELEAVE:
	{
		scrollbar->mOver = false;
		InvalidateRect(hWnd, NULL, TRUE);
		return 0;
	}
	case WM_LBUTTONDOWN:
	{
		SetFocus(hWnd);
		SetCapture(hWnd);

		RECT rThumb = scrollbar->GetThumbRect();
		// Mouse coords
		POINT pt = { GET_X_LPARAM(lp), GET_Y_LPARAM(lp) };

		if (pt.y > rThumb.top && pt.y < rThumb.bottom && pt.x > rThumb.left && pt.x < rThumb.right)
		{
			scrollbar->m_lastPos = pt;
			scrollbar->m_bDragging = true;
			InvalidateRect(hWnd, NULL, TRUE);
		}
		return 0;
	}
	case WM_LBUTTONUP:
	{
		ReleaseCapture();
		scrollbar->m_bDragging = false;
		InvalidateRect(hWnd, NULL, TRUE);
		return 0;
	}
	case WM_MOUSEWHEEL:
	{
		//CustomMouseWheel(pData, (SHORT)HIWORD(wParam));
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
