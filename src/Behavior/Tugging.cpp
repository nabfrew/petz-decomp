// Tugging at a toy: two pets, or a pet and the hand, at a toy that both hold. The name of the file is guessed.
#include "PetzCommon.h"
#include <stdlib.h>
#include <math.h>
#include "XStruct.h"
#include "Sprites.h"
#include "Affinity.h"
#include "ShlGlobals.h"
#include "GoalManager.h"
#include "CursorSprite.h"
#include "CMouseTrap.h"
#include "XCursor.h"
#include "XBallz.h"
#include "ToySprite.h"
#include "States.h"

// The other one is known to be a pet here, the thing in between a toy. How the authors wrote this is not known.
#define Pet(P) ((PetSprite *)(AlpoSprite *)(P))
#define Toy(P) ((ToySprite3D *)(AlpoSprite *)(P))

static const float cTuggingCursorGain = 0.3f;
static const float cUserTugToyCursorGain = 0.3f;

// guessed name
static inline int Distance(const XTPoint<int> &a, const XTPoint<int> &b)
{
	int x = a.x - b.x;
	int y = a.y - b.y;
	return _fround(sqrt((double)(x * x + y * y)));
}

// guessed: takes a value nearer to another one, by no more than 2
static inline void StepTowards(int &value, int target)
{
	if (target > value)
		value += Min(2, target - value);
	else if (target < value)
		value -= Min(2, value - target);
}

StateTugger::StateTugger() : State(0x3a, 'DEF ')
{
}

StateTugger::StateTugger(const StateTugger &other) : State(other)
{
}

void StateTugger::Execute(CharacterSprite &sprite, bool isNew, bool isLeaving)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	if (isNew) {
		pet.m_goalManager->SetGoalProcessing(false);
		pet.m_internals.m_009c = false;
		pet.m_activities.m_002c = true;
		pet.LookForward();
		pet.EyeTrackSprite1(pet.m_other);
		if (Abs(pet.GetSpriteRotation1(&pet)) > 64) {
			Pet(pet.m_other)->SetDepth(0, -1);
			pet.SetDepth(pet.m_other, 2);
			pet.m_3b7c = true;
		}
		pet.PushUAction((UAction)0x61);
		pet.m_action = (UAction)0xcd;
		pet.PushUAction((UAction)0xcd);
		pet.MapAndPlayPetSound((PetSoundType)38);
	}
	if (isLeaving) {
		pet.SetDepth(0, -1);
		int next = pet.GetNextState();
		if (next != 0x3b && next != 0x3c)
			pet.CleanUpAfterTugging(false);
		return;
	}
	if (PercentChance(25))
		pet.MapAndPlayPetSound((PetSoundType)38);
	AlpoSprite *toy = (AlpoSprite *)(ScriptSprite *)pet.m_3300;
	if (toy && toy->GetAdjValue((EAdj)5) == 100)
		toy->SetXYZRotation(666, NormalizeAngleFunc(pet.GetSpriteRotation1(&pet) + pet.m_3cc0 + pet.m_nextBallState.m_head.m_rotation), 666, true);
	int result;
	if (!pet.PopScript(&result)) {
		if (!isNew) {
			int state = Pet(pet.m_other)->GetCurState();
			if (state == 0x3a) {
				pet.ResetStack((ResetType)2, 5);
				pet.SupressNextAutoTransition();
				pet.m_action = (UAction)0xcf;
				pet.PushUAction((UAction)0xcf);
				pet.NewState((PetState)0x3b);
				return;
			}
			if (state != 0x3b) {
				pet.m_action = PercentChance(50) ? (UAction)0xd5 : (UAction)1;
				pet.NewState((PetState)0x3c);
				return;
			}
		}
		int action = Pet(pet.m_other)->m_action;
		if (action == 0xdb && pet.m_action != 0xd9 || action == 0xdc && pet.m_action != 0xda) {
			pet.ResetStack((ResetType)2, 5);
			pet.SupressNextAutoTransition();
		}
		if (result & 1) {
			if (action == 0xdb)
				pet.m_action = (UAction)0xd9;
			else if (action == 0xdc)
				pet.m_action = (UAction)0xda;
			else if (PercentChance(50))
				pet.m_action = (UAction)0xce;
			else
				pet.m_action = (UAction)0xcd;
			pet.PushUAction(pet.m_action);
			pet.PopScript(&result);
		}
	}
}

StateTuggee::StateTuggee() : State(0x3b, 'DEF ')
{
}

StateTuggee::StateTuggee(const StateTuggee &other) : State(other)
{
}

