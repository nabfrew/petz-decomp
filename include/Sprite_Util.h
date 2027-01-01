// A sprite without a picture, to be put where a pet shall go. Names true.
#ifndef SPRITE_UTIL_H
#define SPRITE_UTIL_H

#include "AlpoSprite.h"

class Sprite_Util : public AlpoSprite {
public:
	Sprite_Util();
	virtual short GetClassID() const { return 211; }
	void InitUtil(short, const char *);
};

extern Sprite_Util *g_EmptySprite;

#endif
