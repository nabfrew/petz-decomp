// States of a pet that stalks something and pounces on it. The name of the file is guessed.
#include "PetzCommon.h"
#include <math.h>
#include <stdlib.h>
#include "XStruct.h"
#include "Sprites.h"
#include "Affinity.h"
#include "ShlGlobals.h"
#include "GoalManager.h"
#include "States.h"
#include "Oberon.h"
#include "Area.h"
#include "ScriptVerbs.h"
#include "CursorSprite.h"
#include "CMouseTrap.h"
#include "LnzInfo.h"

static const float cSnagCursorGain = 0.8f;

// guessed name
static inline int Distance(const XTPoint<int> &a, const XTPoint<int> &b)
{
	int x = a.x - b.x;
	int y = a.y - b.y;
	return _fround(sqrt((double)(y * y + x * x)));
}

// guessed name: 0 where they stand on each other
static inline int GetAngle(PetSprite &pet, XTPoint<int> &from, XTPoint<int> &to)
{
	int angle = pet.PtToPtAngle(&from, &to);
	if (angle == 0x7fff)
		angle = 0;
	return angle;
}

StatePreStalking::StatePreStalking() : State(30, 'DEF ')
{
}

StatePreStalking::StatePreStalking(const StatePreStalking &other) : State(other)
{
}

void StatePreStalking::Execute(CharacterSprite &sprite, bool isNew, bool isLeaving)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	if (isNew) {
		pet.SetHeadTracking(true, pet.m_other, (HeadTrackMode)0, 2500, false);
		pet.PushUAction((UAction)0x61);
		pet.PushCatAction(0x13a);
	}
	if (isLeaving)
		return;
	int result;
	if (pet.PopScript(&result))
		return;
	XTPoint<int> here = pet.GetSpriteLocation1(&pet);
	XTPoint<int> there = pet.GetSpriteLocation1(pet.m_other);
	if (Distance(here, there) < pet.m_internals.m_0000 * 3)
		pet.ResetStack((ResetType)1, 5);
	if (result & 1)
		pet.m_goalManager->SetPlanStepStatus((PlanStatus)3);
}

StateCatStalking::StateCatStalking() : State(31, 'DEF ')
{
}

StateCatStalking::StateCatStalking(const StateCatStalking &other) : State(other)
{
}

