/* The few parts of Windows' real headers that the renderer (src/x64/vulkan.c) and Direct3D's headers need, for Linux. */
#ifndef NATIVE_WINDOWS_H
#define NATIVE_WINDOWS_H

#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "../platform.h"

#define WINAPI
#define CALLBACK
#define CONST const
#define FAR
#define min(a, b) ((a) < (b) ? (a) : (b))
#define max(a, b) ((a) > (b) ? (a) : (b))
#define __MSABI_LONG(x) x

typedef int BOOL, WINBOOL, INT, LONG, HRESULT;
typedef unsigned int UINT, UINT32, DWORD, ULONG;
typedef unsigned char BYTE;
typedef unsigned short WORD, WCHAR;
typedef short SHORT;
typedef float FLOAT;
typedef char CHAR;
typedef long long LONGLONG;
typedef unsigned long long ULONGLONG, UINT64;
typedef void VOID, *HANDLE, *HWND, *HDC, *HMONITOR, *HMODULE, *LPVOID;
typedef const char *LPCSTR;
typedef int (*FARPROC)();

typedef struct { LONG left, top, right, bottom; } RECT;
typedef struct { LONG x, y; } POINT;
typedef struct { LONG cx, cy; } SIZE;
typedef struct { DWORD dwSize, iType, nCount, nRgnSize; RECT rcBound; } RGNDATAHEADER;
typedef struct { RGNDATAHEADER rdh; char Buffer[1]; } RGNDATA;
typedef struct { BYTE peRed, peGreen, peBlue, peFlags; } PALETTEENTRY;
typedef struct { DWORD LowPart; LONG HighPart; } LUID;
typedef union { struct { DWORD LowPart; LONG HighPart; }; LONGLONG QuadPart; } LARGE_INTEGER;
typedef struct { DWORD Data1; WORD Data2, Data3; BYTE Data4[8]; } GUID, IID;
typedef const IID *REFIID;
typedef const GUID *REFGUID;

typedef pthread_mutex_t CRITICAL_SECTION;
#define EnterCriticalSection pthread_mutex_lock
#define LeaveCriticalSection pthread_mutex_unlock

static inline void InitializeCriticalSection(CRITICAL_SECTION *section)
{
	pthread_mutexattr_t recursive;

	pthread_mutexattr_init(&recursive);
	pthread_mutexattr_settype(&recursive, PTHREAD_MUTEX_RECURSIVE);
	pthread_mutex_init(section, &recursive);
}

#define MB_ICONERROR 0x10
#define ENUM_CURRENT_SETTINGS (-1u)
#define ExitProcess _exit
#define DeleteFileA unlink
#define GetCommandLineA linux_command_line

extern int MessageBoxA(HWND window, LPCSTR text, LPCSTR caption, UINT type);
extern BOOL GetClientRect(HWND window, RECT *rect);

typedef struct { WORD dmSize; DWORD dmBitsPerPel, dmPelsWidth, dmPelsHeight, dmDisplayFrequency; } DEVMODEA;

static inline BOOL EnumDisplaySettingsA(LPCSTR device, DWORD number, DEVMODEA *mode)
{
	const LINUX_MODES *modes = linux_modes();

	if (number == ENUM_CURRENT_SETTINGS)
		number = 0;
	if (number >= modes->count)
		return 0;
	mode->dmBitsPerPel = 32;
	mode->dmPelsWidth = modes->modes[number].width;
	mode->dmPelsHeight = modes->modes[number].height;
	mode->dmDisplayFrequency = modes->modes[number].rate;
	return 1;
}

#endif
