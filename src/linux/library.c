/* What the C libraries of Watcom and Microsoft have and Linux's lacks: see linux.h. */
#include <dirent.h>
#include <xmmintrin.h>

#undef fopen
#undef unlink
#undef rename

#define MAX_PATH_LENGTH 1024

/* strings */

char *strupr(char *text)
{
	char *c;

	for (c = text; *c; c++)
		*c = toupper(*c);

	return text;
}

char *strlwr(char *text)
{
	char *c;

	for (c = text; *c; c++)
		*c = tolower(*c);

	return text;
}

size_t wide_length(const wchar_t *text)
{
	size_t length = 0;

	while (text[length])
		length++;

	return length;
}

wchar_t *wide_copy(wchar_t *to, const wchar_t *from)
{
	return memcpy(to, from, (wide_length(from) + 1) * sizeof(*from));
}

wchar_t *wide_copy_n(wchar_t *to, const wchar_t *from, size_t size)
{
	size_t i;

	for (i = 0; i < size; i++)
	{
		to[i] = *from;
		if (*from)
			from++;
	}

	return to;
}

wchar_t *wide_append(wchar_t *to, const wchar_t *from)
{
	wide_copy(to + wide_length(to), from);
	return to;
}

int wide_compare(const wchar_t *a, const wchar_t *b)
{
	while (*a && *a == *b)
	{
		a++;
		b++;
	}

	return *a - *b;
}

wchar_t *wide_find(const wchar_t *text, wchar_t c)
{
	for (; *text != c; text++)
		if (!*text)
			return NULL;

	return (wchar_t *)text;
}

wchar_t *wide_find_text(const wchar_t *text, const wchar_t *part)
{
	size_t length = wide_length(part);

	for (; memcmp(text, part, length * sizeof(*part)); text++)
		if (!*text)
			return NULL;

	return (wchar_t *)text;
}

int _wtol(const wchar_t *text)
{
	char narrow[32];
	int i;

	for (i = 0; i < (int)sizeof(narrow) - 1 && text[i]; i++)
		narrow[i] = text[i] < 0x80 ? text[i] : 'x';

	narrow[i] = 0;
	return strtol(narrow, NULL, 10);
}

/* As in Windows, %s is a wide string and %hs or %S a narrow one. Returns -1 if the text doesn't fit. */
int wide_print(wchar_t *buffer, size_t size, const wchar_t *format, va_list args)
{
	size_t length = 0;

	while (*format)
	{
		char specification[32];
		char number[512];
		const wchar_t *wide = NULL;
		const char *narrow = number;
		int precision = -1;
		int width = 0;
		int left = 0;
		int long_long = 0;
		int is_narrow = 0;
		int count = 0;
		int i;

		if (*format != '%' || format[1] == '%')
		{
			if (*format == '%')
				format++;
			if (length + 1 >= size)
				break;
			buffer[length++] = *format++;
			continue;
		}
		specification[count++] = *format++;

		for (; *format && strchr("0123456789+-# .*hlLwI", (char)*format) && count < 24; format++)
		{
			if (*format == '*')
				count += sprintf(specification + count, "%d", va_arg(args, int));
			else if (*format == 'I' && format[1] == '6' && format[2] == '4')
			{
				long_long = 1;
				format += 2;
			}
			else if (*format == 'l')
				long_long += format[1] == 'l';		/* Windows' long has 4 bytes */
			else if (*format == 'h')
				is_narrow = 1;
			else if (*format != 'w' && *format != 'L' && *format != 'I')
				specification[count++] = *format;
		}

		specification[count] = 0;
		if (!*format)
			break;

		switch (*format)
		{
			case 's':
			case 'S':
			{
				char *dot = strchr(specification, '.');

				left = strchr(specification, '-') != NULL;
				width = abs(atoi(specification + 1 + left));
				if (dot)
					precision = atoi(dot + 1);
				if (is_narrow || *format == 'S')
					narrow = va_arg(args, char *);
				else
					wide = va_arg(args, wchar_t *);
				if (!wide && !narrow)
					narrow = "(null)";
				break;
			}
			case 'c':
				number[0] = 0;
				if (length + 1 < size)
					buffer[length++] = va_arg(args, int);
				break;
			case 'e':
			case 'E':
			case 'f':
			case 'g':
			case 'G':
				sprintf(specification + count, "%c", (char)*format);
				snprintf(number, sizeof(number), specification, va_arg(args, double));
				break;
			default:
				sprintf(specification + count, "%s%c", long_long ? "ll" : "", (char)*format);
				if (long_long)
					snprintf(number, sizeof(number), specification, va_arg(args, long long));
				else
					snprintf(number, sizeof(number), specification, va_arg(args, int));
				break;
		}

		format++;
		count = 0;

		while (count != precision && (wide ? wide[count] : narrow[count]))
			count++;

		for (i = left ? count : width; !left && i > count && length + 1 < size; i--)
			buffer[length++] = ' ';

		for (i = 0; i < count && length + 1 < size; i++)
			buffer[length++] = wide ? wide[i] : (unsigned char)narrow[i];

		for (; left && i < width && length + 1 < size; i++)
			buffer[length++] = ' ';

		if (i < count)
			break;
	}

	if (size)
		buffer[length] = 0;
	return *format ? -1 : (int)length;
}

