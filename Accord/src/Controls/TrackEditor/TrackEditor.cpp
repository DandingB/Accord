#include "TrackEditor.h"
#include "PaneCollection.h"

BOOL TrackEditor::m_bIsRegistered = TrackEditor::RegisterWndClass();

BOOL TrackEditor::RegisterWndClass()
{
	WNDCLASS wc = { 0 };

	wc.style = CS_GLOBALCLASS | CS_DBLCLKS;
	wc.lpfnWndProc = WndProc;
	wc.hCursor = NULL;
	wc.lpszClassName = TEditor;

	return RegisterClass(&wc);
}

TrackEditor::TrackEditor(HWND parent, std::wstring text, UINT x, UINT y, UINT width, UINT height)
{
	m_TrackPanel = nullptr;
	m_Timeline = nullptr;
	m_TimeEditRef = nullptr;

	//m_hWnd = CreateWindowW(TEditor, text.c_str(), WS_VISIBLE | WS_CHILD | WS_TABSTOP, x, y, width, height, parent, NULL, NULL, this);
	m_hWnd = CreateWindowEx(NULL, TEditor, text.c_str(), WS_VISIBLE | WS_CHILD | WS_TABSTOP, x, y, width, height, parent, NULL, NULL, this);

	hdcmem = CreateCompatibleDC(GetDC(m_hWnd)); 
	hbmBackBuffer = CreateCompatibleBitmap(GetDC(m_hWnd), width, height);
	hbmOldBitmap = NULL;

	m_AudioContext = new AudioDeviceDocument(48000, 2, &Doc());
	m_RecDevice = new AudioRecDevice(Doc().m_InputDevice);

	m_AudioContext->StartProcessing(&(m_MIDIRec.m_PendingMIDIEvents));
	m_MIDIRec.StartProcessing();

	ReadWAVFile(m_MetronomeUp, L"resources//metronome_up.wav");
	ReadWAVFile(m_MetronomeDown, L"resources//metronome_down.wav");


	hCursorArrow = LoadCursorW(NULL, IDC_ARROW);
	hCursorMove = LoadCursorFromFileW(L"resources//grab.cur");
	hCursorResizeFront = LoadCursorFromFileW(L"resources//resize_front.cur");
	hCursorResizeBack = LoadCursorFromFileW(L"resources//resize_back.cur");
	hCursorKeyMove = LoadCursorW(NULL, IDC_HAND);


	AutomationCurve volCurve;
	volCurve.m_Name = L"Volume";
	volCurve.m_MaxValue = 10.0;
	volCurve.m_MinValue = 0.0;
	volCurve.m_DefaultValue = 1.0;

	AutomationCurve panCurve;
	panCurve.m_Name = L"Panning";
	panCurve.m_MaxValue = 1.0;
	panCurve.m_MinValue = -1.0;

	Track track1;
	track1.m_TrackHeight = 80;
	track1.m_Name = L"Track 1";
	track1.m_Automation.push_back(volCurve);
	track1.m_Automation.push_back(panCurve);
	track1.m_Color = {100,200,200};

	Clip newClip;

	//NoteClip* noteClip = new NoteClip;
	newClip.m_Notes.m_Notes.push_back({0.0, 1.0, 0, 70, 0.f, 1.f});
	newClip.m_Notes.m_Notes.push_back({1.0, 1.0, 0, 72, 0.f, 1.f});
	newClip.m_Notes.m_Notes.push_back({2.0, 1.0, 0, 74, 0.f, 1.f});

	
	newClip.m_Type = ClipType::CLIP_MIDI;
	newClip.m_Text = L"MIDI";
	newClip.m_Length = 10;
	track1.m_Clips.push_back(newClip);

	Track track2;
	track2.m_TrackHeight = 80;
	track2.m_Name = L"Track 2";
	track2.m_Automation.push_back(volCurve);
	track2.m_Automation.push_back(panCurve);
	track2.m_Color = { 200,100,100 };

	Track track3;
	track3.m_TrackHeight = 80;
	track3.m_Name = L"Track 3";
	track3.m_Automation.push_back(volCurve);
	track3.m_Automation.push_back(panCurve);
	track3.m_Color = { 100,200,100 };

	Track track4;
	//track4.m_Clips.push_back({ 0,2,0, "Test" });
	track4.m_TrackHeight = 80;
	track4.m_Name = L"Track 4";
	track4.m_Automation.push_back(volCurve);
	track4.m_Automation.push_back(panCurve);
	track4.m_Color = { 200,100,200 };

	Doc().m_Tracks.push_back(track1);
	Doc().m_Tracks.push_back(track2);
	Doc().m_Tracks.push_back(track3);
	Doc().m_Tracks.push_back(track4);

}

TrackEditor::~TrackEditor()
{
	HDC hDC = GetDC(m_hWnd);
	
	SelectObject(hDC, hbmOldBitmap); DeleteObject(hbmOldBitmap);
	SelectObject(hDC, hbmBackBuffer); DeleteObject(hbmBackBuffer);
	DeleteDC(hdcmem);

	DeleteDC(hDC);

	m_AudioContext->StopProcessing();
	m_MIDIRec.StopProcessing();

	delete m_AudioContext;
	delete m_RecDevice;

	delete m_MetronomeUp;
	delete m_MetronomeDown;


	for (Track& track : Doc().m_Tracks)
	{
		for (Effect* effect : track.m_Effects)
		{
			effect->Close();
			delete effect;
		}
	}


	UnregisterClass(TEditor, GetModuleHandle(NULL));
}

void TrackEditor::SetPosition(UINT x, UINT y, UINT width, UINT height)
{
	SetWindowPos(m_hWnd, NULL, x, y, width, height, NULL);
}

void TrackEditor::SetUICursor(UICursor cursor)
{
	switch (cursor)
	{
	case UICursor::CURSOR_ARROW:
		SetCursor(hCursorArrow);
		break;
	case UICursor::CURSOR_MOVE:
		SetCursor(hCursorMove);
		break;
	case UICursor::CURSOR_RESIZE_FRONT:
		SetCursor(hCursorResizeFront);
		break;
	case UICursor::CURSOR_RESIZE_BACK:
		SetCursor(hCursorResizeBack);
		break;
	case UICursor::CURSOR_KEYADD:
		//SetCursor(hCursorResizeBack);
		break;
	case UICursor::CURSOR_KEYMOVE:
		SetCursor(hCursorKeyMove);
		break;
	default:
		SetCursor(hCursorArrow);
		break;
	}
}

void TrackEditor::SetUICursorByPosition(short mX, short mY)
{
	UICursor cursorPrompt = UICursor::CURSOR_ARROW;

	int mouseOverTrack = TrackBodyIntersection(mY, Doc());
	if (mouseOverTrack == -1)
	{
		SetUICursor(cursorPrompt);
		return;
	}

	Track& track = Doc().m_Tracks[mouseOverTrack];

	if (track.m_TrackDisplay == TrackDisplayType::AUTOMATION)
	{
		// Decide which cursor to set
		for (int i = (int)track.GetCurrentAutomation().m_Keyframes.size() - 1; i >= 0; i--)
		{
			if (KeyBodyIntersection(mX, mY, mouseOverTrack, i, Doc()))
			{
				cursorPrompt = UICursor::CURSOR_KEYMOVE;
			}
		}
	}
	else
	{
		// Decide which cursor to set
		for (int i = (int)track.m_Clips.size() - 1; i >= 0; i--)
		{
			// Check if mouse is in position to resize clips
			if (ClipFrontResizeIntersection(mX, mouseOverTrack, i, Doc()))
			{
				cursorPrompt = UICursor::CURSOR_RESIZE_FRONT;
				break;
			}

			if (ClipBackResizeIntersection(mX, mouseOverTrack, i, Doc()))
			{
				cursorPrompt = UICursor::CURSOR_RESIZE_BACK;
				break;
			}

			if (ClipBodyIntersection(mX, mouseOverTrack, i, Doc()))
				break;
		}
	}
	SetUICursor(cursorPrompt);
}

void TrackEditor::Invalidate()
{
	InvalidateRect(m_hWnd, NULL, FALSE);
	InvalidateRect(m_Timeline, NULL, FALSE);
	InvalidateRect(m_TrackPanel, NULL, FALSE);
}

