#include "EffectStackEditor.h"

BOOL EffectStackEditor::m_bIsRegistered = EffectStackEditor::RegisterWndClass();

BOOL EffectStackEditor::RegisterWndClass()
{
	WNDCLASS wc = { 0 };

	wc.style = CS_GLOBALCLASS | CS_DBLCLKS;
	wc.lpfnWndProc = WndProc;
	wc.hCursor = NULL;
	wc.lpszClassName = EFFECTSTACKEDIT_CLASS;

	return RegisterClass(&wc);
}

EffectStackEditor::EffectStackEditor(HWND parent, std::wstring text, UINT x, UINT y, UINT width, UINT height)
{
	m_hWnd = CreateWindowEx(NULL, EFFECTSTACKEDIT_CLASS, text.c_str(), WS_VISIBLE | WS_CHILD | WS_TABSTOP, x, y, width, height, parent, NULL, NULL, this);

	hdcmem = CreateCompatibleDC(GetDC(m_hWnd));
	hbmBackBuffer = CreateCompatibleBitmap(GetDC(m_hWnd), width, height);
	hbmOldBitmap = NULL;

	m_Arrow = (HBITMAP)LoadImageA(GetModuleHandle(NULL), "resources//EffectArrow.bmp", IMAGE_BITMAP, 0, 0, LR_LOADFROMFILE);

}

EffectStackEditor::~EffectStackEditor()
{
	DeleteObject(m_Arrow);

	HDC hDC = GetDC(m_hWnd);
	SelectObject(hDC, hbmOldBitmap); DeleteObject(hbmOldBitmap);
	SelectObject(hDC, hbmBackBuffer); DeleteObject(hbmBackBuffer);
	DeleteDC(hdcmem);
	DeleteDC(hDC);

	UnregisterClass(EFFECTSTACKEDIT_CLASS, GetModuleHandle(NULL));
}

void EffectStackEditor::PaintEffects(HDC hDC, RECT dirty)
{
	RECT rClient;
	GetClientRect(m_hWnd, &rClient);

	HBRUSH hBG = CreateSolidBrush(RGB(30, 30, 30));
	HBRUSH hEffect = CreateSolidBrush(RGB(50, 50, 50));
	HBRUSH hEffectSel = CreateSolidBrush(RGB(80, 80, 80));

	HFONT hFont = CreateFontW(14, 0, 0, 0, FW_DONTCARE, FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_OUTLINE_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, VARIABLE_PITCH, TEXT("Segoe UI"));
	SetBkMode(hDC, TRANSPARENT);
	SetTextColor(hDC, RGB(200, 200, 200));
	SelectObject(hDC, hFont);

	FillRect(hDC, &dirty, hBG);

	int selTrack = GetDoc().m_SelTrack;
	if (selTrack >= 0 and selTrack < GetDoc().m_Tracks.size())
	{
		int spacing = 32;
		int horzPos = spacing;
		for (int i = 0; i < GetDoc().m_Tracks[selTrack].m_Effects.size(); i++)
		{
			Effect* effect = GetDoc().m_Tracks[selTrack].m_Effects[i];
			RECT rEffect = { horzPos, (rClient.bottom / 2) - (100 / 2), horzPos + 100, (rClient.bottom / 2) + (100 / 2) };
			RECT rText = { rEffect.left + 5, rEffect.top, rEffect.right - 5, rEffect.top + 20 };

			FillRect(hDC, &rEffect, i == m_SelEffect ? hEffectSel : hEffect);
			DrawTextW(hDC, effect->m_Name.c_str(), -1, &rText, DT_VCENTER | DT_SINGLELINE);



			BITMAP bitmap;
			HDC memdc = CreateCompatibleDC(hDC);
			GetObject(m_Arrow, sizeof(bitmap), &bitmap);

			SelectObject(memdc, m_Arrow);
			TransparentBlt(hDC, horzPos + 100, (rClient.bottom/2) - (bitmap.bmHeight/2), bitmap.bmWidth, bitmap.bmHeight, memdc, 0, 0, bitmap.bmWidth, bitmap.bmHeight, RGB(0, 0, 0));
			DeleteDC(memdc);

			horzPos += 100 + spacing;
		}
	}
	else
	{
		RECT rText = { rClient.left, rClient.top, rClient.right, rClient.bottom };
		DrawTextW(hDC, L"Select a track.", -1, &rText, DT_VCENTER | DT_CENTER | DT_SINGLELINE);
	}

	SelectObject(hDC, hFont); DeleteObject(hFont);
	SelectObject(hDC, hEffectSel); DeleteObject(hEffectSel);
	SelectObject(hDC, hEffect); DeleteObject(hEffect);
	SelectObject(hDC, hBG); DeleteObject(hBG);

}

void EffectStackEditor::Paint(HWND hWnd)
{
	RECT rClient;
	GetClientRect(m_hWnd, &rClient);

	PAINTSTRUCT ps;
	BeginPaint(hWnd, &ps);
	HDC hDC = ps.hdc;

	// Select backbuffer
	hbmOldBitmap = (HBITMAP)SelectObject(hdcmem, hbmBackBuffer);

	PaintEffects(hdcmem, ps.rcPaint);
	BitBlt(hDC, 0, 0, rClient.right, rClient.bottom, hdcmem, 0, 0, SRCCOPY);


	EndPaint(hWnd, &ps);
}


