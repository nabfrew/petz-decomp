// A word as the recognition of speech gives it: its number and how it is spelt.
// Names of functions and types true, of fields guessed.
#ifndef VOICERECWORDTOKEN_H
#define VOICERECWORDTOKEN_H

enum VoiceRecWordIndex;

class VoiceRecWordToken {
public:
	virtual ~VoiceRecWordToken() { }
	VoiceRecWordToken();
	VoiceRecWordToken(VoiceRecWordIndex index);
	VoiceRecWordToken(const VoiceRecWordToken &other);
	VoiceRecWordToken &operator=(const VoiceRecWordToken &other);
	bool operator==(const VoiceRecWordToken &other) const;
	void Clear();

	VoiceRecWordIndex m_index;	// 0x04  -1: none
	char m_word[50];	// 0x08  the size is between 49 and 52
};

#endif
