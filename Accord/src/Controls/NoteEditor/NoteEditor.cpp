#include "NoteEditor.h"

extern void InvalidateTrackEditor();

BOOL NoteEditor::m_bIsRegistered = NoteEditor::RegisterWndClass();

BOOL NoteEditor::RegisterWndClass()
{
	WNDCLASS wc = { 0 };

	wc.style = CS_GLOBALCLASS | CS_DBLCLKS;
	wc.lpfnWndProc = WndProc;
	wc.hCursor = NULL;
	wc.lpszClassName = NOTEEDIT_CLASS;

	return RegisterClass(&wc);
}

NoteEditor::NoteEditor(HWND parent, std::wstring text, UINT x, UINT y, UINT width, UINT height)
{
	m_hWnd = CreateWindowEx(NULL, NOTEEDIT_CLASS, text.c_str(), WS_VISIBLE | WS_CHILD | WS_TABSTOP, x, y, width, height, parent, NULL, NULL, this);

	hdcmem = CreateCompatibleDC(GetDC(m_hWnd));
	hbmBackBuffer = CreateCompatibleBitmap(GetDC(m_hWnd), width, height);
	hbmOldBitmap = NULL;

	m_Arrow = (HBITMAP)LoadImageA(GetModuleHandle(NULL), "resources//EffectArrow.bmp", IMAGE_BITMAP, 0, 0, LR_LOADFROMFILE);

	hCursorArrow = LoadCursorW(NULL, IDC_ARROW);
	hCursorMove = LoadCursorFromFileW(L"resources//grab.cur");
	hCursorHand = LoadCursorW(NULL, IDC_HAND);
	hCursorSideway = LoadCursorW(NULL, IDC_SIZEWE);
}

NoteEditor::~NoteEditor()
{
	DeleteObject(m_Arrow);

	HDC hDC = GetDC(m_hWnd);
	SelectObject(hDC, hbmOldBitmap); DeleteObject(hbmOldBitmap);
	SelectObject(hDC, hbmBackBuffer); DeleteObject(hbmBackBuffer);
	DeleteDC(hdcmem);
	DeleteDC(hDC);

	UnregisterClass(NOTEEDIT_CLASS, GetModuleHandle(NULL));
}

void NoteEditor::SetUICursor(UICursor cursor)
{
	switch (cursor)
	{
	case UICursor::CURSOR_ARROW:
		SetCursor(hCursorArrow);
		break;
	case UICursor::CURSOR_MOVE:
		SetCursor(hCursorMove);
		break;
	case UICursor::CURSOR_HAND:
		SetCursor(hCursorHand);
		break;
	case UICursor::CURSOR_SIDEWAY:
		SetCursor(hCursorSideway);
		break;
	default:
		SetCursor(hCursorArrow);
		break;
	}
}

void NoteEditor::SetUICursorByPosition(short mX, short mY)
{
	UICursor cursorPrompt = UICursor::CURSOR_ARROW;

	if (m_CurrentNoteClip)
	{
		for (int i = 0; i < m_CurrentNoteClip->m_Notes.size(); i++)
		{
			Note& note = m_CurrentNoteClip->m_Notes[i];

			double x1 = (note.m_StartPos - m_HorzPos) / m_Zoom;
			double x2 = (note.m_StartPos + note.m_Length - m_HorzPos) / m_Zoom;

			double y1 = (double)-note.m_Pitch * 15 - m_VertPos;
			double y2 = y1 + 15;

			// Note front resize
			if (mX > x1 and mX < x1 + 5 and mY > y1 and mY < y2)
			{
				cursorPrompt = UICursor::CURSOR_SIDEWAY;
				continue;
			}

			// Note back resize
			if (mX > x2 - 5 and mX < x2 and mY > y1 and mY < y2)
			{
				cursorPrompt = UICursor::CURSOR_SIDEWAY;
				continue;
			}

			// Note body
			if (mX > x1 and mX < x2 and mY > y1 and mY < y2)
			{
				cursorPrompt = UICursor::CURSOR_HAND;
			}
		}
	}
	
	SetUICursor(cursorPrompt);
}

