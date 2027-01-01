// A hoop to jump through.
// Names of the class and its functions true, of fields and parameters guessed.
#ifndef SPRITE_HOOP_H
#define SPRITE_HOOP_H

#include "ToySprite.h"

class Sprite_Hoop : public ToySprite {
public:
	Sprite_Hoop();
	virtual XTPoint<int> GetHoldMagic() const;
	virtual void RunUpdate();
	virtual void RunClicksDropped(const char *, const char *);
};

#endif