void StateTuggee::Execute(CharacterSprite &sprite, bool isNew, bool isLeaving)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	if (isNew) {
		pet.m_goalManager->SetGoalProcessing(false);
		pet.m_internals.m_009c = false;
		pet.m_activities.m_002c = true;
		if (pet.m_other == g_CursorSprite) {
			pet.m_activities.m_160 = (AlpoSprite *)(ScriptSprite *)pet.m_3300;
			g_ShlGlobals->m_mouseTrap->SetGain(cTuggingCursorGain);
			pet.m_activities.m_isTuggedByHand = true;
		} else {
			if (Abs(pet.GetSpriteRotation1(&pet)) > 64) {
				Pet(pet.m_other)->SetDepth(0, -1);
				pet.SetDepth(pet.m_other, 2);
				pet.m_3b7c = true;
			}
			pet.m_activities.m_160 = (AlpoSprite *)(ScriptSprite *)Pet(pet.m_other)->m_3300;
			pet.m_activities.m_isTuggedByHand = false;
		}
		pet.m_activities.m_tugStart = pet.m_activities.m_tugPoint = pet.GetSpriteLocation1(pet.m_activities.m_160);
		pet.m_activities.m_tugAngle = pet.GetSpriteRotation1(&pet);
		pet.LookForward();
		pet.EyeTrackSprite1(pet.m_other);
		if (pet.IsThisADogLieDownNeutral(pet.GetNeutral())) {
			pet.ResetStack((ResetType)2, 5);
			pet.SupressNextAutoTransition();
			pet.PushUAction((UAction)0xd8);
		}
		pet.m_action = (UAction)0xcb;
		pet.PushUAction((UAction)0x61);
		pet.PushUAction(pet.m_action);
		pet.MapAndPlayPetSound((PetSoundType)38);
		pet.m_4b98 = false;
		pet.m_4b78 = 0;
	}
	if (isLeaving) {
		pet.SetDepth(0, -1);
		pet.m_fudgers[0].SetIsAimOff(true);
		if (pet.m_activities.m_isTuggedByHand) {
			g_ShlGlobals->m_mouseTrap->SetGain(1.0f);
			g_ShlGlobals->m_mouseTrap->Off();
		}
		int next = pet.GetNextState();
		if (next != 0x38 && next != 0x3c && next != 0x3a)
			pet.CleanUpAfterTugging(false);
		return;
	}
	if (PercentChance(25))
		pet.MapAndPlayPetSound((PetSoundType)38);
	int result;
	if (pet.PopScript(&result))
		return;
	pet.m_activities.m_tugPoint = pet.GetSpriteLocation1(pet.m_activities.m_160);
	bool isLoose;
	if (pet.m_other == g_CursorSprite)
		isLoose = !g_ShlGlobals->m_2da[0] && !g_ShlGlobals->m_2da[1];
	else
		isLoose = Pet(pet.m_other)->GetCurState() != 0x3a;
	int angle = pet.PtToPtAngle(&pet.m_activities.m_tugStart, &pet.m_activities.m_tugPoint);
	if (angle == 0x7fff)
		angle = 0;
	int distance = Distance(pet.m_activities.m_tugStart, pet.m_activities.m_tugPoint);
	if (isLoose) {
		if (distance > 10 && pet.m_action != 0xd2) {
			pet.m_action = pet.m_other == g_CursorSprite ? (UAction)0xd5 : (UAction)0xd4;
			pet.NewState((PetState)0x3c);
			return;
		}
		pet.CleanUpAfterTugging(true);
		return;
	}
	if ((Abs(NormalizeAngleFunc(pet.m_activities.m_tugAngle - angle)) > 90 && pet.GetNeutral() == pet.MapFromUNeutral((UNeutral)15) || distance > 30) && pet.m_other == g_CursorSprite) {
		pet.DetachSprites(-1, 666);
		pet.m_activities.m_160->AttachedToGrabbing();
		if (pet.CanISnagHang() && PercentChance(pet.MapTraitToRange((BehaviorTrait)1, 75, 25) && pet.m_activities.m_160->GetAdjValue((EAdj)5) != 100)) {
			pet.m_other = pet.m_activities.m_160;
			pet.NewState((PetState)0x38);
			return;
		}
		pet.ResetStack((ResetType)1, 5);
		pet.CleanUpAfterTugging(true);
		return;
	}
	if (pet.m_activities.m_isTuggedByHand) {
		if (distance > 20 || Abs(NormalizeAngleFunc(pet.m_activities.m_tugAngle - angle)) > 60) {
			pet.m_activities.m_tugAngle += 128;
			angle += 128;
			StepTowards(pet.m_activities.m_tugAngle, angle);
			pet.m_activities.m_tugAngle = NormalizeAngleFunc(pet.m_activities.m_tugAngle - 128);
			pet.m_activities.m_tugStart = pet.m_activities.m_tugPoint;
		}
		pet.m_fudgers[0].SetIsAimOff(false);
		pet.m_fudgers[0].SetAimRate(600);
		pet.m_fudgers[0].SetAimTarget(pet.m_activities.m_tugAngle);
	}
	if (result & 1) {
		bool isTired;
		if (pet.m_other == g_CursorSprite) {
			if (!pet.m_4b78)
				isTired = PercentChance(pet.MapTraitToRange((BehaviorTrait)1, 20, 75));
			else
				isTired = PercentChance(pet.MapTraitToRange((BehaviorTrait)1, 5, 30));
		} else
			isTired = PercentChance(pet.MapTraitToRange((BehaviorTrait)1, 5, 30));
		if (isTired) {
			if (pet.m_other == g_CursorSprite) {
				pet.DetachSprites(-1, 666);
				pet.m_activities.m_160->AttachedToGrabbing();
			}
			pet.CleanUpAfterTugging(true);
			return;
		}
		if (pet.IsThisAPet(pet.m_other) && PercentChance(25)) {
			pet.TuggeeBecomesTugger(pet.m_activities.m_160);
			return;
		}
		if (pet.IsThisAPet(pet.m_other) && Pet(pet.m_other)->m_action != 0xce && PercentChance(50))
			pet.m_action = PercentChance(50) ? (UAction)0xdb : (UAction)0xdc;
		else {
			pet.m_action = pet.m_4b98 ? (UAction)0xd3 : (UAction)0xcb;
			pet.m_4b98 = false;
		}
		pet.PushUAction(pet.m_action);
		if (pet.PopScript(&result))
			return;
		pet.m_4b78++;
	}
	pet.TuggeeDraw(pet.m_activities.m_160);
}

