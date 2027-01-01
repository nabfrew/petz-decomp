// A spray bottle, and what comes out of it: that wets and frightens whoever it meets.
// Names of the classes and its functions true, of fields and parameters guessed.
#ifndef SPRITE_SPRA_H
#define SPRITE_SPRA_H

#include "ToySprite.h"

class Sprite_Mist : public ToySprite {
public:
	Sprite_Mist();
	virtual void RunUpdate();
	void Spray(XTPoint<int> at, AlpoSprite *user);

	AlpoSprite *m_bottle;	// 0x3c70
	AlpoSprite *m_user;	// 0x3c74  0: the hand
	XTPoint<int> m_offset;	// 0x3c78
};

class Sprite_Spra : public ToySprite {
public:
	Sprite_Spra();
	virtual bool GetDontBringToScreenSaver() const { return true; }
	virtual void InitToyHostStuff();
	virtual void RunClicksDropped(const char *command, const char *from);
	virtual bool SetShouldIBeDeleted(bool isToBe);
	virtual Sprite_Mist *NewNewMist() = 0;	// 0x2f0

	Sprite_Mist *m_mist;	// 0x3c70
};

#endif
