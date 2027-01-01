// What the player has said to a pet. Names of classes and functions true.
#ifndef VOICEPHRASE_H
#define VOICEPHRASE_H

#include "PfVector.h"

enum VoiceRecWordIndex;

class VoicePhraseToken {
public:
	virtual ~VoicePhraseToken() {}	// 0x000
	VoicePhraseToken();
	VoicePhraseToken(VoiceRecWordIndex, long);
	VoicePhraseToken(const VoicePhraseToken &);
	VoicePhraseToken &operator=(const VoicePhraseToken &);
	bool operator==(const VoicePhraseToken &) const;
	void Clear();

	VoiceRecWordIndex m_0004;	// 0x0004  ?
	long m_0008;	// 0x0008  ?
	bool m_000c;	// 0x000c
};

class VoicePhraseHistory {
public:
	void PushPhrase(const VoicePhraseToken &);
	bool GetPhrase(int, VoicePhraseToken &);
	void Remove(int);

	pfvector_unsafe<VoicePhraseToken> m_phrases;	// 0x0000
};

#endif
