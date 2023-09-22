#include "Preferences.h"
#include "Docking/CSTB/Win32Util.h"

BOOL Dialog_Preferences::m_bIsRegistered = Dialog_Preferences::RegisterWndClass();

BOOL Dialog_Preferences::RegisterWndClass()
{
	// Register the color box window class.
	WNDCLASSEX wcex;
	ZeroMemory(&wcex, sizeof(WNDCLASSEX));

	wcex.cbSize = sizeof(WNDCLASSEX);
	wcex.lpfnWndProc = WndProc;
	wcex.cbWndExtra = sizeof(Dialog_Preferences*);
	wcex.hIcon = LoadIcon(GetModuleHandle(NULL), (LPCTSTR)IDI_ICON1);
	wcex.hCursor = LoadCursor(NULL, IDC_ARROW);
	wcex.lpszClassName = PREFDIAG_CLASS;
	if (0 == RegisterClassEx(&wcex))
	{
		OutputDebugString(TEXT("Failed to register the Preferences window class!"));
		return 0;
	}

	return 1;
}

Dialog_Preferences::Dialog_Preferences( HINSTANCE hInstance )
{
	m_BtnOK = NULL;
	m_hTextBox = NULL;
	m_hDeviceOptionText = NULL;
	m_hDeviceOption = NULL;
	m_hLengthText = NULL;
	m_hLength = NULL;
	m_hBPMText = NULL;
	m_hBPM = NULL;
	m_hTSText = NULL;
	m_hTS = NULL;

	int width = 500;
	int height = 500;

	m_hWnd = CreateWindowW(PREFDIAG_CLASS, L"Preferences", WS_POPUPWINDOW | WS_CAPTION | WS_VISIBLE, GetSystemMetrics(SM_CXSCREEN) / 2 - (width/2), GetSystemMetrics(SM_CYSCREEN) / 2 - (height/2), width, height, g_hMainWnd, NULL, hInstance, this);
	EnableWindow(g_hMainWnd, FALSE);
}

Dialog_Preferences::~Dialog_Preferences()
{
}

void Dialog_Preferences::OnCreate(HWND hWnd)
{

	m_BtnOK = CreateWindow(CTRLCLASS_BUTTON, TEXT("OK"), WS_CHILD | WS_VISIBLE, 500-105, 500-70, 80, 22, hWnd, (HMENU)CMD_OK, NULL, NULL);
	m_hTextBox = CreateWindow(CTRLCLASS_TEXTBOX, TEXT("TestTedst"), WS_CHILD | WS_VISIBLE, 500-400, 500-70, 150, 22, hWnd, NULL, NULL, NULL);

	int device = PaneCollection::m_Pane_TrackEditor->m_TrackEditor->Doc().m_InputDevice;
	m_hDeviceOptionText = CreateWindow(TEXT("Static"), TEXT("Device:"), WS_CHILD | WS_VISIBLE, 5, 100, 80, 20, hWnd, NULL, NULL, NULL);
	m_hDeviceOption = CreateWindow(TEXT("Edit"), std::to_wstring(device).c_str(), WS_CHILD | WS_VISIBLE | WS_BORDER, 100, 100, 140, 20, hWnd, NULL, NULL, NULL);

	int length = PaneCollection::m_Pane_TrackEditor->m_TrackEditor->Doc().m_TimeLength;
	m_hLengthText = CreateWindow(TEXT("Static"), TEXT("Length (s):"), WS_CHILD | WS_VISIBLE, 5, 130, 80, 20, hWnd, NULL, NULL, NULL);
	m_hLength = CreateWindow(TEXT("Edit"), std::to_wstring(length).c_str(), WS_CHILD | WS_VISIBLE | WS_BORDER, 100, 130, 140, 20, hWnd, NULL, NULL, NULL);

	int bpm = PaneCollection::m_Pane_TrackEditor->m_TrackEditor->Doc().m_BPM;
	m_hBPMText = CreateWindow(TEXT("Static"), TEXT("BPM:"), WS_CHILD | WS_VISIBLE, 5, 160, 80, 20, hWnd, NULL, NULL, NULL);
	m_hBPM = CreateWindow(TEXT("Edit"), std::to_wstring(bpm).c_str(), WS_CHILD | WS_VISIBLE | WS_BORDER, 100, 160, 140, 20, hWnd, NULL, NULL, NULL);

	int ts = PaneCollection::m_Pane_TrackEditor->m_TrackEditor->Doc().m_TimeSignatureNom;
	m_hTSText = CreateWindow(TEXT("Static"), TEXT("Time Signature Nom:"), WS_CHILD | WS_VISIBLE, 5, 190, 140, 20, hWnd, NULL, NULL, NULL);
	m_hTS = CreateWindow(TEXT("Edit"), std::to_wstring(ts).c_str(), WS_CHILD | WS_VISIBLE | WS_BORDER, 160, 190, 80, 20, hWnd, NULL, NULL, NULL);

}

