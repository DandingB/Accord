#include "Controls/TrackEditor/TrackControls.h"
#include "MIDI/RtMidi.h"

TrackControl::TrackControl()
{
}

TrackControl::TrackControl(int x, int y, int width, int height, std::wstring text)
{
	m_PosX = x;
	m_PosY = y;
	m_Width = width;
	m_Height = height;

	m_Text = text;
}

TrackControl::~TrackControl()
{
}

void TrackControl::Draw(HDC hDC, RECT& rTrack, bool selected, int iTrack, Document& doc)
{
	HBRUSH bCtrl = CreateSolidBrush(RGB(60, 60, 60));
	HBRUSH bCtrlSel = CreateSolidBrush(RGB(70, 70, 70));

	RECT rControl = { m_PosX, m_PosY + rTrack.top, m_PosX + m_Width, m_PosY + m_Height + rTrack.top };

	FillRect(hDC, &rControl, selected ? bCtrlSel : bCtrl);
	DrawText(hDC, m_Text.c_str(), -1, &rControl, DT_SINGLELINE | DT_CENTER | DT_VCENTER);

	SelectObject(hDC, bCtrl); DeleteObject(bCtrl);
	SelectObject(hDC, bCtrlSel); DeleteObject(bCtrlSel);
}

void TrackControl::OnClick(int iTrack, Document& doc)
{
	//doc.m_Tracks.erase(doc.m_Tracks.begin() + iTrack);
}

////////////////
// Mute Button 
///////////////
MuteBtn::MuteBtn(int x, int y, int width, int height, std::wstring text)
{
	m_PosX = x;
	m_PosY = y;
	m_Width = width;
	m_Height = height;

	m_Text = text;
}

void MuteBtn::Draw(HDC hDC, RECT& rTrack, bool selected, int iTrack, Document& doc)
{
	HBRUSH bCtrl = CreateSolidBrush(RGB(60, 60, 60));
	HBRUSH bCtrlSel = CreateSolidBrush(RGB(70, 70, 70));
	HBRUSH bCtrlActive = CreateSolidBrush(RGB(100, 150, 150));
	HBRUSH bCtrlActiveSel = CreateSolidBrush(RGB(100, 160, 160));

	RECT rControl = { m_PosX, m_PosY + rTrack.top, m_PosX + m_Width, m_PosY + m_Height + rTrack.top };

	if (doc.m_Tracks[iTrack].m_Mute)
		FillRect(hDC, &rControl, selected ? bCtrlActiveSel : bCtrlActive);
	else
		FillRect(hDC, &rControl, selected ? bCtrlSel : bCtrl);
	DrawText(hDC, m_Text.c_str(), -1, &rControl, DT_SINGLELINE | DT_CENTER | DT_VCENTER);

	SelectObject(hDC, bCtrl); DeleteObject(bCtrl);
	SelectObject(hDC, bCtrlSel); DeleteObject(bCtrlSel);
	SelectObject(hDC, bCtrlActive); DeleteObject(bCtrlActive);
	SelectObject(hDC, bCtrlActiveSel); DeleteObject(bCtrlActiveSel);

}

void MuteBtn::OnClick(int iTrack, Document& doc)
{
	doc.m_Tracks[iTrack].m_Mute = !doc.m_Tracks[iTrack].m_Mute;
}

////////////////
// Solo Button 
///////////////
SoloBtn::SoloBtn(int x, int y, int width, int height, std::wstring text)
{
	m_PosX = x;
	m_PosY = y;
	m_Width = width;
	m_Height = height;

	m_Text = text;
}

void SoloBtn::Draw(HDC hDC, RECT& rTrack, bool selected, int iTrack, Document& doc)
{
	HBRUSH bCtrl = CreateSolidBrush(RGB(60, 60, 60));
	HBRUSH bCtrlSel = CreateSolidBrush(RGB(70, 70, 70));
	HBRUSH bCtrlActive = CreateSolidBrush(RGB(150, 150, 100));
	HBRUSH bCtrlActiveSel = CreateSolidBrush(RGB(160, 160, 100));

	RECT rControl = { m_PosX, m_PosY + rTrack.top, m_PosX + m_Width, m_PosY + m_Height + rTrack.top };

	if (doc.m_Tracks[iTrack].m_Solo)
		FillRect(hDC, &rControl, selected ? bCtrlActiveSel : bCtrlActive);
	else
		FillRect(hDC, &rControl, selected ? bCtrlSel : bCtrl);
	DrawText(hDC, m_Text.c_str(), -1, &rControl, DT_SINGLELINE | DT_CENTER | DT_VCENTER);

	SelectObject(hDC, bCtrl); DeleteObject(bCtrl);
	SelectObject(hDC, bCtrlSel); DeleteObject(bCtrlSel);
	SelectObject(hDC, bCtrlActive); DeleteObject(bCtrlActive);
	SelectObject(hDC, bCtrlActiveSel); DeleteObject(bCtrlActiveSel);

}

