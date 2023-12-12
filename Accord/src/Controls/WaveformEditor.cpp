#include "WaveformEditor.h"

BOOL WaveformEditor::m_bIsRegistered = WaveformEditor::RegisterWndClass();


WaveformEditor::WaveformEditor(HWND parent, std::wstring text, UINT x, UINT y, UINT width, UINT height)
{
	m_hWnd = CreateWindowW(WEditor, text.c_str(), WS_VISIBLE | WS_CHILD | WS_TABSTOP, x, y, width, height, parent, NULL, NULL, this);
	SetWindowLongPtr(m_hWnd, GWLP_USERDATA, (LONG_PTR)this);

	m_BC = new Bitmap(width, height - 30);

	data = nullptr;

	mip_2 = nullptr;
	mip_4 = nullptr;
	mip_8 = nullptr;
	mip_16 = nullptr;
	mip_32 = nullptr;
	mip_64 = nullptr;
	mip_128 = nullptr;
	mip_256 = nullptr;
	mip_512 = nullptr;
}

WaveformEditor::~WaveformEditor()
{
	delete m_BC;

	delete data;

	if (audiocontext)
		delete audiocontext;

	delete mip_2;
	delete mip_4;
	delete mip_8;
	delete mip_16;
	delete mip_32;
	delete mip_64;
	delete mip_128;
	delete mip_256;
	delete mip_512;
}

void WaveformEditor::SetPosition(UINT x, UINT y, UINT width, UINT height)
{
	SetWindowPos(m_hWnd, NULL, x, y, width, height, NULL);
}


BOOL WaveformEditor::RegisterWndClass()
{
	WNDCLASS wc = { 0 };

	wc.style = CS_GLOBALCLASS;
	wc.lpfnWndProc = WndProc;
	wc.hCursor = LoadCursor(NULL, IDC_IBEAM);
	wc.lpszClassName = WEditor;

	return RegisterClass(&wc);
}

void WaveformEditor::PaintThumbline(HDC hDC, RECT* client, RECT* prcDirty, BOOL bErase)
{
	HDC hdcmem;
	HBITMAP hbmBackBuffer;
	HBITMAP hbmOldBitmap;
	HBRUSH hBG = CreateSolidBrush(RGB(30, 30, 30));
	HBRUSH bLine = CreateSolidBrush(RGB(150, 150, 150));


	hdcmem = CreateCompatibleDC(hDC);
	hbmBackBuffer = CreateCompatibleBitmap(hDC, client->right, 30);
	hbmOldBitmap = (HBITMAP)SelectObject(hdcmem, hbmBackBuffer);

	HFONT hFont = CreateFontW(14, 0, 0, 0, FW_DONTCARE, FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_OUTLINE_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, VARIABLE_PITCH, TEXT("Segoe UI"));
	SetBkMode(hdcmem, TRANSPARENT);
	SetTextColor(hdcmem, RGB(150, 150, 150));

	
	FillRect(hdcmem, client, hBG);
	
	if (data)
	{
		for (unsigned i = 0; i <= data->m_nSamples / data->m_SampleRate; i++)
		{
			int hPos = i * (data->m_SampleRate / zoom) - (nHorzPos / zoom);
			SelectObject(hdcmem, hFont);
			RECT text = {	hPos - 8, 2,
							hPos + 10, 20 };
			DrawText(hdcmem, std::to_wstring(i).c_str(), -1, &text, DT_CENTER | DT_VCENTER | DT_SINGLELINE);

			RECT line = {	hPos, 20,
							hPos + 1, 40 };
			FrameRect(hdcmem, &line, bLine);
		}
	}

	// Draw on Screen
	BitBlt(hDC, 0, 0, client->right, 30, hdcmem, 0, 0, SRCCOPY);

	
	// Cleanup
	SelectObject(hdcmem, hFont); DeleteObject(hFont);
	SelectObject(hdcmem, bLine); DeleteObject(bLine);
	SelectObject(hdcmem, hBG); DeleteObject(hBG);
	SelectObject(hdcmem, hbmOldBitmap); DeleteObject(hbmOldBitmap);
	SelectObject(hdcmem, hbmBackBuffer); DeleteObject(hbmBackBuffer);
	DeleteDC(hdcmem);
}

void WaveformEditor::PaintWaveformMIP(unsigned MIP, MIP_AudioData* data, RECT rClient)
{

	//std::vector<std::future<void>> futures;

	float vZoom = 500.f;
	for (unsigned i = 0; i < data->m_Peaks.size() - 1; i++)
	{
		if ((float(i * MIP - nHorzPos) / zoom) < 0 or (float(i * MIP - nHorzPos) / zoom) > rClient.right)
			continue;

		float x = (i * MIP - nHorzPos) / zoom;
		float y = -vZoom * data->m_Peaks[i].highest + m_BC->m_Height / 2;
		float height = (vZoom * data->m_Peaks[i].highest) - (vZoom * data->m_Peaks[i].lowest);

		//futures.push_back(std::async(std::launch::async, draw_vlineF, m_BC, x, y, height, 0xFF0099FF));

		draw_vlineF(m_BC, x, y, height, 0xFF0099FF);
	}
}



