// States of a pet that something has happened to: a cat that jumps up to the ceiling, and pets that are sprayed, painted
// or roll about like a potato bug. The name of the file is guessed.
#include "PetzCommon.h"
#include <stdlib.h>
#include "XStruct.h"
#include "Sprites.h"
#include "Affinity.h"
#include "ShlGlobals.h"
#include "GoalManager.h"
#include "States.h"
#include "ScriptVerbs.h"
#include "XBallz.h"
#include "XLinez.h"
#include "Area.h"
#include "Oberon.h"
#include "CursorSprite.h"

// The other one is known to be a pet here. How the authors wrote this is not known.
#define Pet(P) ((PetSprite *)(CharacterSprite *)(P))

// guessed name
static inline int Distance(const XTPoint<int> &a, const XTPoint<int> &b)
{
	int x = a.x - b.x;
	int y = a.y - b.y;
	return _fround(sqrt((double)(x * x + y * y)));
}

StateCatJumpToCeiling::StateCatJumpToCeiling() : State(0x32, 'DEF ')
{
}

StateCatJumpToCeiling::StateCatJumpToCeiling(const StateCatJumpToCeiling &other) : State(other)
{
}

void StateCatJumpToCeiling::Execute(CharacterSprite &sprite, bool isNew, bool isLeaving)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	if (isNew) {
		pet.m_4b7c = false;
		pet.m_4b78 = 0;
		pet.ResetStack((ResetType)1, 5);
		pet.SetHeadTracking(false, pet.m_other, (HeadTrackMode)0, 2000, false);
		pet.m_3048 = true;
		pet.EyesSad();
		pet.ResetStack((ResetType)2, 5);
		pet.SupressNextAutoTransition();
		XTPoint<int> p;
		p.x = pet.GetSpriteLocation1(&pet).x;
		p.y = g_ShlGlobals->m_screen.top;
		pet.m_3cd4 = pet.GetSpriteRotation1(&pet) > 0 ? 64 : -64;
		pet.PushScriptElements(VERB_ALIGN_FUDGE_BALL_TO_PT_SETUP, 0, pet.m_3cd4, VERB_END);
		pet.PushScriptElements(VERB_ALIGN_BALL_TO_PT_SETUP, pet.MapFromUBall((UBall)6), p.x, p.y, VERB_END);
		pet.PushUAction((UAction)0x96);
	}
	if (isLeaving) {
		pet.m_3048 = false;
		pet.LookForward();
		return;
	}
	if (pet.m_4b7c && pet.m_other) {
		XTPoint<int> here = pet.GetSpriteLocation1(&pet);
		const XTPoint<int> &there = pet.GetSpriteLocation1(pet.m_other);
		if (Distance(here, there) < pet.m_internals.m_0000) {
			pet.m_goalManager->SetPlanStepStatus((PlanStatus)4);
			return;
		}
	}
	int result;
	if (!pet.PopScript(&result) && result & 1) {
		if (!pet.m_4b7c) {
			XTPoint<int> p = pet.GetBallPoint(pet.MapFromUBall((UBall)6));
			int over = p.y - g_ShlGlobals->m_screen.top;
			if (over > 0) {
				XTPoint<int> place = pet.GetDrawPoint();
				place.y -= over;
				pet.SetDrawPoint(place);
			}
		}
		pet.m_4b7c = true;
		if (++pet.m_4b78 > 3 && PercentChance(20)) {
			pet.m_goalManager->SetPlanStepStatus((PlanStatus)3);
			return;
		}
		if (PercentChance(30))
			pet.MapAndPlayPetSound((PetSoundType)0x16);
		if (pet.GetSpriteRotation1(&pet) == 64 && PercentChance(20))
			pet.PushUAction((UAction)0x97);
		else
			pet.PushUAction((UAction)0x98);
		pet.PopScript(&result);
	}
}

StateSprayed::StateSprayed() : State(0x40, 'DEF ')
{
}

