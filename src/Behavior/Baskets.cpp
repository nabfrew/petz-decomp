// States of a pet in a basket or bed, and what they need. The name of the file is guessed.
#include "PetzCommon.h"
#include <stdlib.h>
#include "XStruct.h"
#include "Sprites.h"
#include "Affinity.h"
#include "ShlGlobals.h"
#include "GoalManager.h"
#include "States.h"
#include "ScriptVerbs.h"
#include "Area.h"
#include "Oberon.h"
#include "CursorSprite.h"
#include "Goal.h"

// The other one is known to be a pet here. How the authors wrote this is not known.
#define Pet(P) ((PetSprite *)(AlpoSprite *)(P))

// guessed name: 0 where they stand on each other
static inline int GetAngle(PetSprite &pet, XTPoint<int> &from, XTPoint<int> &to)
{
	int angle = pet.PtToPtAngle(&from, &to);
	if (angle == 0x7fff)
		angle = 0;
	return angle;
}

StateJumpIntoBasket::StateJumpIntoBasket() : State(39, 'DEF ')
{
}

StateJumpIntoBasket::StateJumpIntoBasket(const StateJumpIntoBasket &other) : State(other)
{
}

void StateJumpIntoBasket::Execute(CharacterSprite &sprite, bool isNew, bool isLeaving)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	if (isNew) {
		pet.m_4b7c = false;
		pet.m_4b78 = 0;
		pet.m_internals.m_0080 = pet.GetInitialBasketPeekType(pet.m_other);
		int ball, action, angle;
		switch (pet.m_internals.m_0080) {
		case 1:
			pet.m_internals.m_0084 = 1;
			pet.m_3ccc = pet.m_other->GetCenterLipPoint();
			pet.m_fudgers[43].SetFudgerNow(100);
			ball = pet.MapFromUBall((UBall)27);
			action = 0x124;
			angle = 0;
			break;
		case 2:
		case 3:
			{
				pet.m_internals.m_0084 = pet.GetOtherPetInBasket(pet.m_other) ? PickFrom2(2, 3) : 1;
				pet.m_3ccc = pet.m_other->GetInBasketPoint();
				ball = pet.MapFromUBall((UBall)15);
				action = 0x11f;
				XTPoint<int> here = pet.GetSpriteLocation1(&pet);
				angle = GetAngle(pet, here, pet.m_3ccc);
			}
			break;
		case 0:
			pet.m_goalManager->SetPlanStepStatus((PlanStatus)4);
			return;
		default:
			return;
		}
		pet.PushScriptElements(VERB_SET_FUDGER_RATE, 0, 2000, VERB_SET_FUDGER_TARGET, 0, angle, VERB_ALIGN_BALL_TO_PT_SETUP, ball, pet.m_3ccc.x, pet.m_3ccc.y, VERB_END);
		pet.PushUAction((UAction)action);
	}
	if (isLeaving) {
		pet.DoBasketClipping(false);
		return;
	}
	int result;
	if (pet.PopScript(&result))
		return;
	if (pet.IsCued((CueType)0)) {
		if (pet.m_internals.m_0080 == 1 && pet.m_other->GetCenterLipPoint() != pet.m_3ccc || pet.m_internals.m_0080 != 1 && pet.m_other->GetInBasketPoint() != pet.m_3ccc) {
			pet.m_goalManager->SetPlanStepStatus((PlanStatus)3);
			return;
		}
		if (pet.AmIDoglike())
			pet.m_4b78 = pet.m_internals.m_0080 == 1 ? 6 : 3;
		else
			pet.m_4b78 = pet.m_internals.m_0080 == 1 ? 3 : 1;
	}
	if (pet.m_4b78 > 0 && --pet.m_4b78 <= 0) {
		pet.DetachSprites(10, 666);
		pet.m_other->MoveAlpoInside(pet, &pet);
		pet.m_4b7c = true;
	}
	if (pet.m_4b7c) {
		pet.DoBasketClipping(true);
		XTPoint<int> place;
		int ball;
		switch (pet.m_internals.m_0080) {
		case 1:
			place = pet.m_other->GetCenterLipPoint();
			ball = pet.MapFromUBall((UBall)27);
			break;
		case 2:
		case 3:
			place = pet.m_other->GetInBasketPoint();
			ball = pet.MapFromUBall((UBall)15);
			break;
		default:
			return;
		}
		XTPoint<int> from = pet.GetBallPoint(ball);
		XTRect<int, long> rect = pet.GetSpriteDrawRect1(&pet);
		rect.Offset(place.x - from.x, place.y - from.y);
		pet.SetDrawRect(rect);
	}
	if (pet.IsCued((CueType)7))
		pet.m_other->SetGrabbing(0, &pet);
	if (result & 1) {
		pet.m_fudgers[0].SetFudgerNow(0);
		pet.LookForward();
		pet.NewState((PetState)40);
	}
}

