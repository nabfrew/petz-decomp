// A string that owns its memory. Names of class and functions true, of the field guessed.
#ifndef MYSTRING_H
#define MYSTRING_H

class mystring {
public:
	mystring()
	{
		m_text = new char[1];
		m_text[0] = 0;
	}
	mystring(const char *text);
	mystring(const mystring &other);
	mystring(int, ...);
	~mystring() { SafeDeleteVector(m_text); }

	mystring &operator=(const char *text);
	mystring &operator=(const mystring &other);
	mystring &operator+=(const char *text);
	mystring &sprintf_unsafe(const char *format, ...);
	operator const char *() const { return m_text; }	// guessed: nothing else gives the text away
	void StreamIn(istream &from);
	void StreamOut(ostream &to) const;
	void GetDlgItemText(HWND dialog, int item);
	void GetInstCString(const char *, const char *);
	bool LoadWOAssert(int id, HINSTANCE instance);
	bool Load(int id, HINSTANCE instance);

private:
	char *m_text;		// 0x0  the only field
};

#endif
