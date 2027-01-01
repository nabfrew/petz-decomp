// A bone.
// Names of the class and its functions true, of fields and parameters guessed.
#ifndef SPRITE_BONE_H
#define SPRITE_BONE_H

#include "ToySprite.h"

class Sprite_Bone : public ToySprite3D {
public:
	Sprite_Bone();
	virtual int GetRestingX(bool isNow) { return isNow ? 0 : Random() % 2 ? Random() % 17 - 8 : NormalizeAngleFunc(Random() % 17 + 120); }
	virtual int GetRestingY(bool isNow) { return isNow ? 0 : Random() % 2 ? Random() % 17 - 8 : NormalizeAngleFunc(Random() % 17 + 120); }
	virtual int GetRestingZ(bool) { return Random() % 17 - 8; }
	virtual void GetFreeBallToAttachTo(E3DToyAttach how, int held, int *ball, int *angle);
};

#endif