StateDroppedInBasket::StateDroppedInBasket() : State(17, 'DEF ')
{
}

StateDroppedInBasket::StateDroppedInBasket(const StateDroppedInBasket &other) : State(other)
{
}

void StateDroppedInBasket::Execute(CharacterSprite &sprite, bool isNew, bool isLeaving)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	if (isNew) {
		pet.m_4b7c = false;
		pet.m_4b78 = 0;
		pet.DetachSprites(10, 666);
		pet.m_fudgers[0].SetFudgerNow(0);
		pet.LookForward();
		pet.m_internals.m_0080 = pet.GetInitialBasketPeekType(pet.m_other);
		pet.m_other->MoveAlpoInside(pet, g_CursorSprite);
		int ball, action;
		switch (pet.m_internals.m_0080) {
		case 1:
			pet.m_internals.m_0084 = 1;
			pet.m_3ccc = pet.m_other->GetCenterLipPoint();
			pet.m_fudgers[43].SetFudgerNow(100);
			ball = pet.MapFromUBall((UBall)27);
			action = 0x123;
			break;
		case 2:
		case 3:
			{
				AlpoSprite *other = pet.GetOtherPetInBasket(pet.m_other);
				if (!other)
					pet.m_internals.m_0084 = 1;
				else
					pet.m_internals.m_0084 = Pet(other)->m_internals.m_0084 == 2 ? 3 : 2;
				pet.SetDrawPoint(pet.GetSpriteLocation1(pet.m_other) += MakePoint(0, -20));
				pet.m_3ccc = pet.m_other->GetInBasketPoint();
				ball = pet.MapFromUBall((UBall)15);
				action = 0x122;
			}
			break;
		default:
			return;
		}
		pet.PushScriptElements(VERB_ALIGN_BALL_TO_PT_SETUP, ball, pet.m_3ccc.x, pet.m_3ccc.y, VERB_END);
		pet.PushUAction((UAction)action);
		if (pet.m_internals.m_0080 != 1)
			pet.PushUAction((UAction)0x120);
	}
	if (isLeaving) {
		pet.DoBasketClipping(false);
		return;
	}
	if (pet.m_internals.m_0080 != 1 && pet.m_4b78 <= 1) {
		XTPoint<int> here = pet.GetSpriteLocation1(&pet);
		XTPoint<int> there = pet.GetSpriteLocation1(pet.m_other);
		here.x = there.x;
		pet.SetDrawPoint(here);
	}
	pet.m_4b78++;
	pet.DoBasketClipping(true);
	int result;
	if (pet.PopScript(&result))
		return;
	if (pet.IsCued((CueType)7)) {
		pet.m_other->SetGrabbing(0, &pet);
		pet.m_4b7c = true;
	}
	if (pet.m_4b7c && pet.m_internals.m_0080 != 1) {
		XTPoint<int> place = pet.m_other->GetInBasketPoint();
		XTPoint<int> from = pet.GetBallPoint(pet.MapFromUBall((UBall)15));
		XTRect<int, long> rect = pet.GetSpriteDrawRect1(&pet);
		rect.Offset(place.x - from.x, place.y - from.y);
		pet.SetDrawRect(rect);
	}
	if (result & 1) {
		AlpoSprite *basket = pet.m_other;
		pet.m_goalManager->m_processing = true;
		if (pet.m_goalManager->GetActiveGoalToken()->m_index == 46 && pet.m_goalManager->GetActiveGoalToken()->m_38 == 100)
			pet.m_goalManager->DeleteGoal(0, true);
		pet.m_goalManager->AddGoal(GoalToken(46, 100, basket, g_EmptySprite, 0, -1, -1));
	}
}

StatePeekFromBasket::StatePeekFromBasket() : State(40, 'DEF ')
{
}

StatePeekFromBasket::StatePeekFromBasket(const StatePeekFromBasket &other) : State(other)
{
}

