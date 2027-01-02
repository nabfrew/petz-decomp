// class Stack: the working stack of a pet's script machine: numbers and commands in one array, read
// from the front (position). The names of the fields are guessed, those of the functions are true.
#ifndef STACK_H
#define STACK_H

#include "XLibraryList.h"

struct StackState {
	int m_58;			// +0x00  not used here
	int m_savedPositions[10];	// +0x04  the first is never used: see SavePosition
	int itsSavedPtrCount;	// +0x2c  true name, from the warning in ~Stack
	int m_first;			// +0x30  -1: none
	int m_second;			// +0x34
	int m_size;			// +0x38  elements in use
	int m_max;			// +0x3c
	int m_position;			// +0x40
	long *m_elements;		// +0x44
};

// Stack's bases, by its RTTI: DebugStackInfo at 4, and in it DebugInfo (XLibraryList.h) at its start. Neither
// has virtual functions. Whether DebugStackInfo has fields is not known; left empty.
class DebugStackInfo : public DebugInfo {
};

class Stack : public DebugStackInfo {
public:
	Stack();
	virtual ~Stack();
	void InitStack(int max);
	void Skip(int count);
	long ResolveRand();
	void Compress();
	void SaveState();
	void RestoreState();
	void InsertElement(long value, int at);
	// Guessed names. That Reset, Push and GetNext are inline functions, and what each does in which order,
	// is shown by XCursor.cpp: written out there, two or three functions no longer match (GetNext: one). The first three
	// match either way.
	int GetSize() const { return m_now.m_size; }
	int GetPosition() const { return m_now.m_position; }
	bool IsDone() const { return m_now.m_size <= m_now.m_position; }
	void SetSize(int size)	// guessed name
	{
		m_now.m_size = size;
		if (m_now.m_max < m_now.m_size)
			m_now.m_max = m_now.m_size;
	}
	void SetPosition(int position) { m_now.m_position = position; }
	// Guessed names; shown to be inline by ScriptSprite, which writes them out in nine functions. The count goes up
	// before it is used, so the first place stays empty and the tenth would be behind the end.
	void SavePosition() { m_now.m_savedPositions[++m_now.itsSavedPtrCount] = m_now.m_position; }
	void RestorePosition() { m_now.m_position = m_now.m_savedPositions[m_now.itsSavedPtrCount--]; }
	void ForgetPosition() { m_now.itsSavedPtrCount--; }	// guessed name; PopScript, when what was looked at is used
	int GetFirst() const { return m_now.m_first; }
	int GetSecond() const { return m_now.m_second; }
	void SetFirst(int first) { m_now.m_first = first; }
	void SetSecond(int second) { m_now.m_second = second; }
	void Reset() { m_now.m_position = 0; m_now.m_size = 0; }
	void Push(long value) { m_now.m_elements[m_now.m_size++] = value; }
	long GetNext()
	{
		long element;
		if (m_now.m_elements[m_now.m_position] == 0x4000002f)
			element = ResolveRand();
		else {
			element = m_now.m_elements[m_now.m_position];
			m_now.m_position++;
		}
		return element;
	}

private:
	int m_saved;			// 0x04  number of saved states
	StackState *m_states[10];	// 0x08
	long *m_savedElements[10];	// 0x30
	StackState m_now;		// 0x58
	int m_a0;			// not used here; the size 0xa4 is true (new in XCursor::InitCursor and twice more)
};

#endif