void TrackEditor::InvalidateTrack(int track)
{
	RECT rClient;
	GetClientRect(m_hWnd, &rClient);

	int height = GetTrackYPos(track, Doc());
	RECT rect = { 0, height - Doc().m_VertPos, rClient.right, height + Doc().m_Tracks[track].m_TrackHeight - Doc().m_VertPos };
	InvalidateRect(m_hWnd, &rect, FALSE);
}

void TrackEditor::ClearAllSelection()
{
	for (Track& track : Doc().m_Tracks)
	{
		track.m_SelClips.clear();
		for (AutomationCurve& curve : track.m_Automation)
			curve.ClearSelection();
	}
}


void TrackEditor::AddClip(Clip clip, int onTrack)
{
	if (onTrack >= 0 && onTrack < Doc().m_Tracks.size())
		Doc().m_Tracks[onTrack].m_Clips.push_back(clip);

	InvalidateRect(m_hWnd, NULL, FALSE);
}

void TrackEditor::Play()
{
	if (!m_Playing)
	{
		m_AudioContext->m_SamplePos = m_PlayThumbPos * 48000;
		m_AudioContext->Play();
		m_Playing = true;
	}
}

void TrackEditor::StopRec()
{
	if (m_Playing)
	{
		if (m_AudioContext->m_bPlaying)
			m_AudioContext->StopRec();

		m_Playing = false;

		// StopRec ongoing recording
		if (m_Recording)
		{
			m_Recording = false;
			m_RecDevice->StopRec();
			m_MIDIRec.StopRec();

			for (Clip* clip : m_RecordingClips)
			{
				if (clip->m_Type == ClipType::CLIP_AUDIO)
				{
					// Set the final length of the audio clips
					clip->m_Audio->m_Data->m_nSamples = (unsigned)clip->m_Audio->m_Data->m_Data[0].size() / clip->m_Audio->m_Data->m_nChannels;
					clip->m_Audio->m_Data->m_Length = (double)clip->m_Audio->m_Data->m_nSamples / (double)clip->m_Audio->m_Data->m_SampleRate;

					clip->m_Length = clip->m_Audio->m_Data->m_Length;

					// Set vector capaticy() to size() to remove unused allocated memory
					for (std::vector<float>& samples : clip->m_Audio->m_Data->m_Data)
						samples.shrink_to_fit();

					clip->m_RecordingClip = false;
					// Generate MIP data
					//GenerateMIP(clip->m_Audio->m_MIP, clip->m_Audio->m_Data, 512);
				}
			}
			m_RecordingClips.clear();
			m_TimeEditRef->SetTime(m_PlayThumbPos, false);
		}
	}
}

void TrackEditor::StartRecording()
{
	//RenderAudio();

	AudioMap audioMap;
	MIDIMap midiMap;

	// Get recording tracks
	for (int iTrack = 0; iTrack < Doc().m_Tracks.size(); iTrack++)
	{
		Track& track = Doc().m_Tracks[iTrack];
		if (track.m_Record)
		{
			if (track.m_InputDeviceChannel > -1)
			{
				int nClip = (int)AudioClipManager::GetClips().size() + 1;

				//double outputLatency = 0.032;
				//double inputLatency = 0.28;

				Clip recordingClip; // Create new clip
				recordingClip.m_Type = ClipType::CLIP_AUDIO;
				recordingClip.m_StartPos = m_PlayThumbPos;
				recordingClip.m_AudioStartPos = m_PlayThumbPos;
				recordingClip.m_Length = 0.01;
				recordingClip.m_Text = L"Recording " + std::to_wstring(nClip);
				recordingClip.m_RecordingClip = true;

				Doc().m_Tracks[iTrack].m_Clips.push_back(recordingClip);
				Clip* clipRef = &(Doc().m_Tracks[iTrack].m_Clips[Doc().m_Tracks[iTrack].m_Clips.size() - 1]); // Create a reference to clip

				// Create new audio clip with data
				clipRef->m_Audio = new AudioClip;
				clipRef->m_Audio->m_Name = L"Recording " + std::to_wstring(nClip);
				clipRef->m_Audio->m_MIP = new MIP_AudioData;
				clipRef->m_Audio->m_MIP->spm = 512;
				clipRef->m_Audio->m_Data = new AudioData;
				clipRef->m_Audio->m_Data->m_Data.resize(1);
				//clipRef->m_Audio->m_Data->m_Data[0].reserve(48000); // Reserve capacity for one second in advance
				clipRef->m_Audio->m_Data->m_BitDepth = 32;
				clipRef->m_Audio->m_Data->m_nChannels = 1;
				clipRef->m_Audio->m_Data->m_SampleRate = 48000;

				// Add audio clip to clip manager
				AudioClipManager::AddClip(clipRef->m_Audio);

				m_RecordingClips.push_back(clipRef);

				audioMap.m_Entries.push_back({ clipRef->m_Audio->m_Data , Doc().m_Tracks[iTrack].m_InputDeviceChannel });
			}

			if (track.m_InputMIDIDevice > -1)
			{
				Clip recordingClip; // Create new clip
				recordingClip.m_Type = ClipType::CLIP_MIDI;
				recordingClip.m_StartPos = m_PlayThumbPos;
				recordingClip.m_AudioStartPos = m_PlayThumbPos;
				recordingClip.m_Length = 0.01;
				recordingClip.m_Text = L"MIDI";
				recordingClip.m_RecordingClip = true;

				Doc().m_Tracks[iTrack].m_Clips.push_back(recordingClip);
				Clip* clipRef = &(Doc().m_Tracks[iTrack].m_Clips[Doc().m_Tracks[iTrack].m_Clips.size() - 1]); // Create a reference to clip
				NoteClip* noteRef = &(clipRef->m_Notes);

				m_RecordingClips.push_back(clipRef);

				midiMap.m_Entries.push_back({ noteRef , Doc().m_Tracks[iTrack].m_InputMIDIDevice });
			}
		}
	}

	if (m_RecordingClips.empty())
	{
		Play();
		return;
	}
	else
		m_Recording = true;


	// StartRec recording device and play
	m_RecDevice->StartRec(audioMap);
	m_MIDIRec.StartRec(midiMap);
	Play();

}

void TrackEditor::PaintBackground(HDC hDC, RECT* client, RECT* prcDirty, BOOL bErase)
{
	HBRUSH hBG = CreateSolidBrush(RGB(28, 28, 28));
	HBRUSH hBG1 = CreateSolidBrush(RGB(35, 35, 35));
	HBRUSH hBG2 = CreateSolidBrush(RGB(30, 30, 30));

	FillRect(hDC, prcDirty, hBG);

	bool intersect = true;

	int height = 0;
	for (int iTrack = 0; iTrack < Doc().m_Tracks.size(); iTrack++)
	{
		Track& track = Doc().m_Tracks[iTrack];

		RECT rBG = { 0, height - (LONG)Doc().m_VertPos, client->right, height + track.m_TrackHeight - (LONG)Doc().m_VertPos };
		RECT rBGCropped; // Crop the line to dirtyRect for better performance
		intersect = IntersectRect(&rBGCropped, &rBG, prcDirty);

		if (intersect)
			FillRect(hDC, &rBGCropped, ((iTrack & 1) == 0) ? hBG1 : hBG2);

		height += track.m_TrackHeight;
	}

	SelectObject(hDC, hBG1); DeleteObject(hBG1);
	SelectObject(hDC, hBG2); DeleteObject(hBG2);
	SelectObject(hDC, hBG); DeleteObject(hBG);
}

