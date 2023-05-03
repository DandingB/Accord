#include "TrackingToolTip.h"

TrackingToolTip::TrackingToolTip()
{
}

TrackingToolTip::~TrackingToolTip()
{
}

void TrackingToolTip::CreateToolTip(HWND parent)
{
	// Create a tooltip.
	m_hWndTT = CreateWindowEx(WS_EX_TOPMOST, TOOLTIPS_CLASS, NULL,
		WS_POPUP | TTS_NOPREFIX | TTS_ALWAYSTIP,
		CW_USEDEFAULT, CW_USEDEFAULT, CW_USEDEFAULT, CW_USEDEFAULT,
		parent, NULL, GetModuleHandle(NULL), NULL);

	//if (!hwndTT)
	//	return NULL;

	// Set up the tool information. In this case, the "tool" is the entire parent window.
	m_InfoTT.cbSize = sizeof(TOOLINFO);
	m_InfoTT.uFlags = TTF_IDISHWND | TTF_TRACK | TTF_ABSOLUTE;
	m_InfoTT.hwnd = parent;
	m_InfoTT.hinst = GetModuleHandle(NULL);
	m_InfoTT.lpszText = const_cast<LPWSTR>(L" ");
	m_InfoTT.uId = (UINT_PTR)parent;

	// TODO: Update to correct dimensions
	m_InfoTT.rect.right = 1000;
	m_InfoTT.rect.bottom = 1000;
	//GetClientRect(hDlg, &tool.rect);

	// Associate the tooltip with the tool window.
	SendMessage(m_hWndTT, TTM_ADDTOOL, 0, (LPARAM)(LPTOOLINFO)&m_InfoTT);
}

void TrackingToolTip::ShowHideToolTip(bool show)
{
	if (show)
		SendMessage(m_hWndTT, TTM_TRACKACTIVATE, (WPARAM)TRUE, (LPARAM)&m_InfoTT);
	else
		SendMessage(m_hWndTT, TTM_TRACKACTIVATE, (WPARAM)FALSE, (LPARAM)&m_InfoTT);
}

void TrackingToolTip::SetText(std::wstring text)
{
	m_InfoTT.lpszText = const_cast<LPWSTR>(text.c_str());
	SendMessage(m_hWndTT, TTM_SETTOOLINFO, 0, (LPARAM)&m_InfoTT);
}

void TrackingToolTip::TrackMouse()
{
	POINT p;
	GetCursorPos(&p);
	SendMessage(m_hWndTT, TTM_TRACKPOSITION, 0, (LPARAM)MAKELONG(p.x + 10, p.y + 10));
}