void SoloBtn::OnClick(int iTrack, Document& doc)
{
	doc.m_Tracks[iTrack].m_Solo = !doc.m_Tracks[iTrack].m_Solo;

	doc.m_bIsOneTrackSolo = false;
	for (Track& track : doc.m_Tracks)
	{
		if (track.m_Solo)
		{
			doc.m_bIsOneTrackSolo = true;
			break;
		}
	}
}

////////////////
// Record Button 
///////////////
RecordBtn::RecordBtn(int x, int y, int width, int height, std::wstring text)
{
	m_PosX = x;
	m_PosY = y;
	m_Width = width;
	m_Height = height;

	m_Text = text;
}

void RecordBtn::Draw(HDC hDC, RECT& rTrack, bool selected, int iTrack, Document& doc)
{
	HBRUSH bCtrl = CreateSolidBrush(RGB(60, 60, 60));
	HBRUSH bCtrlSel = CreateSolidBrush(RGB(70, 70, 70));
	HBRUSH bCtrlActive = CreateSolidBrush(RGB(180, 100, 100));
	HBRUSH bCtrlActiveSel = CreateSolidBrush(RGB(200, 100, 100));

	RECT rControl = { m_PosX, m_PosY + rTrack.top, m_PosX + m_Width, m_PosY + m_Height + rTrack.top };

	if (doc.m_Tracks[iTrack].m_Record)
		FillRect(hDC, &rControl, selected ? bCtrlActiveSel : bCtrlActive);
	else
		FillRect(hDC, &rControl, selected ? bCtrlSel : bCtrl);

	DrawText(hDC, m_Text.c_str(), -1, &rControl, DT_SINGLELINE | DT_CENTER | DT_VCENTER);

	SelectObject(hDC, bCtrl); DeleteObject(bCtrl);
	SelectObject(hDC, bCtrlSel); DeleteObject(bCtrlSel);
	SelectObject(hDC, bCtrlActive); DeleteObject(bCtrlActive);
	SelectObject(hDC, bCtrlActiveSel); DeleteObject(bCtrlActiveSel);

}

void RecordBtn::OnClick(int iTrack, Document& doc)
{
	doc.m_Tracks[iTrack].m_Record = !doc.m_Tracks[iTrack].m_Record;
}

InputList::InputList(int x, int y, int width, int height, std::wstring text)
{
	m_PosX = x;
	m_PosY = y;
	m_Width = width;
	m_Height = height;

	m_Text = text;
}

void InputList::Draw(HDC hDC, RECT& rTrack, bool selected, int iTrack, Document& doc)
{
	HBRUSH bCtrl = CreateSolidBrush(RGB(60, 60, 60));
	HBRUSH bCtrlSel = CreateSolidBrush(RGB(70, 70, 70));

	WAVEINCAPS caps;
	waveInGetDevCaps(doc.m_InputDevice, &caps, sizeof(caps)); // Get device information, including name

	std::wstring text;
	// Is the Input Device Sound or MIDI
	if (doc.m_Tracks[iTrack].m_InputDeviceChannel != -1)
	{
		text += L"[" + std::to_wstring(doc.m_Tracks[iTrack].m_InputDeviceChannel) + L"] " + std::wstring(caps.szPname);
	}
	else
	{
		text += L"MIDI " + std::to_wstring(doc.m_Tracks[iTrack].m_InputMIDIDevice);
	}

	 
	RECT rControl = { m_PosX, m_PosY + rTrack.top, m_PosX + m_Width, m_PosY + m_Height + rTrack.top };
	RECT rText = { m_PosX + 5, m_PosY + rTrack.top, m_PosX + m_Width - 5, m_PosY + m_Height + rTrack.top };
	FillRect(hDC, &rControl, selected ? bCtrlSel : bCtrl);
	
	SetTextColor(hDC, RGB(220, 220, 220));
	DrawText(hDC, text.c_str(), -1, &rText, DT_SINGLELINE | DT_VCENTER);

	SelectObject(hDC, bCtrl); DeleteObject(bCtrl);
	SelectObject(hDC, bCtrlSel); DeleteObject(bCtrlSel);
}

