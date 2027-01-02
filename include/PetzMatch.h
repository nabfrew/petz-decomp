// Matches pets. Name of the class and its functions true.
#ifndef PETZMATCH_H
#define PETZMATCH_H

#include "AlpoSprite.h"

class PetzMatch : public Match {
public:
	PetzMatch(const EMatch match) : Match(match) { m_match = match; }
	virtual Match *Clone() const { return new PetzMatch(*this); }
	virtual bool Test(AlpoSprite *, int) const;
};

// outside the class: it stands behind the destructor in the exe, as in all seven tests of this kind
inline bool PetzMatch::Test(AlpoSprite *sprite, int) const { return sprite->GetIsPetz(); }

#endif
