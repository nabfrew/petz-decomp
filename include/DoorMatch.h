// Matches doors. Name of the class and its functions true.
#ifndef DOORMATCH_H
#define DOORMATCH_H

#include "AlpoSprite.h"

class DoorMatch : public Match {
public:
	DoorMatch(EMatch match) : Match(match) { m_match = match; }
	virtual Match *Clone() const { return new DoorMatch(*this); }
	virtual bool Test(AlpoSprite *, int) const;
};

// outside the class: it stands behind the destructor in the exe, as in all seven tests of this kind
inline bool DoorMatch::Test(AlpoSprite *sprite, int) const { return sprite->GetAdjValue((EAdj)0) == 2; }

#endif
