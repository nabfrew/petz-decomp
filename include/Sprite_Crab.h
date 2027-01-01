// A crab that hides, comes out and walks about; a hand or a pet drives it back.
// Names of the class and its functions true, of fields and parameters guessed.
#ifndef SPRITE_CRAB_H
#define SPRITE_CRAB_H

#include "ToySprite.h"

class Sprite_Crab : public ToySprite {
public:
	Sprite_Crab();
	virtual void SetUsed(AlpoSprite *sprite)
	{
		if (m_isOut)
			Hide();
		else
			AlpoSprite::SetUsed(sprite);
	}
	virtual void InitToyResources();
	virtual void RunUpdate();
	void Open();
	void Hide();
	bool GetIsOut() const { return m_isOut; }	// guessed

private:
	int m_timer;	// 0x3c70
	bool m_isOut;	// 0x3c74  CharacterSprite::IsSpriteInStrongContainer1 asks for it
	bool m_isChanging;	// 0x3c75  comes out or hides just now
	bool m_isSlowing;	// 0x3c76
	double m_walkSpeed;	// 0x3c78
	double m_walkAngle;	// 0x3c80
};

#endif
