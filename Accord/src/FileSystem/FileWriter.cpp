#include "FileWriter.h"
#include "Audio/AudioClipManager.h"
#include <filesystem>

void WriteStringW(std::wstring str, FILE* file)
{
	int strLength = str.size();
	fwrite(&strLength, sizeof(int), 1, file);
	fwrite(str.data(), sizeof(wchar_t), strLength, file);
}

void ReadStringW(std::wstring& str, FILE* file)
{
	int strLength;
	fread(&strLength, sizeof(int), 1, file);

	long pos = ftell(file);

	str.resize(strLength);
	
	fread(str.data(), sizeof(wchar_t), strLength, file);

	long pos2 = ftell(file);
}

void WriteProjectFile(std::wstring filepath, Document& doc)
{
	std::wstring directory = std::filesystem::path{ filepath }.parent_path().wstring();
	std::wstring audiodirectory = directory + L"\\Audio Clips\\";

	CreateDirectoryW(audiodirectory.c_str(), NULL);

	FILE* file;
	if (_wfopen_s(&file, filepath.c_str(), L"wb") == 0)
	{
		if (!file)
			return;

		// Write file identifier 
		char id[5] = "ACC0";
		fwrite(&id, 1, 4, file);

		fwrite(&doc.m_HorzPos, sizeof(double), 1, file);
		fwrite(&doc.m_VertPos, sizeof(double), 1, file);
		fwrite(&doc.m_Zoom, sizeof(double), 1, file);

		fwrite(&doc.m_TimeDisplay, sizeof(TimeDisplay), 1, file);
		fwrite(&doc.m_TimeLength, sizeof(double), 1, file);
		fwrite(&doc.m_BPM, sizeof(double), 1, file);
		fwrite(&doc.m_TimeSignatureNom, sizeof(int), 1, file);

		int nTracks = doc.m_Tracks.size();
		fwrite(&nTracks, sizeof(int), 1, file);
		for (int i = 0; i < nTracks; i++)
		{
			Track& track = doc.m_Tracks[i];
			WriteStringW(track.m_Name, file);
			fwrite(&track.m_TrackHeight, sizeof(int), 1, file);
			fwrite(&track.m_Color, sizeof(TrackColor), 1, file);
			fwrite(&track.m_Mute, sizeof(bool), 1, file);
			fwrite(&track.m_Solo, sizeof(bool), 1, file);
			fwrite(&track.m_Record, sizeof(bool), 1, file);


			int nClips = track.m_Clips.size();
			fwrite(&nClips, sizeof(int), 1, file);
			for (int i = 0; i < nClips; i++)
			{
				Clip& clip = track.m_Clips[i];


				fwrite(&clip.m_StartPos, sizeof(double), 1, file);
				fwrite(&clip.m_Length, sizeof(double), 1, file);
				fwrite(&clip.m_AudioStartPos, sizeof(double), 1, file);
				WriteStringW(clip.m_Text, file);

				if (clip.m_Type == ClipType::CLIP_AUDIO and clip.m_Audio)
				{
					if (clip.m_Audio->m_Path == L"")
					{
						std::wstring filepath = directory + L"\\Audio Clips\\" + clip.m_Audio->m_Name + L".wav";
						clip.m_Audio->SaveAudioFile(filepath);
						clip.m_Audio->m_Path = filepath;
					}

					WriteStringW(L"AUDIO", file);
					WriteStringW(clip.m_Audio->m_Path, file); // TODO: GUID?
				}
				else if (clip.m_Type == ClipType::CLIP_MIDI)
				{
					WriteStringW(L"MIDI", file);

					size_t nNotes = clip.m_Notes.m_Notes.size();
					fwrite(&nNotes, sizeof(size_t), 1, file);

					for (size_t i = 0; i < nNotes; i++)
						fwrite(&clip.m_Notes.m_Notes[i], sizeof(Note), 1, file);

				}
				else
					WriteStringW(L"NONE", file);


			}

			// Automation
			int nAuto = track.m_Automation.size();
			fwrite(&nAuto, sizeof(int), 1, file);
			for (int i = 0; i < nAuto; i++)
			{
				AutomationCurve& curve = track.m_Automation[i];

				WriteStringW(curve.m_Name, file);
				fwrite(&curve.m_MaxValue, sizeof(double), 1, file);
				fwrite(&curve.m_MinValue, sizeof(double), 1, file);
				fwrite(&curve.m_DefaultValue, sizeof(double), 1, file);

				int nKeys = curve.m_Keyframes.size();
				fwrite(&nKeys, sizeof(int), 1, file);
				for (int i = 0; i < nKeys; i++)
				{
					AutomationKeyframe& key = curve.m_Keyframes[i];
					fwrite(&key.m_Time, sizeof(double), 1, file);
					fwrite(&key.m_Value, sizeof(double), 1, file);
				}
			}

			// Effects
			int nEffects = track.m_Effects.size();
			fwrite(&nEffects, sizeof(int), 1, file);
			for (int i = 0; i < nEffects; i++)
			{
				Effect& effect = *(track.m_Effects[i]);
				WriteStringW(effect.m_Type, file);
				
				if (effect.m_Type == L"VST3")
				{
					PluginEffect& plugEffect = (PluginEffect&)effect;
					WriteStringW(plugEffect.m_Path, file);

					bool isOpen = plugEffect.IsEditorOpen();
					fwrite(&isOpen, sizeof(bool), 1, file);

					StateStreamer streamer(0);
					Steinberg::tresult result1 = plugEffect.m_Plugin->m_Component->getState(&streamer);
					streamer.WriteState(file);
					//Steinberg::tresult result2 = plugEffect.m_Plugin->m_EditController->getState(&streamer);

				}
			}
		}

		fclose(file);
	}
}


