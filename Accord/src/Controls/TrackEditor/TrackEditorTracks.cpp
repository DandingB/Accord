#include "Controls/TrackEditor/TrackEditorTracks.h"

HWND CreateTrackingToolTip2(int toolID, HWND hDlg, std::wstring pText, TOOLINFO& tool)
{
	// Create a tooltip.
	HWND hwndTT = CreateWindowEx(WS_EX_TOPMOST, TOOLTIPS_CLASS, NULL,
		WS_POPUP | TTS_NOPREFIX | TTS_ALWAYSTIP,
		CW_USEDEFAULT, CW_USEDEFAULT, CW_USEDEFAULT, CW_USEDEFAULT,
		hDlg, NULL, GetModuleHandle(NULL), NULL);

	if (!hwndTT)
	{
		return NULL;
	}

	// Set up the tool information. In this case, the "tool" is the entire parent window.

	tool.cbSize = sizeof(TOOLINFO);
	tool.uFlags = TTF_IDISHWND | TTF_TRACK | TTF_ABSOLUTE;
	tool.hwnd = hDlg;
	tool.hinst = GetModuleHandle(NULL);
	tool.lpszText = const_cast<LPWSTR>(pText.c_str());
	tool.uId = (UINT_PTR)hDlg;


	tool.rect.right = 200;
	tool.rect.bottom = 1000;
	//GetClientRect(hDlg, &tool.rect);

	// Associate the tooltip with the tool window.

	SendMessage(hwndTT, TTM_ADDTOOL, 0, (LPARAM)(LPTOOLINFO)&tool);

	return hwndTT;
}


BOOL TrackEditorTracks::m_bIsRegistered = TrackEditorTracks::RegisterWndClass();

TrackEditorTracks::TrackEditorTracks(HWND parent, std::wstring text, UINT x, UINT y, UINT width, UINT height)
{
	m_TrackEditorRef = nullptr;
	hbmOldBitmap = NULL;

	m_hWnd = CreateWindowW(TTREditor, text.c_str(), WS_VISIBLE | WS_CHILD | WS_TABSTOP, x, y, width, height, parent, NULL, NULL, this);
	SetWindowLongPtr(m_hWnd, GWLP_USERDATA, (LONG_PTR)this);

	hdcmem = CreateCompatibleDC(GetDC(m_hWnd));
	hbmBackBuffer = CreateCompatibleBitmap(GetDC(m_hWnd), width, height);

	RecordBtn* record = new RecordBtn((int)(200 - 30), 3, 25, 25, L"R");
	SoloBtn* solo = new SoloBtn((int)(200 - 60), 3, 25, 25, L"S");
	MuteBtn* mute = new MuteBtn((int)(200 - 90), 3, 25, 25, L"M");

	InputList* input = new InputList(5, 40, 80, 20, L"");
	OutputList* output = new OutputList(85, 40, 80, 20, L"");

	TrackDisplay* trkdisplay = new TrackDisplay(5, 65, 160, 20, L"");

	input->m_hWndParent = m_hWnd;
	output->m_hWndParent = m_hWnd;
	trkdisplay->m_hWndParent = m_hWnd;

	m_TrackControls.push_back(record);
	m_TrackControls.push_back(solo);
	m_TrackControls.push_back(mute);
	m_TrackControls.push_back(input);
	m_TrackControls.push_back(output);
	m_TrackControls.push_back(trkdisplay);

	m_CursorSize = LoadCursorW(NULL, IDC_SIZENS);
}

TrackEditorTracks::~TrackEditorTracks()
{
	SelectObject(hdcmem, hbmOldBitmap); DeleteObject(hbmOldBitmap);
	SelectObject(hdcmem, hbmBackBuffer); DeleteObject(hbmBackBuffer);
	DeleteDC(hdcmem);

	for (TrackControl* control : m_TrackControls)
		delete control;

}