bool EffectStackEditor::OnCommand(UINT cmd)
{
	switch (cmd)
	{
	case ID_EDIT_DELETE:
	{
		int selTrack = GetDoc().m_SelTrack;
		if (selTrack != -1 and m_SelEffect != -1)
		{
			// ATT: Multithread sensitive
			Effect* effect;
			{
				// Lock audio processing thread
				std::lock_guard<std::mutex> lock(GetDoc().m_WriteMutex);
				effect = GetDoc().m_Tracks[GetDoc().m_SelTrack].m_Effects[m_SelEffect];
				GetDoc().m_Tracks[GetDoc().m_SelTrack].m_Effects.erase(GetDoc().m_Tracks[GetDoc().m_SelTrack].m_Effects.begin() + m_SelEffect);
			}
			effect->m_Enabled = false;
			effect->Close();
			delete effect;
		}

		InvalidateRect(m_hWnd, NULL, FALSE);
		return true;
	}
	default:
		return false;
	}

}

bool EffectStackEditor::AddEffect(std::wstring path)
{
	std::lock_guard<std::mutex> lock(GetDoc().m_WriteMutex);

	int selTrack = GetDoc().m_SelTrack;
	if (selTrack >= 0 and selTrack < GetDoc().m_Tracks.size())
	{
		// ATT: Multithread sensitive
		if (path.substr(path.size() - 5) == L".vst3")
		{
			GetDoc().m_Tracks[GetDoc().m_SelTrack].m_Effects.push_back(new PluginEffect(g_hMainWnd, path, true));
		}
	}

	return true;
}


LRESULT CALLBACK EffectStackEditor::WndProc(HWND hWnd, UINT msg, WPARAM wp, LPARAM lp)
{
	// Get the class that the window handle sits on
	EffectStackEditor* control = (EffectStackEditor*)GetWindowLongPtr(hWnd, GWLP_USERDATA);

	switch (msg)
	{
	case WM_CREATE:
	{
		CREATESTRUCT* CrtStrPtr = (CREATESTRUCT*)lp;
		EffectStackEditor* control = (EffectStackEditor*)(CrtStrPtr->lpCreateParams);
		SetWindowLongPtr(hWnd, GWLP_USERDATA, (LONG_PTR)control);
		control->m_hWnd = hWnd;
		return 0;
	}
	case WM_DESTROY:
	{
		RevokeDragDrop(hWnd);
		return 0;
	}
	case WM_SIZE:
	{
		HDC hDC = GetDC(hWnd);

		SelectObject(hDC, control->hbmOldBitmap); DeleteObject(control->hbmOldBitmap);
		SelectObject(hDC, control->hbmBackBuffer); DeleteObject(control->hbmBackBuffer);

		control->hbmBackBuffer = CreateCompatibleBitmap(hDC, LOWORD(lp), HIWORD(lp));
		DeleteDC(hDC);

		InvalidateRect(hWnd, NULL, FALSE);
		return 0;
	}
	case WM_COMMAND:
	{
		if (!control->OnCommand(LOWORD(wp)))
			SendMessage(GetParent(hWnd), msg, wp, lp);

		return FALSE;
	}
	case WM_ERASEBKGND:
		return 1;

	case WM_PAINT:
	{
		control->Paint(hWnd);
		return 0;
	}
	case WM_LBUTTONDOWN:
	{
		short mX, mY;
		mX = GET_X_LPARAM(lp);
		mY = GET_Y_LPARAM(lp);

		SetFocus(hWnd);

		RECT rClient;
		GetClientRect(hWnd, &rClient);

		control->m_SelEffect = -1;

		int spacing = 32;
		if (mY > (rClient.bottom / 2) - (100 / 2) and mY < (rClient.bottom / 2) + (100 / 2))
		{
			int selTrack = GetDoc().m_SelTrack;
			if (selTrack >= 0 and selTrack < GetDoc().m_Tracks.size())
			{
				int horzPos = spacing;
				for (int i = 0; i < GetDoc().m_Tracks[selTrack].m_Effects.size(); i++)
				{
					if (mX > horzPos and mX < horzPos + 100)
					{
						control->m_SelEffect = i;
						break;
					}
					horzPos += 100 + spacing;
				}
			}

		}

		InvalidateRect(hWnd, NULL, FALSE);

		return 0;
	}
	case WM_LBUTTONDBLCLK:
	{
		short mX, mY;
		mX = GET_X_LPARAM(lp);
		mY = GET_Y_LPARAM(lp);

		SetFocus(hWnd);

		RECT rClient;
		GetClientRect(hWnd, &rClient);

		control->m_SelEffect = -1;

		int spacing = 32;
		if (mY > (rClient.bottom / 2) - (100 / 2) and mY < (rClient.bottom / 2) + (100 / 2))
		{
			int selTrack = GetDoc().m_SelTrack;
			if (selTrack >= 0 and selTrack < GetDoc().m_Tracks.size())
			{
				int horzPos = spacing;
				for (int i = 0; i < GetDoc().m_Tracks[selTrack].m_Effects.size(); i++)
				{
					if (mX > horzPos and mX < horzPos + 100)
					{
						control->m_SelEffect = i;
						GetDoc().m_Tracks[selTrack].m_Effects[i]->ShowEditor();
						break;
					}
					horzPos += 100 + spacing;
				}
			}

		}

		InvalidateRect(hWnd, NULL, FALSE);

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
