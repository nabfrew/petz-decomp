// Dirt that a pet digs up and fills in again.
// Names of the class and its functions true, of fields and parameters guessed.
#ifndef SPRITE_DIRT_H
#define SPRITE_DIRT_H

#include "ToySprite.h"

class Sprite_Dirt : public ToySprite3D {
public:
	Sprite_Dirt();
	virtual short GetClassID() const { return 203; }
	virtual XSprite *GetSpritePtrFromGenericType(EScriptSpriteToken) const { return 0; }
	virtual void InitDirt(short id, const XTPoint<int> &place, const char *name);	// 0x338
	virtual void RunUpdate();
	void DoDirtDigsAnimation(XTPoint<int> place, int angle);
	void DoDirtFillAnimation(XTPoint<int> place, int angle);
};

#endif