void InputList::OnClick(int iTrack, Document& doc)
{
	// Get parent screen coordinates
	RECT rScreenClient;
	GetWindowRect(m_hWndParent, &rScreenClient);

	int x = rScreenClient.left + m_PosX;
	int y = rScreenClient.top + GetTrackYPos(iTrack, doc) + m_PosY + m_Height - doc.m_VertPos;

	HMENU hPopupMenu = CreatePopupMenu();
	//UINT nDevices = waveInGetNumDevs();

	short cmd = CMD_DEVICELIST;

	WAVEINCAPS caps;
	waveInGetDevCaps(doc.m_InputDevice, &caps, sizeof(caps));

	for (int i = 0; i < caps.wChannels; i++)
	{
		std::wstring text = std::wstring(caps.szPname) + L" Channel: " + std::to_wstring(i);
		InsertMenu(hPopupMenu, i, MF_BYPOSITION | MF_STRING, cmd, text.c_str());
		cmd += 1;
	}

	cmd = CMD_DEVICELISTMIDI;

	// Search for MIDI devices
	RtMidiIn* midiin = new RtMidiIn();
	unsigned int nPorts = midiin->getPortCount();
	if (nPorts != 0) 
	{
		InsertMenu(hPopupMenu, caps.wChannels, MF_BYPOSITION | MF_SEPARATOR, cmd, NULL);

		for (int i = 0; i < nPorts; i++)
		{
			std::wstring text = L"MIDI: " + std::to_wstring(i);
			InsertMenu(hPopupMenu, caps.wChannels + 1 + i, MF_BYPOSITION | MF_STRING, cmd, text.c_str());
			cmd += 1;
		}
	}
	delete midiin;
	
	SetForegroundWindow(m_hWndParent);
	TrackPopupMenu(hPopupMenu, TPM_TOPALIGN | TPM_LEFTALIGN, x, y, 0, m_hWndParent, NULL);
	DestroyMenu(hPopupMenu);
}

OutputList::OutputList(int x, int y, int width, int height, std::wstring text)
{
	m_PosX = x;
	m_PosY = y;
	m_Width = width;
	m_Height = height;

	m_Text = text;
}

void OutputList::Draw(HDC hDC, RECT& rTrack, bool selected, int iTrack, Document& doc)
{
	HBRUSH bCtrl = CreateSolidBrush(RGB(60, 60, 60));
	HBRUSH bCtrlSel = CreateSolidBrush(RGB(70, 70, 70));

	WAVEOUTCAPS caps;
	waveOutGetDevCaps(0, &caps, sizeof(caps)); // Get device information, including name

	std::wstring text = L"[S] " + std::wstring(caps.szPname);

	RECT rControl = { m_PosX, m_PosY + rTrack.top, m_PosX + m_Width, m_PosY + m_Height + rTrack.top };
	RECT rText = { m_PosX + 5, m_PosY + rTrack.top, m_PosX + m_Width - 5, m_PosY + m_Height + rTrack.top };
	FillRect(hDC, &rControl, selected ? bCtrlSel : bCtrl);

	SetTextColor(hDC, RGB(220, 220, 220));
	DrawText(hDC, text.c_str(), -1, &rText, DT_SINGLELINE | DT_VCENTER);

	SelectObject(hDC, bCtrl); DeleteObject(bCtrl);
	SelectObject(hDC, bCtrlSel); DeleteObject(bCtrlSel);
}

void OutputList::OnClick(int iTrack, Document& doc)
{
	// Get parent screen coordinates
	RECT rScreenClient;
	GetWindowRect(m_hWndParent, &rScreenClient);

	int x = rScreenClient.left + m_PosX;
	int y = rScreenClient.top + GetTrackYPos(iTrack, doc) + m_PosY + m_Height - doc.m_VertPos;

	HMENU hPopupMenu = CreatePopupMenu();
	UINT nDevices = waveInGetNumDevs();

	short cmd = CMD_DEVICELIST;
	for (UINT i = 0; i < nDevices; i++)
	{
		WAVEOUTCAPS caps;
		waveOutGetDevCaps(i, &caps, sizeof(caps));

		for (int i = 0; i < caps.wChannels; i++)
		{
			std::wstring text = std::wstring(caps.szPname) + L" Channel: " + std::to_wstring(i);
			//InsertMenu(hPopupMenu, cmd - CMD_DEVICELIST, MF_BYPOSITION | MF_STRING, NULL, text.c_str());
			cmd += 1;
		}
	}

	SetForegroundWindow(m_hWndParent);
	TrackPopupMenu(hPopupMenu, TPM_TOPALIGN | TPM_LEFTALIGN, x, y, 0, m_hWndParent, NULL);
	DestroyMenu(hPopupMenu);

}


