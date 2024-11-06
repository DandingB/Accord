#include "AudioDeviceDocument.h"

//////////////////////
// AudioDeviceDocument
//////////////////////

AudioDeviceDocument::AudioDeviceDocument(unsigned samplerate, unsigned channels, Document* doc)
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
	MMRESULT res = waveOutOpen(&hWaveOut, WAVE_MAPPER, &pFormat, (DWORD_PTR)waveOutProcWrap, (DWORD_PTR)this, CALLBACK_FUNCTION);
	if (res != 0)
		OutputDebugString(L"waveOutOpen failed!");

	// Allocate Wave|Block Memory
	unsigned blocks_size = m_nBlockCount * m_nBlockSamples * m_Channels;
	buffer = new float[blocks_size];
	if (buffer == nullptr)
		return;
	ZeroMemory(buffer, sizeof(float) * m_nBlockCount * m_nBlockSamples * m_Channels);

	header = new WAVEHDR[m_nBlockCount];
	if (header == nullptr)
		return;
	ZeroMemory(header, sizeof(WAVEHDR) * m_nBlockCount);

	// Link headers to block memory
	for (int n = 0; n < m_nBlockCount; n++)
	{
		unsigned buffer_offset = n * m_nBlockSamples * m_Channels;

		header[n].dwBufferLength = m_nBlockSamples * m_Channels * sizeof(float);
		header[n].lpData = (LPSTR)(buffer + buffer_offset);
		header[n].dwFlags = 0L;
		header[n].dwLoops = 0L;
	}


	m_DocumentRef = doc;
	m_SamplePos = 0;

	m_MIDIEvents = nullptr;

}
AudioDeviceDocument::~AudioDeviceDocument()
{
	delete[] buffer;
	delete[] header;
}

void AudioDeviceDocument::StartProcessing(MIDIEventRecorder* midiRef)
{
	waveOutReset(hWaveOut);

	m_RefMIDI = midiRef;

	//// Check available MIDI ports.
	//unsigned int nPorts = midiin->getPortCount();
	//if (nPorts == 0) {
	//}
	//midiin->openPort(0);

	//// Don't ignore sysex, timing, or active sensing messages.
	//midiin->ignoreTypes(false, false, false);


	m_nBlockCurrent = 0;
	m_nBlockFree = m_nBlockCount;

	m_bProcessing = true;
	m_tOutput = std::thread(&AudioDeviceDocument::OutputThread, this);


}

void AudioDeviceDocument::StopProcessing()
{
	m_bProcessing = false;
	m_bPlaying = false;

	m_tOutput.join();

	Sleep(100);
	waveOutClose(hWaveOut);
}

void AudioDeviceDocument::Play()
{
	m_bPlaying = true;
}

