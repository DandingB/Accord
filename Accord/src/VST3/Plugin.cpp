#include "Plugin.h"

#include "pluginterfaces/vst/ivstevents.h"
#include "pluginterfaces/vst/ivstmidicontrollers.h"
#include "pluginterfaces/vst/ivstaudioprocessor.h"
#include "pluginterfaces/vst/ivstprocesscontext.h"


#include <dwmapi.h>

BOOL Window::m_bIsRegistered = Window::RegisterWndClass();

BOOL Window::RegisterWndClass()
{
	WNDCLASSEX wcex{};

	wcex.cbSize = sizeof(WNDCLASSEX);

	wcex.style = CS_DBLCLKS;
	wcex.lpfnWndProc = WndProc;
	wcex.cbWndExtra = sizeof(Window*);
	wcex.hInstance = GetModuleHandle(0);
	wcex.hCursor = LoadCursor(wcex.hInstance, IDC_ARROW);
	wcex.hbrBackground = nullptr;
	wcex.lpszClassName = PLUGWND_CLASS;

	if (0 == RegisterClassEx(&wcex))
	{
		OutputDebugString(TEXT("Failed to register the Plugin Editor window class!"));
		return 0;
	}

	return 1;
}

Window::Window(int width, int height, std::wstring title, WindowController* wndcontroller, Plugin_VST3* plugin, bool resizeable, HWND parent)
{
	m_WndCtrlRef = wndcontroller;
	m_PluginRef = plugin;

	DWORD exStyle = WS_EX_APPWINDOW;
	DWORD dwStyle = WS_CAPTION | WS_SYSMENU | WS_CLIPCHILDREN | WS_CLIPSIBLINGS;
	if (resizeable)
		dwStyle |= WS_SIZEBOX | WS_MAXIMIZEBOX;

	RECT rect{ 0, 0, width, height };
	AdjustWindowRectEx(&rect, dwStyle, false, exStyle);

	m_hWnd = CreateWindowEx(exStyle, PLUGWND_CLASS, title.c_str(), dwStyle, CW_USEDEFAULT, CW_USEDEFAULT, rect.right - rect.left, rect.bottom - rect.top, parent, nullptr, GetModuleHandle(0), this);

	// Set title to dark mode
	BOOL value = TRUE;
	DwmSetWindowAttribute(m_hWnd, 20, &value, sizeof(value));

}

Window::~Window()
{

}

void Window::Size(int width, int height)
{
	WINDOWINFO windowInfo{ 0 };
	GetWindowInfo(m_hWnd, &windowInfo);
	RECT clientRect {};
	clientRect.right = width;
	clientRect.bottom = height;
	AdjustWindowRectEx(&clientRect, windowInfo.dwStyle, false, windowInfo.dwExStyle);
	SetWindowPos(m_hWnd, HWND_TOP, 0, 0, clientRect.right - clientRect.left, clientRect.bottom - clientRect.top, SWP_NOMOVE | SWP_NOCOPYBITS | SWP_NOACTIVATE);
}

float Window::getContentScaleFactor() const
{
	//if (auto dpiForWindow = Steinberg::ShcoreLibrary::instance().getDpiForWindow(m_hWnd))
	//{
	//	return static_cast<float> (dpiForWindow->x) / 96.f;
	//}
	//else
	//{
	//	return 1.f;
	//}
	return 1.0;
}

LRESULT CALLBACK Window::WndProc(HWND hWnd, UINT msg, WPARAM wp, LPARAM lp)
{
	// Get the class that the window handler sits on
	Window* wnd = (Window*)GetWindowLongPtr(hWnd, 0);

	switch (msg)
	{
	case WM_CREATE:
	{
		CREATESTRUCT* CrtStrPtr = (CREATESTRUCT*)lp;
		Window* dialog = (Window*)(CrtStrPtr->lpCreateParams);
		SetWindowLongPtr(hWnd, 0, (LONG_PTR)dialog);
		return 0;
	}
	case WM_PAINT:
	{
		PAINTSTRUCT ps;
		BeginPaint(hWnd, &ps);
		//dialog->OnPaint(ps.hdc, &ps.rcPaint, ps.fErase);
		EndPaint(hWnd, &ps);
		return 0;
	}
	case WM_SIZE:
	{
		UINT width = LOWORD(lp);
		UINT height = HIWORD(lp);

		wnd->m_WndCtrlRef->OnResize(width, height);

		return 0;
	}
	case WM_CLOSE:
	{
		wnd->m_PluginRef->DestroyEditor();
		break;
	}
	case WM_DPICHANGED:
	{
		//controller->onContentScaleFactorChanged(*this, getContentScaleFactor());
		break;
	}
	}

	return DefWindowProc(hWnd, msg, wp, lp);
}


