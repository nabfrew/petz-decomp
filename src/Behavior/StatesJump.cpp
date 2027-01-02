// What a pet does when it jumps: to the edges of the screen and along them, and onto ledges and on them.
// The name of the file is guessed.
#include "PetzCommon.h"
#include <math.h>
#include <stdlib.h>
#include <time.h>
#include "XStruct.h"
#include "Sprites.h"
#include "Affinity.h"
#include "ShlGlobals.h"
#include "GoalManager.h"
#include "States.h"
#include "Oberon.h"
#include "Area.h"
#include "Personality.h"
#include "ScriptVerbs.h"
#include "Ledge.h"
#include "Sprite_Case.h"

StatePrepareForJump::StatePrepareForJump() : State(0x2b, 'DEF ')
{
}

StatePrepareForJump::StatePrepareForJump(const StatePrepareForJump &other) : State(other)
{
}

void StatePrepareForJump::Execute(CharacterSprite &sprite, bool isNew, bool isLeaving)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	PetState next = (PetState)0;
	int low, high;
	if (isNew) {
		pet.SetHeadTracking(true, pet.m_4ae4, (HeadTrackMode)0, 2500, false);
		if (!pet.m_4b98) {
			pet.SetupForJump(&low, &high, &next);
			if ((pet.GetSpriteRotation1(&pet) < low || pet.GetSpriteRotation1(&pet) > high) && pet.GetAdjValue((EAdj)1) == 0) {
				if (pet.m_activities.m_edge == 1 || pet.m_activities.m_edge == 7)
					pet.PushCatAction(Abs(pet.GetSpriteRotation1(&pet)) < 64 ? 0x143 : 0x142);
				else if (pet.m_activities.m_edge == 2 || pet.m_activities.m_edge == 6)
					pet.PushCatAction(Abs(pet.GetSpriteRotation1(&pet)) >= 64 ? 0x143 : 0x142);
			}
			if (PercentChance(50))
				pet.PushUAction((UAction)1);
		}
	}
	if (isLeaving)
		return;
	int result;
	if (!pet.PopScript(&result) && (result & 1)) {
		pet.SetupForJump(&low, &high, &next);
		if (pet.GetSpriteRotation1(&pet) >= low && pet.GetSpriteRotation1(&pet) <= high)
			pet.NewState(next);
		else
			pet.m_goalManager->SetPlanStepStatus((PlanStatus)4);
	}
}

StateJumpToEdge::StateJumpToEdge() : State(0x2c, 'DEF ')
{
}

StateJumpToEdge::StateJumpToEdge(const StateJumpToEdge &other) : State(other)
{
}

void StateJumpToEdge::Execute(CharacterSprite &sprite, bool isNew, bool isLeaving)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	if (isNew) {
		pet.m_4b7c = false;
		XTPoint<int> mine, others, way;
		FacingDirection facing;
		int ball = pet.MapFromUBall((UBall)6);
		pet.GetOrientationInfo(ball, &mine, pet.m_4ae4, &others, &facing, &way);
		if (pet.GetAdjValue((EAdj)1) == 0)
			pet.PushCatAction(0x12e);
		pet.PushScriptElements(VERB_ALIGN_FUDGE_BALL_TO_PT_SETUP, 0, pet.m_3cd4, VERB_END);
		if (pet.m_activities.m_edge != 5)
			pet.PushScriptElements(VERB_ALIGN_BALL_TO_PT_SETUP, ball, others.x, others.y, VERB_END);
		if (pet.GetAdjValue((EAdj)1) == 0)
			pet.PushCatAction(0x3a8);
		else
			pet.PushDogAction(0xc4);
		pet.PetGetsTiredAndHungry(2, 1);
		pet.m_4b88 = g_ShlGlobals->m_screen;
	}
	if (isLeaving)
		return;
	if (!pet.m_4b7c && pet.m_4b88 != g_ShlGlobals->m_screen && pet.m_activities.m_edge != 1) {
		pet.MapAndPlayPetSound((PetSoundType)32);
		pet.m_4b7c = true;
		pet.ResetStack((ResetType)0, 5);
		pet.m_goalManager->SetPlanStepStatus((PlanStatus)4);
		return;
	}
	int result;
	if (!pet.PopScript(&result) && (result & 1))
		pet.NewState((PetState)0x2d);
}

StateCrawlUpEdge::StateCrawlUpEdge() : State(0x2d, 'DEF ')
{
}

