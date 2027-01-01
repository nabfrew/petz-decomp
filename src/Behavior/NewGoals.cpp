// What a pet does of its own accord, and whom it is willing to do it with. The name of the file is guessed.
#include "PetzCommon.h"
#include <stdlib.h>
#include "XStruct.h"
#include "Sprites.h"
#include "Affinity.h"
#include "ShlGlobals.h"
#include "GoalManager.h"
#include "Goal.h"
#include "EmotionToken.h"
#include "EmotionManager.h"
#include "CursorSprite.h"
#include "MouseSprite.h"
#include "PetzInfo.h"
#include "VeterinaryInfo.h"
#include "Oberon.h"

AlpoSprite *GetAlpoBySessionID(short id);

void PetSprite::GenerateNewGoal()
{
	if (g_ShlGlobals && g_ShlGlobals->m_2b) {
		AlpoSprite *sprite = MyGet1AlpoByAdj(false, 0, 0, 0, 6, -1);
		GoalToken *active = m_goalManager->GetActiveGoalToken();
		bool isOnIt = active && active->m_index == 0x5f;
		if ((!sprite || percentChance(30)) && !isOnIt)
			m_goalManager->AddGoal(GoalToken(0x5f, 99, g_EmptySprite, g_EmptySprite, sprite == 0, -1, -1));
	}
	if (g_ShlGlobals->m_shellMode && !(g_ShlGlobals && g_ShlGlobals->m_2b)) {
		int neglect = GetPetBiorhythm2(this, (PetBiorhythm)7);
		if (neglect >= m_petzInfo->m_001c) {
			XTimestamp now;
			if (now.DaysSince(m_petzInfo->m_0044) > 0) {
				if (percentChance(neglect / 5)) {
					if (AmIHostChar()) {
						GetAnyOffEdgePoint(*m_goalManager->m_pet, m_4b80);
						m_4ae4->SetDrawPoint(m_4b80);
						Sprite_Util *sprite = m_4ae4;
						m_goalManager->DeleteAllGoalsBeyondIndex(-1, false);
						DetachSprites(5, 666);
						m_4b9a = true;
						m_goalManager->AddGoal(GoalToken(0x23, 99, sprite, g_EmptySprite, m_internals.m_0000, -1, -1));
					} else
						m_goalManager->AddGoal(GoalToken(0x1a, 99, g_EmptySprite, g_EmptySprite, -1, -1, -1));
				} else
					m_goalManager->AddGoal(GoalToken(0, 99, g_EmptySprite, g_EmptySprite, -1, -1, -1));
			}
		}
	}
	if (!g_ShlGlobals->m_shellMode && percentChance(3) && !g_ShlGlobals->m_dialogs)
		m_goalManager->AddGoal(GoalToken(0x1a, 98, g_EmptySprite, g_EmptySprite, -1, -1, -1));
	if (m_internals.m_dependentID != -1 && m_internals.m_carrying && m_internals.m_0018 < 70)
		m_goalManager->AddGoal(GoalToken(10, 99, g_EmptySprite, GetAlpoBySessionID(GetDependentID()), 1, -1, -1));
	else if (!GetActiveGoal() || !GetActiveGoal()->IsBusy())
		m_goalManager->SearchAndAddGoal(percentChance(50) || m_goalManager->GetGoal(0).m_index == -1 ? (GoalSearchContext)3 : (GoalSearchContext)2, (EventName)-1, g_EmptySprite, g_EmptySprite, false);
}

bool PetSprite::AlreadyInvolvedWith(AlpoSprite *sprite, EventName event, bool isForced)
{
	if (event >= 0x18 && event <= 0x25 || isForced)
		return false;
	if (IsPetInAnAlignmentGoal((PetSprite *)sprite))
		return true;
	for (int i = 0; i < 10; i++) {
		GoalToken &goal = m_goalManager->GetGoal(i);
		if (goal.m_index != -1 && goal.m_index != 0x42 && goal.m_38 >= 98 && (goal.m_first == sprite || goal.m_second == sprite))
			return true;
	}
	return false;
}

