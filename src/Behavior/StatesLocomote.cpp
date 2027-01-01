// How a pet gets from one place to another, what it does when it is there, and the state that is none.
// The name of the file is guessed.
#include "PetzCommon.h"
#include <math.h>
#include <stdlib.h>
#include "XStruct.h"
#include "Sprites.h"
#include "Affinity.h"
#include "ShlGlobals.h"
#include "DataValue.h"
#include "GlobalPetStateMachine.h"
#include "Goal.h"
#include "GoalManager.h"
#include "States.h"
#include "Oberon.h"
#include "Personality.h"
#include "Area.h"
#include "Sprite_Case.h"
#include "CursorSprite.h"
#include "ScriptVerbs.h"
#include "Sprite_Hole.h"
#include "Sprite_Dirt.h"
#include "Ledge.h"

// guessed: the pet behind a pointer that is known to be one
#define Pet(P) ((PetSprite *)(AlpoSprite *)(P))

// guessed names, as in Plans.cpp
static inline int Distance(const XTPoint<int> &a, const XTPoint<int> &b)
{
	int x = a.x - b.x;
	int y = a.y - b.y;
	return _fround(sqrt((double)(y * y + x * x)));
}

// guessed, as in StatesBasic.cpp: asked for before the ball that it is compared with
static inline int GetTargetBall(const PetSprite &pet) { return pet.m_3310; }

State::State() : m_registryIndex(-1), m_pack('DEF '), m_number(25000)
{
}

State::State(short number, unsigned long pack) : m_registryIndex(-1), m_pack(pack), m_number(number)
{
}

State::State(const State &other) : XDownloadBase(other), m_registryIndex(other.m_registryIndex), m_pack(other.m_pack), m_number(other.m_number)
{
}

void State::Execute(CharacterSprite &sprite, bool isNew, bool isLeaving)
{
	dprintf("Not a state...");
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
}

StateLocomote::StateLocomote() : State(25003, 'DEF ')
{
}

StateLocomote::StateLocomote(const StateLocomote &other) : State(other)
{
}

void StateLocomote::Execute(CharacterSprite &sprite, bool isNew, bool isLeaving)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	if (isNew) {
		if (!pet.AreWeAsleep() && pet.m_nextBallState.m_eyelidLeft == 100 && pet.m_nextBallState.m_eyelidRight == 100)
			pet.ResetEyelids();
		if (pet.GetControlSprite() && GetTargetBall(pet) != pet.MapFromUBall((UBall)3) && GetTargetBall(pet) != pet.MapFromUBall((UBall)2))
			pet.DetachSprites(-1, 666);
		pet.m_internals.m_009c = pet.m_locomote.m_0015 && !pet.m_internals.m_carrying;
		if (!pet.m_locomote.m_goTo) {
			int plan = pet.m_goalManager->GetActiveGoalToken()->m_plan.m_index;
			int step = pet.m_goalManager->GetActiveGoalToken()->m_plan.m_step;
			bool isFirst = plan == 98 && (step == 36 || step == 37);
			bool isSecond = plan == 98 && (step == 44 || step == 48 || step == 45 || step == 49);
			bool isThird = plan == 98 && (step == 52 || step == 53);
			if (!IsSaverOn() && !isSecond && !isFirst && !isThird) {
				if (pet.m_3ccc.x < g_ShlGlobals->m_screen.left)
					pet.m_3ccc.x = g_ShlGlobals->m_screen.left;
				if (pet.m_3ccc.y < g_ShlGlobals->m_screen.top)
					pet.m_3ccc.y = g_ShlGlobals->m_screen.top;
				if (pet.m_3ccc.x > g_ShlGlobals->m_screen.right)
					pet.m_3ccc.x = g_ShlGlobals->m_screen.right;
				if (pet.m_3ccc.y > g_ShlGlobals->m_screen.bottom)
					pet.m_3ccc.y = g_ShlGlobals->m_screen.bottom;
			}
			pet.m_locomote.m_goTo = pet.m_4ad4;
			pet.m_locomote.m_goTo->SetDrawPoint(MakePoint(pet.m_3ccc.x, pet.m_3ccc.y));
		}
		pet.m_4b98 = true;
		if (pet.m_locomote.m_0014 && pet.GetSpriteScreenArea(&pet) == 1 && !(pet.GetActiveGoal() && pet.GetActiveGoal()->IsBusy())) {
			int walk = 0;
			if (g_ShlGlobals->m_30) {
				DataValue value;
				pet.GetPersonality()->GetSpriteAttitude(37, value);
				walk = value.PickState();
			}
			int action = 0;
			if (walk >= 8 && walk <= 24)
				action = walk + 0x23c;
			pet.PushUAction((UAction)(!g_ShlGlobals->m_30 ? 1 : action && PercentChance(10) ? action : 0x1e0));
		}
		if (pet.GetOverallEmotionValue(6) > 50)
			pet.EyesSad();
		if (pet.m_internals.m_carrying)
			pet.EyeTrackSprite1(pet.m_locomote.m_goTo);
		else if (pet.m_locomote.m_gait != 4) {
			if (PercentChance(75))
				pet.SetHeadTracking(true, pet.m_locomote.m_goTo, (HeadTrackMode)(pet.IsSpriteInShelf1(pet.m_locomote.m_goTo) ? 1 : pet.m_locomote.m_headTrack), 2500, false);
			else
				pet.LookAtUser();
		}
		pet.m_locomote.m_0014 = false;
	}
	int result;
	if (!isLeaving && !pet.PopScript(&result) && result & 1)
		pet.NewState((PetState)4);
}

StatePerformLocomote::StatePerformLocomote() : State(25004, 'DEF ')
{
}

StatePerformLocomote::StatePerformLocomote(const StatePerformLocomote &other) : State(other)
{
}

// guessed: the poses in which a pet stands
static inline bool IsStanding(PetSprite &pet, int neutral)
{
	return neutral == pet.MapFromUNeutral((UNeutral)5) || neutral == pet.MapFromUNeutral((UNeutral)8)
		|| neutral == pet.MapFromUNeutral((UNeutral)9) || neutral == pet.MapFromUNeutral((UNeutral)10);
}

// guessed
static inline bool IsPositive(const PetSprite &pet, int trait) { return pet.m_petzInfo->m_biorhythms[trait].GetVal() >= 50; }

