// What a pet does about what it feels. The name of the file is guessed.
#include "PetzCommon.h"
#include <stdio.h>
#include <time.h>
#include "XStruct.h"
#include "Sprites.h"
#include "Affinity.h"
#include "ShlGlobals.h"
#include "EmotionToken.h"
#include "EmotionManager.h"
#include "GoalManager.h"

// The names of the emotions by their number; nothing in the game uses them (GetEmotionStringName below gives a number).
// That it is this file: it stands behind the tables the headers bring here and before those of Goals.cpp.
char *PetEmotionNameStrings[] = {
	"NOTANEMOTIONNAME", "happy", "sad", "gratitude", "anger", "crave", "fear", "generous", "jealous", "pride", "shame"
};

int PetSprite::GetMaxPetEmotionName() const
{
	return 11;
}

const char *PetSprite::GetEmotionStringName(int emotion) const
{
	static char buf[100];
	sprintf(buf, "%d", emotion);
	return buf;
}

void PetSprite::DispatchEmotions(EmotionToken &token)
{
	if (GetPetCurrentState1(this) == 48)
		return;
	if (XTimestamp(time(0)).SecondsSince(m_internals.m_00c8) < 5)
		return;
	switch (token.m_index) {
	case 1:
		EmotionHappy(token);
		break;
	case 2:
		EmotionSad(token);
		break;
	case 4:
		EmotionAnger(token);
		break;
	case 5:
		EmotionCrave(token);
		break;
	case 6:
		EmotionFear(token);
		break;
	case 8:
		EmotionJealous(token);
		break;
	case 10:
		EmotionShame(token);
		break;
	}
}

// The feelings are pairs: what speaks for the one speaks against the other.
int PetSprite::GetOverallEmotionValue(int emotion) const
{
	int first, second;
	switch (emotion) {
	case 1:
	case 2:
		first = 1;
		second = 2;
		break;
	case 3:
	case 4:
		first = 3;
		second = 4;
		break;
	case 5:
	case 6:
		first = 5;
		second = 6;
		break;
	case 7:
	case 8:
		first = 7;
		second = 8;
		break;
	case 9:
	case 10:
		first = 9;
		second = 10;
		break;
	default:
		return 0;
	}
	int value = 0;
	for (int i = 0; i < 30; i++) {
		if (!m_emotionManager->m_emotions[i].m_index)
			break;
		if (m_emotionManager->m_emotions[i].m_index == first)
			value += m_emotionManager->m_emotions[i].m_amount;
		else if (m_emotionManager->m_emotions[i].m_index == second)
			value -= m_emotionManager->m_emotions[i].m_amount;
	}
	int result = value + 50;
	if (result > 100)
		result = 100;
	else if (result < 0)
		result = 0;
	if (emotion == first)
		return result;
	return 100 - result;
}

void PetSprite::EmotionHappy(EmotionToken &token)
{
	if (!token.m_28) {
		token.m_28 = 1;
		if (token.m_amount > 75) {
			m_goalManager->DeleteAllGoalsWithSprite(token.m_first, false);
			m_goalManager->DeleteAllGoalsWithSprite(token.m_second, false);
		}
	}
	token.m_amount--;
}

void PetSprite::EmotionSad(EmotionToken &token)
{
	if (!token.m_28) {
		token.m_28 = 1;
		if (token.m_amount > 75) {
			m_goalManager->DeleteAllGoalsWithSprite(token.m_first, false);
			m_goalManager->DeleteAllGoalsWithSprite(token.m_second, false);
		}
	}
	token.m_amount--;
}

void PetSprite::EmotionAnger(EmotionToken &token)
{
	if (!token.m_28) {
		token.m_28 = 1;
		if (token.m_amount > 75) {
			m_goalManager->DeleteAllGoalsWithSprite(token.m_first, false);
			m_goalManager->DeleteAllGoalsWithSprite(token.m_second, false);
		}
	}
	if (token.m_amount >= 90) {
		if (!m_goalManager->GetCurrentGoalOf(25, token.m_first, 0, 0))
			m_goalManager->AddGoal(GoalToken(25, 98, token.m_first, token.m_second, 0x1f1, 1, 1));
	}
	token.m_amount--;
}

