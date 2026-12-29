/* What the 64-bit build needs besides the game's own code: see x64.h. */
#include <stdarg.h>
#include <emmintrin.h>
#include "x64.h"

#undef sprintf
#undef vsprintf
#undef vswprintf
#undef fprintf
#undef printf
#undef sscanf

#define MAX_OUTPUTS 4

static __declspec(thread) struct { unsigned int *target; unsigned __int64 value; } outputs[MAX_OUTPUTS];
static __declspec(thread) int number_of_outputs;

void *x64_out(void *pointer)
{
	if (!pointer)
		return NULL;
	if (number_of_outputs == MAX_OUTPUTS)
		abort();
	outputs[number_of_outputs].target = pointer;
	outputs[number_of_outputs].value = *(unsigned int *)pointer;	/* a failed call leaves the variable as it was */
	return &outputs[number_of_outputs++].value;
}

long x64_done(long result)
{
	while (number_of_outputs)
	{
		number_of_outputs--;
		*outputs[number_of_outputs].target = (unsigned int)(unsigned __int64)x64_low((void *)outputs[number_of_outputs].value);
	}
	return result;
}

/* Every argument has 8 bytes. In a scanf format all of them are pointers, and * means that there is none. */
#define CLEAR_POINTERS(CHARACTER, name) \
static void name(const CHARACTER *format, va_list args, int scanning) \
{ \
	unsigned __int64 *slot = (unsigned __int64 *)args; \
	while (*format) \
	{ \
		int skipped = 0; \
		if (*format++ != '%') \
			continue; \
		if (*format == '%') \
		{ \
			format++; \
			continue; \
		} \
		for (; *format && strchr("0123456789+-# .*hlLwI", (char)*format); format++) \
			if (*format == '*') \
			{ \
				if (scanning) \
					skipped = 1; \
				else \
					slot++; \
			} \
		if (!*format) \
			return; \
		if (!skipped) \
		{ \
			if (scanning || *format == 's' || *format == 'S' || *format == 'p' || *format == 'n') \
				*slot &= 0xffffffff; \
			slot++; \
		} \
		if (scanning && *format == '[') \
		{ \
			format++; \
			if (*format == '^') \
				format++; \
			if (*format == ']') \
				format++; \
			while (*format && *format != ']') \
				format++; \
			if (!*format) \
				return; \
		} \
		format++; \
	} \
}

CLEAR_POINTERS(char, clear_pointers)
CLEAR_POINTERS(wchar_t, clear_pointers_wide)

int x64_vsprintf(char *buffer, const char *format, va_list args)
{
	clear_pointers(format, args, 0);
	return vsprintf(buffer, format, args);
}

int x64_vswprintf(wchar_t *buffer, size_t size, const wchar_t *format, va_list args)
{
	clear_pointers_wide(format, args, 0);
	return vswprintf(buffer, size, format, args);
}

int x64_sprintf(char *buffer, const char *format, ...)
{
	va_list args;

	va_start(args, format);
	return x64_vsprintf(buffer, format, args);
}

int x64_fprintf(FILE *file, const char *format, ...)
{
	va_list args;

	va_start(args, format);
	clear_pointers(format, args, 0);
	return vfprintf(file, format, args);
}

int x64_printf(const char *format, ...)
{
	va_list args;

	va_start(args, format);
	clear_pointers(format, args, 0);
	return vprintf(format, args);
}

int x64_sscanf(const char *text, const char *format, ...)
{
	va_list args;

	va_start(args, format);
	clear_pointers(format, args, 1);
	return vsscanf(text, format, args);
}

/* fpu.c's fistp: rounds as _control87 says. */
void fpu_store_int(double value, int * __ptr32 result)
{
	*result = _mm_cvtsd_si32(_mm_set_sd(value));
}
