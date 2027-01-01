// A carpet: dropped on the ground it unrolls, clicked it rolls up again, and it can float.
// Names of the class and its functions true, of fields and parameters guessed.
#ifndef SPRITE_CRPT_H
#define SPRITE_CRPT_H

#include "ToySprite.h"

class CFloatCarpet {
public:
	virtual bool DoFloatCarpet() = 0;	// false: something lies on it
};

class Sprite_Crpt : public ToySprite, public CFloatCarpet {
public:
	enum EState { eDropped, eUnrolled, eRollingUp, eFloating = 4, eRolled };	// guessed

	Sprite_Crpt();
	virtual ~Sprite_Crpt();
	virtual XTPoint<int> GetHoldMagic() const { return MakePoint(151, 93); }
	virtual void InitToyExtraCode(bool isNew, Host *host);
	virtual void AddInHostExtraCode(Host &host);
	virtual void RemInHostExtraCode(Host &host, const char *, const char *);
	virtual void RunClicks();
	virtual void RunClicksDropped(const char *, const char *);
	virtual void RunUpdate();
	virtual bool DoFloatCarpet();
	XTRect<int, long> GetAreaRect(short index) const;	// what another picture would cover
	void GetNearItems(const XTRect<int, long> &rect, pfvector<AlpoSprite *, const char *> &list);
	void JostleItemsOnTop(const XTRect<int, long> &rect);
	void CheckForUnroll();
	void ChangeState();

	int m_state;	// 0x3c74  EState
	int m_saved;	// 0x3c78  as it stands in the file, 1: rolled up, 2: unrolled
};

#endif