void TrackEditor::PaintGrid(HDC hDC, RECT* client, RECT* prcDirty, BOOL bErase)
{
	bool intersect = true;

	HBRUSH bLine = CreateSolidBrush(RGB(60, 60, 60));
	HBRUSH bLineSel = CreateSolidBrush(RGB(100, 100, 100));

	HFONT hFont = CreateFontW(14, 0, 0, 0, FW_DONTCARE, FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_OUTLINE_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, VARIABLE_PITCH, TEXT("Segoe UI"));
	SetBkMode(hDC, TRANSPARENT);
	SetTextColor(hDC, RGB(255, 255, 255));

	SelectObject(hDC, hFont);

	switch (Doc().m_TimeDisplay)
	{
	case TimeDisplay::DECIMAL:

		// Draw time display in decimal
		for (int i = 0; i < Doc().m_TimeLength; i++)
		{
			double hPos = std::round(i * (1 / Doc().m_Zoom) - (Doc().m_HorzPos / Doc().m_Zoom));

			RECT text = { hPos - 10, 2, hPos + 11, 20 };
			RECT textCropped; // Crop the line to dirtyRect for better performance
			intersect = IntersectRect(&textCropped, &text, prcDirty);

			RECT line = { hPos, 0, hPos + 1, client->bottom };
			RECT lineCropped; // Crop the line to dirtyRect for better performance
			bool intersect = IntersectRect(&lineCropped, &line, prcDirty);

			lineCropped.left = line.left; lineCropped.right = line.right;

			if (intersect)
				FillRect(hDC, &lineCropped, bLine);
		}

		break;

	case TimeDisplay::BEATS_AND_BARS:

		// Draw time display in beats and bars
		for (int i = 0; i < (int)Doc().m_BPM * (Doc().m_TimeLength / 60); i++)
		{
			int hPos = std::round((i / (Doc().m_BPM / 60.f)) * (1 / Doc().m_Zoom) - (Doc().m_HorzPos / Doc().m_Zoom));

			RECT text = { hPos - 10, 2, hPos + 11, 20 };
			RECT textCropped; // Crop the line to dirtyRect for better performance
			intersect = IntersectRect(&textCropped, &text, prcDirty);

			if (Doc().m_Zoom < 0.04)
			{
				RECT line = { hPos, 0, hPos + 1, client->bottom };
				RECT lineCropped;
				intersect = IntersectRect(&lineCropped, &line, prcDirty);

				lineCropped.left = line.left; lineCropped.right = line.right;

				if (intersect)
					FillRect(hDC, &lineCropped, (i % Doc().m_TimeSignatureNom == 0) ? bLineSel : bLine);
			}
			else
			{
				if (i % Doc().m_TimeSignatureNom == 0)
				{
					RECT line = { hPos, 0, hPos + 1, client->bottom };
					RECT lineCropped;
					intersect = IntersectRect(&lineCropped, &line, prcDirty);

					lineCropped.left = line.left; lineCropped.right = line.right;

					if (intersect)
						FillRect(hDC, &lineCropped, bLineSel);
				}
			}
		}

		break;
	}

	SelectObject(hDC, hFont); DeleteObject(hFont);
	SelectObject(hDC, bLine); DeleteObject(bLine);
	SelectObject(hDC, bLineSel); DeleteObject(bLineSel);

}

void TrackEditor::PaintClips(HDC hDC, RECT* client, RECT* prcDirty, BOOL bErase)
{

	HBRUSH bKeyBody = CreateSolidBrush(RGB(130, 130, 130));
	HBRUSH bKeyBodySel = CreateSolidBrush(RGB(110, 190, 255));
	HBRUSH bClipEdge = CreateSolidBrush(RGB(10, 10, 10));
	HBRUSH bClipEdgeSel = CreateSolidBrush(RGB(200, 200, 200));
	HBRUSH bSnapPoint = CreateSolidBrush(RGB(220, 220, 220));

	HFONT hFont = CreateFontW(14, 0, 0, 0, FW_DONTCARE, FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_OUTLINE_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, VARIABLE_PITCH, TEXT("Segoe UI"));
	SetBkMode(hDC, TRANSPARENT);
	SetTextColor(hDC, RGB(255, 255, 255));

	bool intersect = true;

	int height = 0;
	for (int iTrack = 0; iTrack < Doc().m_Tracks.size(); iTrack++)
	{
		Track& track = Doc().m_Tracks[iTrack];

		// Track colors
		HBRUSH bClip = CreateSolidBrush(RGB(track.m_Color.r / 2, track.m_Color.g / 2, track.m_Color.b / 2));
		HBRUSH bClipSel = CreateSolidBrush(RGB(track.m_Color.r, track.m_Color.g, track.m_Color.b));

		for (int iClip = 0; iClip < track.m_Clips.size(); iClip++)
		{
			Clip& clip = track.m_Clips[iClip];

			// Calculate pixel position
			double x = std::round((clip.m_StartPos - Doc().m_HorzPos) / Doc().m_Zoom);
			double x2 = std::round(((clip.m_StartPos - Doc().m_HorzPos) + clip.m_Length) / Doc().m_Zoom);
			double a_x = std::round((clip.m_AudioStartPos - Doc().m_HorzPos) / Doc().m_Zoom);
			double a_x2 = std::round(((clip.m_AudioStartPos - Doc().m_HorzPos) + clip.m_Length) / Doc().m_Zoom);

			RECT rClip = { x,height - Doc().m_VertPos, x2,height + track.m_TrackHeight - Doc().m_VertPos };
			RECT rClipAudio = { a_x, height - Doc().m_VertPos, a_x2, height + track.m_TrackHeight - Doc().m_VertPos };

			// If the clip is seleced and a dragging operation is ongoing, visualize the dragging
			// The drag operation will first be final  when the user lets go of the drag
			bool selected = IsClipSelected(iTrack, iClip);
			if (selected && m_DragData.m_Mode == DragOperation::MOVE)
			{
				rClip.left = std::round(x + m_DragClipOffset / Doc().m_Zoom);
				rClip.right = std::round(x2 + m_DragClipOffset / Doc().m_Zoom);

				rClipAudio.left = std::round(a_x + m_DragClipOffset / Doc().m_Zoom);
				rClipAudio.right = std::round(a_x2 + m_DragClipOffset / Doc().m_Zoom);
			}

			if (iTrack == m_DragData.m_iTrack && iClip == m_DragData.m_iClip)
			{
				if (m_DragData.m_Mode == DragOperation::RESIZE_FRONT)
					rClip.left = std::round(x + m_DragClipOffset / Doc().m_Zoom);

				if (m_DragData.m_Mode == DragOperation::RESIZE_BACK)
					rClip.right = std::round(x2 + m_DragClipOffset / Doc().m_Zoom);
			}

			RECT rClipCropped; // Crop the line to dirtyRect for better performance
			intersect = IntersectRect(&rClipCropped, &rClip, prcDirty);
			RECT rClipInflate = rClip;
			InflateRect(&rClipInflate, -1, -1);


			if (selected && intersect)
			{
				FillRect(hDC, &rClipCropped, bClipSel);
				FrameRect(hDC, &rClip, bClipEdgeSel);
				FrameRect(hDC, &rClipInflate, bClipEdgeSel);
			}
			else if (intersect)
			{
				FillRect(hDC, &rClipCropped, bClip);
				FrameRect(hDC, &rClip, bClipEdge);
			}

			//FillRect(hDC, &rClipCropped, bTest);

			// Draw text
			RECT text = { rClip.left + 6, rClip.top, rClip.right - 6, rClip.top + 18 };
			RECT rtTextCropped; // Crop the line to dirtyRect for better performance
			intersect = IntersectRect(&rtTextCropped, &text, prcDirty);

			if (intersect)
			{
				SelectObject(hDC, hFont);
				DrawTextW(hDC, clip.m_Text.c_str(), -1, &text, DT_VCENTER | DT_SINGLELINE);
			}

			// TODO: Optimize for performance 
			InflateRect(&rClip, -1, -1);

			intersect = IntersectRect(&rtTextCropped, &rClip, prcDirty);

			// Draw audio waveform
			if (clip.m_Audio and intersect)
			{
				double MIPSampleRate = (double)clip.m_Audio->m_Data->m_SampleRate / (double)clip.m_Audio->m_MIP->spm;
				double vZoom = track.m_TrackHeight * 1.4;

				for (unsigned i = 0; i < clip.m_Audio->m_MIP->m_Peaks.size(); i++)
				{
					MIP_Sample& sample = clip.m_Audio->m_MIP->m_Peaks[i];
					double SecPos = (double)i / MIPSampleRate; // Position in seconds reference
					double sampleX = SecPos / Doc().m_Zoom; // Position in pixel space					
					
					double NextSecPos = (double)(i + 1) / MIPSampleRate; // Position in seconds reference
					double NextsampleX = NextSecPos / Doc().m_Zoom; // Position in pixel space

					double y = -vZoom * sample.highest + track.m_TrackHeight / 2;
					double sampleheight = (vZoom * sample.highest) - (vZoom * sample.lowest);

					RECT rSample = { rClipAudio.left + sampleX, height + y - Doc().m_VertPos, rClipAudio.left + NextsampleX, height + y + sampleheight - Doc().m_VertPos };
					intersect = IntersectRect(&rSample, &rSample, &rClip);
					RECT rSampleCropped; // Crop the line to dirtyRect for better performance
					intersect = IntersectRect(&rSampleCropped, &rSample, prcDirty);

					if (!(rSample.left >= rClip.left + 1 and rSample.left < rClip.right - 1))
						continue;

					if (intersect)
						FillRect(hDC, &rSample, bSnapPoint);

				}
			}
			// Draw MIDI notes
			if (clip.m_Type == ClipType::CLIP_MIDI and intersect)
			{
				int16_t highest = clip.m_Notes.GetHighestNote();
				int16_t lowest = clip.m_Notes.GetLowestNote();
				int16_t diff = highest - lowest;
				if (diff < 8)
					diff = 8;

				for (unsigned i = 0; i < clip.m_Notes.m_Notes.size(); i++)
				{
					Note& note = clip.m_Notes.m_Notes[i];
					double startX = note.m_StartPos / Doc().m_Zoom;
					double endX = (note.m_StartPos + note.m_Length) / Doc().m_Zoom;

					double notePos = ((double)(note.m_Pitch - lowest) / (double)(diff)) * (track.m_TrackHeight - 30);
					double posY = height + track.m_TrackHeight - 10 - notePos - Doc().m_VertPos;

					RECT rNote = { rClipAudio.left + startX, 
									posY - (1 / (double)diff) * (track.m_TrackHeight - 30),
									rClipAudio.left + endX, 
									posY};

					intersect = IntersectRect(&rNote, &rNote, &rClip);

					if (intersect)
						FillRect(hDC, &rNote, bSnapPoint);
				}
			}
		}

		///////////////
		// AUTOMATION
		///////////////
		Gdiplus::Graphics graphics(hDC);
		
		Gdiplus::SolidBrush bTrack(Gdiplus::Color(200, 20, 20, 20));
		Gdiplus::Pen pen(Gdiplus::Color(255, 50, 100, 200), 2);

		if (track.m_TrackDisplay == TrackDisplayType::AUTOMATION)
		{
			RECT rTrack = { 0, height - Doc().m_VertPos, client->right, height + track.m_TrackHeight - Doc().m_VertPos };
			RECT rTrackCropped;
			intersect = IntersectRect(&rTrackCropped, &rTrack, prcDirty);

			if (intersect)
			{
				Gdiplus::Rect rTrackGDI(rTrackCropped.left, rTrackCropped.top, rTrackCropped.right - rTrackCropped.left, rTrackCropped.bottom - rTrackCropped.top);

				graphics.SetSmoothingMode(Gdiplus::SmoothingModeDefault);
				graphics.FillRectangle(&bTrack, rTrackGDI);


				if (track.GetCurrentAutomation().m_Keyframes.size() > 0)
				{
					AutomationKeyframe* prevKey = nullptr;
					double prevX = 0;
					double prevY = 0;

					for (int iKey = 0; iKey < track.GetCurrentAutomation().m_Keyframes.size(); iKey++)
					{
						AutomationKeyframe& key = track.GetCurrentAutomation().m_Keyframes[iKey];

						double space = track.GetCurrentAutomation().m_MaxValue - track.GetCurrentAutomation().m_MinValue;

						double x = (key.m_Time - Doc().m_HorzPos) / Doc().m_Zoom;
						double y = height + track.m_TrackHeight - Doc().m_VertPos - (key.m_Value * (track.m_TrackHeight / space) - ((track.m_TrackHeight / space) * track.GetCurrentAutomation().m_MinValue));

						bool selected = IsKeySelected(iKey, track.GetCurrentAutomation());
						if (selected && m_DragData.m_Mode == DragOperation::MOVE_KEY)
							x += m_DragClipOffset / Doc().m_Zoom;

						if (prevKey)
						{
							graphics.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
							graphics.DrawLine(&pen, (INT)prevX, prevY, x, y);

							bool keySelected = IsKeySelected(iKey - 1, track.GetCurrentAutomation());

							// Draw previous key
							RECT rKey = { prevX - 4, prevY - 4, prevX + 4, prevY + 4 };
							RECT rKeyCropped;
							intersect = IntersectRect(&rKeyCropped, &rKey, &rTrackCropped);
							FillRect(hDC, &rKeyCropped, keySelected ? bKeyBodySel : bKeyBody);
						}
						else
						{
							// First line
							graphics.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
							graphics.DrawLine(&pen, (INT)-10, y, x, y);
						}

						prevKey = &key;
						prevX = x;
						prevY = y;
					}

					// Draw last line
					graphics.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
					graphics.DrawLine(&pen, prevX, prevY, (INT)client->right, prevY);

					bool keySelected = IsKeySelected((int)track.GetCurrentAutomation().m_Keyframes.size() - 1, track.GetCurrentAutomation());
					RECT rKey = { prevX - 4, prevY - 4, prevX + 4, prevY + 4 };
					RECT rKeyCropped;
					intersect = IntersectRect(&rKeyCropped, &rKey, &rTrackCropped);
					FillRect(hDC, &rKeyCropped, keySelected ? bKeyBodySel : bKeyBody);
				}
			}
		}


		SelectObject(hDC, bClip); DeleteObject(bClip);
		SelectObject(hDC, bClipSel); DeleteObject(bClipSel);

		height += track.m_TrackHeight;
	}


	if (m_Selection)
		FrameRect(hDC, &m_SelectionRect, bClipEdgeSel);


	// Cleanup
	SelectObject(hDC, hFont); DeleteObject(hFont);
	SelectObject(hDC, bKeyBody); DeleteObject(bKeyBody);
	SelectObject(hDC, bKeyBodySel); DeleteObject(bKeyBodySel);
	SelectObject(hDC, bClipEdge); DeleteObject(bClipEdge);
	SelectObject(hDC, bClipEdgeSel); DeleteObject(bClipEdgeSel);
	SelectObject(hDC, bSnapPoint); DeleteObject(bSnapPoint);
}

