// A pill bottle.
// Names of the class and its functions true, of fields and parameters guessed.
#ifndef SPRITE_PILL_H
#define SPRITE_PILL_H

#include "ToySprite.h"

class Sprite_Pill : public ToySprite {
public:
	Sprite_Pill();
	virtual void RunUpdate();
	virtual EDrop GetDropTest(const AlpoSprite &) const;
	virtual void RemInHostExtraCode(Host &, const char *, const char *);
};

#endif