bool NoteEditor::IsNoteSelected(int note)
{
	bool noteSel = false;
	for (int selItem : m_SelNotes)
	{
		if (selItem == note)
			noteSel = true;
	}
	return noteSel;
}

void NoteEditor::PaintBackground(HDC hDC, RECT* client, RECT* prcDirty, BOOL bErase)
{
	HBRUSH hBG = CreateSolidBrush(RGB(28, 28, 28));
	HBRUSH hBG1 = CreateSolidBrush(RGB(35, 35, 35));
	HBRUSH hBG2 = CreateSolidBrush(RGB(30, 30, 30));

	FillRect(hDC, prcDirty, hBG);

	bool intersect = true;

	for (int iTrack = 0; iTrack < 200; iTrack++)
	{
		double hei = (double)-iTrack * 15 - m_VertPos;

		RECT rBG = { 0, hei, client->right, hei + 15 };
		RECT rBGCropped; // Crop the line to dirtyRect for better performance
		intersect = IntersectRect(&rBGCropped, &rBG, prcDirty);

		if (intersect)
			FillRect(hDC, &rBGCropped, ((iTrack & 1) == 0) ? hBG1 : hBG2);
	}

	SelectObject(hDC, hBG1); DeleteObject(hBG1);
	SelectObject(hDC, hBG2); DeleteObject(hBG2);
	SelectObject(hDC, hBG); DeleteObject(hBG);

}

