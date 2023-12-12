#pragma once
#include "Common.h"

#include <Windows.h>
#include <windowsx.h>
#include <tchar.h>
#include <map>
#include <unordered_map>
#include <fstream>
#include <string>
#include <vector>

#include "Controls/TrackEditor/TrackEditor.h"

#define CMD_DEVICELIST 200
#define CMD_DEVICELISTMIDI 250
#define CMD_TRACKDISPLAY_CLIPS 300
#define CMD_TRACKDISPLAY_AUTOMATION 301

class TrackControl // Base class for a Track control
{
public:
	int m_PosX = 0;
	int m_PosY = 0;
	int m_Width = 50;
	int m_Height = 50;

	std::wstring m_Text;

	TrackControl();
	TrackControl(int x, int y, int width, int height, std::wstring text);
	~TrackControl();

	virtual void Draw(HDC hDC, RECT& rTrack, bool selected, int iTrack, Document& doc);
	virtual void OnClick(int iTrack, Document& doc);
};

class MuteBtn : public TrackControl
{
public:
	MuteBtn(int x, int y, int width, int height, std::wstring text);

	void Draw(HDC hDC, RECT& rTrack, bool selected, int iTrack, Document& doc) override;
	void OnClick(int iTrack, Document& doc) override;
};

class SoloBtn : public TrackControl
{
public:
	SoloBtn(int x, int y, int width, int height, std::wstring text);

	void Draw(HDC hDC, RECT& rTrack, bool selected, int iTrack, Document& doc) override;
	void OnClick(int iTrack, Document& doc) override;
};

class RecordBtn : public TrackControl
{
public:
	RecordBtn(int x, int y, int width, int height, std::wstring text);

	void Draw(HDC hDC, RECT& rTrack, bool selected, int iTrack, Document& doc) override;
	void OnClick(int iTrack, Document& doc) override;
};	


class InputList : public TrackControl
{
public:
	HWND m_hWndParent = NULL;

	InputList(int x, int y, int width, int height, std::wstring text);

	void Draw(HDC hDC, RECT& rTrack, bool selected, int iTrack, Document& doc) override;
	void OnClick(int iTrack, Document& doc) override;
};

class OutputList : public TrackControl
{
public:
	HWND m_hWndParent = NULL;

	OutputList(int x, int y, int width, int height, std::wstring text);

	void Draw(HDC hDC, RECT& rTrack, bool selected, int iTrack, Document& doc) override;
	void OnClick(int iTrack, Document& doc) override;
};


class TrackDisplay : public TrackControl
{
public:
	HWND m_hWndParent = NULL;

	TrackDisplay(int x, int y, int width, int height, std::wstring text);

	void Draw(HDC hDC, RECT& rTrack, bool selected, int iTrack, Document& doc) override;
	void OnClick(int iTrack, Document& doc) override;
};


