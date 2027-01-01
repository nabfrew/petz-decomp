// A piece of clothing that lies about, flat or as a body of its own.
// Names of the classes and their functions true, of fields and parameters guessed.
#ifndef SPRITE_CLOT_H
#define SPRITE_CLOT_H

#include "ClothingInfo.h"
#include "ToySprite.h"

class PetSprite;

class Clot {
public:
	Clot() {}
	virtual ~Clot();
	virtual void InitClot(const char *tag, const char *library, const XLibraryList *libraries);
	virtual bool DropOnPet(XTPoint<int> at);	// true if the pet wears it now

	PetSprite *m_pet;	// 0x04  the last one that it was put on
	pfvector<ClothingInfo *, const char *> m_forCats;	// 0x08  for the second species
	pfvector<ClothingInfo *, const char *> m_forDogs;	// 0x14
};

class Sprite_Clot_Flat : public Clot, public ToySprite {
public:
	Sprite_Clot_Flat();
	virtual bool GetIsClot() const { return true; }
	virtual XTPoint<int> GetHoldMagic() const { return MakePoint(128, 112); }
	virtual void InitToy(bool isNew, Host *host);
	virtual void RunClicksDropped(const char *command, const char *from);
	virtual void PlayFoleySound(EFoleySound, EFlavor);
};

class Sprite_Clot_More : public Clot, public ToySprite3D {
public:
	Sprite_Clot_More();
	virtual bool GetIsClot() const { return true; }
	virtual void InitToy(bool isNew, Host *host);
	virtual void RunClicksDropped(const char *command, const char *from);
	virtual void PlayFoleySound(EFoleySound, EFlavor);
	virtual void GetFreeBallToAttachTo(E3DToyAttach how, int held, int *ball, int *angle);
};

#endif