StateCrawlUpEdge::StateCrawlUpEdge(const StateCrawlUpEdge &other) : State(other)
{
}

void StateCrawlUpEdge::Execute(CharacterSprite &sprite, bool isNew, bool isLeaving)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	if (isNew) {
		pet.m_internals.m_009c = true;
		pet.m_4b7c = false;
		if (pet.AmICatlike())
			pet.m_activities.m_climbAction = PercentChance(pet.m_petzInfo->m_biorhythms[0].GetVal()) ? 0x1d0 : 0x12f;
		else
			pet.m_activities.m_climbAction = 0xc3;
		pet.PetGetsTiredAndHungry(2, 1);
	}
	if (isLeaving) {
		pet.StopAnySocialDiversion();
		return;
	}
	int result;
	if (pet.PopScript(&result) || !(result & 1))
		return;
	if (pet.m_4b7c) {
		pet.m_goalManager->SetPlanStepStatus((PlanStatus)3);
		return;
	}
	if (pet.AmICatlike()) {
		const XTRect<int, long> &screen = g_ShlGlobals->m_screen;
		int y = pet.GetSpriteLocation1(&pet).y - screen.top;
		if (y > pet.m_internals.m_0004 && y < pet.m_internals.m_0004 * 3 && pet.m_activities.m_edge != 5) {
			pet.NewState((PetState)0x2e);
			return;
		}
		if (pet.GetPersonality()->MatchAttitude(DataValue(100, 1), 5) && pet.m_activities.m_edge == 5) {
			pet.LookForward();
			if (pet.m_4b78 == 0 || !pet.CanWeClimbInThisDirection(pet.m_activities.m_climbAction)) {
				pet.PushCatAction(0x1ea);
				pet.m_4b78 = rand2(2, 8);
				if (++pet.m_4ba0 > 3 && PercentChance(25)) {
					pet.m_4b7c = true;
					pet.PushTransitionToNeutralPos(pet.MapFromUNeutral((UNeutral)1));
				} else if (pet.CanWeClimbInThisDirection(0x1d0) && pet.m_activities.m_climbAction != 0x1d0 && PercentChance(20))
					pet.m_activities.m_climbAction = 0x1d0;
				else if (pet.CanWeClimbInThisDirection(0x34f) && pet.m_activities.m_climbAction != 0x34f && PercentChance(25))
					pet.m_activities.m_climbAction = 0x34f;
				else if (pet.CanWeClimbInThisDirection(0x34e) && pet.m_activities.m_climbAction != 0x34e && PercentChance(50))
					pet.m_activities.m_climbAction = 0x34e;
				else
					pet.m_activities.m_climbAction = pet.m_activities.m_climbAction == 0x34d ? PickFrom3(0x1d0, 0x34f, 0x34e) : 0x34d;
			}
			if (!pet.m_4b7c) {
				pet.PushCatAction(pet.m_activities.m_climbAction);
				pet.m_4b78--;
			}
		} else {
			if (PercentChance(20))
				pet.PushCatAction(0x18a);
			else
				pet.LookForward();
			if (PercentChance(90) && pet.GetSpriteScreenArea(&pet) != 3) {
				int count = rand2(1, 4);
				if (PercentChance(25)) {
					if (PercentChance((100 - pet.m_petzInfo->m_biorhythms[0].GetVal()) / 2)) {
						pet.m_activities.m_climbAction = 0x1ea;
						count = 1;
					} else if (PercentChance(25))
						pet.m_activities.m_climbAction = 0x1eb;
					else
						pet.m_activities.m_climbAction = PercentChance(pet.m_petzInfo->m_biorhythms[0].GetVal()) ? 0x1d0 : 0x12f;
				} else if (PercentChance(25))
					pet.m_activities.m_climbAction = PickFrom3(0x34d, 0x34e, 0x34f);
				for (int i = 0; i < count; i++)
					pet.PushCatAction(pet.m_activities.m_climbAction);
			} else {
				pet.m_4b7c = true;
				pet.PushTransitionToNeutralPos(pet.MapFromUNeutral((UNeutral)1));
			}
		}
	} else {
		pet.PushDogAction(pet.m_activities.m_climbAction);
		pet.m_4b7c = PercentChance(50);
	}
	pet.PopScript(&result);
}

StateCrawlAlongCeiling::StateCrawlAlongCeiling() : State(0x2e, 'DEF ')
{
}