void StatePeekFromBasket::Execute(CharacterSprite &sprite, bool isNew, bool isLeaving)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	bool isOver = false;
	if (isNew) {
		pet.m_4b78 = 0;
		if (pet.m_internals.m_0080 != 1)
			pet.m_internals.m_0080 = 2;
		bool isFirst = false;
		int neutral = pet.m_neutral;
		if (neutral == pet.MapFromUNeutral((UNeutral)24) || neutral == pet.MapFromUNeutral((UNeutral)25)) {
			pet.ResetStack((ResetType)2, 5);
			pet.SupressNextAutoTransition();
			isFirst = true;
			if (pet.m_internals.m_0080 == 3) {
				switch (pet.m_internals.m_0084) {
				case 3:
					pet.SetDrawPoint(pet.m_other->GetInBasketPoint() += MakePoint(20, -10));
					break;
				case 2:
					pet.SetDrawPoint(pet.m_other->GetInBasketPoint() += MakePoint(-20, -10));
					break;
				case 1:
					pet.SetDrawPoint(pet.m_other->GetInBasketPoint() += MakePoint(0, -10));
					break;
				}
			} else {
				switch (pet.m_internals.m_0084) {
				case 3:
					pet.SetDrawPoint(pet.m_other->GetInBasketPoint() += MakePoint(20, -20));
					break;
				case 2:
					pet.SetDrawPoint(pet.m_other->GetInBasketPoint() += MakePoint(-20, -20));
					break;
				case 1:
					pet.SetDrawPoint(pet.m_other->GetInBasketPoint() += MakePoint(0, -20));
					break;
				}
			}
		}
		pet.DoBasketAnimation(isFirst);
	}
	if (isLeaving) {
		pet.m_activities.m_013c = false;
		pet.DoBasketClipping(false);
		return;
	}
	pet.DoBasketClipping(true);
	int result;
	if (pet.PopScript(&result))
		return;
	if (pet.m_internals.m_0084 == 1 && pet.GetOtherPetInBasket(pet.m_other)) {
		pet.ResetStack((ResetType)0, 5);
		isOver = true;
	}
	if (pet.m_activities.m_013c) {
		pet.EyesNormal();
		pet.LookAtUser();
	}
	if (result & 1) {
		pet.m_4b78++;
		if (pet.m_internals.m_dependentID != -1 || pet.m_4b78 > 2 && PercentChance(25) && pet.m_internals.m_0080 != 3 && (g_ShlGlobals->m_shellMode != 0 || g_ShlGlobals->m_dialogs == 0))
			pet.NewState((PetState)42);
		else if (isOver)
			pet.NewState((PetState)41);
		else if (pet.m_internals.m_0080 == 3 || pet.m_internals.m_0080 != 1 && PercentChance(5))
			pet.NewState((PetState)41);
		else {
			pet.DoBasketAnimation(false);
			pet.PopScript(&result);
		}
	}
}

StateEndPeekFromBasket::StateEndPeekFromBasket() : State(41, 'DEF ')
{
}

StateEndPeekFromBasket::StateEndPeekFromBasket(const StateEndPeekFromBasket &other) : State(other)
{
}

void StateEndPeekFromBasket::Execute(CharacterSprite &sprite, bool isNew, bool isLeaving)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	if (isNew) {
		pet.m_4b7c = PercentChance(25);
		pet.m_4b78 = 0;
		switch (pet.m_internals.m_0080) {
		case 1:
			pet.PushUAction((UAction)0x120);
			break;
		case 2:
			pet.PushUAction((UAction)0x120);
			pet.PushUAction((UAction)0x120);
			break;
		case 3:
			pet.PushUAction((UAction)0x121);
			pet.PushUAction((UAction)0x120);
			break;
		}
	}
	if (isLeaving) {
		pet.LookForward();
		pet.DoBasketClipping(false);
		return;
	}
	PetSprite *other = Pet(pet.GetOtherPetInBasket(pet.m_other));
	if (other && other->m_internals.m_0084 == 1) {
		if (pet.m_internals.m_0084 == 1)
			pet.m_internals.m_0084 = PickFrom2(2, 3);
		else {
			pet.m_4b7c = true;
			return;
		}
	}
	pet.DoBasketClipping(true);
	int result;
	if (pet.PopScript(&result))
		return;
	if (result & 1) {
		if (other && pet.m_internals.m_0084 == 1) {
			pet.m_internals.m_0084 = other->m_internals.m_0084 == 3 ? 2 : 3;
			pet.m_internals.m_0080 = 2;
		}
		if (!pet.m_4b7c) {
			if (pet.m_4b78 == 0)
				pet.m_other->SetUsed(&pet);
			if (++pet.m_4b78 > 9) {
				if (PercentChance(50))
					pet.m_4b7c = true;
				else
					pet.m_4b78 = 0;
			}
		}
		if (pet.m_4b7c)
			pet.NewState((PetState)40);
	}
}

StateJumpOutOfBasket::StateJumpOutOfBasket() : State(42, 'DEF ')
{
}

StateJumpOutOfBasket::StateJumpOutOfBasket(const StateJumpOutOfBasket &other) : State(other)
{
}

