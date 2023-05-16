#pragma once
#include <Windows.h>
#include <ole2.h>
#include <shlwapi.h>
#include <strsafe.h>
#include <shlobj.h>

#define DROPTYPE_AUDIOCLIP CF_PRIVATEFIRST+2

class AudioClip;

// Drag drop helpers
template <class T> void SafeRelease(T** ppT)
{
    if (*ppT)
    {
        (*ppT)->Release();
        *ppT = nullptr;
    }
}

template <class T> HRESULT SetInterface(T** ppT, IUnknown* punk)
{
    SafeRelease(ppT);
    return punk ? punk->QueryInterface(ppT) : E_NOINTERFACE;
}

void InitializeDragImageFromWindow(HWND hwndDragBegin, HBITMAP hbmp, SHDRAGIMAGE* pdi);
CLIPFORMAT GetClipboardFormat(CLIPFORMAT* pcf, PCWSTR pszForamt);
HRESULT SetBlob(IDataObject* pdtobj, CLIPFORMAT cf, const void* pvBlob, UINT cbBlob);
void SetDropTip(IDataObject* pdtobj, DROPIMAGETYPE type, PCWSTR pszMsg, PCWSTR pszInsert);
void ClearDropTip(IDataObject* pdtobj);
HRESULT CreateItemFromObject(IUnknown* punk, REFIID riid, void** ppv);

STDAPI CDataObject_CreateInstance(REFIID riid, void** ppv, AudioClip* clip);