StateCrawlAlongCeiling::StateCrawlAlongCeiling(const StateCrawlAlongCeiling &other) : State(other)
{
}

void StateCrawlAlongCeiling::Execute(CharacterSprite &sprite, bool isNew, bool isLeaving)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	if (isNew) {
		pet.m_4b78 = 0;
		pet.m_internals.m_009c = true;
		pet.m_4b7c = false;
		const XTRect<int, long> &screen = g_ShlGlobals->m_screen;
		int x = _fround(pet.GetSpriteLocation1(&pet).x > Width(screen) / 2 + screen.left ? g_ShlGlobals->m_screen.right - pet.m_internals.m_0000 * 1.5 : g_ShlGlobals->m_screen.left + pet.m_internals.m_0000 * 1.5);
		int y = g_ShlGlobals->m_screen.top;
		pet.PushScriptElements(VERB_ALIGN_BALL_TO_PT_SETUP, pet.MapFromUBall((UBall)6), x, y, VERB_END);
		pet.PetGetsTiredAndHungry(2, 1);
	}
	if (isLeaving) {
		pet.StopAnySocialDiversion();
		return;
	}
	int result;
	if (pet.PopScript(&result) || !(result & 1))
		return;
	if (pet.m_4b7c) {
		pet.m_goalManager->SetPlanStepStatus((PlanStatus)3);
		return;
	}
	if (PercentChance(25))
		pet.PushCatAction(0x18a);
	else
		pet.LookForward();
	if ((PercentChance(80) || pet.m_4b78 == 0) && pet.GetSpriteLocation1(&pet).x > GetScreen().left
		&& pet.GetSpriteLocation1(&pet).x < GetScreen().right) {
		if (pet.m_4b78++ > 3 && PercentChance(pet.m_petzInfo->m_biorhythms[0].GetVal()))
			pet.PushCatAction(0x1bd);
		else if (PercentChance(20) && pet.m_activities.m_edge == 1)
			pet.PushCatAction(0x28d);
		else
			pet.PushCatAction(0x1d3);
	} else {
		pet.m_4b7c = true;
		pet.PushTransitionToNeutralPos(pet.MapFromUNeutral((UNeutral)1));
		if (PercentChance(50))
			pet.PushCatAction(0xd2);
	}
	pet.PopScript(&result);
}

StateJumpToLedge::StateJumpToLedge() : State(0x2f, 'DEF ')
{
}

StateJumpToLedge::StateJumpToLedge(const StateJumpToLedge &other) : State(other)
{
}

void StateJumpToLedge::Execute(CharacterSprite &sprite, bool isNew, bool isLeaving)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	if (isNew) {
		XTPoint<int> mine, others, way;
		FacingDirection facing;
		int ball = pet.MapFromUBall((UBall)7);
		pet.GetOrientationInfo(ball, &mine, pet.m_4ae4, &others, &facing, &way);
		bool isNarrow = pet.m_activities.m_onLedge->m_bounds.right - pet.m_activities.m_onLedge->m_bounds.left < 50;
		if (pet.GetAdjValue((EAdj)1) == 0) {
			pet.PushCatAction(0x3a6);
			pet.PushScriptElements(VERB_ALIGN_FUDGE_BALL_TO_PT_SETUP, 0, pet.m_3cd4, VERB_ALIGN_BALL_TO_PT_SETUP, ball, others.x, others.y, VERB_END);
			pet.PushCatAction(isNarrow ? 0x589 : 0x11e);
		} else {
			pet.PushScriptElements(VERB_ALIGN_FUDGE_BALL_TO_PT_SETUP, 0, pet.m_3cd4, VERB_ALIGN_BALL_TO_PT_SETUP, ball, others.x, others.y, VERB_END);
			pet.PushDogAction(0x63b);
		}
		pet.PetGetsTiredAndHungry(2, 1);
		pet.m_4bc0 = pet.m_activities.m_onLedge;
		pet.m_4b7c = false;
		pet.m_4b80 = others;
	}
	if (isLeaving)
		return;
	int result;
	if (pet.PopScript(&result))
		return;
	if (pet.IsCued((CueType)0)) {
		if (pet.IsShelfHere0()) {
			pet.SetDepth(g_Case, 0);
			pet.m_3b7c = true;
		}
		XTPoint<int> p = pet.GetBallPoint(pet.MapFromUBall((UBall)7));
		XTRect<int, long> r = pet.GetSpriteDrawRect1(&pet);
		r.Offset(pet.m_4b80.x - p.x, pet.m_4b80.y - p.y);
		pet.SetDrawRect(r);
	}
	if (result & 1)
		pet.m_goalManager->SetPlanStepStatus((PlanStatus)3);
}