void ReadProjectFile(std::wstring filepath, Document& doc)
{
	FILE* file;
	if (_wfopen_s(&file, filepath.c_str(), L"rb") == 0)
	{
		if (!file)
			return;

		char id[5] = {'\0'};
		fread(&id, 1, 4, file);

		if (strcmp(id, "ACC0") != 0)
			return;

		fread(&doc.m_HorzPos, sizeof(double), 1, file);
		fread(&doc.m_VertPos, sizeof(double), 1, file);
		fread(&doc.m_Zoom, sizeof(double), 1, file);

		fread(&doc.m_TimeDisplay, sizeof(TimeDisplay), 1, file);
		fread(&doc.m_TimeLength, sizeof(double), 1, file);
		fread(&doc.m_BPM, sizeof(double), 1, file);
		fread(&doc.m_TimeSignatureNom, sizeof(int), 1, file);

		doc.m_Tracks.clear();

		int nTracks;
		fread(&nTracks, sizeof(int), 1, file);
		for (int i = 0; i < nTracks; i++)
		{
			Track newTrack;

			ReadStringW(newTrack.m_Name, file);
			fread(&newTrack.m_TrackHeight, sizeof(int), 1, file);
			fread(&newTrack.m_Color, sizeof(TrackColor), 1, file);
			fread(&newTrack.m_Mute, sizeof(bool), 1, file);
			fread(&newTrack.m_Solo, sizeof(bool), 1, file);
			fread(&newTrack.m_Record, sizeof(bool), 1, file);

			int nClips;
			fread(&nClips, sizeof(int), 1, file);
			for (int i = 0; i < nClips; i++)
			{
				Clip newClip;

				fread(&newClip.m_StartPos, sizeof(double), 1, file);
				fread(&newClip.m_Length, sizeof(double), 1, file);
				fread(&newClip.m_AudioStartPos, sizeof(double), 1, file);
				ReadStringW(newClip.m_Text, file);

				std::wstring type;
				ReadStringW(type, file);

				if (type == L"AUDIO")
				{
					newClip.m_Type = ClipType::CLIP_AUDIO;

					std::wstring filepath;
					ReadStringW(filepath, file);

					// Check if audio clip is already loaded
					for (AudioClip* existingClip : AudioClipManager::GetClips())
					{
						if (existingClip->m_Path == filepath)
							newClip.m_Audio = existingClip;
					}

					// If audio clip is not loaded
					if (!newClip.m_Audio)
					{
						AudioClip* audioclip = new AudioClip;
						if (!audioclip->LoadAudioFile(filepath))
						{
							MessageBox(NULL, TEXT("Non-supported format."), TEXT("Error"), MB_ICONERROR);
							delete audioclip;
						}
						else
						{
							audioclip->m_Name = newClip.m_Text;
							newClip.m_Audio = audioclip;
							AudioClipManager::AddClip(audioclip);
							//PaneCollection::m_Pane->UpdateClipList();
						}
					}
				}
				else if (type == L"MIDI")
				{
					newClip.m_Type = ClipType::CLIP_MIDI;

					//NoteClip* noteClip = new NoteClip;

					size_t nNotes;
					fread(&nNotes, sizeof(size_t), 1, file);

					for (size_t i = 0; i < nNotes; i++)
					{
						Note note;
						fread(&note, sizeof(Note), 1, file);
						newClip.m_Notes.m_Notes.push_back(note);
					}

					//newClip.m_Notes = noteClip;
				}

				newTrack.m_Clips.push_back(newClip);
			}

			// Automation
			int nAuto;
			fread(&nAuto, sizeof(int), 1, file);
			for (int i = 0; i < nAuto; i++)
			{
				AutomationCurve curve;

				ReadStringW(curve.m_Name, file);
				fread(&curve.m_MaxValue, sizeof(double), 1, file);
				fread(&curve.m_MinValue, sizeof(double), 1, file);
				fread(&curve.m_DefaultValue, sizeof(double), 1, file);

				int nKeys;
				fread(&nKeys, sizeof(int), 1, file);
				for (int i = 0; i < nKeys; i++)
				{
					AutomationKeyframe key;
					fread(&key.m_Time, sizeof(double), 1, file);
					fread(&key.m_Value, sizeof(double), 1, file);
					curve.m_Keyframes.push_back(key);
				}

				newTrack.m_Automation.push_back(curve);
			}

			// Effects
			int nEffects;
			fread(&nEffects, sizeof(int), 1, file);
			for (int i = 0; i < nEffects; i++)
			{
				std::wstring type;
				ReadStringW(type, file);

				if (type == L"VST3")
				{
					std::wstring path;
					ReadStringW(path, file);

					bool isOpen;
					fread(&isOpen, sizeof(bool), 1, file);

					// Create and load VST3 plugin
					PluginEffect* vstPlugin = new PluginEffect(g_hMainWnd, path, isOpen);
					newTrack.m_Effects.push_back(vstPlugin);

					// Set the saved state
					StateStreamer streamer(0, file);
					//Steinberg::tresult result2 = vstPlugin->m_Plugin->m_EditController->setState(&streamer);
					Steinberg::tresult result1 = vstPlugin->m_Plugin->m_Component->setState(&streamer);

				}
			}
			doc.m_Tracks.push_back(newTrack);
		}


		fclose(file);
	}
}