void StatePerformLocomote::Execute(CharacterSprite &sprite, bool isNew, bool isLeaving)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	int area = pet.GetSpriteScreenArea(&pet);
	bool isWalk = false;
	bool isMoved = false;
	int plan = pet.m_goalManager->GetActiveGoalToken()->m_plan.m_index;
	int step = pet.m_goalManager->GetActiveGoalToken()->m_plan.m_step;
	bool isFirst = plan == 98 && (step == 36 || step == 37);
	bool isSecond = plan == 98 && (step == 44 || step == 48 || step == 45 || step == 49);
	bool isThird = plan == 98 && (step == 52 || step == 53);
	if (isNew) {
		pet.m_internals.m_001c = 0;
		pet.m_3c68 = false;
		pet.m_3c6c = 10000;
		pet.m_3c70 = 10000;
		pet.m_4b78 = 0;
		pet.m_locomote.m_0044 = pet.m_locomote.m_gait != 1;
		pet.m_4b7c = false;
		pet.m_internals.m_009c = pet.m_locomote.m_0015 && !pet.m_internals.m_carrying && !pet.AreWeAsleep();
		pet.DoLocomoteHeadTracking(0);
	}
	if (isLeaving) {
		pet.StopAnySocialDiversion();
		pet.StopLocomotionLayering();
		pet.SetTargetSprite(0);
		pet.m_fudgers[0].Reset();
		return;
	}
	XTPoint<int> there = pet.GetSpriteLocation1(pet.m_locomote.m_goTo);
	XTPoint<int> here = pet.GetSpriteLocation1(&pet);
	pet.m_locomote.m_before = pet.m_locomote.m_here;
	pet.m_locomote.m_here = here;
	XTPoint<int> place = there;
	AlpoSprite *target;
	if (!IsSaverOn() && !isSecond && !isThird) {
		XTRect<int, long> rect = pet.GetSpriteDrawRect1(pet.m_locomote.m_goTo);
		if (rect.right < g_ShlGlobals->m_screen.left) {
			place.x = g_ShlGlobals->m_screen.left;
			isMoved = true;
		} else if (rect.left > g_ShlGlobals->m_screen.right) {
			place.x = g_ShlGlobals->m_screen.right;
			isMoved = true;
		}
		if (rect.bottom < g_ShlGlobals->m_screen.top) {
			place.y = g_ShlGlobals->m_screen.top;
			isMoved = true;
		} else if (rect.top > g_ShlGlobals->m_screen.bottom) {
			place.y = g_ShlGlobals->m_screen.bottom;
			isMoved = true;
		}
		int horizon = g_Oberon.m_0004->GetHorizonAt(place);
		if (horizon > rect.bottom) {
			place.y = horizon;
			isWalk = !pet.m_locomote.m_0021;
			isMoved = true;
		}
	}
	if (!isMoved)
		target = pet.m_locomote.m_goTo;
	else {
		target = pet.m_4ad4;
		target->SetDrawPoint(place);
	}
	if ((pet.m_locomote.m_beside.x || pet.m_locomote.m_beside.y) && pet.IsThisAPet(pet.m_locomote.m_goTo)) {
		target = pet.m_4ad4;
		XTPoint<int> beside = pet.ProjectPointGivenRotation(pet.GetSpriteLocation1(pet.m_locomote.m_goTo), pet.GetSpriteRotation1(pet.m_locomote.m_goTo), pet.m_locomote.m_beside, true);
		target->SetDrawPoint(beside);
	}
	if (pet.m_locomote.m_ball != pet.MapFromUBall((UBall)0) && pet.IsThisAPet(pet.m_locomote.m_goTo)) {
		target = pet.m_4ad4;
		XTPoint<int> ball = pet.m_locomote.m_goTo->GetBallPoint(pet.m_locomote.m_ball);
		target->SetDrawPoint(ball);
		pet.SetHeadTracking(true, pet.m_4ad4, (HeadTrackMode)1, 2500, false);
	}
	if (pet.m_locomote.m_gait == 3 && pet.GetNeutral() == pet.MapFromUNeutral((UNeutral)5) && !pet.IsSpriteBeingHeldByCursor1(target) && target->GetSpeed() >= 5.0) {
		XTPoint<int> future = pet.GetAndrewFuturePoint(pet.AmIDoglike() ? 10 : 12, pet.GetSpriteDrawPointLog(XTSmartPtr<AlpoSprite *>(target), 0), pet.GetSpriteDrawPointLog(XTSmartPtr<AlpoSprite *>(target), 1));
		int angle = pet.PtToPtAngle(&here, &future);
		if (angle == 0x7fff)
			angle = 0;
		angle = Abs(NormalizeAngleFunc(angle - pet.GetSpriteRotation1(&pet)));
		if (g_ShlGlobals->m_screen.Contains(future) && angle < 90 && Distance(future, here) < pet.m_internals.m_0000 * 2) {
			pet.m_locomote.m_catchAction = (UAction)0x53;
			pet.m_3ccc = future;
		}
	}
	bool isInCase = false;
	if (pet.IsSpriteInShelf1(pet.m_locomote.m_goTo) && pet.IsShelfHere0()) {
		XTRect<int, long> own = pet.GetDrawRect();
		XTRect<int, long> box = g_Case->GetDrawRect();
		isInCase = own.DoesIsect(box) && box.bottom - own.bottom > 10;
	}
	if (!pet.m_locomote.m_68 && (isInCase || pet.m_recentFlags.m_0018 && (!pet.IsSpriteInShelf1(pet.m_locomote.m_goTo) || pet.m_recentFlags.m_0018 != 1))) {
		pet.m_locomote.m_68 = true;
		XTRect<int, long> box = pet.GetSpriteDrawRect1(g_Case);
		XTRect<int, long> screen = g_ShlGlobals->m_screen;
		XTPoint<int> side;
		if (box.left - screen.left > screen.right - box.right)
			side.x = box.left - 100;
		else
			side.x = box.right + 100;
		side.y = box.bottom - (pet.m_recentFlags.m_0018 == 1 ? 60 : 0);
		side.y = Max(side.y, g_Oberon.m_0004->GetHorizonAt(side) + 25);
		pet.m_4af4->SetDrawPoint(side);
		pet.MapAndPlayPetSound((PetSoundType)(PercentChance(50) ? 7 : 9));
	}
	AlpoSprite *goal = pet.m_locomote.m_68 ? pet.m_4af4 : target;
	int result;
	if (pet.PopScript(&result))
		return;
	if (!pet.m_locomote.m_0044 && !pet.m_locomote.m_68 && pet.CheckForBlendAlign())
		return;
	if (pet.m_locomote.m_sound) {
		if (PercentChance(10) || pet.m_locomote.m_sound == 0x21)
			pet.MapAndPlayPetSound(pet.m_locomote.m_sound);
	} else if (PercentChance(3)) {
		GoalToken *token = pet.m_goalManager->GetActiveGoalToken();
		if (token->m_index == 0x67 && token->m_first && token->m_first->GetAdjValue((EAdj)11) >= 75 && token->m_first->GetAdjValue((EAdj)12) > 0)
			pet.PushLayeredUAction((UAction)0x20b, 1, 0);
		else
			pet.MakeVocalSound(token->m_second);
	}
	if (result & 1) {
		if (pet.m_locomote.m_action == 0x13 || pet.m_locomote.m_action == 0x14 || pet.m_locomote.m_action == 0x15 || pet.m_locomote.m_action == 0x35) {
			XTSmartPtr<CharacterSprite *> other;
			if (pet.GetOtherSuitablePet(other, (EChrz)-1)) {
				XTPoint<int> nose = pet.GetBallPoint(pet.MapFromUBall((UBall)15));
				XTRect<int, long> rect = other->GetDrawRect();
				if (!pet.AmIAChildToYou(other) && rect.Contains(nose))
					Pet(other)->PushEvent((EventName)0x26, g_EmptySprite, &pet);
			}
		}
		bool isThere = pet.m_locomote.m_0019 ? pet.AmIOverlappingWithSprite1(pet.m_locomote.m_goTo) : true;
		bool isSlow = pet.m_locomote.m_goTo->GetSpeed() <= pet.m_locomote.m_topSpeed;
		const XTRect<int, long> &screen = g_ShlGlobals->m_screen;
		if (!pet.GetSpriteDrawRect1(&pet).DoesIsect(screen) && !isSecond && !isThird) {
			int angle = pet.PtToPtAngle(&here, &there);
			if (angle == 0x7fff)
				angle = 0;
			pet.m_nextBallState.m_rotation.m_angle = angle;
			dprintf("pet IS OFFSCREEN; ARTIFICIALLY ROTATING IT to angle %d", angle);
		} else {
			if (!pet.m_locomote.m_68 && pet.CheckForCustomLocomoteConditions())
				return;
			if ((pet.m_locomote.m_0044 || !pet.m_internals.m_001c || pet.m_locomote.m_68) && pet.IsLocomotionTargetReached(goal)
				&& (area == pet.m_locomote.m_area || area == 1 || !pet.m_locomote.m_area || pet.m_locomote.m_68)
				&& (!pet.m_locomote.m_0018 || pet.m_4b78)) {
				if (isWalk && !pet.IsSpriteInShelf1(pet.m_locomote.m_goTo)) {
					pet.NewState((PetState)8);
					return;
				}
				if (pet.m_locomote.m_68)
					pet.m_locomote.m_68 = false;
				else if (isThere && isSlow) {
					pet.m_goalManager->SetPlanStepStatus((PlanStatus)3);
					return;
				}
			}
		}
		pet.m_locomote.m_action = (UAction)0;
		int neutral = pet.m_neutral;
		bool isLayered = false;
		bool isYoung = pet.GetTraitValue2(&pet, (BehaviorTrait)5) == 0 || pet.GetIsInfant();
		int distance = Distance(there, here);
		bool isLazy = distance < 500 && pet.GetTraitValue2(&pet, (BehaviorTrait)3) <= 20;
		if (neutral == pet.MapFromUNeutral((UNeutral)11) && g_ShlGlobals->m_30
			&& Abs(NormalizeAngleFunc(pet.GetSpriteRotation1(&pet) - pet.GetAngleBetweenSprites2(goal, &pet))) > 64)
			pet.m_locomote.m_action = (UAction)0x35;
		else if (PercentChance(pet.m_petzInfo->m_biorhythms[4].GetVal() / 4) && area == 1) {
			DataValue liking;
			pet.GetPersonality()->GetSpriteAttitude(38, liking);
			if (liking.PickState() && PercentChance(50))
				pet.HandleCatnipped(true);
			else {
				pet.m_locomote.m_action = (UAction)0x12f;
				if (pet.m_internals.m_0124)
					pet.m_internals.m_0124->PlayFoleySound((EFoleySound)5, (EFlavor)-1);
			}
		} else if (pet.m_locomote.m_0016 || pet.m_locomote.m_0017 && goal->GetSpeed() >= 5.0) {
			pet.m_fudgers[0].SetAimRate(800);
			pet.m_locomote.m_action = (UAction)(pet.GetPetBiorhythm2(&pet, (PetBiorhythm)8) > PetzInfo::GetAdultAge() && !isYoung ? 0x13 : 0x14);
		} else if (area == 3 && !isSecond && !isThird && !pet.m_locomote.m_0016 && !pet.m_locomote.m_0017 && pet.m_locomote.m_gait != 8) {
			pet.m_fudgers[0].SetAimRate(600);
			pet.m_locomote.m_action = (UAction)0xc;
			isLayered = true;
		} else if (pet.m_internals.m_carrying && !(pet.m_internals.m_dependentID == -1 && pet.m_goalManager->GetActiveGoalToken()->m_index == 26)
			|| pet.m_locomote.m_gait == 5 || pet.m_locomote.m_gait == 6) {
			pet.m_fudgers[0].SetAimRate(100);
			pet.m_locomote.m_action = (UAction)6;
			isLayered = true;
		} else if (pet.m_locomote.m_gait == 4) {
			pet.m_fudgers[0].SetAimRate(100);
			pet.m_locomote.m_action = (UAction)8;
		} else if (pet.m_locomote.m_gait == 7) {
			pet.m_fudgers[0].SetAimRate(100);
			pet.m_locomote.m_action = (UAction)0x1f;
		} else if (pet.m_locomote.m_gait == 8) {
			pet.m_fudgers[0].SetAimRate(800);
			pet.m_locomote.m_action = (UAction)0x15;
		} else if (pet.m_locomote.m_gait == 3) {
			pet.m_fudgers[0].SetAimRate(600);
			pet.m_locomote.m_action = (UAction)0xc;
		} else if (!(pet.GetActiveGoal() && pet.GetActiveGoal()->IsBusy()) && IsPositive(pet, 5) && g_ShlGlobals->m_30
			&& PercentChance((pet.GetPetBiorhythm2(&pet, (PetBiorhythm)5) - 50) / 2) && IsStanding(pet, neutral)
			&& pet.GetOverallEmotionValue(6) <= 50 && area == 1 && !pet.m_internals.m_carrying) {
			pet.InfectOthers(false);
			pet.m_locomote.m_action = (UAction)0x197;
		} else if (IsPositive(pet, 3) && g_ShlGlobals->m_30 && GetTargetBall(pet) != pet.MapFromUBall((UBall)3)
			&& PercentChance((pet.GetPetBiorhythm2(&pet, (PetBiorhythm)3) - 50) / 2) && IsStanding(pet, neutral)
			&& pet.GetOverallEmotionValue(6) <= 50 && area == 1 && !pet.m_internals.m_carrying) {
			pet.InfectOthers(false);
			pet.m_locomote.m_action = (UAction)0x198;
		} else if ((pet.GetPetBiorhythm2(&pet, (PetBiorhythm)1) > 98 || pet.GetPetBiorhythm2(&pet, (PetBiorhythm)2) > 95) && PercentChance(3) && g_ShlGlobals->m_30 && area == 1)
			pet.m_locomote.m_action = (UAction)0x200;
		else if ((distance > 300 || pet.m_locomote.m_0017 && distance > 250) && !isFirst
			&& pet.GetPetBiorhythm2(&pet, (PetBiorhythm)0) > pet.MapTraitToRange((BehaviorTrait)0, 40, 20) && pet.GetPetBiorhythm2(&pet, (PetBiorhythm)2) < 90) {
			pet.m_fudgers[0].SetAimRate(800);
			if (pet.GetPetBiorhythm2(&pet, (PetBiorhythm)8) >= PetzInfo::GetAdultAge() && !isYoung)
				pet.m_locomote.m_action = (UAction)0x13;
			else
				pet.m_locomote.m_action = (UAction)0x14;
		} else if (g_ShlGlobals->m_30 && PercentChance(10) && pet.GetOverallEmotionValue(6) > 50 && IsStanding(pet, neutral) && area == 1)
			pet.m_locomote.m_action = (UAction)0x1dc;
		else if (g_ShlGlobals->m_30 && pet.GetOverallEmotionValue(6) <= 50
			&& (pet.GetPetBiorhythm2(&pet, (PetBiorhythm)0) < 10 || distance < 250 && pet.GetPetBiorhythm2(&pet, (PetBiorhythm)0) < 30 || isLazy)) {
			if (pet.GetPetBiorhythm2(&pet, (PetBiorhythm)8) < PetzInfo::GetAdultAge() && PercentChance(10) && g_ShlGlobals->m_30) {
				pet.m_locomote.m_action = (UAction)0xb;
				isLayered = true;
			} else {
				pet.m_fudgers[0].SetAimRate(100);
				pet.m_locomote.m_action = (UAction)4;
				isLayered = true;
				if (isLazy) {
					pet.EyesSad();
					pet.StopLocomotionLayering();
					if (!pet.GetLayeredFramesRemaining(1))
						pet.PushLayeredUAction((UAction)0x72, 1, 1);
				}
			}
		} else if (g_ShlGlobals->m_30 && (pet.GetPetBiorhythm2(&pet, (PetBiorhythm)2) > 90 || pet.m_petzInfo->m_5bb8c)) {
			if (distance < 250) {
				pet.m_fudgers[0].SetAimRate(100);
				pet.m_locomote.m_action = (UAction)9;
			} else {
				pet.m_fudgers[0].SetAimRate(600);
				pet.m_locomote.m_action = (UAction)0xf;
			}
		} else if (pet.GetPetBiorhythm2(&pet, (PetBiorhythm)8) < PetzInfo::GetAdultAge() && PercentChance(10) && g_ShlGlobals->m_30) {
			pet.m_locomote.m_action = (UAction)0x11;
			isLayered = true;
		} else {
			pet.m_fudgers[0].SetAimRate(600);
			pet.m_locomote.m_action = (UAction)0xc;
			isLayered = true;
		}
		if (pet.GetNeutral() == pet.MapFromUNeutral((UNeutral)1) && pet.m_locomote.m_action == 0xc && pet.m_4b98) {
			int angle = pet.GetAngleBetweenSprites2(goal, &pet);
			int turn = NormalizeAngleFunc(pet.GetSpriteRotation1(&pet) - angle);
			if (Abs(turn) > 20 && distance < pet.m_internals.m_0000 * 2) {
				pet.m_4ba0 = angle;
				pet.m_4ba4 = turn;
				pet.NewState((PetState)6);
				return;
			}
		}
		pet.m_4b98 = true;
		if (!(pet.GetActiveGoal() && pet.GetActiveGoal()->IsBusy()) && PercentChance((isYoung ? 25 : 10) - pet.GetPetBiorhythm2(&pet, (PetBiorhythm)8) / 12)
			&& IsStanding(pet, neutral) && (!pet.AmICatlike() || g_ShlGlobals->m_30) && area == 1) {
			if (pet.m_locomote.m_action == 0x14 && pet.GetPetBiorhythm2(&pet, (PetBiorhythm)8) < 25)
				pet.m_locomote.m_action = (UAction)PickFrom3(0x17, 0x18, 0x18);
			else if (pet.m_locomote.m_action == 0x13) {
				pet.NewState((PetState)7);
				return;
			}
		}
		if (!(pet.GetActiveGoal() && pet.GetActiveGoal()->IsBusy()) && pet.IsShelfHere0() && isYoung && (pet.m_locomote.m_action == 0x14 || pet.m_locomote.m_action == 0x13)) {
			XTRect<int, long> box = g_Case->GetDrawRect();
			box.Size(-20, -20);
			XTPoint<int> ball = pet.GetBallPoint(pet.MapFromUBall((UBall)10));
			if (box.Contains(ball) && Abs(pet.GetSpriteRotation1(&pet)) > 75 && IsStanding(pet, neutral)
				&& (!pet.AmICatlike() || g_ShlGlobals->m_30) && PercentChance(25)) {
				pet.m_locomote.m_action = (UAction)0x3e;
				pet.KnockRandomToyOffShelf();
				isLayered = true;
			}
		}
		if (!(pet.GetActiveGoal() && pet.GetActiveGoal()->IsBusy()) && pet.IsShelfHere0() && isYoung && pet.AmIDoglike() && (pet.m_locomote.m_action == 0x14 || pet.m_locomote.m_action == 0x13)) {
			XTRect<int, long> box = g_Case->GetDrawRect();
			box.Size(-20, -20);
			XTPoint<int> ball = pet.GetBallPoint(10);
			if (box.Contains(ball) && Abs(pet.GetSpriteRotation1(&pet)) > 75 && IsStanding(pet, neutral)
				&& (!pet.AmICatlike() || g_ShlGlobals->m_30) && PercentChance(60)) {
				pet.m_locomote.m_action = (UAction)0x3e;
				pet.m_goalManager->AddGoal(GoalToken(58, 99, XTSmartPtr<AlpoSprite *>(g_Case), XTSmartPtr<AlpoSprite *>(g_EmptySprite), 0x1d0, 0, 0));
				isLayered = true;
			}
		}
		if (!(pet.GetActiveGoal() && pet.GetActiveGoal()->IsBusy()) && !isYoung && pet.m_locomote.m_action == 0x14
			&& pet.GetPetBiorhythm2(&pet, (PetBiorhythm)8) >= PetzInfo::GetJuvenileAge() && g_ShlGlobals->m_30 && pet.GetAdjValue((EAdj)1) == 1
			&& PercentChance(pet.MapTraitToRange((BehaviorTrait)5, 0, 10)))
			pet.m_locomote.m_action = (UAction)0x19;
		pet.PushScriptElements(VERB_TARGET_SPRITE, goal->GetID(), pet.m_internals.m_0000, pet.m_internals.m_0004, 3, VERB_END);
		if (pet.m_locomote.m_action) {
			if (isLayered && pet.m_locomote.m_0058 && g_ShlGlobals->m_30) {
				if (pet.m_locomote.m_layer)
					pet.StartLocomotionLayering(pet.m_locomote.m_layer);
				else
					pet.StartLocomotionLayering(pet.GetPostureLayerToDo());
			} else
				pet.StopLocomotionLayering();
			if (pet.m_locomote.m_60 && !pet.GetLayeredFramesRemaining(1))
				pet.PushLayeredUAction(pet.m_locomote.m_60, 1, 1);
			if (isYoung && pet.GetAdjValue((EAdj)1) == 1) {
				if (pet.AreWeAsleep()) {
					pet.EyesClosed();
					pet.PushDogAction(distance >= pet.m_internals.m_0000 * 2 ? 0x54a : 0xbc);
				} else if (pet.m_locomote.m_action == 4 && PercentChance(60)) {
					pet.m_locomote.m_action = (UAction)0;
					pet.PushUAction((UAction)5);
				} else if (pet.m_locomote.m_action == 0xc && PercentChance(60)) {
					pet.m_locomote.m_action = (UAction)0;
					pet.PushUAction((UAction)0xd);
				} else
					pet.PushUAction(pet.m_locomote.m_action);
			} else
				pet.PushUAction(pet.m_locomote.m_action);
			pet.m_4b78++;
		}
		if (pet.m_locomote.m_action == 0x13 || pet.m_locomote.m_action == 0x14 || PercentChance(20))
			pet.PetGetsTiredAndHungry(1, 1);
		pet.BumpAnyToys();
		if (pet.PopScript(&result))
			return;
		pet.DoLocomoteHeadTracking(distance);
	}
	pet.m_internals.m_001c++;
}

