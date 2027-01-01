// How a pet is stroked: the four states for it, and what PetSprite asks and remembers meanwhile.
// The name of the file is guessed.
#include "PetzCommon.h"
#include <math.h>
#include <stdlib.h>
#include "XStruct.h"
#include "Sprites.h"
#include "Affinity.h"
#include "ShlGlobals.h"
#include "GoalManager.h"
#include "States.h"
#include "Sprite_Case.h"
#include "CursorSprite.h"
#include "XCursor.h"
#include "CMouseTrap.h"
#include "XBallz.h"
#include "XLinez.h"

static const float cPettingCursorGain = 0.6f;

StatePetting::StatePetting() : State(52, 'DEF ')
{
}

StatePetting::StatePetting(const StatePetting &other) : State(other)
{
}

void StatePetting::Execute(CharacterSprite &sprite, bool isNew, bool isLeaving)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	int flags;
	if (isNew) {
		g_ShlGlobals->m_2c8 = &pet;
		pet.m_4b7c = false;
		pet.m_activities.m_cursor.Set(-1, -1);
		pet.m_4ba0 = 0;
		pet.m_4b78 = 0;
		if (PercentChance(50)) {
			if (pet.GetIsNewborn())
				pet.MapAndPlayPetSound((PetSoundType)PickFrom2(13, 14));
			else
				pet.MapAndPlayPetSound((PetSoundType)PickFrom5(pet.AmIDoglike() ? 47 : 31, pet.AmIDoglike() ? 47 : 31,
					pet.AmIDoglike() ? 47 : 31, 30, 30));
		}
		if (!pet.GetIsNewborn()) {
			pet.LookAtUser();
			pet.EyesNormal();
		} else
			pet.EyesClosed();
	}
	if (isLeaving) {
		if (pet.GetNextState() != 52)
			pet.SetPurring((PurrLevel)0);
		return;
	}
	if (pet.PopScript(&flags))
		return;
	pet.m_4ba0++;
	if (g_ShlGlobals->m_2da[0]) {
		if (g_ShlGlobals->m_mouseTrap->m_gain != cPettingCursorGain)
			g_ShlGlobals->m_mouseTrap->SetGain(cPettingCursorGain);
		if (!pet.GetIsNewborn() && pet.AmICatlike() && PercentChance(1)) {
			if (!pet.m_internals.m_purring)
				pet.SetPurring((PurrLevel)(pet.GetTraitValue2(&pet, (BehaviorTrait)1) >= 50 ? 2 : 1));
			else if (!pet.GetIsNewborn() && PercentChance(25))
				pet.SetPurring((PurrLevel)0);
		}
		if (pet.GetIsNewborn()) {
			if (PercentChance(20))
				pet.MapAndPlayPetSound((PetSoundType)PickFrom2(13, 14));
		} else {
			switch (pet.GetPettingModeHistory(0)) {
			case 2: {
				int neutral = pet.GetNeutral();
				bool isOdd = neutral == pet.MapFromUNeutral((UNeutral)23) || neutral == pet.MapFromUNeutral((UNeutral)22)
					|| neutral == pet.MapFromUNeutral((UNeutral)2) || neutral == pet.MapFromUNeutral((UNeutral)4)
					|| neutral == pet.MapFromUNeutral((UNeutral)12);
				if (PercentChance(pet.AmICatlike() ? 2 : 10) && !pet.m_internals.m_purring) {
					if (!isOdd && pet.m_4b78 >= 3)
						pet.MapAndPlayPetSound((PetSoundType)PickFrom4(pet.AmIDoglike() ? 39 : 27, pet.AmIDoglike() ? 52 : 28, 26, 15));
					else
						pet.MapAndPlayPetSound((PetSoundType)PickFrom2(26, 15));
				}
				if (PercentChance(5)) {
					int which = Rand(2);
					if (which == 0)
						pet.LookAtUser();
					else
						pet.LookForward();
				}
				if (PercentChance(5)) {
					int which = Rand(2);
					if (which == 0)
						pet.EyesNormal();
					else
						pet.EyesPleased();
				}
				break;
			}
			case 3:
				if (PercentChance(pet.AmICatlike() ? 5 : 20))
					pet.MapAndPlayPetSound((PetSoundType)PickFrom4(pet.AmIDoglike() ? 45 : 31, pet.AmIDoglike() ? 52 : 31, 29, 15));
				if (PercentChance(5)) {
					int which = Rand(3);
					if (which == 0)
						pet.LookAtUser();
					// the authors will have meant "else if"
					if (which == 1)
						pet.LookAtRandomPoint();
					else
						pet.LookForward();
				}
				if (PercentChance(5)) {
					int which = Rand(3);
					if (which == 0)
						pet.EyesNormal();
					else if (which == 1)
						pet.EyesClosed();
					else
						pet.EyesPleased();
				}
				break;
			case 4:
				if (PercentChance(30)) {
					if (pet.AmIDoglike())
						pet.MapAndPlayPetSound((PetSoundType)PickFrom5(52, 29, 45, 52, 15));
					else if (PercentChance(20))
						pet.MapAndPlayPetSound((PetSoundType)PickFrom2(31, 15));
					if (pet.m_4ba0 > 280 && PercentChance(3) && pet.CanGoToSleepAfterPetting())
						return;
				}
				break;
			case 5:
				if (PercentChance(30)) {
					pet.MapAndPlayPetSound((PetSoundType)PickFrom5(9, pet.AmIDoglike() ? 52 : 31, pet.AmIDoglike() ? 52 : 31,
						pet.AmIDoglike() ? 45 : 31, 15));
					if (pet.m_4ba0 > 630 && PercentChance(10) && pet.CanGoToSleepAfterPetting())
						return;
				}
				break;
			}
		}
	} else if (g_ShlGlobals->m_mouseTrap->m_gain == cPettingCursorGain) {
		g_ShlGlobals->m_mouseTrap->SetGain(1.0f);
		g_ShlGlobals->m_mouseTrap->Off();
	}
	if (pet.GetStackRemaining() < 5 && pet.m_4b7c == true) {
		pet.m_activities.m_cursor = pet.GetSpriteLocation1(g_CursorSprite);
		pet.m_4b7c = false;
	}
	if (pet.m_4ba0 == 1 || PercentChance(1)) {
		XTSmartPtr<CharacterSprite *> other;
		if (pet.GetOtherSuitablePet(other, (EChrz)-1))
			((PetSprite *)(CharacterSprite *)other)->PushEvent((EventName)43, g_EmptySprite, &pet);
	}
	if (!(flags & 1))
		return;
	pet.IncrementTraitValue3(&pet, (BehaviorTrait)3, 1);
	int movement = pet.GetCursorMovement();
	PettingRegion region = pet.WhichRegionBeingPet();
	if (!pet.GetIsNewborn() && pet.GetPettingModeHistory(0) == 2 && PercentChance(30) && region >= 3 && region <= 5) {
		pet.PetRegionSwitch(region);
		return;
	}
	bool isStopped = pet.HasUserStoppedPetting();
	if (isStopped && PercentChance(20)) {
		if (pet.GetIsNewborn())
			pet.CleanUpAfterPetting();
		else
			pet.NewState((PetState)53);
		return;
	}
	pet.m_4b7c = true;
	if (pet.GetIsNewborn())
		pet.PushUAction((UAction)0x1ac);
	else {
		if (pet.IsPetGettingMoreIntimate() && !isStopped) {
			pet.SetPettingMode((PettingMode)(pet.GetPettingModeHistory(0) + 1));
			if (pet.GetPettingModeHistory(0) == 3 && pet.AmIDoglike() && PercentChance(50))
				pet.SetPettingMode((PettingMode)(pet.GetPettingModeHistory(0) + 1));
			pet.LookForward();
		} else
			pet.SetPettingMode(pet.GetPettingModeHistory(0));
		if (pet.IsUserHoldingBrush() || !g_ShlGlobals->m_30)
			pet.SetPettingMode((PettingMode)2);
		int mode = pet.GetPettingModeHistory(0);
		if (pet.AmICatlike() && mode == 4)
			mode = 5;
		switch (mode) {
		case 2:
			if (region == 0)
				pet.PushUAction((UAction)1);
			else if (pet.GetNeutral() == pet.MapFromUNeutral((UNeutral)23) && pet.m_4b78 < 5 && g_ShlGlobals->m_30)
				pet.PushUAction((UAction)(movement < 10 ? 0xa7 : 0xa8));
			else if (pet.GetNeutral() == pet.MapFromUNeutral((UNeutral)22) && pet.m_4b78 < 5 && g_ShlGlobals->m_30)
				pet.PushUAction((UAction)(movement < 10 ? 0xa9 : 0xaa));
			else if ((pet.GetNeutral() == pet.MapFromUNeutral((UNeutral)2) || pet.GetNeutral() == pet.MapFromUNeutral((UNeutral)3)) && pet.m_4b78 < 5) {
				if (!g_ShlGlobals->m_30)
					pet.PushUAction((UAction)0x1b);
				else
					pet.PushUAction((UAction)(movement < 10 ? 0xab : 0xac));
			} else if (pet.GetNeutral() == pet.MapFromUNeutral((UNeutral)12) && pet.m_4b78 < 5 && g_ShlGlobals->m_30)
				pet.PushUAction((UAction)0xad);
			else if (pet.GetNeutral() == pet.MapFromUNeutral((UNeutral)4) && pet.m_4b78 < 5 && g_ShlGlobals->m_30)
				pet.PushUAction((UAction)0xae);
			else if (PercentChance(pet.MapTraitToRange((BehaviorTrait)0, 3, 8)))
				pet.PushUAction((UAction)(g_ShlGlobals->m_30 ? 0xbc : 0x25b));
			else if (region == 1)
				pet.PushUAction((UAction)(movement < 10 || !g_ShlGlobals->m_30 ? 0xaf : 0xb0));
			else if (region == 2)
				pet.PushUAction((UAction)(movement < 10 || !g_ShlGlobals->m_30 ? 0xb1 : 0xb2));
			else if (region == 7) {
				if (!g_ShlGlobals->m_30 && pet.AmICatlike())
					pet.PushUAction((UAction)0xb4);
				else
					pet.PushUAction((UAction)(movement < 10 ? PickFrom2(0xb3, 0xc2) : PickFrom3(0xb4, 0xc3, 0xc4)));
			} else if (movement > 30 && g_ShlGlobals->m_30) {
				if (PercentChance(75))
					pet.PushUAction((UAction)(PercentChance(50) ? 0xb6 : 0xb7));
				else
					switch (pet.GetBadPetReaction()) {
					case 2:
					case 3:
						pet.PushUAction((UAction)0x61);
						pet.SetHeadTracking(true, g_CursorSprite, (HeadTrackMode)0, 2500, false);
						if (pet.AmICatlike())
							pet.PushCatAction(PickFrom2(0x6c, 0x257));
						else
							pet.PushDogAction(0xdb);
						break;
					case 4:
						pet.PushUAction((UAction)0xb5);
						break;
					}
			} else if (!g_ShlGlobals->m_30)
				pet.PushUAction((UAction)(pet.AmICatlike() ? 0xb4 : 0xb3));
			else
				pet.PushUAction((UAction)(movement < 10 ? 0xb9 : 0xb8));
			break;
		case 3:
			if (isStopped) {
				pet.LookAtUser();
				pet.PushUAction((UAction)0xa4);
			} else
				pet.PushUAction((UAction)(movement < 10 ? 0xa9 : 0xaa));
			break;
		case 4:
			if (isStopped) {
				pet.LookAtUser();
				pet.PushUAction((UAction)PickFrom2(0xa5, 0xc8));
			} else
				pet.PushUAction((UAction)PickFrom6(0xbb, 0xbb, 0xbb, 0xbb, 0xc5, 0xc6));
			break;
		case 5:
			if (isStopped) {
				pet.LookAtUser();
				pet.PushUAction((UAction)0xa5);
			} else if (PercentChance(50))
				pet.PushUAction((UAction)0xbb);
			else if (pet.GetPettingModeHistory(0) == 5)
				pet.PushUAction((UAction)0xa6);
			else
				pet.PushUAction((UAction)0xba);
			break;
		case 6:
			pet.NewState((PetState)54);
			return;
		}
	}
	pet.m_4b78++;
	if (!pet.PopScript(&flags))
		g_ShlGlobals->m_2c8 = &pet;
}

