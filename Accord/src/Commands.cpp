#include "../resource.h"
#include "Commands.h"

#include "Audio/AudioClipManager.h"
#include "Dialogs/Preferences.h"
#include "PaneCollection.h"
#include "FileSystem/FileWriter.h"

LRESULT Commands::OnCommand(HWND hWnd, UINT cmd)
{
	switch (cmd)
	{
	case ID_FILE_OPEN:
		return FileOpen(hWnd);
	case ID_FILE_OPENPROJECT:
		return ProjectOpen(hWnd);
	case ID_FILE_IMPORT:
		return FileImport(hWnd);
	case ID_FILE_SAVEAS:
		return FileSaveAs(hWnd);
	case ID_FILE_SAVEPROJECTAS:
		return ProjectSaveAs(hWnd);
	case ID_FILE_DELETEUNUSED:
		return DeleteUnusedAudioClips();
	case ID_EDIT_DELETE:
		if (PaneCollection::m_Pane_TrackEditor->m_TrackEditor->m_hWnd == GetFocus())
			return SendMessage(GetFocus(), WM_COMMAND, MAKEWPARAM(ID_EDIT_DELETE, 0), (LPARAM)hWnd); // Message is handled by the focused window
		else if (PaneCollection::m_Pane_EffectStack->m_EffectStackEditor->m_hWnd == GetFocus())
			return SendMessage(GetFocus(), WM_COMMAND, MAKEWPARAM(ID_EDIT_DELETE, 0), (LPARAM)hWnd); // Message is handled by the focused window

	case ID_EDIT_SPLIT:
		return Split();
	case ID_EDIT_TRIMFRONT:
		return TrimFront();
	case ID_EDIT_TRIMBACK:
		return TrimBack();
	case ID_EDIT_ALIGNKEYVALUES:
		return AlignKeyValues();
	case ID_EDIT_ALIGNKEYTIME:
		return AlignKeyTime();
	case ID_EDIT_PREFERENCES:
		return OpenPreferences(hWnd);
	case ID_TIMEDISPLAY_DECIMAL:
		return TimeDisplayDecimal(hWnd);
	case ID_TIMEDISPLAY_BEATSANDBARS:
		return TimeDisplayBeatsAndBars(hWnd);
	case ID_TRACKS_ADDTRACK:
		return AddTrack();
	case ID_TRACKS_ADDNOTECLIP:
	{
		if (GetDoc().m_SelTrack > -1 and GetDoc().m_SelTrack < GetDoc().m_Tracks.size())
		{
			Clip newClip;
			newClip.m_Type = ClipType::CLIP_MIDI;
			newClip.m_Text = L"MIDI";
			newClip.m_Length = 10;

			GetDoc().m_Tracks[GetDoc().m_SelTrack].m_Clips.push_back(newClip);
		}
		InvalidateTrackEditor();
		return 0;
	}
	case ID_PLAYBACK_STOP:
		return StopRec();
	case ID_PLAYBACK_RECORD:
		return Record();
	case ID_PLAYBACK_METRONOME:
		return Metronome(hWnd);
	case ID_WINDOW_TRACKEDITOR:
		return ShowTrackEditor(hWnd);
	case ID_WINDOW_WAVEFORMEDITOR:
		return ShowWaveformEditor(hWnd);
	case ID_WINDOW_AUDIOCLIPS:
		return ShowAudioClips(hWnd);
	case ID_WINDOW_EFFECT:
		return ShowEffectStack(hWnd);
	case ID_WINDOW_NOTEEDITOR:
		return ShowNoteEditor(hWnd);
	case ID_FILE_EXIT:
	{
		PaneCollection::m_pWaveform->m_Editor->audiocontext->StopRec();
		PostQuitMessage(0);
		return 0;
	}
	}
	return 1;
}

