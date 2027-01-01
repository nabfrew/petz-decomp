// A stick.
// Names of the class and its functions true, of fields and parameters guessed.
#ifndef SPRITE_STIC_H
#define SPRITE_STIC_H

#include "ToySprite.h"

class Sprite_Stic : public ToySprite3D {
public:
	Sprite_Stic();
	virtual int GetGrabbedX() { return 0; }
	virtual int GetGrabbedY() { return 0; }
	virtual int GetGrabbedZ() { return -96; }
	virtual int GetRestingX(bool isNow) { return isNow ? Random() % 17 - 8 : Random() % 2 ? Random() % 17 - 8 : NormalizeAngleFunc(Random() % 17 + 120); }
	virtual int GetRestingY(bool isNow) { return isNow ? Random() % 17 - 8 : Random() % 2 ? Random() % 17 - 8 : NormalizeAngleFunc(Random() % 17 + 120); }
	virtual int GetRestingZ(bool) { return Random() % 17 - 8; }
	virtual XTPoint<int> GetHoldPoint();	// 0x338
	virtual void GetFreeBallToAttachTo(E3DToyAttach how, int held, int *ball, int *angle);
};

#endif