inline Document& TrackEditorTracks::Doc()
{
	return m_TrackEditorRef->m_Document;
}

void TrackEditorTracks::PaintTracks(HDC hDC, RECT* client, RECT* prcDirty, BOOL bErase)
{
	bool bIntersect = true;

	HBRUSH hBG1 = CreateSolidBrush(RGB(40, 40, 40));
	HBRUSH bLine = CreateSolidBrush(RGB(60, 60, 60));
	HBRUSH bSel = CreateSolidBrush(RGB(50, 50, 50));
	FillRect(hDC, prcDirty, hBG1);

	RECT rRightBounds = { client->right - 1, client->top, client->right, client->bottom };
	FillRect(hDC, &rRightBounds, bLine);


	HFONT hFont = CreateFontW(16, 0, 0, 0, FW_DONTCARE, FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_OUTLINE_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, VARIABLE_PITCH, TEXT("Segoe UI"));
	SetBkMode(hDC, TRANSPARENT);
	SetTextColor(hDC, RGB(255, 255, 255));
	SelectObject(hDC, hFont);

	int verPos = Doc().m_VertPos;

	RECT rTrackBounds = { 0, 0 - verPos, client->right, 2 - verPos };
	FillRect(hDC, &rTrackBounds, bLine);

	unsigned height = 0;
	for (unsigned iTrack = 0; iTrack < Doc().m_Tracks.size(); iTrack++)
	{
		Track& track = Doc().m_Tracks[iTrack];
		RECT rTrack = { 0, height + 2 - verPos, client->right, height + track.m_TrackHeight - verPos };

		RECT rTrackClipped;
		bIntersect = IntersectRect(&rTrackClipped, &rTrack, prcDirty);
		if (!bIntersect)
		{
			height += track.m_TrackHeight;
			continue;
		}

		// If selected, highlight track
		if (Doc().m_SelTrack == iTrack)
			FillRect(hDC, &rTrackClipped, bSel);

		// Draw controls
		for (int iControl = 0; iControl < m_TrackControls.size(); iControl++)
		{
			TrackControl& control = *m_TrackControls[iControl];
			if (control.m_PosY + control.m_Height < track.m_TrackHeight)
				control.Draw(hDC, rTrack, m_MouseOverTrack == iTrack and m_MouseOverControl == iControl ? true : false, iTrack, Doc());
		}

		// Draw track name
		RECT rText = { 5, 5 + height - verPos, client->right, height + 30 - verPos };
		SetTextColor(hDC, RGB(255, 255, 255));
		DrawText(hDC, track.m_Name.c_str(), -1, &rText, DT_SINGLELINE | DT_VCENTER);

		height += track.m_TrackHeight;

		// Draw track size dragger / bound
		RECT rTrackBounds = { 0, (LONG)(height - verPos), client->right, (LONG)(height + 2 - verPos) };
		FillRect(hDC, &rTrackBounds, bLine);
	}

	SelectObject(hDC, hFont); DeleteObject(hFont);
	SelectObject(hDC, hBG1); DeleteObject(hBG1);
	SelectObject(hDC, bLine); DeleteObject(bLine);
	SelectObject(hDC, bSel); DeleteObject(bSel);
}

void TrackEditorTracks::Paint(HWND hWnd)
{
	RECT rClient;
	GetClientRect(m_hWnd, &rClient);

	PAINTSTRUCT ps;
	BeginPaint(hWnd, &ps);
	HDC hDC = ps.hdc;

	// Select backbuffer
	hbmOldBitmap = (HBITMAP)SelectObject(hdcmem, hbmBackBuffer);

	PaintTracks(hdcmem, &rClient, &ps.rcPaint, ps.fErase);
	BitBlt(hDC, 0, 0, rClient.right, rClient.bottom, hdcmem, 0, 0, SRCCOPY);


	EndPaint(hWnd, &ps);
}

