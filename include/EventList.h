// What has happened to a pet. Names of the classes true.
#ifndef EVENTLIST_H
#define EVENTLIST_H

#include "PfVector.h"
#include "InteractionToken.h"

class PetSprite;

class EventList {
public:
	void PushEvent(PetSprite &, const EventToken &);
	EventList() : m_0c(false) {}

	pfvector<EventToken, const char *> m_events;	// 0x0000
	bool m_0c;	// 0x000c
};

#endif
