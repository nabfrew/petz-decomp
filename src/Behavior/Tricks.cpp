// The tricks that a pet learns for the gestures of the user, and what praise and blame do to it. The name of the file
// is guessed.
#include "PetzCommon.h"
#include <stdlib.h>
#include "XStruct.h"
#include "Sprites.h"
#include "Affinity.h"
#include "ShlGlobals.h"
#include "GoalManager.h"
#include "Goal.h"
#include "SBehaviorRegistry.h"
#include "Oberon.h"
#include "CursorSprite.h"
#include "BannerSprite.h"
#include "PetzInfo.h"
#include "VeterinaryInfo.h"
#include "EmotionToken.h"
#include "EmotionManager.h"
#include "Personality.h"

// What is learnt for a gesture. True name of the type, the fields guessed.
struct TrickMemoryType {
	PetPlanName m_plan;	// 0x00
	int m_trick;		// 0x04  an action; for the plan 105 another number
	int m_hardTrick;	// 0x08  -1: none; now and then done instead when the trick is known well
	int m_number;		// 0x0c  given to the plan when there is no sprite
	int m_strength;		// 0x10  in percent
};

// The tricks of a pet: for each flavour of what is held out, each gesture and each of three alternatives.
// Stopgap until PetzInfo.h declares them so.
#define TricksOf(INFO) ((TrickMemoryType (*)[5][3])(INFO)->m_0050)

TrickMemoryType DogHereGestureTricks[] = {
	{ (PetPlanName)100, 560, -1, -1 },
	{ (PetPlanName)101, -1, -1, -1 },
};

TrickMemoryType DogHereGestureAdvancedTricks[] = {
	{ (PetPlanName)100, 561, -1, -1 },
	{ (PetPlanName)106, 562, 563, -1 },
};

TrickMemoryType DogUpGestureTricks[] = {
	{ (PetPlanName)103, 531, -1, -1 },
	{ (PetPlanName)103, 533, -1, -1 },
	{ (PetPlanName)103, 534, -1, -1 },
};

TrickMemoryType DogUpGestureAdvancedTricks[] = {
	{ (PetPlanName)103, 535, -1, -1 },
	{ (PetPlanName)103, 532, -1, -1 },
	{ (PetPlanName)103, 536, -1, -1 },
	{ (PetPlanName)103, 537, -1, -1 },
	{ (PetPlanName)103, 538, -1, -1 },
	{ (PetPlanName)103, 539, -1, -1 },
	{ (PetPlanName)103, 540, -1, -1 },
	{ (PetPlanName)103, 541, 542, -1 },
	{ (PetPlanName)103, 543, 544, -1 },
	{ (PetPlanName)105, 1, -1, -1 },
	{ (PetPlanName)103, 545, -1, -1 },
};

TrickMemoryType DogDownGestureTricks[] = {
	{ (PetPlanName)103, 546, -1, -1 },
	{ (PetPlanName)103, 547, -1, -1 },
	{ (PetPlanName)103, 548, -1, -1 },
	{ (PetPlanName)103, 549, -1, -1 },
};

TrickMemoryType DogDownGestureAdvancedTricks[] = {
	{ (PetPlanName)103, 550, -1, -1 },
	{ (PetPlanName)103, 551, -1, -1 },
};

TrickMemoryType DogLeftGestureTricks[] = {
	{ (PetPlanName)102, 553, -1, 0 },
	{ (PetPlanName)102, 555, -1, 0 },
	{ (PetPlanName)102, 557, -1, 0 },
};

TrickMemoryType DogLeftGestureAdvancedTricks[] = {
	{ (PetPlanName)102, 558, -1, 64 },
	{ (PetPlanName)102, 559, -1, 64 },
	{ (PetPlanName)105, 3, -1, -1 },
};

TrickMemoryType DogRightGestureTricks[] = {
	{ (PetPlanName)102, 552, -1, 0 },
	{ (PetPlanName)102, 554, -1, 0 },
	{ (PetPlanName)102, 556, -1, 0 },
};