StateMayEndPetting::StateMayEndPetting() : State(53, 'DEF ')
{
}

StateMayEndPetting::StateMayEndPetting(const StateMayEndPetting &other) : State(other)
{
}

void StateMayEndPetting::Execute(CharacterSprite &sprite, bool isNew, bool isLeaving)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	int flags;
	if (isNew) {
		pet.m_activities.m_lastMode = pet.GetPettingModeHistory(0);
		pet.LookAtUser();
		int which = Rand(4);
		if (which == 0)
			pet.EyesNormal();
		else if (which == 1)
			pet.EyesWideOpen();
		else
			pet.EyesSad();
	}
	if (isLeaving) {
		pet.LookForward();
		return;
	}
	if (!pet.PopScript(&flags)) {
		if (PercentChance(5))
			pet.MapAndPlayPetSound((PetSoundType)PickFrom4(3, 26, pet.AmIDoglike() ? 47 : 31, 28));
		if (flags & 1) {
			pet.LookAtUser();
			int movement = pet.m_activities.m_cursor.x != -1 && pet.m_activities.m_cursor.y != -1 ? pet.GetCursorMovement() : 0;
			PettingRegion region = pet.WhichRegionBeingPet();
			if (region != 0 && movement && g_ShlGlobals->m_2da[0]) {
				pet.PetRegionSwitch(region);
				return;
			}
			if (pet.GetPettingModeHistory(0) > 1) {
				int mode = pet.GetPettingModeHistory(0);
				int chance = pet.MapTraitToRange((BehaviorTrait)2, 20, 50);
				if (mode != 2 && PercentChance(chance) || PercentChance(chance / 2))
					pet.SetPettingMode((PettingMode)(mode - 1));
				switch (pet.m_activities.m_lastMode) {
				case 2:
					pet.PushUAction((UAction)1);
					break;
				case 3:
					pet.PushUAction((UAction)0xa4);
					break;
				case 4:
				case 5:
				case 6:
					pet.PushUAction((UAction)0xa5);
					break;
				}
				pet.PopScript(&flags);
			} else
				pet.CleanUpAfterPetting();
		}
	}
}

