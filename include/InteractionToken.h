// What two sprites have to do with each other.
// Names of functions and types true, of fields guessed; m_xxxx: its place, use not known.
#ifndef INTERACTIONTOKEN_H
#define INTERACTIONTOKEN_H

#include "XDLink.h"

class AlpoSprite;

// A check that is switched off, as PFVECTOR_ASSERT in PfVector.h: no code, 2 nodes for the inliner. Measured over the
// whole program: three here win 14 functions in five objects, two win 3, four lose six (docs/compiler_habits.md).
// Guessed: that they are checks, the name, that it is three small ones and not one of 6 nodes, and what is checked.
#define TOKEN_ASSERT(condition) ((void)0)

class InteractionToken {
public:
	virtual ~InteractionToken()	// 0x000
	{
		TOKEN_ASSERT(m_index >= 0);
		TOKEN_ASSERT(m_first);
		TOKEN_ASSERT(m_second);
	}
	virtual void Initialize();	// 0x004
	InteractionToken();
	InteractionToken(int, XTSmartPtr<AlpoSprite *>, XTSmartPtr<AlpoSprite *>);
	InteractionToken(const InteractionToken &);
	InteractionToken &operator=(const InteractionToken &);
	bool operator==(const InteractionToken &) const;

	int m_index;	// 0x0004
	XTSmartPtr<AlpoSprite *> m_first;	// 0x0008
	XTSmartPtr<AlpoSprite *> m_second;	// 0x0018
};

class EventToken : public InteractionToken {
public:
	EventToken();
	virtual ~EventToken() { }
	EventToken(int, XTSmartPtr<AlpoSprite *>, XTSmartPtr<AlpoSprite *>);
	EventToken(const EventToken &);
	bool IsValid() const;
	EventToken &operator=(const EventToken &);
	bool operator==(const EventToken &) const;
};

#endif
