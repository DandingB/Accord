#pragma once
#pragma comment(lib, "winmm.lib")

#include <Windows.h>
#include <mmsystem.h>
#include <thread>
#include <atomic>
#include <condition_variable>
#include <future>
#include <vector>
#include <string>
#include <algorithm>

typedef long long SamplePos;

struct Note;
class AudioData;
struct MIP_AudioData;
struct MIP_Sample;

// Helper functions
void GenerateMIP(MIP_AudioData* &mip, AudioData* data, int spm);
void GenerateMIP2Back(MIP_AudioData* &mip, AudioData* data, int spm);
bool ReadWAVFile(AudioData* &data, std::wstring path);
bool WriteWAVFile(AudioData* data, std::wstring path);

enum class EffectEventType{ NoteOn , NoteOff, NotePlaying };

// Audio processing buffer
struct AudioBuffer
{
	float** m_Buffer;
	int m_BlockSize;
	int m_nChannels;

	AudioBuffer(int blocksize, int numChannels);
	~AudioBuffer();
};

struct EffectEvent
{
	EffectEventType m_EventType;

	int16_t m_Channel = 0;
	int16_t m_Pitch = 0;
	float m_Tuning = 0.f;
	float m_Velocity = 1.f;
};

struct EffectData
{
	SamplePos m_CurrentSample = 0;
	bool m_Playing = false;

	std::vector<EffectEvent> m_Events;
};

// The physical audio processing effect
class Effect 
{
public:
	std::wstring m_Type;
	std::wstring m_Name;
	bool m_Enabled = true;

public:
	virtual void ShowEditor() = 0;
	virtual void CloseEditor() = 0;
	virtual bool IsEditorOpen() = 0;
	virtual void Process(AudioBuffer& audiobuffer, EffectData& data) = 0;
	virtual void Close() = 0;

};

class AudioData
{
public:
	unsigned m_nChannels; // number of channels
	unsigned m_SampleRate; // samples per secord
	unsigned m_BitDepth; // bitdepth (always 32-bit float)
	unsigned m_nSamples; // number of samples
	double m_Length; // length in seconds

	// n channels containing n samples
	std::vector<std::vector<float>> m_Data;

	// Mutex used for protecting m_Data in multithreaded write and reads
	std::mutex m_WriteMutex;

public:
	AudioData();
	~AudioData();

	inline float GetSample(SamplePos i, unsigned channel);
	inline void SetSample(SamplePos i, unsigned channel, float value);
	void AddSample(SamplePos i, unsigned channel, float value);



};

struct MIP_Sample
{
	float highest;
	float lowest;

	MIP_Sample(float hi, float lo)
	{
		highest = hi;
		lowest = lo;
	}
};

struct MIP_AudioData
{
	// Samples per mip sample
	unsigned spm = 0;
	std::vector<MIP_Sample> m_Peaks;
};


#define NUM_BUF 3

class AudioDeviceContext
{
public:
	HWAVEOUT hWaveOut;
	WAVEHDR* header;

	MMTIME time;

	uint32_t* buffer;

	unsigned m_SamplePos = 0;
	unsigned m_Channels;
	AudioData* m_AudioData;

	std::thread m_thread;
	std::atomic<bool> m_bPlaying;
	std::atomic<unsigned int> m_nBlockFree;
	std::condition_variable m_cvBlockNotZero;
	std::mutex m_muxBlockNotZero;

	unsigned int m_nBlockCount;
	unsigned int m_nBlockSamples;
	unsigned int m_nBlockCurrent;

	AudioDeviceContext(unsigned samplerate, unsigned channels);
	~AudioDeviceContext();

	void waveOutProc(HWAVEOUT hwo, UINT uMsg, DWORD_PTR dwParam1, DWORD_PTR dwParam2);
	static void CALLBACK waveOutProcWrap(HWAVEOUT hwo, UINT uMsg, DWORD_PTR dwInstance, DWORD_PTR dwParam1, DWORD_PTR dwParam2);

	void Play(AudioData* data, unsigned pos);
	void StopRec();

	void MainThread();

};


/////////
// Input
/////////

struct AudioMapEntry
{
	AudioData* m_AudioRef; // Where to store the audio
	int m_DeviceChannel; // Channel to pull data from
};

struct AudioMap
{
	std::vector<AudioMapEntry> m_Entries;
};

#define NUM_BUF_IN 3

class AudioRecDevice
{
public:
	HWAVEIN hWaveIn;
	WAVEHDR header[3];

	int nChannels = 2;
	int nBufferSamples = 4800;

	bool m_bActive = false;
	bool m_bRecording = false;

	uint32_t* pBuffer;
	AudioMap m_Mapper;

	std::thread m_thread;
	std::thread m_RecThread;
	std::atomic<int> m_CurrentBlock = 0;
	std::atomic<int> m_CurrentReadBlock = 0;

	std::condition_variable m_cvBlockNotZero;
	std::mutex m_muxBlockNotZero;

	std::condition_variable m_cvBlockFinished;
	std::mutex m_muxBlockFinished;

public:
	AudioRecDevice(int device);
	~AudioRecDevice();

	void StartRec(AudioMap map);
	void StopRec();

	void waveInProc(HWAVEOUT hwo, UINT uMsg, DWORD_PTR dwParam1, DWORD_PTR dwParam2);
	static void CALLBACK waveInProcWrap(HWAVEOUT hwo, UINT uMsg, DWORD_PTR dwInstance, DWORD_PTR dwParam1, DWORD_PTR dwParam2);

	void MainThread();

private:
	void ReadFromDataBlock(int block);
};

