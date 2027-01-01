// How long it is ago that something happened to a pet, and how much it is wanted again.
// The name of the file is guessed.
#include "PetzCommon.h"
#include "Sprites.h"
#include "Affinity.h"
#include "DramaManager.h"
#include "PetSprite.h"
#include "ShlGlobals.h"

DramaVariableToken::DramaVariableToken()
{
	m_kind = -1;
	m_times.SetNull();
	m_period = 60;
}

DramaVariableToken::DramaVariableToken(const DramaVariableToken &other)
	: m_kind(other.m_kind), m_times(other.m_times), m_period(other.m_period)
{
}

DramaVariableToken &DramaVariableToken::operator=(const DramaVariableToken &other)
{
	m_kind = other.m_kind;
	m_times = other.m_times;
	m_period = other.m_period;
	return *this;
}

bool DramaVariableToken::operator==(const DramaVariableToken &other) const
{
	return m_kind == other.m_kind && m_times == other.m_times && m_period == other.m_period;
}

void DramaVariableToken::Clear()
{
	m_kind = -1;
	m_times.SetNull();
	m_period = 60;
}

void DramaVariableToken::SetJustOccured()
{
	if (m_times.GetSize() == 0) {
		// the field is a long in the original, ShlGlobals.h has an int yet
		m_times.Append(g_ShlGlobals->m_360);
		return;
	}
	for (int i = m_times.GetSize() - 1; i >= 0; i--) {
		if (i == m_times.GetSize() - 1) {
			long last = m_times[i];
			if (TooOldToCareAnymore(last))
				continue;
			m_times.Append(last);
		}
		if (i > 0)
			m_times[i] = m_times[i - 1];
	}
	m_times[0] = g_ShlGlobals->m_360;
}

long DramaVariableToken::GetMostRecentOccurance()
{
	return m_times[0];
}

int DramaVariableToken::GetNumTimesOccuredInLastPeriod()
{
	int count = 0;
	for (int i = 0; i < m_times.GetSize(); i++)
		if (g_ShlGlobals->m_360 - m_times[i] < m_period * 14)
			count++;
	return count;
}

// 100: not at all in the last period, 0: often enough
int DramaVariableToken::GetUrgencyOfOccuring()
{
	if (m_times.GetSize() == 0)
		return 100;
	int wanted = rand2(m_fewest, m_most);
	int count = GetNumTimesOccuredInLastPeriod();
	if (count >= wanted)
		return 0;
	return (wanted - count) * 100 / wanted;
}

bool DramaVariableToken::TooOldToCareAnymore(long time)
{
	return g_ShlGlobals->m_360 - time > m_period * 28;
}

bool DramaManager::GetDramaVariableToken(DramaVariableIndex index, DramaVariableToken &token)
{
	if (index >= 0 && index < m_variables.GetSize()) {
		token = m_variables[index];
		return true;
	}
	return false;
}

int DramaManager::GetUrgencyOfOccuring(DramaVariableIndex index)
{
	return m_variables[index].GetUrgencyOfOccuring();
}

void DramaManager::SetJustOccured(DramaVariableIndex index)
{
	m_variables[index].SetJustOccured();
}

void PetSprite::InitDramaManager()
{
	DramaVariableToken token;
	for (int i = 0; i < 3; i++) {
		token.Init(i);
		m_drama.m_variables.Append(token);
	}
	m_drama.m_variables[0].m_period = 30;
	m_drama.m_variables[0].m_fewest = 1;
	m_drama.m_variables[0].m_most = 4;
	m_drama.m_variables[1].m_period = 240;
	m_drama.m_variables[1].m_fewest = 5;
	m_drama.m_variables[1].m_most = 8;
	m_drama.m_variables[2].m_period = 60;
	m_drama.m_variables[2].m_fewest = 0;
	m_drama.m_variables[2].m_most = 1;
}
