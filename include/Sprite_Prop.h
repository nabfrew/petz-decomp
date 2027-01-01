// A thing of the scenery that moves now and then, maybe only while others are there or away. Names of the class and
// functions true, of fields and values guessed.
#ifndef SPRITE_PROP_H
#define SPRITE_PROP_H

#include "AlpoSprite.h"

enum EPropNeed {
	eBlockedBy,		// does not start while the other one is there
	eSendsAway,		// sends the other one away when it starts
	eStartsToo		// starts the other one as well
};

class Sprite_Prop : public AlpoSprite {
public:
	Sprite_Prop();
	virtual short GetClassID() const { return 209; }
	virtual void InitProp(short id, const XLibraryList *libraries, const char *filmstrip, int groups, bool isWaiting,
		int minWait, int waitRange);	// 0x2dc
	virtual void RunUpdate();
	virtual void Start(int groups);	// 0x2e0
	virtual void Reset();	// 0x2e4
	virtual Sprite_Prop &AddDependency(Sprite_Prop &prop, EPropNeed need);	// 0x2e8
	virtual Sprite_Prop &RemDependency(Sprite_Prop &prop);	// 0x2ec

private:
	int m_groups;		// 0x3c68  of pictures in the file: PropA, PropB and so on
	bool m_isWaiting;	// 0x3c6c  a group to come, a pause, a group to go
	int m_minWait;		// 0x3c70
	int m_waitRange;	// 0x3c74
	int m_group;		// 0x3c78  the one it came with
	int m_wait;		// 0x3c7c
	bool m_isLeaving;	// 0x3c80  the last group runs
	pfvector_safe<XTSmartPtr<Sprite_Prop *> > m_blockers;	// 0x3c84
	pfvector_safe<XTSmartPtr<Sprite_Prop *> > m_sentAway;	// 0x3c90
	pfvector_safe<XTSmartPtr<Sprite_Prop *> > m_starters;	// 0x3c9c
};

#endif
