#pragma once
#include "CoreAudio.h"
#include "Controls/TrackEditor/Document.h"
#include "AudioClipManager.h"
#include "VST3/Plugin.h"
#include "MIDI/MIDIEventRecorder.h"

class AudioDeviceDocument
{
public:
	HWAVEOUT hWaveOut;
	WAVEHDR* header;

	Document* m_DocumentRef; // The document we will be playing from
	float* buffer;		 // The audio buffers

	SamplePos m_SamplePos = 0;
	int m_SampleRate;
	int m_Channels;

	std::thread m_tOutput;
	std::thread m_tInput;
	std::atomic<bool> m_bPlaying;
	std::atomic<bool> m_bProcessing;
	std::atomic<unsigned int> m_nBlockFree;
	std::condition_variable m_cvBlockNotZero;
	std::mutex m_muxBlockNotZero;

	int m_nBlockCount;
	int m_nBlockSamples;
	int m_nBlockCurrent;

	AudioBuffer m_TrackBuffer = { 512, 2 };
	AudioBuffer m_FinalBuffer = { 512, 2 };

	std::vector<MIDIEvent>* m_MIDIEvents;
	MIDIEventRecorder* m_RefMIDI;

	double m_WindowAlpha = 0.01; // In seconds

	AudioDeviceDocument(unsigned samplerate, unsigned channels, Document* doc);
	~AudioDeviceDocument();

	void waveOutProc(HWAVEOUT hwo, UINT uMsg, DWORD_PTR dwParam1, DWORD_PTR dwParam2);
	static void CALLBACK waveOutProcWrap(HWAVEOUT hwo, UINT uMsg, DWORD_PTR dwInstance, DWORD_PTR dwParam1, DWORD_PTR dwParam2);

	void StartProcessing(MIDIEventRecorder* midiRef);
	void StopProcessing();

	void Play();
	void StopRec();

	void OutputThread();

	inline void FillTrackBuffer(SamplePos& docPos, Track& track, AudioBuffer& buffer);
	inline void GetSampleAtPos(SamplePos pos, int channel, float& result);
};


