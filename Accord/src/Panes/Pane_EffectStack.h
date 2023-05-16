#pragma once
#include "Pane.h"
#include "Controls/DragAndDrop.h"
#include "Controls/EffectStack/EffectStackEditor.h"

class Pane_EffectStack : public PaneBase, public IDropTarget
{
public:
	EffectStackEditor* m_EffectStackEditor;

public:
	Pane_EffectStack(HWND parent, HINSTANCE hInstance, std::wstring text, UINT width, UINT height, int id);
	~Pane_EffectStack();

	void OnCreate(HWND hWnd) override;
	void OnSize(RECT rc) override;

public:
	LONG m_cRef;
	IDropTargetHelper* _pdth;
	IDataObject* _pdtobj;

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