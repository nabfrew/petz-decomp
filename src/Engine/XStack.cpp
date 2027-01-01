#include "PetzCommon.h"
#include "Stack.h"
#include <stdlib.h>
#include <string.h>

#define COMMAND_RAND 0x4000002f

Stack::Stack()
{
	m_now.m_second = m_now.m_first = -1;
	m_now.m_max = m_now.m_position = m_now.m_size = 0;
	m_now.itsSavedPtrCount = 0;
	m_now.m_elements = 0;
	m_saved = 0;
	for (int i = 0; i < 10; i++) {
		m_states[i] = 0;
		m_savedElements[i] = 0;
	}
}

Stack::~Stack()
{
	for (int i = 0; i < m_saved; i++) {
		SafeDelete(m_states[i]);
		SafeDelete(m_savedElements[i]);
	}
	if (m_now.itsSavedPtrCount)
		cprintf(16, "###WARNING:  Deleting stack object with itsSavedPtrCount = %d (nonzero)", m_now.itsSavedPtrCount);
	SafeDelete(m_now.m_elements);
}

void Stack::InitStack(int max)
{
	m_now.m_elements = new long[max];
	m_now.m_max = max;
}

void Stack::Skip(int count)
{
	for (int i = 0; i < count; i++) {
		if (m_now.m_elements[m_now.m_position++] == COMMAND_RAND)
			m_now.m_position += 2;
	}
}

long Stack::ResolveRand()
{
	m_now.m_position++;
	int low = m_now.m_elements[m_now.m_position++];
	int high = m_now.m_elements[m_now.m_position++];
	int range = high - low + 1;
	if (range < 0)
		return (rand() >> 2) % range + high;
	if (range < 1)
		range = 1;
	return (rand() >> 2) % range + low;
}

void Stack::Compress()
{
	if (m_now.m_position) {
		long *to = m_now.m_elements, *from = &m_now.m_elements[m_now.m_position];
		for (int i = m_now.m_size - m_now.m_position; i > 0; i--)
			*to++ = *from++;
		m_now.m_size -= m_now.m_position;
		m_now.m_position = 0;
	}
}

void Stack::SaveState()
{
	m_states[m_saved] = new StackState;
	*m_states[m_saved] = m_now;
	m_savedElements[m_saved] = new long[m_now.m_size];
	memcpy(m_savedElements[m_saved], m_now.m_elements, m_now.m_size * sizeof(long));
	m_saved++;
}

void Stack::RestoreState()
{
	m_saved--;
	StackState &now = m_now;
	now = *m_states[m_saved];
	SafeDelete(m_states[m_saved]);
	memcpy(m_now.m_elements, m_savedElements[m_saved], m_now.m_size * sizeof(long));
	SafeDelete(m_savedElements[m_saved]);
}

void Stack::InsertElement(long value, int at)
{
	memmove(&m_now.m_elements[at + 1], &m_now.m_elements[at], (m_now.m_size - at) * sizeof(long));
	m_now.m_size++;
	m_now.m_elements[at] = value;
}
