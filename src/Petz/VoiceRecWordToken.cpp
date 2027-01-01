// A word as the recognition of speech gives it.
#include "PetzCommon.h"
#include "XStruct.h"
#include "VoiceRecWordToken.h"

VoiceRecWordToken::VoiceRecWordToken()
{
	m_index = (VoiceRecWordIndex)-1;
	m_word[0] = 0;
}

VoiceRecWordToken::VoiceRecWordToken(VoiceRecWordIndex index) : m_index(index)
{
	m_word[0] = 0;
}

VoiceRecWordToken::VoiceRecWordToken(const VoiceRecWordToken &other) : m_index(other.m_index)
{
	strcpy(m_word, other.m_word);
}

VoiceRecWordToken &VoiceRecWordToken::operator=(const VoiceRecWordToken &other)
{
	m_index = other.m_index;
	strcpy(m_word, other.m_word);
	return *this;
}

bool VoiceRecWordToken::operator==(const VoiceRecWordToken &other) const
{
	return m_index == other.m_index && strcmp(m_word, other.m_word) == 0;
}

void VoiceRecWordToken::Clear()
{
	m_index = (VoiceRecWordIndex)-1;
	m_word[0] = 0;
}