void PetSprite::HandleLedgeMoveDuringJump()
{
	if (!m_4b7c) {
		MapAndPlayPetSound((PetSoundType)32);
		m_4b7c = true;
		ResetStack((ResetType)0, 5);
		m_goalManager->SetPlanStepStatus((PlanStatus)4);
	}
}



StateBeOnLedge::StateBeOnLedge() : State(0x30, 'DEF ')
{
}

StateBeOnLedge::StateBeOnLedge(const StateBeOnLedge &other) : State(other)
{
}

void StateBeOnLedge::Execute(CharacterSprite &sprite, bool isNew, bool isLeaving)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	if (isNew) {
		GoalToken *active = pet.m_goalManager->GetActiveGoalToken();
		if (active->m_38 < 100)
			active->m_38 = 100;
		pet.m_4b98 = false;
		pet.m_4b99 = false;
		pet.m_4b9a = pet.m_activities.m_onLedge->GetRect().right - pet.m_activities.m_onLedge->GetRect().left < 50;
		pet.m_4b7c = false;
		pet.m_internals.m_009c = true;
		pet.m_4b9c = pet.GetSpriteRotation1(&pet) > 0 ? 64 : -64;
		pet.m_4ba0 = 0;
		pet.m_4ba4 = 0;
		pet.m_4bb0 = 0;
		pet.m_4bc0 = pet.m_activities.m_onLedge;
		pet.m_otherLedge = pet.m_4bc0;
		pet.m_4bc0->m_2c++;
	}
	if (isLeaving) {
		pet.m_4bb0 = 0;
		if (pet.m_otherLedge)
			pet.m_otherLedge->m_2c--;
		pet.m_otherLedge = 0;
		pet.StopAnySocialDiversion();
		return;
	}
	bool isForSink = pet.m_goalManager->GetActiveGoalToken()->m_index == 0x56;
	if (!isForSink)
		pet.m_fudgers[0].SetFudgerNow(pet.m_4b9c);
	int result;
	XTPoint<int> p;
	if (pet.PopScript(&result))
		return;
	XTPoint<int> here = pet.GetDrawPoint();
	int feet = pet.GetDrawRect().bottom;
	int top = pet.m_activities.m_onLedge->GetRect().top;
	int off = feet - top - 20;
	if (!pet.m_4b98 && Abs(off) > 5) {
		XTRect<int, long> r = pet.GetSpriteDrawRect1(&pet);
		if (off < 20) {
			int by = off > 0 ? -1 : 1;
			r.top += by;
			r.bottom += by;
		} else {
			off = -off;
			r.top += off;
			r.bottom += off;
		}
		pet.SetDrawRect(r);
	}
	if (pet.m_4b98 && pet.IsCued((CueType)0))
		pet.m_4b7c = true;
	if (pet.IsCued((CueType)3)) {
		AlpoSprite *held = (AlpoSprite *)(ScriptSprite *)pet.m_3300;
		XTPoint<int> push = { 0, 0 };
		pet.DetachSprites(-1, 666);
		if (held && pet.m_action == 0x50) {
			ProjectPoint(&push, PickFrom2(1, -1) * rand2(96, 128), pet.IsThisAMouse(held) ? 80 : 50);
			held->SetVelocity(push);
		}
	}
	if (result & 1) {
		PushEventToAllPetz((EventName)0x23, g_EmptySprite, &pet, &pet);
		bool isHolding = pet.m_goalManager->GetActiveGoalToken()->m_index == 0x21;
		bool isAskew = false;
		bool isSitting = false;
		bool isNear = false;
		if (!isHolding) {
			isSitting = pet.GetNeutral() == pet.MapFromUNeutral((UNeutral)8);
			XTPoint<int> ball = pet.GetBallPointAfterSimulation(pet.MapFromUBall((UBall)4), isSitting ? -1 : pet.MapFromUAction((UAction)0x44), pet.MapFromUAction((UAction)4), pet.GetSpriteRotation1(&pet), pet.m_4b80, -1);
			if (pet.m_4b9c > 0)
				isNear = ball.x > pet.m_activities.m_onLedge->GetRect().left + 50;
			else
				isNear = ball.x < pet.m_activities.m_onLedge->GetRect().right - 50;
		}
		if (isForSink) {
			XTPoint<int> here = pet.GetSpriteLocation1(&pet);
			pfvector<AlpoSprite *, const char *> toys(0);
			AlpoSprite *sink = 0;
			GetAlpoList(toys, AdjMatch((EAdj)0, (ETest)0, 5), 0);
			for (int i = 0; i < toys.GetSize() && !sink; i++)
				if (!strcmp(toys[i]->m_loadInfo.m_file, "Sink"))
					sink = toys[i];
			if (!sink)
				isForSink = false;
			pet.m_4bb0 = XTSmartPtr<AlpoSprite *>(sink);
			XTPoint<int> there = pet.GetSpriteLocation1(sink);
			pet.m_4ae4->SetDrawPoint(there);
			int rotation = pet.GetSpriteRotation1(&pet);
			if (here.x < there.x) {
				if (rotation > 0)
					isAskew = true;
				else
					isNear = there.x - here.x > pet.m_internals.m_0000 * 1.5 && isNear;
			} else {
				if (rotation < 0)
					isAskew = true;
				else
					isNear = here.x - there.x > pet.m_internals.m_0000 * 1.5 && isNear;
			}
		}
		if (pet.m_4b98) {
			pet.m_goalManager->SetPlanStepStatus((PlanStatus)3);
			return;
		}
		if (pet.m_4b99 && pet.AmICatlike()) {
			pet.m_4b98 = true;
			pet.PushCatAction(0x58a);
		} else if (isHolding) {
			pet.m_internals.m_009c = false;
			if (pet.m_4ba0 == 0) {
				pet.m_other = pet.GetWhatThisSpriteIsHolding1(&pet);
				if (!pet.m_other) {
					pet.m_other = g_EmptySprite;
					pet.m_4ba0 = 3;
				}
			}
			switch (pet.m_4ba0) {
			case 0:
				pet.LookForward();
				pet.m_fudgers[4].SetAimTarget(-50);
				pet.m_fudgers[5].SetAimTarget(rand2(-20, 20));
				pet.PushUAction((UAction)1);
				if (PercentChance(50))
					pet.m_4ba0++;
				break;
			case 1:
				pet.m_action = (UAction)PickFrom3(0x4e, 0x4f, 0x50);
				pet.PushUAction(pet.m_action);
				pet.m_4ba0++;
				break;
			case 2:
				pet.LookAtSprite1(pet.m_other);
				pet.PushUAction((UAction)1);
				if (PercentChance(50))
					pet.m_4ba0++;
				break;
			case 3:
				if (pet.ComputeJumpDownPoint(p))
					pet.PushScriptElements(VERB_ALIGN_FUDGE_BALL_TO_PT_SETUP, 0, pet.GetSpriteRotation1(&pet), VERB_ALIGN_BALL_TO_PT_SETUP, pet.MapFromUBall((UBall)6), p.x, p.y, VERB_END);
				pet.PushCatAction(0x149);
				pet.m_4b98 = true;
				break;
			}
			pet.PopScript(&result);
			return;
		} else if (isForSink && !pet.m_4bb0->GetActive()) {
			pet.ResetStack((ResetType)0, 5);
			if (pet.ComputeJumpDownPoint(p))
				pet.PushScriptElements(VERB_ALIGN_FUDGE_BALL_TO_PT_SETUP, 0, pet.GetSpriteRotation1(&pet), VERB_ALIGN_BALL_TO_PT_SETUP, pet.MapFromUBall((UBall)6), p.x, p.y, VERB_END);
			pet.PushCatAction(0x149);
			pet.m_4b98 = true;
			pet.PopScript(&result);
			return;
		} else if (isForSink && !isAskew && !isNear) {
			pet.m_internals.m_009c = false;
			switch (pet.m_4ba4) {
			case 2:
				if (pet.ComputeJumpDownPoint(p))
					pet.PushScriptElements(VERB_ALIGN_FUDGE_BALL_TO_PT_SETUP, 0, pet.GetSpriteRotation1(&pet), VERB_ALIGN_BALL_TO_PT_SETUP, pet.MapFromUBall((UBall)6), p.x, p.y, VERB_END);
				pet.PushCatAction(0x149);
				pet.m_4b98 = true;
				break;
			case 1:
				pet.m_recentFlags.m_0014 = true;
				pet.PushCatAction(0x665);
				pet.m_4ba4++;
				break;
			case 0: {
				pet.m_recentFlags.m_0014 = false;
				if (g_ShlGlobals->m_30 && (pet.GetIsAdult() || !PercentChance(50)))
					pet.m_action = (UAction)0x45;
				else
					pet.m_action = (UAction)0x46;
				pet.m_3ccc = pet.GetSpriteLocation1(pet.m_4ae4);
				int rotation = pet.GetSpriteRotation1(&pet);
				pet.PushScriptElements(VERB_SET_FUDGER_RATE, 0, 2000, VERB_SET_FUDGER_TARGET, 0, rotation, VERB_ALIGN_BALL_TO_PT_SETUP, pet.MapFromUBall((UBall)6), pet.m_activities.m_onLedge->m_bounds.left, pet.m_activities.m_onLedge->m_bounds.top, VERB_END);
				pet.PushUAction(pet.m_action);
				pet.m_4ba4++;
				break;
			}
			}
			pet.PopScript(&result);
			return;
		} else if (pet.GetDependentID() == -1 && !(pet.AmICatlike() && PercentChance(pet.m_4b9a ? 5 : 20)) && !(pet.AmIDoglike() && PercentChance(50))) {
			if (pet.m_4b9a && pet.AmICatlike()) {
				if (PercentChance(50))
					pet.LookAtUser();
				else
					pet.LookAtRandomPoint();
				pet.PushCatAction(0x585);
				pet.PushCatAction(0x585);
				pet.PushCatAction(0x585);
				pet.PushCatAction(0x585);
				pet.PushCatAction(0x585);
			} else if (isForSink) {
				if (isAskew)
					pet.PushCatAction(0x67a);
				else if (isNear)
					pet.PushUAction((UAction)4);
			} else if (pet.AmICatlike() && PercentChance(25) && isNear) {
				if (!isSitting)
					pet.PushUAction((UAction)0x44);
				pet.PushUAction((UAction)4);
			} else if (pet.AmICatlike()) {
				pet.PushUAction((UAction)0x1a5);
				pet.m_4b99 = false;
			} else {
				pet.PushDogAction(PercentChance(pet.MapTraitToRange((BehaviorTrait)3, 0, 100)) ? 0x5ad : 0x5ae);
				pet.m_4b99 = false;
			}
		} else {
			if (pet.ComputeJumpDownPoint(p))
				pet.PushScriptElements(VERB_ALIGN_FUDGE_BALL_TO_PT_SETUP, 0, pet.GetSpriteRotation1(&pet), VERB_ALIGN_BALL_TO_PT_SETUP, pet.MapFromUBall((UBall)6), p.x, p.y, VERB_END);
			if (pet.AmICatlike()) {
				pet.PushCatAction(pet.m_4b9a ? 0x58a : 0x149);
				pet.m_4b98 = true;
			} else if (pet.GetDependentID() == -1 && !PercentChance(pet.MapTraitToRange((BehaviorTrait)3, 50, 100)))
				pet.PushDogAction(0x631);
			else {
				pet.PushDogAction(0x63c);
				pet.m_4b98 = true;
			}
		}
		if (pet.PopScript(&result))
			return;
	}
	if (isForSink && pet.m_4bb0 && !pet.m_4bb0->GetActive()) {
		if (!pet.m_4b98) {
			XTPoint<int> p;
			pet.ResetStack((ResetType)0, 5);
			if (pet.ComputeJumpDownPoint(p))
				pet.PushScriptElements(VERB_ALIGN_FUDGE_BALL_TO_PT_SETUP, 0, pet.GetSpriteRotation1(&pet), VERB_ALIGN_BALL_TO_PT_SETUP, pet.MapFromUBall((UBall)6), p.x, p.y, VERB_END);
			pet.PushCatAction(0x149);
		}
		pet.m_4b98 = true;
		return;
	}
	if (pet.m_internals.m_event.m_index != -1 && XTimestamp().SecondsSince(pet.m_internals.m_00c8) < 5 && pet.m_internals.m_event.m_index == 14
		&& pet.m_internals.m_event.m_first && (pet.m_internals.m_event.m_first->GetAdjValue((EAdj)18) == 100 || pet.m_internals.m_event.m_first->GetAdjValue((EAdj)2) == 37)) {
		pet.ResetStack((ResetType)2, 5);
		XTPoint<int> p;
		pet.PushUAction((UAction)0x1da);
		if (pet.ComputeJumpDownPoint(p))
			pet.PushScriptElements(VERB_ALIGN_FUDGE_BALL_TO_PT_SETUP, 0, pet.GetSpriteRotation1(&pet), VERB_ALIGN_BALL_TO_PT_SETUP, pet.MapFromUBall((UBall)6), p.x, p.y, VERB_END);
		if (pet.AmICatlike())
			pet.PushCatAction(pet.m_4b9a ? 0x58a : 0x149);
		else
			pet.PushDogAction(0x63c);
		pet.m_4b98 = true;
		pet.m_internals.m_event = EventToken(-1, g_EmptySprite, g_EmptySprite);
	}
	if (!isForSink) {
		if (pet.m_4bb0 && PercentChance(1))
			pet.m_4bb0 = 0;
		if (!pet.m_4bb0) {
			pfvector<AlpoSprite *, const char *> toys(0);
			GetAlpoList(toys, AdjMatch((EAdj)0, (ETest)0, 5), 0);
			for (int i = 0; i < toys.GetSize() && !pet.m_4bb0; i++) {
				if (toys[i]->GetActive() == true)
					pet.m_4bb0 = toys[i];
			}
			if (pet.m_4bb0) {
				dprintf(">>>>>>> looking at active sprite %s ", pet.m_4bb0->m_loadInfo.m_file);
				pet.EyesNormal();
				pet.LookAtSprite1(XTSmartPtr<AlpoSprite *>(pet.m_4bb0));
			}
		}
	}
}