void PetSprite::FilterGoal(int index, int *weight, AlpoSprite *first, AlpoSprite *second)
{
	if (*weight == 75) {
		bool isFound = false;
		for (int i = 0; i < 10 && !isFound; i++) {
			if (m_goalManager->GetGoal(i).m_first == first && m_goalManager->GetGoal(i).m_second == second && m_goalManager->GetGoal(i).m_index == index && m_goalManager->GetGoal(i).m_38 < 75) {
				m_goalManager->GetGoal(i).m_13c++;
				isFound = true;
			}
		}
		AlpoSprite *held = GetWhatThisSpriteIsHolding1(g_CursorSprite);
		for (i = 0; i < 10; i++) {
			if (m_goalManager->GetGoal(i).m_38 == 75) {
				bool isShared = index == 0x18 || index == 0x30;
				if (held != first && (first != g_EmptySprite || second != g_CursorSprite || m_goalManager->GetGoal(i).m_first == held) && isShared)
					*weight = 50;
				else {
					m_goalManager->GetGoal(i).m_38 = 60;
					for (int j = i + 1; j < 10; j++) {
						if (m_goalManager->GetGoal(j).m_38 == 60)
							m_goalManager->GetGoal(j).m_38 = 50;
					}
				}
			}
		}
	}
}

bool PetSprite::AmIOKToDoStuff()
{
	int a = GetPetBiorhythm2(this, (PetBiorhythm)0);
	int b = GetPetBiorhythm2(this, (PetBiorhythm)1);
	int c = GetPetBiorhythm2(this, (PetBiorhythm)3);
	bool isFirst = a > 20 || percentChance(a);
	bool isSecond = b > 20 || percentChance(b);
	bool isThird = c < 50 || percentChance(100 - c);
	return isFirst && isSecond && isThird;
}

bool PetSprite::IFeelOKAbout(AlpoSprite *sprite)
{
	if (!sprite || sprite == g_EmptySprite)
		return true;
	bool isBad = false;
	RelationshipType relation;
	GetSpriteRelationship(sprite, relation, false);
	if (relation.m_0 < 50 && percentChance(100 - relation.m_0))
		isBad = true;
	else if (IsThisAPet(sprite))
		isBad = m_emotionManager->GetEmotionValueTowardsSprite(2, sprite) > 50 || m_emotionManager->GetEmotionValueTowardsSprite(4, sprite) > 50 ||
		m_emotionManager->GetEmotionValueTowardsSprite(6, sprite) > 50 || m_emotionManager->GetEmotionValueTowardsSprite(8, sprite) > 50 ||
		m_emotionManager->GetEmotionValueTowardsSprite(10, sprite) > 50;
	return !isBad;
}

bool PetSprite::IFeelFinickyAbout(AlpoSprite *sprite)
{
	if (sprite && GetTraitValue2(this, (BehaviorTrait)9) > 50) {
		bool isContent = GetPetBiorhythm2(this, (PetBiorhythm)1) > 90;
		if (sprite == g_CursorSprite && (isContent || percentChance(10)) && percentChance(25))
			return true;
		if (sprite->GetAdjValue((EAdj)12) > 0)
			return !MeetFoodFinickinessRequirement(sprite);
		if (sprite->GetIsToyz()) {
			if (sprite->GetAdjValue((EAdj)29) > 0 || sprite->GetAdjValue((EAdj)31) > 0)
				return false;
			return percentChance(50);
		}
		if (sprite->GetIsMice())
			return percentChance(90);
		if (sprite->GetIsPetz()) {
			PetSprite *pet = dynamic_cast<PetSprite *>(sprite);
			return GetTraitValue2(pet, (BehaviorTrait)9) <= 50 ? true : false;
		}
	}
	return false;
}

int PetSprite::ChanceOfInteractingWithNearbyPet()
{
	if (m_internals.m_0018 < 420)
		return 90;
	return m_internals.m_0018 < 840 ? 70 : 40;
}

