// States of a pet that reaches something: it takes it, carries, drops or throws it, or rides on it. The name of the file is guessed.
#include "PetzCommon.h"
#include <math.h>
#include <stdlib.h>
#include "XStruct.h"
#include "Sprites.h"
#include "Affinity.h"
#include "ShlGlobals.h"
#include "GoalManager.h"
#include "States.h"
#include "Area.h"
#include "Oberon.h"
#include "ScriptVerbs.h"
#include "DxSound.h"

// The other one is known to be a pet here. How the authors wrote this is not known.
#define Pet(P) ((PetSprite *)(AlpoSprite *)(P))

// Until CharacterSprite.h has two points instead of the rectangle m_3ca8: where the other one is taken. Names guessed.
#define m_dockPlace(P) (*(XTPoint<int> *)&(P).m_3ca8.left)
#define m_carryPlace(P) (*(XTPoint<int> *)&(P).m_3ca8.right)

// guessed name
static inline int Distance(const XTPoint<int> &a, const XTPoint<int> &b)
{
	int x = a.x - b.x;
	int y = a.y - b.y;
	return _fround(sqrt((double)(y * y + x * x)));
}

StateBlendDock::StateBlendDock() : State(18, 'DEF ')
{
}

StateBlendDock::StateBlendDock(const StateBlendDock &other) : State(other)
{
}

void StateBlendDock::Execute(CharacterSprite &sprite, bool isNew, bool isLeaving)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	if (isNew) {
		pet.m_3ccc = pet.GetSpriteLocation1(pet.m_other);
		if (pet.m_3c7c)
			pet.PushLayeredUAction((UAction)0x209, 1, 0);
		pet.PushTransitionToNeutralPos(pet.MapFromUNeutral((UNeutral)1));
	}
	if (isLeaving)
		return;
	int result;
	if (pet.PopScript(&result))
		return;
	if (pet.m_3c7c && ((result & 1) || pet.IsCued((CueType)2) || pet.IsLayerCued((CueType)2))) {
		if (pet.IsSafeToAttachSprite(pet.m_other, pet.m_3cb8, 30)) {
			if (pet.IsThisAPet(pet.m_other)) {
				pet.AttachSprite(pet.m_other, pet.m_3cb8, (E3DToyAttach)0, Pet(pet.m_other)->AmICatlike() ? 36 : 54, 0, true, (EStackMode)0);
				pet.SetPetIAmCarrying(Pet(pet.m_other));
			} else {
				pet.AttachSprite(pet.m_other, pet.m_3cb8, (E3DToyAttach)0, -1, 0, true, (EStackMode)0);
				pet.m_other->SetUsed(&pet);
			}
		}
	}
	if (result & 1) {
		if (pet.m_3300 || pet.m_internals.m_carrying == pet.m_other) {
			pet.m_goalManager->SetPlanStepStatus((PlanStatus)3);
			return;
		}
		if (!pet.m_3c7c && pet.IsPositionSafeToAttachSprite(pet.m_other, pet.m_3cb8, 30)) {
			pet.m_goalManager->SetPlanStepStatus((PlanStatus)3);
			return;
		}
		pet.m_goalManager->SetPlanStepStatus((PlanStatus)4);
	}
}

StateBounceDock::StateBounceDock() : State(19, 'DEF ')
{
}

StateBounceDock::StateBounceDock(const StateBounceDock &other) : State(other)
{
}