void AudioDeviceDocument::StopRec()
{
	m_bPlaying = false;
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

void AudioDeviceDocument::OutputThread()
{
	while (m_bProcessing)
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

		auto begin = std::chrono::high_resolution_clock::now(); // Performance mesaure start <-----------------

		memset(&m_FinalBuffer.m_Buffer[0][0], 0, sizeof(float) * m_FinalBuffer.m_BlockSize);
		memset(&m_FinalBuffer.m_Buffer[1][0], 0, sizeof(float) * m_FinalBuffer.m_BlockSize);

		SamplePos nCurrentBlock = m_nBlockCurrent * m_nBlockSamples * m_Channels;
		SamplePos nDocSamples = m_DocumentRef->m_TimeLength * (double)m_SampleRate;
		
		if (m_SamplePos < nDocSamples - m_nBlockSamples)
		{
			int iTrack = 0;
			std::lock_guard<std::mutex> lock(m_DocumentRef->m_WriteMutex);
			for (Track& track : m_DocumentRef->m_Tracks)
			{
				memset(&m_TrackBuffer.m_Buffer[0][0], 0, sizeof(float) * m_TrackBuffer.m_BlockSize);
				memset(&m_TrackBuffer.m_Buffer[1][0], 0, sizeof(float) * m_TrackBuffer.m_BlockSize);

				// Fill track buffer with audio
				if (m_bPlaying)
					FillTrackBuffer(m_SamplePos, track, m_TrackBuffer);

				// Process effect stack
				for (Effect* effect : track.m_Effects)
				{ 
					if (effect->m_Enabled)
					{
						EffectData data;
						data.m_Playing = m_bPlaying;
						data.m_CurrentSample = m_SamplePos;

						for (Clip& clip : track.m_Clips)
						{
							if (clip.m_Type != ClipType::CLIP_MIDI)
								continue;

							// Check clip MIDI Events
							for (Note& note : clip.m_Notes.m_Notes)
							{
								double bufferStart = (double)m_SamplePos / 48000.0;
								double bufferEnd = (double)(m_SamplePos + m_nBlockSamples) / 48000.0;

								if (clip.m_StartPos + note.m_StartPos >= bufferStart and clip.m_StartPos + note.m_StartPos < bufferEnd)
								{
									EffectEvent newEvent;
									newEvent.m_Pitch = note.m_Pitch;
									newEvent.m_Velocity = note.m_Velocity;
									newEvent.m_Tuning = note.m_Tuning;
									newEvent.m_EventType = EffectEventType::NoteOn;
									data.m_Events.push_back(newEvent);
								}
								if (clip.m_StartPos + note.m_StartPos + note.m_Length >= bufferStart and clip.m_StartPos + note.m_StartPos + note.m_Length < bufferEnd)
								{
									EffectEvent newEvent;
									newEvent.m_Pitch = note.m_Pitch;
									newEvent.m_Velocity = note.m_Velocity;
									newEvent.m_Tuning = note.m_Tuning;
									newEvent.m_EventType = EffectEventType::NoteOff;
									data.m_Events.push_back(newEvent);
								}
								if (clip.m_StartPos + note.m_StartPos <= bufferStart and clip.m_StartPos + note.m_StartPos + note.m_Length > bufferEnd)
								{
									EffectEvent newEvent;
									newEvent.m_Pitch = note.m_Pitch;
									newEvent.m_Velocity = note.m_Velocity;
									newEvent.m_Tuning = note.m_Tuning;
									newEvent.m_EventType = EffectEventType::NotePlaying;
									data.m_Events.push_back(newEvent);
								}
							}
						}
						
						// Check realtime MIDI events
						if (track.m_Record)
						{	
							std::unique_lock<std::mutex> lm(m_RefMIDI->m_muxEditEvents);
							for (MIDIEvent event : m_RefMIDI->m_PendingMIDIEvents)
							{
								if (event.m_EventType == MIDIEvent::NoteOn)
								{
									EffectEvent newEvent;
									newEvent.m_Pitch = event.m_Pitch;
									newEvent.m_Velocity = event.m_Velocity;
									newEvent.m_Tuning = event.m_Tuning;
									newEvent.m_EventType = EffectEventType::NoteOn;
									data.m_Events.push_back(newEvent);
								}
								else
								{
									EffectEvent newEvent;
									newEvent.m_Pitch = event.m_Pitch;
									newEvent.m_Velocity = 0.0;
									newEvent.m_Tuning = event.m_Tuning;
									newEvent.m_EventType = EffectEventType::NoteOff;
									data.m_Events.push_back(newEvent);
								}
							}

							m_RefMIDI->m_PendingMIDIEvents.clear();
						}

						effect->Process(m_TrackBuffer, data);
					}
				}

				// Sum the processed track buffer to final buffer
				const int aligendN = m_nBlockSamples - m_nBlockSamples % 4;
				for (int i = 0; i < aligendN; i += 4)
				{
					_mm_storeu_ps(&m_FinalBuffer.m_Buffer[0][i], _mm_add_ps(_mm_loadu_ps(&m_FinalBuffer.m_Buffer[0][i]), _mm_loadu_ps(&m_TrackBuffer.m_Buffer[0][i])));
					_mm_storeu_ps(&m_FinalBuffer.m_Buffer[1][i], _mm_add_ps(_mm_loadu_ps(&m_FinalBuffer.m_Buffer[1][i]), _mm_loadu_ps(&m_TrackBuffer.m_Buffer[1][i])));
				}

				iTrack++;
			}

			// Interleave left and right channel
			const int aligendN = m_nBlockSamples - m_nBlockSamples % 2;
			for (int i = 0; i < aligendN; i += 2)
			{
				_mm_storeu_ps(&buffer[nCurrentBlock + i * 2], _mm_unpacklo_ps(_mm_loadu_ps(&m_FinalBuffer.m_Buffer[0][i]), _mm_loadu_ps(&m_FinalBuffer.m_Buffer[1][i])));
			}
		
		}
		else
			m_SamplePos = 0;
		
		if (m_bPlaying)
			m_SamplePos += m_nBlockSamples;


		auto end = std::chrono::high_resolution_clock::now(); // Performance mesaure end <-----------------
		//std::wstring str = L"MainThread() took: " + std::to_wstring(std::chrono::duration_cast<std::chrono::nanoseconds>(end - begin).count()) + L" ns!";
		//OutputDebugString(str.c_str());
		//OutputDebugString(L"\n");

		// Send block to sound device
		waveOutPrepareHeader(hWaveOut, &header[m_nBlockCurrent], sizeof(WAVEHDR));
		waveOutWrite(hWaveOut, &header[m_nBlockCurrent], sizeof(WAVEHDR));
		m_nBlockCurrent++;
		m_nBlockCurrent %= m_nBlockCount;
	}
}

