#include "Textbox.h"

BOOL Textbox::m_bIsRegistered = Textbox::RegisterWndClass();

BOOL Textbox::RegisterWndClass()
{
	WNDCLASS wc = { 0 };

	wc.style = CS_GLOBALCLASS | CS_HREDRAW | CS_VREDRAW;
	wc.lpfnWndProc = WndProc;
	wc.hCursor = LoadCursor(NULL, IDC_IBEAM);
	wc.lpszClassName = CTRLCLASS_TEXTBOX;

	return RegisterClass(&wc);
}

void Textbox::Paint(HWND hwnd, TextboxData data)
{
	PAINTSTRUCT ps;
	HDC hdc;
	RECT rect, selRect;
	GetClientRect(hwnd, &rect);

	hdc = BeginPaint(hwnd, &ps);

	HFONT hFont = CreateFontW(16, 0, 0, 0, FW_DONTCARE, FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_OUTLINE_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, VARIABLE_PITCH, TEXT("Segoe UI"));
	SelectObject(hdc, hFont);

	if (GetFocus() == hwnd)
	{
		HBRUSH brush1 = CreateSolidBrush(RGB(20, 20, 20));
		FillRect(hdc, &rect, brush1);
		DeleteObject(brush1);

		HBRUSH brush = CreateSolidBrush(RGB(0, 122, 204));
		FrameRect(hdc, &rect, brush);
		DeleteObject(brush);
	}
	else
	{
		HBRUSH brush1 = CreateSolidBrush(RGB(50, 50, 50));
		FillRect(hdc, &rect, brush1);
		DeleteObject(brush1);

		HBRUSH brush = CreateSolidBrush(RGB(80, 80, 80));
		FrameRect(hdc, &rect, brush);
		DeleteObject(brush);
	}

	SetTextColor(hdc, RGB(255, 255, 255));
	SetBkMode(hdc, TRANSPARENT);

	InflateRect(&rect, -1, -1);
	selRect = rect;

	if (data.cursor != 0)
	{
		DrawText(hdc, data.text.c_str(), data.cursor, &rect, DT_SINGLELINE | DT_VCENTER | DT_CALCRECT);
		SetCaretPos(rect.right, rect.top + 1);
		selRect.right = rect.right;
	}
	else
	{
		SetCaretPos(rect.left, rect.top + 1);
		selRect.right = rect.left;
	}

	if (data.cursor != data.select)
	{
		InflateRect(&selRect, -1, -1);

		if (data.select != 0)
		{
			DrawText(hdc, data.text.c_str(), data.select, &rect, DT_SINGLELINE | DT_VCENTER | DT_CALCRECT);
			selRect.left = rect.right;
			HBRUSH selbrush = CreateSolidBrush(RGB(0, 122, 204));
			FillRect(hdc, &selRect, selbrush);
			DeleteObject(selbrush);
		}
		else
		{
			selRect.left = rect.left;
			HBRUSH selbrush = CreateSolidBrush(RGB(0, 122, 204));
			FillRect(hdc, &selRect, selbrush);
			DeleteObject(selbrush);
		}
	}

	GetClientRect(hwnd, &rect);
	InflateRect(&rect, -1, -1);
	DrawText(hdc, data.text.c_str(), -1, &rect, DT_SINGLELINE | DT_VCENTER);

	DeleteObject(hFont);
	EndPaint(hwnd, &ps);
}

int Textbox::GetCharFromPoint(POINT pt, std::wstring str, HWND hWnd)
{
	if (pt.x > 10000)
		return 0;

	// Create a compatible device context for the font
	HDC hdc = GetDC(hWnd);

	HFONT hFont = CreateFontW(16, 0, 0, 0, FW_DONTCARE, FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_OUTLINE_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, VARIABLE_PITCH, TEXT("Segoe UI"));
	SelectObject(hdc, hFont);

	// Loop through the characters to find the one closest to the mouse position
	int charIndex = 0;
	int x = 0;
	for (int i = 0; i < str.size(); i++)
	{
		std::wstring ws = str.substr(i, 1);

		SIZE charSize;
		GetTextExtentPoint32(hdc, ws.c_str(), 1, &charSize);

		int charWidth = charSize.cx;
		if (ws[0] == '\t') 
			charWidth = 4 * charSize.cx;

		if (x + charWidth / 2 > pt.x) 
			break;

		x += charWidth;
		charIndex++;
	}

	// Cleanup
	SelectObject(hdc, hFont);
	ReleaseDC(hWnd, hdc);

	return charIndex;
}

