// A stool that pets can jump on.
// Names of the class and its functions true, of fields and parameters guessed.
#ifndef SPRITE_STOL_H
#define SPRITE_STOL_H

#include "ToySprite.h"

class Sprite_Stol : public ToySprite {
public:
	Sprite_Stol();
	virtual XTRect<int, long> ComputeLedgeRect(XTRect<int, long>) = 0;	// 0x2f0
	virtual void AddInHostExtraCode(Host &);
	virtual void RemInHostExtraCode(Host &, const char *, const char *);
	virtual void RunUpdate();
	void DumpRestingObjects();
	bool CanBeGrabbed();
	void UpdateZOrder();

private:
	Ledge *m_top;	// 0x3c70
	Ledge *m_petLedge;	// 0x3c74  a little narrower
	bool m_isStanding;	// 0x3c78
};

#endif
