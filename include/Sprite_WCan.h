// A can: what it waters gets wet, and bowls and seeds fill and grow faster.
// Names of the class and its functions true, of fields and parameters guessed.
#ifndef SPRITE_WCAN_H
#define SPRITE_WCAN_H

#include "DxSound.h"
#include "ToySprite.h"

class Sprite_WCan : public ToySprite {
public:
	Sprite_WCan();
	virtual void RunUpdate();
	virtual void AddInHostExtraCode(Host &);

private:
	void StopPouring()	// guessed
	{
		if (m_sound.IsValid()) {
			XSoundStop(m_sound);
			PlayFoleySound((EFoleySound)6, (EFlavor)-1);
		}
	}

	bool m_isPouring;	// 0x3c70
	DxSHandle m_sound;	// 0x3c74
};

#endif
