// A place to stand on, such as a shelf.
// Names of functions and types true, of fields guessed; m_xxxx: its place, use not known.
#ifndef LEDGE_H
#define LEDGE_H

#include "PfVector.h"
#include "XPoint.h"
#include "XDLink.h"

class AlpoSprite;

class Ledge : public XSmartObject {
public:
	Ledge(const XTRect<int, long> &, bool, bool);
	void SetPetsAllowed(bool);
	const XTRect<int, long> &SetBounds(const XTRect<int, long> &);
	void NotifyInterestedSprites() const;
	const XTRect<int, long> &GetRect() const { return m_bounds; }	// guessed name

	XTRect<int, long> m_bounds;	// 0x000c
	pfvector<XTSmartPtr<AlpoSprite *>, const char *> m_interested;	// 0x001c  to be told when it moves
	bool m_28;	// 0x0028
	bool m_petsAllowed;	// 0x0029
	int m_2c;	// 0x002c  guessed: how many pets stand on it
};

#endif
