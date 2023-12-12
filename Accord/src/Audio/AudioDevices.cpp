#include "CoreAudio.h"

//////////////////////
// AudioDeviceContext
//////////////////////

AudioDeviceContext::AudioDeviceContext(unsigned samplerate, unsigned channels)
{
	m_AudioData = nullptr;

	m_nBlockCount = 4;
	m_nBlockSamples = 512;
	m_nBlockCurrent = 0;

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
	for (unsigned int n = 0; n < m_nBlockCount; n++)
	{
		unsigned buffer_offset = n * m_nBlockSamples * m_Channels;

		header[n].dwBufferLength = m_nBlockSamples * m_Channels * sizeof(uint32_t);
		header[n].lpData = (LPSTR)(buffer + buffer_offset);
		header[n].dwFlags = 0L;
		header[n].dwLoops = 0L;
	}
	time.wType = TIME_SAMPLES;
}
AudioDeviceContext::~AudioDeviceContext()
{
	StopRec();
	waveOutClose(hWaveOut);


	delete[] buffer;
	delete[] header;
}

void AudioDeviceContext::Play(AudioData* data, unsigned pos)
{
	waveOutReset(hWaveOut);

	m_nBlockCurrent = 0;

	m_AudioData = data;
	m_SamplePos = pos;

	m_nBlockFree = m_nBlockCount;

	m_bPlaying = true;
	m_thread = std::thread(&AudioDeviceContext::MainThread, this);

	std::unique_lock<std::mutex> lm(m_muxBlockNotZero);
	m_cvBlockNotZero.notify_one();
}

void AudioDeviceContext::StopRec()
{
	if (m_bPlaying)
	{
		m_bPlaying = false;
		m_thread.join();

		//if (m_nBlockFree != 0)
		//{
		//	// Wait till the last waveOutProc has been run
		//	std::unique_lock<std::mutex> lm(m_muxBlockNotZero);
		//	m_cvBlockNotZero.wait(lm);
		//}
	}
}

void AudioDeviceContext::waveOutProc(HWAVEOUT hwo, UINT uMsg, DWORD_PTR dwParam1, DWORD_PTR dwParam2)
{
	if (uMsg != WOM_DONE) return;

	m_nBlockFree++; // Now that a block has finished playing, it becomes available for filling again.
	std::unique_lock<std::mutex> lm(m_muxBlockNotZero);
	m_cvBlockNotZero.notify_one();
}

void AudioDeviceContext::waveOutProcWrap(HWAVEOUT hwo, UINT uMsg, DWORD_PTR dwInstance, DWORD_PTR dwParam1, DWORD_PTR dwParam2)
{
	((AudioDeviceContext*)dwInstance)->waveOutProc(hwo, uMsg, dwParam1, dwParam2);
}

void AudioDeviceContext::MainThread()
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

		int nCurrentBlock = m_nBlockCurrent * m_nBlockSamples * m_Channels;
		unsigned uDataSize = m_nBlockSamples * m_Channels * sizeof(float);
		unsigned uDataPos = m_SamplePos * m_Channels;

		if (m_SamplePos < m_AudioData->m_nSamples - m_nBlockSamples)
			std::memcpy(&buffer[nCurrentBlock], &m_AudioData->m_Data[uDataPos], uDataSize);
		else
			m_SamplePos = 0;

		m_SamplePos += m_nBlockSamples;

		// Send block to sound device
		waveOutPrepareHeader(hWaveOut, &header[m_nBlockCurrent], sizeof(WAVEHDR));
		waveOutWrite(hWaveOut, &header[m_nBlockCurrent], sizeof(WAVEHDR));
		m_nBlockCurrent++;
		m_nBlockCurrent %= m_nBlockCount;

	}
}

//////////////////////
// AudioRecContext
//////////////////////

