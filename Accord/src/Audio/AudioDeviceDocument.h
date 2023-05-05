#pragma once
#include "CoreAudio.h"
#include "Controls/TrackEditor/Document.h"

class AudioDeviceDocument
{
public:
	HWAVEOUT hWaveOut;
	WAVEHDR* header;

	Document* m_DocumentRef; // The document we will be playing from
	uint32_t* buffer;		 // The audio buffers

	SamplePos m_SamplePos = 0;
	int m_SampleRate;
	int m_Channels;

	std::thread m_thread;
	std::atomic<bool> m_bPlaying;
	std::atomic<unsigned int> m_nBlockFree;
	std::condition_variable m_cvBlockNotZero;
	std::mutex m_muxBlockNotZero;

	int m_nBlockCount;
	int m_nBlockSamples;
	int m_nBlockCurrent;

	AudioDeviceDocument(unsigned samplerate, unsigned channels);
	~AudioDeviceDocument();

	void waveOutProc(HWAVEOUT hwo, UINT uMsg, DWORD_PTR dwParam1, DWORD_PTR dwParam2);
	static void CALLBACK waveOutProcWrap(HWAVEOUT hwo, UINT uMsg, DWORD_PTR dwInstance, DWORD_PTR dwParam1, DWORD_PTR dwParam2);

	void Play(Document* data, unsigned pos);
	void Stop();

	void MainThread();
	inline void GetSampleAtPos(SamplePos pos, float& result);
};

