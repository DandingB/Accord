#pragma once
#include "../resource.h"
#include <Windows.h>
#include <windowsx.h>
#include <tchar.h>
#include <string>
#include <memory>

#include "Controls/TrackEditor/Document.h"

// Global
extern HWND g_hMainWnd;
Document& GetDoc();


#define NOTEEDIT_CLASS  _T("NoteEdit")

enum class NoteDragOperation { NO_OP, MOVE, RESIZE_FRONT, RESIZE_BACK };

struct NoteDragData
{
	int m_iNote = -1; // Dragging this Note
	NoteDragOperation m_Mode = NoteDragOperation::NO_OP;
};


class NoteEditor
{
public:
	static BOOL	m_bIsRegistered;
	HWND		m_hWnd;

	NoteClip* m_CurrentNoteClip = nullptr;

	// Note Clip display
	double m_HorzPos = 0.0; // Horizontal position offset in seconds
	double m_VertPos = -1000.0; // Vertial position
	double m_Zoom = 0.05; // Seconds per pixel

	bool m_MouseMove = false; // Canvas move in progress

	// Move operation offsets
	int m_DragOffset = 0; // Mouse offset in pixel space
	double m_DragClipOffset = 0; // Clip offset in seconds, differs from m_DragOffset when snapping

	int m_DragOffsetVert = 0;
	int16_t m_DragClipOffsetVert = 0;

	// Information about a dragging operation
	NoteDragData m_DragData;

	// Available snap points
	std::vector<double> m_SnapPoints; // List of snap points in seconds
	double m_CurrentSnapPoint = -1;	  // Current snap point index

	// Selected notes indicies
	std::vector<unsigned> m_SelNotes;

	// Last mouse position
	unsigned m_mLastPosX = 0;
	unsigned m_mLastPosY = 0;


	// Cursors
	HCURSOR hCursorArrow;
	HCURSOR hCursorHand;
	HCURSOR hCursorMove;
	HCURSOR hCursorSideway;

public:
	NoteEditor(HWND parent, std::wstring text, UINT x, UINT y, UINT width, UINT height);
	~NoteEditor();

protected:
	static BOOL RegisterWndClass();
	static LRESULT CALLBACK WndProc(HWND hWnd, UINT msg, WPARAM wp, LPARAM lp);

	void PaintBackground(HDC hDC, RECT* client, RECT* prcDirty, BOOL bErase);
	void PaintGrid(HDC hDC, RECT* client, RECT* prcDirty, BOOL bErase);
	void PaintNotes(HDC hDC, RECT dirty);
	void Paint(HWND hWnd);

	void SetUICursor(UICursor cursor);
	void SetUICursorByPosition(short mX, short mY);


	bool IsNoteSelected(int note);

	void OnMouseDown(short mX, short mY, bool CtrlDown, bool ShiftDown, bool DblClick);
	void OnMouseUp(short mX, short mY);
	void OnMouseMove(short mX, short mY, bool Shift, bool Ctrl);
	bool OnCommand(UINT cmd);

	void CalculateSnapPoints(RECT screenBounds);
	void SnapNotes();
	void SnapResize();

	HDC hdcmem;
	HBITMAP hbmBackBuffer;
	HBITMAP hbmOldBitmap;

	HBITMAP m_Arrow;
};