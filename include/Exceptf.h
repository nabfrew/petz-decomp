// The exception that the game throws: a text with file and line.
#ifndef EXCEPTF_H
#define EXCEPTF_H

#include <stdio.h>
#include <stdarg.h>

class Exceptf {
public:
	Exceptf(const char *file, int line, const char *format, ...)
	{
		char text[512];
		va_list list;
		va_start(list, format);
		vsprintf(text, format, list);
		sprintf(m_text, "%s(%d) : %s\n", file, line, text);
	}

	Exceptf(DWORD error)	// guessed: seen only put in place, by CWave::Create
	{
		FormatMessage(FORMAT_MESSAGE_FROM_SYSTEM, 0, error, MAKELANGID(LANG_NEUTRAL, SUBLANG_DEFAULT), m_text, sizeof(m_text), 0);
	}

	char m_text[512];	// guessed name
};

#endif