void TrackEditorTracks::OnMouseDown(short mX, short mY, bool rClick)
{
	// Hit detection
	int height = 0;
	int vertPos = Doc().m_VertPos;
	for (unsigned iTrack = 0; iTrack < Doc().m_Tracks.size(); iTrack++)
	{
		Track& track = Doc().m_Tracks[iTrack];

		// Mouse click has hit track body
		if (mY > height - vertPos and mY < height + (int)track.m_TrackHeight - vertPos - 4)
		{
			Doc().m_SelTrack = iTrack;
			if (!rClick)
				OnTrackDown(mX, mY - height + vertPos, iTrack);

			InvalidateRect(m_hWnd, NULL, FALSE);

			// Bring up a context menu, if it is a right click
			if (rClick)
			{
				POINT p;
				GetCursorPos(&p);

				HMENU hPopupMenu = CreatePopupMenu();
				InsertMenu(hPopupMenu, 0, MF_BYPOSITION | MF_STRING, CMD_TRACKUP, L"Move Up");
				InsertMenu(hPopupMenu, 1, MF_BYPOSITION | MF_STRING, CMD_TRACKDN, L"Move Down");
				InsertMenu(hPopupMenu, 2, MF_BYPOSITION | MF_SEPARATOR, NULL, NULL);
				InsertMenu(hPopupMenu, 3, MF_BYPOSITION | MF_STRING, CMD_DELETETRACK, L"Delete");
				InsertMenu(hPopupMenu, 4, MF_BYPOSITION | MF_SEPARATOR, NULL, NULL);
				InsertMenu(hPopupMenu, 5, MF_BYPOSITION | MF_STRING, CMD_TRACKPROPS, L"Track Properties");

				SetForegroundWindow(m_hWnd);
				TrackPopupMenu(hPopupMenu, TPM_TOPALIGN | TPM_LEFTALIGN, p.x, p.y, 0, m_hWnd, NULL);
				DestroyMenu(hPopupMenu);
			}

			break;
		}

		height += track.m_TrackHeight;

		if (!rClick)
		{
			// Mouse click has hit track resize bar
			if (mY > height - 4 - vertPos and mY < height + 2 - vertPos)
			{
				m_Resizing = true;
				m_ResizingTrack = iTrack;

				break;
			}
		}
	}

	m_mLastPosX = mX;
	m_mLastPosY = mY;
}

void TrackEditorTracks::OnMouseMove(short mX, short mY)
{
	short mXDiff = mX - m_mLastPosX;
	short mYDiff = mY - m_mLastPosY;

	m_MouseOverTrack = -1;

	int height = 0;
	int vertPos = Doc().m_VertPos;
	for (unsigned iTrack = 0; iTrack < Doc().m_Tracks.size(); iTrack++)
	{
		Track& track = Doc().m_Tracks[iTrack];

		if (mY > height - vertPos and mY < height + (int)track.m_TrackHeight - vertPos - 4)
		{
			m_MouseOverTrack = iTrack;
			OnTrackMove(mX, mY - height + vertPos, iTrack);
		}

		height += track.m_TrackHeight;

		if (mY > height - 4 - vertPos and mY < height + 2 - vertPos) // Set the cursor when hovering over resize bar
			SetCursor(m_CursorSize);
	}

	// If mouse is currently resizing, update the resizing track
	if (m_Resizing)
	{
		Track& track = Doc().m_Tracks[m_ResizingTrack];
		track.m_TrackHeight += mYDiff;

		if (track.m_TrackHeight < 32)
			track.m_TrackHeight = 32;

		//InvalidateRect(m_hWnd, NULL, FALSE);
		InvalidateRect(m_TrackEditorRef->m_hWnd, NULL, FALSE);
	}

	InvalidateRect(m_hWnd, NULL, FALSE);

	m_mLastPosX = mX;
	m_mLastPosY = mY;
}