inline LRESULT Commands::FileOpen(HWND hWnd)
{
	OPENFILENAME ofn;       // common dialog box structure
	WCHAR szFile[260];     // buffer for file name

	// Initialize OPENFILENAME
	ZeroMemory(&ofn, sizeof(ofn));
	ofn.lStructSize = sizeof(ofn);
	ofn.hwndOwner = hWnd;
	ofn.lpstrFile = szFile;
	// Set lpstrFile[0] to '\0' so that GetOpenFileName does not 
	// use the contents of szFile to initialize itself.
	ofn.lpstrFile[0] = L'\0';
	ofn.nMaxFile = sizeof(szFile);
	ofn.lpstrFilter = L"All supported files\0*.wav\0Wave (.wav)\0*.wav\0QuickTime (.mov)\0*.mov\0";
	ofn.nFilterIndex = 1;
	ofn.lpstrFileTitle = NULL;
	ofn.nMaxFileTitle = 0;
	ofn.lpstrInitialDir = NULL;
	ofn.Flags = OFN_PATHMUSTEXIST | OFN_FILEMUSTEXIST;

	if (GetOpenFileName(&ofn) == TRUE)
	{
		ReadWAVFile(PaneCollection::m_pWaveform->m_Editor->data, std::wstring(ofn.lpstrFile));

		if (PaneCollection::m_pWaveform->m_Editor->audiocontext)
			delete PaneCollection::m_pWaveform->m_Editor->audiocontext;

		PaneCollection::m_pWaveform->m_Editor->audiocontext = new AudioDeviceContext(PaneCollection::m_pWaveform->m_Editor->data->m_SampleRate, 1);
	}
	else
		return 0;

	std::vector<std::future<void>> futures;

	futures.push_back(std::async(std::launch::async, GenerateMIP, std::ref(PaneCollection::m_pWaveform->m_Editor->mip_2), (PaneCollection::m_pWaveform->m_Editor->data), 2));
	futures.push_back(std::async(std::launch::async, GenerateMIP, std::ref(PaneCollection::m_pWaveform->m_Editor->mip_4), (PaneCollection::m_pWaveform->m_Editor->data), 4));
	futures.push_back(std::async(std::launch::async, GenerateMIP, std::ref(PaneCollection::m_pWaveform->m_Editor->mip_8), (PaneCollection::m_pWaveform->m_Editor->data), 8));
	futures.push_back(std::async(std::launch::async, GenerateMIP, std::ref(PaneCollection::m_pWaveform->m_Editor->mip_16), (PaneCollection::m_pWaveform->m_Editor->data), 16));
	futures.push_back(std::async(std::launch::async, GenerateMIP, std::ref(PaneCollection::m_pWaveform->m_Editor->mip_32), (PaneCollection::m_pWaveform->m_Editor->data), 32));
	futures.push_back(std::async(std::launch::async, GenerateMIP, std::ref(PaneCollection::m_pWaveform->m_Editor->mip_64), (PaneCollection::m_pWaveform->m_Editor->data), 64));
	futures.push_back(std::async(std::launch::async, GenerateMIP, std::ref(PaneCollection::m_pWaveform->m_Editor->mip_128), (PaneCollection::m_pWaveform->m_Editor->data), 128));
	futures.push_back(std::async(std::launch::async, GenerateMIP, std::ref(PaneCollection::m_pWaveform->m_Editor->mip_256), (PaneCollection::m_pWaveform->m_Editor->data), 256));
	futures.push_back(std::async(std::launch::async, GenerateMIP, std::ref(PaneCollection::m_pWaveform->m_Editor->mip_512), (PaneCollection::m_pWaveform->m_Editor->data), 512));

	//GenerateMIP(m_pWaveform->m_Editor->mip_2, m_pWaveform->m_Editor->data, 2);
	//GenerateMIP(m_pWaveform->m_Editor->mip_4, m_pWaveform->m_Editor->data, 4);
	//GenerateMIP(m_pWaveform->m_Editor->mip_8, m_pWaveform->m_Editor->data, 8);
	//GenerateMIP(m_pWaveform->m_Editor->mip_16, m_pWaveform->m_Editor->data, 16);
	//GenerateMIP(m_pWaveform->m_Editor->mip_32, m_pWaveform->m_Editor->data, 32);
	//GenerateMIP(m_pWaveform->m_Editor->mip_64, m_pWaveform->m_Editor->data, 64);
	//GenerateMIP(m_pWaveform->m_Editor->mip_128, m_pWaveform->m_Editor->data, 128);
	//GenerateMIP(m_pWaveform->m_Editor->mip_256, m_pWaveform->m_Editor->data, 256);
	//GenerateMIP(m_pWaveform->m_Editor->mip_512, m_pWaveform->m_Editor->data, 512);

	RedrawWindow(PaneCollection::m_pWaveform->m_Editor->m_hWnd, 0, 0, RDW_INVALIDATE | RDW_NOCHILDREN);

	return 0;
}

