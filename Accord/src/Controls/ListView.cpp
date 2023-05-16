#include "ListView.h"

BOOL ListView::m_bIsRegistered = ListView::RegisterWndClass();

ListView::ListView(HWND parent, std::wstring text, UINT x, UINT y, UINT width, UINT height, ScrollBar* scrollctrl)
{
	m_Scrollbar = scrollctrl;
	// acceptDrag ? WS_EX_ACCEPTFILES : NULL
	//m_hWnd = CreateWindowW(LIST_CLASS, text.c_str(), WS_VISIBLE | WS_CHILD | WS_TABSTOP, x, y, width, height, parent, NULL, NULL, this);
	m_hWnd = CreateWindowEx(NULL, LIST_CLASS, text.c_str(), WS_VISIBLE | WS_CHILD | WS_TABSTOP, x, y, width, height, parent, NULL, NULL, this);
	SetWindowLongPtr(m_hWnd, GWLP_USERDATA, (LONG_PTR)this);

	m_Scrollbar->SetScrollWindow(m_hWnd);
	m_Scrollbar->nMin = 0;
	m_Scrollbar->nMax = (int)m_Items.size() * ITEM_HEIGHT;
}

ListView::~ListView()
{
}

void ListView::SetPosition(UINT x, UINT y, UINT width, UINT height)
{
	SetWindowPos(m_hWnd, NULL, x, y, width, height, NULL);
}

void ListView::AddItem(Item item)
{
	m_Items.push_back(item);
	m_Scrollbar->nMin = 0;
	m_Scrollbar->nMax = (int)m_Items.size() * ITEM_HEIGHT;
	InvalidateRect(m_hWnd, NULL, TRUE);
}

void ListView::Clear()
{
	m_Items.clear();
	m_Scrollbar->nMin = 0;
	m_Scrollbar->nMax = (int)m_Items.size() * ITEM_HEIGHT;
	InvalidateRect(m_hWnd, NULL, TRUE);
}

BOOL ListView::RegisterWndClass()
{
	WNDCLASS wc = { 0 };

	wc.style = CS_GLOBALCLASS;
	wc.lpfnWndProc = WndProc;
	wc.hCursor = LoadCursor(NULL, IDC_ARROW);
	wc.lpszClassName = LIST_CLASS;

	return RegisterClass(&wc);
}

