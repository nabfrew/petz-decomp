// Names for numbers, kept by a sprite. Names of classes and functions true, of fields guessed.
#ifndef STOCHASTICSMANAGER_H
#define STOCHASTICSMANAGER_H

#include "PfVector.h"

struct LabelType {
	char *m_name;	// 0x0
	int m_value;	// 0x4
};

class StochasticsManager {
public:
	StochasticsManager();
	virtual ~StochasticsManager();
	virtual void InitStochasticsManager();
	virtual bool RegisterLabel(const char *, int);
	virtual char *GetLabelString(int);
	virtual int GetLabelValue(const char *);
	virtual int GetAllLabelStrings(pfvector<char *, const char *> &);
	virtual bool SetLabelString(int, const char *);
	virtual bool SetLabelValue(int, int);
	virtual int FindLabelByName(const char *);

	pfvector_unsafe<LabelType *> m_labels;	// 0x4
};

#endif