inline LRESULT Commands::FileImport(HWND hWnd)
{
	OPENFILENAME ofn;       // common dialog box structure
	WCHAR szFile[260];     // buffer for file name

	// Initialize OPENFILENAME
	ZeroMemory(&ofn, sizeof(ofn));
	ofn.lStructSize = sizeof(ofn);
	ofn.hwndOwner = hWnd;
	ofn.lpstrFile = szFile;
	// Set lpstrFile[0] to '\0' so that GetOpenFileName does not 
	// use the contents of szFile to initialize itself.
	ofn.lpstrFile[0] = L'\0';
	ofn.nMaxFile = sizeof(szFile);
	ofn.lpstrFilter = L"All supported files\0*.wav\0Wave (.wav)\0*.wav\0";
	ofn.nFilterIndex = 1;
	ofn.nMaxFileTitle = 100;
	ofn.lpstrInitialDir = NULL;
	ofn.Flags = OFN_PATHMUSTEXIST | OFN_FILEMUSTEXIST;

	if (GetOpenFileName(&ofn) == TRUE)
		ImportAudioClip(std::wstring(szFile));
	else
		return 0;


	return 0;
}

inline LRESULT Commands::ProjectOpen(HWND hWnd)
{
	OPENFILENAME ofn;       // common dialog box structure
	WCHAR szFile[260];     // buffer for file name

	// Initialize OPENFILENAME
	ZeroMemory(&ofn, sizeof(ofn));
	ofn.lStructSize = sizeof(ofn);
	ofn.hwndOwner = hWnd;
	ofn.lpstrFile = szFile;
	// Set lpstrFile[0] to '\0' so that GetOpenFileName does not 
	// use the contents of szFile to initialize itself.
	ofn.lpstrFile[0] = L'\0';
	ofn.nMaxFile = sizeof(szFile);
	ofn.lpstrFilter = L"Accord Project (.acc)\0*.acc\0";
	ofn.nFilterIndex = 1;
	ofn.nMaxFileTitle = 100;
	ofn.lpstrInitialDir = NULL;
	ofn.Flags = OFN_PATHMUSTEXIST | OFN_FILEMUSTEXIST;

	if (GetOpenFileName(&ofn) == TRUE)
	{
		std::wstring filepath(szFile);
		ReadProjectFile(filepath, GetDoc());
		InvalidateTrackEditor();
	}

	return 0;
}

