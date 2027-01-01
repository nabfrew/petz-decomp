// What can be drunk. Names true.
#ifndef SPRITEDRINKABLE_H
#define SPRITEDRINKABLE_H

class PetSprite;

class SpriteDrinkable {
public:
	virtual void DoDrink(PetSprite &) = 0;	// 0x000
	virtual bool IsMoreToDrink() = 0;	// 0x004
};

#endif
