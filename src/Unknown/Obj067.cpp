// mystring, and the part of XMemory that works like a file. The name of the file is not known: it stands between
// XStruct.cpp and Xtexture.cpp.
#include "PetzCommon.h"
#include <stdarg.h>
#include "XMemory.h"
#include "CDataFile.h"
#include "ShlGlobals.h"

mystring::mystring(const char *text)
{
	m_text = strcpy(new char[strlen(text) + 1], text);
}

mystring::mystring(const mystring &other)
{
	m_text = strcpy(new char[strlen(other.m_text) + 1], other.m_text);
}

mystring::mystring(int id, ...) : m_text(0)
{
	va_list args;
	char format[512];
	char text[1024];
	HINSTANCE instance = g_ShlGlobals->m_instance;
	va_start(args, id);
	if (LoadString(instance, id, format, sizeof(format)) > 0)
		*this = format;
	vsprintf(text, m_text, args);
	*this = text;
}

mystring &mystring::sprintf_unsafe(const char *format, ...)
{
	va_list args;
	char text[1024];
	va_start(args, format);
	vsprintf(text, format, args);
	return *this = text;
}

mystring &mystring::operator+=(const char *text)
{
	char *joined = strcat(strcpy(new char[strlen(m_text) + strlen(text) + 1], m_text), text);
	SafeDeleteVector(m_text);
	m_text = joined;
	return *this;
}

mystring &mystring::operator=(const char *text)
{
	char *copy = strcpy(new char[strlen(text) + 1], text);
	SafeDeleteVector(m_text);
	m_text = copy;
	return *this;
}

mystring &mystring::operator=(const mystring &other)
{
	*this = other.m_text;
	return *this;
}

void mystring::StreamIn(istream &from)
{
	int length = 0;
	from.read((char *)&length, sizeof(length));
	SafeDeleteVector(m_text);
	m_text = new char[length + 1];
	from.read(m_text, length);
	m_text[length] = 0;
}

void mystring::StreamOut(ostream &to) const
{
	int length = strlen(m_text);
	to.write((const char *)&length, sizeof(length));
	to.write(m_text, length);
}

void mystring::GetDlgItemText(HWND dialog, int item)
{
	if (GetDlgItem(dialog, item)) {
		int length = GetWindowTextLength(GetDlgItem(dialog, item));
		char *text = new char[length + 1];
		::GetDlgItemText(dialog, item, text, length + 1);
		*this = text;
		delete[] text;
	}
}

void mystring::GetInstCString(const char *key, const char *otherwise)
{
	char text[256];
	*this = otherwise;
	g_DataFile.GetInstCString(key, text, sizeof(text), false);
	*this = text;
}

bool mystring::LoadWOAssert(int id, HINSTANCE instance)
{
	char text[512];
	if (!instance)
		instance = g_ShlGlobals->m_instance;
	int length = LoadString(instance, id, text, sizeof(text));
	if (length > 0)
		*this = text;
	return length ? true : false;
}

bool mystring::Load(int id, HINSTANCE instance)
{
	return LoadWOAssert(id, instance);
}

unsigned int XMemory::fread(void *to, unsigned int size, unsigned int count)
{
	bool wasLocked = true;
	if (!m_pointer) {
		wasLocked = false;
		XLock(false, false);
	}
	int bytes = size * count;
	if (m_position + bytes > m_size)
		bytes = m_size - m_position;
	memcpy(to, (char *)m_pointer + m_position, bytes);
	if (!wasLocked)
		XUnlock();
	m_position += bytes;
	return bytes / size;
}

int XMemory::ftell()
{
	return m_position;
}

int XMemory::fseek(int offset, int from)
{
	switch (from) {
	case SEEK_SET:
		m_position = offset;
		break;
	case SEEK_CUR:
		m_position += offset;
		if (m_position > m_size)
			m_position = m_size;
		break;
	case SEEK_END:
		m_position = m_size;
		break;
	}
	return 0;
}

template <class T> inline const T &Lesser(const T &a, const T &b) { return a < b ? a : b; }	// guessed name

char *XMemory::fgets(char *to, unsigned int size)
{
	char *line = to;
	*to = 0;
	long end = Lesser<long>(m_position + size, m_size);
	if (end > m_size || m_position == end)
		return 0;
	const char *from = (const char *)m_pointer + m_position;
	if (!*from)
		return 0;
	while (m_position < end) {
		if (*from == '\n') {
			*to++ = *from;
			m_position++;
			if (from[1] == '\r')
				m_position++;
			break;
		}
		*to++ = *from++;
		m_position++;
		if (*from == '\r') {
			from++;
			m_position++;
		}
	}
	*to = 0;
	return line;
}

void XMemory::rewind()
{
	m_position = 0;
}