StateNewbornCrawl::StateNewbornCrawl() : State(25005, 'DEF ')
{
}

StateNewbornCrawl::StateNewbornCrawl(const StateNewbornCrawl &other) : State(other)
{
}

void StateNewbornCrawl::Execute(CharacterSprite &sprite, bool isNew, bool isLeaving)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	int result;
	if (isNew) {
		pet.m_locomote.m_action = (UAction)0;
		pet.m_4b9a = false;
		pet.m_4ba4 = 0;
		pet.m_internals.m_001c = 0;
		XTPoint<int> place = pet.m_locomote.m_goTo->GetBallPoint(pet.MapFromUBall((UBall)16));
		place.y += 10;
		XTPoint<int> left = pet.m_locomote.m_goTo->GetBallPoint(pet.MapFromUBall((UBall)6));
		XTPoint<int> right = pet.m_locomote.m_goTo->GetBallPoint(pet.MapFromUBall((UBall)8));
		pet.m_4b9c = NormalizeAngleFunc(pet.PtToPtAngle(&left, &place) + 128);
		pet.m_4ba0 = NormalizeAngleFunc(pet.PtToPtAngle(&right, &place) + 128);
		int angle = pet.GetSpriteRotation1(&pet);
		if (Pet(pet.m_second)->m_4b9c == -5) {
			pet.m_4b9c -= 20;
			pet.m_4ba0 += 20;
			if (angle > pet.m_4b9c) {
				pet.m_locomote.m_action = (UAction)0x22;
				pet.m_4ba4 = -2;
			} else if (angle < pet.m_4ba0) {
				pet.m_locomote.m_action = (UAction)0x21;
				pet.m_4ba4 = 2;
			}
		} else {
			pet.m_4b9c += 20;
			pet.m_4ba0 -= 20;
			if (angle > pet.m_4ba0) {
				pet.m_locomote.m_action = (UAction)0x22;
				pet.m_4ba4 = -2;
			} else if (angle < pet.m_4b9c) {
				pet.m_locomote.m_action = (UAction)0x21;
				pet.m_4ba4 = 2;
			}
		}
		XTPoint<int> here = pet.GetSpriteLocation1(&pet);
		XTPoint<int> way = here;
		if (pet.ArePointsTooFarApart(here, place, 5)) {
			way -= place;
			if (way.x)
				way.x /= Abs(way.x);
			if (way.y)
				way.y /= Abs(way.y);
			here.x += way.x * -3;
			here.y += way.y * -3;
			pet.SetDrawPoint(here);
		}
		if (!pet.m_locomote.m_action)
			pet.m_locomote.m_action = (UAction)(PercentChance(50) ? 0x21 : 0x22);
		pet.PushUAction(pet.m_locomote.m_action);
	}
	if (isLeaving) {
		pet.SetTargetSprite(0);
		return;
	}
	if (pet.PopScript(&result))
		return;
	if (result & 1) {
		if (pet.m_4b9a) {
			pet.m_goalManager->SetPlanStepStatus((PlanStatus)3);
			return;
		}
		int angle = pet.GetSpriteRotation1(&pet);
		if (Pet(pet.m_second)->m_4b9c == -5) {
			if (angle > pet.m_4b9c) {
				pet.m_locomote.m_action = (UAction)0x22;
				pet.m_4ba4 = -2;
			} else if (angle < pet.m_4ba0) {
				pet.m_locomote.m_action = (UAction)0x21;
				pet.m_4ba4 = 2;
			}
		} else {
			if (angle > pet.m_4ba0) {
				pet.m_locomote.m_action = (UAction)0x22;
				pet.m_4ba4 = -2;
			} else if (angle < pet.m_4b9c) {
				pet.m_locomote.m_action = (UAction)0x21;
				pet.m_4ba4 = 2;
			}
		}
		XTPoint<int> place = pet.m_locomote.m_goTo->GetBallPoint(16);
		place.y += 10;
		XTPoint<int> here = pet.GetSpriteLocation1(&pet);
		XTPoint<int> way = here;
		if (pet.ArePointsTooFarApart(here, place, 5)) {
			way -= place;
			if (way.x)
				way.x /= Abs(way.x);
			if (way.y)
				way.y /= Abs(way.y);
			here.x += way.x * -3;
			here.y += way.y * -3;
			pet.SetDrawPoint(here);
		}
		if (!pet.m_locomote.m_action)
			pet.m_locomote.m_action = (UAction)(PercentChance(50) ? 0x21 : 0x22);
		pet.PushUAction(pet.m_locomote.m_action);
		pet.BumpAnyToys();
	}
	if (pet.m_4ba4) {
		pet.m_4b9a = false;
		if (pet.m_internals.m_001c % 4 == 0 && PercentChance(70)) {
			int angle = NormalizeAngleFunc(pet.GetSpriteRotation1(&pet) + pet.m_4ba4);
			pet.m_fudgers[0].SetFudgerNow(angle);
			pet.m_4b9a = false;
			if (Pet(pet.m_second)->m_4b9c == -5) {
				if (angle < pet.m_4b9c && angle > pet.m_4ba0) {
					pet.m_4ba4 = 0;
					pet.m_4b9a = true;
				}
			} else if (angle < pet.m_4ba0 && angle > pet.m_4b9c) {
				pet.m_4ba4 = 0;
				pet.m_4b9a = true;
			}
		}
	} else
		pet.m_4b9a = true;
	XTPoint<int> place = pet.m_locomote.m_goTo->GetBallPoint(pet.MapFromUBall((UBall)16));
	place.y += 10;
	XTPoint<int> here = pet.GetSpriteLocation1(&pet);
	XTPoint<int> way = here;
	if (pet.ArePointsTooFarApart(here, place, 5)) {
		pet.m_4b9a = false;
		if (pet.m_internals.m_001c % 4 == 0 && PercentChance(60)) {
			way -= place;
			if (way.x)
				way.x /= Abs(way.x);
			if (way.y)
				way.y /= Abs(way.y);
			here.x += way.x * -3;
			here.y += way.y * -3;
			pet.SetDrawPoint(here);
			pet.m_4b9a = false;
		}
	} else
		pet.m_4b9a = true;
	pet.m_internals.m_001c++;
}

