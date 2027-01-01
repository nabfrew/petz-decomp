// What two sprites have to do with each other.
// Names of functions and types true, of fields guessed; m_xxxx: its place, use not known.
#ifndef INTERACTIONTOKEN_H
#define INTERACTIONTOKEN_H

#include "XDLink.h"

class AlpoSprite;

class InteractionToken {
public:
	virtual ~InteractionToken() { }	// 0x000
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
