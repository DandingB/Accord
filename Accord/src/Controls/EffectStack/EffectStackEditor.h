#pragma once
#include "../resource.h"
#include <Windows.h>
#include <windowsx.h>
#include <tchar.h>
#include <string>

#include "Controls/TrackEditor/Document.h"
#include "VST3/Plugin.h"

#define EFFECTSTACKEDIT_CLASS  _T("EffectStackEdit")

// Global main window handle
extern HWND g_hMainWnd;

class PluginEffect : public Effect
{
	Plugin_VST3 m_Plugin;
	HWND hWnd;
public:
	PluginEffect(HWND hWnd, std::string path) : hWnd(hWnd)
	{
		m_Plugin.Initialize(path);
		m_Plugin.StartProcessing(48000, 512);

		m_Name = m_Plugin.name;
	}

	~PluginEffect()
	{
	}

	void ShowEditor() override
	{
		m_Plugin.ShowEditor(hWnd);
	}

	void CloseEditor() override
	{
		m_Plugin.DestroyEditor();
	}

	void Process(AudioBuffer& buffer, SamplePos time) override
	{
		m_Plugin.processData.processContext->projectTimeSamples = time;

		Steinberg::FUnknownPtr<Steinberg::Vst::IAudioProcessor> processor = m_Plugin.m_Component;
		m_Plugin.processData.setChannelBuffer(Steinberg::Vst::BusDirections::kInput, 0, 0, buffer.m_Buffer[0]);
		m_Plugin.processData.setChannelBuffer(Steinberg::Vst::BusDirections::kInput, 0, 1, buffer.m_Buffer[1]);
		m_Plugin.processData.setChannelBuffer(Steinberg::Vst::BusDirections::kOutput, 0, 0, buffer.m_Buffer[0]);
		m_Plugin.processData.setChannelBuffer(Steinberg::Vst::BusDirections::kOutput, 0, 1, buffer.m_Buffer[1]);
		if (processor->process(m_Plugin.processData) != Steinberg::kResultOk)
			return;
	}

	void Close() override
	{
		m_Plugin.Close();
	}
};


Document& GetDoc();

class EffectStackEditor
{
public:
	static BOOL	m_bIsRegistered;
	HWND		m_hWnd;


	int m_SelEffect = -1;

public:
	EffectStackEditor(HWND parent, std::wstring text, UINT x, UINT y, UINT width, UINT height);
	~EffectStackEditor();


protected:
	static BOOL RegisterWndClass();
	static LRESULT CALLBACK WndProc(HWND hWnd, UINT msg, WPARAM wp, LPARAM lp);

	void PaintEffects(HDC hDC, RECT dirty);
	void Paint(HWND hWnd);

	bool OnCommand(UINT cmd);


	HDC hdcmem;
	HBITMAP hbmBackBuffer;
	HBITMAP hbmOldBitmap;

	HBITMAP m_Arrow;
};