void TrackEditor::Paint(HWND hWnd)
{
	RECT rClient;
	GetClientRect(m_hWnd, &rClient);

	PAINTSTRUCT ps;
	BeginPaint(hWnd, &ps);
	HDC hDC = ps.hdc;
	HDC hDCNonCrop = GetDC(hWnd);

	// Select backbuffer
	hbmOldBitmap = (HBITMAP)SelectObject(hdcmem, hbmBackBuffer);

	if (m_DragData.m_Mode != DragOperation::NO_OP)
		BitBlt(hDCNonCrop, 0, 0, rClient.right, rClient.bottom, hdcmem, 0, 0, SRCCOPY);

	// Paint
	PaintBackground(hdcmem, &rClient, &ps.rcPaint, ps.fErase);
	PaintGrid(hdcmem, &rClient, &ps.rcPaint, ps.fErase);
	PaintClips(hdcmem, &rClient, &ps.rcPaint, ps.fErase);

	BitBlt(hDC, 0, 0, rClient.right, rClient.bottom, hdcmem, 0, 0, SRCCOPY);
	

	HBRUSH bPlayThumb = CreateSolidBrush(RGB(220, 100, 100));
	HBRUSH bSnapPoint = CreateSolidBrush(RGB(220, 220, 220));

	double x = std::round((m_PlayThumbPos - Doc().m_HorzPos) / Doc().m_Zoom);
	RECT rLine = { x, 0, x + 1, rClient.bottom };
	FillRect(hDCNonCrop, &rLine, bPlayThumb);

	if (m_CurrentSnapPoint != -1)
	{
		double x = std::round((m_CurrentSnapPoint - Doc().m_HorzPos) / Doc().m_Zoom);
		RECT rClip = { x, 0, x + 1, rClient.bottom };
		FillRect(hDCNonCrop, &rClip, bSnapPoint);
	}

	SelectObject(hDCNonCrop, bSnapPoint); DeleteObject(bSnapPoint);
	SelectObject(hDCNonCrop, bPlayThumb); DeleteObject(bPlayThumb);

	DeleteDC(hDCNonCrop);
	EndPaint(hWnd, &ps);
}


