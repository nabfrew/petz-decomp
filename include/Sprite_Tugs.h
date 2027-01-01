// A rope for two to tug at.
// Names of the class and its functions true, of fields and parameters guessed.
#ifndef SPRITE_TUGS_H
#define SPRITE_TUGS_H

#include "ToySprite.h"

class Sprite_Tugs : public ToySprite3D {
public:
	Sprite_Tugs();
	virtual void RunUpdate() { ToySprite3D::RunUpdate(); RunUpdateTugging(); }
	virtual int GetGrabbedX() { return 0; }
	virtual int GetGrabbedY() { return 0; }
	virtual int GetGrabbedZ() { return 0; }
	virtual int GetRestingX(bool) { return 0; }
	virtual int GetRestingY(bool) { return 0; }
	virtual int GetRestingZ(bool) { return Random() % 17 - 8; }
	virtual XTPoint<int> GetHoldPoint();	// 0x338
	virtual void GetFreeBallToAttachTo(E3DToyAttach how, int held, int *ball, int *angle);
};

#endif