void StateBounceDock::Execute(CharacterSprite &sprite, bool isNew, bool isLeaving)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	if (isNew) {
		pet.m_recentFlags.m_0014 = false;
		if (PercentChance(0) && pet.GetNeutral() == pet.MapFromUNeutral((UNeutral)5))
			pet.m_action = (UAction)0x48;
		else if (g_ShlGlobals->m_30 && (pet.GetIsAdult() || !PercentChance(50)))
			pet.m_action = (UAction)0x45;
		else
			pet.m_action = (UAction)0x46;
		pet.m_3ccc = pet.GetBounceDockPoint(pet.m_other, pet.m_3c84);
		pet.m_3ccc.x += pet.m_3c8c.x;
		pet.m_3ccc.y += pet.m_3c8c.y;
		bool isApart = pet.IsShelfHere0() && pet.IsSpriteJuxtaposedWithShelf1(&pet, true) != pet.IsSpriteJuxtaposedWithShelf1(pet.m_other, true);
		if (!pet.IsPointAboveHorizon1(pet.m_3ccc) && !isApart) {
			int angle;
			if (pet.m_3c88 != -999) {
				if (pet.IsThisAPet(pet.m_second))
					angle = NormalizeAngleFunc(pet.GetSpriteRotation1(pet.m_second) + pet.m_3c88);
				else
					angle = pet.m_3c88;
			} else if (pet.m_3ccc.y - g_Oberon.m_0004->GetHorizonAt(pet.m_3ccc) < 50) {
				angle = pet.GetSpriteRotation1(&pet);
				if (angle >= 0 && angle < 96)
					angle = rand2(96, 127);
				else if (angle <= 0 && angle > -96)
					angle = rand2(-127, -96);
			} else
				angle = pet.GetAngleBetweenSprites2(pet.m_other, &pet);
			angle = NormalizeAngleFunc(angle);
			XTPoint<int> there = pet.GetBallPointAfterSimulation(pet.MapFromUBall((UBall)6), pet.MapFromUAction((UAction)pet.m_3c74), -1, angle, pet.m_3ccc, pet.m_3cb8);
			pet.PushScriptElements(VERB_SET_FUDGER_RATE, 0, 2000, VERB_SET_FUDGER_TARGET, 0, angle, VERB_ALIGN_BALL_TO_PT_SETUP, pet.MapFromUBall((UBall)6), there.x, there.y, VERB_END);
			pet.m_4b80 = there;
		} else
			pet.m_action = (UAction)1;
		pet.PushUAction(pet.m_action);
	}
	if (isLeaving) {
		pet.m_recentFlags.m_0014 = true;
		return;
	}
	int result;
	if (pet.PopScript(&result))
		return;
	if (pet.IsCued((CueType)0)) {
		XTPoint<int> here = pet.GetBallPoint(pet.MapFromUBall((UBall)6));
		XTRect<int, long> rect = pet.GetSpriteDrawRect1(&pet);
		rect.Offset(pet.m_4b80.x - here.x, pet.m_4b80.y - here.y);
		pet.SetDrawRect(rect);
		if (pet.m_other->GetAdjValue((EAdj)2) == 22)
			pet.m_other->SetUsed(&pet);
	}
	if (result & 1) {
		XTPoint<int> there = pet.GetBounceDockPoint(pet.m_other, pet.m_3c84);
		there += pet.m_3c8c;
		bool isNear = Distance(pet.m_3ccc, there) <= pet.m_3c78;
		const XTPoint<int> &here = pet.GetBallPoint(pet.MapFromUBall((UBall)6));
		int distance = Distance(pet.m_4b80, here);
		if (isNear && distance <= 15 && pet.m_action != 1) {
			pet.m_goalManager->SetPlanStepStatus((PlanStatus)3);
			return;
		}
		pet.m_goalManager->SetPlanStepStatus((PlanStatus)4);
	}
}

StateBounceContactDock::StateBounceContactDock() : State(21, 'DEF ')
{
}

StateBounceContactDock::StateBounceContactDock(const StateBounceContactDock &other) : State(other)
{
}

