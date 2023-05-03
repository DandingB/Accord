#pragma once
#include "Common.h"

#include <Windows.h>
#include <tchar.h>
#include <string>

#include "Audio/CoreAudio.h"
#include "Rendering/Context.h"
#include "ScrollBar.h"

#define WEditor  _T("WEditor")

#define HEADER_HEIGHT   27
#define ITEM_HEIGHT		25

// Cell colors.
#define HEADER_TEXT_COLOR       RGB(255,255,255)
#define HEADER_BACK_COLOR       RGB(60,60,60)
#define NORMAL_TEXT_COLOR       RGB(255,255,255)
#define NORMAL_BACK_COLOR_A     RGB(40,40,40)
#define NORMAL_BACK_COLOR_B     RGB(35,35,35)

class WaveformEditor
{
public:
	static BOOL	m_bIsRegistered;
	HWND		m_hWnd;

	Bitmap*		m_BC;

	AudioData* data;

	AudioDeviceContext* audiocontext;

	MIP_AudioData* mip_2;
	MIP_AudioData* mip_4;
	MIP_AudioData* mip_8;
	MIP_AudioData* mip_16;
	MIP_AudioData* mip_32;
	MIP_AudioData* mip_64;
	MIP_AudioData* mip_128;
	MIP_AudioData* mip_256;
	MIP_AudioData* mip_512;

	unsigned pThumb = 0;

	float nHorzPos = 0.f;
	float zoom = 512.f;

	bool mDrag = false;

	unsigned mLastPosX = 0;
	unsigned mLastPosY = 0;

public:
	WaveformEditor(HWND parent, std::wstring text, UINT x, UINT y, UINT width, UINT height);
	~WaveformEditor();

	void SetPosition(UINT x, UINT y, UINT width, UINT height);



protected:
	static BOOL RegisterWndClass();
	static LRESULT CALLBACK WndProc(HWND hWnd, UINT msg, WPARAM wp, LPARAM lp);

	void PaintThumbline(HDC hDC, RECT* client, RECT* prcDirty, BOOL bErase);
	void PaintWaveformMIP(unsigned MIP, MIP_AudioData* data,RECT rClient);
	static void Paint(WaveformEditor* control, HDC hDC, RECT* prcDirty, BOOL bErase);

	static void OnSize(WaveformEditor* control, HWND hWnd, UINT uWidth, UINT uHeight);

};