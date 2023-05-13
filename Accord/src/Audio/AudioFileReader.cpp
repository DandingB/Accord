#include <Windows.h>

#include "CoreAudio.h"

inline signed int byte_swap(signed int v) {
	return (
		(v >> 24) & 0xFF
		| (v >> 8) & 0xFF00
		| (v << 8) & 0xFF0000
		| (v << 24) & 0xFF000000
		);
}

bool ReadWAVFile(AudioData*& data, std::wstring path)
{
	HANDLE file;
	DWORD bytesread;
	unsigned nBytes;
	int readmode = 1;

	if (data == nullptr)
		data = new AudioData();

	file = CreateFile(path.c_str(), GENERIC_READ, 0, (LPSECURITY_ATTRIBUTES)NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, (HANDLE)NULL);
	if (file == INVALID_HANDLE_VALUE)
		return false;

	// Check magic code
	char riff[5] = { '\0' };
	if (!ReadFile(file, &riff, 4, &bytesread, NULL) or strcmp(riff, "RIFF"))
		return false;

	SetFilePointer(file, 4, NULL, FILE_CURRENT);

	char wave[5] = { '\0' };
	if (!ReadFile(file, &wave, 4, &bytesread, NULL) or strcmp(wave, "WAVE"))
		return false;

	char fmtC[5] = { '\0' };
	if (!ReadFile(file, &fmtC, 4, &bytesread, NULL) or strcmp(fmtC, "fmt "))
		return false;

	SetFilePointer(file, 4, NULL, FILE_CURRENT);

	WAVEFORMATEX fmt;
	if (!ReadFile(file, &fmt, sizeof(WAVEFORMATEX) - 2, &bytesread, NULL))
		return false;

	data->m_nChannels = fmt.nChannels;
	data->m_SampleRate = fmt.nSamplesPerSec;
	data->m_BitDepth = fmt.wBitsPerSample;

	data->m_Data.resize(data->m_nChannels);

	SetFilePointer(file, 4, NULL, FILE_CURRENT);

	if (!ReadFile(file, &nBytes, 4, &bytesread, NULL))
		return false;

	data->m_nSamples = nBytes / data->m_nChannels / (data->m_BitDepth / 8);
	data->m_Length = (double)data->m_nSamples / (double)data->m_SampleRate;

	for (unsigned i = 0; i < data->m_nSamples; i++)
	{
		for (unsigned channel = 0; channel < data->m_nChannels; channel++)
		{
			if (data->m_BitDepth == 32)
			{
				float sampleF;
				if (!ReadFile(file, &sampleF, 4, &bytesread, NULL))
					return false;
				data->m_Data[channel].push_back(sampleF);
			}
			else if (data->m_BitDepth == 24)
			{
				char temp_buffer[3];
				unsigned char* sample24 = new unsigned char[3];

				if (!ReadFile(file, &temp_buffer, 3, &bytesread, NULL))
					return false;

				long value = (unsigned char)temp_buffer[0] << 16;
				value |= (char)temp_buffer[1] << 8;
				value |= (char)temp_buffer[2];
				value = byte_swap(value);

				data->m_Data[channel].push_back((value + .5f) / 8388607.5f);
			}
			else if (data->m_BitDepth == 16)
			{
				int16_t sample16;
				if (!ReadFile(file, &sample16, 2, &bytesread, NULL))
					return false;

				data->m_Data[channel].push_back(float(sample16) / SHRT_MAX);
			}
			else if (data->m_BitDepth == 8)
			{
				uint8_t sample8;
				if (!ReadFile(file, &sample8, 1, &bytesread, NULL))
					return false;
				data->m_Data[channel].push_back((float(sample8) - 127) / CHAR_MAX);
			}
		}
	}

	CloseHandle(file);

	return true;
}