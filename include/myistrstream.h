// Reading of one line of a file. The names of the class and of commaOptional are true, the name of the file is guessed.
#ifndef MYISTRSTREAM_H
#define MYISTRSTREAM_H

#include <strstrea.h>

class myistrstream : public istrstream {
public:
	myistrstream(const char *text) : istrstream((char *)text) {}
};

inline istream &commaOptional(istream &in)
{
	char c;
	if (!(in >> ws).eof()) {
		in >> c;
		if (c != ',')
			in.putback(c);
	}
	return in;
}

#endif
