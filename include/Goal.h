// What a pet may want to do: one class per goal. Names of classes and functions true, of fields guessed.
#ifndef GOAL_H
#define GOAL_H

#include "Sprites.h"
#include "State.h"
#include "BehaviorToken.h"

class Goal : public XDownloadBase {
public:
	Goal();
	Goal(short number, const char *name, bool flag, unsigned long pack);
	Goal(const Goal &other);
	virtual ~Goal();
	virtual void Execute(CharacterSprite &, GoalToken &);
	virtual Goal *Clone() const;
	virtual int Filter(CharacterSprite &, GoalSearchContext, EventName, int &, XTSmartPtr<AlpoSprite *> &, XTSmartPtr<AlpoSprite *> &, int &, int &, int &);

	bool operator==(const Goal &other) const
	{
		return m_pack == other.m_pack && m_number == other.m_number;
	}
	const int GetRegistryIndex() const { return m_registryIndex; }
	void SetRegistryIndex(int index) { m_registryIndex = index; }	// this and the following: guessed names
	const char *GetName() const { return m_name; }
	short GetNumber() const { return m_number; }
	unsigned long GetPack() const { return m_pack; }	// guessed name
	bool IsBusy() const { return m_17; }
	bool IsAlignment() const { return m_14; }	// guessed after IsPetInAnAlignmentGoal
	bool IsWithoutPause() const { return m_15; }	// guessed, by MaybeAddPauseGoal
	bool IsResumed() const { return m_16; }		// kept when another goal takes its place

protected:
	int m_08, m_0c, m_10;
	bool m_14, m_15, m_16, m_17, m_18;
	bool m_19;			// 0x19
	bool m_forNewborn;		// 0x1a
	bool m_forInfant;		// 0x1b
	const char *m_name;		// 0x1c
	int m_registryIndex;		// 0x20
	unsigned long m_pack;		// 0x24
	short m_number;			// 0x28
};

#define GOAL(NAME)									\
	class NAME : public Goal {							\
	public:										\
		NAME();									\
		NAME(const NAME &other);						\
		virtual ~NAME() {}							\
		virtual void Execute(CharacterSprite &, GoalToken &);			\
		virtual Goal *Clone() const { return new NAME(*this); }			\
		virtual int Filter(CharacterSprite &, GoalSearchContext, EventName, int &,	\
			XTSmartPtr<AlpoSprite *> &, XTSmartPtr<AlpoSprite *> &, int &, int &, int &);	\
		static const char *c_goalName;						\
	}

#endif
