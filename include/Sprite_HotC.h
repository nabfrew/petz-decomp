#ifndef SPRITE_HOTC_H
#define SPRITE_HOTC_H

#include "Sprites.h"

class Sprite_HotC : public ToySprite, public SpriteDrinkable {
public:
	Sprite_HotC();
	virtual void RunUpdate();
	virtual void RunClicksGrabbed(const char *);
	virtual void RunClicksDropped(const char *, const char *);
	virtual void SetUsed(AlpoSprite *);
	virtual void DoDrink(PetSprite &);
	virtual bool IsMoreToDrink();
	virtual XTPoint<int> GetEatOffset(int);
	virtual void AddInHostExtraCode(Host &);
	virtual void RemInHostExtraCode(Host &, const char *, const char *);

private:
	int m_isEmpty;		// 0x3c74  guessed name; index into the names of the animations
	char m_3c78[8];		// not used here
};

#endif
