// A post to scratch.
// Names of the class and its functions true, of fields and parameters guessed.
#ifndef SPRITE_POST_H
#define SPRITE_POST_H

#include "ToySprite.h"

class Sprite_Post : public ToySprite {
public:
	Sprite_Post();
	virtual void RemInHostExtraCode(Host &, const char *, const char *);
};

#endif
