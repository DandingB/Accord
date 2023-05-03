// Contains code that can be used to draw the caption bar of a docked window.

#include <windows.h>
#include "CSTB\Win32Util.h"
#include "res\resource.h"
#include "Helper.h"

#define CLOSE_BTN_WIDTH		20
#define CAPTION_HEIGHT		(int)(23.f * ((float)GetDpiForSystem() / 96.f))

static HBITMAP	g_hCaptionBG = NULL;
static HBITMAP	g_hCloseButton = NULL;
static HBITMAP	g_hCloseButtonHot = NULL;
static HFONT	g_hCaptionFont = NULL;



BOOL LoadResImages( HWND hWnd )
{
	if( g_hCaptionBG )
		return TRUE;

	HINSTANCE hInst = (HINSTANCE)GetWindowLongPtr( hWnd, GWLP_HINSTANCE );
	g_hCaptionBG = LoadBitmap( hInst, MAKEINTRESOURCE( IDB_DH_CAPTION ) );
	g_hCloseButton = LoadBitmap( hInst, MAKEINTRESOURCE( IDB_DH_CLOSE ) );
	g_hCloseButtonHot = LoadBitmap( hInst, MAKEINTRESOURCE( IDB_DH_CLOSE_HOT ) );

	// Create the caption font.
	NONCLIENTMETRICS ncm;
	ncm.cbSize = sizeof(NONCLIENTMETRICS);
	SystemParametersInfo(SPI_GETNONCLIENTMETRICS, sizeof(NONCLIENTMETRICS), &ncm, 0);
	g_hCaptionFont = CreateFontIndirect(&ncm.lfSmCaptionFont);

	return g_hCaptionBG && g_hCloseButton && g_hCloseButtonHot;
}




// Calculate the rectangles in the caption area. This is needed only when the window is docked because
// then we are faking part of the client area to be the window's caption area. When the window is floating,
// it will have a real caption area.
//
VOID CalculateDockedCaptionRects( HWND hWnd, const RECT& rNode,
								 RECT* prCaption,
								 RECT* prText,
								 RECT* prIcon,
								 RECT* prClose )
{
	//SIZE closeButtonSize = {0,0};
	if( !LoadResImages( hWnd ) )
		return;

	RECT rCaption, rClose;

	rCaption = rNode;
	rCaption.bottom = rCaption.top + CAPTION_HEIGHT;

	int frameWidth = GetSystemMetrics( SM_CXFIXEDFRAME );
	int frameHeight = GetSystemMetrics( SM_CYFIXEDFRAME );

	// Close button metrics.
	rClose = rCaption;

	rClose.right = rNode.right - frameWidth + 5;
	rClose.left = rClose.right - CAPTION_HEIGHT;


	if( prCaption ) *prCaption = rCaption;
	if( prClose ) *prClose = rClose;

	// The icon rectangle.
	if( prIcon )
	{
		HICON hIcon = (HICON)SendMessage( hWnd, WM_GETICON, ICON_SMALL, 0 );
		if( hIcon )
			SetRect( prIcon, rCaption.left, rCaption.top, GetSystemMetrics( SM_CXSMICON ), GetSystemMetrics( SM_CYSMICON ) );
		else
			SetRect( prIcon, 0, 0, 0, 0 );
		OffsetRect( prIcon, frameWidth, frameHeight );
	}

	// The caption text rectangle.
	if( prText )
	{
		*prText = rCaption;
		prText->left += 4;
		prText->right -= 20;
		//prText->top += frameHeight;
		//prText->right = rClose.left;
	}

}

BOOL DrawDockedCaption( HWND hWnd, HDC hdc, const RECT& rClient, BOOL bActive, BOOL bCloseHot, const RECT* prcPaint )
{
	RECT rCaption, rText, rClose, rIcon;
	CalculateDockedCaptionRects( hWnd, rClient, &rCaption, &rText, &rIcon, &rClose );

	//DebugPrintf( TEXT("rCaption: %d, %d, %d, %d"), rCaption.left, rCaption.top, rCaption.right, rCaption.bottom );

	if( !LoadResImages( hWnd ) )
		return FALSE;

	// Fill node caption bar.

	if (rCaption.right > prcPaint->right)
		rCaption.right = prcPaint->right;

	if (rCaption.left < prcPaint->left)
		rCaption.left = prcPaint->left;

	if (rCaption.bottom > prcPaint->bottom)
		rCaption.bottom = prcPaint->bottom;

	if (rCaption.top < prcPaint->top)
		rCaption.top = prcPaint->top;

	FillRect( hdc, &rCaption, RGB(45,45,45) );
	//FillRect( hdc, prcPaint, RGB(255,45,45) );

	// Draw border around node.
	RECT border = rClient;
	border.top += CAPTION_HEIGHT;
	HBRUSH brush = CreateSolidBrush(RGB(50, 50, 50));
	FrameRect(hdc, &border, brush);
	DeleteObject(brush);


	// If node is focused, draw a blue color border around the node.
	if (IsWindowFocus(hWnd))
	{
		//RGB(0, 122, 204)
		HBRUSH brush = CreateSolidBrush(RGB(0, 120, 200));
		FrameRect(hdc, &rClient, brush);
		DeleteObject(brush);
	}

	RECT rClosePaint = rClose;
	HPEN pen, oldPen;

	pen = CreatePen(PS_SOLID, 2, bCloseHot ? RGB(100, 30, 30) : RGB(150, 150, 150));
	oldPen = (HPEN)SelectObject(hdc, pen);

	rClosePaint.top += 8;
	rClosePaint.bottom -= 8;
	rClosePaint.right -= 8;
	rClosePaint.left += 8;

	MoveToEx(hdc, rClosePaint.left, rClosePaint.top, NULL);
	LineTo(hdc, rClosePaint.right, rClosePaint.bottom);

	MoveToEx(hdc, rClosePaint.right, rClosePaint.top, NULL);
	LineTo(hdc, rClosePaint.left, rClosePaint.bottom);

	SelectObject(hdc, oldPen);
	DeleteObject(pen);

	// Draw the caption text.
	{
		TCHAR sText[128];
		GetWindowText( hWnd, sText, 128 );

		if( g_hCaptionFont )
		{
			//COLORREF oldTextColor = SetTextColor( hdc, GetSysColor( bActive ? COLOR_CAPTIONTEXT : COLOR_INACTIVECAPTIONTEXT ) );
			COLORREF oldTextColor = SetTextColor( hdc, IsWindowFocus(hWnd) ? RGB(220,220,220) : RGB(150, 150, 150));
			INT oldMode = SetBkMode( hdc, TRANSPARENT );
			HFONT hOldFont = (HFONT)SelectObject( hdc, g_hCaptionFont );

			DrawText( hdc, sText, -1, &rText, DT_SINGLELINE | DT_VCENTER | DT_LEFT | DT_END_ELLIPSIS );

			SelectObject( hdc, hOldFont );
			SetTextColor( hdc, oldTextColor );
			SetBkMode( hdc, oldMode );
		}
	}

	return TRUE;
}
