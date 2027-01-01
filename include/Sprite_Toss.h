// A disc to throw: it flies out of the picture and comes back in from there.
// Names of the class and its functions true, of fields and parameters guessed.
#ifndef SPRITE_TOSS_H
#define SPRITE_TOSS_H

#include "ToySprite.h"

class Sprite_Toss : public ToySprite {
public:
	Sprite_Toss();
	virtual void SetFlyingLoop(bool isNew);	// 0x2f0
	virtual void RunUpdate();
	virtual void RunClicksDropped(const char *, const char *);

private:
	int m_rise;	// 0x3c70  by so much it goes down a round
	int m_passes;	// 0x3c74  how often it still crosses the picture
	int m_wait;	// 0x3c78  rounds outside of the picture
	int m_height;	// 0x3c7c  rounds that it has flown, or still has to
	int m_rounds;	// 0x3c80
	bool m_isLanding;	// 0x3c84
	char m_loop[64];	// 0x3c85  the animation
};

#endif