inline LRESULT Commands::FileSaveAs(HWND hWnd)
{
	OPENFILENAME ofn;       // common dialog box structure
	WCHAR szFile[260];     // buffer for file name

	// Initialize OPENFILENAME
	ZeroMemory(&ofn, sizeof(ofn));
	ofn.lStructSize = sizeof(ofn);
	ofn.hwndOwner = hWnd;
	ofn.lpstrFile = szFile;
	ofn.lpstrFile[0] = L'\0';
	ofn.nMaxFile = sizeof(szFile);
	ofn.lpstrFilter = L"Wave (.wav)\0*.wav\0";
	ofn.lpstrDefExt = L"Wave (.wav)\0*.wav\0";
	ofn.nFilterIndex = 0;
	ofn.lpstrFileTitle = NULL;
	ofn.nMaxFileTitle = 0;
	ofn.lpstrInitialDir = NULL;
	ofn.Flags = OFN_PATHMUSTEXIST;

	// Display the save dialog box. 
	if (GetSaveFileName(&ofn) == TRUE)
	{

		bool metronome = PaneCollection::m_Pane_TrackEditor->m_TrackEditor->m_Metronome;

		PaneCollection::m_Pane_TrackEditor->m_TrackEditor->m_Metronome = false;
		PaneCollection::m_Pane_TrackEditor->m_TrackEditor->RenderAudio();
		PaneCollection::m_Pane_TrackEditor->m_TrackEditor->m_Metronome = metronome;

		AudioData& data = PaneCollection::m_Pane_TrackEditor->m_TrackEditor->m_PlaybackData;

		std::wstring test(szFile);
		std::string test2(test.begin(), test.end());

		FILE* file = fopen(test2.c_str(), "wb");

		uint32_t dataLength = (uint32_t)data.m_Data[0].size() * sizeof(float) * data.m_nSamples;
		uint32_t totalLen = dataLength + 36;
		uint32_t chunkLength = 16;
		uint16_t audioFormat = 3;
		uint16_t numChannels = 2;
		uint16_t bitsPerSample = 32;
		uint32_t sampleRate = 48000;
		uint16_t blockAlign = numChannels * bitsPerSample / 8;
		uint32_t byteRate = sampleRate * blockAlign;


		fwrite("RIFF", 4, 1, file);
		fwrite(&totalLen, 4, 1, file);
		fwrite("WAVE", 4, 1, file);
		fwrite("fmt ", 4, 1, file);
		fwrite(&chunkLength, 4, 1, file);
		fwrite(&audioFormat, 2, 1, file);
		fwrite(&numChannels, 2, 1, file);
		fwrite(&sampleRate, 4, 1, file);
		fwrite(&byteRate, 4, 1, file);
		fwrite(&blockAlign, 2, 1, file);
		fwrite(&bitsPerSample, 2, 1, file);
		fwrite("data", 4, 1, file);
		fwrite(&dataLength, 4, 1, file);

		for (int i = 0; i < data.m_Data[0].size(); i++)
		{
			for (unsigned iChannels = 0; iChannels < data.m_nChannels; iChannels++)
				fwrite(&data.m_Data[iChannels][i], sizeof(float), 1, file);

		}

		fclose(file);
		return 0;
	}
	else
		return 0;

	return 0;
}

inline LRESULT Commands::ProjectSaveAs(HWND hWnd)
{
	OPENFILENAME ofn;       // common dialog box structure
	WCHAR szFile[260];     // buffer for file name

	// Initialize OPENFILENAME
	ZeroMemory(&ofn, sizeof(ofn));
	ofn.lStructSize = sizeof(ofn);
	ofn.hwndOwner = hWnd;
	ofn.lpstrFile = szFile;
	ofn.lpstrFile[0] = L'\0';
	ofn.nMaxFile = sizeof(szFile);
	ofn.lpstrFilter = L"Accord Project (.acc)\0*.acc\0";
	ofn.lpstrDefExt = L"Accord Project (.acc)\0*.acc\0";
	ofn.nFilterIndex = 0;
	ofn.lpstrFileTitle = NULL;
	ofn.nMaxFileTitle = 0;
	ofn.lpstrInitialDir = NULL;
	ofn.Flags = OFN_PATHMUSTEXIST;

	// Display the save dialog box. 
	if (GetSaveFileName(&ofn) == TRUE)
	{
		std::wstring filepath(szFile);
		WriteProjectFile(filepath, GetDoc());
	}

	return 0;
}

