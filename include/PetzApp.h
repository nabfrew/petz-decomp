// The program itself. Names of classes, functions and of the variable true, of fields guessed; only what is used
// so far.
#ifndef PETZAPP_H
#define PETZAPP_H

// something the shell is to do between two pictures
class ShellRequest {
public:
	ShellRequest(int kind) { m_kind = kind; }

	int m_kind;			// 0x0
	int m_4, m_8, m_c;		// size of the class true
};

class PetzApp {
public:
	class CommandList {
	public:
		void Push(const ShellRequest &);

	private:
		char m_00[0xc];		// not written out; likely a pfvector<ShellRequest, const char *>
	};

	void SetWantToQuit();
	void GetClientRectGlobal(HWND, RECT *, int) const;

	char m_00[0x10];		// not written out
	bool m_drawing;			// 0x10  while the picture is made
	char m_11[0xf];			// not written out
	CommandList m_commands;		// 0x20
	bool m_leftButton;		// 0x2c  left mouse button down
	bool m_rightButton;		// 0x2d
	char m_2e[0x2a];		// not written out
	HWND m_window;			// 0x58
	char m_5c[8];			// not written out; the size of the class is 97 to 104 bytes
};

extern PetzApp g_PetzApp;

#endif