void WaveformEditor::Paint(WaveformEditor* control, HDC hDC, RECT* prcDirty, BOOL bErase)
{
	float vZoom = 500.f;
	int drawcalls = 0;

	// Get window dimensions
	RECT rClient;
	GetClientRect(control->m_hWnd, &rClient);

	// Paint thumbline with GDI
	control->PaintThumbline(hDC, &rClient, prcDirty, bErase);

	// clear screen with gray color
	clear_screen(control->m_BC, 0x111111);

	for (int x = 0; x < rClient.right; x++)
	{
		draw_pixel(control->m_BC, x, control->m_BC->m_Height / 2, 0x880000);
	}

	// If no audio data is present, skip
	if (control->data == nullptr)
	{
		SetWindowBitmap(control->m_BC, hDC, 0, 30, rClient.right, rClient.bottom - 30);
		return;
	}

	// Draw audio data in the appropriate MIP size
	if (control->zoom >= 512.f)
		control->PaintWaveformMIP(512.f, control->mip_512, rClient);

	if (control->zoom >= 256.f)
		control->PaintWaveformMIP(256.f, control->mip_256, rClient);

	if (control->zoom >= 128.f and control->zoom < 256.f)
		control->PaintWaveformMIP(128.f, control->mip_128, rClient);

	if (control->zoom >= 64.f and control->zoom < 128.f)
		control->PaintWaveformMIP(64.f, control->mip_64, rClient);

	if (control->zoom >= 32.f and control->zoom < 64.f)
		control->PaintWaveformMIP(32.f, control->mip_32, rClient);

	if (control->zoom >= 16.f and control->zoom < 32.f)
		control->PaintWaveformMIP(16.f, control->mip_16, rClient);

	if (control->zoom >= 8.f and control->zoom < 16.f)
		control->PaintWaveformMIP(8.f, control->mip_8, rClient);

	if (control->zoom >= 4.f and control->zoom < 8.f)
		control->PaintWaveformMIP(4.f, control->mip_4, rClient);


	unsigned start = control->nHorzPos;
	unsigned end = control->nHorzPos + (rClient.right * control->zoom);
	if (end > control->data->m_nSamples)
		end = control->data->m_nSamples;

	
	if (control->zoom < 4.f)
	{
		for (unsigned i = start; i < end - 1; i++)
		{

			float x = (i - control->nHorzPos) / control->zoom;
			float x1 = (i - control->nHorzPos + 1) / control->zoom;

			float y = -vZoom * control->data->m_Data[0][i] + control->m_BC->m_Height / 2;
			float y1 = -vZoom * control->data->m_Data[0][(long long)i + 1] + control->m_BC->m_Height / 2;


			WuDrawLine(control->m_BC, x, y, x1, y1);
			
			drawcalls++;
		}
	}


	 //Draw thumb position line
	if (control->data)
	{
		for (int i = 0; i < control->m_BC->m_Height; i++)
		{
			int pos = (control->pThumb / control->zoom) - (control->nHorzPos / control->zoom);
			draw_pixel(control->m_BC, pos, i, 0x880000);
		}
	}

	//OutputDebugStringA(" Drawcalls: ");
	//OutputDebugStringA(std::to_string(drawcalls).c_str());

	SetWindowBitmap(control->m_BC, hDC, 0, 30, rClient.right, rClient.bottom - 30);
}

void WaveformEditor::OnSize(WaveformEditor* control, HWND hWnd, UINT uWidth, UINT uHeight)
{
	RECT rcBody;
	GetClientRect(hWnd, &rcBody);
	ScrollWindow(hWnd, 0, 0, &rcBody, &rcBody);
	RedrawWindow(hWnd, 0, 0, RDW_INVALIDATE | RDW_NOCHILDREN);
}

#define SECOND_TIMER 10

