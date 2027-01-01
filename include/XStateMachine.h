// Base of everything that has states. Names of functions true, of members guessed.
#ifndef XSTATEMACHINE_H
#define XSTATEMACHINE_H

#include "XMemory.h"

class StateMachine {
public:
	StateMachine();
	virtual ~StateMachine();
	virtual void Dispatch(bool isNew, bool isLeaving);
	virtual int GetCurState();
	virtual int GetNextState();
	virtual void UpdateState();
	virtual void BaseNewState(int state);
	virtual void LoadStateNames(int id, int count);
	virtual void ClearTransitioningFlags() { m_isLeaving = m_isNew = false; }

	int m_state;		// read by GoalRunAwayFromSprite::Execute without a call

protected:
	int m_nextState;
	int m_history[10];
	DWORD m_stateTime;
	XMemory *m_names;
	XMemory *m_nameOffsets;
	bool m_isNew;
	bool m_isLeaving;
};

#endif
