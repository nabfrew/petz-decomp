// A feather.
// Names of the class and its functions true, of fields and parameters guessed.
#ifndef SPRITE_FTHR_H
#define SPRITE_FTHR_H

#include "ToySprite.h"

class Sprite_Fthr : public ToySprite {
public:
	Sprite_Fthr();
	virtual ~Sprite_Fthr();
	virtual void RunUpdate();
	virtual void SetUsed(AlpoSprite *);
};

#endif