StateSpinOnAFoot::StateSpinOnAFoot() : State(25006, 'DEF ')
{
}

StateSpinOnAFoot::StateSpinOnAFoot(const StateSpinOnAFoot &other) : State(other)
{
}

void StateSpinOnAFoot::Execute(CharacterSprite &sprite, bool isNew, bool isLeaving)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	if (isNew) {
		int action;
		if (Abs(pet.m_4ba4) > 64)
			action = pet.m_4ba4 > 0 ? 0x26 : 0x28;
		else
			action = pet.m_4ba4 > 0 ? 0x25 : 0x27;
		pet.PushScriptElements(VERB_SET_FUDGER_RATE, 0, 1000, VERB_SET_FUDGER_TARGET, 0, pet.m_4ba0, VERB_END);
		pet.PushUAction((UAction)action);
	}
	if (isLeaving) {
		pet.m_fudgers[0].Reset();
		return;
	}
	int result;
	if (!pet.PopScript(&result) && result & 1) {
		pet.m_4b98 = false;
		pet.NewState((PetState)4);
	}
}

StateTripAndSkid::StateTripAndSkid() : State(25007, 'DEF ')
{
}

StateTripAndSkid::StateTripAndSkid(const StateTripAndSkid &other) : State(other)
{
}

void StateTripAndSkid::Execute(CharacterSprite &sprite, bool isNew, bool isLeaving)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	if (isNew) {
		pet.m_4b7c = false;
		pet.PushUAction((UAction)0x16);
	}
	if (isLeaving) {
		pet.m_fudgers[0].SetDriftTarget(0);
		pet.m_fudgers[0].SetIsAimOff(true);
		return;
	}
	int result;
	if (pet.PopScript(&result))
		return;
	if (pet.IsCued((CueType)12)) {
		if (PercentChance(15))
			pet.DetachSprites(10, pet.GetSpriteRotation1(&pet));
		pet.m_fudgers[0].SetIsAimOff(false);
		pet.m_fudgers[0].SetDriftTarget(Random() % 8 - 4);
	}
	if (result & 1) {
		if (!pet.m_4b7c) {
			pet.m_fudgers[0].SetDriftTarget(0);
			pet.m_fudgers[0].SetIsAimOff(true);
		}
		pet.NewState((PetState)4);
	}
}