StateAfterPetting::StateAfterPetting() : State(54, 'DEF ')
{
}

StateAfterPetting::StateAfterPetting(const StateAfterPetting &other) : State(other)
{
}

void StateAfterPetting::Execute(CharacterSprite &sprite, bool isNew, bool isLeaving)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	int flags;
	if (isNew) {
		pet.ResetStack((ResetType)1, 5);
		if (PercentChance(50)) {
			if (pet.CanGoToSleepAfterPetting())
				return;
		} else
			pet.PushUAction((UAction)0xbd);
	}
	if (isLeaving) {
		pet.ResetEyelids();
		return;
	}
	if (!pet.PopScript(&flags) && flags & 1)
		pet.CleanUpAfterPetting();
}

StateUpsetPetting::StateUpsetPetting() : State(55, 'DEF ')
{
}

StateUpsetPetting::StateUpsetPetting(const StateUpsetPetting &other) : State(other)
{
}

void StateUpsetPetting::Execute(CharacterSprite &sprite, bool isNew, bool isLeaving)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	int flags;
	if (isLeaving) {
		pet.ResetEyelids();
		return;
	}
	if (!pet.PopScript(&flags) && flags & 1) {
		if (pet.GetPettingModeHistory(0) > 2)
			pet.NewState((PetState)52);
		else
			pet.CleanUpAfterPetting();
	}
}

