#include "MIDIEventRecorder.h"
#include "Controls/TrackEditor/Document.h"
#include "MIDI/RtMidi.h"

MIDIEventRecorder::MIDIEventRecorder()
{
	midiin = new RtMidiIn;

	unsigned int nPorts = midiin->getPortCount();
	if (nPorts == 0) {
		return;
	}
	midiin->openPort(0);
}

MIDIEventRecorder::~MIDIEventRecorder()
{
	delete midiin;
}

void MIDIEventRecorder::StartProcessing()
{
	m_Active = true;
	m_thread = std::thread(&MIDIEventRecorder::EventThread, this);
}

void MIDIEventRecorder::StopProcessing()
{
	if (m_Active)
	{
		m_Active = false;
		m_thread.join();
	}
}

void MIDIEventRecorder::StartRec(MIDIMap map)
{
	m_Mapper = map;
	m_Time = 0.0;

	m_Recording = true;
}

void MIDIEventRecorder::StopRec()
{
	m_Recording = false;
}

void MIDIEventRecorder::EventThread()
{
	std::unordered_map<int, Note> notesPlaying;

	while (m_Active)
	{
		auto begin = std::chrono::high_resolution_clock::now(); // Performance mesaure start <-----------------

		stamp = midiin->getMessage(&message);
		nBytes = message.size();

		if (nBytes > 1)
		{
			std::unique_lock<std::mutex> lm(m_muxEditEvents);
			if (message[2] > 0) // Note on
			{
				MIDIEvent event;
				event.m_EventType = MIDIEvent::NoteOn;
				event.m_Channel = 0;
				event.m_Pitch = (int16_t)message[1];
				event.m_Velocity = (float)message[2] / 128.0;
				event.m_Tuning = 0.0;

				m_PendingMIDIEvents.push_back(event);


				if (m_Recording)
				{
					Note note;
					note.m_Channel = 0;
					note.m_StartPos = m_Time;
					note.m_Pitch = (int16_t)message[1];
					note.m_Velocity = (float)message[2] / 128.0;
					note.m_Tuning = 0.0;
					notesPlaying[(int)message[1]] = note;
				}
			}
			else				// Note off
			{
				MIDIEvent event;
				event.m_EventType = MIDIEvent::NoteOff;
				event.m_Channel = 0;
				event.m_Pitch = (int16_t)message[1];
				event.m_Velocity = (float)message[2] / 128.0;
				event.m_Tuning = 0.0;

				m_PendingMIDIEvents.push_back(event);


				if (m_Recording)
				{
					Note note = notesPlaying[(int)message[1]];
					note.m_Length = m_Time - note.m_StartPos;

					notesPlaying.erase((int)message[1]);

					for (MIDIMapEntry entry : m_Mapper.m_Entries)
					{
						NoteClip* clip = entry.m_ClipRef;
						clip->m_Notes.push_back(note);
					}
				}

			}
		}

		Sleep(10);

		auto end = std::chrono::high_resolution_clock::now(); // Performance mesaure end <-----------------
		m_Time += (double)std::chrono::duration_cast<std::chrono::nanoseconds>(end - begin).count() / 1000000000.0;
	}
}