void StateBounceContactDock::Execute(CharacterSprite &sprite, bool isNew, bool isLeaving)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	if (isNew) {
		pet.m_3ca0 = pet.GetSpriteLocation1(pet.m_other);
		m_dockPlace(pet) = pet.m_other->GetBallPoint(pet.m_3c84);
		if (pet.IsShelfHere0() && pet.IsSpriteJuxtaposedWithShelf1(&pet, true) != pet.IsSpriteJuxtaposedWithShelf1(pet.m_other, true))
			pet.m_action = (UAction)1;
		else {
			if (pet.m_3c88 != -999) {
				int angle = NormalizeAngleFunc(pet.GetSpriteRotation1(pet.m_other) + pet.m_3c88);
				pet.PushScriptElements(VERB_SET_FUDGER_RATE, 0, 2000, VERB_SET_FUDGER_TARGET, 0, angle, VERB_END);
			}
			if (pet.m_3c80 == pet.MapFromUBall((UBall)22))
				pet.m_fudgers[43].SetFudgerNow(100);
			pet.PushScriptElements(VERB_ALIGN_BALL_TO_PT_SETUP, pet.m_3c80, m_dockPlace(pet).x, m_dockPlace(pet).y, VERB_END);
		}
		pet.PushUAction(pet.m_action);
		pet.m_4b80 = m_dockPlace(pet);
	}
	if (isLeaving) {
		pet.m_fudgers[0].Reset();
		return;
	}
	const XTPoint<int> &there = pet.GetSpriteLocation1(pet.m_other);
	if (pet.ArePointsTooFarApart(there, pet.m_3ca0, pet.m_action == 0xe0 ? 30 : 15)) {
		pet.m_goalManager->SetPlanStepStatus((PlanStatus)4);
		return;
	}
	int result;
	if (pet.PopScript(&result))
		return;
	if (pet.IsCued((CueType)0)) {
		XTPoint<int> here = pet.GetBallPoint(pet.m_3c84);
		XTRect<int, long> rect = pet.GetSpriteDrawRect1(&pet);
		rect.Offset(pet.m_4b80.x - here.x, pet.m_4b80.y - here.y);
		pet.SetDrawRect(rect);
	}
	if (result & 1) {
		if (pet.m_action != 1) {
			pet.m_goalManager->SetPlanStepStatus((PlanStatus)3);
			return;
		}
		pet.m_goalManager->SetPlanStepStatus((PlanStatus)4);
	}
}

StateCarryPetDock::StateCarryPetDock() : State(22, 'DEF ')
{
}

StateCarryPetDock::StateCarryPetDock(const StateCarryPetDock &other) : State(other)
{
}

void StateCarryPetDock::Execute(CharacterSprite &sprite, bool isNew, bool isLeaving)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	if (isNew) {
		m_carryPlace(pet) = pet.m_other->GetBallPoint(pet.m_other->MapFromUBall((UBall)2));
		if (pet.IsShelfHere0() && pet.IsSpriteJuxtaposedWithShelf1(&pet, true) != pet.IsSpriteJuxtaposedWithShelf1(pet.m_other, true))
			pet.m_action = (UAction)1;
		else {
			pet.m_4b80 = m_carryPlace(pet);
			pet.m_4b80.y -= 20;
			pet.PushScriptElements(VERB_ALIGN_BALL_TO_PT_SETUP, pet.MapFromUBall((UBall)3), pet.m_4b80.x, pet.m_4b80.y, VERB_END);
			pet.m_action = (UAction)0x45;
		}
		pet.PushUAction(pet.m_action);
	}
	if (isLeaving)
		return;
	if (pet.ArePointsTooFarApart(pet.m_other->GetBallPoint(pet.m_other->MapFromUBall((UBall)2)), m_carryPlace(pet), 15)) {
		pet.m_goalManager->SetPlanStepStatus((PlanStatus)4);
		return;
	}
	int result;
	if (pet.PopScript(&result))
		return;
	if (pet.IsCued((CueType)0)) {
		XTPoint<int> here = pet.GetBallPoint(pet.MapFromUBall((UBall)3));
		XTRect<int, long> rect = pet.GetSpriteDrawRect1(&pet);
		rect.Offset(pet.m_4b80.x - here.x, pet.m_4b80.y - here.y);
		pet.SetDrawRect(rect);
	}
	if (result & 1) {
		if (pet.m_action != 1) {
			pet.m_goalManager->SetPlanStepStatus((PlanStatus)3);
			return;
		}
		pet.m_goalManager->SetPlanStepStatus((PlanStatus)4);
	}
}

