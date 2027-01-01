// What a pet has heard from the player, and what it does then.
#include "PetzCommon.h"
#include "XStruct.h"
#include "Sprites.h"
#include "Affinity.h"
#include "Area.h"
#include "CharacterVoiceFocus.h"
#include "CursorSprite.h"
#include "CustomDictionary.h"
#include "GoalManager.h"
#include "PetSprite.h"
#include "ShlGlobals.h"
#include "VoicePhrase.h"

// guessed: pfvector::InsertAt with a check before it. Two checks (or as much else without code) are proven
// by AlpoSprite::RunAlways: the second Insert has GrowSize called, the first in place.
template <class T> inline void Insert(pfvector<T, const char *> &list, int i, const T &item)
{
	PFVECTOR_CHECK(i >= 0);
	PFVECTOR_CHECK(i <= list.m_size);
	list.InsertAt(i, item);
}

VoicePhraseToken::VoicePhraseToken()
{
	m_0004 = eVoiceRecWord_none;
	m_0008 = 0;
	m_000c = false;
}

VoicePhraseToken::VoicePhraseToken(VoiceRecWordIndex word, long frame) : m_0004(word), m_0008(frame)
{
	m_000c = false;
}

VoicePhraseToken::VoicePhraseToken(const VoicePhraseToken &other) : m_0004(other.m_0004), m_0008(other.m_0008), m_000c(other.m_000c)
{
}

VoicePhraseToken &VoicePhraseToken::operator=(const VoicePhraseToken &other)
{
	m_0004 = other.m_0004;
	m_0008 = other.m_0008;
	m_000c = other.m_000c;
	return *this;
}

bool VoicePhraseToken::operator==(const VoicePhraseToken &other) const
{
	return m_0004 == other.m_0004 && m_0008 == other.m_0008 && m_000c == other.m_000c;
}

void VoicePhraseToken::Clear()
{
	m_0004 = eVoiceRecWord_none;
	m_0008 = 0;
	m_000c = false;
}

void VoicePhraseHistory::PushPhrase(const VoicePhraseToken &phrase)
{
	dprintf("new voice phrase %d", phrase.m_0004);
	Insert(m_phrases, 0, phrase);
}

bool VoicePhraseHistory::GetPhrase(int i, VoicePhraseToken &phrase)
{
	if (i >= 0 && i < m_phrases.GetSize()) {
		phrase = m_phrases[i];
		return true;
	}
	phrase.Clear();
	return false;
}

void VoicePhraseHistory::Remove(int i)
{
	if (i >= 0 && i < m_phrases.GetSize())
		m_phrases.Remove(i);
}

void PetSprite::HandleVoiceRecognition()
{
	bool isHandled = false;
	for (int i = m_voicePhrases.m_phrases.GetSize() - 1; i >= 0; i--) {
		if (GetSecondsSinceFrame(m_voicePhrases.m_phrases[i].m_0008) >= 20 && i >= 3)
			m_voicePhrases.Remove(i);
		else if (!m_voicePhrases.m_phrases[i].m_000c) {
			WordConceptIndex concept = g_Dictionary.GetConceptForVoiceRecWordIndex(m_voicePhrases.m_phrases[i].m_0004, this);
			ReactToVoiceInterpretation(concept);
			m_voicePhrases.m_phrases[i].m_000c = true;
			isHandled = true;
		}
	}
	if (!isHandled && m_recentFlags.m_0007)
		ReactToVoiceInterpretation((WordConceptIndex)-2);
}

// what is learnt for a gesture; true name of the type, the fields guessed
struct TrickMemoryType {
	int m_goal;		// 0x0  0x69: none yet
	int m_trick;	// 0x4
};

// guessed
inline void SetFocus(CharacterVoiceFocus &focus, CharacterSprite *sprite)
{
	focus.m_sprite = sprite;
	focus.m_frame = g_ShlGlobals->m_360;
}