void PetSprite::InitPettingModes()
{
	for (int i = 0; i < 40; i++)
		m_activities.m_modes[i] = (PettingMode)0;
}

void PetSprite::SetPettingMode(PettingMode mode)
{
	for (int i = 39; i > 0; i--)
		m_activities.m_modes[i] = m_activities.m_modes[i - 1];
	m_activities.m_modes[0] = mode;
}

PettingMode PetSprite::GetPettingModeHistory(int index)
{
	return m_activities.m_modes[index];
}

bool PetSprite::IsPetGettingMoreIntimate()
{
	bool isSame = true;
	int count = MapTraitToRange((BehaviorTrait)1, 10, 6);
	for (int i = 0; i < count - 1; i++)
		isSame = isSame && GetPettingModeHistory(i) == GetPettingModeHistory(i + 1);
	if (isSame) {
		if (GetPettingModeHistory(0) == 5)
			isSame = percentChance(5);
		else if (GetPettingModeHistory(0) == 3 && AmIDoglike())
			isSame = percentChance(75);
		else if (GetPettingModeHistory(0) == 4 && AmIDoglike())
			isSame = percentChance(5);
		else
			isSame = percentChance(15);
	}
	return isSame;
}

int PetSprite::WhichBallBeingPet()
{
	bool isFree = true;
	if (s_UserGrab && s_UserGrab->GetAdjValue((EAdj)2) != 6)
		isFree = false;
	if (g_ShlGlobals->m_2da[0] && isFree) {
		if (!(IsShelfHere0() && GetIsBehind(*g_Case, true) && g_Case->GetDrawRect().Contains(g_CursorSprite->GetDrawPoint()))) {
			XTRect<int, long> rect = GetSpriteDrawRect1(this);
			XTPoint<int> point = GetSpriteLocation1(g_CursorSprite);
			int ball = m_ballz->HitTest(rect, m_nextBallState, point);
			if (ball >= 0 && ball < MapFromUBall((UBall)30) && ball != MapFromUBall((UBall)21) && ball != MapFromUBall((UBall)20))
				return ball;
		}
	}
	return MapFromUBall((UBall)0);
}

