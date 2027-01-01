// A bottle of milk.
// Names of the class and its functions true, of fields and parameters guessed.
#ifndef SPRITE_MILK_H
#define SPRITE_MILK_H

#include "ToySprite.h"

class Sprite_Milk : public ToySprite3D {
public:
	Sprite_Milk();
	virtual void RunUpdate() { ToySprite3D::RunUpdate(); RunUpdateTugging(); }
	virtual int GetGrabbedZ() { return 64; }
	virtual int GetRestingZ(bool) { return GetGrabbedZ(); }
	virtual XTPoint<int> GetHoldPoint();	// 0x338
	virtual void GetFreeBallToAttachTo(E3DToyAttach how, int held, int *ball, int *angle);
};

#endif
