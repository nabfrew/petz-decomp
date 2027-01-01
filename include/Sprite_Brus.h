// A brush.
// Names of the class and its functions true, of fields and parameters guessed.
#ifndef SPRITE_BRUS_H
#define SPRITE_BRUS_H

#include "ToySprite.h"

class Sprite_Brus : public ToySprite {
public:
	Sprite_Brus();
	virtual void RunUpdate();
	virtual void SetUsed(AlpoSprite *);
};

#endif
