/* The memory status of the Win32 API. */
#ifndef _WINBASE_H
#define _WINBASE_H

#include <windows.h>

typedef struct
{
	DWORD dwLength;
	DWORD dwMemoryLoad;
#ifdef _WIN64
	unsigned __int64 dwTotalPhys;
	unsigned __int64 dwAvailPhys;
	unsigned __int64 dwTotalPageFile;
	unsigned __int64 dwAvailPageFile;
	unsigned __int64 dwTotalVirtual;
	unsigned __int64 dwAvailVirtual;
#else
	DWORD dwTotalPhys;
	DWORD dwAvailPhys;
	DWORD dwTotalPageFile;
	DWORD dwAvailPageFile;
	DWORD dwTotalVirtual;
	DWORD dwAvailVirtual;
#endif
} MEMORYSTATUS;

void WINAPI GlobalMemoryStatus(MEMORYSTATUS *lpBuffer);

extern DWORD WINAPI FormatMessageA(DWORD flags, const void *source, DWORD message, DWORD language, char *buffer, DWORD size, void *arguments);

#endif
