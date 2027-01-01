// What a goal, a plan and a request know while they run. That these share a header is guessed.
#ifndef BEHAVIORTOKEN_H
#define BEHAVIORTOKEN_H

#include "Sprites.h"
#include "InteractionToken.h"

// Names of the classes and functions true (PlanVariablesType too), of fields guessed.
class BehaviorToken : public InteractionToken {
public:
	BehaviorToken();
	BehaviorToken(int index, XTSmartPtr<AlpoSprite *> first, XTSmartPtr<AlpoSprite *> second, int a, int b, int c);
	BehaviorToken(const BehaviorToken &other);
	virtual ~BehaviorToken() {}
	virtual void Initialize();
	BehaviorToken &operator=(const BehaviorToken &other);

	int m_28, m_2c, m_30;
};

struct PlanVariablesType {	// 0x50 in the token
	int m_50, m_54;
	int m_tries;			// 0x58
	int m_5c, m_60, m_64, m_68;
	bool m_6c, m_6d, m_6e;
	XTPoint<int> m_70;
	XTPoint<int> m_78;
	XTPoint<int> m_80;	// 0x80
	XTPoint<int> m_88;	// 0x88
	XTRect<int, long> m_90;
	XTRect<int, long> m_place;	// 0xa0  where the other one was
	int m_b0, m_b4, m_b8;
	EdgeName m_edge;		// 0xbc
	XTSmartPtr<Ledge *> m_c0;
	XTSmartPtr<Ledge *> m_d0;
	int m_e0;
	XTSmartPtr<AlpoSprite *> m_e4;
};

class PlanToken : public BehaviorToken {
public:
	PlanToken();
	PlanToken(int index, XTSmartPtr<AlpoSprite *> first, XTSmartPtr<AlpoSprite *> second, int a, int b, int c);
	PlanToken(const PlanToken &other);
	virtual ~PlanToken() {}
	virtual void Initialize();
	void InternalInitialize();
	PlanToken &operator=(const PlanToken &other);

	// guessed names; that two of them are functions in place is proven by what the inliner has left for the rest
	bool IsStepRunning() const { return m_step % 4 == 1; }
	bool IsStepDone() const { return m_step % 4 == 2; }
	bool IsStepFailed() const { return m_step % 4 == 3; }

	int m_state;			// 0x34  0: new, 1: running, 5: to be updated
	int m_step;			// 0x38
	int m_3c, m_40, m_44, m_48, m_4c;
	PlanVariablesType m_vars;	// 0x50
};

class GoalRequestToken : public BehaviorToken {
public:
	GoalRequestToken();
	GoalRequestToken(int weight, int index, int priority, XTSmartPtr<AlpoSprite *> first, XTSmartPtr<AlpoSprite *> second, int a, int b, int c);
	GoalRequestToken(const GoalRequestToken &other);
	virtual ~GoalRequestToken() {}
	virtual void Initialize();
	void InternalInitialize();
	GoalRequestToken &operator=(const GoalRequestToken &other);

	int m_weight;			// 0x34  how likely it is chosen
	int m_priority;			// 0x38
};

class GoalToken : public BehaviorToken {
public:
	GoalToken();
	GoalToken(int, int, XTSmartPtr<AlpoSprite *> first, XTSmartPtr<AlpoSprite *> second, int a, int b, int c);
	GoalToken(const GoalRequestToken &request);
	GoalToken(const GoalToken &other);
	virtual ~GoalToken() {}
	virtual void Initialize();
	void InternalInitialize();
	GoalToken &operator=(const GoalToken &other);

	int m_34, m_38, m_3c;
	PlanToken m_plan;		// 0x40
	int m_134;
	bool m_138, m_139;
	int m_13c;
};

#endif
