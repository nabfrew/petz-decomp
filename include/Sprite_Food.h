// Food that crumbs fall from, and the crumbs.
// Names of the class and its functions true, of fields and parameters guessed.
#ifndef SPRITE_FOOD_H
#define SPRITE_FOOD_H

#include "ToySprite.h"

class Sprite_Crum : public ToySprite {
public:
	Sprite_Crum();
	virtual void RunClicksGrabbed(const char *);
	virtual void RunClicksDropped(const char *, const char *);

	int m_shape;	// 0x3c70  index into the names of the animations; set in the .toy files
};

class Sprite_Food : public ToySprite {
public:
	Sprite_Food();
	virtual Sprite_Crum *GetNewCrum();	// 0x2f0
	virtual Sprite_Crum *NewNewCrum() = 0;	// 0x2f4  true name, from the food in the .toy files
};

#endif