StateSkidorJumpDock::StateSkidorJumpDock() : State(20, 'DEF ')
{
}

StateSkidorJumpDock::StateSkidorJumpDock(const StateSkidorJumpDock &other) : State(other)
{
}

void StateSkidorJumpDock::Execute(CharacterSprite &sprite, bool isNew, bool isLeaving)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	if (isNew) {
		pet.PushScriptElements(VERB_ALIGN_BALL_TO_PT_SETUP, pet.m_3cb8, pet.m_3ccc.x, pet.m_3ccc.y, VERB_END);
		pet.PushUAction(pet.m_action);
		int grace = pet.GetTraitValue2(&pet, (BehaviorTrait)5);
		bool isClumsy = pet.GetPetBiorhythm2(&pet, (PetBiorhythm)8) < PetzInfo::GetAdultAge() && grace < 75;
		pet.m_4b98 = pet.m_action == 0x39 && (PercentChance(10) || grace < 20 && PercentChance(90) || isClumsy);
		if (pet.m_4b98 && grace > 25)
			pet.m_4b98 = PercentChance(pet.MapTraitToRange((BehaviorTrait)5, 100, 0));
		if (pet.m_4b98) {
			pet.PushUAction((UAction)0x3a);
			if (isClumsy)
				pet.IncrementTraitValue3(&pet, (BehaviorTrait)5, rand2(1, 3));
		}
	}
	if (isLeaving)
		return;
	int result;
	if (pet.PopScript(&result))
		return;
	if (pet.IsCued((CueType)2) && pet.IsSafeToAttachSprite(pet.m_other, pet.m_3cb8, 50) && !pet.m_4b98) {
		pet.AttachSprite(pet.m_other, pet.m_3cb8, (E3DToyAttach)0, -1, 0, true, (EStackMode)0);
		pet.m_other->SetUsed(&pet);
		pet.m_goalManager->SetPlanStepStatus((PlanStatus)3);
		return;
	}
	if (result & 1)
		pet.m_goalManager->SetPlanStepStatus((PlanStatus)4);
}

StateBounceToRotation::StateBounceToRotation() : State(23, 'DEF ')
{
}

StateBounceToRotation::StateBounceToRotation(const StateBounceToRotation &other) : State(other)
{
}

void StateBounceToRotation::Execute(CharacterSprite &sprite, bool isNew, bool isLeaving)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	if (isNew) {
		pet.PushScriptElements(VERB_SET_FUDGER_RATE, 0, 2000, VERB_SET_FUDGER_TARGET, 0, pet.m_3cd4, VERB_END);
		if (g_ShlGlobals->m_30 && (pet.GetIsAdult() || !PercentChance(50)))
			pet.m_action = (UAction)0x45;
		else
			pet.m_action = (UAction)0x46;
		pet.PushUAction(pet.m_action);
	}
	if (isLeaving) {
		pet.m_fudgers[0].Reset();
		return;
	}
	int result;
	if (pet.PopScript(&result))
		return;
	if (result & 1) {
		if (pet.m_nextBallState.m_rotation.m_angle == pet.m_3cd4)
			pet.m_goalManager->SetPlanStepStatus((PlanStatus)3);
		else
			pet.m_goalManager->SetPlanStepStatus((PlanStatus)4);
	}
}

StatePickUpSprite::StatePickUpSprite() : State(24, 'DEF ')
{
}

StatePickUpSprite::StatePickUpSprite(const StatePickUpSprite &other) : State(other)
{
}