void TrackEditor::OnMouseDown(short mX, short mY, bool CtrlDown, bool ShiftDown, bool DblClick)
{
	RECT rClient;
	GetClientRect(m_hWnd, &rClient);

	HitTestResult hittest = DocumentHitTest(mX, mY, Doc());
	if (hittest.bound == HitTestBounds::OUT_OF_CLIP || hittest.bound == HitTestBounds::OUT_OF_TRACK)
	{
		if (!CtrlDown)
			ClearAllSelection();

		if (hittest.bound == HitTestBounds::OUT_OF_CLIP and Doc().m_Tracks[hittest.iTrack].m_TrackDisplay == TrackDisplayType::AUTOMATION and ShiftDown)
		{
			Track& track = Doc().m_Tracks[hittest.iTrack];

			double space = track.m_TrackHeight / (track.GetCurrentAutomation().m_MaxValue - track.GetCurrentAutomation().m_MinValue);
			double time = mX * Doc().m_Zoom + Doc().m_HorzPos;
			double value = ((double)track.m_TrackHeight - ((double)mY - (double)GetTrackYPos(hittest.iTrack, Doc()) + Doc().m_VertPos)) / space + track.GetCurrentAutomation().m_MinValue;

			track.GetCurrentAutomation().m_Keyframes.push_back({ time, value });

			std::sort(track.GetCurrentAutomation().m_Keyframes.begin(), track.GetCurrentAutomation().m_Keyframes.end(), [](const auto& lhs, const auto& rhs)
				{
					return (lhs.m_Time) < (rhs.m_Time);
				});
		}
		else
		{
			m_Selection = true;
			m_SelectionPoint.x = mX;
			m_SelectionPoint.y = mY;

			m_SelectionRect.left = m_SelectionPoint.x;
			m_SelectionRect.top = m_SelectionPoint.y;
			m_SelectionRect.right = m_SelectionPoint.x;
			m_SelectionRect.bottom = m_SelectionPoint.y;

		}

		InvalidateRect(m_hWnd, NULL, FALSE);
		return;
	}

	Track& track = Doc().m_Tracks[hittest.iTrack];

	// Check if selClip is already selected, so we don't have the same selClip in the selection list twice
	bool alreadySelected = false;
	if (hittest.bound == HitTestBounds::KEY_BODY)
		alreadySelected = IsKeySelected(hittest.iClip, track.GetCurrentAutomation());
	else
		alreadySelected = IsClipSelected(hittest.iTrack, hittest.iClip);

	switch (hittest.bound)
	{
	case HitTestBounds::KEY_BODY:
	{
		if (!CtrlDown && !alreadySelected)
			ClearAllSelection();

		if (!alreadySelected)
			track.GetCurrentAutomation().m_SelKeys.push_back(hittest.iClip);

		m_DragData.m_iTrack = hittest.iTrack;
		m_DragData.m_iClip = hittest.iClip;
		m_DragData.m_Mode = DragOperation::MOVE_KEY;

		// StartRec tooltip display
		m_ToolTip.TrackMouse();
		m_ToolTip.ShowHideToolTip(TT_SHOW);

		m_mLastPosX = mX;
		m_mLastPosY = mY;
		break;
	}
	case HitTestBounds::CLIP_FRONT:

		// If CTRL key is not down and is not already selected, clear any other selected clips
		if (!CtrlDown && !alreadySelected)
			ClearAllSelection();

		// If not selected already, add it to the selection list
		if (!alreadySelected)
			track.m_SelClips.push_back(hittest.iClip);

		m_DragData.m_iTrack = hittest.iTrack;
		m_DragData.m_iClip = hittest.iClip;
		m_DragData.m_Mode = DragOperation::RESIZE_FRONT;

		m_mLastPosX = mX;
		m_mLastPosY = mY;

		CalculateSnapPoints(rClient);

		break;

	case HitTestBounds::CLIP_BACK:

		// If CTRL key is not down and is not already selected, clear any other selected clips
		if (!CtrlDown && !alreadySelected)
			ClearAllSelection();

		// If not selected already, add it to the selection list
		if (!alreadySelected)
			track.m_SelClips.push_back(hittest.iClip);

		m_DragData.m_iTrack = hittest.iTrack;
		m_DragData.m_iClip = hittest.iClip;
		m_DragData.m_Mode = DragOperation::RESIZE_BACK;

		m_mLastPosX = mX;
		m_mLastPosY = mY;

		CalculateSnapPoints(rClient);

		break;

	case HitTestBounds::CLIP_BODY:

		// If CTRL key is not down and is not already selected, clear any other selected clips
		if (!CtrlDown && !alreadySelected)
			ClearAllSelection();

		// If not selected already, add it to the selection list
		if (!alreadySelected)
			track.m_SelClips.push_back(hittest.iClip);

		m_DragData.m_iTrack = hittest.iTrack;
		m_DragData.m_iClip = hittest.iClip;
		m_DragData.m_Mode = DragOperation::MOVE;

		m_mLastPosX = mX;
		m_mLastPosY = mY;

		CalculateSnapPoints(rClient);
		break;

	}

	InvalidateRect(m_hWnd, NULL, FALSE);
}

void TrackEditor::OnMouseUp(short mX, short mY)
{
	// Finalize move operations
	if (m_DragData.m_Mode == DragOperation::MOVE)
	{
		for (Track& track : Doc().m_Tracks)
		{
			for (unsigned item : track.m_SelClips)
			{
				track.m_Clips[item].m_StartPos += (double)(m_DragClipOffset);
				track.m_Clips[item].m_AudioStartPos += (double)(m_DragClipOffset);
			}
		}
	}

	if (m_DragData.m_Mode == DragOperation::RESIZE_FRONT)
	{
		Doc().m_Tracks[m_DragData.m_iTrack].m_Clips[m_DragData.m_iClip].m_StartPos += m_DragClipOffset;
		Doc().m_Tracks[m_DragData.m_iTrack].m_Clips[m_DragData.m_iClip].m_Length -= m_DragClipOffset;
	}
	if (m_DragData.m_Mode == DragOperation::RESIZE_BACK)
	{
		Doc().m_Tracks[m_DragData.m_iTrack].m_Clips[m_DragData.m_iClip].m_Length += m_DragClipOffset;
	}

	if (m_DragData.m_Mode == DragOperation::MOVE_KEY)
	{
		Track& track = Doc().m_Tracks[m_DragData.m_iTrack];
		for (unsigned selKey : track.GetCurrentAutomation().m_SelKeys)
		{
			AutomationKeyframe& key = track.GetCurrentAutomation().m_Keyframes[selKey];
			key.m_Time += m_DragClipOffset;
		}

		std::sort(track.GetCurrentAutomation().m_Keyframes.begin(), track.GetCurrentAutomation().m_Keyframes.end(), [](const auto& lhs, const auto& rhs)
			{
				return (lhs.m_Time) < (rhs.m_Time);
			});

		m_ToolTip.ShowHideToolTip(TT_HIDE);

	}


	if (m_Selection)
	{
		for (int iTrack = 0; iTrack < Doc().m_Tracks.size(); iTrack++)
		{
			if (Doc().m_Tracks[iTrack].m_TrackDisplay == TrackDisplayType::AUTOMATION)
				continue;

			for (int iClip = 0; iClip < Doc().m_Tracks[iTrack].m_Clips.size(); iClip++)
			{
				if (ClipBodyRectIntersection(m_SelectionRect, iTrack, iClip, Doc()) and !IsClipSelected(iTrack, iClip))
				{
					Doc().m_Tracks[iTrack].m_SelClips.push_back(iClip);
				}
			}
		}
	}

	m_DragData.m_iTrack = -1;
	m_DragData.m_iClip = -1;
	m_DragData.m_Mode = DragOperation::NO_OP;

	m_DragOffset = 0;
	m_DragClipOffset = 0;

	m_CurrentSnapPoint = -1;

	m_Selection = false;

	InvalidateRect(m_hWnd, NULL, FALSE);
}

