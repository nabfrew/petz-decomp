// Matches what a pet can lie in. Name of the class and its functions true.
#ifndef BASKMATCH_H
#define BASKMATCH_H

#include "AlpoSprite.h"

class BaskMatch : public Match {
public:
	BaskMatch(const EMatch match) : Match(match) { m_match = match; }
	virtual Match *Clone() const { return new BaskMatch(*this); }
	virtual bool Test(AlpoSprite *, int) const;
};

// outside the class: it stands behind the destructor in the exe, as in all seven tests of this kind
inline bool BaskMatch::Test(AlpoSprite *sprite, int) const { return sprite->IsBasketLike(); }

#endif