///////////////////////
// Window Controller //
///////////////////////
WindowController::WindowController(const Steinberg::IPtr<Steinberg::IPlugView>& plugView) 
	: m_PlugView(plugView)
{
}

void WindowController::OnShow(Window* window)
{
	m_WndRef = window;
	if (!m_PlugView)
		return;

	// Check if windows is supported
	if (m_PlugView->isPlatformTypeSupported("HWND") != Steinberg::kResultTrue)
	{
		OutputDebugString(L"PlugView does not support Windows HWND platform type.");
		return;
	}

	// Set this class, for callback to the IPlugFrame::resizeView
	m_PlugView->setFrame(this);

	// Attach the plugin view to the window handle
	if (m_PlugView->attached(m_WndRef->GetHWND(), "HWND") != Steinberg::kResultTrue)
	{
		OutputDebugString(L"Attaching PlugView failed.");
		return;
	}

	ShowWindow(m_WndRef->GetHWND(), SW_SHOW);
}

void WindowController::OnResize(int width, int height)
{
	if (m_PlugView)
	{
		Steinberg::ViewRect r{};
		r.right = width;
		r.bottom = height;
		Steinberg::ViewRect r2{};
		if (m_PlugView->getSize(&r2) == Steinberg::kResultTrue)
			m_PlugView->onSize(&r);
	}
}

void WindowController::ClosePlugView()
{
	if (m_PlugView)
	{
		m_PlugView->setFrame(nullptr);
		if (m_PlugView->removed() != Steinberg::kResultTrue)
		{
			OutputDebugString(L"Removing PlugView failed");
		}
		m_PlugView = nullptr;
	}
}

void WindowController::OnContentScaleFactorChaned(float newScaleFactor)
{
	Steinberg::FUnknownPtr<Steinberg::IPlugViewContentScaleSupport> css(m_PlugView);
	if (css)
	{
		css->setContentScaleFactor(newScaleFactor);
	}
}

Steinberg::tresult PLUGIN_API WindowController::resizeView(Steinberg::IPlugView* view, Steinberg::ViewRect* newSize)
{
	//OutputDebugString(L"Resizing");

	if (newSize == nullptr || view == nullptr || view != m_PlugView)
		return Steinberg::kInvalidArgument;
	//if (!window)
	//	return Steinberg::kInternalError;
	//if (resizeViewRecursionGard)
	//	return kResultFalse;
	Steinberg::ViewRect r;
	if (view->getSize(&r) != Steinberg::kResultTrue)
		return Steinberg::kInternalError;
	//if (r == *newSize)
	//	return Steinberg::kResultTrue;

	if (m_WndRef)
		m_WndRef->Size(newSize->right, newSize->bottom);

	return Steinberg::kResultTrue;
}

Steinberg::tresult PLUGIN_API WindowController::queryInterface(const Steinberg::TUID _iid, void** obj)
{
	if (Steinberg::FUnknownPrivate::iidEqual(_iid, IPlugFrame::iid) ||
		Steinberg::FUnknownPrivate::iidEqual(_iid, FUnknown::iid))
	{
		*obj = this;
		addRef();
		return Steinberg::kResultTrue;
	}
	//if (window)
	//	return window->queryInterface(_iid, obj);
	return Steinberg::kNoInterface;
}


///////////////////////
// Plugin_VST3 Class //
///////////////////////
Plugin_VST3::Plugin_VST3()
{
	m_Module = nullptr;
	m_PlugProvider = nullptr;

	m_Component = nullptr;
	m_EditController = nullptr;
}

Plugin_VST3::~Plugin_VST3()
{
}

