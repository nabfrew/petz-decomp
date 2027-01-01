// A present: a box that a pet or a toy goes into, and its lid.
// Names of the class and its functions true, of fields and parameters guessed.
#ifndef SPRITE_PRES_H
#define SPRITE_PRES_H

#include "ToySprite.h"

class Sprite_PLid : public ToySprite {
public:
	Sprite_PLid();
	virtual ECleanUpOrder GetCleanUpOrder() { return (ECleanUpOrder)3; }	// 0x2f0
	virtual void RemInHostExtraCode(Host &, const char *, const char *);
};

class Sprite_Pres : public ToySprite {
public:
	Sprite_Pres();
	virtual bool GetMoreRoom() const { return m_open == 3; }
	virtual ECleanUpOrder GetCleanUpOrder() { return (ECleanUpOrder)2; }	// 0x2f0  not const, so none of AlpoSprite's
	virtual void SetRects(AlpoSprite &sprite, bool moves);	// 0x2f4
	virtual Sprite_PLid *NewNewPLid() = 0;	// 0x2f8
	virtual bool IsBasketLike() { return m_open != 0 && GetHostArea(*this) != 0; }
	virtual bool CanBeBasketLike() { return true; }
	virtual XTPoint<int> GetInBasketPoint() { return GetDrawPoint() += MakePoint(0, 20); }
	virtual XTPoint<int> GetCenterLipPoint() { return GetDrawPoint() += MakePoint(0, 0); }
	virtual void InitToyHostStuff();
	virtual void RealFillOnce(ERunMode, bool again);
	virtual void RunClicks();
	virtual void RunUpdate();
	virtual void RunClicksGrabbed(const char *);
	virtual void RunClicksDropped(const char *, const char *);
	virtual EDrop GetDropTest(const AlpoSprite &) const;
	virtual bool MoveAlpoInside(AlpoSprite &, AlpoSprite *);
	virtual void PutStuffInShelf();
	virtual void AddAlpoExtraCode(AlpoSprite &);
	virtual void RemAlpoExtraCode(AlpoSprite &);
	virtual void RemInHostExtraCode(Host &, const char *, const char *);
	virtual void FixRects(bool force);
	virtual void SetUsed(AlpoSprite *);
	virtual void MoveAwayFrameTo(int, XTRect<int, long> &, XTPoint<int> &);
	virtual void Draw(XTRect<int, long> *, XTRect<int, long> *, XDrawPort *, EStackDraw);

private:
	enum { eLidKind = 25 };	// guessed: what adjective 2 of a lid is
	XTRect<int, long> m_inside;	// 0x3c70
};

#endif