StateWaitBelowHorizon::StateWaitBelowHorizon() : State(25008, 'DEF ')
{
}

StateWaitBelowHorizon::StateWaitBelowHorizon(const StateWaitBelowHorizon &other) : State(other)
{
}

void StateWaitBelowHorizon::Execute(CharacterSprite &sprite, bool isNew, bool isLeaving)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	if (isNew) {
		pet.PushUAction((UAction)1);
		pet.DoLocomoteHeadTracking(0);
		pet.m_4b9c = 0;
	}
	if (isLeaving)
		return;
	XTPoint<int> place = pet.GetSpriteLocation1(pet.m_locomote.m_goTo);
	if (g_Oberon.m_0004->GetHorizonAt(place) < place.y) {
		pet.ResetStack((ResetType)0, 5);
		pet.NewState((PetState)4);
		return;
	}
	int result;
	if (!pet.PopScript(&result) && result & 1) {
		if (pet.m_4b9c++ > 2 && PercentChance(25)) {
			pet.m_goalManager->SetPlanStepStatus((PlanStatus)4);
			return;
		}
		pet.PushUAction((UAction)1);
		if (PercentChance(50))
			pet.DoLocomoteHeadTracking(0);
		else
			pet.LookAtUser();
		pet.PopScript(&result);
	}
}

