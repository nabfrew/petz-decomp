// A footprint in a scene out of a library. True names.
#ifndef SPRITE_FOOT_H
#define SPRITE_FOOT_H

#include "AlpoSprite.h"

class Sprite_Foot : public AlpoSprite {
public:
	Sprite_Foot();
	virtual short GetClassID() const { return 205; }
	void InitFoot(short id, const XTPoint<int> &place, const char *kind);
	virtual void RunUpdate();
};

#endif