void NoteEditor::PaintGrid(HDC hDC, RECT* client, RECT* prcDirty, BOOL bErase)
{
	bool intersect = true;

	HBRUSH bLine = CreateSolidBrush(RGB(60, 60, 60));
	HBRUSH bLineSel = CreateSolidBrush(RGB(100, 100, 100));

	switch (GetDoc().m_TimeDisplay)
	{
	case TimeDisplay::DECIMAL:

		// Draw time display in decimal
		for (int i = 0; i < GetDoc().m_TimeLength; i++)
		{
			double hPos = std::round(i * (1 / m_Zoom) - (m_HorzPos / m_Zoom));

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



		if (m_Zoom < 0.01)
		{
			// Draw time display in beats and bars
			for (int i = 0; i < (int)GetDoc().m_BPM * (GetDoc().m_TimeLength / 60 * 4); i++)
			{
				int hPos = std::round((i / (GetDoc().m_BPM / 60.f * 4)) * (1 / m_Zoom) - (m_HorzPos / m_Zoom));

				RECT text = { hPos - 10, 2, hPos + 11, 20 };
				RECT textCropped; // Crop the line to dirtyRect for better performance
				intersect = IntersectRect(&textCropped, &text, prcDirty);

				RECT line = { hPos, 0, hPos + 1, client->bottom };
				RECT lineCropped;
				intersect = IntersectRect(&lineCropped, &line, prcDirty);

				lineCropped.left = line.left; lineCropped.right = line.right;

				if (intersect)
					FillRect(hDC, &lineCropped, (i % (GetDoc().m_TimeSignatureNom * 4) == 0) ? bLineSel : bLine);
			}
		}
		else if (m_Zoom > 0.01 and m_Zoom < 0.04)
		{

			// Draw time display in beats and bars
			for (int i = 0; i < (int)GetDoc().m_BPM * (GetDoc().m_TimeLength / 60); i++)
			{
				int hPos = std::round((i / (GetDoc().m_BPM / 60.f)) * (1 / m_Zoom) - (m_HorzPos / m_Zoom));

				RECT text = { hPos - 10, 2, hPos + 11, 20 };
				RECT textCropped; // Crop the line to dirtyRect for better performance
				intersect = IntersectRect(&textCropped, &text, prcDirty);

				RECT line = { hPos, 0, hPos + 1, client->bottom };
				RECT lineCropped;
				intersect = IntersectRect(&lineCropped, &line, prcDirty);

				lineCropped.left = line.left; lineCropped.right = line.right;

				if (intersect)
					FillRect(hDC, &lineCropped, (i % GetDoc().m_TimeSignatureNom == 0) ? bLineSel : bLine);

			}

		}
		else
		{
			// Draw time display in beats and bars
			for (int i = 0; i < (int)GetDoc().m_BPM * (GetDoc().m_TimeLength / 60); i++)
			{
				int hPos = std::round((i / (GetDoc().m_BPM / 60.f)) * (1 / m_Zoom) - (m_HorzPos / m_Zoom));

				RECT text = { hPos - 10, 2, hPos + 11, 20 };
				RECT textCropped; // Crop the line to dirtyRect for better performance
				intersect = IntersectRect(&textCropped, &text, prcDirty);

				if (i % GetDoc().m_TimeSignatureNom == 0)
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


		//// Draw time display in beats and bars
		//for (int i = 0; i < (int)GetDoc().m_BPM * (GetDoc().m_TimeLength / 60); i++)
		//{
		//	int hPos = std::round((i / (GetDoc().m_BPM / 60.f)) * (1 / m_Zoom) - (m_HorzPos / m_Zoom));

		//	RECT text = { hPos - 10, 2, hPos + 11, 20 };
		//	RECT textCropped; // Crop the line to dirtyRect for better performance
		//	intersect = IntersectRect(&textCropped, &text, prcDirty);

		//	if (m_Zoom < 0.04)
		//	{
		//		RECT line = { hPos, 0, hPos + 1, client->bottom };
		//		RECT lineCropped;
		//		intersect = IntersectRect(&lineCropped, &line, prcDirty);

		//		lineCropped.left = line.left; lineCropped.right = line.right;

		//		if (intersect)
		//			FillRect(hDC, &lineCropped, (i % GetDoc().m_TimeSignatureNom == 0) ? bLineSel : bLine);
		//	}
		//	else
		//	{
		//		if (i % GetDoc().m_TimeSignatureNom == 0)
		//		{
		//			RECT line = { hPos, 0, hPos + 1, client->bottom };
		//			RECT lineCropped;
		//			intersect = IntersectRect(&lineCropped, &line, prcDirty);

		//			lineCropped.left = line.left; lineCropped.right = line.right;

		//			if (intersect)
		//				FillRect(hDC, &lineCropped, bLineSel);
		//		}
		//	}
		//}

		break;
	}



	SelectObject(hDC, bLine); DeleteObject(bLine);
	SelectObject(hDC, bLineSel); DeleteObject(bLineSel);
}

void NoteEditor::PaintNotes(HDC hDC, RECT dirty)
{
	RECT rClient;
	GetClientRect(m_hWnd, &rClient);

	HBRUSH hBG = CreateSolidBrush(RGB(30, 30, 30));
	HBRUSH hNote = CreateSolidBrush(RGB(80, 80, 80));
	HBRUSH hNoteSel = CreateSolidBrush(RGB(80, 130, 180));

	HFONT hFont = CreateFontW(14, 0, 0, 0, FW_DONTCARE, FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_OUTLINE_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, VARIABLE_PITCH, TEXT("Segoe UI"));
	SetBkMode(hDC, TRANSPARENT);
	SetTextColor(hDC, RGB(200, 200, 200));
	SelectObject(hDC, hFont);

	//FillRect(hDC, &dirty, hBG);

	//int selTrack = GetDoc().m_SelTrack;
	//if (selTrack >= 0 and selTrack < GetDoc().m_Tracks.size())
	//{
	//	int spacing = 32;
	//	int horzPos = spacing;
	//	for (int i = 0; i < GetDoc().m_Tracks[selTrack].m_Effects.size(); i++)
	//	{
	//		Effect* effect = GetDoc().m_Tracks[selTrack].m_Effects[i];
	//		RECT rEffect = { horzPos, (rClient.bottom / 2) - (100 / 2), horzPos + 100, (rClient.bottom / 2) + (100 / 2) };
	//		RECT rText = { rEffect.left + 5, rEffect.top, rEffect.right - 5, rEffect.top + 20 };

	//		FillRect(hDC, &rEffect, i == m_SelEffect ? hEffectSel : hEffect);
	//		DrawTextW(hDC, effect->m_Name.c_str(), -1, &rText, DT_VCENTER | DT_SINGLELINE);



	//		BITMAP bitmap;
	//		HDC memdc = CreateCompatibleDC(hDC);
	//		GetObject(m_Arrow, sizeof(bitmap), &bitmap);

	//		SelectObject(memdc, m_Arrow);
	//		TransparentBlt(hDC, horzPos + 100, (rClient.bottom / 2) - (bitmap.bmHeight / 2), bitmap.bmWidth, bitmap.bmHeight, memdc, 0, 0, bitmap.bmWidth, bitmap.bmHeight, RGB(0, 0, 0));
	//		DeleteDC(memdc);

	//		horzPos += 100 + spacing;
	//	}
	//}
	//else
	//{
	//	RECT rText = { rClient.left, rClient.top, rClient.right, rClient.bottom };
	//	DrawTextW(hDC, L"Select a track.", -1, &rText, DT_VCENTER | DT_CENTER | DT_SINGLELINE);
	//}

	if (m_CurrentNoteClip)
	{
		for (int i = 0; i < m_CurrentNoteClip->m_Notes.size(); i++)
		{
			Note& note = m_CurrentNoteClip->m_Notes[i];
			bool noteSel = IsNoteSelected(i);

			double startX = (note.m_StartPos - m_HorzPos) / m_Zoom;
			double endX = (note.m_StartPos + note.m_Length - m_HorzPos) / m_Zoom;

			double posY = (double)-note.m_Pitch * 15 - m_VertPos;

			if (noteSel)
			{
				if (m_DragData.m_Mode == NoteDragOperation::MOVE)
				{
					startX += m_DragClipOffset / m_Zoom;
					endX += m_DragClipOffset / m_Zoom;

					double posYAdd = (double)m_DragClipOffsetVert * 15;
					posY += posYAdd;
				}				
				else if (m_DragData.m_Mode == NoteDragOperation::RESIZE_FRONT)
					startX += m_DragClipOffset / m_Zoom;
				else if (m_DragData.m_Mode == NoteDragOperation::RESIZE_BACK)
					endX += m_DragClipOffset / m_Zoom;
			}

			startX = std::round(startX);
			endX = std::round(endX);


			RECT rNote = { startX, posY, endX, posY + 15 };
			FillRect(hDC, &rNote, noteSel ? hNoteSel : hNote);
		}
	}


	SelectObject(hDC, hFont); DeleteObject(hFont);
	SelectObject(hDC, hNoteSel); DeleteObject(hNoteSel);
	SelectObject(hDC, hNote); DeleteObject(hNote);
	SelectObject(hDC, hBG); DeleteObject(hBG);

}

void NoteEditor::Paint(HWND hWnd)
{
	RECT rClient;
	GetClientRect(m_hWnd, &rClient);

	PAINTSTRUCT ps;
	BeginPaint(hWnd, &ps);
	HDC hDC = ps.hdc;
	// Select backbuffer
	hbmOldBitmap = (HBITMAP)SelectObject(hdcmem, hbmBackBuffer);

	PaintBackground(hdcmem, &rClient, &ps.rcPaint, ps.fErase);
	PaintGrid(hdcmem, &rClient, &ps.rcPaint, ps.fErase);
	PaintNotes(hdcmem, ps.rcPaint);


	BitBlt(hDC, 0, 0, rClient.right, rClient.bottom, hdcmem, 0, 0, SRCCOPY);
	EndPaint(hWnd, &ps);
}

void NoteEditor::OnMouseDown(short mX, short mY, bool CtrlDown, bool ShiftDown, bool DblClick)
{
	RECT rClient;
	GetClientRect(m_hWnd, &rClient);

	if (m_CurrentNoteClip)
	{
		bool clipHit = false;

		for (int i = 0; i < m_CurrentNoteClip->m_Notes.size(); i++)
		{
			Note& note = m_CurrentNoteClip->m_Notes[i];
			bool alreadySelected = IsNoteSelected(i);

			double x1 = (note.m_StartPos - m_HorzPos) / m_Zoom;
			double x2 = (note.m_StartPos + note.m_Length - m_HorzPos) / m_Zoom;

			double y1 = (double)-note.m_Pitch * 15 - m_VertPos;
			double y2 = y1 + 15;

			// Note front resize
			if (mX > x1 and mX < x1 + 5 and mY > y1 and mY < y2)
			{
				if (!CtrlDown and !alreadySelected)
					m_SelNotes.clear();

				if (!alreadySelected)
					m_SelNotes.push_back(i);

				m_DragData.m_iNote = i;
				m_DragData.m_Mode = NoteDragOperation::RESIZE_FRONT;
				SetUICursor(UICursor::CURSOR_SIDEWAY);
				clipHit = true;

				CalculateSnapPoints(rClient);

				continue;
			}

			// Note back resize
			if (mX > x2 - 5 and mX < x2 and mY > y1 and mY < y2)
			{
				if (!CtrlDown and !alreadySelected)
					m_SelNotes.clear();

				if (!alreadySelected)
					m_SelNotes.push_back(i);

				m_DragData.m_iNote = i;
				m_DragData.m_Mode = NoteDragOperation::RESIZE_BACK;
				SetUICursor(UICursor::CURSOR_SIDEWAY);
				clipHit = true;

				CalculateSnapPoints(rClient);

				continue;
			}

			// Note body
			if (mX > x1 and mX < x2 and mY > y1 and mY < y2)
			{
				if (!CtrlDown and !alreadySelected)
					m_SelNotes.clear();

				if (!alreadySelected)
					m_SelNotes.push_back(i);

				m_DragData.m_iNote = i;
				m_DragData.m_Mode = NoteDragOperation::MOVE;
				SetUICursor(UICursor::CURSOR_MOVE);
				clipHit = true;

				CalculateSnapPoints(rClient);

				continue;
			}
		}

		// Clear selection if no note are clicked on
		if (!clipHit and !CtrlDown)
			m_SelNotes.clear();
	}
}

void NoteEditor::OnMouseUp(short mX, short mY)
{
	// Finalize move operations
	if (m_DragData.m_Mode == NoteDragOperation::MOVE)
	{
		for (unsigned item : m_SelNotes)
		{
			m_CurrentNoteClip->m_Notes[item].m_StartPos += (double)(m_DragClipOffset);
			m_CurrentNoteClip->m_Notes[item].m_Pitch -= m_DragClipOffsetVert;
		}
	}

	if (m_DragData.m_Mode == NoteDragOperation::RESIZE_FRONT)
	{
		for (unsigned item : m_SelNotes)
		{
			m_CurrentNoteClip->m_Notes[item].m_StartPos += (double)(m_DragClipOffset);
			m_CurrentNoteClip->m_Notes[item].m_Length -= (double)(m_DragClipOffset);
		}
	}

	if (m_DragData.m_Mode == NoteDragOperation::RESIZE_BACK)
	{
		for (unsigned item : m_SelNotes)
		{
			m_CurrentNoteClip->m_Notes[item].m_Length += (double)(m_DragClipOffset);
		}
	}


	m_DragData.m_iNote = -1;
	m_DragData.m_Mode = NoteDragOperation::NO_OP;

	m_DragOffset = 0;
	m_DragClipOffset = 0;

	m_DragOffsetVert = 0;
	m_DragClipOffsetVert = 0;

	InvalidateRect(m_hWnd, NULL, TRUE);
	InvalidateTrackEditor();
}

void NoteEditor::OnMouseMove(short mX, short mY, bool Shift, bool Ctrl)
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
			m_HorzPos += -mXDiff * m_Zoom;
			ScrollWindow(m_hWnd, mXDiff, 0, &rClient, &rClient); // Main track window
		}
		else
		{
			m_HorzPos += -mXDiff * m_Zoom;
			m_VertPos += -mYDiff;
			ScrollWindow(m_hWnd, mXDiff, mYDiff, &rClient, &rClient);
		}
	}
	else
	{
		if (m_DragData.m_Mode == NoteDragOperation::NO_OP)
			SetUICursorByPosition(mX, mY);
		else if (m_DragData.m_Mode == NoteDragOperation::MOVE)
			SetUICursor(UICursor::CURSOR_MOVE);
		else if (m_DragData.m_Mode == NoteDragOperation::RESIZE_FRONT or m_DragData.m_Mode == NoteDragOperation::RESIZE_BACK)
			SetUICursor(UICursor::CURSOR_SIDEWAY);
	}

	// The user is moving a clip.
	if (m_DragData.m_Mode == NoteDragOperation::MOVE)
	{
		m_DragOffset += mXDiff;
		m_DragClipOffset = m_DragOffset * m_Zoom;

		// Vertical dragging
		m_DragOffsetVert += mYDiff;
		m_DragClipOffsetVert = m_DragOffsetVert / 15;

		if (!Shift)
			SnapNotes();
	}
	// The user is resizing a clip.
	if (m_DragData.m_Mode == NoteDragOperation::RESIZE_BACK or m_DragData.m_Mode == NoteDragOperation::RESIZE_FRONT)
	{
		m_DragOffset += mXDiff;
		m_DragClipOffset = m_DragOffset * m_Zoom;

		if (!Shift)
			SnapResize();
	}

	// Invalidate tracks
	InvalidateRect(m_hWnd, NULL, TRUE);



	m_mLastPosX = mX;
	m_mLastPosY = mY;
}

