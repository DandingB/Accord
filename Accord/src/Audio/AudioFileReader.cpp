#include <Windows.h>
#include "CoreAudio.h"

inline signed int byte_swap(signed int v) 
{
	return (
		(v >> 24) & 0xFF
		| (v >> 8) & 0xFF00
		| (v << 8) & 0xFF0000
		| (v << 24) & 0xFF000000
		);
}

bool ReadWAVFile(AudioData*& data, std::wstring path)
{
	auto begin = std::chrono::high_resolution_clock::now(); // Performance mesaure start <-----------------

	HANDLE file;
	DWORD bytesread;
	unsigned nBytes;
	int readmode = 1;

	if (data == nullptr)
		data = new AudioData();

	file = CreateFile(path.c_str(), GENERIC_READ, 0, (LPSECURITY_ATTRIBUTES)NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, (HANDLE)NULL);
	if (file == INVALID_HANDLE_VALUE)
	{	
		return false;
	}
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

	SetFilePointer(file, 4, NULL, FILE_CURRENT);

	if (!ReadFile(file, &nBytes, 4, &bytesread, NULL))
		return false;

	data->m_nSamples = nBytes / data->m_nChannels / (data->m_BitDepth / 8);
	data->m_Length = (double)data->m_nSamples / (double)data->m_SampleRate;

	// Resize our data arrays
	data->m_Data.resize(data->m_nChannels); // Resize the outer array to encompas the number of channels the file has

	for (int i = 0; i < data->m_nChannels; ++i) // Resize the inner array to encompas the number of samples the file has, in each channel
	{
		data->m_Data[i].resize(data->m_nSamples);
	}

	// Temporary bytes
	std::vector<byte> tempBytes;
	tempBytes.resize(nBytes);

	if (!ReadFile(file, tempBytes.data(), nBytes, &bytesread, NULL))
		return false;

	long long currentByte = 0;
	for (unsigned i = 0; i < data->m_nSamples; i++)
	{
		for (unsigned channel = 0; channel < data->m_nChannels; channel++)
		{
			if (data->m_BitDepth == 32)
			{
				memcpy(&data->m_Data[channel][i], &tempBytes[currentByte], 4);
				currentByte+=4;
			}
			else if (data->m_BitDepth == 24)
			{
				//char temp_buffer[3];
				//unsigned char* sample24 = new unsigned char[3];

				//if (!ReadFile(file, &temp_buffer, 3, &bytesread, NULL))
				//	return false;

				//long value = (unsigned char)temp_buffer[0] << 16;
				//value |= (char)temp_buffer[1] << 8;
				//value |= (char)temp_buffer[2];
				//value = byte_swap(value);

				//data->m_Data[channel][i] = ((value + .5f) / 8388607.5f);
			}
			else if (data->m_BitDepth == 16)
			{
				int16_t sample16;
				memcpy(&sample16, &tempBytes[currentByte], 2);
				data->m_Data[channel][i] = (float(sample16) / SHRT_MAX);
				currentByte += 2;
			}
			else if (data->m_BitDepth == 8)
			{
				uint8_t sample8;
				memcpy(&sample8, &tempBytes[currentByte], 1);
				data->m_Data[channel][i] = ((float(sample8) - 127) / CHAR_MAX);
				currentByte += 1;
			}
		}
	}

	CloseHandle(file);

	auto end = std::chrono::high_resolution_clock::now(); // Performance mesaure end <-----------------
	std::wstring str = L"ReadWAVFile() took: " + std::to_wstring(std::chrono::duration_cast<std::chrono::milliseconds>(end - begin).count()) + L" ms!";
	OutputDebugString(str.c_str());
	OutputDebugString(L"\n");

	return true;
}