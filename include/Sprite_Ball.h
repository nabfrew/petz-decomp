// A ball.
// Names of the class and its functions true, of fields and parameters guessed.
#ifndef SPRITE_BALL_H
#define SPRITE_BALL_H

#include "ToySprite.h"

class Sprite_Ball : public ToySprite {
public:
	Sprite_Ball();
	virtual void RunUpdate();

private:
	bool m_isNew;	// 0x3c70
};

#endif
