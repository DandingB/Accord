#pragma once
#include "Common.h"

#include <Windows.h>
#include <tchar.h>
#include <string>
#include <vector>
#include <algorithm>
#include <cmath>

#include "Audio/CoreAudio.h"

class AudioClip;

enum class UICursor { CURSOR_ARROW, CURSOR_RESIZE_FRONT, CURSOR_RESIZE_BACK, CURSOR_HAND, CURSOR_MOVE, CURSOR_KEYADD, CURSOR_KEYMOVE, CURSOR_SIDEWAY };
enum class TimeDisplay { DECIMAL, BEATS_AND_BARS };
enum class TrackDisplayType { CLIPS, AUTOMATION };
enum class TrackType { AUDIO, MIDI, BUS };
enum class HitTestBounds { CLIP_BODY, CLIP_FRONT, CLIP_BACK, KEY_BODY, OUT_OF_TRACK, OUT_OF_CLIP };

enum class ClipType { CLIP_AUDIO, CLIP_MIDI, CLIP_NONE };

struct TrackColor
{
	int r = 0, g = 0, b = 0;
};

struct HitTestResult
{
	int iTrack = -1;
	int iClip = -1;
	HitTestBounds bound = HitTestBounds::OUT_OF_TRACK;
};

////////////////
// Automation //
////////////////
struct AutomationKeyframe
{
	double m_Time = 0.0;
	double m_Value = 0.0;
};

struct AutomationCurve
{
	std::vector<AutomationKeyframe> m_Keyframes;
	std::vector<int> m_SelKeys;

	double m_MaxValue = 1.0;
	double m_MinValue = -1.0;
	double m_DefaultValue = 0.0;

	std::wstring m_Name;

	// Get the interpolated value at chosen time
	double ValueAtTime(double time);
	void ClearSelection();
	void SortByTime(double selectionOffset);
};

//////////
// MIDI //
//////////
struct Note
{
	double m_StartPos = 0.0; // StartRec position of note in seconds
	double m_Length = 0.0;	 // Length of the note in seconds

	int16_t m_Channel = 0;
	int16_t m_Pitch = 0;
	float m_Tuning = 0.f;
	float m_Velocity = 1.f;

};

struct NoteClip
{
	std::vector<Note> m_Notes;

	int16_t GetHighestNote()
	{
		int16_t highest = 0;
		for (Note& note : m_Notes)
		{
			if (note.m_Pitch > highest)
				highest = note.m_Pitch;
		}
		return highest;
	}
	int16_t GetLowestNote()
	{
		int16_t lowest = 32767;
		for (Note& note : m_Notes)
		{
			if (note.m_Pitch < lowest)
				lowest = note.m_Pitch;
		}
		return lowest;
	}

	// TODO: Pitch bend curves
};


struct Clip
{
	ClipType m_Type = ClipType::CLIP_NONE;

	double m_StartPos = 0.0;
	double m_Length = 0.0;
	double m_AudioStartPos = 0.0;
	std::wstring m_Text;

	bool m_RecordingClip = false;

	// Clip data
	AudioClip* m_Audio = nullptr;
	NoteClip m_Notes;

};

struct Track
{
	std::vector<Clip> m_Clips;
	std::vector<unsigned> m_SelClips;
	std::wstring m_Name;

	int m_TrackHeight = 50;
	TrackColor m_Color;

	bool m_Mute = false;
	bool m_Solo = false;
	bool m_Record = false;

	TrackDisplayType m_TrackDisplay = TrackDisplayType::CLIPS;

	// Automation curves
	std::vector<AutomationCurve> m_Automation;
	int m_CurrentAutomation = -1;

	// Effects
	std::vector<Effect*> m_Effects;

	// Input and output
	int m_InputDeviceChannel = 0;
	int m_InputMIDIDevice = -1;
	int m_OutputDevice = 0;

	AutomationCurve& GetCurrentAutomation();
};

struct Document
{
	// Document display
	double m_HorzPos = 0.0; // Horizontal position offset in seconds
	double m_VertPos = 0.0; // Vertial position
	double m_Zoom = 0.05; // Seconds per pixel

	// Document variables
	TimeDisplay m_TimeDisplay = TimeDisplay::BEATS_AND_BARS;
	double m_TimeLength = 120;		// Document time length
	double m_BPM = 82;				// Beats per minute
	int m_TimeSignatureNom = 4;		// Time Signature Numerator
	//int m_TimeSignatureDeNom = 4; // Time Signature Denominator (not implemented)

	// Tracks in this document
	std::vector<Track> m_Tracks;
	int m_SelTrack = -1;

	int m_InputDevice = 0;

	// Helper varables
	std::atomic<bool> m_bIsOneTrackSolo = false;

	std::mutex m_WriteMutex;
};

bool ClipBodyIntersection(short mX, int track, int clip, Document& document);
bool ClipFrontResizeIntersection(short mX, int track, int clip, Document& document);
bool ClipBackResizeIntersection(short mX, int track, int clip, Document& document);

bool ClipBodyRectIntersection(RECT& rect, int track, int clip, Document& document);

int TrackBodyIntersection(short mY, Document& document);
HitTestResult DocumentHitTest(short mX, short mY, Document& doc);

// Misc functions
int GetTrackYPos(int iTrack, Document& document);

// Automation key functions
bool KeyBodyIntersection(short mX, short mY, int track, int clip, Document& document);
bool IsKeySelected(int iKey, AutomationCurve& curve);