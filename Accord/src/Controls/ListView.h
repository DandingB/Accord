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

#include "ScrollBar.h"
#include "Controls/DragAndDrop.h"

#define LIST_CLASS  _T("ListControl")

#define HEADER_HEIGHT   27
#define ITEM_HEIGHT		25

// Cell colors.
#define HEADER_TEXT_COLOR       RGB(255,255,255)
#define HEADER_BACK_COLOR       RGB(60,60,60)
#define NORMAL_TEXT_COLOR       RGB(255,255,255)
#define NORMAL_BACK_COLOR_A     RGB(40,40,40)
#define NORMAL_BACK_COLOR_B     RGB(35,35,35)

struct Column
{
	std::wstring text;
	unsigned int size = 0;
};

struct Item
{
	std::vector<std::wstring> subitems;
};

class ListView
{
public:
	static BOOL	m_bIsRegistered;
	HWND		m_hWnd;
	ScrollBar*	m_Scrollbar;

	UINT	nPage = 0;

	int selectedItem = 0;
	int nScrollPos = 0;

	std::vector<Column> m_Columns;
	std::vector<Item> m_Items;

	std::function<void()> m_ItemDragCallback;

public:
	ListView(HWND parent, std::wstring text, UINT x, UINT y, UINT width, UINT height, ScrollBar* scrollctrl);
	~ListView();

	void SetPosition(UINT x, UINT y, UINT width, UINT height);
	void AddItem(Item item);
	void Clear();

protected:
	static BOOL RegisterWndClass();
	static LRESULT CALLBACK WndProc(HWND hWnd, UINT msg, WPARAM wp, LPARAM lp);

	static void Paint(ListView* listview, HDC hDC, RECT* prcDirty, BOOL bErase);

	static void OnSize(ListView* listview, HWND hWnd, UINT uWidth, UINT uHeight);
	static void OnScroll(ListView* listview, HWND hWnd, int nPos, bool isVertical);

};