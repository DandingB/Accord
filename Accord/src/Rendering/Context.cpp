#include "Context.h"

void draw_pixel(Bitmap* context, int x, int y, uint32_t color)
{
	if (x < 0 || x > context->m_Width - 1  || y < 0 || y > context->m_Height - 1)
		return;

	uint32_t* pixel = (uint32_t*)context->m_Bitmap;
	pixel += y * context->m_Width + x;

	//context->m_Bitmap[y * context->m_Width + x] = color;

	*pixel = color;
}

void draw_pixel_alphaF(Bitmap* context, int x, int y, uint32_t color, float a)
{
	if (x < 0 || x > context->m_Width - 1 || y < 0 || y > context->m_Height - 1)
		return;

	uint32_t* pixel = (uint32_t*)context->m_Bitmap;
	pixel += y * context->m_Width + x;

	uint32_t alpha = (uint32_t)round(a * 255.0);
	uint32_t color2 = alpha << 24 | color & 0x00FFFFFF;

	*pixel = BLENDCOLOR(*pixel, color2);

	//context->m_Bitmap[y * context->m_Width + x] = BLENDCOLOR(context->m_Bitmap[y * context->m_Width + x], color2);
}

void draw_vlineF(Bitmap* context, int x, float y, float length, uint32_t color)
{
	for (int pY = y; pY < y + length; pY++)
	{
		draw_pixel(context, x, pY, color);
	}
}


void clear_screen(Bitmap* context, uint32_t color)
{
	uint32_t* pixel = (uint32_t*)context->m_Bitmap;
	memset(pixel, color, (context->m_Width * context->m_Height) * 4);
}

void clear_region(Bitmap* context, uint32_t color, int x, int y, int width, int height)
{
	uint32_t* bitmap = (uint32_t*)context->m_Bitmap;
	uint32_t* pixel;

	for (int pX = x; pX < x + width; pX++)
	{
		for (int pY = y; pY < y + height; pY++)
		{
			if (x < 0 || x > context->m_Width - 1 || y < 0 || y > context->m_Height - 1)
				return;

			pixel = bitmap + pY * context->m_Width + pX;
			*pixel = color;
		}
	}
}



void WuDrawLine(Bitmap* context, float x0, float y0, float x1, float y1)
{
	auto ipart = [](float x) -> int {return int(std::floor(x)); };
	auto round = [](float x) -> float {return std::round(x); };
	auto fpart = [](float x) -> float {return x - std::floor(x); };
	auto rfpart = [=](float x) -> float {return 1 - fpart(x); };

	uint32_t clr = 0xFF0099FF;

	const bool steep = abs(y1 - y0) > abs(x1 - x0);
	if (steep) {
		std::swap(x0, y0);
		std::swap(x1, y1);
	}
	if (x0 > x1) {
		std::swap(x0, x1);
		std::swap(y0, y1);
	}

	const float dx = x1 - x0;
	const float dy = y1 - y0;
	const float gradient = (dx == 0) ? 1 : dy / dx;

	int xpx11;
	float intery;
	{
		const float xend = round(x0);
		const float yend = y0 + gradient * (xend - x0);
		const float xgap = rfpart(x0 + 0.5);
		xpx11 = int(xend);
		const int ypx11 = ipart(yend);
		if (steep) {
			draw_pixel_alphaF(context, ypx11, xpx11, clr, rfpart(yend) * xgap);
			draw_pixel_alphaF(context, ypx11 + 1, xpx11, clr, fpart(yend) * xgap);
		}
		else {
			draw_pixel_alphaF(context, xpx11, ypx11, clr, rfpart(yend) * xgap);
			draw_pixel_alphaF(context, xpx11, ypx11 + 1, clr, fpart(yend) * xgap);
		}
		intery = yend + gradient;
	}

	int xpx12;
	{
		const float xend = round(x1);
		const float yend = y1 + gradient * (xend - x1);
		const float xgap = rfpart(x1 + 0.5);
		xpx12 = int(xend);
		const int ypx12 = ipart(yend);
		if (steep) {
			draw_pixel_alphaF(context, ypx12, xpx12, clr, rfpart(yend) * xgap);
			draw_pixel_alphaF(context, ypx12 + 1, xpx12, clr, fpart(yend) * xgap);
		}
		else {
			draw_pixel_alphaF(context, xpx12, ypx12, clr, rfpart(yend) * xgap);
			draw_pixel_alphaF(context, xpx12, ypx12 + 1, clr, fpart(yend) * xgap);
		}
	}

	if (steep) {
		for (int x = xpx11 + 1; x < xpx12; x++) {
			draw_pixel_alphaF(context, ipart(intery), x, clr, rfpart(intery));
			draw_pixel_alphaF(context, ipart(intery) + 1, x, clr, fpart(intery));
			intery += gradient;
		}
	}
	else {
		for (int x = xpx11 + 1; x < xpx12; x++) {
			draw_pixel_alphaF(context, x, ipart(intery), clr, rfpart(intery));
			draw_pixel_alphaF(context, x, ipart(intery) + 1, clr, fpart(intery));
			intery += gradient;
		}
	}
}

void SetWindowBitmap(Bitmap* context, HDC hDC, unsigned destX, unsigned destY, unsigned destWidth, unsigned destHeight)
{
	StretchDIBits(hDC,
		destX,
		destY,
		destWidth,
		destHeight,
		0,
		0,
		context->m_Width,
		context->m_Height,
		context->m_Bitmap,
		&(context->bitmap_info),
		DIB_RGB_COLORS,
		SRCCOPY
	);
}



Bitmap::Bitmap(int width, int height)
{
	m_Width = width;
	m_Height = height;

	if (m_Width < 0 || m_Width > 5000)
		m_Width = 0;

	if (m_Height < 0 || m_Height > 5000)
		m_Height = 0;

	//m_Bitmap.resize(m_Width * m_Height);

	m_Bitmap = VirtualAlloc(0,
		3000 * 3000 * 4,
		MEM_RESERVE | MEM_COMMIT,
		PAGE_READWRITE
	);

	bitmap_info.bmiHeader.biSize = sizeof(bitmap_info.bmiHeader);
	bitmap_info.bmiHeader.biWidth = width;
	bitmap_info.bmiHeader.biHeight = height;
	bitmap_info.bmiHeader.biPlanes = 1;
	bitmap_info.bmiHeader.biBitCount = 32;
	bitmap_info.bmiHeader.biCompression = BI_RGB;
}

Bitmap::~Bitmap()
{
	VirtualFree(m_Bitmap, 0, MEM_RELEASE);
}

void Bitmap::Resize(int width, int height)
{
	m_Width = width;
	m_Height = height;

	if (m_Width < 0)
		m_Width = 0;

	if (m_Height < 0)
		m_Height = 0;

	bitmap_info.bmiHeader.biWidth = m_Width;
	bitmap_info.bmiHeader.biHeight = m_Height;

	//m_Bitmap.resize(m_Width * m_Height);
}
