/* Forced into every file of the Linux build (tools/buildlinux.py), after x64.h: what Watcom's and Microsoft's C libraries have and Linux's doesn't. */
#ifndef LINUX_H
#define LINUX_H

#include <ctype.h>
#include <strings.h>
#include <unistd.h>

#define stricmp strcasecmp
#define strcmpi strcasecmp
#define strnicmp strncasecmp

extern char *strupr(char *text);
extern char *strlwr(char *text);
extern int _wtol(const wchar_t *text);

/* Opens files by their Windows names: with backslashes, and in any case. Text is read without the carriage returns. */
extern FILE *linux_fopen(const char *name, const char *mode);
extern int linux_unlink(const char *name);
extern int linux_rename(const char *from, const char *to);
#undef fopen
#define fopen(name, mode) x64_low(linux_fopen(name, mode))
#define unlink linux_unlink
#define remove linux_unlink
#define rename linux_rename

/* The game's characters have 2 bytes, those of Linux's library 4. */
extern size_t wide_length(const wchar_t *text);
extern wchar_t *wide_copy(wchar_t *to, const wchar_t *from);
extern wchar_t *wide_copy_n(wchar_t *to, const wchar_t *from, size_t size);
extern wchar_t *wide_append(wchar_t *to, const wchar_t *from);
extern int wide_compare(const wchar_t *a, const wchar_t *b);
extern wchar_t *wide_find(const wchar_t *text, wchar_t c);
extern wchar_t *wide_find_text(const wchar_t *text, const wchar_t *part);
extern int wide_print(wchar_t *buffer, size_t size, const wchar_t *format, va_list args);
#define wcslen wide_length
#define wcscpy wide_copy
#define wcsncpy wide_copy_n
#define wcscat wide_append
#define wcscmp wide_compare
#define wcschr wide_find
#define wcsstr wide_find_text
#define vswprintf wide_print
#define iswdigit(c) ((c) >= L'0' && (c) <= L'9')

/* The rounding of floats: only this part of the control word is used in the 64-bit builds. */
#define _MCW_RC 0x300
#define _RC_NEAR 0
#define _RC_DOWN 0x100
#define _RC_UP 0x200
#define _RC_CHOP 0x300
extern unsigned int _control87(unsigned int value, unsigned int mask);

/* These are Windows' in net.c: Linux's have other structures, or return addresses above 2 GB. */
#define socket winsock_socket
#define bind winsock_bind
#define select winsock_select
#define gethostname winsock_gethostname
#define gethostbyname winsock_gethostbyname
#define inet_ntoa winsock_inet_ntoa

/* memstat.c's list of memory blocks stays empty */
#define _USEDENTRY 1
enum { _HEAPOK, _HEAPEMPTY, _HEAPBADBEGIN, _HEAPBADNODE, _HEAPEND, _HEAPBADPTR };
struct _heapinfo { void *_pentry; size_t _size; int _useflag; };
#define _heapwalk(info) _HEAPEND

struct TEXTURE_STRUCT;		/* line.h names it in a parameter first */

#endif