void PetSprite::EmotionCrave(EmotionToken &token)
{
	if (!token.m_28) {
		token.m_28 = 1;
		if (token.m_amount > 90) {
			m_goalManager->DeleteAllGoalsWithSprite(token.m_first, false);
			m_goalManager->DeleteAllGoalsWithSprite(token.m_second, false);
		}
	}
	if (token.m_amount > 85 && !m_goalManager->GetCurrentGoalOf(-1, token.m_first, 0, 0) && !m_goalManager->GetCurrentGoalOf(-1, 0, token.m_second, 0))
		m_goalManager->SearchAndAddGoal((GoalSearchContext)0, (EventName)20, token.m_first, token.m_second, false);
	token.m_amount--;
}

void PetSprite::EmotionFear(EmotionToken &token)
{
	if (!token.m_28) {
		token.m_28 = 1;
		if (token.m_amount > 75) {
			m_goalManager->DeleteAllGoalsWithSprite(token.m_first, false);
			m_goalManager->DeleteAllGoalsWithSprite(token.m_second, false);
		}
	}
	if (token.m_amount > 75) {
		if (g_ShlGlobals->m_shellMode && !IsSaverOn() && GetPetBiorhythm2(this, (PetBiorhythm)7) >= m_petzInfo->m_001c) {
			XTimestamp now;
			if (now.DaysSince(m_petzInfo->m_0044) > 0 && !IsSaverOn()) {
				if (AmIHostChar()) {
					GetAnyOffEdgePoint(*m_goalManager->m_pet, m_4b80);
					m_4ae4->SetDrawPoint(m_4b80);
					Sprite_Util *place = m_4ae4;
					m_goalManager->DeleteAllGoalsBeyondIndex(-1, false);
					DetachSprites(5, 666);
					m_4b9a = true;
					m_goalManager->AddGoal(GoalToken(35, 99, place, g_EmptySprite, m_internals.m_0000, -1, -1));
				} else
					m_goalManager->AddGoal(GoalToken(26, 99, g_EmptySprite, g_EmptySprite, -1, -1, -1));
				return;
			}
		}
		if (percentChance(MapTraitToRange((BehaviorTrait)13, 0, 100))) {
			if (!m_goalManager->GetCurrentGoalOf(47, 0, 0, 0))
				m_goalManager->AddGoal(GoalToken(47, 99, g_EmptySprite, g_EmptySprite, -1, -1, -1));
		} else if (token.m_amount > 85 || GetDistanceToSprite1(token.m_first) < MapTraitToRange((BehaviorTrait)3, 5, 1) * m_internals.m_0000) {
			if (!m_goalManager->GetCurrentGoalOf(82, token.m_first, 0, 0))
				m_goalManager->AddGoal(GoalToken(82, token.m_amount == 100 ? 99 : 98, token.m_first, g_EmptySprite, token.m_amount == 100, -1, -1));
		}
	}
	token.m_amount--;
}

void PetSprite::EmotionJealous(EmotionToken &token)
{
	if (!token.m_28) {
		token.m_28 = 1;
		if (token.m_amount > 75) {
			m_goalManager->DeleteAllGoalsWithSprite(token.m_first, false);
			m_goalManager->DeleteAllGoalsWithSprite(token.m_second, false);
		}
	}
	if (token.m_amount == 100) {
		if (!m_goalManager->GetCurrentGoalOf(25, token.m_first, 0, 0)) {
			RelationshipType type;
			GetSpriteRelationship(token.m_first, type, false);
			m_goalManager->AddGoal(GoalToken(25, 98, token.m_first, token.m_second, type.m_8 ? 0x1f2 : 0x1f1, 1, type.m_0 == 0));
		}
	}
	token.m_amount--;
}

void PetSprite::EmotionShame(EmotionToken &token)
{
	if (!token.m_28) {
		token.m_28 = 1;
		if (token.m_amount > 75) {
			m_goalManager->DeleteAllGoalsWithSprite(token.m_first, false);
			m_goalManager->DeleteAllGoalsWithSprite(token.m_second, false);
		}
	}
	if (token.m_amount == 100) {
		if (!m_goalManager->GetCurrentGoalOf(25, token.m_first, 0, 0) && AmIDoglike())
			m_goalManager->AddGoal(GoalToken(25, 98, token.m_first, token.m_second, 0x1f4, 1, 0));
	}
	token.m_amount--;
}