void StatePickUpSprite::Execute(CharacterSprite &sprite, bool isNew, bool isLeaving)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	if (isNew) {
		pet.LookForward();
		if (pet.GetDependentID() != -1 && pet.m_other == g_Oberon.FindPet(pet.GetDependentID()) && pet.m_goalManager->GetActiveGoalToken()->m_plan.m_index != 0x24)
			pet.m_action = (UAction)0x4d;
		pet.PushUAction(pet.m_action);
	}
	if (isLeaving)
		return;
	int result;
	if (pet.PopScript(&result))
		return;
	if (pet.IsCued((CueType)2)) {
		if (pet.GetIsDependent() && pet.m_other->GetAdjValue((EAdj)8) >= 30) {
			pet.m_other->SetUsed(&pet);
			pet.m_goalManager->SetPlanStepStatus((PlanStatus)4);
			return;
		}
		if (pet.m_second) {
			g_Oberon.MoveAlpoToHere(*pet.m_other, -1);
			const XTPoint<int> &there = pet.GetBallPoint(pet.m_3cc8);
			pet.m_other->SetDrawPoint(there);
		}
		if (pet.IsSafeToAttachSprite(pet.m_other, pet.m_3cc8, 30)) {
			if (pet.IsThisAPet(pet.m_other)) {
				pet.AttachSprite(pet.m_other, pet.m_3cc8, (E3DToyAttach)0, Pet(pet.m_other)->AmICatlike() ? 36 : 54, 0, true, (EStackMode)0);
				pet.SetPetIAmCarrying(Pet(pet.m_other));
			} else {
				if (pet.m_4b98 && pet.m_other->GetIsChrz())
					pet.m_4b98 = false;
				if (pet.m_4b98) {
					pet.m_recentFlags.m_0004 = true;
					pet.IngestSprite(pet.m_other);
				} else {
					pet.AttachSprite(pet.m_other, pet.m_3cc8, (E3DToyAttach)pet.m_3cc4, -1, 0, true, (EStackMode)0);
					pet.m_other->SetUsed(&pet);
				}
			}
		}
	}
	if (result & 1) {
		if (pet.m_3300 != pet.m_other && pet.m_internals.m_carrying != pet.m_other && !pet.m_4b98) {
			pet.m_goalManager->SetPlanStepStatus((PlanStatus)4);
			return;
		}
		pet.m_goalManager->SetPlanStepStatus((PlanStatus)3);
	}
}

StateDropSprite::StateDropSprite() : State(25, 'DEF ')
{
}

StateDropSprite::StateDropSprite(const StateDropSprite &other) : State(other)
{
}

void StateDropSprite::Execute(CharacterSprite &sprite, bool isNew, bool isLeaving)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	if (isNew) {
		if (pet.GetDependentID() != -1 && pet.GetPetIAmCarrying() == g_Oberon.FindPet(pet.GetDependentID()))
			pet.m_action = (UAction)0x4f;
		pet.PushUAction(pet.m_action);
	}
	if (isLeaving)
		return;
	int result;
	if (pet.PopScript(&result))
		return;
	if (pet.IsCued((CueType)3)) {
		ScriptSprite *held = pet.GetControlSprite();
		if (pet.m_internals.m_carrying) {
			pet.SetPetIAmCarrying(0);
			pet.PlaySoundIndex(Rand(7) + (pet.AmICatlike() ? 306 : 357), false, 90, 0, 0);
		}
		pet.DetachSprites(-1, 666);
		if (pet.m_second && held)
			pet.m_second->MoveAlpoInside(*(AlpoSprite *)held, 0);
	}
	if (result & 1)
		pet.m_goalManager->SetPlanStepStatus((PlanStatus)3);
}

StateThrowSprite::StateThrowSprite() : State(26, 'DEF ')
{
}

StateThrowSprite::StateThrowSprite(const StateThrowSprite &other) : State(other)
{
}