void StateCatStalking::Execute(CharacterSprite &sprite, bool isNew, bool isLeaving)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	if (isNew) {
		pet.SetHeadTracking(true, pet.m_other, (HeadTrackMode)0, 2500, false);
		pet.PushTransitionToNeutralPos(pet.MapFromUNeutral((UNeutral)12));
		pet.m_activities.m_0010 = -1;
		pet.m_fudgers[4].SetLowerLim(0);
	}
	if (isLeaving) {
		pet.SetTargetSprite(0);
		pet.m_fudgers[0].Reset();
		pet.m_fudgers[4].SetLowerLim(pet.m_petzInfo->m_lnzInfo.m_now.m_headTiltMin);
		return;
	}
	int result;
	if (pet.PopScript(&result))
		return;
	if (result & 1) {
		XTPoint<int> here = pet.GetSpriteLocation1(&pet);
		XTPoint<int> there = pet.GetSpriteLocation1(pet.m_other);
		int angle = GetAngle(pet, here, there);
		int difference = angle - pet.GetSpriteRotation1(&pet);
		int turn = NormalizeAngleFunc(difference);
		int distance = Distance(here, there);
		if (turn <= 100 && turn >= -100) {
			bool isAbove = false;
			if (pet.GetSpriteScreenArea(pet.m_other) != 3 && turn > -40 && turn < 40 && distance <= pet.m_internals.m_0000 * 3) {
				if (pet.GetTraitValue2(&pet, (BehaviorTrait)3) <= 20 && PercentChance(50))
					pet.PushCatAction(0x102);
				else if (pet.IsSpriteAboveHorizon1(pet.m_other))
					isAbove = true;
				else {
					pet.m_goalManager->SetPlanStepStatus((PlanStatus)3);
					return;
				}
			}
			if (!pet.GetDrawRect().DoesIsect(GetScreen())) {
				XTPoint<int> there = pet.GetSpriteLocation1(pet.m_other);
				XTPoint<int> here = pet.GetSpriteLocation1(&pet);
				int angle = GetAngle(pet, here, there);
				pet.m_nextBallState.m_rotation.m_angle = angle;
				dprintf("PET IS OFFSCREEN; ARTIFICIALLY ROTATING IT to angle %d", angle);
			}
			if (PercentChance(25) && pet.m_other->GetAdjValue((EAdj)12) == 100 && g_ShlGlobals->m_30)
				pet.PushLayeredUAction((UAction)0x20b, 1, 0);
			if (PercentChance(90) && !isAbove) {
				pet.m_4b78 = 0;
				if (!PercentChance(80) && g_ShlGlobals->m_30) {
					pet.m_activities.m_0010 = -1;
					if (difference < 0)
						pet.PushCatAction(0xaf);
					else
						pet.PushCatAction(0xae);
				} else {
					if (pet.m_activities.m_0010 == -1)
						pet.m_activities.m_0010 = PickFrom4(0x69, 0x14b, 0x14b, 0x14b);
					pet.m_fudgers[0].SetAimRate(100);
					if (pet.IsSpriteAboveHorizon1(pet.m_other)) {
						XTPoint<int> place = pet.GetSpriteLocation1(pet.m_other);
						place.y = g_Oberon.m_0004->GetHorizonAt(place);
						pet.m_4ad4->SetDrawPoint(place);
						pet.PushScriptElements(VERB_TARGET_SPRITE, pet.m_4ad4->GetID(), 5, 5, 3, VERB_END);
					} else
						pet.PushScriptElements(VERB_TARGET_SPRITE, pet.m_other->GetID(), 5, 5, 3, VERB_END);
					pet.PushCatAction(pet.m_activities.m_0010);
				}
				pet.PetGetsTiredAndHungry(1, 1);
			} else {
				if (isAbove && pet.m_4b78++ > 2 && PercentChance(50)) {
					pet.m_goalManager->SetPlanStepStatus((PlanStatus)4);
					return;
				}
				pet.PushCatAction(0x16);
				pet.m_activities.m_0010 = -1;
			}
		} else {
			pet.PushCatAction(0x103);
			pet.PushCatAction(0x350);
		}
		pet.PopScript(&result);
	}
}

StatePouncing::StatePouncing() : State(32, 'DEF ')
{
}

StatePouncing::StatePouncing(const StatePouncing &other) : State(other)
{
}