StateSleepWalk::StateSleepWalk() : State(25012, 'DEF ')
{
}

StateSleepWalk::StateSleepWalk(const StateSleepWalk &other) : State(other)
{
}

void StateSleepWalk::Execute(CharacterSprite &sprite, bool isNew, bool isLeaving)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	if (isNew) {
		pet.m_4b7c = false;
		pet.m_internals.m_009c = pet.m_4b98;
		pet.m_4b99 = false;
		if (pet.m_action)
			pet.PushUAction(pet.m_action);
	}
	if (isLeaving) {
		if (pet.m_activities.m_180) {
			pet.m_activities.m_180->SetShouldIBeDeleted(true);
			pet.m_activities.m_180 = 0;
		}
		pet.StopAnySocialDiversion();
		pet.m_fudgers[0].SetDriftTarget(0);
		return;
	}
	pet.IfOffscreenThenAnimateOnscreen();
	int result;
	if (pet.PopScript(&result))
		return;
	if (pet.IsCued((CueType)5)) {
		if (pet.m_second == g_CursorSprite)
			pet.LookAtUser();
		else
			pet.SetHeadTracking(true, pet.m_second, (HeadTrackMode)0, 2500, false);
	}
	if (pet.IsCued((CueType)4) && pet.m_3300 != pet.m_other) {
		if (pet.m_other == g_CursorSprite)
			pet.LookAtUser();
		else
			pet.SetHeadTracking(true, pet.m_other, (HeadTrackMode)0, 2500, false);
	}
	if (pet.IsCued((CueType)6))
		pet.m_other->SetUsed(&pet);
	if (pet.IsCued((CueType)8)) {
		pet.m_other->PlayFoleySound((EFoleySound)2, (EFlavor)-1);
		if (pet.m_other->GetAdjValue((EAdj)7) != 12)
			pet.m_other->SetUsed(&pet);
	}
	if (pet.IsCued((CueType)9))
		pet.m_other->PlayFoleySound((EFoleySound)8, (EFlavor)-1);
	if (pet.IsCued((CueType)18) && pet.m_second->GetIsPetz() && Pet(pet.m_second)->m_3d4c->GetState() == 1) {
		Pet(pet.m_second)->ResetStack((ResetType)2, 5);
		Pet(pet.m_second)->SupressNextAutoTransition();
		Pet(pet.m_second)->PushUAction((UAction)0x1fe);
	}
	if ((pet.IsCued((CueType)10) || pet.IsCued((CueType)11)) && pet.m_second->GetAdjValue((EAdj)2) == 16) {
		if (!pet.m_activities.m_180)
			pet.m_activities.m_180 = g_Oberon.m_0004->MakeDirtHere(pet.GetDrawPoint());
		if (pet.m_activities.m_180 && pet.IsShelfHere0())
			pet.m_activities.m_180->SetDepth(g_Case, 0);
		if (pet.IsCued((CueType)10)) {
			((Sprite_Hole *)(AlpoSprite *)pet.m_second)->Dig(true);
			int angle = NormalizeAngleFunc(pet.GetSpriteRotation1(&pet) + rand2(-15, 15));
			pet.m_activities.m_180->DoDirtDigsAnimation(pet.GetBallPoint(pet.MapFromUBall((UBall)20)), angle);
		}
		if (pet.IsCued((CueType)11)) {
			((Sprite_Hole *)(AlpoSprite *)pet.m_second)->Dig(false);
			int angle = NormalizeAngleFunc(pet.GetSpriteRotation1(&pet) + rand2(-5, 5));
			pet.m_activities.m_180->DoDirtFillAnimation(pet.GetBallPoint(pet.MapFromUBall((UBall)27)), angle);
		}
	}
	if (pet.IsCued((CueType)13))
		pet.m_4b99 = true;
	if (pet.m_action == 0x19b && pet.IsCued((CueType)3)) {
		pfvector<AlpoSprite *, const char *> toys(0);
		AdjMatch match((EMatch)0);
		match.Append((EAdj)7, (ETest)0, 17);
		int n = GetAlpoList(toys, match, 0);
		ToySprite *toy;
		if (n < 3 && (toy = dynamic_cast<ToySprite *>(XDownload::DLLNew((ELoadType)2, "\\Resource\\Toyz\\Hair Ball.toy", 0))) != 0) {
			toy->InitToy(true, 0);
			XTPoint<int> mouth = pet.GetBallPoint(pet.MapFromUBall((UBall)3));
			toy->SetDrawPoint(mouth);
			XTPoint<int> push;
			push.Set(0, 0);
			ProjectPoint(&push, pet.GetSpriteRotation1(&pet), 10);
			toy->SetVelocity(push);
			pet.m_goalManager->GetActiveGoalToken()->m_plan.m_first = toy;
		} else
			pet.m_goalManager->GetActiveGoalToken()->m_plan.m_first = g_CursorSprite;
		pet.m_internals.m_00d1 = pet.GetTraitValue2(&pet, (BehaviorTrait)11) > 0 && PercentChance(50);
	}
	if (pet.m_4b99) {
		if (pet.IsCued((CueType)14) && PercentChance(50)) {
			pet.m_petzInfo->m_biorhythms[0].Increment(pet.MapTraitToRange((BehaviorTrait)0, 1, 3));
			if (PercentChance(20))
				pet.MapAndPlayPetSound((PetSoundType)19);
		}
		if (pet.IsCued((CueType)15) && PercentChance(10))
			pet.MapAndPlayPetSound((PetSoundType)20);
		if (pet.IsCued((CueType)16))
			pet.MapAndPlayPetSound((PetSoundType)8);
	}
	if (result & 1)
		pet.m_goalManager->SetPlanStepStatus((PlanStatus)3);
}

