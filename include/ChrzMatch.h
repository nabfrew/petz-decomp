// Matches characters: pets and mice. Name of the class and its functions true.
#ifndef CHRZMATCH_H
#define CHRZMATCH_H

#include "AlpoSprite.h"

class ChrzMatch : public Match {
public:
	ChrzMatch(const EMatch match) : Match(match) { m_match = match; }
	virtual Match *Clone() const { return new ChrzMatch(*this); }
	virtual bool Test(AlpoSprite *, int) const;
};

// outside the class: it stands behind the destructor in the exe, as in all seven tests of this kind
inline bool ChrzMatch::Test(AlpoSprite *sprite, int) const { return sprite->GetIsChrz(); }

#endif
