#pragma once
#include <Windows.h>
#include <CommCtrl.h>
#include <string>

#define TT_SHOW true
#define TT_HIDE false


class TrackingToolTip
{
	HWND m_hWndTT;
	TOOLINFO m_InfoTT;

public:
	TrackingToolTip();
	~TrackingToolTip();

	// Create the tooltip window and data
	void CreateToolTip(HWND parent);

	void ShowHideToolTip(bool show);
	void SetText(std::wstring text);

	void TrackMouse();
};