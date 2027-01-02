// Matches mice. Name of the class and its functions true.
#ifndef MICEMATCH_H
#define MICEMATCH_H

#include "AlpoSprite.h"

class MiceMatch : public Match {
public:
	MiceMatch(const EMatch match) : Match(match) { m_match = match; }
	virtual Match *Clone() const { return new MiceMatch(*this); }
	virtual bool Test(AlpoSprite *, int) const;
};

// outside the class: it stands behind the destructor in the exe, as in all seven tests of this kind
inline bool MiceMatch::Test(AlpoSprite *sprite, int) const { return sprite->GetIsMice(); }

#endif
