#include "TrackProperties.h"

BOOL Dialog_TrackProperties::m_bIsRegistered = Dialog_TrackProperties::RegisterWndClass();

BOOL Dialog_TrackProperties::RegisterWndClass()
{
	// Register the color box window class.
	WNDCLASSEX wcex;
	ZeroMemory(&wcex, sizeof(WNDCLASSEX));

	wcex.cbSize = sizeof(WNDCLASSEX);
	wcex.lpfnWndProc = WndProc;
	wcex.cbWndExtra = sizeof(Dialog_TrackProperties*);
	wcex.hIcon = LoadIcon(GetModuleHandle(NULL), (LPCTSTR)IDI_ICON1);
	wcex.hCursor = LoadCursor(NULL, IDC_ARROW);
	wcex.lpszClassName = TRACKPROPDIAG_CLASS;
	if (0 == RegisterClassEx(&wcex))
	{
		OutputDebugString(TEXT("Failed to register the Track Properties window class!"));
		return 0;
	}

	return 1;
}

Dialog_TrackProperties::Dialog_TrackProperties(HINSTANCE hInstance, Track* track)
{
	m_BtnOK = NULL;
	m_hTrackName = NULL;

	int width = 400;
	int height = 200;

	trackRef = track;
	color = track->m_Color;

	m_MainWnd = g_hMainWnd;
	m_hWnd = CreateWindowW(TRACKPROPDIAG_CLASS, L"Track Properties", WS_POPUPWINDOW | WS_CAPTION | WS_VISIBLE, GetSystemMetrics(SM_CXSCREEN) / 2 - (width / 2), GetSystemMetrics(SM_CYSCREEN) / 2 - (height / 2), width, height, m_MainWnd, NULL, hInstance, this);
	EnableWindow(m_MainWnd, FALSE);
}

Dialog_TrackProperties::~Dialog_TrackProperties()
{
}

void Dialog_TrackProperties::OnCreate(HWND hWnd)
{
	m_BtnOK = CreateWindow(CTRLCLASS_BUTTON, TEXT("Apply"), WS_CHILD | WS_VISIBLE, 400 - 105, 200 - 70, 80, 22, hWnd, (HMENU)CMD_OK, NULL, NULL);
	m_hTrackName = CreateWindow(CTRLCLASS_TEXTBOX, trackRef->m_Name.c_str(), WS_CHILD | WS_VISIBLE, 10 + 22 + 10, 10, 400 - 68, 22, hWnd, NULL, NULL, NULL);
	m_hTrackColor = CreateWindow(CTRLCLASS_BUTTON, L"", WS_CHILD | WS_VISIBLE, 10, 10, 22, 22, hWnd, (HMENU)CMD_PICKCOLOR, NULL, NULL);

	LONG_PTR lpUserData = GetWindowLongPtr(m_hTrackColor, GWLP_USERDATA);
	ButtonData* btnColor = (ButtonData*)lpUserData;
	btnColor->color = RGB(color.r, color.g, color.b);

}

void Dialog_TrackProperties::OnPaint(HDC hDC, RECT* prcDirty, BOOL bErase)
{
	RECT rect;
	GetClientRect(m_hWnd, &rect);

	HBRUSH brush = CreateSolidBrush(RGB(40, 40, 40));
	FillRect(hDC, prcDirty, brush);

	SelectObject(hDC, brush);
	DeleteObject(brush);
}


LRESULT CALLBACK Dialog_TrackProperties::WndProc(HWND hWnd, UINT msg, WPARAM wp, LPARAM lp)
{
	// Get the class that the window handler sits on
	Dialog_TrackProperties* dialog = (Dialog_TrackProperties*)GetWindowLongPtr(hWnd, 0);

	switch (msg)
	{
	case WM_CREATE:
	{
		CREATESTRUCT* CrtStrPtr = (CREATESTRUCT*)lp;
		Dialog_TrackProperties* dialog = (Dialog_TrackProperties*)(CrtStrPtr->lpCreateParams);
		SetWindowLongPtr(hWnd, 0, (LONG_PTR)dialog);

		dialog->OnCreate(hWnd);

		return 0;
	}
	case WM_COMMAND:
	{
		TextboxData* data = (TextboxData*)GetWindowLongPtr(dialog->m_hTrackName, GWLP_USERDATA);

		switch (LOWORD(wp))
		{
		case CMD_OK:

			dialog->trackRef->m_Name = data->text;
			dialog->trackRef->m_Color = dialog->color;

			InvalidateTrackEditor();
			SendMessageW(hWnd, WM_CLOSE, 0, 0);
			break;

		case CMD_PICKCOLOR:
			CHOOSECOLOR cc;                 // common dialog box structure 
			static COLORREF acrCustClr[16]; // array of custom colors 
			HWND hwnd;                      // owner window
			DWORD rgbCurrent = RGB(dialog->color.r, dialog->color.g, dialog->color.b);

			// Initialize CHOOSECOLOR 
			ZeroMemory(&cc, sizeof(cc));
			cc.lStructSize = sizeof(cc);
			cc.hwndOwner = hWnd;
			cc.lpCustColors = (LPDWORD)acrCustClr;
			cc.rgbResult = rgbCurrent;
			cc.Flags = CC_FULLOPEN | CC_RGBINIT;

			if (ChooseColor(&cc) == TRUE)
			{
				// Update the temporary value
				dialog->color.r = GetRValue(cc.rgbResult);
				dialog->color.g = GetGValue(cc.rgbResult);
				dialog->color.b = GetBValue(cc.rgbResult);

				// Update color button
				LONG_PTR lpUserData = GetWindowLongPtr(dialog->m_hTrackColor, GWLP_USERDATA);
				ButtonData* btnColor = (ButtonData*)lpUserData;
				btnColor->color = RGB(dialog->color.r, dialog->color.g, dialog->color.b);
				InvalidateRect(dialog->m_hTrackColor, NULL, FALSE);
			}

			break;
		}

		return 0;
	}
	case WM_NCDESTROY:
	{
		delete dialog;
		break;
	}
	case WM_CLOSE:
	{
		EnableWindow(dialog->m_MainWnd, TRUE);
		break;
	}
	case WM_PAINT:
	{
		PAINTSTRUCT ps;
		BeginPaint(hWnd, &ps);
		dialog->OnPaint(ps.hdc, &ps.rcPaint, ps.fErase);
		EndPaint(hWnd, &ps);
		return 0;
	}
	}

	return DefWindowProc(hWnd, msg, wp, lp);

}