void TrackEditor::OnMouseMove(short mX, short mY, bool Shift, bool Ctrl)
{
	RECT rClient;
	GetClientRect(m_hWnd, &rClient);

	short mXDiff = mX - m_mLastPosX;
	short mYDiff = mY - m_mLastPosY;

	// The user is moving the document.
	if (m_MouseMove)
	{
		if (!Ctrl)
		{
			Doc().m_HorzPos += -mXDiff * Doc().m_Zoom;
			ScrollWindow(m_hWnd, mXDiff, 0, &rClient, &rClient); // Main track window
			ScrollWindow(m_Timeline, mXDiff, 0, NULL, NULL); // Timeline
		}
		else
		{
			Doc().m_HorzPos += -mXDiff * Doc().m_Zoom;
			Doc().m_VertPos += -mYDiff;
			ScrollWindow(m_hWnd, mXDiff, mYDiff, &rClient, &rClient);
			ScrollWindow(m_Timeline, mXDiff, 0, NULL, NULL);
			ScrollWindow(m_TrackPanel, 0, mYDiff, NULL, NULL);
		}

		OutputDebugString(L"Moving canvas");

		m_MouseMoved = true;
	}
	else
	{
		if (m_DragData.m_Mode == DragOperation::NO_OP)
			SetUICursorByPosition(mX, mY);
	}

	// The user is moving a clip.
	if (m_DragData.m_Mode == DragOperation::MOVE)
	{
		m_DragOffset += mXDiff;
		m_DragClipOffset = m_DragOffset * Doc().m_Zoom;

		if (!Shift)
			SnapClips();

		// Invalidate tracks
		InvalidateSelectedTracks();
	}

	// The user is resizing a clip.
	if (m_DragData.m_Mode == DragOperation::RESIZE_FRONT)
	{
		m_DragOffset += mXDiff;
		m_DragClipOffset = m_DragOffset * Doc().m_Zoom;

		// Get the clip
		Clip& clip = Doc().m_Tracks[m_DragData.m_iTrack].m_Clips[m_DragData.m_iClip];

		// Limit dragging the clip longer than the audio data
		if (m_DragClipOffset < clip.m_AudioStartPos - clip.m_StartPos)
			m_DragClipOffset = clip.m_AudioStartPos - clip.m_StartPos;
		else
		{
			if (!Shift)
				SnapResize();
		}

		InvalidateSelectedTracks();
	}
	else if (m_DragData.m_Mode == DragOperation::RESIZE_BACK)
	{
		m_DragOffset += mXDiff;
		m_DragClipOffset = m_DragOffset * Doc().m_Zoom;

		// Get the clip
		Clip& clip = Doc().m_Tracks[m_DragData.m_iTrack].m_Clips[m_DragData.m_iClip];

		if (!clip.m_Audio) // If audio data is NULL, we dont want to try to access it below
			goto skipAudio;

		// Limit dragging the clip longer than the audio data
		if (m_DragClipOffset > (clip.m_AudioStartPos + clip.m_Audio->m_Data->m_Length) - (clip.m_StartPos + clip.m_Length))
			m_DragClipOffset = (clip.m_AudioStartPos + clip.m_Audio->m_Data->m_Length) - (clip.m_StartPos + clip.m_Length);
		else
		{
			skipAudio:
			if (!Shift)
				SnapResize();
		}

		InvalidateSelectedTracks();
	}

	// The user is moving a keyframe.
	if (m_DragData.m_Mode == DragOperation::MOVE_KEY)
	{
		m_DragOffset += mXDiff;
		m_DragClipOffset = m_DragOffset * Doc().m_Zoom;

		AutomationCurve& curve = Doc().m_Tracks[m_DragData.m_iTrack].GetCurrentAutomation();
		double space = curve.m_MaxValue - curve.m_MinValue;

		for (int key : curve.m_SelKeys)
		{
			AutomationKeyframe& selKey = curve.m_Keyframes[key];
			selKey.m_Value -= (double)mYDiff / (double)(Doc().m_Tracks[m_DragData.m_iTrack].m_TrackHeight / space);
			if (selKey.m_Value > curve.m_MaxValue)
				selKey.m_Value = curve.m_MaxValue;

			if (selKey.m_Value < curve.m_MinValue)
				selKey.m_Value = curve.m_MinValue;

		}

		

		// Set tooltip pos and text
		std::string valueStr = std::format("{:.3}", curve.m_Keyframes[m_DragData.m_iClip].m_Value);
		std::wstring valueWStr(valueStr.begin(), valueStr.end());

		m_ToolTip.SetText(valueWStr);
		m_ToolTip.TrackMouse();

		InvalidateTrack(m_DragData.m_iTrack);
	}

	// The user is making a selection rectangle
	if (m_Selection)
	{
		m_SelectionRect.left = m_SelectionPoint.x;
		m_SelectionRect.top = m_SelectionPoint.y;
		m_SelectionRect.right = m_SelectionPoint.x;
		m_SelectionRect.bottom = m_SelectionPoint.y;

		if (mX < m_SelectionPoint.x)
			m_SelectionRect.left = mX;
		else
			m_SelectionRect.right = mX;

		if (mY < m_SelectionPoint.y)
			m_SelectionRect.top = mY;
		else
			m_SelectionRect.bottom = mY;

		InvalidateRect(m_hWnd, NULL, FALSE);
	}

	m_mLastPosX = mX;
	m_mLastPosY = mY;
}

bool TrackEditor::OnCommand(UINT cmd)
{
	switch (cmd)
	{
	case ID_EDIT_DELETE:
	{
		for (Track& track : Doc().m_Tracks)
		{
			// Sort the selction array largest first, so that the index array holds up during deletion.
			std::sort(track.m_SelClips.begin(), track.m_SelClips.end(), std::greater<unsigned>());

			for (unsigned clip : track.m_SelClips)
			{
				// If this is a note clip, delete
				//if (track.m_Clips[clip].m_Notes)
				{
					//delete track.m_Clips[clip].m_Notes;

					// If note clip is open in editor, delete ref. TODO: Reference system?
					if (PaneCollection::m_Pane_NoteEditor->m_NoteEditor->m_CurrentNoteClip = &track.m_Clips[clip].m_Notes)
						PaneCollection::m_Pane_NoteEditor->m_NoteEditor->m_CurrentNoteClip = nullptr;
				}
				track.m_Clips.erase(track.m_Clips.begin() + clip);
			}

			track.m_SelClips.clear();

			// Delete any selected keyframes
			if (track.m_CurrentAutomation != -1)
			{
				std::sort(track.GetCurrentAutomation().m_SelKeys.begin(), track.GetCurrentAutomation().m_SelKeys.end(), std::greater<unsigned>());

				for (int selKey : track.GetCurrentAutomation().m_SelKeys)
					track.GetCurrentAutomation().m_Keyframes.erase(track.GetCurrentAutomation().m_Keyframes.begin() + selKey);

				track.GetCurrentAutomation().m_SelKeys.clear();
			}
		}

		InvalidateRect(m_hWnd, NULL, FALSE);
		return true;
	}
	default:
		return false;
	}

}


bool TrackEditor::IsClipSelected(int track, int clip)
{
	for (int selItem : Doc().m_Tracks[track].m_SelClips)
	{
		if (selItem == clip)
			return true;
	}

	return false;
}

void TrackEditor::InvalidateSelectedTracks()
{
	RECT rClient;
	GetClientRect(m_hWnd, &rClient);

	int height = 0;
	for (Track& track : Doc().m_Tracks)
	{
		RECT rect = { 0, height - Doc().m_VertPos, rClient.right, height + track.m_TrackHeight - Doc().m_VertPos };
		if (track.m_SelClips.size() > 0)
			InvalidateRect(m_hWnd, &rect, FALSE);

		height += track.m_TrackHeight;
	}
}


void TrackEditor::CalculateSnapPoints(RECT screenBounds)
{
	m_SnapPoints.clear();

	// Snap point at Play Thumb
	m_SnapPoints.push_back(m_PlayThumbPos);

	// Clip egde points
	for (int iTrack = 0; iTrack < Doc().m_Tracks.size(); iTrack++)
	{
		Track& track = Doc().m_Tracks[iTrack];

		for (int iClip = 0; iClip < track.m_Clips.size(); iClip++)
		{
			Clip& clip = track.m_Clips[iClip];

			bool exists1 = false;
			bool exists2 = false;

			for (double prevSnapPoint : m_SnapPoints)
			{
				if (clip.m_StartPos == prevSnapPoint)
					exists1 = true;

				if (clip.m_StartPos + clip.m_Length == prevSnapPoint)
					exists2 = true;
			}

			double x = (clip.m_StartPos - Doc().m_HorzPos) / Doc().m_Zoom;
			double x2 = (clip.m_StartPos + clip.m_Length - Doc().m_HorzPos) / Doc().m_Zoom;

			if (!exists1 && x > screenBounds.left && x < screenBounds.right)
				m_SnapPoints.push_back(clip.m_StartPos);

			if (!exists2 && x2 > screenBounds.left && x2 < screenBounds.right)
				m_SnapPoints.push_back(clip.m_StartPos + clip.m_Length);
		}
	}

	// Time and beat snap points
	switch (Doc().m_TimeDisplay)
	{
	case TimeDisplay::DECIMAL:

		for (int i = 0; i < Doc().m_TimeLength; i++)
		{
			double x = (i - Doc().m_HorzPos) / Doc().m_Zoom;
			if (x > screenBounds.left && x < screenBounds.right)
				m_SnapPoints.push_back((double)i);
		}
		break;

	case TimeDisplay::BEATS_AND_BARS:

		int nBeats = Doc().m_BPM * (Doc().m_TimeLength / 60);
		for (int i = 0; i < nBeats; i++)
		{
			double x = ((i / (Doc().m_BPM / 60)) - Doc().m_HorzPos) / Doc().m_Zoom;
			if (x > screenBounds.left && x < screenBounds.right)
				m_SnapPoints.push_back((double)i / (Doc().m_BPM / 60));
		}

		break;
	}

	//OutputDebugStringA(std::to_string(m_SnapPoints.size()).c_str());
}