bool PetSprite::ComputeJumpDownPoint(XTPoint<int> &point)
{
	XTPoint<int> p = GetBallPoint(MapFromUBall((UBall)6));
	p.x += GetSpriteRotation1(this) > 0 ? -150 : 150;
	p.y += 50;
	int y = g_Oberon.m_0004->GetHorizonAt(p);
	if (p.y >= y)
		return false;
	p.y = y + 50;
	point = p;
	return true;
}

void PetSprite::HandleLedgeMoveWhenOnLedge()
{
	if (!m_4b7c && m_activities.m_onLedge && m_4bc0) {
		XTPoint<int> p = GetSpriteLocation1(this);
		p.x += m_activities.m_onLedge->m_bounds.left - m_4bc0->m_bounds.left;
		p.y += m_activities.m_onLedge->m_bounds.top - m_4bc0->m_bounds.top;
		m_4bc0 = m_activities.m_onLedge;
		SetDrawPoint(p);
		if (!m_4b99) {
			m_4b99 = true;
			EyesSad();
			MapAndPlayPetSound((PetSoundType)21);
			ResetStack((ResetType)2, 5);
			SupressNextAutoTransition();
			if (GetAdjValue((EAdj)1) == 0) {
				if (percentChance(50))
					PushCatAction(0x585);
				else {
					PushCatAction(0x3a7);
					m_4b98 = true;
					m_4b7c = true;
				}
			} else
				PushDogAction(0x5ae);
		}
	}
}