void StatePouncing::Execute(CharacterSprite &sprite, bool isNew, bool isLeaving)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	UAction action;
	if (isNew) {
		bool isTooFar = false;
		XTPoint<int> here = pet.GetSpriteLocation1(&pet);
		XTPoint<int> there = pet.GetSpriteLocation1(pet.m_other);
		int ball = pet.MapFromUBall((UBall)6);
		if (!pet.IsSpriteBeingHeldByCursor1(pet.m_other)) {
			if (pet.IsThisAMouse(pet.m_other)) {
				there = pet.GetSpriteLocation1(pet.m_other);
				ProjectPoint(&there, pet.m_other->m_nextBallState.m_rotation.m_angle, 50);
			} else {
				int frames;
				if (pet.AmIDoglike()) {
					ball = pet.MapFromUBall((UBall)20);
					frames = 14;
					if (pet.GetNeutral() == pet.MapFromUNeutral((UNeutral)5))
						frames = 17;
					if (pet.GetNeutral() == pet.MapFromUNeutral((UNeutral)9))
						frames += 12;
					if (pet.GetNeutral() == pet.MapFromUNeutral((UNeutral)10))
						frames += 15;
				} else
					frames = 11;
				there = pet.GetAndrewFuturePoint(frames, pet.GetSpriteDrawPointLog(pet.m_other, 0), pet.GetSpriteDrawPointLog(pet.m_other, 1));
			}
		} else if (!GetScreen().Contains(there))
			isTooFar = true;
		int distance = Distance(here, there);
		if (distance > pet.m_internals.m_0000 * 3)
			isTooFar = true;
		if (pet.IsPointAboveHorizon1(there))
			isTooFar = true;
		if (isTooFar)
			pet.PushUAction((UAction)1);
		else {
			int angle = GetAngle(pet, here, there);
			bool isSideways = Abs(pet.GetSpriteRotation1(&pet)) > 32 && Abs(pet.GetSpriteRotation1(&pet)) < 96 && Abs(angle) > 32 && Abs(angle) < 96;
			pet.SetupPounce();
			pet.PushScriptElements(VERB_SET_FUDGER_RATE, 0, 2000, VERB_SET_FUDGER_TARGET, 0, angle, VERB_ALIGN_BALL_TO_PT_SETUP, ball, there.x, there.y, VERB_END);
			if (g_ShlGlobals->m_30 && !pet.AmIDoglike()) {
				if (pet.AmICatlike()) {
					action = distance <= 200 ? (PercentChance(50) ? (UAction)0x8e : (UAction)0x8f) : (isSideways ? (UAction)0x90 : (UAction)0x8d);
					pet.PushUAction(action);
				}
			} else
				pet.PushUAction((UAction)0x8d);
			pet.PetGetsTiredAndHungry(5, 1);
		}
	}
	if (isLeaving)
		return;
	int result;
	if (pet.PopScript(&result))
		return;
	if (pet.IsCued((CueType)2) && pet.IsSafeToAttachSprite(pet.m_other, pet.MapFromUBall((UBall)20), 30)) {
		pet.AttachSprite(pet.m_other, pet.MapFromUBall((UBall)20), (E3DToyAttach)0, -1, 0, true, (EStackMode)0);
		pet.m_other->SetUsed(&pet);
	}
	if (result & 1) {
		if (pet.m_3300 == pet.m_other)
			pet.m_goalManager->SetPlanStepStatus((PlanStatus)3);
		else
			pet.m_goalManager->SetPlanStepStatus((PlanStatus)4);
	}
}

StateSnagPouncing::StateSnagPouncing() : State(33, 'DEF ')
{
}

StateSnagPouncing::StateSnagPouncing(const StateSnagPouncing &other) : State(other)
{
}

void StateSnagPouncing::Execute(CharacterSprite &sprite, bool isNew, bool isLeaving)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	if (isNew) {
		pet.SetupPounce();
		XTPoint<int> there = pet.GetSpriteLocation1(pet.m_other);
		if (pet.GetNeutral() == pet.MapFromUNeutral((UNeutral)14))
			pet.PushTransitionToNeutralPos(pet.MapFromUNeutral((UNeutral)1));
		pet.PushScriptElements(VERB_ALIGN_BALL_TO_PT_SETUP, pet.AmICatlike() ? pet.MapFromUBall((UBall)20) : pet.MapFromUBall((UBall)3), there.x, there.y, VERB_END);
		pet.PushTransitionToNeutralPos(pet.MapFromUNeutral((UNeutral)14));
		pet.PetGetsTiredAndHungry(5, 1);
	}
	if (isLeaving)
		return;
	int result;
	if (pet.PopScript(&result))
		return;
	if (result & 1) {
		int ball = pet.AmICatlike() ? pet.MapFromUBall((UBall)20) : pet.MapFromUBall((UBall)3);
		if (pet.IsSafeToAttachSprite(pet.m_other, ball, 30))
			pet.NewState((PetState)34);
		else
			pet.m_goalManager->SetPlanStepStatus((PlanStatus)4);
	}
}

StateSnagHanging::StateSnagHanging() : State(34, 'DEF ')
{
}

