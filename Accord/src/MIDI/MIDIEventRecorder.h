#pragma once
#include <vector>
#include <thread>
#include <mutex>

struct NoteClip;
class RtMidiIn;

// Data mapping
struct MIDIMapEntry
{
	NoteClip* m_ClipRef; // Where to store the audio
	int m_Device; // Channel to pull data from
};

struct MIDIMap
{
	std::vector<MIDIMapEntry> m_Entries;
};

// MIDI event list

struct MIDIEvent
{
	enum MIDIEventType { NoteOn, NoteOff };

	MIDIEventType m_EventType;

	int16_t m_Channel = 0;
	int16_t m_Pitch = 0;
	float m_Tuning = 0.f;
	float m_Velocity = 1.f;
};

class MIDIEventRecorder
{
	RtMidiIn* midiin;

	std::vector<unsigned char> message;
	int nBytes, i;
	double stamp;

	double m_Time = 0.0;
	std::thread m_thread;

public:
	MIDIEventRecorder();
	~MIDIEventRecorder();

	void StartProcessing();
	void StopProcessing();

	void StartRec(MIDIMap map);
	void StopRec();

	void EventThread();

	MIDIMap m_Mapper;
	bool m_Active = false;
	bool m_Recording = false;

	// Pending real-time MIDI events. Cleared by the consuming thread
	std::vector<MIDIEvent> m_PendingMIDIEvents;
	std::mutex m_muxEditEvents;
};