/* files */

/* The name with slashes and, where a part of it doesn't exist, that part as it is spelled on the disk. */
char *linux_path(char *path, const char *name)
{
	char *part;
	char *next;

	snprintf(path, MAX_PATH_LENGTH, "%s", name);

	for (part = path; *part; part++)
		if (*part == '\\')
			*part = '/';

	if (!access(path, F_OK))
		return path;

	for (part = path + (*path == '/'); *part; part = next + 1)
	{
		char saved;

		next = strchr(part, '/');
		if (!next)
			next = part + strlen(part);
		saved = *next;
		*next = 0;
		if (*part && access(path, F_OK))
		{
			char first = *part;
			struct dirent *entry;
			DIR *directory;

			*part = 0;
			directory = opendir(*path ? path : ".");
			*part = first;

			while (directory && (entry = readdir(directory)))
			{
				if (!strcasecmp(entry->d_name, part))
				{
					memcpy(part, entry->d_name, next - part);
					break;
				}
			}

			if (directory)
				closedir(directory);
		}
		*next = saved;
		if (!saved)
			break;
	}

	return path;
}

FILE *linux_fopen(const char *name, const char *mode)
{
	char path[MAX_PATH_LENGTH];
	FILE *file = fopen(linux_path(path, name), mode);
	FILE *text;
	int c;

	if (!file || *mode != 'r' || strchr(mode, 'b') || strchr(mode, '+'))
		return file;
	text = tmpfile();
	if (!text)
		return file;

	while ((c = getc(file)) != EOF)
		if (c != '\r')
			putc(c, text);

	fclose(file);
	rewind(text);
	return text;
}

int linux_unlink(const char *name)
{
	char path[MAX_PATH_LENGTH];

	return unlink(linux_path(path, name));
}

int linux_rename(const char *from, const char *to)
{
	char old_path[MAX_PATH_LENGTH];
	char new_path[MAX_PATH_LENGTH];

	return rename(linux_path(old_path, from), linux_path(new_path, to));
}

/* floats */

unsigned int _control87(unsigned int value, unsigned int mask)
{
	unsigned int control = _mm_getcsr();

	if (mask & _MCW_RC)		/* the processor has the same two bits, in the same order, at 13 instead of 8 */
	{
		control = (control & ~(_MCW_RC << 5)) | (value & _MCW_RC) << 5;
		_mm_setcsr(control);
	}
	return control >> 5 & _MCW_RC;
}

void fpu_store_int(double value, int * __ptr32 result)
{
	*result = _mm_cvtsd_si32(_mm_set_sd(value));
}

/* see x64.h */
static __thread struct { unsigned int *target; void *value; } outputs[4];
static __thread int number_of_outputs;

void *x64_out(void *pointer)
{
	if (!pointer)
		return NULL;
	if (number_of_outputs == 4)
		abort();
	outputs[number_of_outputs].target = pointer;
	outputs[number_of_outputs].value = (void *)(size_t)*(unsigned int *)pointer;
	return &outputs[number_of_outputs++].value;
}

long x64_done(long result)
{
	while (number_of_outputs)
	{
		number_of_outputs--;
		*outputs[number_of_outputs].target = (unsigned int)(size_t)x64_low(outputs[number_of_outputs].value);
	}
	return result;
}
