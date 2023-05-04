#pragma once

#ifdef COREAUDIO_EXPORTS
	#define CAUDIO_API __declspec(dllexport)
#else
	#define CAUDIO_API __declspec(dllimport)
#endif