TrickMemoryType DogRightGestureAdvancedTricks[] = {
	{ (PetPlanName)102, 558, -1, -64 },
	{ (PetPlanName)102, 559, -1, -64 },
	{ (PetPlanName)105, 4, -1, -1 },
};

TrickMemoryType CatHereGestureTricks[] = {
	{ (PetPlanName)101, -1, -1, -1 },
};

TrickMemoryType CatUpGestureTricks[] = {
	{ (PetPlanName)103, 564, -1, -1 },
	{ (PetPlanName)103, 565, -1, -1 },
	{ (PetPlanName)103, 567, -1, -1 },
	{ (PetPlanName)103, 568, -1, -1 },
	{ (PetPlanName)103, 569, -1, -1 },
};

TrickMemoryType CatDownGestureTricks[] = {
	{ (PetPlanName)103, 573, -1, -1 },
	{ (PetPlanName)103, 566, -1, -1 },
	{ (PetPlanName)103, 570, -1, -1 },
};

TrickMemoryType CatLeftGestureTricks[] = {
	{ (PetPlanName)102, 574, -1, 64 },
	{ (PetPlanName)102, 571, -1, 64 },
	{ (PetPlanName)102, 572, -1, 64 },
};

TrickMemoryType CatRightGestureTricks[] = {
	{ (PetPlanName)102, 574, -1, -64 },
	{ (PetPlanName)102, 571, -1, -64 },
	{ (PetPlanName)102, 572, -1, -64 },
};

void PetSprite::InitTrickMemory()
{
	for (int flavor = 0; flavor < 8; flavor++) {
		for (int gesture = 0; gesture < 5; gesture++) {
			for (int i = 0; i < 3; i++) {
				TrickMemoryType *trick = GetRandomNewTrickForThisGesture((GestureType)gesture);
				TricksOf(m_petzInfo)[flavor][gesture][i].m_strength = 10;
				TricksOf(m_petzInfo)[flavor][gesture][i].m_plan = trick->m_plan;
				TricksOf(m_petzInfo)[flavor][gesture][i].m_trick = trick->m_trick;
				TricksOf(m_petzInfo)[flavor][gesture][i].m_hardTrick = trick->m_hardTrick;
				TricksOf(m_petzInfo)[flavor][gesture][i].m_number = trick->m_number;
			}
		}
	}
}

void PetSprite::PrintTrickMemory()
{
}

void PetSprite::GetTrickToDo(AlpoSprite *treat, GestureType gesture, AlpoSprite *sprite, PetPlanName *plan, int *trick, int *number)
{
	int flavor = treat->GetAdjValue((EAdj)7);
	if (flavor < 0 || flavor >= 8)
		flavor = 0;
	int sum = 0;
	int i;
	for (i = 0; i < 3; i++)
		sum += TricksOf(m_petzInfo)[flavor][gesture][i].m_strength;
	int n = rand2(0, sum);
	int chosen = -1;
	int strength = TricksOf(m_petzInfo)[flavor][gesture][0].m_strength;
	for (i = 0; i < 3 && chosen == -1; i++) {
		strength = TricksOf(m_petzInfo)[flavor][gesture][i].m_strength;
		if (n <= strength)
			chosen = i;
		else
			n -= strength;
	}
	*plan = TricksOf(m_petzInfo)[flavor][gesture][chosen].m_plan;
	int easy = TricksOf(m_petzInfo)[flavor][gesture][chosen].m_trick;
	int hard = TricksOf(m_petzInfo)[flavor][gesture][chosen].m_hardTrick;
	if (hard != -1 && strength >= 75 && percentChance(75))
		*trick = hard;
	else
		*trick = easy;
	if (sprite)
		*number = sprite->GetID();
	else
		*number = TricksOf(m_petzInfo)[flavor][gesture][chosen].m_number;
	m_internals.m_0020 = flavor;
	m_internals.m_trickToDo = gesture;
	m_internals.m_0028 = chosen;
}