StateDroppedOntoLedge::StateDroppedOntoLedge() : State(0x31, 'DEF ')
{
}

StateDroppedOntoLedge::StateDroppedOntoLedge(const StateDroppedOntoLedge &other) : State(other)
{
}

void StateDroppedOntoLedge::Execute(CharacterSprite &sprite, bool isNew, bool isLeaving)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	if (isNew) {
		pet.m_fudgers[0].SetFudgerNow(pet.GetSpriteRotation1(&pet) < 0 ? -64 : 64);
		pet.m_3ccc.x = pet.GetBallPoint(pet.MapFromUBall((UBall)8)).x;
		pet.m_3ccc.y = pet.m_activities.m_onLedge->m_bounds.top;
		int ball = pet.MapFromUBall((UBall)4);
		pet.PushScriptElements(VERB_ALIGN_BALL_TO_PT_SETUP, ball, pet.m_3ccc.x, pet.m_3ccc.y, VERB_END);
		pet.PushUAction((UAction)0x7d);
	}
	if (isLeaving)
		return;
	int result;
	if (pet.PopScript(&result))
		return;
	if (pet.IsCued((CueType)1)) {
		XTPoint<int> p = pet.GetBallPoint(pet.MapFromUBall((UBall)4));
		XTRect<int, long> r = pet.GetSpriteDrawRect1(&pet);
		r.Offset(pet.m_3ccc.x - p.x, pet.m_3ccc.y - p.y);
		pet.SetDrawRect(r);
	}
	pet.SetHeadTracking(false, 0, (HeadTrackMode)0, 2500, false);
	XTPoint<int> target = pet.GetSpriteLocation1(&pet);
	target.y = target.y + 1000;
	pet.SetHeadTarget(&target, 0);
	if (result & 1) {
		pet.m_goalManager->m_processing = true;
		if (pet.m_goalManager->GetActiveGoalToken()->m_index == 5 && pet.m_goalManager->GetActiveGoalToken()->m_38 == 100)
			pet.m_goalManager->DeleteGoal(0, true);
		pet.m_goalManager->AddGoal(GoalToken(5, 100, g_EmptySprite, g_EmptySprite, 1, -1, -1));
	}
}