void ListView::Paint(ListView* listview, HDC hDC, RECT* prcDirty, BOOL bErase)
{
	//int nPosHorz = GetScrollPos(listview->m_hWnd, SB_HORZ);
	int nPosVert = listview->nScrollPos;

	RECT rClient;
	RECT rHeader;
	GetClientRect(listview->m_hWnd, &rClient);
		
	HBRUSH brush = CreateSolidBrush(RGB(28, 28, 28));
	HBRUSH hNormalBrushA = CreateSolidBrush(RGB(30, 30, 30));
	HBRUSH hNormalBrushB = CreateSolidBrush(RGB(33, 33, 33));
	HBRUSH hNormalBrushSel = CreateSolidBrush(RGB(80, 80, 80));

	HFONT hFont = CreateFontW(16, 0, 0, 0, FW_DONTCARE, FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_OUTLINE_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, VARIABLE_PITCH, TEXT("Segoe UI"));
	SetBkMode(hDC, TRANSPARENT);
	SetTextColor(hDC, RGB(230, 230, 230));

	HBRUSH hBackbrush = CreateSolidBrush(RGB(30, 30, 30));
	FillRect(hDC, prcDirty, hBackbrush);
	DeleteObject(hBackbrush);

	for (int i = 0; i < listview->m_Items.size(); i++)
	{
		RECT rect;
		rect.left = rClient.left;
		rect.right = rClient.right;
		rect.top = i * ITEM_HEIGHT - nPosVert + HEADER_HEIGHT;
		rect.bottom = rect.top + ITEM_HEIGHT;

		FillRect(hDC, &rect, (i % 2 == 0 ? hNormalBrushA : hNormalBrushB));

		if (i == listview->selectedItem)
		{
			FillRect(hDC, &rect, hNormalBrushSel);
		}

		unsigned int position = 0;
		for (int iC = 0; iC < listview->m_Columns.size(); iC++)
		{
			rect.left = position;
			rect.right = position + listview->m_Columns[iC].size;

			InflateRect(&rect, -5, 0);
			SelectObject(hDC, hFont);
			DrawText(hDC, listview->m_Items[i].subitems[iC].c_str(), -1, &rect, DT_LEFT | DT_VCENTER | DT_SINGLELINE);

			position += listview->m_Columns[iC].size;
		}

		if (rect.bottom > prcDirty->bottom)
			break;

	}


	// Clear header.
	rHeader.left = rClient.left;
	rHeader.right = rClient.right;
	rHeader.top = 0;
	rHeader.bottom = HEADER_HEIGHT;

	hBackbrush = CreateSolidBrush(RGB(45, 45, 45));
	FillRect(hDC, &rHeader, hBackbrush);
	DeleteObject(hBackbrush);

	// Iterate through columns and draw them.
	unsigned int position = 0;
	for (int i = 0; i < listview->m_Columns.size(); i++)
	{
		rHeader.left = position;
		rHeader.right = position + listview->m_Columns[i].size;
		rHeader.top = 0;
		rHeader.bottom = HEADER_HEIGHT;

		RECT rDragger = rHeader;
		rDragger.left = rDragger.right - 1;
		rDragger.top += 6;
		rDragger.bottom -= 6;

		hBackbrush = CreateSolidBrush(RGB(60, 60, 60));
		//rHeader.top = rHeader.bottom - 1;
		FrameRect(hDC, &rDragger, hBackbrush);
		DeleteObject(hBackbrush);


		InflateRect(&rHeader, -5, -2);
		SetTextColor(hDC, RGB(170, 170, 170));
		SelectObject(hDC, hFont);
		DrawTextW(hDC, listview->m_Columns[i].text.c_str(), -1, &rHeader, DT_LEFT | DT_VCENTER | DT_SINGLELINE);


		position += listview->m_Columns[i].size;
	}


	SelectObject(hDC, hBackbrush); DeleteObject(hBackbrush);
	SelectObject(hDC, hFont); DeleteObject(hFont);
	SelectObject(hDC, hNormalBrushA); DeleteObject(hNormalBrushA);
	SelectObject(hDC, hNormalBrushB); DeleteObject(hNormalBrushB);
	SelectObject(hDC, hNormalBrushSel); DeleteObject(hNormalBrushSel);
	SelectObject(hDC, brush); DeleteObject(brush);
}

void ListView::OnSize(ListView* listview, HWND hWnd, UINT uWidth, UINT uHeight)
{
	listview->nPage = uHeight - HEADER_HEIGHT;

	int nOldPos;
	int dx, dy;
	RECT rcBody;

	nOldPos = listview->nScrollPos;
	listview->nScrollPos = listview->m_Scrollbar->nPos;

	GetClientRect(hWnd, &rcBody);
	dx = 0;
	dy = nOldPos - listview->m_Scrollbar->nPos;
	rcBody.top = HEADER_HEIGHT;

	ScrollWindow(hWnd, 0, dy, &rcBody, &rcBody);

	if (dy != 0)
		RedrawWindow(hWnd, 0, 0, RDW_INVALIDATE | RDW_NOCHILDREN);

}

void ListView::OnScroll(ListView* listview, HWND hWnd, int nPos, bool isVertical)
{
	int nOldPos;
	int dx, dy;
	RECT rcBody;

	nOldPos = listview->nScrollPos;
	listview->nScrollPos = nPos;
	GetClientRect(hWnd, &rcBody);
	if (isVertical) {
		dx = 0;
		dy = nOldPos - nPos;
		rcBody.top = HEADER_HEIGHT;
	}
	else {
		dx = nOldPos - nPos;
		dy = 0;
		rcBody.top = HEADER_HEIGHT;
	}

	ScrollWindow(hWnd, dx, dy, &rcBody, &rcBody);
}

