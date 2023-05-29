#pragma once
#include "../resource.h"
#include <Windows.h>
#include <windowsx.h>
#include <tchar.h>
#include <string>
#include <memory>

#include "Controls/TrackEditor/Document.h"
#include "VST3/Plugin.h"

#define EFFECTSTACKEDIT_CLASS  _T("EffectStackEdit")

// Global main window handle
extern HWND g_hMainWnd;

class PluginEffect : public Effect
{
	std::unique_ptr<Plugin_VST3> m_Plugin;
	HWND hWnd;
public:
	PluginEffect(HWND hWnd, std::string path) : hWnd(hWnd)
	{
		m_Plugin = std::make_unique<Plugin_VST3>();

		m_Plugin->Initialize(path);
		m_Plugin->StartProcessing(48000, 512);

		m_Name = m_Plugin->name;
		ShowEditor();
	}

	~PluginEffect()
	{
	}

	void ShowEditor() override
	{
		m_Plugin->ShowEditor(hWnd);
	}

	void CloseEditor() override 
	{
		m_Plugin->DestroyEditor();
	}

	void Process(AudioBuffer& buffer, EffectData& data) override
	{
		// Create MIDI event
		if (data.m_Playing)
		{
			for (EffectEvent& event : data.m_Events)
			{
				if (event.m_EventType == EffectEventType::NoteOn)
				{
					Steinberg::Vst::Event new_event = {};
					new_event.noteOn.noteId = -1;
					new_event.type = Steinberg::Vst::Event::kNoteOnEvent;
					new_event.noteOn.channel = 0;
					new_event.noteOn.pitch = event.m_Pitch;
					new_event.noteOn.velocity = event.m_Velocity;
					m_Plugin->eventList.addEvent(new_event);

				}
				if (event.m_EventType == EffectEventType::NoteOff)
				{
					Steinberg::Vst::Event new_event = {};
					new_event.noteOn.noteId = -1;
					new_event.type = Steinberg::Vst::Event::kNoteOffEvent;
					new_event.noteOn.channel = 0;
					new_event.noteOn.pitch = event.m_Pitch;
					new_event.noteOn.velocity = event.m_Velocity;
					m_Plugin->eventList.addEvent(new_event);
				}
			}
		}
		else
		{
			for (EffectEvent& event : data.m_Events)
			{
				if (event.m_EventType == EffectEventType::NotePlaying)
				{
					Steinberg::Vst::Event new_event = {};
					new_event.noteOn.noteId = -1;
					new_event.type = Steinberg::Vst::Event::kNoteOffEvent;
					new_event.noteOn.channel = 0;
					new_event.noteOn.pitch = event.m_Pitch;
					new_event.noteOn.velocity = event.m_Velocity;
					m_Plugin->eventList.addEvent(new_event);
				}
			}
		}

		m_Plugin->processData.processContext->state =
			data.m_Playing ? Steinberg::Vst::ProcessContext::kPlaying : NULL |
			Steinberg::Vst::ProcessContext::kTempoValid |
			Steinberg::Vst::ProcessContext::kTimeSigValid;

		if (data.m_Playing)
			m_Plugin->processData.processContext->projectTimeSamples = data.m_CurrentSample;

		Steinberg::FUnknownPtr<Steinberg::Vst::IAudioProcessor> processor = m_Plugin->m_Component;
		m_Plugin->processData.setChannelBuffer(Steinberg::Vst::BusDirections::kInput, 0, 0, buffer.m_Buffer[0]);
		m_Plugin->processData.setChannelBuffer(Steinberg::Vst::BusDirections::kInput, 0, 1, buffer.m_Buffer[1]);

		m_Plugin->processData.setChannelBuffer(Steinberg::Vst::BusDirections::kOutput, 0, 0, buffer.m_Buffer[0]);
		m_Plugin->processData.setChannelBuffer(Steinberg::Vst::BusDirections::kOutput, 0, 1, buffer.m_Buffer[1]);

		//for (int nInput = 0; nInput < m_Plugin->processData.numInputs; nInput++)
		//{
		//		m_Plugin->processData.inputs[nInput].channelBuffers32 = buffer.m_Buffer;
		//	
		//}

		//for (int i = 0; i < m_Plugin->processData.numOutputs; i++)
		//{
		//	m_Plugin->processData.outputs[i].silenceFlags = 0;

		//	for (int nChannels = 0; nChannels < m_Plugin->processData.outputs[i].numChannels; nChannels++)
		//	{
		//		m_Plugin->processData.setChannelBuffer(Steinberg::Vst::BusDirections::kOutput, i, nChannels, buffer.m_Buffer[nChannels]);
		//	}
		//}

		if (processor->process(m_Plugin->processData) != Steinberg::kResultTrue)
			return;

		m_Plugin->eventList.clear();
	}

	void Close() override
	{
		m_Plugin->Close();
		m_Plugin.reset();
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