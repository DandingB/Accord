#pragma once
#include <ole2.h>
#include <shlwapi.h>
#include <strsafe.h>
#include <shlobj.h>

#include "Pane.h"

#include "Controls/ListView.h"
#include "Controls/ScrollBar.h"

#include "Audio/AudioClipManager.h"

class DerivedPane : public PaneBase, public IDropTarget
{
public:
	ListView*	m_ListView;
	ScrollBar*	m_Scrollbar;

public:
	DerivedPane(HWND parent, HINSTANCE hInstance, std::wstring text, UINT width, UINT height, int id);
	~DerivedPane();

	void OnCreate(HWND hWnd) override;
	void OnSize(RECT rc) override;

	void UpdateClipList();

	std::function<void(std::wstring)> m_FileDropCallback;

public:
	LONG m_cRef;
	IDropTargetHelper* _pdth;

	// IDropTarget methods
	HRESULT STDMETHODCALLTYPE DragEnter(IDataObject* pDataObj, DWORD grfKeyState, POINTL pt, DWORD* pdwEffect);
	HRESULT STDMETHODCALLTYPE DragOver(DWORD grfKeyState, POINTL pt, DWORD* pdwEffect);
	HRESULT STDMETHODCALLTYPE DragLeave();
	HRESULT STDMETHODCALLTYPE Drop(IDataObject* pDataObj, DWORD grfKeyState, POINTL pt, DWORD* pdwEffect);

	// IUnknown methods
	ULONG STDMETHODCALLTYPE AddRef();
	ULONG STDMETHODCALLTYPE Release();
	HRESULT STDMETHODCALLTYPE QueryInterface(REFIID riid, void** ppv);
};