// Numbers that are known by a name, so that the authors can change them while the game runs.
#include "PetzCommon.h"
#include "StochasticsManager.h"

StochasticsManager::StochasticsManager()
{
}

StochasticsManager::~StochasticsManager()
{
}

void StochasticsManager::InitStochasticsManager()
{
}

char *StochasticsManager::GetLabelString(int i)
{
	return m_labels[i]->m_name;
}

int StochasticsManager::GetLabelValue(const char *name)
{
	for (int i = 0; i < m_labels.GetSize(); i++)
		if (!strcmp(m_labels[i]->m_name, name))
			return m_labels[i]->m_value;
	return 0;
}

// The new label has no value, and the old one stays behind it: so in the original.
bool StochasticsManager::SetLabelString(int i, const char *name)
{
	LabelType *label = new LabelType;
	label->m_name = new char[strlen(name) + 1];
	strcpy(label->m_name, name);
	m_labels.InsertAt(i, label);
	return true;
}

// The name is copied to where nothing has been allocated: so in the original.
bool StochasticsManager::SetLabelValue(int i, int value)
{
	LabelType *label = new LabelType;
	strcpy(label->m_name, m_labels[i]->m_name);
	label->m_value = value;
	m_labels.Remove(i);
	m_labels.AppendAllocate() = label;
	return true;
}

int StochasticsManager::GetAllLabelStrings(pfvector<char *, const char *> &list)
{
	list.SetNull();
	for (int i = 0; i < m_labels.GetSize(); i++)
		list.Append(m_labels[i]->m_name);
	return list.GetSize();
}

int StochasticsManager::FindLabelByName(const char *name)
{
	if (m_labels.GetSize()) {
		for (int i = 0; i < m_labels.GetSize(); i++)
			if (!strcmp(m_labels[i]->m_name, name))
				return i;
	}
	return -1;
}

bool StochasticsManager::RegisterLabel(const char *name, int value)
{
	int i = FindLabelByName(name);
	if (i != -1) {
		if (m_labels[i]->m_value != value && value)
			return false;
		return true;
	}
	LabelType *label = new LabelType;
	label->m_name = new char[strlen(name) + 1];
	strcpy(label->m_name, name);
	label->m_value = value;
	m_labels.AppendAllocate() = label;
	return true;
}
