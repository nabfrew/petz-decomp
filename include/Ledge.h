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
	// guessed name: the sprite is told when the ledge moves; the same steps stand in place in the objects 75 and 86
	void AddInterested(AlpoSprite *sprite)
	{
		for (int i = 0; i < m_interested.GetSize(); i++)
			if (m_interested[i] == sprite)
				return;
		m_interested.Append(sprite);
	}

	XTRect<int, long> m_bounds;	// 0x000c
	pfvector<XTSmartPtr<AlpoSprite *>, const char *> m_interested;	// 0x001c  to be told when it moves
	bool m_28;	// 0x0028
	bool m_petsAllowed;	// 0x0029
	int m_2c;	// 0x002c  guessed: how many pets stand on it
};

#endif
