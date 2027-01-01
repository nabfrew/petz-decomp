// The lair of a pet: a picture from a library, or only a place.
// Names of the class and its functions true, of fields and parameters guessed.
#ifndef SPRITE_LAIR_H
#define SPRITE_LAIR_H

#include "AlpoSprite.h"

class Sprite_Lair : public AlpoSprite {
public:
	Sprite_Lair();
	virtual short GetClassID() const { return 208; }
	virtual void InitLair(short id, const XLibraryList *libraries, const char *name, const XTRect<int, long> &place);	// 0x2dc
	virtual void FixFrame(bool isOpen);	// 0x2e0
	virtual void FixRects(bool force);
	virtual void RunUpdate();
	virtual bool MoveAlpoInside(AlpoSprite &, AlpoSprite *);
};

#endif