void NoteEditor::CalculateSnapPoints(RECT screenBounds)
{
	m_SnapPoints.clear();

	// Snap point at Play Thumb
	//m_SnapPoints.push_back(m_PlayThumbPos);

	// Clip egde points
	//for (int iTrack = 0; iTrack < Doc().m_Tracks.size(); iTrack++)
	//{
	//	Track& track = Doc().m_Tracks[iTrack];

	//	for (int iClip = 0; iClip < track.m_Clips.size(); iClip++)
	//	{
	//		Clip& clip = track.m_Clips[iClip];

	//		bool exists1 = false;
	//		bool exists2 = false;

	//		for (double prevSnapPoint : m_SnapPoints)
	//		{
	//			if (clip.m_StartPos == prevSnapPoint)
	//				exists1 = true;

	//			if (clip.m_StartPos + clip.m_Length == prevSnapPoint)
	//				exists2 = true;
	//		}

	//		double x = (clip.m_StartPos - Doc().m_HorzPos) / Doc().m_Zoom;
	//		double x2 = (clip.m_StartPos + clip.m_Length - Doc().m_HorzPos) / Doc().m_Zoom;

	//		if (!exists1 && x > screenBounds.left && x < screenBounds.right)
	//			m_SnapPoints.push_back(clip.m_StartPos);

	//		if (!exists2 && x2 > screenBounds.left && x2 < screenBounds.right)
	//			m_SnapPoints.push_back(clip.m_StartPos + clip.m_Length);
	//	}
	//}

	// Time and beat snap points
	switch (GetDoc().m_TimeDisplay)
	{
	case TimeDisplay::DECIMAL:

		for (int i = 0; i < GetDoc().m_TimeLength; i++)
		{
			double x = (i - m_HorzPos) / m_Zoom;
			if (x > screenBounds.left && x < screenBounds.right)
				m_SnapPoints.push_back((double)i);
		}
		break;

	case TimeDisplay::BEATS_AND_BARS:

		if (m_Zoom < 0.01)
		{
			int nBeats = GetDoc().m_BPM * (GetDoc().m_TimeLength / 60 * 4);
			for (int i = 0; i < nBeats; i++)
			{
				double x = ((i / (GetDoc().m_BPM / 60 * 4)) - m_HorzPos) / m_Zoom;
				if (x > screenBounds.left && x < screenBounds.right)
					m_SnapPoints.push_back((double)i / (GetDoc().m_BPM / 60 * 4));
			}

		}
		else if (m_Zoom > 0.01 and m_Zoom < 0.04)
		{
			int nBeats = GetDoc().m_BPM * (GetDoc().m_TimeLength / 60);
			for (int i = 0; i < nBeats; i++)
			{
				double x = ((i / (GetDoc().m_BPM / 60)) - m_HorzPos) / m_Zoom;
				if (x > screenBounds.left && x < screenBounds.right)
					m_SnapPoints.push_back((double)i / (GetDoc().m_BPM / 60));
			}

		}
		else
		{
			int nBeats = GetDoc().m_BPM * (GetDoc().m_TimeLength / 60 / GetDoc().m_TimeSignatureNom);
			for (int i = 0; i < nBeats; i++)
			{
				double x = ((i / (GetDoc().m_BPM / 60 / GetDoc().m_TimeSignatureNom)) - m_HorzPos) / m_Zoom;
				if (x > screenBounds.left && x < screenBounds.right)
					m_SnapPoints.push_back((double)i / (GetDoc().m_BPM / 60 / GetDoc().m_TimeSignatureNom));
			}

		}

		break;
	}

	//OutputDebugStringA(std::to_string(m_SnapPoints.size()).c_str());
}