LRESULT CALLBACK Textbox::WndProc(HWND hWnd, UINT msg, WPARAM wp, LPARAM lp)
{
	LONG_PTR lpUserData = GetWindowLongPtr(hWnd, GWLP_USERDATA);
	TextboxData* data = (TextboxData*)lpUserData;

	switch (msg)
	{
	case WM_CREATE:
	{
		CREATESTRUCT* CrtStrPtr = (CREATESTRUCT*)lp;
		
		TextboxData* txt = new TextboxData;
		txt->cursor = 0;
		txt->text = std::wstring(CrtStrPtr->lpszName);

		SetWindowLongPtr(hWnd, GWLP_USERDATA, (LONG_PTR)txt);

		return 0;
	}
	case WM_DESTROY:
	{
		delete data;
		return 0;
	}
	case WM_ERASEBKGND:
	{
		return TRUE;
	}
	case WM_PAINT:
	{
		Paint(hWnd, *data);
		return 0;
	}
	case WM_KEYDOWN:
	{
		switch (wp)
		{
		case 'V':
			if (0x8000 & GetKeyState(VK_CONTROL))
			{
				//HANDLE h;
				//wchar_t* cb;
				//int len, slen;

				//OpenClipboard(NULL);
				//h = GetClipboardData(CF_UNICODETEXT);

				//cb = (wchar_t*)GlobalLock(h);

				//if (cb)
				//{
				//	//memcpy(buf + (cursor + len) * sizeof(wchar_t), buf + cursor * sizeof(wchar_t), (slen - cursor) * sizeof(wchar_t));
				//	//memcpy(buf + cursor * sizeof(wchar_t), cb, len * sizeof(wchar_t));
				//}

				//GlobalUnlock(h);
				//CloseClipboard();
			}
			break;

		case VK_RIGHT:
			data->cursor++;
			if (data->cursor > data->text.size())
				data->cursor--;

			if (!(GetKeyState(VK_SHIFT) & 0x8000))
				data->select = data->cursor;

			InvalidateRect(hWnd, NULL, TRUE);
			break;

		case VK_TAB:
			PostMessageW(GetParent(hWnd), WM_NEXTDLGCTL, GetKeyState(VK_SHIFT) & 0x8000, FALSE);
			break;

		case VK_LEFT:
			data->cursor--;
			if (data->cursor < 0)
				data->cursor = 0;

			if (!(GetKeyState(VK_SHIFT) & 0x8000))
				data->select = data->cursor;

			InvalidateRect(hWnd, NULL, TRUE);
			break;
		}

		SetWindowText(hWnd, data->text.c_str());

		break;
	}
	case WM_CHAR:
	{
		// If multiple chars are marked, remove them first
		if (data->cursor != data->select)
		{
			if (data->cursor < data->select)
				data->text.erase(data->text.begin() + data->cursor, data->text.begin() + data->select);
			else
				data->text.erase(data->text.begin() + data->select, data->text.begin() + data->cursor);
		}

		if (wp < VK_SPACE)
		{
			if (wp == VK_BACK) // Backspace
			{
				if (data->cursor != 0 and data->cursor == data->select)
				{
					data->text.erase(data->text.begin() + data->cursor - 1);
					data->cursor--;
					
				}
			}
			goto skipInsert;
			return 0;
		}
		// Insert character at cursor
		data->text.insert(data->text.begin() + data->cursor, (WCHAR)wp);
		data->cursor += 1;
		data->select += 1;

		skipInsert:
		data->select = std::min(data->cursor, data->select);
		data->cursor = data->select;

		SetWindowText(hWnd, data->text.c_str());
		InvalidateRect(hWnd, NULL, TRUE);

		return 0;
	}
	case WM_LBUTTONDOWN:
	{
		SetFocus(hWnd);
		SetCapture(hWnd);
		
		POINT mousePos; // the mouse position
		mousePos.x = LOWORD(lp);
		mousePos.y = HIWORD(lp);

		int charIndex = GetCharFromPoint(mousePos, data->text, hWnd);
		data->cursor = charIndex;
		data->select = charIndex;

		data->selecting = true;

		InvalidateRect(hWnd, NULL, TRUE);
		return 0;
	}
	case WM_LBUTTONUP:
	{
		ReleaseCapture();
		data->selecting = false;

		InvalidateRect(hWnd, NULL, TRUE);
		return 0;
	}
	case WM_MOUSELEAVE:
	{
		InvalidateRect(hWnd, NULL, TRUE);
		return 0;
	}
	case WM_MOUSEMOVE:
	{
		if (data->selecting)
		{
			POINT mousePos; // the mouse position
			mousePos.x = LOWORD(lp);
			mousePos.y = HIWORD(lp);

			int charIndex = GetCharFromPoint(mousePos, data->text, hWnd);
			data->cursor = charIndex;

			//std::wstring test = L"cursor: " + std::to_wstring(data->cursor) + L"  select: " + std::to_wstring(data->select) + L"\n";
			//OutputDebugString(test.c_str());

			if (data->lastcursor != data->cursor)	
				InvalidateRect(hWnd, NULL, TRUE);

			data->lastcursor = data->cursor;
		}

		return 0;
	}
	case WM_CAPTURECHANGED:
	{
		data->selecting = false;
		return 0;
	}
	case WM_KILLFOCUS:
	{
		HideCaret(hWnd);
		DestroyCaret();

		data->cursor = 0;
		data->select = 0;

		PostMessageW(GetParent(hWnd), WM_KILLFOCUS, NULL, NULL);
		InvalidateRect(hWnd, NULL, TRUE);
		return 0;
	}
	case WM_SETFOCUS:
	{
		RECT r;
		GetClientRect(hWnd, &r);
		// Create a solid black caret. 
		CreateCaret(hWnd, (HBITMAP)NULL, 1, r.bottom - r.top - 4);
		ShowCaret(hWnd);

		PostMessageW(GetParent(hWnd), WM_SETFOCUS, NULL, NULL);
		InvalidateRect(hWnd, NULL, TRUE);
		return 0;
	}
	}

	return DefWindowProc(hWnd, msg, wp, lp);

}