double window(double alpha, double windowStart, double windowEnd, double currentSampleTime)
{
	if (currentSampleTime <= windowStart || currentSampleTime >= windowEnd)
	{
		return 0.0;  // Sample outside the window range
	}
	else if (currentSampleTime > windowStart and currentSampleTime < windowStart + alpha)
	{
		return (currentSampleTime - windowStart) / alpha; // Ramp up
	}
	else if (currentSampleTime >= windowStart + alpha and currentSampleTime <= windowEnd - alpha)
	{
		return 1.0; // Flat top
	}
	else if (currentSampleTime > windowEnd - alpha and currentSampleTime < windowEnd)
	{
		return (windowEnd - currentSampleTime) / alpha; // Ramp down
	}
}

inline void AudioDeviceDocument::FillTrackBuffer(SamplePos& docPos, Track& track, AudioBuffer& buffer)
{
	SamplePos audioStartPos;

	for (Clip& clip : track.m_Clips)
	{
		if (clip.m_Type == ClipType::CLIP_AUDIO and clip.m_Audio and !clip.m_RecordingClip)
		{
			audioStartPos = clip.m_AudioStartPos * (double)m_SampleRate;

			const int aligendN = m_nBlockSamples - m_nBlockSamples % 4;
			for (int i = 0; i < aligendN; i += 4)
			{
				SamplePos audioDataPos = docPos - audioStartPos + i;
				double time = (double)(docPos + i) / (double)m_SampleRate;

				if (time > clip.m_StartPos and time < clip.m_StartPos + clip.m_Length and audioDataPos + 4 < clip.m_Audio->m_Data->m_nSamples)
				{
					double volume = track.m_Automation[0].ValueAtTime(time);
					double panning = track.m_Automation[1].ValueAtTime(time);

					double channelmapL = 0 * -4 + 2;
					double channelmapR = 1 * -4 + 2;
					double panvalueL = panning / channelmapL + 0.5;
					double panvalueR = panning / channelmapR + 0.5;

					double sampleMask = window(m_WindowAlpha, clip.m_StartPos, clip.m_StartPos + clip.m_Length, time);
					float windowMaskL[4] = { sampleMask * volume * panvalueL, sampleMask * volume * panvalueL, sampleMask * volume * panvalueL, sampleMask * volume * panvalueL };
					float windowMaskR[4] = { sampleMask * volume * panvalueR, sampleMask * volume * panvalueR, sampleMask * volume * panvalueR, sampleMask * volume * panvalueR };

					_mm_storeu_ps(&buffer.m_Buffer[0][i],
						_mm_add_ps(
							_mm_loadu_ps(&buffer.m_Buffer[0][i]),
							_mm_mul_ps(_mm_loadu_ps(&clip.m_Audio->m_Data->m_Data[0][audioDataPos]), _mm_loadu_ps(windowMaskL)))
					);

					_mm_storeu_ps(&buffer.m_Buffer[1][i],
						_mm_add_ps(
							_mm_loadu_ps(&buffer.m_Buffer[1][i]),
							_mm_mul_ps(_mm_loadu_ps(&clip.m_Audio->m_Data->m_Data[0][audioDataPos]), _mm_loadu_ps(windowMaskR)))
					);

										
					//_mm_storeu_ps(&buffer.m_Buffer[0][i], _mm_add_ps(_mm_loadu_ps(&buffer.m_Buffer[0][i]),_mm_loadu_ps(&clip.m_Audio->m_Data->m_Data[0][audioDataPos])));
					//_mm_storeu_ps(&buffer.m_Buffer[1][i], _mm_add_ps(_mm_loadu_ps(&buffer.m_Buffer[1][i]),_mm_loadu_ps(&clip.m_Audio->m_Data->m_Data[0][audioDataPos])));

				}
			}
		}
	}

}

