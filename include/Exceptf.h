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

	char m_text[512];	// guessed name
};

#endif