void TrackEditorTracks::OnTrackDown(short mX, short mY, int track)
{
	for (int iControl = 0; iControl < m_TrackControls.size(); iControl++)
	{
		TrackControl& control = *m_TrackControls[iControl];
		if (mX > control.m_PosX and mX < control.m_PosX + control.m_Width and mY > control.m_PosY and mY < control.m_PosY + control.m_Height)
			control.OnClick(track, Doc());
	}
}

void TrackEditorTracks::OnTrackMove(short mX, short mY, int track)
{
	m_MouseOverControl = -1;
	for (int iControl = 0; iControl < m_TrackControls.size(); iControl++)
	{
		TrackControl& control = *m_TrackControls[iControl];
		if (mX > control.m_PosX and mX < control.m_PosX + control.m_Width and mY > control.m_PosY and mY < control.m_PosY + control.m_Height)
		{
			m_MouseOverControl = iControl;
		}
	}

	//std::string str = "X: " + std::to_string(mX) + ", Y: " + std::to_string(mY) + ", Track: " + std::to_string(track) + "\n";
	//OutputDebugStringA(str.c_str());
}

void TrackEditorTracks::OnCommand(short cmd)
{


	if (cmd == CMD_TRACKUP)
	{
		if (Doc().m_SelTrack > 0)
		{
			auto it = Doc().m_Tracks.begin() + Doc().m_SelTrack;
			std::rotate(it - 1, it, it + 1);
			Doc().m_SelTrack--;
			m_TrackEditorRef->UpdateGraphics();
		}
		return;

	}
	if (cmd == CMD_TRACKDN)
	{
		if (Doc().m_SelTrack < Doc().m_Tracks.size() - 1)
		{
			auto it = Doc().m_Tracks.begin() + Doc().m_SelTrack;
			std::rotate(it, it + 1, it + 2);
			Doc().m_SelTrack++;
			m_TrackEditorRef->UpdateGraphics();
		}
		return;
	}

	if (cmd == CMD_DELETETRACK)
	{
		const int result = MessageBox(NULL, L"Are you sure?", L"Delete Track", MB_YESNO | MB_ICONQUESTION);
		switch (result)
		{
		case IDYES:
			Doc().m_Tracks.erase(Doc().m_Tracks.begin() + Doc().m_SelTrack);
			m_TrackEditorRef->UpdateGraphics();
			break;
		case IDNO:
			break;
		}
		return;
	}

	if (cmd == CMD_TRACKPROPS)
	{

		return;
	}

	if (cmd >= CMD_DEVICELIST and cmd < CMD_TRACKDISPLAY_CLIPS)
	{
		short channel = cmd - CMD_DEVICELIST;
		Doc().m_Tracks[Doc().m_SelTrack].m_InputDeviceChannel = channel;
		return;
	}

	if (cmd == CMD_TRACKDISPLAY_CLIPS)
	{
		Doc().m_Tracks[Doc().m_SelTrack].m_TrackDisplay = TrackDisplayType::CLIPS;
		m_TrackEditorRef->UpdateGraphics();
		return;
	}

	if (cmd >= CMD_TRACKDISPLAY_AUTOMATION)
	{
		short iAutomation = cmd - CMD_TRACKDISPLAY_AUTOMATION;
		Doc().m_Tracks[Doc().m_SelTrack].m_TrackDisplay = TrackDisplayType::AUTOMATION;
		Doc().m_Tracks[Doc().m_SelTrack].m_CurrentAutomation = iAutomation;
		m_TrackEditorRef->UpdateGraphics();
	}

}

BOOL TrackEditorTracks::RegisterWndClass()
{
	WNDCLASS wc = { 0 };

	wc.style = CS_GLOBALCLASS;
	wc.lpfnWndProc = WndProc;
	wc.hCursor = LoadCursor(NULL, IDC_ARROW);
	wc.lpszClassName = TTREditor;

	return RegisterClass(&wc);
}