TrickMemoryType *PetSprite::GetRandomNewTrickForThisGesture(GestureType gesture)
{
	bool isAdvanced = g_ShlGlobals->m_shellMode && !AmIHostChar() && GetIsAdult() && percentChance(MapTraitToRange((BehaviorTrait)5, 25, 75));
	TrickMemoryType *tricks;
	int count;
	switch (gesture) {
	case 0:
		if (GetAdjValue((EAdj)1) == 1) {
			if (!isAdvanced) {
				tricks = DogHereGestureTricks;
				count = sizeof(DogHereGestureTricks) / sizeof(DogHereGestureTricks[0]);
			} else {
				tricks = DogHereGestureAdvancedTricks;
				count = sizeof(DogHereGestureAdvancedTricks) / sizeof(DogHereGestureAdvancedTricks[0]);
			}
		} else {
			tricks = CatHereGestureTricks;
			count = sizeof(CatHereGestureTricks) / sizeof(CatHereGestureTricks[0]);
		}
		break;
	case 1:
		if (GetAdjValue((EAdj)1) == 1) {
			if (!isAdvanced) {
				tricks = DogUpGestureTricks;
				count = sizeof(DogUpGestureTricks) / sizeof(DogUpGestureTricks[0]);
			} else {
				tricks = DogUpGestureAdvancedTricks;
				count = sizeof(DogUpGestureAdvancedTricks) / sizeof(DogUpGestureAdvancedTricks[0]);
			}
		} else {
			tricks = CatUpGestureTricks;
			count = sizeof(CatUpGestureTricks) / sizeof(CatUpGestureTricks[0]);
		}
		break;
	case 2:
		if (GetAdjValue((EAdj)1) == 1) {
			if (!isAdvanced) {
				tricks = DogDownGestureTricks;
				count = sizeof(DogDownGestureTricks) / sizeof(DogDownGestureTricks[0]);
			} else {
				tricks = DogDownGestureAdvancedTricks;
				count = sizeof(DogDownGestureAdvancedTricks) / sizeof(DogDownGestureAdvancedTricks[0]);
			}
		} else {
			tricks = CatDownGestureTricks;
			count = sizeof(CatDownGestureTricks) / sizeof(CatDownGestureTricks[0]);
		}
		break;
	case 3:
		if (GetAdjValue((EAdj)1) == 1) {
			if (!isAdvanced) {
				tricks = DogLeftGestureTricks;
				count = sizeof(DogLeftGestureTricks) / sizeof(DogLeftGestureTricks[0]);
			} else {
				tricks = DogLeftGestureAdvancedTricks;
				count = sizeof(DogLeftGestureAdvancedTricks) / sizeof(DogLeftGestureAdvancedTricks[0]);
			}
		} else {
			tricks = CatLeftGestureTricks;
			count = sizeof(CatLeftGestureTricks) / sizeof(CatLeftGestureTricks[0]);
		}
		break;
	case 4:
		if (GetAdjValue((EAdj)1) == 1) {
			if (!isAdvanced) {
				tricks = DogRightGestureTricks;
				count = sizeof(DogRightGestureTricks) / sizeof(DogRightGestureTricks[0]);
			} else {
				tricks = DogRightGestureAdvancedTricks;
				count = sizeof(DogRightGestureAdvancedTricks) / sizeof(DogRightGestureAdvancedTricks[0]);
			}
		} else {
			tricks = CatRightGestureTricks;
			count = sizeof(CatRightGestureTricks) / sizeof(CatRightGestureTricks[0]);
		}
		break;
	default:
		return 0;
	}
	return &tricks[rand2(0, count - 1)];
}