bool Plugin_VST3::Initialize(std::string path)
{
	VST3::Optional<VST3::UID> uid;

	Steinberg::Vst::PluginContextFactory::instance().setPluginContext(&m_PluginContext);

	std::string error;
	m_Module = VST3::Hosting::Module::create(path, error);
	if (!m_Module)
	{
		std::string reason = "Could not create Module for file:";
		reason += path;
		reason += "\nError: ";
		reason += error;
		OutputDebugStringA(reason.c_str());
		return false;
	}

	VST3::Hosting::PluginFactory factory = m_Module->getFactory();
	for (auto& classInfo : factory.classInfos())
	{
		if (classInfo.category() == kVstAudioEffectClass)
		{
			if (uid)
			{
				if (*uid != classInfo.ID())
					continue;
			}

			std::string str = classInfo.name();
			name = std::wstring(str.begin(), str.end());

			str = classInfo.vendor();
			vendor = std::wstring(str.begin(), str.end());

			Steinberg::uint32 flags = classInfo.classFlags();

			m_PlugProvider = owned(new Steinberg::Vst::PlugProvider(factory, classInfo, true));
			if (m_PlugProvider->initialize() == false)
				m_PlugProvider = nullptr;
			break;
		}
	}

	if (!m_PlugProvider)
	{
		if (uid)
			error = "No VST3 Audio Module Class with UID " + uid->toString() + " found in file ";
		else
			error = "No VST3 Audio Module Class found in file ";
		error += path;
		OutputDebugStringA(error.c_str());
		return false;
	}

	// Get component
	m_Component = m_PlugProvider->getComponent();

	// Check for editor
	m_EditController = m_PlugProvider->getController();
	if (!m_EditController)
	{
		error = "No EditController found (needed for allowing editor) in file " + path;
		OutputDebugStringA(error.c_str());
	}
	m_EditController->release(); // m_PlugProvider does an addRef
	m_EditController->setComponentHandler(&componentHandler);

	// Create plugin view
	m_PlugView = owned(m_EditController->createView(Steinberg::Vst::ViewType::kEditor));

	if (!m_PlugView)
	{
		OutputDebugString(L"EditController does not provide its own editor");
		return false;
	}

	int test = m_EditController->getParameterCount();

	return true;
}

void Plugin_VST3::Close()
{
	if (m_IsProcessing)
		StopProcessing();

	if (m_EditorVisible)
		DestroyEditor();

	// Release the component we got
	m_Component->release();

	// Close plugin
	m_PlugView = nullptr;

	m_PlugProvider.reset();
	m_Module.reset();

	Steinberg::Vst::PluginContextFactory::instance().setPluginContext(nullptr);
}

void Plugin_VST3::ShowEditor(HWND parent)
{
	if (m_EditorVisible)
		return;

	Steinberg::ViewRect plugViewSize{};

	if (m_PlugView)
	{
		auto result = m_PlugView->getSize(&plugViewSize);
		if (result != Steinberg::kResultTrue)
		{
			OutputDebugString(L"Could not get editor view size");
			return;
		}

		int width = plugViewSize.right - plugViewSize.left;
		int height = plugViewSize.bottom - plugViewSize.top;

		if (!m_WindowController)
			m_WindowController = new WindowController(m_PlugView);

		if (!m_Window)
			m_Window = new Window(width, height, name, m_WindowController, this, m_PlugView->canResize() == Steinberg::kResultTrue, parent);

		// Attach plugin view to the HWND
		m_WindowController->OnShow(m_Window);
		m_EditorVisible = true;

	}
}

void Plugin_VST3::DestroyEditor()
{
	// Dettach plugin view from the HWND
	m_WindowController->ClosePlugView();
	DestroyWindow(m_Window->GetHWND());

	if (m_Window)
		delete m_Window;

	if (m_WindowController)
		delete m_WindowController;

	m_Window = nullptr;
	m_WindowController = nullptr;

	m_EditorVisible = false;
}

