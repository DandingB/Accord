#pragma once
#include <Windows.h>
#include "pluginterfaces/gui/iplugview.h"
#include "pluginterfaces/gui/iplugviewcontentscalesupport.h"

#include "public.sdk/source/vst/hosting/plugprovider.h"
#include "public.sdk/source/vst/hosting/hostclasses.h"
#include "public.sdk/source/vst/hosting/processdata.h"
#include "public.sdk/source/vst/hosting/parameterchanges.h"
#include "public.sdk/source/vst/hosting/eventlist.h"

#define PLUGWND_CLASS TEXT("PluginWndClass")


class WindowController;
class Plugin_VST3;

class Window
{
	static BOOL	m_bIsRegistered;

	HWND m_hWnd;								// Window handle
	WindowController* m_WndCtrlRef = nullptr;	// Reference to window controller class
	Plugin_VST3* m_PluginRef = nullptr;

public:
	Window(int width, int height, std::wstring title, WindowController* wndcontroller, Plugin_VST3* plugin, bool resizeable, HWND parent);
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
	void OnResize(int width, int height);
	void OnContentScaleFactorChaned(float newScaleFactor);

	Steinberg::tresult PLUGIN_API resizeView(Steinberg::IPlugView* view, Steinberg::ViewRect* newSize) override;
	Steinberg::tresult PLUGIN_API queryInterface(const Steinberg::TUID _iid, void** obj) override;

	Steinberg::uint32 PLUGIN_API addRef() override { return 1000; }
	Steinberg::uint32 PLUGIN_API release() override { return 1000; }

//protected:
	void ClosePlugView();
};


class ComponentHandler : public Steinberg::Vst::IComponentHandler
{
public:
	Steinberg::tresult PLUGIN_API beginEdit(Steinberg::Vst::ParamID id) override
	{
		SMTG_DBPRT1("beginEdit called (%d)\n", id);
		return Steinberg::kNotImplemented;
	}
	Steinberg::tresult PLUGIN_API performEdit(Steinberg::Vst::ParamID id, Steinberg::Vst::ParamValue valueNormalized) override
	{
		SMTG_DBPRT2("performEdit called (%d, %f)\n", id, valueNormalized);
		return Steinberg::kNotImplemented;
	}
	Steinberg::tresult PLUGIN_API endEdit(Steinberg::Vst::ParamID id) override
	{
		SMTG_DBPRT1("endEdit called (%d)\n", id);
		return Steinberg::kNotImplemented;
	}
	Steinberg::tresult PLUGIN_API restartComponent(Steinberg::int32 flags) override
	{
		SMTG_DBPRT1("restartComponent called (%d)\n", flags);
		return Steinberg::kNotImplemented;
	}

private:
	Steinberg::tresult PLUGIN_API queryInterface(const Steinberg::TUID /*_iid*/, void** /*obj*/) override
	{
		return Steinberg::kNoInterface;
	}
	// we do not care here of the ref-counting. A plug-in call of release should not destroy this
	// class!
	Steinberg::uint32 PLUGIN_API addRef() override { return 1000; }
	Steinberg::uint32 PLUGIN_API release() override { return 1000; }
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
	ComponentHandler componentHandler;

public:
	bool m_IsProcessing = false;
	bool m_EditorVisible = false;

	std::wstring name; 
	std::wstring vendor; 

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
