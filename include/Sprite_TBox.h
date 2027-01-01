// A box that always holds one treat.
// Names of the class and its functions true, of fields and parameters guessed.
#ifndef SPRITE_TBOX_H
#define SPRITE_TBOX_H

#include "ToySprite.h"

class Sprite_Trea : public ToySprite {
public:
	Sprite_Trea();
};

class Sprite_TBox : public ToySprite {
public:
	Sprite_TBox();
	virtual bool GetMoreRoom() const { return true; }
	virtual void GetNewTrea();	// 0x2f0
	virtual Sprite_Trea *NewNewTrea() = 0;	// 0x2f4  true name, from the boxes in the .toy files
	virtual void InitToyHostStuff();
	virtual EDrop GetDropTest(const AlpoSprite &) const;
	virtual bool MoveAlpoInside(AlpoSprite &, AlpoSprite *);
	virtual void RemAlpoExtraCode(AlpoSprite &);
	virtual void FixRects(bool force);

private:
	XTRect<int, long> m_inside;	// 0x3c70
};

#endif