StateSprayed::StateSprayed(const StateSprayed &other) : State(other)
{
}

void StateSprayed::Execute(CharacterSprite &sprite, bool isNew, bool isLeaving)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	if (isNew) {
		pet.m_goalManager->SetGoalProcessing(false);
		pet.ResetStack((ResetType)2, 5);
		pet.SupressNextAutoTransition();
		pet.m_4b78 = 0;
		pet.SetHeadTracking(true, pet.m_other, (HeadTrackMode)0, 2500, false);
		pet.PushUAction(pet.m_action);
	}
	if (isLeaving) {
		if (!pet.m_goalManager->IsProcessing())
			pet.m_goalManager->SetGoalProcessing(true);
		pet.DefuzzPet();
		return;
	}
	if (pet.m_4b98) {
		if (pet.m_4b78 < 9) {
			int fuzz;
			if (pet.m_4b78 <= 3)
				fuzz = pet.m_4b78 / 3.0f * 10.0f;
			else
				fuzz = 10 - (int)((pet.m_4b78 - 3) / 6.0f * 10.0f);
			for (int i = pet.m_ballz->m_owner->m_linez->m_addedCount + pet.m_ballz->m_owner->m_linez->GetBalls() - 1; i >= 0; i--)
				pet.m_ballz->m_owner->m_linez->SetExtraFuzz(i, fuzz);
			pet.m_4b78++;
		} else if (pet.m_4b78 == 9)
			pet.DefuzzPet();
	}
	if (pet.m_4b78 == 5)
		pet.DetachSprites(100, 666);
	int result;
	if (!pet.PopScript(&result) && result & 1)
		pet.m_goalManager->SetGoalProcessing(true);
}

StatePainted::StatePainted() : State(0x42, 'DEF ')
{
}

StatePainted::StatePainted(const StatePainted &other) : State(other)
{
}

void StatePainted::Execute(CharacterSprite &sprite, bool isNew, bool isLeaving)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	if (isNew) {
		pet.PushUAction((UAction)(pet.m_recentFlags.m_0006 ? 0x179 : 0x17a));
		pet.m_4b78 = 0;
	}
	if (isLeaving)
		return;
	if (pet.m_recentFlags.m_0006) {
		pet.ResetStack((ResetType)0, 5);
		pet.PushUAction((UAction)0x179);
	}
	int result;
	if (!pet.PopScript(&result) && result & 1) {
		if (++pet.m_4b78 > 2) {
			pet.m_goalManager->SetPlanStepStatus((PlanStatus)3);
			return;
		}
		pet.PushUAction((UAction)0x17a);
	}
}

StatePotatoBug::StatePotatoBug() : State(0x41, 'DEF ')
{
}

StatePotatoBug::StatePotatoBug(const StatePotatoBug &other) : State(other)
{
}