AudioRecDevice::AudioRecDevice(int device)
{
	WAVEFORMATEX pFormat;
	pFormat.wFormatTag = 3; // simple, uncompressed format
	pFormat.nChannels = nChannels; // 1=mono, 2=stereo
	pFormat.nSamplesPerSec = 48000;
	pFormat.wBitsPerSample = 32; // 16 for high quality, 8 for telephone-grade
	pFormat.nBlockAlign = pFormat.nChannels * pFormat.wBitsPerSample / 8;
	pFormat.nAvgBytesPerSec = (pFormat.nSamplesPerSec) * (pFormat.nChannels) * (pFormat.wBitsPerSample) / 8;
	pFormat.cbSize = 0;

	pBuffer = new uint32_t[nBufferSamples * NUM_BUF_IN * nChannels];
	ZeroMemory(pBuffer, sizeof(uint32_t) * NUM_BUF_IN * nBufferSamples * nChannels);

	waveInOpen(&hWaveIn, device, &pFormat, (DWORD_PTR)waveInProcWrap, (DWORD_PTR)this, CALLBACK_FUNCTION);

	// initialize all headers in the queue
	for (int i = 0; i < NUM_BUF_IN; i++)
	{
		header[i].lpData = (LPSTR)&pBuffer[i * nBufferSamples * nChannels];
		header[i].dwBufferLength = nBufferSamples * nChannels * sizeof(uint32_t);
		header[i].dwFlags = 0L;
		header[i].dwLoops = 0L;
		waveInPrepareHeader(hWaveIn, &header[i], sizeof(WAVEHDR));
	}

	m_CurrentBlock = 0;
	m_bActive = true;

	waveInAddBuffer(hWaveIn, &header[0], sizeof(WAVEHDR));
	waveInStart(hWaveIn);
	
	m_thread = std::thread(&AudioRecDevice::MainThread, this);

}

AudioRecDevice::~AudioRecDevice()
{
	m_bActive = false;
	m_thread.join();

	waveInStop(hWaveIn);
	waveInClose(hWaveIn);
	delete[] pBuffer;

	for (int i = 0; i < NUM_BUF_IN; i++)
		waveInUnprepareHeader(hWaveIn, &header[i], sizeof(WAVEHDR));
 }

void AudioRecDevice::StartRec(AudioMap map)
{
	m_Mapper = map;
	std::string test = '\n' + std::to_string(m_CurrentBlock) + '\n';
	OutputDebugStringA(test.c_str());

	//m_CurrentBlock = 0;

	// Wait for new block to start
	std::unique_lock<std::mutex> lm(m_muxBlockNotZero);
	m_cvBlockNotZero.wait(lm);

	m_bRecording = true;
}

void AudioRecDevice::StopRec()
{
	if (m_bRecording)
	{
		m_bRecording = false;
	}
}

void AudioRecDevice::waveInProc(HWAVEOUT hwo, UINT uMsg, DWORD_PTR dwParam1, DWORD_PTR dwParam2)
{
	if (uMsg != WIM_DATA) return;

	std::unique_lock<std::mutex> lm(m_muxBlockFinished);
	m_cvBlockFinished.notify_one();

}

void AudioRecDevice::waveInProcWrap(HWAVEOUT hwo, UINT uMsg, DWORD_PTR dwInstance, DWORD_PTR dwParam1, DWORD_PTR dwParam2)
{
	((AudioRecDevice*)dwInstance)->waveInProc(hwo, uMsg, dwParam1, dwParam2);
}

void AudioRecDevice::MainThread()
{
	while (m_bActive)
	{
		// Wait for waveInProc
		std::unique_lock<std::mutex> lm(m_muxBlockFinished);
		m_cvBlockFinished.wait(lm);

		// Notify new block to start
		std::unique_lock<std::mutex> lm2(m_muxBlockNotZero);
		m_cvBlockNotZero.notify_one();	

		if (m_bRecording)
			ReadFromDataBlock(m_CurrentBlock);

		//OutputDebugStringA(std::to_string(m_CurrentBlock).c_str());

		m_CurrentBlock++;
		if (m_CurrentBlock >= NUM_BUF_IN) m_CurrentBlock = 0;

		waveInAddBuffer(hWaveIn, &header[m_CurrentBlock], sizeof(WAVEHDR));	
	}
}

void AudioRecDevice::ReadFromDataBlock(int block)
{
	int samplesRecorded = header[block].dwBytesRecorded / sizeof(uint32_t);

	for (int i = 0; i < samplesRecorded; i++)
	{
		float sample;
		memcpy(&sample, &pBuffer[block * nBufferSamples * nChannels + i], sizeof(uint32_t));

		int channel = i % nChannels;
		for (AudioMapEntry entry : m_Mapper.m_Entries)
		{
			if (entry.m_DeviceChannel == channel)
			{
				if (entry.m_AudioRef->m_Data[0].capacity() == entry.m_AudioRef->m_Data[0].size())
				{
					OutputDebugString(L"Reallocation with next push_back()\n");
				}
				std::lock_guard<std::mutex> lock(entry.m_AudioRef->m_WriteMutex);

				entry.m_AudioRef->m_Data[0].push_back(sample);
				entry.m_AudioRef->m_nSamples = (int)entry.m_AudioRef->m_Data[0].size() / entry.m_AudioRef->m_nChannels;
			}
		}
	}	
}