void NoteEditor::SnapNotes()
{
	RECT rClient;
	GetClientRect(m_hWnd, &rClient);

	m_CurrentSnapPoint = -1;

	double snapLimit = 5.f * m_Zoom;

	if (m_CurrentNoteClip)
	{
		for (int selNote : m_SelNotes)
		{
			Note& note = m_CurrentNoteClip->m_Notes[selNote];
			for (double snapPoint : m_SnapPoints)
			{
				// Get the distance from this clips front to other clips back points
				if (abs(snapPoint - (note.m_StartPos + (double)m_DragOffset * m_Zoom)) < snapLimit)
				{
					m_DragClipOffset = snapPoint - note.m_StartPos;
					m_CurrentSnapPoint = snapPoint;

					break;
				}

				// Get the distance from this clips back to other clips front points
				if (abs(snapPoint - (note.m_StartPos + note.m_Length + (double)m_DragOffset * m_Zoom)) < snapLimit)
				{
					m_DragClipOffset = snapPoint - (note.m_StartPos + note.m_Length);
					m_CurrentSnapPoint = snapPoint;

					break;
				}
			}
		}
	}
}

void NoteEditor::SnapResize()
{
	RECT rClient;
	GetClientRect(m_hWnd, &rClient);

	m_CurrentSnapPoint = -1;

	double snapLimit = 5.f * m_Zoom;

	for (int selNote : m_SelNotes)
	{
		Note& note = m_CurrentNoteClip->m_Notes[selNote];

		// Check for nearby snap points
		for (double snapPoint : m_SnapPoints)
		{
			if (m_DragData.m_Mode == NoteDragOperation::RESIZE_FRONT)
			{
				if (abs(snapPoint - (note.m_StartPos + (double)m_DragOffset * m_Zoom)) < snapLimit)
				{
					m_DragClipOffset = snapPoint - note.m_StartPos;
					m_CurrentSnapPoint = snapPoint;

					break;
				}
			}
			if (m_DragData.m_Mode == NoteDragOperation::RESIZE_BACK)
			{
				if (abs(snapPoint - (note.m_StartPos + note.m_Length + (double)m_DragOffset * m_Zoom)) < snapLimit)
				{
					m_DragClipOffset = snapPoint - (note.m_StartPos + note.m_Length);
					m_CurrentSnapPoint = snapPoint;

					break;
				}
			}
		}
	}
}


