#include "PetzCommon.h"
#include "XStruct.h"
#include "Sprites.h"
#include "Affinity.h"
#include "Area.h"
#include "PetzMatch.h"
#include "PetzInfo.h"
#include "StochasticsManager.h"
#include "DxSound.h"
#include "XCursor.h"
#include "Filmstrip.h"
#include "CDataFile.h"
#include "ShlGlobals.h"
#include "Personality.h"
#include "DownloadInfo.h"
#include "VoiceRec.h"
#include "PetSprite.h"
#include "XMemory.h"
#include "CustomDictionary.h"

CustomDictionary g_Dictionary;

DictionaryWordToken::DictionaryWordToken()
{
	m_words.SetNull();
}

DictionaryWordToken::DictionaryWordToken(const DictionaryWordToken &other) : m_words(other.m_words)
{
}

void DictionaryWordToken::Clear()
{
	m_words.SetN(0);
}

DictionaryWordToken &DictionaryWordToken::operator=(const DictionaryWordToken &other)
{
	m_words = other.m_words;
	return *this;
}

// The original compares as many bytes as there are words.
bool DictionaryWordToken::operator==(const DictionaryWordToken &other) const
{
	return m_words.m_size == other.m_words.m_size && memcmp(m_words.m_data, other.m_words.m_data, m_words.m_size) == 0;
}

DictionaryConceptToken::DictionaryConceptToken()
{
	m_concept = eWordConceptIndex_none;
	m_groups.SetNull();
}

DictionaryConceptToken::DictionaryConceptToken(const DictionaryConceptToken &other)
	: m_concept(other.m_concept), m_groups(other.m_groups)
{
}

void DictionaryConceptToken::Clear()
{
	m_concept = eWordConceptIndex_none;
	m_groups.SetN(0);
}

DictionaryConceptToken &DictionaryConceptToken::operator=(const DictionaryConceptToken &other)
{
	m_concept = other.m_concept;
	m_groups = other.m_groups;
	return *this;
}

bool DictionaryConceptToken::operator==(const DictionaryConceptToken &other) const
{
	return m_concept == other.m_concept && m_groups.m_size == other.m_groups.m_size &&
		memcmp(m_groups.m_data, other.m_groups.m_data, m_groups.m_size) == 0;
}

// The words of the game and those of downloaded toys, handed to the speech recognition.
int CustomDictionary::ConstructDictionary()
{
	m_concepts.Clear();
	{
		XMemory file;
		file.XLoadFromFile("\\Art\\AutoBuild\\voicerec_global.txt", "rt", 4, true);
		ParseDictionaryConceptTokenFile((char *)file.XLock(false, false));
	}
	for (int i = 0; i < DownloadInfo::s_DownloadedToyz.m_size; i++) {
		LoadInfo &info = DownloadInfo::s_DownloadedToyz[i];
		if (info.m_flags & 0x80) {
			char path[MAX_PATH] = "";
			char name[MAX_PATH] = "";
			HINSTANCE library = g_ShlGlobals->LoadAndCheckLibrary(info.m_displayName, true, -1, -1);
			if (library) {
				XLibraryList *libraries = new XLibraryListSmall(library, 0);
				if (!XDownload::s_GetResourceTag(libraries->GetInstanceList()[0], name, sizeof(name))) {
					SafeDelete(libraries);
				} else {
					sprintf(path, "%s%s\\voicerec_%s%s", "\\Art\\Sprites\\Toyz\\", name, name, ".txt");
					XMemory file(libraries);
					if (file.XLoadFromFile(path, "rt", 4, false) == 14) {
						SafeDelete(libraries);
					} else {
						ParseDictionaryConceptTokenFile((char *)file.XLock(false, false));
						SafeDelete(libraries);
					}
				}
			}
		}
	}
	m_allWords.Clear();
	for (int index = 0; index < m_concepts.m_size; index++)
		for (int j = 0; j < m_concepts[index].m_groups.m_size; j++)
			for (int k = 0; k < m_concepts[index].m_groups[j].m_words.m_size; k++)
				m_allWords.Append(m_concepts[index].m_groups[j].m_words[k].m_word);
	return VoiceRec::self().DefineVocabulary(eVocabCommands, m_allWords);
}

