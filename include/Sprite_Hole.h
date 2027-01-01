// A hole that a pet digs; small things can be put into it.
// Names of the class and its functions true, of fields and parameters guessed.
#ifndef SPRITE_HOLE_H
#define SPRITE_HOLE_H

#include "ToySprite.h"

class Sprite_Hole : public ToySprite {
public:
	Sprite_Hole();
	virtual short GetClassID() const { return 207; }
	virtual bool GetMoreRoom() const { return GetAdjValue((EAdj)8) >= 80; }
	void InitHole(short id, const XTPoint<int> &place, const char *kind);
	virtual void RunAlways();
	virtual EDrop GetDropTest(const AlpoSprite &) const;
	virtual bool MoveAlpoInside(AlpoSprite &, AlpoSprite *);
	virtual void FixRects(bool force);
	virtual void PutStuffInShelf();
	bool Dig(bool deeper);	// true: as deep as can be, or filled in
	virtual void Draw(XTRect<int, long> *, XTRect<int, long> *, XDrawPort *, EStackDraw);

private:
	XTRect<int, long> m_inside;	// 0x3c70
	int m_frames;	// 0x3c80  number of pictures from flat to deep
};

#endif