PettingRegion PetSprite::WhichRegionBeingPet()
{
	PettingRegion region = (PettingRegion)6;
	int ball = WhichBallBeingPet();
	if (AmICatlike()) {
		switch (ball) {
		case 2: case 12: case 13: case 32: case 33:
			region = (PettingRegion)6;
			break;
		case 3: case 25: case 26:
			region = (PettingRegion)7;
			break;
		case 4: case 5: case 6: case 7: case 29: case 30: case 31: case 36: case 37: case 38:
		case 39: case 40: case 55: case 56:
			region = (PettingRegion)2;
			break;
		case 8: case 9: case 10: case 11: case 14: case 15: case 24: case 27: case 28: case 57:
		case 58: case 59: case 60: case 61: case 62:
			region = (PettingRegion)1;
			break;
		case 16: case 17: case 18: case 19: case 20: case 21: case 22: case 23: case 34: case 35:
		case 63: case 64:
			region = (PettingRegion)3;
			break;
		case 0: case 1: case 41: case 42: case 49: case 50: case 51: case 52: case 53: case 54:
			region = (PettingRegion)4;
			break;
		case 43: case 44: case 45: case 46: case 47: case 48:
			region = (PettingRegion)5;
			break;
		case -1:
			region = (PettingRegion)0;
			break;
		}
	} else if (AmIDoglike()) {
		switch (ball) {
		case 7: case 16: case 31: case 40: case 48:
			region = (PettingRegion)6;
			break;
		case 19: case 43: case 49:
			region = (PettingRegion)7;
			break;
		case 15: case 18: case 39: case 42: case 50: case 51: case 53: case 54: case 56: case 63:
		case 64:
			region = (PettingRegion)2;
			break;
		case 1: case 2: case 3: case 4: case 5: case 6: case 8: case 14: case 17: case 25:
		case 26: case 27: case 28: case 29: case 30: case 32: case 38: case 41: case 52: case 55:
			region = (PettingRegion)1;
			break;
		case 9: case 10: case 11: case 13: case 23: case 33: case 34: case 35: case 37: case 47:
			region = (PettingRegion)3;
			break;
		case 0: case 12: case 20: case 21: case 22: case 24: case 36: case 44: case 45: case 46:
			region = (PettingRegion)4;
			break;
		case 57: case 58: case 59: case 60: case 61: case 62:
			region = (PettingRegion)5;
			break;
		case -1:
			region = (PettingRegion)0;
			break;
		}
	}
	return region;
}