bool PetSprite::IsLocomotionTargetReached(AlpoSprite *sprite)
{
	if (sprite) {
		int reach, low, high, most;
		bool isToMiddle;
		if (m_locomote.m_68) {
			reach = m_internals.m_0000;
			low = -128;
			high = 128;
			most = 128;
			isToMiddle = false;
		} else {
			reach = m_locomote.m_reach;
			low = m_locomote.m_lowest;
			high = m_locomote.m_highest;
			most = m_locomote.m_mostTurn;
			isToMiddle = m_locomote.m_toMiddle;
		}
		XTPoint<int> there = GetSpriteLocation1(sprite);
		XTPoint<int> here = GetSpriteLocation1(this);
		int distance = Distance(there, here);
		if (!isToMiddle) {
			XTRect<int, long> other = GetSpriteDrawRect1(sprite);
			XTRect<int, long> own = GetSpriteDrawRect1(this);
			distance -= Width(other) / 2 + Width(own) / 2;
		}
		if (distance <= reach) {
			bool isTurned;
			if (!IsSpriteInShelf1(sprite) && !IsSpriteAboveHorizon1(sprite)) {
				int end = high;
				if (low > high)
					end += 256;
				isTurned = GetSpriteRotation1(this) >= low && GetSpriteRotation1(this) <= end;
			} else
				isTurned = GetSpriteRotation1(this) >= 64 || GetSpriteRotation1(this) <= -64;
			XTPoint<int> target = GetSpriteLocation1(m_locomote.m_goTo);
			int angle = PtToPtAngle(&here, &target);
			if (angle == 0x7fff)
				angle = 0;
			angle = Abs(NormalizeAngleFunc(GetSpriteRotation1(this) - angle));
			if (isTurned && most >= angle)
				return true;
		}
	}
	return false;
}

bool PetSprite::GetOnscreenIfNeeded(XTPoint<int> *to)
{
	XTRect<int, long> rect = GetSpriteDrawRect1(this);
	int right = g_ShlGlobals->m_screen.right - 50;
	int left = g_ShlGlobals->m_screen.left + 50;
	int bottom = g_ShlGlobals->m_screen.bottom - 50;
	int top = g_ShlGlobals->m_screen.top + 50;
	bool isRight = rect.left > right;
	bool isLeft = rect.right < left;
	bool isBelow = rect.top > bottom;
	bool isAbove = rect.bottom < top;
	if ((isRight || isLeft || isBelow || isAbove) && !GetIsNewborn()) {
		dprintf("### NOT ONSCREEN ENOUGH; LOCOMOTING ONSCREEN");
		*to = GetSpriteLocation1(this);
		if (isRight)
			to->x = right - m_internals.m_0000;
		if (isLeft)
			to->x = left + m_internals.m_0000;
		if (isBelow)
			to->y = bottom - m_internals.m_0004;
		if (isAbove)
			to->y = top + m_internals.m_0004;
		return true;
	}
	return false;
}

void PetSprite::TargetACornerToAvoidSprite(AlpoSprite *sprite, XTPoint<int> *to)
{
	int x = Width(g_ShlGlobals->m_screen) / 2 + g_ShlGlobals->m_screen.left;
	int y = Height(g_ShlGlobals->m_screen) / 2 + g_ShlGlobals->m_screen.top;
	bool isToRight, isToBottom;
	if (!sprite) {
		isToRight = percentChance(50);
		isToBottom = percentChance(50);
	} else {
		isToRight = GetSpriteLocation1(sprite).x < x;
		isToBottom = GetSpriteLocation1(sprite).y < y;
	}
	if (isToRight) {
		if (isToBottom) {
			to->x = g_ShlGlobals->m_screen.right - m_internals.m_0000 / 2;
			to->y = g_ShlGlobals->m_screen.bottom - m_internals.m_0004 / 2 * 2;
		} else {
			to->x = g_ShlGlobals->m_screen.right - m_internals.m_0000 / 2;
			to->y = g_ShlGlobals->m_screen.top + m_internals.m_0004 / 2 * 2;
		}
	} else {
		if (isToBottom) {
			to->x = g_ShlGlobals->m_screen.left + m_internals.m_0000 / 2;
			to->y = g_ShlGlobals->m_screen.bottom - m_internals.m_0004 / 2 * 2;
		} else {
			to->x = g_ShlGlobals->m_screen.left + m_internals.m_0000 / 2;
			to->y = g_ShlGlobals->m_screen.top + m_internals.m_0004 / 2 * 2;
		}
	}
}

ScreenArea PetSprite::GetSpriteScreenArea(AlpoSprite *sprite)
{
	XTPoint<int> p = GetSpriteLocation1(sprite);
	XTRect<int, long> inner;
	inner.left = g_ShlGlobals->m_screen.left + m_internals.m_0000 / 2;
	inner.right = g_ShlGlobals->m_screen.right - m_internals.m_0000 / 2;
	inner.top = g_ShlGlobals->m_screen.top + m_internals.m_0004 / 2;
	inner.bottom = g_ShlGlobals->m_screen.bottom - m_internals.m_0004 / 2;
	if (p.y <= inner.bottom && p.y >= inner.top && p.x <= inner.right && p.x >= inner.left)
		return (ScreenArea)1;
	if (p.y <= g_ShlGlobals->m_screen.bottom && p.y >= g_ShlGlobals->m_screen.top && p.x <= g_ShlGlobals->m_screen.right && p.x >= g_ShlGlobals->m_screen.left)
		return (ScreenArea)2;
	return (ScreenArea)3;
}

// guessed, like AlpoSprite::GetHostSprite: the area that this one lies in, if it is one; that it is a call is proven
static inline Area *GetArea(AlpoSprite *sprite) { return sprite->m_host ? dynamic_cast<Area *>((Host *)sprite->m_host) : 0; }

void PetSprite::BumpAnyToys()
{
	if (IsShelfHere0() && GetIsBehind(*g_Case, true) && g_Case->GetDrawRect().DoesIsect(GetDrawRect()))
		return;
	pfvector<XTSmartPtr<AlpoSprite *>, const char *> toys(0);
	int n = GetAllToys(false, 0, toys, false, false);
	XTRect<int, long> rect = GetDrawRect();
	rect.Size(-10, -10);
	for (int i = 0; i < n; i++) {
		if (toys[i] && toys[i] != m_locomote.m_goTo && !GetSpriteHoldingSprite1(toys[i]) && toys[i]->GetAdjValue((EAdj)8) < 100
			&& GetArea(toys[i])) {
			XTRect<int, long> other = GetSpriteDrawRect1(toys[i]);
			bool isHit = rect.DoesIsect(other);
			if (isHit) {
				XTPoint<int> push = { 0, 0 };
				if (!toys[i]->GetRooted()) {
					ProjectPoint(&push, GetSpriteRotation1(this) + rand2(-40, 40), rand2(5, 15));
					toys[i]->SetVelocity(push);
				}
				if (percentChance(80))
					toys[i]->SetUsed(this);
			}
		}
	}
}