bool Plugin_VST3::StartProcessing(int samplerate, int blocksize)
{
	//Steinberg::Vst::IProcessContextRequirements* processContextRequirements = nullptr;
	//Steinberg::tresult result = m_Component->queryInterface(Steinberg::Vst::IProcessContextRequirements::iid, (void**)&processContextRequirements);
	//if (result == Steinberg::kResultOk)
	//{
	//	// Retrieve the process context requirements
	//	Steinberg::uint32 requirements = processContextRequirements->getProcessContextRequirements();


	//	// Release the interface
	//	processContextRequirements->release();
	//}




	processContext = {};
	processContext.barPositionMusic = 0;
	processContext.continousTimeSamples = 0;
	processContext.cycleEndMusic = 0;
	processContext.cycleStartMusic = 0;
	processContext.frameRate = Steinberg::Vst::FrameRate(48000, Steinberg::Vst::FrameRate::kDropRate);
	processContext.projectTimeMusic = 0;
	processContext.projectTimeSamples = 0;
	processContext.sampleRate = samplerate;
	processContext.samplesToNextClock = 512;
	processContext.smpteOffsetSubframes = 0;
	processContext.systemTime = 0;
	processContext.tempo = 120;
	processContext.timeSigNumerator = 4;
	processContext.timeSigDenominator = 4;

	processContext.state = Steinberg::Vst::ProcessContext::kBarPositionValid |
		Steinberg::Vst::ProcessContext::kChordValid |
		Steinberg::Vst::ProcessContext::kClockValid |
		Steinberg::Vst::ProcessContext::kContTimeValid |
		Steinberg::Vst::ProcessContext::kCycleActive |
		Steinberg::Vst::ProcessContext::kCycleValid |
		Steinberg::Vst::ProcessContext::kProjectTimeMusicValid |
		Steinberg::Vst::ProcessContext::kSmpteValid |
		Steinberg::Vst::ProcessContext::kSystemTimeValid |
		Steinberg::Vst::ProcessContext::kTempoValid |
		Steinberg::Vst::ProcessContext::kPlaying |
		Steinberg::Vst::ProcessContext::kTimeSigValid;

	//processContext = {};
	////processContext.projectTimeSamples = 0;
	//processContext.sampleRate = samplerate;
	//processContext.tempo = 120;
	//processContext.timeSigNumerator = 4;
	//processContext.timeSigDenominator = 4;

	//processContext.state =
	//	Steinberg::Vst::ProcessContext::kTempoValid | 
	//	Steinberg::Vst::ProcessContext::kTimeSigValid;


	processData.inputEvents = &eventList;
	processData.inputParameterChanges = &inputParameterChanges;
	processData.processContext = &processContext;

	// ATT: VST bufferSamples
	processData.prepare(*m_Component, 0, Steinberg::Vst::kSample32);
	processData.numSamples = blocksize;


	//Steinberg::Vst::Sample32* test[2];

	//processData.outputs[0].channelBuffers32 = test;


	{
		Steinberg::Vst::ProcessSetup setup{ Steinberg::Vst::kRealtime, Steinberg::Vst::kSample32, blocksize, samplerate };

		Steinberg::FUnknownPtr<Steinberg::Vst::IAudioProcessor> processor = m_Component;
		if (!processor)
			return false;

		if (processor->setupProcessing(setup) != Steinberg::kResultOk)
			return false;

		if (m_Component->setActive(true) != Steinberg::kResultOk)
			return false;

		processor->setProcessing(true); // != kResultOk


		// Some plugins (fx TX16Wx) require their busses to be manually activated before using, otherwise no sound will come out.
		// To see if that's the case create Steinberg::Vst::BusInfo, and fill it out with m_Component->getBusInfo. Now look for Steinberg::Vst::BusInfo::flags
		int busCountIn = m_Component->getBusCount(Steinberg::Vst::kAudio, Steinberg::Vst::kInput);
		for (int i = 0; i < busCountIn; i++)
			m_Component->activateBus(Steinberg::Vst::kAudio, Steinberg::Vst::kInput, i, true);

		int busCountOut = m_Component->getBusCount(Steinberg::Vst::kAudio, Steinberg::Vst::kOutput);
		for (int i = 0; i < busCountOut; i++)
			m_Component->activateBus(Steinberg::Vst::kAudio, Steinberg::Vst::kOutput, i, true);

	}

	m_IsProcessing = true;
	return true;
}

void Plugin_VST3::StopProcessing()
{
	Steinberg::FUnknownPtr<Steinberg::Vst::IAudioProcessor> processor = m_Component;
	if (!processor)
		return;

	processor->setProcessing(false);
	m_Component->setActive(false);
	processor.reset();
	processData.unprepare();

	m_IsProcessing = false;
}