LRESULT Commands::DeleteUnusedAudioClips()
{
	TrackEditor* trackeditor = PaneCollection::m_Pane_TrackEditor->m_TrackEditor;

	int i = 0;
	for (AudioClip* audioclip : AudioClipManager::GetClips())
	{
		//bool used = false;

		for (Track& track : trackeditor->Doc().m_Tracks)
		{
			for (Clip& clip : track.m_Clips)
			{
				if (audioclip == clip.m_Audio)
					goto skipRelease;
			}
		}

		AudioClipManager::ReleaseClip(i);

		skipRelease:
		++i;
	}

	PaneCollection::m_Pane->UpdateClipList();
	return FALSE;
}

inline LRESULT Commands::Split()
{
	TrackEditor* trackeditor = PaneCollection::m_Pane_TrackEditor->m_TrackEditor;

	for (Track& track : trackeditor->m_Document.m_Tracks)
	{
		for (unsigned selClip : track.m_SelClips)
		{
			Clip& clip = track.m_Clips[selClip];
			if (trackeditor->m_PlayThumbPos > clip.m_StartPos and trackeditor->m_PlayThumbPos < clip.m_StartPos + clip.m_Length)
			{
				Clip clip2 = clip; // Create copy of original clip

				double length = trackeditor->m_PlayThumbPos - clip.m_StartPos;
				clip.m_Length = length; // Set length

				double startPos = trackeditor->m_PlayThumbPos;
				clip2.m_StartPos = startPos;
				clip2.m_Length = clip2.m_Length - clip.m_Length;

				track.m_Clips.push_back(clip2);
			}
		}
	}

	InvalidateTrackEditor();
	return 0;
}

inline LRESULT Commands::TrimFront()
{
	TrackEditor* trackeditor = PaneCollection::m_Pane_TrackEditor->m_TrackEditor;

	for (Track& track : trackeditor->m_Document.m_Tracks)
	{
		for (unsigned selClip : track.m_SelClips)
		{
			Clip& clip = track.m_Clips[selClip];
			if (trackeditor->m_PlayThumbPos > clip.m_StartPos and trackeditor->m_PlayThumbPos < clip.m_StartPos + clip.m_Length)
			{
				Clip clip2 = clip; // Create copy of original clip

				double length = trackeditor->m_PlayThumbPos - clip.m_StartPos;

				double startPos = trackeditor->m_PlayThumbPos;
				clip.m_StartPos = startPos;
				clip.m_Length = clip.m_Length - length;

			}
		}
	}

	InvalidateTrackEditor();

	return FALSE;
}

inline LRESULT Commands::TrimBack()
{
	TrackEditor* trackeditor = PaneCollection::m_Pane_TrackEditor->m_TrackEditor;

	for (Track& track : trackeditor->Doc().m_Tracks)
	{
		for (unsigned selClip : track.m_SelClips)
		{
			Clip& clip = track.m_Clips[selClip];
			if (trackeditor->m_PlayThumbPos > clip.m_StartPos and trackeditor->m_PlayThumbPos < clip.m_StartPos + clip.m_Length)
			{
				double length = trackeditor->m_PlayThumbPos - clip.m_StartPos;
				clip.m_Length = length; // Set length
			}
		}
	}

	InvalidateTrackEditor();

	return FALSE;
}

LRESULT Commands::AlignKeyValues()
{
	TrackEditor* trackeditor = PaneCollection::m_Pane_TrackEditor->m_TrackEditor;

	for (Track& track : trackeditor->Doc().m_Tracks)
	{
		double value = 0.0;
		int count = 0;

		if (track.m_CurrentAutomation == -1)
			continue;

		for (unsigned selKey : track.GetCurrentAutomation().m_SelKeys)
		{
			AutomationKeyframe& key = track.GetCurrentAutomation().m_Keyframes[selKey];
			value += key.m_Value;
			count++;
		}
		value /= count;
		for (unsigned selKey : track.GetCurrentAutomation().m_SelKeys)
		{
			AutomationKeyframe& key = track.GetCurrentAutomation().m_Keyframes[selKey];
			key.m_Value = value;
		}
	}

	InvalidateTrackEditor();
	return FALSE;
}