void StateThrowSprite::Execute(CharacterSprite &sprite, bool isNew, bool isLeaving)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	if (isNew)
		pet.PushUAction(pet.m_action);
	if (isLeaving)
		return;
	int result;
	if (pet.PopScript(&result))
		return;
	if (pet.IsCued((CueType)3)) {
		AlpoSprite *held = (AlpoSprite *)(ScriptSprite *)pet.m_3300;
		XTPoint<int> push;
		push.Set(0, 0);
		pet.DetachSprites(-1, 666);
		if (held) {
			int length = pet.IsThisAMouse(held) ? 80 : 50;
			ProjectPoint(&push, rand2(96, 128) * PickFrom2(1, -1), length);
			held->SetVelocity(push);
		}
	}
	if (result & 1)
		pet.m_goalManager->SetPlanStepStatus((PlanStatus)3);
}

StateRegrabSprite::StateRegrabSprite() : State(27, 'DEF ')
{
}

StateRegrabSprite::StateRegrabSprite(const StateRegrabSprite &other) : State(other)
{
}

void StateRegrabSprite::Execute(CharacterSprite &sprite, bool isNew, bool isLeaving)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	if (isNew)
		pet.PushUAction((UAction)0x59);
	if (isLeaving)
		return;
	int result;
	if (pet.PopScript(&result))
		return;
	if (pet.IsCued((CueType)2)) {
		pet.DetachSprites(-1, 666);
		pet.AttachSprite(pet.m_other, pet.MapFromUBall((UBall)3), (E3DToyAttach)pet.m_3cc4, -1, 0, true, (EStackMode)0);
	}
	if (result & 1) {
		if (pet.m_3300 == pet.m_other)
			pet.m_goalManager->SetPlanStepStatus((PlanStatus)3);
		else
			pet.m_goalManager->SetPlanStepStatus((PlanStatus)4);
	}
}

XTPoint<int> PetSprite::GetBounceDockPoint(AlpoSprite *sprite, int ball)
{
	if (ball == -1) {
		XTPoint<int> p = GetSpriteLocation1(sprite);
		int horizon = g_Oberon.m_0004->GetHorizonAt(p);
		if (horizon > p.y) {
			XTRect<int, long> rect = GetSpriteDrawRect1(sprite);
			if (rect.bottom >= horizon)
				p.y = horizon + 1;
		}
		return p;
	}
	if (ball == MapFromUBall((UBall)29))
		return GetSpriteLocation1(m_4ae4);
	return sprite->GetBallPoint(ball);
}

StateJumpOnAndRideSprite::StateJumpOnAndRideSprite() : State(28, 'DEF ')
{
}

StateJumpOnAndRideSprite::StateJumpOnAndRideSprite(const StateJumpOnAndRideSprite &other) : State(other)
{
}

