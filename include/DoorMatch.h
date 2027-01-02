// Matches doors. Name of the class and its functions true.
#ifndef DOORMATCH_H
#define DOORMATCH_H

#include "AlpoSprite.h"

class DoorMatch : public Match {
public:
	DoorMatch(const EMatch match) : Match(match) { m_match = match; }
	virtual Match *Clone() const { return new DoorMatch(*this); }
	virtual bool Test(AlpoSprite *, int) const;
};

// outside the class: it stands behind the destructor in the exe, as in all seven tests of this kind
inline bool DoorMatch::Test(AlpoSprite *sprite, int) const { return sprite->GetAdjValue((EAdj)0) == 2; }

class Sprite_Door;

// One of the doors. That it stands in a header is proven: inline in the exe, objects 101 and 124 have it.
inline Sprite_Door *GetDoor()
{
	pfvector<Sprite_Door *, const char *> doors;
	if (GetAlpoList(doors, DoorMatch(eMatchAll), 2) > 0)
		return doors[Random() % doors.GetSize()];
	return 0;
}

#endif
