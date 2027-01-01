// What a pet connects a feeling with: a list of numbers, and for some the sprite or goal it belongs to.
// Names of classes and functions true, of fields guessed.
#ifndef ASSOCIATIONKEY_H
#define ASSOCIATIONKEY_H

#include "PfVector.h"
#include "XGUID.h"

template <class T> class XTSmartPtr;
class AlpoSprite;

class SpriteIdentifier {
public:
	SpriteIdentifier();
	SpriteIdentifier(const XGUID &guid, short classID);
	SpriteIdentifier(const XTSmartPtr<AlpoSprite *> &sprite);
	SpriteIdentifier(const SpriteIdentifier &other);
	~SpriteIdentifier() {}
	SpriteIdentifier &operator=(const SpriteIdentifier &other);
	bool operator==(const SpriteIdentifier &other) const;
	void StreamOut(ostream &) const;
	void StreamIn(istream &);

	XGUID m_guid;
	short m_id;		// 0x10
};

class AssociationKey {
public:
	AssociationKey();
	AssociationKey(const AssociationKey &);
	virtual ~AssociationKey();
	AssociationKey &operator=(const AssociationKey &);
	bool FindIntersection(const AssociationKey &, int &) const;
	void StreamOut(ostream &) const;
	void StreamIn(istream &);

	// pfvector_safe or pfvector_unsafe: the assignment is one step deeper than that of pfvector, proven by
	// the two calls of max in ?_copy@?$pfvector_base@VGoalKey@@
	pfvector_safe<int> m_numbers;	// 0x4
};

class SpriteKey : public AssociationKey {
public:
	SpriteKey();
	SpriteKey(const SpriteIdentifier &);
	SpriteKey(const SpriteKey &);
	virtual ~SpriteKey();
	SpriteKey &operator=(const SpriteKey &);
	void StreamOut(ostream &) const;
	void StreamIn(istream &);

	SpriteIdentifier m_sprite;	// 0x10
};

class GoalKey : public AssociationKey {
public:
	GoalKey();
	GoalKey(short);
	GoalKey(const GoalKey &);
	virtual ~GoalKey();
	GoalKey &operator=(const GoalKey &);
	void StreamOut(ostream &) const;
	void StreamIn(istream &);

	short m_goal;		// 0x10
};

#endif