void StateJumpOnAndRideSprite::Execute(CharacterSprite &sprite, bool isNew, bool isLeaving)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	if (isNew) {
		pet.m_4b7c = false;
		pet.m_4b98 = false;
		pet.m_4b78 = 0;
		pet.m_4b9c = 0;
		pet.m_fudgers[0].SetIsAimOff(false);
		pet.m_fudgers[0].SetDriftTarget(pet.m_4b9c);
		pet.SetDepth(pet.m_other, 3);
		pet.PushScriptElements(VERB_ALIGN_BALL_TO_PT_SETUP, pet.MapFromUBall((UBall)20), pet.m_3ccc.x, pet.m_3ccc.y, VERB_END);
		pet.PushUAction((UAction)0x53);
	}
	if (isLeaving) {
		pet.SetDepth(0, -1);
		pet.m_fudgers[0].SetDriftTarget(0);
		pet.m_fudgers[0].SetIsAimOff(true);
		return;
	}
	if (PercentChance(10))
		pet.MakeVocalSound(0);
	int result;
	if (pet.PopScript(&result))
		return;
	if (pet.IsCued((CueType)0)) {
		XTPoint<int> there = pet.GetSpriteLocation1(pet.m_other);
		if (Distance(pet.m_3ccc, there) > 25) {
			pet.m_goalManager->SetPlanStepStatus((PlanStatus)4);
			return;
		}
		pet.m_4b7c = true;
		pet.LookAtUser();
	}
	if (pet.IsCued((CueType)3))
		pet.m_4b7c = false;
	if (pet.m_4b7c) {
		XTPoint<int> here = pet.GetDrawPoint();
		XTPoint<int> there = pet.GetSpriteLocation1(pet.m_other);
		const XTPoint<int> &seat = pet.GetBallPoint(pet.MapFromUBall((UBall)20));
		there -= seat;
		there += here;
		pet.SetDrawPoint(there);
	}
	if (result & 1) {
		if (pet.m_4b98) {
			pet.m_goalManager->SetPlanStepStatus((PlanStatus)3);
			return;
		}
		pet.m_4b78++;
		if (pet.m_other->GetSpeed() < 5.0 || pet.m_4b78 > 3 && pet.MapTraitToRange((BehaviorTrait)5, 50, 5)) {
			if (pet.GetTraitValue2(&pet, (BehaviorTrait)5) > 50 && PercentChance(75)) {
				pet.m_4b98 = true;
				pet.PushUAction((UAction)0x55);
			} else {
				pet.m_goalManager->SetPlanStepStatus((PlanStatus)3);
				return;
			}
		}
		if (PercentChance(10))
			pet.LookAtRandomPoint();
		else if (PercentChance(10))
			pet.LookAtUser();
		if (!pet.m_4b98)
			pet.PushUAction((UAction)0x54);
		if (PercentChance(10)) {
			if (++pet.m_4b9c > 5)
				pet.m_4b9c = 5;
		} else if (PercentChance(10)) {
			if (--pet.m_4b9c < -5)
				pet.m_4b9c = -5;
		}
		pet.m_fudgers[0].SetDriftTarget(pet.m_4b9c);
		pet.PopScript(&result);
	}
}

StateLeanOnLedge::StateLeanOnLedge() : State(29, 'DEF ')
{
}

StateLeanOnLedge::StateLeanOnLedge(const StateLeanOnLedge &other) : State(other)
{
}

void StateLeanOnLedge::Execute(CharacterSprite &sprite, bool isNew, bool isLeaving)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	if (isNew) {
		pet.m_4b7c = false;
		pet.LookForward();
		pet.PushDogAction(0x355);
	}
	if (isLeaving)
		return;
	int result;
	if (pet.PopScript(&result))
		return;
	if (pet.IsCued((CueType)2) && pet.IsSafeToAttachSprite(pet.m_other, pet.MapFromUBall((UBall)3), 70)) {
		pet.AttachSprite(pet.m_other, pet.MapFromUBall((UBall)3), (E3DToyAttach)0, -1, 0, true, (EStackMode)0);
		pet.m_other->SetUsed(&pet);
	}
	if (result & 1) {
		if (!pet.m_4b7c) {
			pet.m_4b7c = true;
			const XTPoint<int> &mouth = pet.GetBallPoint(pet.MapFromUBall((UBall)3));
			XTRect<int, long> rect;
			rect.Set(mouth.x - 10, mouth.y - 30, mouth.x + 10, mouth.y + 70);
			if (rect.DoesIsect(pet.GetSpriteDrawRect1(pet.m_other))) {
				pet.LookForward();
				pet.m_4b98 = true;
				pet.PushDogAction(0x63f);
			} else {
				pet.m_4b98 = false;
				pet.PushDogAction(0x63e);
			}
		} else if (pet.m_4b98) {
			pet.m_goalManager->SetPlanStepStatus(pet.m_3300 == pet.m_other ? (PlanStatus)3 : (PlanStatus)4);
			return;
		} else if (PercentChance(80)) {
			if (PercentChance(80))
				pet.PushDogAction(0x63e);
			else
				pet.PushDogAction(0x63d);
		} else {
			pet.m_goalManager->SetPlanStepStatus((PlanStatus)4);
			return;
		}
		pet.PopScript(&result);
	}
}