void StateJumpOutOfBasket::Execute(CharacterSprite &sprite, bool isNew, bool isLeaving)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	if (isNew) {
		pet.DoBasketClipping(true);
		pet.m_4b7c = false;
		pet.ResetStack((ResetType)1, 5);
		switch (pet.m_internals.m_0080) {
		case 1:
			pet.PushUAction((UAction)0x124);
			break;
		case 2:
		case 3:
			pet.PushUAction((UAction)0x126);
			break;
		}
		return;
	}
	if (isLeaving) {
		pet.m_activities.m_013c = false;
		pet.DoBasketClipping(false);
		pet.SetDepth(0, -1);
		return;
	}
	if (!pet.m_4b7c)
		pet.DoBasketClipping(true);
	int result;
	if (pet.PopScript(&result))
		return;
	if (pet.IsCued((CueType)0)) {
		g_Oberon.MoveAlpoToHere(pet, -1);
		pet.m_4b7c = true;
		pet.DoBasketClipping(false);
		pet.SetDepth(pet.m_other, 3);
	}
	if (result & 1)
		pet.m_goalManager->SetPlanStepStatus((PlanStatus)3);
}

BasketPeekType PetSprite::GetInitialBasketPeekType(AlpoSprite *basket)
{
	if (g_ShlGlobals->m_30) {
		int age = m_petzInfo->m_biorhythms[8].GetVal();
		AlpoSprite *other = GetOtherPetInBasket(basket);
		if (other) {
			int otherAge = Pet(other)->m_petzInfo->m_biorhythms[8].GetVal();
			if (age <= PetzInfo::GetAdultAge() && otherAge <= PetzInfo::GetAdultAge())
				return (BasketPeekType)2;
			return (BasketPeekType)0;
		}
		if (GetSpriteLocation1(this).y > GetSpriteLocation1(basket).y)
			return (BasketPeekType)2;
		if (age <= PetzInfo::GetAdultAge() && !percentChance(50))
			return (BasketPeekType)2;
	}
	return (BasketPeekType)1;
}

AlpoSprite *PetSprite::GetOtherPetInBasket(AlpoSprite *basket)
{
	XTSmartPtr<CharacterSprite *> other;
	if (!GetOtherSuitablePet(other, (EChrz)-1))
		return 0;
	return other->GetIsInside(*basket) ? (CharacterSprite *)other : 0;
}

void PetSprite::DoBasketAnimation(bool isFirst)
{
	switch (m_internals.m_0080) {
	case 3:
		if (isFirst)
			PushUAction((UAction)0x121);
		PushUAction((UAction)0x128);
		break;
	case 2:
		LookForward();
		if (isFirst)
			PushUAction((UAction)0x120);
		if (g_ShlGlobals->m_30 && m_goalManager->GetCurrentGoalOf(12, 0, 0, 0)) {
			LookForward();
			PushCatAction(0x5b6);
		} else if (GetPetBiorhythm2(this, (PetBiorhythm)0) < 50 && percentChance(10)) {
			LookForward();
			PushUAction((UAction)0x12b);
		} else if (GetOtherPetInBasket(m_other) && percentChance(25)) {
			LookForward();
			PushUAction(m_internals.m_0084 == 2 ? (UAction)0x12c : (UAction)0x12d);
		} else if (percentChance(20)) {
			LookAtSprite1(g_CursorSprite);
			PushUAction((UAction)0x129);
			PushUAction((UAction)0x129);
		} else
			PushUAction((UAction)0x12a);
		break;
	case 1:
		PushUAction(g_ShlGlobals->m_30 ? (UAction)0x127 : (UAction)0x25f);
		break;
	}
}

void PetSprite::DoBasketClipping(bool on)
{
	if (on) {
		m_nextBallState.m_isClipped = true;
		m_nextBallState.m_clipBase = -32000;
		m_nextBallState.m_clipZ = 0;
		XTRect<int, long> rect = GetSpriteDrawRect1(m_other);
		rect.left -= 300;
		rect.top -= 300;
		rect.right += 300;
		rect.bottom -= 50;
		m_nextBallState.m_clipRect = rect;
	} else
		m_nextBallState.m_isClipped = false;
}

void PetSprite::ForcePetInBasket(AlpoSprite *basket)
{
	ResetPet();
	SetDrawPoint(basket->GetInBasketPoint());
	m_fudgers[0].SetFudgerNow(0);
	m_internals.m_0080 = 2;
	m_internals.m_0084 = 1;
	basket->MoveAlpoInside(*this, this);
	basket->SetGrabbing(0, this);
	m_goalManager->m_processing = true;
	m_internals.m_isBehindPetDoor = false;
	m_goalManager->AddGoal(GoalToken(46, 100, basket, g_EmptySprite, 1, -1, -1));
	m_recentFlags.m_03 = true;
	SetDepth(0, -1);
}
