#include "AudioDeviceDocument.h"

//////////////////////
// AudioDeviceDocument
//////////////////////

AudioDeviceDocument::AudioDeviceDocument(unsigned samplerate, unsigned channels)
{
	m_DocumentRef = nullptr;


	m_nBlockCount = 4;
	m_nBlockSamples = 512;
	m_nBlockCurrent = 0;

	m_SampleRate = samplerate;
	m_Channels = channels;

	WAVEFORMATEX pFormat;
	pFormat.wFormatTag = 3;
	pFormat.nChannels = channels;
	pFormat.nSamplesPerSec = samplerate;
	pFormat.wBitsPerSample = 32;
	pFormat.nBlockAlign = pFormat.nChannels * pFormat.wBitsPerSample / 8;
	pFormat.nAvgBytesPerSec = (pFormat.nSamplesPerSec) * (pFormat.nChannels) * (pFormat.wBitsPerSample) / 8;
	pFormat.cbSize = 0;

	// WAVE_MAPPER
	MMRESULT fs = waveOutOpen(&hWaveOut, WAVE_MAPPER, &pFormat, (DWORD_PTR)waveOutProcWrap, (DWORD_PTR)this, CALLBACK_FUNCTION);

	// Allocate Wave|Block Memory
	unsigned blocks_size = m_nBlockCount * m_nBlockSamples * m_Channels;
	buffer = new uint32_t[blocks_size];
	if (buffer == nullptr)
		return;
	ZeroMemory(buffer, sizeof(uint32_t) * m_nBlockCount * m_nBlockSamples * m_Channels);

	header = new WAVEHDR[m_nBlockCount];
	if (header == nullptr)
		return;
	ZeroMemory(header, sizeof(WAVEHDR) * m_nBlockCount);

	// Link headers to block memory
	for (int n = 0; n < m_nBlockCount; n++)
	{
		unsigned buffer_offset = n * m_nBlockSamples * m_Channels;

		header[n].dwBufferLength = m_nBlockSamples * m_Channels * sizeof(uint32_t);
		header[n].lpData = (LPSTR)(buffer + buffer_offset);
		header[n].dwFlags = 0L;
		header[n].dwLoops = 0L;
	}
}
AudioDeviceDocument::~AudioDeviceDocument()
{
	Stop();
	waveOutClose(hWaveOut);


	delete[] buffer;
	delete[] header;
}

void AudioDeviceDocument::Play(Document* data, unsigned pos)
{
	waveOutReset(hWaveOut);

	m_nBlockCurrent = 0;

	m_DocumentRef = data;
	m_SamplePos = pos;

	m_nBlockFree = m_nBlockCount;

	m_bPlaying = true;
	m_thread = std::thread(&AudioDeviceDocument::MainThread, this);

	std::unique_lock<std::mutex> lm(m_muxBlockNotZero);
	m_cvBlockNotZero.notify_one();
}

void AudioDeviceDocument::Stop()
{
	if (m_bPlaying)
	{
		m_bPlaying = false;
		m_thread.join();

		ZeroMemory(buffer, sizeof(uint32_t) * m_nBlockCount * m_nBlockSamples * m_Channels);

		//if (m_nBlockFree != 0)
		//{
		//	// Wait till the last waveOutProc has been run
		//	std::unique_lock<std::mutex> lm(m_muxBlockNotZero);
		//	m_cvBlockNotZero.wait(lm);
		//}
	}
}

void AudioDeviceDocument::waveOutProc(HWAVEOUT hwo, UINT uMsg, DWORD_PTR dwParam1, DWORD_PTR dwParam2)
{
	if (uMsg != WOM_DONE) return;

	m_nBlockFree++; // Now that a block has finished playing, it becomes available for filling again.
	std::unique_lock<std::mutex> lm(m_muxBlockNotZero);
	m_cvBlockNotZero.notify_one();
}