TrackDisplay::TrackDisplay(int x, int y, int width, int height, std::wstring text)
{
	m_PosX = x;
	m_PosY = y;
	m_Width = width;
	m_Height = height;

	m_Text = text;
}

void TrackDisplay::Draw(HDC hDC, RECT& rTrack, bool selected, int iTrack, Document& doc)
{
	HBRUSH bCtrl = CreateSolidBrush(RGB(60, 60, 60));
	HBRUSH bCtrlSel = CreateSolidBrush(RGB(70, 70, 70));

	Track& track = doc.m_Tracks[iTrack];

	std::wstring text;

	if (track.m_TrackDisplay == TrackDisplayType::CLIPS)
	{
		text = L"Clips";
	}
	else
	{
		text = L"Automation: " + track.m_Automation[track.m_CurrentAutomation].m_Name;
	}

	RECT rControl = { m_PosX, m_PosY + rTrack.top, m_PosX + m_Width, m_PosY + m_Height + rTrack.top };
	RECT rText = { m_PosX + 5, m_PosY + rTrack.top, m_PosX + m_Width - 5, m_PosY + m_Height + rTrack.top };
	FillRect(hDC, &rControl, selected ? bCtrlSel : bCtrl);

	SetTextColor(hDC, RGB(220, 220, 220));
	DrawText(hDC, text.c_str(), -1, &rText, DT_SINGLELINE | DT_VCENTER);

	SelectObject(hDC, bCtrl); DeleteObject(bCtrl);
	SelectObject(hDC, bCtrlSel); DeleteObject(bCtrlSel);
}

void TrackDisplay::OnClick(int iTrack, Document& doc)
{
	// Get parent screen coordinates
	RECT rScreenClient;
	GetWindowRect(m_hWndParent, &rScreenClient);

	int x = rScreenClient.left + m_PosX;
	int y = rScreenClient.top + GetTrackYPos(iTrack, doc) + m_PosY + m_Height - doc.m_VertPos;

	HMENU hPopupMenu = CreatePopupMenu();
	HMENU hPopupSubMenuAuto = CreatePopupMenu();
	//UINT nDevices = waveInGetNumDevs();

	Track& track = doc.m_Tracks[iTrack];

	UINT checked = NULL;

	int position = 0;
	short cmd = CMD_TRACKDISPLAY_AUTOMATION;
	for (AutomationCurve& curve : doc.m_Tracks[iTrack].m_Automation)
	{
		if (track.m_CurrentAutomation == position and track.m_TrackDisplay == TrackDisplayType::AUTOMATION) checked = MF_CHECKED;
		else checked = NULL;

		InsertMenu(hPopupSubMenuAuto, position, MF_BYPOSITION | MF_STRING | checked, cmd, curve.m_Name.c_str());
		position++;
		cmd++;
	}

	checked = NULL;
	if (track.m_TrackDisplay == TrackDisplayType::CLIPS) checked = MF_CHECKED;
	InsertMenu(hPopupMenu, 0, MF_BYPOSITION | MF_STRING | checked, CMD_TRACKDISPLAY_CLIPS, L"Clips");
	InsertMenu(hPopupMenu, 1, MF_BYPOSITION | MF_SEPARATOR, NULL, L"");

	checked = NULL;
	if (track.m_TrackDisplay == TrackDisplayType::AUTOMATION) checked = MF_CHECKED;
	InsertMenu(hPopupMenu, 2, MF_STRING | MF_POPUP | checked, (UINT_PTR)hPopupSubMenuAuto, L"Automation");


	SetForegroundWindow(m_hWndParent);
	TrackPopupMenu(hPopupMenu, TPM_TOPALIGN | TPM_LEFTALIGN, x, y, 0, m_hWndParent, NULL);
	DestroyMenu(hPopupMenu);

}
