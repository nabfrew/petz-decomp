// The brush for painting pets.
// Names of functions and types true, of fields guessed; m_xxxx: its place, use not known.
#ifndef SPRITE_PBRU_H
#define SPRITE_PBRU_H

#include "ToySprite.h"

class Sprite_PBru : public ToySprite {
public:
	virtual int SetColor(int);	// 0x2f0
	virtual int GetColor() { return m_color; }	// 0x2f4
	virtual void Paint();	// 0x2f8
	Sprite_PBru();
	virtual ~Sprite_PBru();
	virtual void InitToyExtraCode(bool, Host *);
	virtual void RunUpdate();
	virtual void SetUsed(AlpoSprite *);
	virtual void AddInHostExtraCode(Host &);

	int m_ticks;	// 0x3c70  before it can paint again
	int m_color;	// 0x3c74
};

#endif
