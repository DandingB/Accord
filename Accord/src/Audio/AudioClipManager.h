#pragma once
#include "CoreAudio.h"

class AudioClip
{
public:
	// Audio data
	AudioData* m_Data;

	// Display data
	MIP_AudioData* m_MIP;

	// Name of the audio clip
	std::wstring m_Name;

public:
	AudioClip();

	bool LoadAudioFile(std::wstring filename);
	void Release();
};


class AudioClipManager
{
	// Collection of clips in memory
	static std::vector<AudioClip*> m_Clips;

public:
	static void AddClip(AudioClip* clip);
	static void ReleaseClip(int clip);
	static void Release();


	static std::vector<AudioClip*>& GetClips();
};