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

Document& GetDoc();

class PluginEffect : public Effect
{
public:
	std::unique_ptr<Plugin_VST3> m_Plugin;
	HWND hWnd;


	std::wstring m_Path;

	PluginEffect(HWND hWnd, std::wstring path, bool openEdit) : hWnd(hWnd)
	{
		m_Plugin = std::make_unique<Plugin_VST3>();

		m_Type = L"VST3";
		m_Path = path;

		m_Plugin->Initialize(std::string(path.begin(), path.end()));
		m_Plugin->StartProcessing(48000, 512);

		m_Name = m_Plugin->name;

		if (openEdit)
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

	bool IsEditorOpen() override
	{
		return m_Plugin->m_EditorVisible;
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
					new_event.type = Steinberg::Vst::Event::kNoteOnEvent;

					new_event.sampleOffset = 0;

					new_event.noteOn.noteId = 0;
					new_event.noteOn.channel = 0;
					new_event.noteOn.pitch = event.m_Pitch;
					new_event.noteOn.velocity = event.m_Velocity;

					m_Plugin->eventList.addEvent(new_event);

				}
				if (event.m_EventType == EffectEventType::NoteOff)
				{
					Steinberg::Vst::Event new_event = {};
					new_event.type = Steinberg::Vst::Event::kNoteOffEvent;
					new_event.sampleOffset = 0;

					new_event.noteOn.noteId = 0;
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
					new_event.type = Steinberg::Vst::Event::kNoteOffEvent;
					new_event.sampleOffset = 0;

					new_event.noteOn.noteId = 0;
					new_event.noteOn.channel = 0;
					new_event.noteOn.pitch = event.m_Pitch;
					new_event.noteOn.velocity = event.m_Velocity;

					m_Plugin->eventList.addEvent(new_event);
				}
				if (event.m_EventType == EffectEventType::NoteOn)
				{
					Steinberg::Vst::Event new_event = {};
					new_event.type = Steinberg::Vst::Event::kNoteOnEvent;

					new_event.sampleOffset = 0;

					new_event.noteOn.noteId = 0;
					new_event.noteOn.channel = 0;
					new_event.noteOn.pitch = event.m_Pitch;
					new_event.noteOn.velocity = event.m_Velocity;

					m_Plugin->eventList.addEvent(new_event);

				}
				if (event.m_EventType == EffectEventType::NoteOff)
				{
					Steinberg::Vst::Event new_event = {};
					new_event.type = Steinberg::Vst::Event::kNoteOffEvent;
					new_event.sampleOffset = 0;

					new_event.noteOn.noteId = 0;
					new_event.noteOn.channel = 0;
					new_event.noteOn.pitch = event.m_Pitch;
					new_event.noteOn.velocity = event.m_Velocity;

					m_Plugin->eventList.addEvent(new_event);
				}

			}

		}

		//m_Plugin->processData.processContext->state =
		//	data.m_Playing ? Steinberg::Vst::ProcessContext::kPlaying : NULL |
		//	Steinberg::Vst::ProcessContext::kTempoValid | Steinberg::Vst::ProcessContext::kCycleActive | Steinberg::Vst::ProcessContext::kBarPositionValid |
		//	Steinberg::Vst::ProcessContext::kTimeSigValid;

		if (data.m_Playing)
			m_Plugin->processData.processContext->projectTimeSamples = data.m_CurrentSample;

		Steinberg::FUnknownPtr<Steinberg::Vst::IAudioProcessor> processor = m_Plugin->m_Component;

		int busCountIn = m_Plugin->m_Component->getBusCount(Steinberg::Vst::kAudio, Steinberg::Vst::kInput);
		for (int i = 0; i < busCountIn; i++)
		{
			m_Plugin->processData.setChannelBuffer(Steinberg::Vst::BusDirections::kInput, i, 0, buffer.m_Buffer[0]);
			m_Plugin->processData.setChannelBuffer(Steinberg::Vst::BusDirections::kInput, i, 1, buffer.m_Buffer[1]);
		}

		int busCountOut = m_Plugin->m_Component->getBusCount(Steinberg::Vst::kAudio, Steinberg::Vst::kOutput);
		for (int i = 0; i < busCountOut; i++)
		{
			m_Plugin->processData.setChannelBuffer(Steinberg::Vst::BusDirections::kOutput, i, 0, buffer.m_Buffer[0]);
			m_Plugin->processData.setChannelBuffer(Steinberg::Vst::BusDirections::kOutput, i, 1, buffer.m_Buffer[1]);
		}



		Steinberg::Vst::BusInfo busInfoIn = {};
		if (m_Plugin->m_Component->getBusInfo(Steinberg::Vst::kAudio, Steinberg::Vst::kInput, 0, busInfoIn) == Steinberg::kResultTrue)
		{
		}

		Steinberg::Vst::BusInfo busInfoOut = {};
		if (m_Plugin->m_Component->getBusInfo(Steinberg::Vst::kAudio, Steinberg::Vst::kOutput, 0, busInfoOut) == Steinberg::kResultTrue)
		{
		}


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

		//printf("Process");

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




class EffectStackEditor
{
public:
	static BOOL	m_bIsRegistered;
	HWND		m_hWnd;

	int m_SelEffect = -1;

public:
	EffectStackEditor(HWND parent, std::wstring text, UINT x, UINT y, UINT width, UINT height);
	~EffectStackEditor();

	bool AddEffect(std::wstring path);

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