StateTugEnd::StateTugEnd() : State(0x3c, 'DEF ')
{
}

StateTugEnd::StateTugEnd(const StateTugEnd &other) : State(other)
{
}

void StateTugEnd::Execute(CharacterSprite &sprite, bool isNew, bool isLeaving)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	if (isNew) {
		pet.m_4b7c = false;
		pet.ResetStack((ResetType)2, 5);
		pet.SupressNextAutoTransition();
		pet.ResetLayeredAction(0);
		pet.XSoundStopMine();
		pet.PushUAction(pet.m_action);
	}
	if (isLeaving) {
		if (!pet.m_4b7c)
			pet.CleanUpAfterTugging(false);
		return;
	}
	int result;
	if (!pet.PopScript(&result) && result & 1) {
		pet.m_4b7c = true;
		pet.CleanUpAfterTugging(true);
	}
}

StateTuggingToSnagging::StateTuggingToSnagging() : State(0x38, 'DEF ')
{
}

StateTuggingToSnagging::StateTuggingToSnagging(const StateTuggingToSnagging &other) : State(other)
{
}

void StateTuggingToSnagging::Execute(CharacterSprite &sprite, bool isNew, bool isLeaving)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	if (isNew) {
		pet.ResetStack((ResetType)2, 5);
		pet.SupressNextAutoTransition();
		pet.PushUAction((UAction)0xcc);
	}
	if (isLeaving) {
		if (pet.GetNextState() != 0x22)
			pet.CleanUpAfterTugging(false);
		return;
	}
	int result;
	if (!pet.PopScript(&result)) {
		if (result & 1) {
			pet.NewState((PetState)0x22);
			return;
		}
		pet.SnagHangDraw();
	}
}

StateStealToyAttempt::StateStealToyAttempt() : State(0x39, 'DEF ')
{
}

StateStealToyAttempt::StateStealToyAttempt(const StateStealToyAttempt &other) : State(other)
{
}