// The next word or quoted text. A semicolon begins a comment, up to the end of the line.
bool getToken(char *&text, char *token)
{
	bool comment = false;
	text--;
	for (;;) {
		switch (*++text) {
		case ' ':
		case ',':
		case '\t':
			continue;
		case ';':
			comment = true;
			continue;
		case '\n':
			comment = false;
			continue;
		default:
			if (comment)
				continue;
			break;
		case 0:
			return false;
		}
		break;
	}
	int length = 0;
	char *at = text;
	bool quoted = *text == '"';
	for (;;) {
		at++;
		length++;
		switch (*at) {
		case ' ':
		case ',':
			if (!quoted)
				goto done;
			break;
		case '"':
			if (!quoted)
				break;
			// A closing quote ends the token just like a tab or newline.
		case '\t':
		case '\n':
		case 0:
			if (quoted) {
				text++;
				length--;
			}
			goto done;
		}
	}
done:
	strncpy(token, text, length);
	token[length] = 0;
	text += length;
	if (quoted)
		text++;
	return true;
}

// A file has the name of a concept, then the words for it in quotes, then an empty text.
void CustomDictionary::ParseDictionaryConceptTokenFile(char *text)
{
	char token[2048];
	char *at = text;
	while (getToken(at, token)) {
		WordConceptIndex index = String2WordConceptIndex(token);
		if (index == eWordConceptIndex_none)
			return;
		DictionaryWordToken group;
		group.Clear();
		while (getToken(at, token)) {
			if (strcmp(token, "") == 0)
				break;
			VoiceRecWordToken word;
			word.Clear();
			word.m_index = (VoiceRecWordIndex)m_nextWord++;
			strcpy(word.m_word, token);
			group.m_words.Append(word);
		}
		int found = -1;
		for (int i = 0; i < m_concepts.GetSize(); i++) {
			if (m_concepts[i].GetIndex() == index) {
				found = i;
				break;
			}
		}
		if (found == -1) {
			DictionaryConceptToken concept;
			concept.SetIndex(index);
			concept.m_groups.Append(group);
			m_concepts.Append(concept);
		} else
			m_concepts[found].m_groups.Append(group);
	}
}