// guessed names, as in Plans.cpp
static inline int Distance(const XTPoint<int> &a, const XTPoint<int> &b)
{
	int x = a.x - b.x;
	int y = a.y - b.y;
	return _fround(sqrt((double)(y * y + x * x)));
}

int PetSprite::GetCursorMovement()
{
	if (m_activities.m_cursor.x != -1) {
		XTPoint<int> now = GetSpriteLocation1(g_CursorSprite);
		return Distance(now, m_activities.m_cursor);
	}
	return 1;
}

void PetSprite::PetRegionSwitch(PettingRegion region)
{
	if (!g_ShlGlobals->m_30)
		region = (PettingRegion)6;
	switch (region) {
	default:
		if (m_state == 52 && m_activities.m_0135) {
			SetPettingMode((PettingMode)3);
			m_activities.m_0135 = false;
			NewState((PetState)52);
		} else {
			SetPettingMode((PettingMode)2);
			m_activities.m_0135 = false;
			NewState((PetState)52);
		}
		break;
	case 5:
		SetPettingMode((PettingMode)1);
		ResetStack((ResetType)1, 5);
		switch (GetBadPetReaction()) {
		case 4:
			PushUAction((UAction)1);
			break;
		case 3:
			if (AmICatlike())
				PushCatAction(0x6c);
			else
				PushDogAction(0xdb);
			break;
		case 2:
			PushUAction((UAction)0x60);
			PushUAction((UAction)PickFrom2(19, 7));
			break;
		}
		NewState((PetState)55);
		break;
	case 4:
		SetPettingMode((PettingMode)1);
		ResetStack((ResetType)1, 5);
		PushUAction((UAction)0xc1);
		NewState((PetState)55);
		break;
	case 3:
		SetPettingMode((PettingMode)1);
		ResetStack((ResetType)1, 5);
		PushUAction((UAction)0xbe);
		NewState((PetState)55);
		break;
	}
}

bool PetSprite::HasUserStoppedPetting()
{
	XTRect<int, long> rect = GetSpriteDrawRect1(this);
	bool isDown = false;
	rect.Size(10, 10);
	for (int i = 0; i < 4; i++)
		isDown = isDown || g_ShlGlobals->m_2da[i];
	int movement = GetCursorMovement();
	XTPoint<int> point = GetSpriteLocation1(g_CursorSprite);
	return !((movement || IsUserHoldingBrush()) && rect.Contains(point) && isDown);
}

void PetSprite::DefuzzPet()
{
	m_ballz->m_owner->m_linez->ClearExtraFuzz();
}