void AudioDeviceDocument::waveOutProcWrap(HWAVEOUT hwo, UINT uMsg, DWORD_PTR dwInstance, DWORD_PTR dwParam1, DWORD_PTR dwParam2)
{
	((AudioDeviceDocument*)dwInstance)->waveOutProc(hwo, uMsg, dwParam1, dwParam2);
}

void AudioDeviceDocument::MainThread()
{
	while (m_bPlaying)
	{
		// Wait for block to become available
		if (m_nBlockFree == 0)
		{
			std::unique_lock<std::mutex> lm(m_muxBlockNotZero);
			m_cvBlockNotZero.wait(lm);
		}
		// Block is here, so use it
		m_nBlockFree--;

		// Prepare block for processing
		if (header[m_nBlockCurrent].dwFlags & WHDR_PREPARED)
			waveOutUnprepareHeader(hWaveOut, &header[m_nBlockCurrent], sizeof(WAVEHDR));

		auto begin = std::chrono::high_resolution_clock::now();

		SamplePos nCurrentBlock = m_nBlockCurrent * m_nBlockSamples * m_Channels;
		SamplePos nDocSamples = m_DocumentRef->m_TimeLength * (double)m_SampleRate;
		SamplePos iCurrentGloablSample = m_SamplePos;
		SamplePos iCurrentBlockData;

 		if (m_SamplePos < nDocSamples - m_nBlockSamples)
		{
			for (int iSample = 0; iSample < m_nBlockSamples; iSample++)
			{
				for (int iChannels = 0; iChannels < m_Channels; iChannels++)
				{
					iCurrentBlockData = nCurrentBlock + iSample * m_Channels + iChannels;

					float finalSample = 0.0;
					GetSampleAtPos(iCurrentGloablSample, finalSample);
					std::memcpy(&buffer[iCurrentBlockData], &finalSample, sizeof(float));
				}

				iCurrentGloablSample++;
			}
		}
		else
			m_SamplePos = 0;

		m_SamplePos += m_nBlockSamples;

		auto end = std::chrono::high_resolution_clock::now();

		std::wstring str = L"MainThread() took: " + std::to_wstring(std::chrono::duration_cast<std::chrono::nanoseconds>(end - begin).count()) + L" ns!";

		OutputDebugString(str.c_str());
		OutputDebugString(L"\n");

		// Send block to sound device
		waveOutPrepareHeader(hWaveOut, &header[m_nBlockCurrent], sizeof(WAVEHDR));
		waveOutWrite(hWaveOut, &header[m_nBlockCurrent], sizeof(WAVEHDR));
		m_nBlockCurrent++;
		m_nBlockCurrent %= m_nBlockCount;

	}
}

inline void AudioDeviceDocument::GetSampleAtPos(SamplePos pos, float& result)
{
	//auto begin = std::chrono::high_resolution_clock::now();

	double time = (double)pos / (double)m_SampleRate;
	for (Track& track : m_DocumentRef->m_Tracks)
	{
		if (track.m_Mute)
			continue;

		if (m_DocumentRef->m_bIsOneTrackSolo and !track.m_Solo)
			continue;

		for (Clip& clip : track.m_Clips)
		{
			if (clip.m_Audio and !clip.m_RecordingClip)
			{
				if (time > clip.m_StartPos and time < clip.m_StartPos + clip.m_Length)
				{
					SamplePos audioStartPos = clip.m_AudioStartPos * (double)m_SampleRate;
					result += clip.m_Audio->m_Data->GetSample(pos - audioStartPos, 0);
				}
			}
		}
	}

	//auto end = std::chrono::high_resolution_clock::now();

	//std::wstring str = L"MainThread() took: " + std::to_wstring(std::chrono::duration_cast<std::chrono::nanoseconds>(end - begin).count()) + L" ns!";

	//OutputDebugString(str.c_str());
	//OutputDebugString(L"\n");

}

