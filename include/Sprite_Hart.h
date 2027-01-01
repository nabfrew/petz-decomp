// The heart that comes when two pets fall in love (name of the class and its functions true, of fields guessed); m_xxxx: its place, use not known.
#ifndef SPRITE_HART_H
#define SPRITE_HART_H

#include "AlpoSprite.h"

class Sprite_Hart : public AlpoSprite {
public:
	Sprite_Hart();
	virtual short GetClassID() const { return 206; }
	void InitHart(short);
	virtual void RunClicks();
	virtual void RunUpdate();
	virtual void FixRects(bool);
	void Start(const XTPoint<int> &, const char *, const char *, const char *);
	short GetButtIndex(int);
	virtual void Draw(XTRect<int, long> *, XTRect<int, long> *, XDrawPort *, EStackDraw);

	XTRect<int, long> m_buttons[1];	// 0x3c68
	int m_pressed[1];	// 0x3c78  0: no, 1: the button of the mouse is held, 2: to be done
	int m_frames[1];	// 0x3c7c  added to the first picture of the button: 1 when it is down
	bool m_isOutside[1];	// 0x3c80  held, but the mouse has left it
	int m_wait;		// 0x3c84  ticks until the button comes
	char m_first[256];	// 0x3c88  the two in love
	char m_second[256];	// 0x3d88
	char m_text[256];	// 0x3e88
};

extern Sprite_Hart *g_Hart;

#endif