void PetSprite::CleanUpAfterPetting()
{
	XCursor::theirCursor->PushTransitionToNeutral((CursorType)0);
	DefuzzPet();
	if (GetIsNewborn())
		EyesClosed();
	else
		ResetEyelids();
	LookForward();
	if (m_goalManager->GetActiveGoalToken()->m_138 && !m_activities.m_isGoingToSleep) {
		m_goalManager->DeleteGoal(0, true);
		m_goalManager->UpdateGoals();
	} else
		m_goalManager->SetPlanStepStatus((PlanStatus)2);
}

PetReaction PetSprite::GetBadPetReaction()
{
	return (PetReaction)(percentChance(50) ? 3 : 4);
}

void PetSprite::UpdatePettingCursor()
{
	if (XCursor::theirCursor->IsCursorStackEmpty() && !IsUserHoldingBrush()) {
		m_activities.m_region = WhichRegionBeingPet();
		if (m_activities.m_region != 0 || m_activities.m_0136) {
			if (!m_activities.m_0136)
				m_activities.m_0136 = true;
			else {
				m_activities.m_0136 = false;
				if (m_activities.m_region != 0) {
					PettingMode mode = GetPettingModeHistory(0);
					switch (m_activities.m_region) {
					case 1:
					case 5:
					case 7:
						g_CursorSprite->PlayCursorAnimation((CursorSequence)11);
						break;
					case 3:
					case 4:
						if (mode == 2)
							g_CursorSprite->PlayCursorAnimation((CursorSequence)11);
						else
							g_CursorSprite->PlayCursorAnimation((CursorSequence)10);
						break;
					case 2:
						if (mode == 2)
							g_CursorSprite->PlayCursorAnimation((CursorSequence)14);
						else
							g_CursorSprite->PlayCursorAnimation((CursorSequence)10);
						break;
					case 6:
						g_CursorSprite->PlayCursorAnimation((CursorSequence)10);
						break;
					}
				} else {
					XCursor::theirCursor->PushStoredAction((CursorSequence)4, 1);
					XCursor::theirCursor->PushStoredAction((CursorSequence)5, 1);
				}
			}
		}
	}
}

void PetSprite::UpdatePettingFuzz()
{
	int ball = WhichBallBeingPet();
	int i;
	if (ball != m_activities.m_balls[0] && ball != MapFromUBall((UBall)10) && ball != MapFromUBall((UBall)11)
		&& ball != MapFromUBall((UBall)12) && ball != MapFromUBall((UBall)13) && ball != MapFromUBall((UBall)14)) {
		for (i = 2; i > 0; i--) {
			m_activities.m_balls[i] = m_activities.m_balls[i - 1];
			m_activities.m_fuzz[i] = m_activities.m_fuzz[i - 1];
		}
		m_activities.m_balls[0] = ball;
	}
	m_activities.m_fuzz[0]++;
	if (m_activities.m_fuzz[0] > 7)
		m_activities.m_fuzz[0] -= 2;
	for (i = 1; i < 3; i++) {
		m_activities.m_fuzz[i]--;
		if (m_activities.m_fuzz[i] < 0)
			m_activities.m_fuzz[i] = 0;
	}
	DefuzzPet();
	for (i = 0; i < 3; i++)
		if (m_activities.m_balls[i] != MapFromUBall((UBall)0))
			m_ballz->m_owner->m_linez->SetExtraFuzz(m_activities.m_balls[i], m_activities.m_fuzz[i]);
}

bool PetSprite::CanGoToSleepAfterPetting()
{
	m_activities.m_isGoingToSleep = true;
	m_goalManager->DeleteAllGoalsBeyondIndex(-1, false);
	m_goalManager->AddGoal(GoalToken(87, 98, g_EmptySprite, g_EmptySprite, 1, 1, 0));
	CleanUpAfterPetting();
	return true;
}

bool PetSprite::AmIPetting()
{
	return m_state == 52 || m_state == 53 || m_state == 54 || m_state == 55;
}