const char *CustomDictionary::WordConceptIndex2String(WordConceptIndex index)
{
	switch (index) {
	case eWordConceptIndex_generalSound:
		return "eWordConceptIndex_generalSound";
	case eWordConceptIndex_myName:
		return "eWordConceptIndex_myName";
	case eWordConceptIndex_otherName:
		return "eWordConceptIndex_otherName";
	case eWordConceptIndex_positiveFeedback:
		return "eWordConceptIndex_positiveFeedback";
	case eWordConceptIndex_negativeFeedback:
		return "eWordConceptIndex_negativeFeedback";
	case eWordConceptIndex_getAttention:
		return "eWordConceptIndex_getAttention";
	case eWordConceptIndex_beQuiet:
		return "eWordConceptIndex_beQuiet";
	case eWordConceptIndex_comeHere:
		return "eWordConceptIndex_comeHere";
	case eWordConceptIndex_fetchPrefix:
		return "eWordConceptIndex_fetchPrefix";
	case eWordConceptIndex_sit:
		return "eWordConceptIndex_sit";
	case eWordConceptIndex_rollover:
		return "eWordConceptIndex_rollover";
	case eWordConceptIndex_playDead:
		return "eWordConceptIndex_playDead";
	case eWordConceptIndex_hold:
		return "eWordConceptIndex_hold";
	case eWordConceptIndex_speak:
		return "eWordConceptIndex_speak";
	case eWordConceptIndex_up:
		return "eWordConceptIndex_up";
	case eWordConceptIndex_down:
		return "eWordConceptIndex_down";
	case eWordConceptIndex_hide:
		return "eWordConceptIndex_hide";
	case eWordConceptIndex_beg:
		return "eWordConceptIndex_beg";
	case eWordConceptIndex_userName:
		return "eWordConceptIndex_userName";
	case eWordConceptIndex_ball:
		return "eWordConceptIndex_ball";
	case eWordConceptIndex_milkBottle:
		return "eWordConceptIndex_milkBottle";
	case eWordConceptIndex_stick:
		return "eWordConceptIndex_stick";
	case eWordConceptIndex_tossToy:
		return "eWordConceptIndex_tossToy";
	case eWordConceptIndex_foodBowl:
		return "eWordConceptIndex_foodBowl";
	case eWordConceptIndex_brush:
		return "eWordConceptIndex_brush";
	case eWordConceptIndex_chewMan:
		return "eWordConceptIndex_chewMan";
	case eWordConceptIndex_clothes:
		return "eWordConceptIndex_clothes";
	case eWordConceptIndex_shell:
		return "eWordConceptIndex_shell";
	case eWordConceptIndex_future01:
		return "eWordConceptIndex_future01";
	case eWordConceptIndex_future02:
		return "eWordConceptIndex_future02";
	case eWordConceptIndex_future03:
		return "eWordConceptIndex_future03";
	case eWordConceptIndex_future04:
		return "eWordConceptIndex_future04";
	case eWordConceptIndex_future05:
		return "eWordConceptIndex_future05";
	case eWordConceptIndex_future06:
		return "eWordConceptIndex_future06";
	case eWordConceptIndex_future07:
		return "eWordConceptIndex_future07";
	case eWordConceptIndex_future08:
		return "eWordConceptIndex_future08";
	case eWordConceptIndex_future09:
		return "eWordConceptIndex_future09";
	case eWordConceptIndex_future10:
		return "eWordConceptIndex_future10";
	case eWordConceptIndex_future11:
		return "eWordConceptIndex_future11";
	case eWordConceptIndex_future12:
		return "eWordConceptIndex_future12";
	case eWordConceptIndex_future13:
		return "eWordConceptIndex_future13";
	case eWordConceptIndex_future14:
		return "eWordConceptIndex_future14";
	case eWordConceptIndex_future15:
		return "eWordConceptIndex_future15";
	case eWordConceptIndex_future16:
		return "eWordConceptIndex_future16";
	case eWordConceptIndex_future17:
		return "eWordConceptIndex_future17";
	case eWordConceptIndex_future18:
		return "eWordConceptIndex_future18";
	case eWordConceptIndex_future19:
		return "eWordConceptIndex_future19";
	case eWordConceptIndex_future20:
		return "eWordConceptIndex_future20";
	case eWordConceptIndex_future21:
		return "eWordConceptIndex_future21";
	case eWordConceptIndex_future22:
		return "eWordConceptIndex_future22";
	case eWordConceptIndex_future23:
		return "eWordConceptIndex_future23";
	case eWordConceptIndex_future24:
		return "eWordConceptIndex_future24";
	case eWordConceptIndex_future25:
		return "eWordConceptIndex_future25";
	case eWordConceptIndex_future26:
		return "eWordConceptIndex_future26";
	case eWordConceptIndex_future27:
		return "eWordConceptIndex_future27";
	case eWordConceptIndex_future28:
		return "eWordConceptIndex_future28";
	case eWordConceptIndex_future29:
		return "eWordConceptIndex_future29";
	case eWordConceptIndex_future30:
		return "eWordConceptIndex_future30";
	case eWordConceptIndex_future31:
		return "eWordConceptIndex_future31";
	case eWordConceptIndex_future32:
		return "eWordConceptIndex_future32";
	case eWordConceptIndex_future33:
		return "eWordConceptIndex_future33";
	case eWordConceptIndex_future34:
		return "eWordConceptIndex_future34";
	case eWordConceptIndex_future35:
		return "eWordConceptIndex_future35";
	case eWordConceptIndex_future36:
		return "eWordConceptIndex_future36";
	case eWordConceptIndex_future37:
		return "eWordConceptIndex_future37";
	case eWordConceptIndex_future38:
		return "eWordConceptIndex_future38";
	case eWordConceptIndex_future39:
		return "eWordConceptIndex_future39";
	case eWordConceptIndex_future40:
		return "eWordConceptIndex_future40";
	case eWordConceptIndex_future41:
		return "eWordConceptIndex_future41";
	case eWordConceptIndex_future42:
		return "eWordConceptIndex_future42";
	case eWordConceptIndex_future43:
		return "eWordConceptIndex_future43";
	case eWordConceptIndex_future44:
		return "eWordConceptIndex_future44";
	case eWordConceptIndex_future45:
		return "eWordConceptIndex_future45";
	case eWordConceptIndex_future46:
		return "eWordConceptIndex_future46";
	case eWordConceptIndex_future47:
		return "eWordConceptIndex_future47";
	case eWordConceptIndex_future48:
		return "eWordConceptIndex_future48";
	case eWordConceptIndex_future49:
		return "eWordConceptIndex_future49";
	}
	return 0;
}