void PetSprite::LearnTrick(bool isGood)
{
	int strength = TricksOf(m_petzInfo)[m_internals.m_0020][m_internals.m_trickToDo][m_internals.m_0028].m_strength;
	int rate = GetCurrentLearningRate(isGood);
	dprintf(" ");
	if (isGood) {
		strength += rate;
		if (strength > 100)
			strength = 100;
		dprintf("REWARDED alt %d for flavor %d gesture %d:", m_internals.m_0028, m_internals.m_0020, m_internals.m_trickToDo);
		BannerAble::s_BEvent = g_BannerSprite->m_banners[14];
	} else {
		strength -= rate;
		if (strength < 0)
			strength = 0;
		dprintf("DISCOURAGED alt %d for flavor %d gesture %d:", m_internals.m_0028, m_internals.m_0020, m_internals.m_trickToDo);
	}
	if (strength <= 0) {
		TrickMemoryType *trick = GetRandomNewTrickForThisGesture((GestureType)m_internals.m_trickToDo);
		TricksOf(m_petzInfo)[m_internals.m_0020][m_internals.m_trickToDo][m_internals.m_0028].m_strength = 10;
		TricksOf(m_petzInfo)[m_internals.m_0020][m_internals.m_trickToDo][m_internals.m_0028].m_plan = trick->m_plan;
		TricksOf(m_petzInfo)[m_internals.m_0020][m_internals.m_trickToDo][m_internals.m_0028].m_trick = trick->m_trick;
		TricksOf(m_petzInfo)[m_internals.m_0020][m_internals.m_trickToDo][m_internals.m_0028].m_hardTrick = trick->m_hardTrick;
		TricksOf(m_petzInfo)[m_internals.m_0020][m_internals.m_trickToDo][m_internals.m_0028].m_number = trick->m_number;
		dprintf("(picked a new trick for alt %d!)", m_internals.m_0028);
	} else
		TricksOf(m_petzInfo)[m_internals.m_0020][m_internals.m_trickToDo][m_internals.m_0028].m_strength = strength;
	for (int i = 0; i < 3; i++)
		dprintf("  Plan %d param %d strength %d", TricksOf(m_petzInfo)[m_internals.m_0020][m_internals.m_trickToDo][i].m_plan, TricksOf(m_petzInfo)[m_internals.m_0020][m_internals.m_trickToDo][i].m_trick,
			TricksOf(m_petzInfo)[m_internals.m_0020][m_internals.m_trickToDo][i].m_strength);
}

int PetSprite::GetCurrentLearningRate(bool isGood)
{
	return isGood ? 30 : 20;
}

GestureType PetSprite::GetCurrentGesture()
{
	int angle = GetAngleBetweenSprites2(g_CursorSprite, this);
	if (angle > 96 || angle < -96)
		return (GestureType)1;
	if (angle < -32)
		return (GestureType)4;
	return angle >= 32 ? (GestureType)3 : (GestureType)2;
}

void PetSprite::HandleRewarded(AlpoSprite *first, AlpoSprite *second, bool isSmall, bool showBanner)
{
	if (first == g_EmptySprite && second == g_EmptySprite)
		return;
	if (isSmall && percentChance(95))
		return;
	GoalToken *active = m_goalManager->GetActiveGoalToken();
	LearnByReinforcement(*active, true, isSmall, showBanner);
	GoalToken goal;
	goal.m_first = first;
	goal.m_second = second;
	LearnByReinforcement(goal, true, isSmall, showBanner);
	if (isSmall)
		return;
	IncrementTraitValue3(this, (BehaviorTrait)3, 3);
	m_emotionManager->AddEmotion(EmotionToken(5, 100, first, second == this ? g_CursorSprite : second));
}

