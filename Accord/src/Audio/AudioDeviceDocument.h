#pragma once
#include "CoreAudio.h"
#include "Controls/TrackEditor/Document.h"
#include "VST3/Plugin.h"

extern Plugin_VST3 plugin;

class AudioBuffer
{
	std::atomic<SamplePos> m_HeadSample;
	std::atomic<SamplePos> m_TailSample;

	std::vector<float> m_Samples;
};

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
	std::atomic<unsigned int> m_nBlockFree;
	std::condition_variable m_cvBlockNotZero;
	std::mutex m_muxBlockNotZero;

	int m_nBlockCount;
	int m_nBlockSamples;
	int m_nBlockCurrent;

	PlugAudioBuffer plugbuffer = { 512, 2 };

	AudioDeviceDocument(unsigned samplerate, unsigned channels);
	~AudioDeviceDocument();

	void waveOutProc(HWAVEOUT hwo, UINT uMsg, DWORD_PTR dwParam1, DWORD_PTR dwParam2);
	static void CALLBACK waveOutProcWrap(HWAVEOUT hwo, UINT uMsg, DWORD_PTR dwInstance, DWORD_PTR dwParam1, DWORD_PTR dwParam2);

	void Play(Document* data, SamplePos pos);
	void Stop();

	void OutputThread();
	void InputThread();
	inline void GetSampleAtPos(SamplePos pos, int channel, float& result);
};