StateSnagHanging::StateSnagHanging(const StateSnagHanging &other) : State(other)
{
}

void StateSnagHanging::Execute(CharacterSprite &sprite, bool isNew, bool isLeaving)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	if (isNew) {
		pet.PushScriptElements(VERB_ENABLE_SWING, pet.m_other->GetID(), VERB_END);
		pet.m_fudgers[0].SetIsAimOff(false);
		g_ShlGlobals->m_mouseTrap->SetGain(cSnagCursorGain);
	}
	if (isLeaving) {
		pet.PushScriptElements(VERB_THROW_ME, VERB_END);
		pet.m_fudgers[2].m_state = 0;
		pet.m_fudgers[1].m_state = 0;
		pet.m_fudgers[0].SetDriftTarget(0);
		pet.m_fudgers[0].SetIsAimOff(true);
		g_ShlGlobals->m_mouseTrap->SetGain(1.0f);
		g_ShlGlobals->m_mouseTrap->Off();
		if (pet.m_activities.m_002c)
			pet.CleanUpAfterTugging(false);
		return;
	}
	int result;
	if (pet.PopScript(&result))
		return;
	bool isContained = pet.IsSpriteInContainer1(pet.m_other);
	bool isLetGo = !g_ShlGlobals->m_2da[0];
	bool isOutside = !GetScreen().Contains(g_CursorSprite->GetDrawPoint());
	int ball = pet.AmICatlike() ? pet.MapFromUBall((UBall)20) : pet.MapFromUBall((UBall)3);
	if (!pet.IsSafeToAttachSprite(pet.m_other, ball, 30) && !isContained && !isLetGo && !isOutside) {
		if (result & 1) {
			if (PercentChance(10)) {
				if (pet.m_other == g_CursorSprite)
					pet.m_goalManager->SetPlanStepStatus((PlanStatus)3);
				else
					pet.m_goalManager->SetPlanStepStatus((PlanStatus)4);
				return;
			}
			pet.m_fudgers[0].SetDriftTarget(rand2(-5, 5));
			pet.PushUAction((UAction)0x91);
			if (pet.PopScript(&result))
				return;
		}
		pet.SnagHangDraw();
		return;
	}
	bool isFree = true;
	if (!pet.m_other || pet.IsSpriteBeingHeldByAPetOrMouse1(pet.m_other) || pet.m_other->GetAdjValue((EAdj)8) == 100)
		isFree = false;
	if (!isContained && !isOutside && isFree) {
		pet.AttachSprite(pet.m_other, ball, (E3DToyAttach)0, -1, 0, true, (EStackMode)0);
		pet.m_other->SetUsed(&pet);
	}
	pet.ResetStack((ResetType)2, 5);
	if (pet.m_activities.m_002c)
		pet.CleanUpAfterTugging(true);
	else
		pet.m_goalManager->SetPlanStepStatus(isContained || isOutside ? (PlanStatus)4 : (PlanStatus)3);
}

void PetSprite::SnagHangDraw()
{
	int ball = AmICatlike() ? MapFromUBall((UBall)6) : MapFromUBall((UBall)3);
	XTRect<int, long> rect = GetDrawRect();
	int size = m_ballz->GetBallSize(&m_nextBallState, ball);
	XTPoint<int> offset;
	m_ballz->GetBallOffset(&offset, &m_nextBallState, rect, ball);
	rect.Offset(g_ShlGlobals->m_mouse[0].x - offset.x, g_ShlGlobals->m_mouse[0].y + size / 2 - offset.y);
	SetDrawRect(rect);
}

void PetSprite::SetupPounce()
{
	if (AmICatlike()) {
		int neutral = m_neutral;
		if (neutral != MapFromUNeutral((UNeutral)12)) {
			if (neutral == MapFromUNeutral((UNeutral)13))
				PushCatAction(0x353);
			else
				dprintf("### WARNING: JUST ENTERED A POUNCE WITHOUT BEING AT CROUCH NEUTRAL!");
		}
	}
}