void PetSprite::SetupForJump(int *low, int *high, PetState *next)
{
	switch (m_activities.m_edge) {
	case 5:
		*low = -50;
		*high = 50;
		m_3cd4 = 0;
		*next = (PetState)0x2c;
		break;
	case 1:
		*low = 14;
		*high = 114;
		m_3cd4 = 64;
		*next = (PetState)0x2c;
		break;
	case 2:
		*low = -114;
		*high = -14;
		m_3cd4 = -64;
		*next = (PetState)0x2c;
		break;
	case 6:
		*low = -114;
		*high = -14;
		m_3cd4 = -64;
		*next = (PetState)0x2f;
		break;
	case 7:
		*low = 14;
		*high = 114;
		m_3cd4 = 64;
		*next = (PetState)0x2f;
		break;
	}
}

EdgeName PetSprite::PutUtilityAtClosestEdge()
{
	XTPoint<int> p = GetSpriteLocation1(this);
	EdgeName edge;
	if (p.x > g_ShlGlobals->m_screen.left && p.x < g_ShlGlobals->m_screen.left + m_internals.m_0000 * 2 && Abs(64 - GetSpriteRotation1(this)) < 50) {
		edge = (EdgeName)1;
		p.x = g_ShlGlobals->m_screen.left;
	} else if (p.x < g_ShlGlobals->m_screen.right && p.x > g_ShlGlobals->m_screen.right - m_internals.m_0000 * 2 && Abs(-64 - GetSpriteRotation1(this)) < 50) {
		edge = (EdgeName)2;
		p.x = g_ShlGlobals->m_screen.right;
	} else
		edge = (EdgeName)5;
	m_4ae4->SetDrawPoint(MakePoint(p.x, p.y - Random() % 100 - 150));
	return edge;
}

