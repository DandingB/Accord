#pragma once
#include <Windows.h>
#include "pluginterfaces/gui/iplugview.h"
#include "pluginterfaces/gui/iplugviewcontentscalesupport.h"

#include "public.sdk/source/vst/hosting/plugprovider.h"
#include "public.sdk/source/vst/hosting/hostclasses.h"
#include "public.sdk/source/vst/hosting/processdata.h"
#include "public.sdk/source/vst/hosting/parameterchanges.h"
#include "public.sdk/source/vst/utility/optional.h"

#include "public.sdk/source/vst/hosting/eventlist.h"
#include "pluginterfaces/vst/ivstmidicontrollers.h"
#include "pluginterfaces/vst/ivstevents.h"

#include "pluginterfaces/vst/ivstaudioprocessor.h"
#include "pluginterfaces/vst/ivstprocesscontext.h"
#include "pluginterfaces/base/funknown.h"

#define PLUGWND_CLASS TEXT("PluginWndClass")


struct PlugAudioBuffer
{
	float** m_Buffer;
	int m_BlockSize;
	int m_nChannels;

	PlugAudioBuffer(int blocksize, int numChannels);
	~PlugAudioBuffer();
};

class WindowController;

class Window
{
	static BOOL	m_bIsRegistered;

	HWND m_hWnd;								// Window handle
	WindowController* m_WndCtrlRef = nullptr;	// Reference to window controller class

public:
	Window(int width, int height, WindowController* wndcontroller, bool resizeable, HWND parent);
	~Window();

	HWND GetHWND() { return m_hWnd; }
	void Size(int width, int height);

protected:
	static BOOL RegisterWndClass();
	static LRESULT CALLBACK WndProc(HWND hWnd, UINT msg, WPARAM wp, LPARAM lp);

	float getContentScaleFactor() const;
};


class WindowController : public Steinberg::IPlugFrame
{
public:
	Steinberg::IPtr<Steinberg::IPlugView> m_PlugView;		// Plugin view
	Window* m_WndRef = nullptr;								// Reference to window class

public:
	WindowController(const Steinberg::IPtr<Steinberg::IPlugView>& plugView);

	void OnShow(Window* window);
	void OnClose();
	void OnContentScaleFactorChaned(float newScaleFactor);

	Steinberg::tresult PLUGIN_API resizeView(Steinberg::IPlugView* view, Steinberg::ViewRect* newSize) override;
	Steinberg::tresult PLUGIN_API queryInterface(const Steinberg::TUID _iid, void** obj) override;

	Steinberg::uint32 PLUGIN_API addRef() override { return 1000; }
	Steinberg::uint32 PLUGIN_API release() override { return 1000; }

//protected:
	void ClosePlugView();
};


class Plugin_VST3
{
public:
	// Plugin context (Not needed?)
	Steinberg::Vst::HostApplication m_PluginContext;

	// Plugin module
	VST3::Hosting::Module::Ptr m_Module;

	// Plugin provider
	Steinberg::IPtr<Steinberg::Vst::PlugProvider> m_PlugProvider;

	// Processing component
	Steinberg::Vst::IComponent* m_Component;

	// Editor component
	Steinberg::Vst::IEditController* m_EditController;

	// Plugin view
	Steinberg::IPtr<Steinberg::IPlugView> m_PlugView;

	Window* m_Window;
	WindowController* m_WindowController;


	Steinberg::Vst::HostProcessData processData;
	Steinberg::Vst::ProcessContext processContext;
	Steinberg::Vst::ParameterChanges inputParameterChanges;
	Steinberg::Vst::EventList eventList;

public:
	bool m_IsProcessing = false;
	bool m_EditorVisible = false;

public:
	Plugin_VST3();
	~Plugin_VST3();

	bool Initialize(std::string path);
	void Close();

	void ShowEditor(HWND parent);
	void DestroyEditor();

	bool StartProcessing(int samplerate, int blocksize);
	void StopProcessing();
};
