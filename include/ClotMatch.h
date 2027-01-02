// Matches clothes. Name of the class and its functions true.
#ifndef CLOTMATCH_H
#define CLOTMATCH_H

#include "AlpoSprite.h"

class ClotMatch : public Match {
public:
	ClotMatch(const EMatch match) : Match(match) { m_match = match; }
	virtual Match *Clone() const { return new ClotMatch(*this); }
	virtual bool Test(AlpoSprite *, int) const;
};

// outside the class: it stands behind the destructor in the exe, as in all seven tests of this kind
inline bool ClotMatch::Test(AlpoSprite *sprite, int) const { return sprite->GetIsClot(); }

#endif
