#pragma once
#include "Common.h"

#include <Windows.h>
#include <windowsx.h>
#include <tchar.h>
#include <map>
#include <unordered_map>
#include <fstream>
#include <string>
#include <vector>
#include <functional>
#include <algorithm>
#include <utility>


#define ALPHA(rgb) (uint8_t)(rgb >> 24)
#define RED(rgb)   (uint8_t)(rgb >> 16)
#define GREEN(rgb) (uint8_t)(rgb >> 8)
#define BLUE(rgb)  (uint8_t)(rgb)

#define UNMULTIPLY(color, alpha) ((0xFF * color) / alpha)
#define BLEND(back, front, alpha) ((front * alpha) + (back * (255 - alpha))) / 255
#define ARGB(a, r, g, b) (a << 24) | ((r & 0xFF) << 16) | ((g & 0xFF) << 8) | (b & 0xFF)

#define BLENDCOLOR(c1, c2) (0xFF << 24) | ((BLEND(RED(c1), RED(c2), ALPHA(c2)) & 0xFF) << 16) | ((BLEND(GREEN(c1), GREEN(c2), ALPHA(c2)) & 0xFF) << 8) | (BLEND(BLUE(c1), BLUE(c2), ALPHA(c2)) & 0xFF)

class Bitmap;

void draw_pixel(Bitmap* context, int x, int y, uint32_t color);
void draw_pixel_alphaF(Bitmap* context, int x, int y, uint32_t color, float a);
void draw_vlineF(Bitmap* context, int x, float y, float length, uint32_t color);
void clear_screen(Bitmap* context, uint32_t color);
void clear_region(Bitmap* context, uint32_t color, int x, int y, int width, int height );
void WuDrawLine(Bitmap* context, float x0, float y0, float x1, float y1);

void SetWindowBitmap(Bitmap* context, HDC hDC, unsigned destX, unsigned destY, unsigned destWidth, unsigned destHeight);


class Bitmap
{
public:
	void* m_Bitmap;
	//std::vector<uint32_t> m_Bitmap;

	BITMAPINFO bitmap_info;

	int m_Width;
	int m_Height;

public:
	Bitmap(int width, int height);
	~Bitmap();

	void Resize(int width, int height);

};