void Dialog_Preferences::OnPaint(HDC hDC, RECT* prcDirty, BOOL bErase)
{
	RECT rect;
	GetClientRect(m_hWnd, &rect);

	HBRUSH brush = CreateSolidBrush(RGB(40, 40, 40));
	FillRect(hDC, prcDirty, brush);

	SelectObject(hDC, brush);
	DeleteObject(brush);
}


LRESULT CALLBACK Dialog_Preferences::WndProc(HWND hWnd, UINT msg, WPARAM wp, LPARAM lp)
{
	// Get the class that the window handler sits on
	Dialog_Preferences* dialog = (Dialog_Preferences*)GetWindowLongPtr(hWnd, 0);

	switch (msg)
	{
	case WM_CREATE:
	{
		CREATESTRUCT* CrtStrPtr = (CREATESTRUCT*)lp;
		Dialog_Preferences* dialog = (Dialog_Preferences*)(CrtStrPtr->lpCreateParams);
		SetWindowLongPtr(hWnd, 0, (LONG_PTR)dialog);

		dialog->OnCreate(hWnd);

		return 0;
	}
	case WM_COMMAND:
	{
		if (LOWORD(wp) == CMD_OK)
		{
			int nDevices = waveInGetNumDevs();

			// Convert text to integer
			std::wstring deviceStr(GetWindowTextW(dialog->m_hDeviceOption));
			int deviceSelection = std::stoi(deviceStr);

			if (deviceSelection != PaneCollection::m_Pane_TrackEditor->m_TrackEditor->Doc().m_InputDevice and deviceSelection < nDevices)
			{
				PaneCollection::m_Pane_TrackEditor->m_TrackEditor->Doc().m_InputDevice = deviceSelection;

				// Restart recording device
				delete PaneCollection::m_Pane_TrackEditor->m_TrackEditor->m_RecDevice;
				PaneCollection::m_Pane_TrackEditor->m_TrackEditor->m_RecDevice = new AudioRecDevice(PaneCollection::m_Pane_TrackEditor->m_TrackEditor->Doc().m_InputDevice);
			}

			std::wstring lengthStr(GetWindowTextW(dialog->m_hLength));
			double length = std::stoi(lengthStr);
			PaneCollection::m_Pane_TrackEditor->m_TrackEditor->Doc().m_TimeLength = length;
			
			std::wstring BPMStr(GetWindowTextW(dialog->m_hBPM));
			double BPM = std::stoi(BPMStr);
			PaneCollection::m_Pane_TrackEditor->m_TrackEditor->Doc().m_BPM = BPM;
						
			std::wstring TSStr(GetWindowTextW(dialog->m_hTS));
			double TS = std::stoi(TSStr);
			PaneCollection::m_Pane_TrackEditor->m_TrackEditor->Doc().m_TimeSignatureNom = TS;

			PaneCollection::m_Pane_TrackEditor->m_TrackEditor->Invalidate();

			SendMessageW(hWnd, WM_CLOSE, 0, 0);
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
		EnableWindow(g_hMainWnd, TRUE);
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