bool PetSprite::CheckForCustomLocomoteConditions()
{
	if (m_internals.m_001c > 0) {
		switch (m_locomote.m_gait) {
		case 2:
			if (GetAdjValue((EAdj)1) == 1) {
				XTPoint<int> toy = GetAndrewFuturePoint(10, GetSpriteDrawPointLog(m_locomote.m_goTo, 0), GetSpriteDrawPointLog(m_locomote.m_goTo, 1));
				XTPoint<int> own = GetMyLocomoteFuturePt(10);
				UAction action;
				XTPoint<int> target;
				if (g_ShlGlobals->m_screen.Contains(toy) && ComputeCatchToyStuff(own, toy, &action, &target, (UAction)0)) {
					UAction again;
					int frames = GetNumFramesInJumpOrSkid(action);
					toy = GetAndrewFuturePoint(frames, GetSpriteDrawPointLog(m_locomote.m_goTo, 0), GetSpriteDrawPointLog(m_locomote.m_goTo, 1));
					own = GetMyLocomoteFuturePt(frames);
					if (g_ShlGlobals->m_screen.Contains(toy) && ComputeCatchToyStuff(own, toy, &again, &target, action)) {
						m_locomote.m_catchAction = action;
						m_3ccc = target;
						return true;
					}
				}
			}
			break;
		}
	}
	return false;
}

int PetSprite::GetNumFramesInJumpOrSkid(UAction action)
{
	switch (action) {
	case 0x33: return 9;
	case 0x3c: return 9;
	case 0x3d: return 8;
	case 0x3b: return 7;
	case 0x31: return 15;
	case 0x32: return 10;
	case 0x34: return 10;
	default: return 10;
	}
}

bool PetSprite::ComputeCatchToyStuff(XTPoint<int> own, XTPoint<int> toy, UAction *action, XTPoint<int> *target, UAction wanted)
{
	XTPoint<int> here = GetSpriteLocation1(this);
	int angle = PtToPtAngle(&here, &toy);
	if (angle == 0x7fff)
		angle = 0;
	int distance = Distance(toy, own);
	int neutral = m_neutral;
	bool isTired = GetPetBiorhythm2(this, (PetBiorhythm)8) <= 25;
	if (Abs(angle) > 96 && toy.y < own.y && distance < 400 && neutral == MapFromUNeutral((UNeutral)(isTired ? 10 : 9))) {
		if (!wanted) {
			if (GetPetBiorhythm2(this, (PetBiorhythm)8) < 5 && percentChance(50))
				return false;
			if (isTired && percentChance(MapTraitToRange((BehaviorTrait)5, 100, 50)))
				return false;
			if (!g_ShlGlobals->m_30)
				*action = (UAction)0x3c;
			else {
				bool isBrave = percentChance(MapTraitToRange((BehaviorTrait)5, 0, 100));
				*action = (UAction)(isTired ? isBrave ? 0x3d : 0x3c : isBrave ? PickFrom2(0x33, 0x34) : 0x32);
			}
		} else
			*action = wanted;
	} else {
		if (Abs(NormalizeAngleFunc(GetSpriteRotation1(this) - angle)) >= 32 || neutral != MapFromUNeutral((UNeutral)(isTired ? 10 : 9)))
			return false;
		if (!wanted)
			wanted = (UAction)(GetPetBiorhythm2(this, (PetBiorhythm)8) > 25 && g_ShlGlobals->m_30 ? 0x31 : 0x3b);
		if (distance >= GetNumFramesInJumpOrSkid(wanted) * 10)
			return false;
		*action = wanted;
	}
	*target = toy;
	return true;
}

bool PetSprite::CheckForBlendAlign()
{
	switch (m_locomote.m_gait) {
	case 1:
	case 2: {
		int neutral = m_neutral;
		if (neutral == MapFromUNeutral((UNeutral)9) || neutral == MapFromUNeutral((UNeutral)10) || neutral == MapFromUNeutral((UNeutral)1))
			return false;
		int frames = neutral == MapFromUNeutral((UNeutral)5) ? 4 : 15;
		XTPoint<int> toy = GetAndrewFuturePoint(frames, GetSpriteDrawPointLog(m_locomote.m_goTo, 0), GetSpriteDrawPointLog(m_locomote.m_goTo, 1));
		XTPoint<int> here = GetSpriteLocation1(this);
		int angle = PtToPtAngle(&here, &toy);
		if (angle == 0x7fff)
			angle = 0;
		int distance = Distance(toy, here);
		if (distance < 75) {
			if (distance <= m_3c6c) {
				m_3c6c = distance;
				m_3c68 = true;
			} else if (m_3c68)
				break;
		}
		if (g_ShlGlobals->m_screen.Contains(toy) && Abs(NormalizeAngleFunc(GetSpriteRotation1(this) - angle)) < 32 && distance < 75) {
			m_4b7c = true;
			SaveEnvironment(false);
			ResetStack((ResetType)1, 5);
			PushTransitionToNeutralPos(MapFromUNeutral((UNeutral)1));
			int result;
			do
				result = ScriptSprite::PopScript();
			while (!(result & 1));
			XTPoint<int> ball = GetBallPoint(m_3cb8);
			distance = Distance(ball, toy);
			RestoreEnvironment();
			if (distance < 30) {
				m_locomote.m_002c = true;
				m_3ccc = toy;
				return true;
			}
			if (distance > m_3c70)
				break;
			m_3c70 = distance;
			return false;
		}
		if (!m_4b7c)
			return false;
		break;
	}
	}
	m_locomote.m_0044 = true;
	return false;
}

XTPoint<int> PetSprite::GetMyLocomoteFuturePt(int frames)
{
	return MakePoint(m_locomote.m_here.x + (m_locomote.m_here.x - m_locomote.m_before.x) * frames, m_locomote.m_here.y + (m_locomote.m_here.y - m_locomote.m_before.y) * frames);
}

void PetSprite::StartLocomotionLayering(UAction action)
{
	if (!m_locomote.m_60 && g_ShlGlobals->m_30 && action) {
		switch (action) {
		case 0x67:
			PushLayeredUAction((UAction)0x66, 1, 1);
			break;
		case 0x6a:
			PushLayeredUAction((UAction)0x69, 1, 1);
			break;
		case 0x6d:
			PushLayeredUAction((UAction)0x6c, 1, 1);
			break;
		case 0x70:
			PushLayeredUAction((UAction)0x6f, 1, 1);
			break;
		}
		m_locomote.m_60 = action;
	}
}

void PetSprite::StopLocomotionLayering()
{
	if (m_locomote.m_60 && g_ShlGlobals->m_30) {
		switch (m_locomote.m_60) {
		case 0x67:
			PushLayeredUAction((UAction)0x68, 1, 1);
			break;
		case 0x6a:
			PushLayeredUAction((UAction)0x6b, 1, 1);
			break;
		case 0x6d:
			PushLayeredUAction((UAction)0x6e, 1, 1);
			break;
		case 0x70:
			PushLayeredUAction((UAction)0x71, 1, 1);
			break;
		}
		m_locomote.m_60 = (UAction)0;
	}
}

void PetSprite::DoLocomoteHeadTracking(int distance)
{
	bool isProud = GetTraitValue2(this, (BehaviorTrait)9) > 50;
	if (m_locomote.m_7c)
		SetHeadTracking(true, m_locomote.m_7c, (HeadTrackMode)(IsSpriteInShelf1(m_locomote.m_7c) ? 1 : m_locomote.m_headTrack), 2500, false);
	else if (isProud && distance > 300)
		SnootyNose();
	else if (m_internals.m_carrying)
		EyeTrackSprite1(0);
	else if (m_locomote.m_gait == 4)
		LookForward();
	else if (m_locomote.m_goTo == g_CursorSprite || distance > 300 && percentChance(50))
		LookAtUser();
	else
		SetHeadTracking(true, m_locomote.m_goTo, (HeadTrackMode)(IsSpriteInShelf1(m_locomote.m_goTo) ? 1 : m_locomote.m_headTrack), 2500, false);
}