void PetSprite::HandleDisciplined(AlpoSprite *first, AlpoSprite *second, bool isSmall)
{
	if (isSmall && percentChance(95))
		return;
	GoalToken *active = m_goalManager->GetActiveGoalToken();
	if (active->m_first == first && XTimestamp().SecondsSince(m_goalManager->m_interruptedTime) <= 5)
		active = &m_goalManager->m_interrupted;
	LearnByReinforcement(*active, false, isSmall, true);
	GoalToken goal;
	goal.m_first = first;
	goal.m_second = second;
	LearnByReinforcement(goal, false, isSmall, true);
	if (isSmall)
		return;
	m_petzInfo->m_5bb78->Record('DISC', GetTraitValue2(this, (BehaviorTrait)4), 60);
	DecrementTraitValue3(this, (BehaviorTrait)3, 3);
	m_petzInfo->m_biorhythms[4].Decrement(20);
	m_petzInfo->m_biorhythms[6].Decrement(50);
	AlpoSprite *planFirst = active->m_plan.m_first;
	AlpoSprite *planSecond = active->m_plan.m_second;
	AlpoSprite *held = (AlpoSprite *)GetControlSprite();
	bool isBrave;
	if (!percentChance(MapTraitToRange((BehaviorTrait)1, 70, 10)) && !AmINeverAfraid())
		isBrave = true;
	else
		isBrave = GetTraitValue2(this, (BehaviorTrait)13) > 20;
	if (active->m_index == 62 || (AmIDoglike() && !isBrave && percentChance(25))) {
		if (AmICatlike())
			return;
		m_emotionManager->AddEmotion(EmotionToken(10, 100, planFirst, planSecond));
	} else if (!isBrave)
		m_emotionManager->AddEmotion(EmotionToken(4, 100, first, second == this ? g_CursorSprite : second));
	else {
		AlpoSprite *who = second == this ? g_CursorSprite : second;
		int strength = percentChance(75) ? MapTraitToRange((BehaviorTrait)3, 100, 95) : 97;
		m_emotionManager->AddEmotion(EmotionToken(6, strength, first, who));
		if (held)
			m_emotionManager->AddEmotion(EmotionToken(6, 99, held, planSecond));
		else if (planFirst != this)
			m_emotionManager->AddEmotion(EmotionToken(6, 99, planFirst, planSecond));
	}
	PushEventToAllPetz((EventName)44, g_EmptySprite, this, this);
	for (int i = 9; i > 0; i--)
		m_internals.m_0048[i] = m_internals.m_0048[i - 1];
	m_internals.m_0048.m_data[0] = g_ShlGlobals->m_360;	// .m_data here is fitted: one inline function fewer
	if (m_internals.m_0048[5] && m_internals.m_0048[0] - m_internals.m_0048[5] < 420)
		m_recentFlags.m_0008 = true;
	if (second == g_CursorSprite && !GetIsDependent() && m_internals.m_dependentID == -1) {
		XTimestamp today;
		if (today.DaysSince(m_petzInfo->m_0040) > 0) {
			m_petzInfo->m_biorhythms[7].Increment(m_petzInfo->m_0014);
			if (GetPetBiorhythm2(this, (PetBiorhythm)7) >= m_petzInfo->m_001c)
				m_petzInfo->m_0044 = 0;
		}
	}
	if (m_internals.m_0048[9] && m_internals.m_0048[0] - m_internals.m_0048[9] < 2520) {
		m_internals.m_0048.SetNull();
		if (++m_internals.m_0070 >= 3)
			m_petzInfo->m_0040 = XTimestamp();
	}
}

void PetSprite::LearnByReinforcement(GoalToken &goal, bool isGood, bool isSmall, bool showBanner)
{
	if (goal.m_index == -1 || SBehaviorRegistry::GetGoal(goal.m_index)->IsResumed()) {
		m_personality->ReinforceAssociation(goal, isGood, isSmall);
		if (isGood && !isSmall && showBanner)
			BannerAble::s_BEvent = g_BannerSprite->m_banners[14];
	}
	AlpoSprite *planFirst = goal.m_plan.m_first;
	AlpoSprite *held = (AlpoSprite *)GetControlSprite();
	if (held && held != planFirst) {
		GoalToken other;
		other.m_first = held;
		m_personality->ReinforceAssociation(other, isGood, isSmall);
		if (isSmall)
			cprintf(0x40000001, "(small)");
		if (isGood)
			cprintf(1, "Pet %s: REWARD %s", m_loadInfo.m_file, other.m_first->m_loadInfo.m_file);
		else
			cprintf(1, "Pet %s: DISCIPLINE %s", m_loadInfo.m_file, other.m_first->m_loadInfo.m_file);
	}
}

void PetSprite::PrintAssociationMatrix()
{
}
