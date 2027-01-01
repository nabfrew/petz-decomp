// Baskets and beds: several things and a pet have room in them.
// Names of the class and its functions true, of fields and parameters guessed.
#ifndef SPRITE_BASK_H
#define SPRITE_BASK_H

#include "ToySprite.h"

class Sprite_Bask : public ToySprite {
public:
	Sprite_Bask();
	virtual bool GetMoreRoom() const { return true; }
	virtual ECleanUpOrder GetCleanUpOrder() { return (ECleanUpOrder)2; }	// 0x2f0  not const, so none of AlpoSprite's
	virtual void SetRects(AlpoSprite &sprite, bool moves);	// 0x2f4
	virtual bool IsBasketLike() { return true; }
	virtual bool CanBeBasketLike() { return true; }
	virtual XTPoint<int> GetInBasketPoint() { return GetDrawPoint() += MakePoint(0, 50); }
	virtual XTPoint<int> GetCenterLipPoint() { return GetDrawPoint() += MakePoint(0, 35); }
	virtual void InitToyHostStuff();
	virtual void RunUpdate();
	virtual EDrop GetDropTest(const AlpoSprite &) const;
	virtual bool MoveAlpoInside(AlpoSprite &, AlpoSprite *);
	virtual void PutStuffInShelf();
	virtual void AddAlpoExtraCode(AlpoSprite &);
	virtual void RemAlpoExtraCode(AlpoSprite &);
	virtual void RemInHostExtraCode(Host &, const char *, const char *);
	virtual void FixRects(bool force);
	virtual void Draw(XTRect<int, long> *, XTRect<int, long> *, XDrawPort *, EStackDraw);

private:
	XTRect<int, long> m_inside;	// 0x3c70
};

#endif