void StateStealToyAttempt::Execute(CharacterSprite &sprite, bool isNew, bool isLeaving)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	if (isNew) {
		pet.m_activities.m_170 = (AlpoSprite *)(ScriptSprite *)Pet(pet.m_other)->m_3300;
		if (!pet.m_activities.m_170) {
			pet.m_goalManager->SetPlanStepStatus((PlanStatus)4);
			return;
		}
		pet.SetHeadTracking(true, pet.m_activities.m_170, (HeadTrackMode)1, 2500, false);
		pet.m_303c = 4;
		pet.PushUAction((UAction)0xd6);
	}
	if (isLeaving)
		return;
	int result;
	if (!pet.PopScript(&result)) {
		if ((AlpoSprite *)(ScriptSprite *)Pet(pet.m_other)->m_3300 != pet.m_activities.m_170) {
			pet.m_goalManager->SetPlanStepStatus((PlanStatus)4);
			return;
		}
		if (result & 1) {
			if (pet.IsPositionSafeToAttachSprite(pet.m_activities.m_170, pet.MapFromUBall((UBall)3), 30)) {
				Pet(pet.m_other)->DetachSprites(-1, 666);
				pet.AttachSprite(pet.m_activities.m_170, pet.MapFromUBall((UBall)3), (E3DToyAttach)1, -1, pet.m_other, true, (EStackMode)0);
				pet.m_activities.m_170->SetUsed(&pet);
				Pet(pet.m_other)->PushEvent((EventName)42, pet.m_activities.m_170, &pet);
				pet.NewState((PetState)0x3a);
				return;
			}
			pet.m_goalManager->SetPlanStepStatus((PlanStatus)4);
		}
	}
}

StateUserTugToyTugging::StateUserTugToyTugging() : State(0x3d, 'DEF ')
{
}

StateUserTugToyTugging::StateUserTugToyTugging(const StateUserTugToyTugging &other) : State(other)
{
}

void StateUserTugToyTugging::Execute(CharacterSprite &sprite, bool isNew, bool isLeaving)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	if (isNew) {
		pet.m_4b7c = false;
		pet.m_4b98 = false;
		pet.m_activities.m_150 = pet.m_other;
		Toy(pet.m_activities.m_150)->m_tuggingPet = &pet;
		Toy(pet.m_activities.m_150)->m_3cac = 3;
		pet.SetControlSprite(Toy(pet.m_activities.m_150), (EShiftMode)-1, (EStackMode)0, pet.MapFromUBall((UBall)3), 13);
		Toy(pet.m_activities.m_150)->m_ballz->ShowOrHideBall(13, false);
		pet.LookAtSprite1(g_CursorSprite);
		pet.m_4b78 = 0;
		if (g_ShlGlobals->m_mouseTrap->m_gain != cUserTugToyCursorGain)
			g_ShlGlobals->m_mouseTrap->SetGain(cUserTugToyCursorGain);
		pet.EyesMean();
		pet.ResetLayeredAction(0);
		pet.PushLayeredUAction((UAction)0x209, 1, 0);
		pet.m_action = (UAction)0xcd;
		pet.PushUAction((UAction)0xcd);
	}
	if (isLeaving) {
		pet.EndUserTugToyTugging();
		return;
	}
	ToySprite3D *toy = Toy(pet.m_activities.m_150);
	XTPoint<int> hand;
	toy->m_ballz->GetBallOffset(&hand, &toy->m_nextBallState, toy->GetDrawRect(), toy->m_3c74);
	XTPoint<int> mouth = pet.GetBallPoint(pet.MapFromUBall((UBall)3));
	XTPoint<int> cursor = g_CursorSprite->GetDrawPoint();
	int pull = Distance(mouth, cursor) - Distance(mouth, hand);
	int stretch = Toy(pet.m_activities.m_150)->m_nextBallState.m_scaleZ;
	if (!pet.m_4b7c) {
		if (PercentChance(5) && !pet.GetLayeredFramesRemaining(2))
			pet.PushDogLayeredAction(0x2d3, 1, 2);
		if (PercentChance(10))
			pet.MapAndPlayPetSound((PetSoundType)38);
		if (!pet.IsSpriteBeingHeldByCursor1(pet.m_activities.m_150)) {
			pet.AttachSprite(pet.m_activities.m_150, pet.MapFromUBall((UBall)3), (E3DToyAttach)1, -1, pet.m_other, true, (EStackMode)0);
			pet.m_4b98 = true;
			Toy(pet.m_activities.m_150)->m_3cac = 1;
			if (pet.m_action != 0xce && (pet.m_action != 0xcd || !PercentChance(50))) {
				pet.m_goalManager->SetPlanStepStatus((PlanStatus)3);
				return;
			}
			pet.m_4b7c = true;
			pet.ResetStack((ResetType)2, 5);
			pet.SupressNextAutoTransition();
			pet.PushUAction((UAction)0xd5);
		}
		if (pull > 50 || stretch > 30) {
			if (pet.m_action != 0xd3 && (pet.m_action != 0xcb || !PercentChance(50))) {
				pet.ResetLayeredAction(0);
				pet.PushLayeredUAction((UAction)0x209, 1, 0);
				pet.m_goalManager->SetPlanStepStatus((PlanStatus)3);
				return;
			}
			pet.m_4b7c = true;
			pet.ResetStack((ResetType)2, 5);
			pet.SupressNextAutoTransition();
			pet.PushUAction((UAction)0xd1);
			pet.EndUserTugToyTugging();
		}
	}
	int result;
	if (!pet.PopScript(&result) && result & 1) {
		if (pet.m_4b7c) {
			pet.m_goalManager->SetPlanStepStatus((PlanStatus)3);
			return;
		}
		if (pull < 0 && stretch == 0)
			pet.m_action = pet.m_action == 0xcd ? (UAction)0xce : (UAction)0xcd;
		else if (pull <= 20 && stretch <= 0) {
			if (pet.m_action == 0xce)
				pet.m_action = (UAction)0xcd;
			else if (pet.m_action == 0xd3)
				pet.m_action = (UAction)0xcb;
		} else if (pet.m_action == 0xcb) {
			pet.m_action = (UAction)0xd3;
			pet.m_fudgers[0].SetAimRate(100);
			pet.PushScriptElements(0x40000061, g_CursorSprite->GetID(), pet.m_internals.m_0000, pet.m_internals.m_0004, 3, 0x40000063);
		} else
			pet.m_action = (UAction)0xcb;
		pet.PushUAction(pet.m_action);
		if (pet.m_action == 0xd3)
			pet.PushScriptElements(0x40000061, 0, 0, 0, 0, 0x40000063);
		pet.PopScript(&result);
	}
}