LRESULT CALLBACK WaveformEditor::WndProc(HWND hWnd, UINT msg, WPARAM wp, LPARAM lp)
{
	// Get the class that the window handle sits on
	WaveformEditor* control = (WaveformEditor*)GetWindowLongPtr(hWnd, GWLP_USERDATA);

	switch (msg)
	{
	case WM_CREATE:
	{
		SetTimer(hWnd, SECOND_TIMER, SECOND_TIMER, NULL);
		CREATESTRUCT* CrtStrPtr = (CREATESTRUCT*)lp;
		WaveformEditor* control = (WaveformEditor*)(CrtStrPtr->lpCreateParams);
		SetWindowLongPtr(hWnd, GWLP_USERDATA, (LONG_PTR)control);
		control->m_hWnd = hWnd;
		return 0;
	}
	case WM_ERASEBKGND:
		return FALSE;

	case WM_PAINT:
	{
		PAINTSTRUCT ps;
		BeginPaint(hWnd, &ps);
		Paint(control, ps.hdc, &ps.rcPaint, ps.fErase);
		EndPaint(hWnd, &ps);
		return 0;
	}
	case WM_PRINTCLIENT:
	{
		RECT rc;
		GetClientRect(hWnd, &rc);
		Paint(control, (HDC)wp, &rc, TRUE);
		return 0;
	}
	case WM_VSCROLL:
	case WM_SIZE:
	{

		RECT rClient;
		GetClientRect(control->m_hWnd, &rClient);

		if (control->m_BC)
			control->m_BC->Resize(rClient.right, rClient.bottom - 30);

		//OnSize(control, hWnd, LOWORD(lp), HIWORD(lp));
		return 0;
	}
	case WM_LBUTTONDOWN:
	{
		SetFocus(hWnd);

		if (control->data)
		{

			control->audiocontext->StopRec();

			RECT rClient;
			GetClientRect(hWnd, &rClient);


			POINT p;
			if (GetCursorPos(&p))
			{
			}
			if (ScreenToClient(hWnd, &p))
			{
			}

			if ((p.x * control->zoom + control->nHorzPos) < 0)
				control->pThumb = 0;
			else if (p.x * control->zoom + control->nHorzPos > control->data->m_nSamples)
				control->pThumb = control->data->m_nSamples;
			else
				control->pThumb = p.x * control->zoom + control->nHorzPos;


			RedrawWindow(hWnd, 0, 0, RDW_INVALIDATE | RDW_NOCHILDREN);

			control->mDrag = true;
		}

		return 0;
	}
	case WM_LBUTTONUP:
	{
		control->mDrag = false;
		return 0;
	}
	case WM_MOUSEMOVE:
	{
		if (control->mDrag)
		{
			RECT rClient;
			GetClientRect(hWnd, &rClient);


			POINT p;
			if (GetCursorPos(&p))
			{
			}
			if (ScreenToClient(hWnd, &p))
			{
			}
			
			if ((p.x * control->zoom + control->nHorzPos) < 0)
				control->pThumb = 0;
			else if (p.x * control->zoom + control->nHorzPos > control->data->m_nSamples)
				control->pThumb = control->data->m_nSamples;
			else
				control->pThumb = p.x * control->zoom + control->nHorzPos;

			RedrawWindow(hWnd, 0, 0, RDW_INVALIDATE | RDW_NOCHILDREN);

			//WriteWaveData(control->data, control->pThumb, 4000);

			control->mLastPosX = p.x;
			control->mLastPosY = p.y;
		}
		return 0;
	}
	case WM_MOUSELEAVE:
	{
		//InvalidateRect(hWnd, NULL, TRUE);
		return 0;
	}
	case WM_MOUSEWHEEL:
	{
		RECT rcBody;
		GetClientRect(hWnd, &rcBody);

		POINT p;
		if (GetCursorPos(&p))
		{
			//cursor position now in p.x and p.y
		}
		if (ScreenToClient(hWnd, &p))
		{
			//p.x and p.y are now relative to hwnd's client area
		}

		if (wp & MK_CONTROL)
		{
			int selPos = p.x * control->zoom + control->nHorzPos;

			control->zoom /= (1.f - float((SHORT)-HIWORD(wp)) / 1000);

			if (control->zoom < 0.1f)
				control->zoom = 0.1f;

			int sidePos = selPos - p.x * control->zoom;
			control->nHorzPos = sidePos;


			//ScrollWindow(hWnd, 0, 0, &rcBody, &rcBody);
			RedrawWindow(hWnd, 0, 0, RDW_INVALIDATE | RDW_NOCHILDREN);

			//OutputDebugStringA(std::to_string(control->m_HorzPos).c_str());
			//OutputDebugStringA("    ");
		}
		else
		{
			control->nHorzPos += ((SHORT)-HIWORD(wp)) * (control->zoom * 0.1);

			//ScrollWindow(hWnd, ((SHORT)-HIWORD(wp))* (control->m_Zoom * 0.1), 0, &rcBody, &rcBody);

			RedrawWindow(hWnd, 0, 0, RDW_INVALIDATE | RDW_NOCHILDREN);
		}


		return 0;
	}
	case WM_KEYDOWN:
	{
		if (wp == VK_SPACE)
		{
			if (control->audiocontext->m_bPlaying)
				control->audiocontext->StopRec();
			else
			{
				control->audiocontext->Play(control->data, control->pThumb);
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
		if (wp == SECOND_TIMER)
		{
			InvalidateRect(hWnd, NULL, FALSE);   // invalidate whole window
			if (control->audiocontext && control->audiocontext->m_bPlaying)
				control->pThumb = control->audiocontext->m_SamplePos;
		}

	}

	return DefWindowProc(hWnd, msg, wp, lp);

}

