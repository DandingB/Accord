#include "AudioClipManager.h"

std::vector<AudioClip*> AudioClipManager::m_Clips;

bool AudioClip::LoadAudioFile(std::wstring filename)
{
	m_Data = new AudioData;

	if (!ReadWAVFile(m_Data, filename))
		return false;

	if (m_Data->m_SampleRate != 48000) // TODO: Add support for other sample rates
		return false;

	m_MIP = nullptr;
	GenerateMIP(m_MIP, m_Data, 512);

	m_Path = filename;

	return true;
}

bool AudioClip::SaveAudioFile(std::wstring filename)
{
	if (!WriteWAVFile(m_Data, filename))
		return false;

	return true;
}

AudioClip::AudioClip()
{
	m_Data = nullptr;
	m_MIP = nullptr;
}

void AudioClip::Release()
{
	delete m_Data;
	delete m_MIP;
}

void AudioClipManager::AddClip(AudioClip* clip)
{
	m_Clips.push_back(clip);
}

void AudioClipManager::ReleaseClip(int clip)
{
	if (clip < 0 or clip > m_Clips.size() - 1)
		return;

	m_Clips[clip]->Release();
	m_Clips.erase(m_Clips.begin() + clip);
}

void AudioClipManager::Release()
{
	for (AudioClip* clip : m_Clips)
		clip->Release();
}

std::vector<AudioClip*>& AudioClipManager::GetClips()
{
	return m_Clips;
}
