// A bottle with a message in it: taken up it brings a banner.
// Names of the class and its functions true, of fields and parameters guessed.
#ifndef SPRITE_BTTL_H
#define SPRITE_BTTL_H

#include "ToySprite.h"

class Sprite_Bttl : public ToySprite {
public:
	Sprite_Bttl();
	virtual void SetUsed(AlpoSprite *) { }
	virtual void InitToyResources();
	virtual void RunClicksGrabbed(const char *);

private:
	int m_message;	// 0x3c70  which of its banners, -1: none
};

#endif