LRESULT Commands::AlignKeyTime()
{
	TrackEditor* trackeditor = PaneCollection::m_Pane_TrackEditor->m_TrackEditor;

	for (Track& track : trackeditor->Doc().m_Tracks)
	{
		double time = 0.0;
		int count = 0;
		for (unsigned selKey : track.GetCurrentAutomation().m_SelKeys)
		{
			AutomationKeyframe& key = track.GetCurrentAutomation().m_Keyframes[selKey];
			time += key.m_Time;
			count++;
		}
		time /= count;
		for (unsigned selKey : track.GetCurrentAutomation().m_SelKeys)
		{
			AutomationKeyframe& key = track.GetCurrentAutomation().m_Keyframes[selKey];
			key.m_Time = time;
		}
	}

	InvalidateTrackEditor();
	return FALSE;
}

inline LRESULT Commands::OpenPreferences(HWND hWnd)
{
	Dialog_Preferences* pref = new Dialog_Preferences(GetModuleHandle(NULL));
	return 0;
}

inline LRESULT Commands::TimeDisplayDecimal(HWND hWnd)
{
	HMENU menu = GetMenu(hWnd);
	CheckMenuItem(menu, ID_TIMEDISPLAY_DECIMAL, MF_BYCOMMAND | MF_CHECKED);
	CheckMenuItem(menu, ID_TIMEDISPLAY_BEATSANDBARS, MF_BYCOMMAND | MF_UNCHECKED);

	PaneCollection::m_Pane_TrackEditor->m_TrackEditor->m_Document.m_TimeDisplay = TimeDisplay::DECIMAL;
	PaneCollection::m_Pane_TrackEditor->m_TrackEditor->Invalidate();

	InvalidateRect(PaneCollection::m_Pane_TrackEditor->m_Timeline->m_hWnd, NULL, FALSE);

	return 0;

}

inline LRESULT Commands::TimeDisplayBeatsAndBars(HWND hWnd)
{
	HMENU menu = GetMenu(hWnd);
	CheckMenuItem(menu, ID_TIMEDISPLAY_BEATSANDBARS, MF_BYCOMMAND | MF_CHECKED);
	CheckMenuItem(menu, ID_TIMEDISPLAY_DECIMAL, MF_BYCOMMAND | MF_UNCHECKED);

	PaneCollection::m_Pane_TrackEditor->m_TrackEditor->m_Document.m_TimeDisplay = TimeDisplay::BEATS_AND_BARS;
	PaneCollection::m_Pane_TrackEditor->m_TrackEditor->Invalidate();

	InvalidateRect(PaneCollection::m_Pane_TrackEditor->m_Timeline->m_hWnd, NULL, FALSE);

	return 0;
}

LRESULT Commands::AddTrack()
{
	std::wstring name = L"Track " + std::to_wstring(PaneCollection::m_Pane_TrackEditor->m_TrackEditor->Doc().m_Tracks.size() + 1);

	AutomationCurve volCurve;
	volCurve.m_Name = L"Volume";
	volCurve.m_MaxValue = 10.0;
	volCurve.m_MinValue = 0.0;
	volCurve.m_DefaultValue = 1.0;

	AutomationCurve panCurve;
	panCurve.m_Name = L"Panning";
	panCurve.m_MaxValue = 1.0;
	panCurve.m_MinValue = -1.0;

	Track newtrack;
	newtrack.m_TrackHeight = 100;
	newtrack.m_Name = name;
	newtrack.m_Automation.push_back(volCurve);
	newtrack.m_Automation.push_back(panCurve);
	newtrack.m_Color = { 100,200,200 };

	PaneCollection::m_Pane_TrackEditor->m_TrackEditor->Doc().m_Tracks.push_back(newtrack);

	InvalidateTrackEditor();
	return 0;
}