void PetSprite::PutUtilityAtJumpOnEdge(const XTSmartPtr<Ledge *> &ledge, EdgeName edge)
{
	XTPoint<int> p = GetSpriteLocation1(this);
	switch (edge) {
	case 5:
		p.y += -150 - Random() % 100;
		break;
	case 1:
		p.x = g_ShlGlobals->m_screen.left;
		p.y += -150 - Random() % 100;
		break;
	case 2:
		p.x = g_ShlGlobals->m_screen.right;
		p.y += -150 - Random() % 100;
		break;
	case 6: {
		XTRect<int, long> r = ledge->m_bounds;
		p.x = r.left + 50;
		p.y = r.top;
		break;
	}
	case 7: {
		XTRect<int, long> r = ledge->m_bounds;
		p.x = r.right - 50;
		p.y = r.top;
		break;
	}
	}
	m_4ae4->SetDrawPoint(p);
}

XTRect<int, long> PetSprite::GetJumpOnSpriteRect(AlpoSprite *sprite, EdgeName)
{
	return GetSpriteDrawRect1(sprite);
}

bool PetSprite::CanWeClimbInThisDirection(int action)
{
	XTRect<int, long> r = GetDrawRect();
	switch (action) {
	case 0x1d0:
		return r.top - g_ShlGlobals->m_screen.top > m_internals.m_0000 / 2;
	case -1:
		return false;
	case 0x34d:
		return g_ShlGlobals->m_screen.right - r.right > m_internals.m_0000 / 2;
	case 0x34f:
		return g_ShlGlobals->m_screen.bottom - r.bottom > m_internals.m_0000 / 2;
	case 0x34e:
		return r.left - g_ShlGlobals->m_screen.left > m_internals.m_0000 / 2;
	default:
		return false;
	}
}