void PetSprite::CleanUpAfterTugging(bool reset)
{
	if (m_activities.m_002c) {
		m_activities.m_002c = false;
		m_3cbc = -1;
		if (reset) {
			ResetStack((ResetType)0, 5);
			m_goalManager->SetGoalProcessing(true);
		}
	}
}

void PetSprite::TuggeeBecomesTugger(AlpoSprite *toy)
{
	Pet(m_other)->DetachSprites(-1, 666);
	AttachSprite(toy, MapFromUBall((UBall)3), (E3DToyAttach)1, -1, m_other, true, (EStackMode)0);
	MapAndPlayPetSound((PetSoundType)38);
	PushUAction((UAction)0xd0);
	NewState((PetState)0x3a);
}

void PetSprite::TuggeeDraw(AlpoSprite *toy)
{
	XTPoint<int> mouth = GetBallPoint(MapFromUBall((UBall)3));
	XTRect<int, long> rect = GetSpriteDrawRect1(this);
	if (m_other == g_CursorSprite) {
		if (GetNeutral() != MapFromUNeutral((UNeutral)15)) {
			toy->SetDrawPoint(mouth);
			XTPoint<int> place = GetSpriteLocation1(toy);
			XCursor::theirCursor->SetCursorPosition(place);
		} else
			rect.Offset(g_ShlGlobals->m_mouse[0].x - g_ShlGlobals->m_mouse[1].x, g_ShlGlobals->m_mouse[0].y - g_ShlGlobals->m_mouse[1].y);
	} else {
		XTPoint<int> point;
		if (toy && toy->GetAdjValue((EAdj)5) == 100)
			point = m_3cbc >= 0 ? ((ScriptSprite *)toy)->GetBallPoint(m_3cbc) : GetSpriteLocation1(toy);
		else
			point = GetSpriteLocation1(toy);
		int action = Pet(m_other)->m_action;
		if (GetNeutral() == MapFromUNeutral((UNeutral)15) && action != 0xce && Abs(point.x - mouth.x) <= 5 && Abs(point.y - mouth.y) <= 5)
			mouth = point;
		rect.Offset(point.x - mouth.x, point.y - mouth.y);
	}
	SetDrawRect(rect);
}

void PetSprite::EndUserTugToyTugging()
{
	if (!m_4b98)
		DetachSprites(-1, 666);
	if (g_ShlGlobals->m_mouseTrap->m_gain == cUserTugToyCursorGain) {
		g_ShlGlobals->m_mouseTrap->SetGain(1.0f);
		g_ShlGlobals->m_mouseTrap->Off();
	}
	if (m_activities.m_150) {
		Toy(m_activities.m_150)->m_tuggingPet = 0;
		if (m_3300 == (ScriptSprite *)(AlpoSprite *)m_activities.m_150)
			Toy(m_activities.m_150)->m_3cac = 1;
		else
			Toy(m_activities.m_150)->m_3cac = 0;
		Toy(m_activities.m_150)->m_ballz->ShowOrHideBall(13, true);
	}
	m_fudgers[5].Reset();
	m_fudgers[6].Reset();
	m_fudgers[7].Reset();
}
