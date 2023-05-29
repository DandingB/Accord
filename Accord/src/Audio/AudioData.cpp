#include "CoreAudio.h"

AudioData::AudioData()
{
	m_nChannels = 0;
	m_SampleRate = 0;
	m_BitDepth = 0;
	m_nSamples = 0;
	m_Length = 0.0;
}

AudioData::~AudioData()
{
}

inline float AudioData::GetSample(SamplePos i, unsigned channel)
{
	if (i >= m_nSamples or channel >= m_nChannels)
		return 0.0f;

	//SamplePos position = i * m_nChannels + channel;
	return m_Data[channel][i];
}

inline void AudioData::SetSample(SamplePos i, unsigned channel, float value)
{
	if (i >= m_nSamples or channel >= m_nChannels)
		return;

	//SamplePos position = i * m_nChannels + channel;
	m_Data[channel][i] = value;
}

void AudioData::AddSample(SamplePos i, unsigned channel, float value)
{
	if (i >= m_nSamples or channel >= m_nChannels)
		return;

	//SamplePos position = i * m_nChannels + channel;
	m_Data[channel][i] += value;
}

void GenerateMIP(MIP_AudioData*& mip, AudioData* data, int spm)
{
	float highest = 0;
	float lowest = 0;

	int sampleCount = 0;

	if (data == nullptr)
		return;

	if (mip == nullptr)
		mip = new MIP_AudioData();


	mip->spm = spm;

	for (int i = 0; i < (int)data->m_nSamples - 1; i++)
	{
		if (sampleCount == 0)
		{
			highest = data->GetSample(i, 0);
			lowest = data->GetSample(i, 0);
		}
		else
		{
			if (data->GetSample(i, 0) > highest) { highest = data->GetSample(i, 0); }
			if (data->GetSample(i, 0) < lowest) { lowest = data->GetSample(i, 0); }
		}

		if (sampleCount == spm - 1)
		{
			if (data->GetSample(i + 1, 0) > highest) { highest = data->GetSample(i + 1, 0); }
			if (data->GetSample(i + 1, 0) < lowest) { lowest = data->GetSample(i + 1, 0); }

			mip->m_Peaks.push_back(MIP_Sample(highest, lowest));
			sampleCount = 0;
		}
		else
		{
			sampleCount += 1;
		}
	}
}

void GenerateMIP2Back(MIP_AudioData*& mip, AudioData* data, int spm)
{
	std::lock_guard<std::mutex> lock(data->m_WriteMutex);

	int nSamples = (int)data->m_Data[0].size();
	int samplePos = (int)mip->m_Peaks.size() * spm;
	int samplesAccum = nSamples - samplePos;

	float highest = 0;
	float lowest = 0;

	while (samplesAccum >= spm)
	{
		for (int i = 0; i < spm; i++)
		{
			int sampleMIPPos = samplePos + i;

			float test = data->GetSample(sampleMIPPos, 0);
			if (test > highest)
				highest = data->GetSample(sampleMIPPos, 0);

			if (data->GetSample(sampleMIPPos, 0) < lowest)
				lowest = data->GetSample(sampleMIPPos, 0);
		}

		mip->m_Peaks.push_back(MIP_Sample(highest, lowest));

		samplePos = (int)mip->m_Peaks.size() * spm;
		samplesAccum = (int)data->m_Data[0].size() - samplePos;

		highest = 0.0;
		lowest = 0.0;
	}
}

AudioBuffer::AudioBuffer(int blocksize, int numChannels)
{
	m_Buffer = nullptr;
	m_BlockSize = blocksize;
	m_nChannels = numChannels;

	if (m_nChannels > 0)
	{
		m_Buffer = new float* [m_nChannels];
		for (int i = 0; i < m_nChannels; i++)
		{
			m_Buffer[i] = new float[m_BlockSize];
			memset(m_Buffer[i], 0, m_BlockSize * sizeof(float));
		}
	}
}

AudioBuffer::~AudioBuffer()
{
	if (m_nChannels > 0)
	{
		for (int i = 0; i < m_nChannels; i++)
			delete[] m_Buffer[i];
		delete[] m_Buffer;
	}
}