inline LRESULT Commands::Play()
{
	Track& track1 = PaneCollection::m_Pane_TrackEditor->m_TrackEditor->m_Document.m_Tracks[0];

	int selClip = track1.m_SelClips[0];
	Clip clip = track1.m_Clips[selClip];
	track1.m_Clips.erase(track1.m_Clips.begin() + selClip);

	PaneCollection::m_Pane_TrackEditor->m_TrackEditor->m_Document.m_Tracks[1].m_Clips.push_back(clip);
	PaneCollection::m_Pane_TrackEditor->m_TrackEditor->Invalidate();

	//m_pWaveform->m_Editor->audiocontext->Play(m_pWaveform->m_Editor->data, m_pWaveform->m_Editor->pThumb);
	//m_pWaveform->m_Editor->audiocontext->m_SamplePos = m_pWaveform->m_Editor->pThumb;

	return 0;
}

inline LRESULT Commands::StopRec()
{
	//double BlockTime = 4800.0 / 48000.0;


	//Track& track1 = PaneCollection::m_Pane_TrackEditor->m_TrackEditor->m_Tracks[0];
	//int selClip = track1.m_SelClips[0];
	//Clip& clip = track1.m_Clips[selClip];
	//clip.m_StartPos += BlockTime;
	//clip.m_AudioStartPos += BlockTime;

	InvalidateTrackEditor();

	//m_pWaveform->m_Editor->audiocontext->StopRec();
	return 0;
}

inline LRESULT Commands::Record()
{
	if (!PaneCollection::m_Pane_TrackEditor->m_TrackEditor->m_Recording)
	{
		PaneCollection::m_Pane_TrackEditor->m_TrackEditor->StartRecording();
		PaneCollection::m_Pane->UpdateClipList();
	}
	return 0;
}

inline LRESULT Commands::Metronome(HWND hWnd)
{
	HMENU menu = GetMenu(hWnd);
	if (PaneCollection::m_Pane_TrackEditor->m_TrackEditor->m_Metronome)
	{
		CheckMenuItem(menu, ID_PLAYBACK_METRONOME, MF_BYCOMMAND | MF_UNCHECKED);
		PaneCollection::m_Pane_TrackEditor->m_TrackEditor->m_Metronome = false;
	}
	else
	{
		CheckMenuItem(menu, ID_PLAYBACK_METRONOME, MF_BYCOMMAND | MF_CHECKED);
		PaneCollection::m_Pane_TrackEditor->m_TrackEditor->m_Metronome = true;
	}
	return 0;
}

inline LRESULT Commands::ShowTrackEditor(HWND hWnd)
{
	ShowWindow(PaneCollection::m_Pane_TrackEditor->m_hWnd, SW_SHOWNORMAL);
	return 0;
}

inline LRESULT Commands::ShowWaveformEditor(HWND hWnd)
{
	ShowWindow(PaneCollection::m_pWaveform->m_hWnd, SW_SHOWNORMAL);
	return 0;
}

inline LRESULT Commands::ShowAudioClips(HWND hWnd)
{
	ShowWindow(PaneCollection::m_Pane->m_hWnd, SW_SHOWNORMAL);
	return 0;
}

inline LRESULT Commands::ShowEffectStack(HWND hWnd)
{
	ShowWindow(PaneCollection::m_Pane_EffectStack->m_hWnd, SW_SHOWNORMAL);
	return 0;
}

inline LRESULT Commands::ShowNoteEditor(HWND hWnd)
{
	ShowWindow(PaneCollection::m_Pane_NoteEditor->m_hWnd, SW_SHOWNORMAL);
	return 0;
}
