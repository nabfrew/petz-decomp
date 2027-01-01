// The words that pets understand. Names of the classes and functions true, of fields guessed; the names of the concepts
// stand in the exe as texts.
#ifndef CUSTOMDICTIONARY_H
#define CUSTOMDICTIONARY_H

#include "PfVector.h"
#include "VoiceRecWordToken.h"

class PetSprite;

// What is heard: a place in the list of words, from 1000 on the name of an adopted pet, -2 something unknown.
enum VoiceRecWordIndex {	// names of the constants guessed
	eVoiceRecWord_unknown = -2, eVoiceRecWord_none = -1, eVoiceRecWord_firstPetName = 1000, eVoiceRecWord_endPetNames = 10000
};

enum WordConceptIndex {
	eWordConceptIndex_none = -1,	// guessed name
	eWordConceptIndex_generalSound, eWordConceptIndex_myName, eWordConceptIndex_otherName, eWordConceptIndex_positiveFeedback,
	eWordConceptIndex_negativeFeedback, eWordConceptIndex_getAttention, eWordConceptIndex_beQuiet, eWordConceptIndex_comeHere,
	eWordConceptIndex_fetchPrefix, eWordConceptIndex_sit, eWordConceptIndex_rollover, eWordConceptIndex_playDead,
	eWordConceptIndex_hold, eWordConceptIndex_speak, eWordConceptIndex_up, eWordConceptIndex_down,
	eWordConceptIndex_hide, eWordConceptIndex_beg, eWordConceptIndex_userName, eWordConceptIndex_ball,
	eWordConceptIndex_stick, eWordConceptIndex_milkBottle, eWordConceptIndex_tossToy, eWordConceptIndex_foodBowl,
	eWordConceptIndex_brush, eWordConceptIndex_chewMan, eWordConceptIndex_clothes, eWordConceptIndex_shell,
	eWordConceptIndex_future01, eWordConceptIndex_future02, eWordConceptIndex_future03, eWordConceptIndex_future04,
	eWordConceptIndex_future05, eWordConceptIndex_future06, eWordConceptIndex_future07, eWordConceptIndex_future08,
	eWordConceptIndex_future09, eWordConceptIndex_future10, eWordConceptIndex_future11, eWordConceptIndex_future12,
	eWordConceptIndex_future13, eWordConceptIndex_future14, eWordConceptIndex_future15, eWordConceptIndex_future16,
	eWordConceptIndex_future17, eWordConceptIndex_future18, eWordConceptIndex_future19, eWordConceptIndex_future20,
	eWordConceptIndex_future21, eWordConceptIndex_future22, eWordConceptIndex_future23, eWordConceptIndex_future24,
	eWordConceptIndex_future25, eWordConceptIndex_future26, eWordConceptIndex_future27, eWordConceptIndex_future28,
	eWordConceptIndex_future29, eWordConceptIndex_future30, eWordConceptIndex_future31, eWordConceptIndex_future32,
	eWordConceptIndex_future33, eWordConceptIndex_future34, eWordConceptIndex_future35, eWordConceptIndex_future36,
	eWordConceptIndex_future37, eWordConceptIndex_future38, eWordConceptIndex_future39, eWordConceptIndex_future40,
	eWordConceptIndex_future41, eWordConceptIndex_future42, eWordConceptIndex_future43, eWordConceptIndex_future44,
	eWordConceptIndex_future45, eWordConceptIndex_future46, eWordConceptIndex_future47, eWordConceptIndex_future48,
	eWordConceptIndex_future49,
	eWordConceptIndex_count		// guessed name
};

// Words that mean the same, one group of the file.
class DictionaryWordToken {
public:
	DictionaryWordToken();
	virtual ~DictionaryWordToken() {}
	DictionaryWordToken(const DictionaryWordToken &other);
	void Clear();
	DictionaryWordToken &operator=(const DictionaryWordToken &other);
	bool operator==(const DictionaryWordToken &other) const;

	pfvector<VoiceRecWordToken, const char *> m_words;	// 0x04
};

// Everything that can be said for one concept.
class DictionaryConceptToken {
public:
	DictionaryConceptToken();
	virtual ~DictionaryConceptToken() {}
	DictionaryConceptToken(const DictionaryConceptToken &other);
	void Clear();
	DictionaryConceptToken &operator=(const DictionaryConceptToken &other);
	bool operator==(const DictionaryConceptToken &other) const;

	// guessed names; by ParseDictionaryConceptTokenFile, which needs two such calls
	WordConceptIndex GetIndex() const { return m_concept; }
	void SetIndex(WordConceptIndex index) { m_concept = index; }

	WordConceptIndex m_concept;				// 0x04
	pfvector<DictionaryWordToken, const char *> m_groups;	// 0x08
};

class CustomDictionary {
public:
	CustomDictionary() { m_nextWord = 0; }
	int ConstructDictionary();
	void ParseDictionaryConceptTokenFile(char *text);
	const char *WordConceptIndex2String(WordConceptIndex index);
	WordConceptIndex String2WordConceptIndex(const char *text);
	bool GetConcept(WordConceptIndex index, DictionaryConceptToken &concept);
	WordConceptIndex GetConceptForVoiceRecWordIndex(VoiceRecWordIndex word, PetSprite *pet);
	bool IsThisAVoiceRecWordForConcept(VoiceRecWordIndex word, WordConceptIndex index);
	VoiceRecWordToken GetVoiceRecWord(VoiceRecWordIndex word);
	void PrintDictionary();
	void Clear() { m_concepts.SetNull(); }	// guessed name: what ~PetModule does

private:
	pfvector<DictionaryConceptToken, const char *> m_concepts;	// 0x00
	int m_000c;		// 0x0c  never set nor looked at in this file
	int m_nextWord;		// 0x10
	pfvector<char *, const char *> m_allWords;	// 0x14  as the engine gets them
};

extern CustomDictionary g_Dictionary;

#endif
