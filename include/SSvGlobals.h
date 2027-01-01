// What the screen saver shares. Names of the class and of the variable true, of fields guessed, some
// after their keys in the registry.
#ifndef SSVGLOBALS_H
#define SSVGLOBALS_H

#include "ShlGlobals.h"

// thrown when somebody touches the computer while the screen saver starts; the value's name is guessed. WinMain catches it, so it
// stands in a header; that it is this one is guessed
enum ESSEarlyAbortError { eSSEarlyAbort = 0 };

class CSSvGlobals {
public:
	CSSvGlobals();
	~CSSvGlobals();
	void LoadGlobals();
	void SaveGlobals();
	int SetNumAdoptedPetz();

	int m_mode;			// 0x00  "SSV Mode"
	int m_slideDelay;		// 0x04  "SSV Slide Delay"
	bool m_08;			// 0x08  "SSV Play Sound"
	bool m_useWallpaper;		// 0x09  "SSV Use Wallpaper"
	bool m_0a;			// 0x0a
	HWND m_saver;			// 0x0c  the window of the small program that stands for the saver
	bool m_10;			// 0x10  no messages if set
	bool m_showcaseMessage;		// 0x11  "SSV Showcase Msg"
	bool m_12;			// 0x12
	int m_adopted;			// 0x14  "SSV Num Adopted"; size true: 0x18 bytes
};

extern CSSvGlobals *g_SSvGlobals;

// Name and place guessed. That it is an inline function is proven by where the "return -1" of its callers stand
// in WarnErr.cpp; written out in the condition they stand elsewhere.
inline bool MessagesAreOff()
{
	return (g_ShlGlobals && g_ShlGlobals->m_2b) || (g_SSvGlobals && g_SSvGlobals->m_10);
}

#endif