inline void AudioDeviceDocument::GetSampleAtPos(SamplePos pos, int channel, float& result)
{
	double time = (double)pos / (double)m_SampleRate;
	for (Track& track : m_DocumentRef->m_Tracks)
	{
		if (track.m_Mute)
			continue;

		if (m_DocumentRef->m_bIsOneTrackSolo and !track.m_Solo)
			continue;

		double volume = track.m_Automation[0].ValueAtTime(time);
		double panning = track.m_Automation[1].ValueAtTime(time);

		double channelmap = channel * -4 + 2;
		double panvalue = panning / channelmap + 0.5;

		for (Clip& clip : track.m_Clips)
		{
			if (clip.m_Audio and !clip.m_RecordingClip)
			{
				if (time > clip.m_StartPos and time < clip.m_StartPos + clip.m_Length)
				{
					SamplePos audioStartPos = clip.m_AudioStartPos * (double)m_SampleRate;
					result += clip.m_Audio->m_Data->GetSample(pos - audioStartPos, 0) * panvalue * volume;
				}
			}
		}
	}
}

//
//
//if (m_SamplePos < nDocSamples - m_nBlockSamples)
//{
//	for (int iSample = 0; iSample < m_nBlockSamples; iSample++)
//	{
//		for (int iChannels = 0; iChannels < m_Channels; iChannels++)
//		{
//			iCurrentBlockData = nCurrentBlock + iSample * m_Channels + iChannels;
//
//			float finalSample = 0.0;
//			GetSampleAtPos(iCurrentGloablSample, iChannels, finalSample);
//			std::memcpy(&buffer[iCurrentBlockData], &finalSample, sizeof(float));
//		}
//
//		iCurrentGloablSample++;
//	}
//}
//else
//m_SamplePos = 0;



//
//if (m_SamplePos < nDocSamples - m_nBlockSamples)
//{
//	for (int iSample = 0; iSample < m_nBlockSamples; iSample++)
//	{
//		for (int iChannels = 0; iChannels < m_Channels; iChannels++)
//		{
//			iCurrentBlockData = nCurrentBlock + iSample * m_Channels + iChannels;
//
//			float finalSample = 0.0;
//			GetSampleAtPos(iCurrentGloablSample, iChannels, finalSample);
//			std::memcpy(&m_TrackBuffer.m_Buffer[iChannels][iSample], &finalSample, sizeof(float));
//		}
//
//		iCurrentGloablSample++;
//	}
//
//	Steinberg::FUnknownPtr<Steinberg::Vst::IAudioProcessor> processor = plugin.m_Component;
//
//	plugin.processData.setChannelBuffer(Steinberg::Vst::BusDirections::kInput, 0, 0, m_TrackBuffer.m_Buffer[0]);
//	plugin.processData.setChannelBuffer(Steinberg::Vst::BusDirections::kInput, 0, 1, m_TrackBuffer.m_Buffer[1]);
//	plugin.processData.setChannelBuffer(Steinberg::Vst::BusDirections::kOutput, 0, 0, m_TrackBuffer.m_Buffer[0]);
//	plugin.processData.setChannelBuffer(Steinberg::Vst::BusDirections::kOutput, 0, 1, m_TrackBuffer.m_Buffer[1]);
//
//	if (processor->process(plugin.processData) != Steinberg::kResultOk)
//		return;
//
//	// Interleave left and right channel
//	const int aligendN = m_nBlockSamples - m_nBlockSamples % 2;
//	for (int i = 0; i < aligendN; i += 2)
//	{
//		_mm_storeu_ps(&buffer[nCurrentBlock + i * 2], _mm_unpacklo_ps(_mm_loadu_ps(&m_TrackBuffer.m_Buffer[0][i]), _mm_loadu_ps(&m_TrackBuffer.m_Buffer[1][i])));
//	}
//
//}
//else
//m_SamplePos = 0;
//
//m_SamplePos += m_nBlockSamples;
//