WordConceptIndex CustomDictionary::String2WordConceptIndex(const char *text)
{
	for (int i = 0; i < eWordConceptIndex_count; i++)
		if (strcmp(text, WordConceptIndex2String((WordConceptIndex)i)) == 0)
			return (WordConceptIndex)i;
	return eWordConceptIndex_none;
}

bool CustomDictionary::GetConcept(WordConceptIndex index, DictionaryConceptToken &concept)
{
	for (int i = 0; i < m_concepts.m_size; i++) {
		if (index == m_concepts[i].m_concept) {
			concept = m_concepts[i];
			return true;
		}
	}
	return false;
}

WordConceptIndex CustomDictionary::GetConceptForVoiceRecWordIndex(VoiceRecWordIndex word, PetSprite *pet)
{
	if (word == eVoiceRecWord_unknown)
		return eWordConceptIndex_generalSound;
	if (word >= eVoiceRecWord_firstPetName && word < eVoiceRecWord_endPetNames)
		return strcmp(PetzInfo::s_AdoptedPetLoadInfo[word - eVoiceRecWord_firstPetName].m_file, pet->m_loadInfo.m_file) == 0 ?
			eWordConceptIndex_myName : eWordConceptIndex_otherName;
	for (int i = 0; i < m_concepts.m_size; i++)
		for (int j = 0; j < m_concepts[i].m_groups.m_size; j++)
			for (int k = 0; k < m_concepts[i].m_groups[j].m_words.m_size; k++)
				if (m_concepts[i].m_groups[j].m_words[k].m_index == word)
					return m_concepts[i].m_concept;
	return eWordConceptIndex_none;
}

bool CustomDictionary::IsThisAVoiceRecWordForConcept(VoiceRecWordIndex word, WordConceptIndex index)
{
	DictionaryConceptToken concept;
	if (!GetConcept(index, concept))
		return false;
	for (int i = 0; i < concept.m_groups.GetSize(); i++)
		for (int j = 0; j < concept.m_groups[i].m_words.m_size; j++)
			if (concept.m_groups[i].m_words[j].m_index == word)
				return true;
	return false;
}

VoiceRecWordToken CustomDictionary::GetVoiceRecWord(VoiceRecWordIndex word)
{
	if (word >= eVoiceRecWord_firstPetName && word < eVoiceRecWord_endPetNames) {
		VoiceRecWordToken name;
		name.m_index = word;
		strcpy(name.m_word, PetzInfo::s_AdoptedPetLoadInfo[word - eVoiceRecWord_firstPetName].m_file);
		return name;
	}
	for (int i = 0; i < m_concepts.m_size; i++)
		for (int j = 0; j < m_concepts[i].m_groups.m_size; j++)
			for (int k = 0; k < m_concepts[i].m_groups[j].m_words.m_size; k++)
				if (m_concepts[i].m_groups[j].m_words[k].m_index == word)
					return m_concepts[i].m_groups[j].m_words[k];
	VoiceRecWordToken none;
	return none;
}

// Empty in the release build.
void CustomDictionary::PrintDictionary()
{
}
