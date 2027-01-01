// How long something has not happened to a pet. Names of classes and functions true.
#ifndef DRAMAMANAGER_H
#define DRAMAMANAGER_H

#include "PfVector.h"

enum DramaVariableIndex;

class DramaVariableToken {
public:
	virtual ~DramaVariableToken() { }	// 0x000
	DramaVariableToken();
	DramaVariableToken(const DramaVariableToken &);
	DramaVariableToken &operator=(const DramaVariableToken &);
	bool operator==(const DramaVariableToken &) const;
	void Clear();
	// guessed: InitDramaManager matches with the two in one function, and only so has it the recorded 6 lines
	void Init(int kind) { Clear(); m_kind = kind; }
	void SetJustOccured();
	long GetMostRecentOccurance();
	int GetNumTimesOccuredInLastPeriod();
	int GetUrgencyOfOccuring();
	bool TooOldToCareAnymore(long);

	int m_kind;	// 0x0004  its own number in the list, -1: none
	pfvector<long, const char *> m_times;	// 0x0008  when it happened, the newest first
	int m_period;	// 0x0014  in seconds
	int m_fewest;	// 0x0018  so often, drawn between these two, it is to happen in a period
	int m_most;	// 0x001c
};

class DramaManager {
public:
	bool GetDramaVariableToken(DramaVariableIndex, DramaVariableToken &);
	int GetUrgencyOfOccuring(DramaVariableIndex);
	void SetJustOccured(DramaVariableIndex);
	DramaManager() { }

	pfvector<DramaVariableToken, const char *> m_variables;	// 0x0000
};

#endif
