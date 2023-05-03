#pragma once
#include <Windows.h>
#include <tchar.h>
#include <map>
#include <unordered_map>
#include <string>

#include "..\Controls\WaveformEditor.h"
#include "..\Controls\ListView.h"
#include "..\Controls\Scrollbar.h"

#include "..\..\resource.h"

#define PANEW_CLASS  _T("pWaveform")

class Pane_Waveform
{
public:
	static BOOL		m_bIsRegistered;
	HWND			m_hWnd;

	int ID;

	WaveformEditor* m_Editor;


public:
	Pane_Waveform(HWND parent, HINSTANCE hInstance, std::wstring text, UINT width, UINT height, int id);
	~Pane_Waveform();

	void SetPosition(UINT x, UINT y, UINT width, UINT height);

protected:
	static BOOL RegisterWndClass();
	static LRESULT CALLBACK WndProc(HWND hWnd, UINT msg, WPARAM wp, LPARAM lp);

	static Pane_Waveform* GetPane(HWND hWnd) { return (Pane_Waveform*)GetWindowLongPtr(hWnd, 0); }
	static void SetPane(HWND hWnd, Pane_Waveform* pWI) { SetWindowLongPtr(hWnd, 0, (LONG_PTR)pWI); }

	static void Paint(Pane_Waveform* pane, HDC hDC, RECT* prcDirty, BOOL bErase);

};