void TrackEditor::SnapClips()
{
	RECT rClient;
	GetClientRect(m_hWnd, &rClient);

	m_CurrentSnapPoint = -1;

	double snapLimit = 5.f * Doc().m_Zoom;

	for (int iTrack = 0; iTrack < Doc().m_Tracks.size(); iTrack++)
	{
		Track& track = Doc().m_Tracks[iTrack];
		for (int selClip : track.m_SelClips)
		{
			Clip& clip = track.m_Clips[selClip];
			for (double snapPoint : m_SnapPoints)
			{
				// Get the distance from this clips front to other clips back points
				if (abs(snapPoint - (clip.m_StartPos + (double)m_DragOffset * Doc().m_Zoom)) < snapLimit)
				{
					m_DragClipOffset = snapPoint - clip.m_StartPos;
					m_CurrentSnapPoint = snapPoint;

					break;
				}

				// Get the distance from this clips back to other clips front points
				if (abs(snapPoint - (clip.m_StartPos + clip.m_Length + (double)m_DragOffset * Doc().m_Zoom)) < snapLimit)
				{
					m_DragClipOffset = snapPoint - (clip.m_StartPos + clip.m_Length);
					m_CurrentSnapPoint = snapPoint;

					break;
				}
			}
		}
	}

}

void TrackEditor::SnapResize()
{
	RECT rClient;
	GetClientRect(m_hWnd, &rClient);

	m_CurrentSnapPoint = -1;

	double snapLimit = 5.f * Doc().m_Zoom;

	// Check for nearby snap points
	for (double snapPoint : m_SnapPoints)
	{
		Clip& clip = Doc().m_Tracks[m_DragData.m_iTrack].m_Clips[m_DragData.m_iClip];

		if (m_DragData.m_Mode == DragOperation::RESIZE_FRONT)
		{
			if (abs(snapPoint - (clip.m_StartPos + (double)m_DragOffset * Doc().m_Zoom)) < snapLimit)
			{
				m_DragClipOffset = snapPoint - clip.m_StartPos;
				m_CurrentSnapPoint = snapPoint;

				break;
			}
		}
		if (m_DragData.m_Mode == DragOperation::RESIZE_BACK)
		{
			if (abs(snapPoint - (clip.m_StartPos + clip.m_Length + (double)m_DragOffset * Doc().m_Zoom)) < snapLimit)
			{
				m_DragClipOffset = snapPoint - (clip.m_StartPos + clip.m_Length);
				m_CurrentSnapPoint = snapPoint;

				break;
			}
		}

	}
}


void TrackEditor::RenderAudio()
{
	// Copy audio data from clips to master playback data

	m_PlaybackData.m_nSamples = Doc().m_TimeLength * 48000;
	m_PlaybackData.m_nChannels = 2;

	m_PlaybackData.m_Data.clear();
	m_PlaybackData.m_Data.resize(Doc().m_TimeLength * 48000 * 2);

	if (m_Metronome)
	{
		for (int i = 0; i < (int)Doc().m_BPM * (Doc().m_TimeLength / 60); i++)
		{
			double hPos = i / (Doc().m_BPM / 60.f);

			int startpos = hPos * 48000.0;
			if (i % Doc().m_TimeSignatureNom == 0)
			{
				for (unsigned j = 0; j < m_MetronomeUp->m_nSamples; j++)
				{
					m_PlaybackData.AddSample(startpos + (int)j, 0, m_MetronomeUp->m_Data[0][j]);
					m_PlaybackData.AddSample(startpos + (int)j, 1, m_MetronomeUp->m_Data[0][j]);
				}
			}
			else
			{
				for (unsigned j = 0; j < m_MetronomeDown->m_nSamples; j++)
				{
					m_PlaybackData.AddSample(startpos + (int)j, 0, m_MetronomeDown->m_Data[0][j]);
					m_PlaybackData.AddSample(startpos + (int)j, 1, m_MetronomeDown->m_Data[0][j]);
				}
			}
		}
	}

	bool bIsOneTrackSolo = false;
	for (Track& track : Doc().m_Tracks)
	{
		if (track.m_Solo)
		{
			bIsOneTrackSolo = true;
			break;
		}
	}

	for (Track& track : Doc().m_Tracks)
	{
		if (bIsOneTrackSolo and !track.m_Solo)
			continue;

		if (track.m_Mute)
			continue;
		
		for (Clip& clip : track.m_Clips)
		{
			if (clip.m_Audio)
			{
				int startpos = clip.m_AudioStartPos * 48000.0;
				for (unsigned i = 0; i < clip.m_Audio->m_Data->m_nSamples; i++)
				{
					if (startpos + (int)i > (int)(clip.m_StartPos * 48000.0) and startpos + (int)i < (int)((clip.m_StartPos + clip.m_Length) * 48000.0))
					{
						double time = (double)(startpos + (int)i) / 48000.0;
						double volume = track.m_Automation[0].ValueAtTime(time);
						double panning = track.m_Automation[1].ValueAtTime(time);

						double left = panning / 2 + 0.5;
						double right = panning / -2 + 0.5;

						m_PlaybackData.AddSample(startpos + (int)i, 0, clip.m_Audio->m_Data->m_Data[0][i] * left * volume);
						m_PlaybackData.AddSample(startpos + (int)i, 1, clip.m_Audio->m_Data->m_Data[0][i] * right * volume);
					}
				}
			}
		}
	}

}


inline Document& TrackEditor::Doc()
{
	return m_Document;
}