//
//
//if (m_SamplePos < nDocSamples - m_nBlockSamples)
//{
//	for (Track& track : m_DocumentRef->m_Tracks)
//	{
//		for (Clip& clip : track.m_Clips)
//		{
//			if (clip.m_Audio and !clip.m_RecordingClip)
//			{
//				audioStartPos = clip.m_AudioStartPos * (double)m_SampleRate;
//
//				const int aligendN = m_nBlockSamples - m_nBlockSamples % 4;
//				for (int i = 0; i < aligendN; i += 4)
//				{
//					double time = (double)(m_SamplePos + i) / (double)m_SampleRate;
//					if (time > clip.m_StartPos and time < clip.m_StartPos + clip.m_Length)
//					{
//						if (!(m_SamplePos + i - audioStartPos - 4 > clip.m_Audio->m_Data->m_nSamples))
//						{
//							_mm_storeu_ps(&m_TrackBuffer.m_Buffer[0][i], _mm_add_ps(_mm_loadu_ps(&m_TrackBuffer.m_Buffer[0][i]), _mm_loadu_ps(&clip.m_Audio->m_Data->m_Data[0][m_SamplePos + i - audioStartPos])));
//							_mm_storeu_ps(&m_TrackBuffer.m_Buffer[1][i], _mm_add_ps(_mm_loadu_ps(&m_TrackBuffer.m_Buffer[1][i]), _mm_loadu_ps(&clip.m_Audio->m_Data->m_Data[0][m_SamplePos + i - audioStartPos])));
//						}
//					}
//				}
//			}
//		}
//	}
//
//
//	Steinberg::FUnknownPtr<Steinberg::Vst::IAudioProcessor> processor = plugin.m_Component;
//
//	plugin.processData.setChannelBuffer(Steinberg::Vst::BusDirections::kInput, 0, 0, m_TrackBuffer.m_Buffer[0]);
//	plugin.processData.setChannelBuffer(Steinberg::Vst::BusDirections::kInput, 0, 1, m_TrackBuffer.m_Buffer[1]);
//	plugin.processData.setChannelBuffer(Steinberg::Vst::BusDirections::kOutput, 0, 0, m_TrackBuffer.m_Buffer[0]);
//	plugin.processData.setChannelBuffer(Steinberg::Vst::BusDirections::kOutput, 0, 1, m_TrackBuffer.m_Buffer[1]);
//
//	if (processor->process(plugin.processData) != Steinberg::kResultOk)
//		return;
//
//	// Interleave left and right channel
//	const int aligendN = m_nBlockSamples - m_nBlockSamples % 2;
//	for (int i = 0; i < aligendN; i += 2)
//	{
//		_mm_storeu_ps(&buffer[nCurrentBlock + i * 2], _mm_unpacklo_ps(_mm_loadu_ps(&m_TrackBuffer.m_Buffer[0][i]), _mm_loadu_ps(&m_TrackBuffer.m_Buffer[1][i])));
//	}
//
//}
//else
//m_SamplePos = 0;
//
//m_SamplePos += m_nBlockSamples;
//
