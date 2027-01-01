// The pets' door.
// Names of functions and types true, of fields guessed; m_xxxx: its place, use not known.
#ifndef SPRITE_DOOR_H
#define SPRITE_DOOR_H

#include "AlpoSprite.h"

enum EDoorOpen;

class Sprite_Door : public AlpoSprite {
public:
	Sprite_Door();
	virtual void RunClicks();
	virtual void RunUpdate();
	virtual bool MoveAlpoInside(AlpoSprite &, AlpoSprite *);
	virtual void Draw(XTRect<int, long> *, XTRect<int, long> *, XDrawPort *, EStackDraw);
	virtual short GetClassID() const { return 204; }
	virtual void FixRects(bool);
	void InitDoor(short, const char *);
	void SetDone();
	EDoorOpen SetOpen(EDoorOpen, bool);
	const XTRect<int, long> &GetHole() const { return m_3c70; }	// guessed

	EDoorOpen m_open;	// 0x3c68  0: shut
	bool m_3c6c;	// 0x3c6c
	bool m_staysOpen;	// 0x3c6d
	bool m_isLocked;	// 0x3c6e
	XTRect<int, long> m_3c70;	// 0x3c70
	XTRect<int, long> m_3c80;	// 0x3c80  where the lock is
	int m_3c90;	// 0x3c90  the picture of the lock
	int m_3c94;	// 0x3c94  its first one
	int m_3c98;	// 0x3c98  its last one
};

#endif