LRESULT CALLBACK TrackEditorTracks::WndProc(HWND hWnd, UINT msg, WPARAM wp, LPARAM lp)
{
	// Get the class that the window handle sits on
	TrackEditorTracks* control = (TrackEditorTracks*)GetWindowLongPtr(hWnd, GWLP_USERDATA);

	switch (msg)
	{
	case WM_CREATE:
	{
		CREATESTRUCT* CrtStrPtr = (CREATESTRUCT*)lp;
		TrackEditorTracks* control = (TrackEditorTracks*)(CrtStrPtr->lpCreateParams);
		SetWindowLongPtr(hWnd, GWLP_USERDATA, (LONG_PTR)control);
		control->m_hWnd = hWnd;

		control->m_hwndTrackingTT = CreateTrackingToolTip2(69, control->m_hWnd, L"Test", control->m_toolItem);


		return 0;
	}
	case WM_ERASEBKGND:
		return TRUE;

	case WM_PAINT:
	{
		control->Paint(hWnd);
		return FALSE;
	}
	case WM_COMMAND:
	{
		short cmd = LOWORD(wp);
		control->OnCommand(cmd);

		return FALSE;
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

		control->OnMouseDown(mX, mY, false);

		return 0;
	}
	case WM_LBUTTONUP:
	{
		short mX, mY;
		mX = GET_X_LPARAM(lp);
		mY = GET_Y_LPARAM(lp);

		ReleaseCapture();
		control->m_Resizing = false;

		InvalidateRect(hWnd, NULL, FALSE);

		return 0;
	}
	case WM_RBUTTONDOWN:
	{
		short mX, mY;
		mX = GET_X_LPARAM(lp);
		mY = GET_Y_LPARAM(lp);

		control->OnMouseDown(mX, mY, true);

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

		POINT p;
		GetCursorPos(&p);


		if (!control->m_TrackingMouse)   // The mouse has just entered the window.
		{ 
			TRACKMOUSEEVENT tme = { sizeof(TRACKMOUSEEVENT) };
			tme.hwndTrack = hWnd;
			tme.dwFlags = TME_LEAVE;

			TrackMouseEvent(&tme);

			SendMessage(control->m_hwndTrackingTT, TTM_TRACKACTIVATE, (WPARAM)TRUE, (LPARAM)&control->m_toolItem);
			control->m_TrackingMouse = true;
		}


		control->m_toolItem.lpszText = const_cast<LPWSTR>(L"Test");
		SendMessage(control->m_hwndTrackingTT, TTM_SETTOOLINFO, 0, (LPARAM)&control->m_toolItem);
		SendMessage(control->m_hwndTrackingTT, TTM_TRACKPOSITION, 0, (LPARAM)MAKELONG(p.x + 10, p.y + 10));

		control->OnMouseMove(mX, mY);

		return 0;
	}
	case WM_MOUSELEAVE: // The mouse pointer has left our window. Deactivate the tooltip.
	{
		SendMessage(control->m_hwndTrackingTT, TTM_TRACKACTIVATE, (WPARAM)FALSE, (LPARAM)&control->m_toolItem);
		control->m_TrackingMouse = false;

		return FALSE;
	}
	case WM_MOUSEWHEEL:
	{
		RECT rClient;
		GetClientRect(hWnd, &rClient);

		short mX, mY;
		mX = GET_X_LPARAM(lp);
		mY = GET_Y_LPARAM(lp);

		double wheel = (SHORT)-HIWORD(wp);

		return FALSE;
	}
	case WM_CAPTURECHANGED:
	{
		control->m_Resizing = false;
		return 0;
	}
	case WM_KILLFOCUS:
	{
		PostMessageW(GetParent(hWnd), WM_KILLFOCUS, NULL, NULL);
		return 0;
	}
	case WM_SETFOCUS:
	{
		PostMessageW(GetParent(hWnd), WM_SETFOCUS, NULL, NULL);
		return 0;
	}
	}

	return DefWindowProc(hWnd, msg, wp, lp);

}