LRESULT CALLBACK TrackEditor::WndProc(HWND hWnd, UINT msg, WPARAM wp, LPARAM lp)
{
	// Get the class that the window handle sits on
	TrackEditor* control = (TrackEditor*)GetWindowLongPtr(hWnd, GWLP_USERDATA);

	switch (msg)
	{
	case WM_CREATE:
	{
		SetTimer(hWnd, SECOND_TIMER, SECOND_TIMER, NULL);
		CREATESTRUCT* CrtStrPtr = (CREATESTRUCT*)lp;
		TrackEditor* control = (TrackEditor*)(CrtStrPtr->lpCreateParams);
		SetWindowLongPtr(hWnd, GWLP_USERDATA, (LONG_PTR)control);
		control->m_hWnd = hWnd;

		control->m_ToolTip.CreateToolTip(hWnd);

		return 0;
	}
	case WM_DESTROY:
	{
		RevokeDragDrop(hWnd);
		return 0;
	}
	case WM_COMMAND:
	{
		if (!control->OnCommand(LOWORD(wp)))
			SendMessage(GetParent(hWnd), msg, wp, lp);

		return FALSE;
	}
	case WM_ERASEBKGND:
		return 1;

	case WM_PAINT:
	{
		control->Paint(hWnd);
		return 0;
	}
	case WM_PRINTCLIENT:
	{
		/*RECT rc;
		GetClientRect(hWnd, &rc);
		control->Paint((HDC)wp, &rc, TRUE);*/
		return 0;
	}
	case WM_VSCROLL:
	case WM_HSCROLL:
	{
		return 0;
	}
	case WM_SIZE:
	{
		HDC hDC = GetDC(hWnd);

		SelectObject(hDC, control->hbmOldBitmap); DeleteObject(control->hbmOldBitmap);
		SelectObject(hDC, control->hbmBackBuffer); DeleteObject(control->hbmBackBuffer);

		control->hbmBackBuffer = CreateCompatibleBitmap(hDC, LOWORD(lp), HIWORD(lp));
		DeleteDC(hDC);

		//OnSize(control, hWnd, LOWORD(lp), HIWORD(lp));
		return 0;
	}
	case WM_LBUTTONDOWN:
	{
		SetFocus(hWnd);
		SetCapture(hWnd);

		// Get mouse click position
		short mX, mY;
		mX = GET_X_LPARAM(lp);
		mY = GET_Y_LPARAM(lp);

		control->OnMouseDown(mX, mY, (wp & MK_CONTROL), (wp & MK_SHIFT), false);

		return 0;
	}
	case WM_LBUTTONUP:
	{
		short mX, mY;
		mX = GET_X_LPARAM(lp);
		mY = GET_Y_LPARAM(lp);

		ReleaseCapture();
		control->OnMouseUp(mX, mY);

		return 0;
	}
	case WM_LBUTTONDBLCLK:
	{
		short mX, mY;
		mX = GET_X_LPARAM(lp);
		mY = GET_Y_LPARAM(lp);

		HitTestResult hittest = DocumentHitTest(mX, mY, control->Doc());
		if (hittest.iTrack != -1 and hittest.iClip != -1)
		{
			Track& track = control->Doc().m_Tracks[hittest.iTrack];

			if (track.m_CurrentAutomation != -1)
				return 0;

			// Show Note Editor if dbl click on note clip
			if (track.m_Clips[hittest.iClip].m_Type == ClipType::CLIP_MIDI)
			{
				PaneCollection::m_Pane_NoteEditor->m_NoteEditor->m_CurrentNoteClip = &track.m_Clips[hittest.iClip].m_Notes;
				ShowWindow(PaneCollection::m_Pane_NoteEditor->m_hWnd, SW_SHOWNORMAL);
				InvalidateRect(PaneCollection::m_Pane_NoteEditor->m_NoteEditor->m_hWnd, NULL, TRUE);
			}
		}
		//control->OnMouseDown(mX, mY, (wp & MK_CONTROL), (wp & MK_SHIFT), true);

		return 0;
	}
	case WM_RBUTTONDOWN:
	{
		short mX, mY;
		mX = GET_X_LPARAM(lp);
		mY = GET_Y_LPARAM(lp);

		SetCapture(hWnd);
		control->SetUICursor(UICursor::CURSOR_MOVE);
		control->m_MouseMove = true;

		control->m_mLastPosX = mX;
		control->m_mLastPosY = mY;
		return 0;
	}
	case WM_RBUTTONUP:
	{
		short mX, mY;
		mX = GET_X_LPARAM(lp);
		mY = GET_Y_LPARAM(lp);

		POINT p;
		GetCursorPos(&p);

		if (!control->m_MouseMoved)
		{
			HMENU hPopupMenu = CreatePopupMenu();
			InsertMenu(hPopupMenu, 0, MF_BYPOSITION | MF_STRING, CMD_TRACKUP, L"New Note Clip");
			InsertMenu(hPopupMenu, 2, MF_BYPOSITION | MF_SEPARATOR, NULL, NULL);
			InsertMenu(hPopupMenu, 3, MF_BYPOSITION | MF_STRING, CMD_DELETETRACK, L"Delete");
			InsertMenu(hPopupMenu, 4, MF_BYPOSITION | MF_SEPARATOR, NULL, NULL);
			InsertMenu(hPopupMenu, 5, MF_BYPOSITION | MF_STRING, CMD_TRACKPROPS, L"Clip Properties");

			SetForegroundWindow(hWnd);
			TrackPopupMenu(hPopupMenu, TPM_TOPALIGN | TPM_LEFTALIGN, p.x, p.y, 0, hWnd, NULL);
			DestroyMenu(hPopupMenu);
		}
		
		ReleaseCapture();
		control->SetUICursor(UICursor::CURSOR_ARROW);
		control->m_MouseMove = false;
		control->m_MouseMoved = false;

		InvalidateRect(hWnd, NULL, FALSE);
		return 0;
	}
	case WM_MOUSEMOVE:
	{
		// Get mouse click position
		short mX, mY;
		mX = GET_X_LPARAM(lp);
		mY = GET_Y_LPARAM(lp);

		control->OnMouseMove(mX, mY, (wp & MK_SHIFT), (wp & MK_CONTROL));

		return 0;
	}
	case WM_CAPTURECHANGED:
	{
		short mX, mY;
		mX = GET_X_LPARAM(lp);
		mY = GET_Y_LPARAM(lp);

		control->OnMouseUp(mX, mY);

		control->SetUICursor(UICursor::CURSOR_ARROW);
		control->m_MouseMove = false;
		InvalidateRect(hWnd, NULL, FALSE);
		return 0;
	}
	case WM_MOUSEWHEEL:
	{
		RECT rClient;
		GetClientRect(hWnd, &rClient);

		double wheel = (SHORT)-HIWORD(wp);

		if (wp & MK_CONTROL)
		{
			POINT p;
			GetCursorPos(&p);
			ScreenToClient(hWnd, &p);

			double selPos = p.x * control->Doc().m_Zoom + control->Doc().m_HorzPos;
			control->Doc().m_Zoom /= (1.f - double(wheel / 1500));

			// Limit zoom
			if (control->Doc().m_Zoom < 0.001f)
				control->Doc().m_Zoom = 0.001f;

			if (control->Doc().m_Zoom > 2.f)
				control->Doc().m_Zoom = 2.f;

			double sidePos = selPos - p.x * control->Doc().m_Zoom;
			control->Doc().m_HorzPos = sidePos;

			InvalidateRect(hWnd, NULL, FALSE);
			InvalidateRect(control->m_Timeline, NULL, FALSE);

		}
		else
		{
			RECT rClient;
			GetClientRect(hWnd, &rClient);

			//control->StopRec();

			double x = std::round((control->m_PlayThumbPos - control->Doc().m_HorzPos) / control->Doc().m_Zoom);

			control->m_PlayThumbPos -= wheel * control->Doc().m_Zoom * 0.1;
			if (control->m_PlayThumbPos < 0)
				control->m_PlayThumbPos = 0;

			if (control->m_Recording)
				control->StopRec();

			if (control->m_AudioContext->m_bPlaying)
				control->m_AudioContext->m_SamplePos = control->m_PlayThumbPos * 48000;


			RECT rThumb = { x-40, 0, x+40, rClient.bottom };
			InvalidateRect(hWnd, &rThumb, FALSE);
			InvalidateRect(control->m_Timeline, &rThumb, FALSE);

			control->m_TimeEditRef->SetTime(control->m_PlayThumbPos, control->m_Recording);

			//std::wstring str = std::to_wstring(control->Doc().m_Tracks[0].GetCurrentAutomation().ValueAtTime(control->m_PlayThumbPos));

			//OutputDebugString(str.c_str());
			//OutputDebugString(L"\n");

		}

		return 0;
	}
	case WM_KEYDOWN:
	{
		if ((HIWORD(lp) & KF_REPEAT) == 0) // Disable key repeat
		{
			if (wp == VK_SPACE)
			{
				if (control->m_Playing)
					control->StopRec();
				else
				{
					//control->RenderAudio();
					control->Play();
				}

				InvalidateRect(hWnd, NULL, FALSE);
			}
		}
		return 0;
	}
	case WM_KILLFOCUS:
	{
		PostMessageW(GetParent(hWnd), WM_KILLFOCUS, NULL, NULL);
		//InvalidateRect(hWnd, NULL, TRUE);
		return 0;
	}
	case WM_SETFOCUS:
	{
		PostMessageW(GetParent(hWnd), WM_SETFOCUS, NULL, NULL);
		//InvalidateRect(hWnd, NULL, TRUE);
		return 0;
	}
	case WM_TIMER:
		if (wp == SECOND_TIMER && control->m_Playing)
		{
			control->m_PlayThumbPos = control->m_AudioContext->m_SamplePos / 48000.0;

			RECT rClient;
			GetClientRect(hWnd, &rClient);

			double x = std::round((control->m_PlayThumbPos - control->Doc().m_HorzPos) / control->Doc().m_Zoom);
			RECT rThumb = { x-40, 0, x+40, rClient.bottom };
			InvalidateRect(hWnd, &rThumb, FALSE);

			control->m_TimeEditRef->SetTime(control->m_PlayThumbPos, control->m_Recording);

			if (control->m_Recording)
			{
				for (Clip* clip : control->m_RecordingClips)
				{
					double length = control->m_PlayThumbPos - clip->m_StartPos;
					clip->m_Length = length;

					switch (clip->m_Type)
					{
					case ClipType::CLIP_AUDIO:

						GenerateMIP2Back(clip->m_Audio->m_MIP, clip->m_Audio->m_Data, 512);
						break;

					case ClipType::CLIP_MIDI:


						break;
					case ClipType::CLIP_NONE:


						break;
					}
				}
			}
		}
	}

	return DefWindowProc(hWnd, msg, wp, lp);

}

