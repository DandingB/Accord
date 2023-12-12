#pragma once
#define _CRT_SECURE_NO_WARNINGS

#include <Windows.h>

namespace Commands
{
	LRESULT OnCommand(HWND hWnd, UINT cmd);


	inline LRESULT FileOpen(HWND hWnd);
	inline LRESULT FileImport(HWND hWnd);
	inline LRESULT ProjectOpen(HWND hWnd);

	inline LRESULT FileSaveAs(HWND hWnd);
	inline LRESULT ProjectSaveAs(HWND hWnd);

	inline LRESULT DeleteUnusedAudioClips();

	inline LRESULT Split();
	inline LRESULT TrimFront();
	inline LRESULT TrimBack();
	inline LRESULT AlignKeyValues();
	inline LRESULT AlignKeyTime();

	inline LRESULT OpenPreferences(HWND hWnd);

	inline LRESULT TimeDisplayDecimal(HWND hWnd);
	inline LRESULT TimeDisplayBeatsAndBars(HWND hWnd);

	inline LRESULT AddTrack();

	inline LRESULT Play();
	inline LRESULT StopRec();
	inline LRESULT Record();
	inline LRESULT Metronome(HWND hWnd);

	inline LRESULT ShowTrackEditor(HWND hWnd);
	inline LRESULT ShowWaveformEditor(HWND hWnd);
	inline LRESULT ShowAudioClips(HWND hWnd);
	inline LRESULT ShowEffectStack(HWND hWnd);
	inline LRESULT ShowNoteEditor(HWND hWnd);
}