#include "PetzCommon.h"
#include "XStruct.h"
#include "XStateMachine.h"

StateMachine::StateMachine()
{
	m_names = 0;
	m_nameOffsets = 0;
	m_isNew = false;
	m_isLeaving = false;
	m_state = 0;
	memset(m_history, 0, sizeof(m_history));
}

StateMachine::~StateMachine()
{
	if (m_names)
		delete m_names;
	if (m_nameOffsets)
		delete m_nameOffsets;
}

void StateMachine::BaseNewState(int state)
{
	int i;
	if (m_names) {
		m_names->XUnlock();
		m_nameOffsets->XUnlock();
	}
	if (m_isNew) {
		m_isNew = false;
		m_isLeaving = true;
		m_nextState = state;
		Dispatch(false, true);
		m_isLeaving = false;
		m_isNew = true;
		for (i = 9; i > 0; i--)
			m_history[i] = m_history[i - 1];
		int &last = m_history[0];
		last = state;
		m_state = state;
		Dispatch(m_isNew, m_isLeaving);
		m_isNew = false;
	} else {
		m_isLeaving = true;
		m_nextState = state;
		Dispatch(false, true);
		m_isLeaving = false;
		for (i = 9; i > 0; i--)
			m_history[i] = m_history[i - 1];
		m_history[0] = state;
		m_stateTime = GetTicks();
		m_state = state;
		m_isNew = true;
		Dispatch(true, m_isLeaving);
		m_isNew = false;
	}
}

void StateMachine::UpdateState()
{
	Dispatch(m_isNew, m_isLeaving);
}

void StateMachine::Dispatch(bool, bool)
{
}

void StateMachine::LoadStateNames(int id, int count)
{
	char *names, *name;
	try {
		m_names = new XMemory;
		m_names->XLoadResource("STBL", id, 0, true);
		names = name = (char *)m_names->XLock(false, false);
	} catch (ErrorType) {
		dprintf(">>>NOTE: State tables not loaded");
		XApex::ClearError();
		SafeDelete(m_names);
		return;
	}
	m_nameOffsets = new XMemory;
	m_nameOffsets->XAllocate(count * sizeof(int), true);
	int *offsets = (int *)m_nameOffsets->XLock(false, false);
	offsets[0] = 0;
	for (int i = 1; i < count; i++) {
		int length = strlen(names + offsets[i - 1]) + 1;
		if (length == 1)
			break;
		name += length;
		offsets[i] = offsets[i - 1] + length;
	}
	m_names->XUnlock();
	m_nameOffsets->XUnlock();
}

int StateMachine::GetCurState()
{
	return m_state;
}

int StateMachine::GetNextState()
{
	return m_nextState;
}