void StatePotatoBug::Execute(CharacterSprite &sprite, bool isNew, bool isLeaving)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	bool isStopped = false;
	if (isNew) {
		pet.m_4ba0 = pet.GetSpriteRotation1(&pet);
		pet.m_4b98 = false;
		pet.m_4b99 = false;
		pet.m_4b9a = false;
		pet.m_fudgers[0].SetIsAimOff(false);
		pet.m_fudgers[2].SetIsAimOff(false);
		pet.EyesClosed();
		pet.PushCatLayeredAction(PickFrom2(0x5b1, 0x412), 1, 0);
		pet.PushUAction(pet.m_action);
		pet.DecrementTraitValue3(&pet, (BehaviorTrait)3, 60);
	}
	if (isLeaving) {
		pet.m_fudgers[0].SetIsAimOff(true);
		pet.m_fudgers[0].SetDriftTarget(0);
		pet.m_fudgers[2].SetDriftTarget(0);
		pet.m_fudgers[2].SetAimTarget(0);
		pet.SetGrabbing(0, 0);
		return;
	}
	int result;
	if (pet.PopScript(&result))
		return;
	XTPoint<int> corner;	// not set where the pet does not roll yet, although the horizon is asked for there: as in the original
	if (pet.m_4b98) {
		if ((g_ShlGlobals->m_2da[0] && !g_ShlGlobals->m_2da[1] || g_ShlGlobals->m_2d0[0] && !g_ShlGlobals->m_2d0[1]) && !pet.GetWhatThisSpriteIsHolding1(g_CursorSprite)) {
			if (pet.GetDrawRect().Contains(pet.GetSpriteLocation1(g_CursorSprite))) {
				pet.SetGrabbing(g_CursorSprite, 0);
				pet.m_4b9c = 0;
				pet.ResetStack((ResetType)2, 5);
				pet.SupressNextAutoTransition();
				pet.PushUAction((UAction)0x1e4);
				pet.PushCatLayeredAction(0x583, 1, 2);
				pet.PushCatLayeredAction(0x414, 1, 0);
			}
		}
		corner = pet.GetDrawRect().GetTL();
		int top = corner.y;
		if (pet.GetGrabbing() == g_CursorSprite && !g_ShlGlobals->m_2da[0] && !g_ShlGlobals->m_2d0[0]) {
			pet.SetGrabbing(0, 0);
			// thrown as fast as the mouse moved; with Distance() the order of the registers is another one
			int y = g_ShlGlobals->m_mouse[0].y - g_ShlGlobals->m_mouse[1].y;
			int x = g_ShlGlobals->m_mouse[0].x - g_ShlGlobals->m_mouse[1].x;
			pet.m_4b9c = Abs(_fround(sqrt((double)(x * x + y * y)))) / 2;
			pet.m_4ba0 = pet.PtToPtAngle(&g_ShlGlobals->m_mouse[1], &g_ShlGlobals->m_mouse[0]);
			if (pet.m_4ba0 == 0x7fff)
				pet.m_4ba0 = 0;
			if (top < g_Oberon.m_0004->GetHorizonAt(corner)) {
				pet.m_4b9a = true;
				pet.m_4b9c = pet.m_4b9c < 50 ? 50 : pet.m_4b9c;
				int sign = pet.m_4ba0 >= 0 ? 1 : -1;
				pet.m_4ba0 = CharacterSprite::Map0To100ToRange(Abs(pet.m_4ba0 % 100), 0, 30) * sign;
			}
			pet.ResetStack((ResetType)2, 5);
			pet.SupressNextAutoTransition();
			pet.PushCatLayeredAction(0x414, 1, 0);
			pet.PushCatLayeredAction(0x583, 1, 2);
			pet.PushUAction((UAction)0x1e4);
		}
		XTRect<int, long> rect;
		XTPoint<int> at = pet.GetSpriteLocation1(&pet);
		XTPoint<int> p = at;
		rect = pet.GetDrawRect();
		ProjectPoint(&p, pet.m_4ba0, pet.m_4b9c);
		pet.SetDrawPoint(p);
		bool isBounced = false;
		if (rect.left < g_ShlGlobals->m_screen.left) {
			p.x += (g_ShlGlobals->m_screen.left - rect.left) * 2;
			pet.m_4ba0 *= pet.m_4ba0 > 0 ? -1 : 1;
			if (pet.m_4b9c <= 0)
				isStopped = true;
			isBounced = true;
		} else if (rect.right > g_ShlGlobals->m_screen.right) {
			p.x += (g_ShlGlobals->m_screen.right - rect.right) * 2;
			pet.m_4ba0 *= pet.m_4ba0 < 0 ? -1 : 1;
			if (pet.m_4b9c <= 0)
				isStopped = true;
			isBounced = true;
		} else if (rect.top < g_Oberon.m_0004->GetHorizonAt(corner) && !pet.m_4b9a && !pet.GetGrabbing()) {
			p.y += (g_Oberon.m_0004->GetHorizonAt(corner) - rect.top) * 2;
			if (pet.m_4ba0 > 64 || pet.m_4ba0 < -64) {
				pet.m_4ba0 = NormalizeAngleFunc(128 - pet.m_4ba0);
				isBounced = true;
			}
			if (pet.m_4b9c <= 0)
				isStopped = true;
		} else if (rect.bottom > g_ShlGlobals->m_screen.bottom) {
			if (pet.m_4ba0 < 64 && pet.m_4ba0 > -64) {
				pet.m_4ba0 = NormalizeAngleFunc(128 - pet.m_4ba0);
				isBounced = true;
			}
			if (pet.m_4b9c <= 0)
				isStopped = true;
		}
		if (pet.m_4b9a && rect.top > g_Oberon.m_0004->GetHorizonAt(corner))
			pet.m_4b9a = false;
		if (isBounced) {
			if (pet.m_4b9c > 0)
				pet.m_4b9c -= Abs((50 - pet.m_4b9c) / 3);
			pet.PushCatLayeredAction(0x5b9, 1, 2);
			if (!pet.GetLayeredFramesRemaining(0) && PercentChance(40))
				pet.PushCatLayeredAction(PickFrom2(0x5b0, 0x412), 1, 0);
		}
		pet.SetDrawPoint(p);
		if (pet.m_4b9c > 0) {
			if (pet.m_4b9c < 35)
				pet.m_4b9c -= 3;
			pet.m_4b9c--;
			if (isStopped)
				pet.m_4b9c = 1;
		}
		if (pet.m_internals.m_0018 % 3 == 0 && pet.GetGrabbing() != g_CursorSprite && pet.m_4b9c > 0) {
			pet.BumpAnyToys();
			XTSmartPtr<CharacterSprite *> other;
			if (pet.GetOtherSuitablePet(other, (EChrz)-1)) {
				PetSprite *there = Pet(other);
				XTPoint<int> nose = pet.GetBallPoint(pet.MapFromUBall((UBall)0xf));
				XTRect<int, long> place = there->GetDrawRect();
				if (!pet.AmIAChildToYou(there) && place.Contains(nose))
					there->PushEvent((EventName)0x26, g_EmptySprite, &pet);
			}
		}
		double angle = pi / 128;
		angle = angle * pet.m_4ba0 + halfpi;
		double x = -cos(angle);
		double y = sin(angle);
		int speed = pet.m_4b9c;
		if (speed < 75 && speed > 20)
			speed = 75;
		double length = speed;
		pet.m_fudgers[0].SetDriftTarget(length * x * 0.5);
		pet.m_fudgers[2].SetDriftTarget(length * y * 0.5);
	} else {
		XTRect<int, long> rect = pet.GetDrawRect();
		if (rect.left < g_ShlGlobals->m_screen.left) {
			rect.Offset(g_ShlGlobals->m_screen.left - rect.left, 0);
			pet.m_4b9c = 0;
		}
		if (rect.right > g_ShlGlobals->m_screen.right) {
			rect.Offset(g_ShlGlobals->m_screen.right - rect.right, 0);
			pet.m_4b9c = 0;
		}
		if (rect.top < g_Oberon.m_0004->GetHorizonAt(corner)) {
			rect.Offset(0, g_Oberon.m_0004->GetHorizonAt(corner) - rect.top);
			pet.m_4b9c = 0;
		}
		if (rect.bottom > g_ShlGlobals->m_screen.bottom) {
			rect.Offset(0, g_ShlGlobals->m_screen.bottom - rect.bottom);
			pet.m_4b9c = 0;
		}
		pet.SetDrawRect(rect);
	}
	if (result & 1) {
		if (PercentChance(3)) {
			pet.m_goalManager->SetPlanStepStatus((PlanStatus)3);
			return;
		}
		pet.m_4b98 = true;
		if (pet.m_4b9c <= 0) {
			pet.m_4b9c = 0;
			pet.PushUAction((UAction)0x1e3);
		} else {
			pet.PushCatLayeredAction(0x583, 1, 2);
			pet.PushUAction((UAction)0x1e4);
		}
		pet.PopScript(&result);
	}
}