LRESULT CALLBACK ListView::WndProc(HWND hWnd, UINT msg, WPARAM wp, LPARAM lp)
{
	// Get the class that the window handle sits on
	ListView* listview = (ListView*)GetWindowLongPtr(hWnd, GWLP_USERDATA);

	switch (msg)
	{
	case WM_CREATE:
	{
		CREATESTRUCT* CrtStrPtr = (CREATESTRUCT*)lp;
		ListView* control = (ListView*)(CrtStrPtr->lpCreateParams);
		SetWindowLongPtr(hWnd, GWLP_USERDATA, (LONG_PTR)control);

		return 0;
	}
	case WM_DESTROY:
	{
		RevokeDragDrop(hWnd);
		break;
	}
	case WM_ERASEBKGND:
		return FALSE; 

	case WM_PAINT:
	{
		PAINTSTRUCT ps;
		BeginPaint(hWnd, &ps);
		Paint(listview, ps.hdc, &ps.rcPaint, ps.fErase);
		EndPaint(hWnd, &ps);
		return 0;
	}
	case WM_PRINTCLIENT:
	{
		RECT rc;
		GetClientRect(hWnd, &rc);
		Paint(listview, (HDC)wp, &rc, TRUE);
		return 0;
	}
	case WM_VSCROLL:
	case WM_HSCROLL:
	{
		OnScroll(listview, hWnd, HIWORD(wp), true);
		return 0;
	}
	case WM_SIZE:
	{
		OnSize(listview, hWnd, LOWORD(lp), HIWORD(lp));
		return 0;
	}
	case WM_LBUTTONDOWN:
	{
		SetFocus(hWnd);

		RECT rClient;
		GetClientRect(hWnd, &rClient);

		POINT pt = { GET_X_LPARAM(lp), GET_Y_LPARAM(lp) };

		//int nPosHorz = GetScrollPos(hWnd, SB_HORZ);
		int nPosVert = listview->nScrollPos;

		// Invalidate current item
		RECT rect;
		rect.top = listview->selectedItem * ITEM_HEIGHT - nPosVert + HEADER_HEIGHT;
		rect.bottom = rect.top + ITEM_HEIGHT;
		rect.left = rClient.left;
		rect.right = rClient.right;
		InflateRect(&rect, 1, 1); 
		InvalidateRect(hWnd, &rect, TRUE);

		// Get selected item from mouse pointer
		listview->selectedItem = (pt.y + nPosVert - HEADER_HEIGHT) / ITEM_HEIGHT;

		// Invalidate new item
		rect.top = listview->selectedItem * ITEM_HEIGHT - nPosVert + HEADER_HEIGHT;
		rect.bottom = rect.top + ITEM_HEIGHT;
		rect.left = rClient.left;
		rect.right = rClient.right;
		InflateRect(&rect, 1, 1);
		InvalidateRect(hWnd, &rect, TRUE);

		if (listview->selectedItem > -1 and listview->selectedItem < listview->m_Items.size())
			listview->m_ItemDragCallback();

		return 0;
	}
	case WM_LBUTTONUP:
	{
		//InvalidateRect(hWnd, NULL, TRUE);
		return 0;
	}
	case WM_MOUSELEAVE:
	{
		//InvalidateRect(hWnd, NULL, TRUE);
		return 0;
	}
	case WM_MOUSEWHEEL:
	{

		listview->m_Scrollbar->Scroll(((SHORT)-HIWORD(wp))/10);
		return 0;
	}
	case WM_DROPFILES:
	{
		TCHAR szName[MAX_PATH];
		HDROP hDrop = (HDROP)wp;

		int count = DragQueryFile(hDrop, 0xFFFFFFFF, szName, MAX_PATH);

		for (int i = 0; i < count; i++)
		{
			DragQueryFile(hDrop, i, szName, MAX_PATH);

			std::wstring test(&szName[0]); //convert to wstring

			//listview->m_FileDropCallback(test);
		}
		DragFinish(hDrop);

		break;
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