void PetSprite::ReactToVoiceInterpretation(WordConceptIndex concept)
{
	XTSmartPtr<AlpoSprite *> toy;
	AdjMatch match(eMatchAll);
	bool isListening = m_goalManager->GetActiveGoalToken()->m_139;
	GoalToken *goal = m_goalManager->GetActiveGoalToken();
	DictionaryConceptToken token;
	int trick;
	if (concept > eWordConceptIndex_userName && !g_Dictionary.GetConcept(concept, token))
		return;
	if (g_CharacterVoiceFocus.m_sprite && g_CharacterVoiceFocus.m_sprite == this && concept != (WordConceptIndex)-2
		&& concept != eWordConceptIndex_generalSound && concept != eWordConceptIndex_otherName) {
		SetFocus(g_CharacterVoiceFocus, this);
	}
	if (concept != eWordConceptIndex_myName && g_CharacterVoiceFocus.m_sprite && g_CharacterVoiceFocus.m_sprite != this)
		return;
	switch (concept) {
	case -2:
	case eWordConceptIndex_otherName:
		if (m_drama.GetUrgencyOfOccuring((DramaVariableIndex)1) != 100 && !isListening)
			break;
		if (isListening && m_internals.m_009c) {
			m_goalManager->AddGoal(GoalToken(0x4c, 100, g_EmptySprite, g_EmptySprite, 400, 0, 0));
			return;
		}
		break;
	case eWordConceptIndex_generalSound:
		if (isListening) {
			m_goalManager->AddGoal(GoalToken(0x4c, 100, g_EmptySprite, g_EmptySprite, 400, 0, 0));
			return;
		}
		break;
	case eWordConceptIndex_myName:
		SetFocus(g_CharacterVoiceFocus, this);
		if (isListening) {
			m_goalManager->AddGoal(GoalToken(0x4c, 100, g_EmptySprite, g_EmptySprite, 400, 0, 0));
			return;
		}
		GetFreeToAutoLook();
		break;
	case eWordConceptIndex_positiveFeedback:
	case eWordConceptIndex_negativeFeedback: {
		bool isPraise = concept == eWordConceptIndex_positiveFeedback;
		if (!isPraise)
			m_goalManager->DeleteAllGoalsBeyondIndex(-1, false);
		if (isListening) {
			m_goalManager->AddGoal(GoalToken(0x4d, 100, g_EmptySprite, g_EmptySprite, 400, isPraise, 0));
			return;
		}
		GetFreeToAutoLook();
		break;
	}
	case eWordConceptIndex_userName:
		if (isListening)
			return;
		GetFreeToAutoLook();
		break;
	case eWordConceptIndex_sit:
		trick = 0x1b;
		goto DoTrick;
	case eWordConceptIndex_rollover:
		trick = percentChance(50) ? 0x228 : 0x229;
		if (trick != -1)
			goto DoTrick;
	case eWordConceptIndex_playDead:
		trick = 0x227;
		goto DoTrick;
	case eWordConceptIndex_hold:
		trick = 0x185;
		goto DoTrick;
	case eWordConceptIndex_speak:
		trick = 0x1cf;
		goto DoTrick;
	case eWordConceptIndex_up: {
		TrickMemoryType *memory = GetRandomNewTrickForThisGesture((GestureType)1);
		trick = memory->m_goal == 0x69 ? 0x213 : memory->m_trick;
		if (trick != -1)
			goto DoTrick;
	}
	case eWordConceptIndex_down:
	case eWordConceptIndex_hide: {
		TrickMemoryType *memory = GetRandomNewTrickForThisGesture((GestureType)1);
		trick = memory->m_goal == 0x69 ? 0x213 : memory->m_trick;
		if (trick != -1)
			goto DoTrick;
	}
	case eWordConceptIndex_beg:
		trick = 0x20d;
	DoTrick:
		if (isListening)
			m_goalManager->AddGoal(GoalToken(0x4c, 100, g_EmptySprite, g_EmptySprite, trick, 0, 0));
		break;
	case eWordConceptIndex_fetchPrefix:
		return;
	case eWordConceptIndex_ball:
	case eWordConceptIndex_stick:
	case eWordConceptIndex_milkBottle:
	case eWordConceptIndex_tossToy:
	case eWordConceptIndex_foodBowl:
	case eWordConceptIndex_brush:
	case eWordConceptIndex_clothes:
	case eWordConceptIndex_shell:
		if (isListening) {
			match.Append((EAdj)2, (ETest)0, 26);
			toy = XTSmartPtr<AlpoSprite *>(GenericFindToyMatch(match, false));
			if (!toy) {
				m_goalManager->AddGoal(GoalToken(0x4c, 100, g_EmptySprite, g_EmptySprite, 400, 0, 0));
				break;
			}
			if (percentChance(MapTraitToRange((BehaviorTrait)10, 30, 85)) && toy->GetAdjValue((EAdj)8) < 100 && !toy->GetRooted()
				&& !GetSpriteHoldingSprite1(toy))
				m_goalManager->AddGoal(GoalToken(7, 100, toy, g_CursorSprite, 0, -1, -1));
			else
				m_goalManager->AddGoal(GoalToken(0x4c, 100, toy, g_EmptySprite, 402, 0, 0));
		}
		break;
	case eWordConceptIndex_comeHere:
		if (isListening) {
			m_goalManager->AddGoal(GoalToken(0x4c, 100, g_CursorSprite, g_CursorSprite, percentChance(40) ? 30 : 2, m_internals.m_0000 / 2,
				percentChance(GetAdjValue((EAdj)1) == 0 ? 50 : 80) ? 1 : 27));
			return;
		}
		break;
	default:
		if (concept >= eWordConceptIndex_ball) {
			if (isListening) {
				if (m_4b38)
					m_4b38->GetWordConceptIndex();
			} else
				GetFreeToAutoLook();
		}
		break;
	case eWordConceptIndex_none:
	case eWordConceptIndex_getAttention:
	case eWordConceptIndex_beQuiet:
		break;
	}
}
