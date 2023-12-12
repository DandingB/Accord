#pragma once
#include <Windows.h>
#include "pluginterfaces/gui/iplugview.h"
#include "pluginterfaces/gui/iplugviewcontentscalesupport.h"

#include "public.sdk/source/vst/hosting/plugprovider.h"
#include "public.sdk/source/vst/hosting/hostclasses.h"
#include "public.sdk/source/vst/hosting/processdata.h"
#include "public.sdk/source/vst/hosting/parameterchanges.h"
#include "public.sdk/source/vst/hosting/eventlist.h"
#include "pluginterfaces/base/ibstream.h"
#include "base/source/fstreamer.h"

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


struct StateStreamer : public Steinberg::IBStream
{
public:
	std::vector<byte> m_Bytes;
	size_t m_Cursor = 0;

	// Initialize with state data
	StateStreamer(int cursor, FILE* state)
	{
		m_Cursor = cursor;
		size_t length;
		fread(&length, sizeof(size_t), 1, state);
		
		m_Bytes.resize(length);
		fread(m_Bytes.data(), 1, length, state);
	}

	StateStreamer(int cursor)
	{
		m_Cursor = cursor;
	}

	void WriteState(FILE* file)
	{
		size_t length = m_Bytes.size();
		fwrite(&length, sizeof(size_t), 1, file);
		fwrite(m_Bytes.data(), 1, length, file);
	}

	Steinberg::tresult PLUGIN_API read(void* buffer, Steinberg::int32 numBytes, Steinberg::int32* numBytesRead = nullptr) override
	{
		if (m_Cursor + numBytes > m_Bytes.size())
		{
			size_t newNumBytes = m_Bytes.size() - m_Cursor;

			if (newNumBytes > 0)
			{
				memcpy(buffer, &m_Bytes[m_Cursor], newNumBytes);
				m_Cursor += newNumBytes;
			}

			if (numBytesRead)
				*numBytesRead = newNumBytes;
		}
		else
		{
			if (numBytes > 0)
			{
				memcpy(buffer, &m_Bytes[m_Cursor], numBytes);
				m_Cursor += numBytes;
			}

			if (numBytesRead)
				*numBytesRead = numBytes;
		}

		std::wstring test = L"read called! Bytes: " + std::to_wstring(numBytes) + L", Offeset now: " + std::to_wstring(m_Cursor) + L"\n";
		OutputDebugString(test.c_str());
		return Steinberg::kResultOk;
	}

	Steinberg::tresult PLUGIN_API write(void* buffer, Steinberg::int32 numBytes, Steinberg::int32* numBytesWritten = nullptr) override
	{
		m_Bytes.resize(m_Bytes.size() + numBytes);
		memcpy(&m_Bytes[m_Cursor], buffer, numBytes);
		m_Cursor += numBytes;

		if (numBytesWritten)
			*numBytesWritten = numBytes;

		std::wstring test = L"write called! Bytes: " + std::to_wstring(numBytes) + L", Offeset now: " + std::to_wstring(m_Cursor) + L"\n";
		OutputDebugString(test.c_str());
		return Steinberg::kResultOk;
	}

	Steinberg::tresult PLUGIN_API seek(Steinberg::int64 pos, Steinberg::int32 mode, Steinberg::int64* result = nullptr) override
	{
		OutputDebugString(L"Seek called!\n");

		switch (mode)
		{
		case kIBSeekSet:
			m_Cursor = pos;
			break;
		case kIBSeekCur:
			m_Cursor += pos;
			break;
		case kIBSeekEnd:
			pos = m_Bytes.size() + pos;
		}

		if (result)
			*result = m_Cursor;

		return Steinberg::kResultOk;
	}

	Steinberg::tresult PLUGIN_API tell(Steinberg::int64* pos) override
	{
		OutputDebugString(L"Tell called!\n");

		*pos = m_Cursor;

		return Steinberg::kResultOk;
	}

	Steinberg::tresult PLUGIN_API queryInterface(const Steinberg::TUID _iid, void** obj) override { return Steinberg::kResultFalse;  };

	Steinberg::uint32 PLUGIN_API addRef() override { return 1; }
	Steinberg::uint32 PLUGIN_API release() override { return 1; }

};


class Plugin_VST3
{
public:
	// Plugin context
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
