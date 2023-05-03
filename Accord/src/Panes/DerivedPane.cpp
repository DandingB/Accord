#include "DerivedPane.h"

DerivedPane::DerivedPane(HWND parent, HINSTANCE hInstance, std::wstring text, UINT width, UINT height, int id)
{
	m_Scrollbar = nullptr;
	m_ListView = nullptr;

	m_hWnd = CreateWindowExW(NULL, PANE_CLASS, text.c_str(), WS_POPUPWINDOW | WS_CAPTION | WS_THICKFRAME | WS_CLIPCHILDREN, CW_USEDEFAULT, CW_USEDEFAULT, width, height, parent, NULL, hInstance, this);
	m_hMainWnd = parent;
	ID = id;
}

DerivedPane::~DerivedPane()
{
	delete m_Scrollbar;
	delete m_ListView;
}

void DerivedPane::OnCreate(HWND hWnd)
{
	m_Scrollbar = new ScrollBar(hWnd, 0, 0, 10, 10);
	m_ListView = new ListView(hWnd, L"Test", 20, 20, 200, 200, m_Scrollbar, true);

	m_ListView->m_Columns.push_back({ L"Filename", 100 });
	m_ListView->m_Columns.push_back({ L"Samplerate", 150 });
	m_ListView->m_Columns.push_back({ L"Bit depth", 80 });

}

void DerivedPane::OnSize(RECT rc)
{
	InflateRect(&rc, -1, -1);
	SetWindowPos(m_ListView->m_hWnd, NULL, rc.left, rc.top, rc.right - rc.left - 15, rc.bottom - rc.top, NULL);
	SetWindowPos(m_Scrollbar->m_hWnd, NULL, rc.right - 15, rc.top, 15, rc.bottom - rc.top, NULL);

	m_Scrollbar->nPage = m_ListView->nPage;
}

void DerivedPane::UpdateClipList()
{
	m_ListView->Clear();

	for (AudioClip* clip : AudioClipManager::GetClips())
	{
		// Add audio clip to listview
		Item file;
		file.subitems.push_back(clip->m_Name);
		file.subitems.push_back(L"Test");
		file.subitems.push_back(L"Test");
		m_ListView->AddItem(file);
	}

}