bool NoteEditor::OnCommand(UINT cmd)
{
	switch (cmd)
	{
	case ID_EDIT_DELETE:
	{
		std::sort(m_SelNotes.begin(), m_SelNotes.end(), std::greater<unsigned>());

		for (unsigned item : m_SelNotes)
		{
			m_CurrentNoteClip->m_Notes.erase(m_CurrentNoteClip->m_Notes.begin() + item);
			m_SelNotes.clear();
		}

		InvalidateRect(m_hWnd, NULL, FALSE);
		return true;
	}
	default:
		return false;
	}

}

LRESULT CALLBACK NoteEditor::WndProc(HWND hWnd, UINT msg, WPARAM wp, LPARAM lp)
{
	// Get the class that the window handle sits on
	NoteEditor* control = (NoteEditor*)GetWindowLongPtr(hWnd, GWLP_USERDATA);

	switch (msg)
	{
	case WM_CREATE:
	{
		CREATESTRUCT* CrtStrPtr = (CREATESTRUCT*)lp;
		NoteEditor* control = (NoteEditor*)(CrtStrPtr->lpCreateParams);
		SetWindowLongPtr(hWnd, GWLP_USERDATA, (LONG_PTR)control);
		control->m_hWnd = hWnd;
		return 0;
	}
	case WM_DESTROY:
	{
		RevokeDragDrop(hWnd);
		return 0;
	}
	case WM_SIZE:
	{
		HDC hDC = GetDC(hWnd);

		SelectObject(hDC, control->hbmOldBitmap); DeleteObject(control->hbmOldBitmap);
		SelectObject(hDC, control->hbmBackBuffer); DeleteObject(control->hbmBackBuffer);

		control->hbmBackBuffer = CreateCompatibleBitmap(hDC, LOWORD(lp), HIWORD(lp));
		DeleteDC(hDC);

		InvalidateRect(hWnd, NULL, FALSE);
		return 0;
	}
	case WM_ERASEBKGND:
		return 1;

	case WM_PAINT:
	{
		control->Paint(hWnd);
		return 0;
	}
	case WM_COMMAND:
	{
		if (!control->OnCommand(LOWORD(wp)))
			SendMessage(GetParent(hWnd), msg, wp, lp);

		return FALSE;
	}
	case WM_LBUTTONDOWN:
	{
		short mX, mY;
		mX = GET_X_LPARAM(lp);
		mY = GET_Y_LPARAM(lp);

		SetFocus(hWnd);

		RECT rClient;
		GetClientRect(hWnd, &rClient);

		control->OnMouseDown(mX, mY, (wp & MK_CONTROL), (wp & MK_SHIFT), false);

		InvalidateRect(hWnd, NULL, FALSE);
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

		SetFocus(hWnd);

		RECT rClient;
		GetClientRect(hWnd, &rClient);

		//double x1 = (note.m_StartPos - m_HorzPos) / m_Zoom;

		double startPos = mX  * control->m_Zoom + control->m_HorzPos;

		int16_t pitch = -((mY + control->m_VertPos) / 15) + 1;

		if (control->m_CurrentNoteClip)
		{
			Note newNote;
			newNote.m_Channel = 0;
			newNote.m_Length = 1;
			newNote.m_StartPos = startPos;
			newNote.m_Velocity = 1;
			newNote.m_Tuning = 0;
			newNote.m_Pitch = pitch;

			control->m_CurrentNoteClip->m_Notes.push_back(newNote);
		}

		InvalidateRect(hWnd, NULL, FALSE);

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

		return 0;
	}
	case WM_RBUTTONUP:
	{
		ReleaseCapture();
		control->SetUICursor(UICursor::CURSOR_ARROW);
		control->m_MouseMove = false;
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

	case WM_MOUSEWHEEL:
	{

		RECT rClient;
		GetClientRect(hWnd, &rClient);

		double wheel = (SHORT)-HIWORD(wp);

		POINT p;
		GetCursorPos(&p);
		ScreenToClient(hWnd, &p);

		double selPos = p.x * control->m_Zoom + control->m_HorzPos;
		control->m_Zoom /= (1.f - double(wheel / 1500));

		// Limit zoom
		if (control->m_Zoom < 0.001f)
			control->m_Zoom = 0.001f;

		if (control->m_Zoom > 2.f)
			control->m_Zoom = 2.f;

		double sidePos = selPos - p.x * control->m_Zoom;
		control->m_HorzPos = sidePos;

		InvalidateRect(hWnd, NULL, FALSE);
		//InvalidateRect(control->m_Timeline, NULL, FALSE);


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

	}

	return DefWindowProc(hWnd, msg, wp, lp);
}