void PetSprite::GotPlayedWith()
{
	XTimestamp now;
	if (now.DaysSince(m_petzInfo->m_0030) > 0) {
		m_petzInfo->m_biorhythms[7].Decrement(m_petzInfo->m_0018);
		dprintf("\n### Feel less neglected: %d\n", GetPetBiorhythm2(this, (PetBiorhythm)7));
	}
	m_petzInfo->m_5bb78->Record('PLAY', 100 - GetPetBiorhythm2(this, (PetBiorhythm)7), 60);
	m_petzInfo->m_0030 = XTimestamp();
	m_petzInfo->m_0044 = XTimestamp();
}

void PetSprite::SetNeglectedThresholds()
{
}

void PetSprite::RunGoalDiagnostics()
{
	int channels = g_ShlGlobals->m_cprintfChannels;
	g_ShlGlobals->m_cprintfChannels = 0x1001;
	dprintf("###\nRunning Goal Diagnostics for pet %s:", m_loadInfo.m_file);
	dprintf("\n----- Idling:");
	m_goalManager->NewResetToDoList();
	m_goalManager->SearchGoals((GoalSearchContext)3, (EventName)-1, XTSmartPtr<AlpoSprite *>(0), XTSmartPtr<AlpoSprite *>(0));
	dprintf("\n----- Personality:");
	m_goalManager->NewResetToDoList();
	m_goalManager->SearchGoals((GoalSearchContext)2, (EventName)-1, XTSmartPtr<AlpoSprite *>(0), XTSmartPtr<AlpoSprite *>(0));
	dprintf("\n----- Biorhythm:");
	m_goalManager->NewResetToDoList();
	m_goalManager->SearchGoals((GoalSearchContext)1, (EventName)-1, XTSmartPtr<AlpoSprite *>(0), XTSmartPtr<AlpoSprite *>(0));
	dprintf("\n----- Event: this other pet nearby");
	pfvector<XTSmartPtr<CharacterSprite *>, const char *> others(0);
	if (GetOtherPetSprites(others, (EChrz)-1)) {
		m_goalManager->NewResetToDoList();
		m_goalManager->SearchGoals((GoalSearchContext)0, (EventName)19, XTSmartPtr<AlpoSprite *>(g_EmptySprite), XTSmartPtr<AlpoSprite *>((CharacterSprite *)others[0]));
	} else
		dprintf("\n----- Cannot diagnose event: other pet nearby");
	AlpoSprite *sprite = FindABouncyBallishProp();
	if (sprite) {
		dprintf("\n----- Event: ball thrown by cursor");
		m_goalManager->NewResetToDoList();
		m_goalManager->SearchGoals((GoalSearchContext)0, (EventName)5, XTSmartPtr<AlpoSprite *>(sprite), XTSmartPtr<AlpoSprite *>(g_CursorSprite));
	} else
		dprintf("\n----- Cannot diagnose event: ball thrown by cursor");
	sprite = MyGet1AlpoByAdj(true, 0, 2, 0, 7, -1);
	if (sprite) {
		dprintf("\n----- Event: chewtoy heldnearby by cursor");
		m_goalManager->NewResetToDoList();
		m_goalManager->SearchGoals((GoalSearchContext)0, (EventName)20, XTSmartPtr<AlpoSprite *>(sprite), XTSmartPtr<AlpoSprite *>(g_CursorSprite));
	} else
		dprintf("\n----- Cannot diagnose event: chewtoy heldnearby by cursor");
	sprite = MyGet1AlpoByAdj(true, 0, 2, 0, 11, -1);
	if (sprite) {
		dprintf("\n----- Event: catdancer heldnearby by cursor");
		m_goalManager->NewResetToDoList();
		m_goalManager->SearchGoals((GoalSearchContext)0, (EventName)20, XTSmartPtr<AlpoSprite *>(sprite), XTSmartPtr<AlpoSprite *>(g_CursorSprite));
	} else
		dprintf("\n----- Cannot diagnose event: catdancer heldnearby by cursor");
	sprite = MyGet1AlpoByAdj(true, 0, 2, 0, 34, -1);
	if (sprite) {
		sprite->SetSpeed(1.0);
		dprintf("\n----- Event: frisbee thrown by cursor");
		m_goalManager->NewResetToDoList();
		m_goalManager->SearchGoals((GoalSearchContext)0, (EventName)5, XTSmartPtr<AlpoSprite *>(sprite), XTSmartPtr<AlpoSprite *>(g_CursorSprite));
	} else
		dprintf("\n----- Cannot diagnose event: frisbee thrown by cursor");
	sprite = MyGet1AlpoByAdj(true, 0, 35, 0, 100, -1);
	if (sprite) {
		sprite->SetSpeed(1.0);
		dprintf("\n----- Event: car drives by");
		m_goalManager->NewResetToDoList();
		m_goalManager->SearchGoals((GoalSearchContext)0, (EventName)6, XTSmartPtr<AlpoSprite *>(sprite), XTSmartPtr<AlpoSprite *>(g_EmptySprite));
	} else
		dprintf("\n----- Cannot diagnose event: car drives by");
	if (g_MouseSprite[0]) {
		dprintf("\n----- Event: mouse nearby");
		g_MouseSprite[0]->NewState((MouseState)2);
		m_goalManager->NewResetToDoList();
		m_goalManager->SearchGoals((GoalSearchContext)0, (EventName)19, XTSmartPtr<AlpoSprite *>((MouseSprite *)g_MouseSprite[0]), XTSmartPtr<AlpoSprite *>(g_EmptySprite));
		g_MouseSprite[0]->NewState((MouseState)1);
	} else
		dprintf("\n----- Cannot diagnose event: mouse nearby");
	sprite = MyGet1AlpoByAdj(true, 0, 8, 1, 75, 23, 1, 75, -1);
	if (sprite) {
		dprintf("\n----- Event: dropped on pillow");
		m_goalManager->NewResetToDoList();
		m_goalManager->SearchGoals((GoalSearchContext)0, (EventName)21, XTSmartPtr<AlpoSprite *>(sprite), XTSmartPtr<AlpoSprite *>(g_EmptySprite));
	} else
		dprintf("\n----- Cannot diagnose event: dropped on pillow");
	sprite = MyGet1AlpoByAdj(true, 0, 2, 0, 23, -1);
	if (sprite) {
		dprintf("\n----- Event: scratchingpost heldnearby by cursor");
		m_goalManager->NewResetToDoList();
		m_goalManager->SearchGoals((GoalSearchContext)0, (EventName)20, XTSmartPtr<AlpoSprite *>(sprite), XTSmartPtr<AlpoSprite *>(g_CursorSprite));
	} else
		dprintf("\n----- Cannot diagnose event: scratchingpost heldnearby by cursor");
	sprite = MyGet1AlpoByAdj(true, 0, 2, 0, 2, -1);
	if (sprite) {
		dprintf("\n----- Event: basket nearby");
		m_goalManager->NewResetToDoList();
		m_goalManager->SearchGoals((GoalSearchContext)0, (EventName)19, XTSmartPtr<AlpoSprite *>(sprite), XTSmartPtr<AlpoSprite *>(g_EmptySprite));
	} else
		dprintf("\n----- Cannot diagnose event: basket nearby");
	sprite = MyGet1AlpoByAdj(true, 0, 2, 0, 31, -1);
	if (sprite) {
		dprintf("\n----- Event: flower nearby");
		m_goalManager->NewResetToDoList();
		m_goalManager->SearchGoals((GoalSearchContext)0, (EventName)19, XTSmartPtr<AlpoSprite *>(sprite), XTSmartPtr<AlpoSprite *>(g_EmptySprite));
	} else
		dprintf("\n----- Cannot diagnose event: flower nearby");
	sprite = MyGet1AlpoByAdj(true, 0, 2, 0, 1, 8, 0, 100, -1);
	if (sprite) {
		dprintf("\n----- Event: beach ball held nearby");
		m_goalManager->NewResetToDoList();
		m_goalManager->SearchGoals((GoalSearchContext)0, (EventName)20, XTSmartPtr<AlpoSprite *>(sprite), XTSmartPtr<AlpoSprite *>(g_EmptySprite));
	} else
		dprintf("\n----- Cannot diagnose event: beach ball held nearby");
	dprintf("\n----- End of goal diagnostics");
	g_ShlGlobals->m_cprintfChannels = channels;
}
