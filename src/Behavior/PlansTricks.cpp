// Plans for tricks and for mischief, and how a pet finds the toy for something. The name of the file is guessed.
#include "PetzCommon.h"
#include <stdlib.h>
#include "XStruct.h"
#include "Sprites.h"
#include "Affinity.h"
#include "GoalManager.h"
#include "Goal.h"
#include "Plans.h"
#include "BannerSprite.h"
#include "CursorSprite.h"
#include "Sprite_Util.h"
#include "Sprite_Case.h"
#include "Oberon.h"
#include "Match.h"
#include "ShlGlobals.h"


PlanTrickBounceOnSprite::PlanTrickBounceOnSprite() : Plan((PetPlanName)-1, PetPlanNameStrings[100], 100)
{
}

PlanTrickBounceOnSprite::PlanTrickBounceOnSprite(const PlanTrickBounceOnSprite &other) : Plan(other)
{
}

void PlanTrickBounceOnSprite::Execute(CharacterSprite &sprite, PlanToken &token)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	int index = token.m_index;
	if (!token.m_state) {
		token.m_state = 1;
		if (token.m_30 == 3) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)4);
			return;
		}
	}
	switch (token.m_step) {
	case 0: {
		AlpoSprite *prop;
		if (token.m_2c != -1)
			prop = g_Oberon.FindPet(token.m_2c);
		else
			prop = pet.FindABouncyBallishProp();
		if (!prop) {
			pet.m_goalManager->PlanFailure();
			return;
		}
		pet.m_other = prop;
		token.m_30 = pet.IsSpriteInContainer1(prop) ? 1 : 3;
		pet.HandleRewarded(pet.m_goalManager->GetActiveGoalToken()->m_first, g_EmptySprite, true, false);
		pet.m_goalManager->PlanSuccess();
		return;
	}
	case 4:
		pet.ResetLocomoteVariables0();
		pet.m_locomote.m_headTrack = (HeadTrackMode)1;
		pet.m_locomote.m_0014 = true;
		pet.m_locomote.m_0015 = false;
		pet.LocomoteToSprite1(token.m_first);
		break;
	case 8:
		token.m_4c = 0;
		pet.ResetDockingVariables0();
		pet.m_3cb8 = pet.MapFromUBall((UBall)20);
		pet.m_3ccc = pet.GetSpriteLocation1(token.m_first);
		pet.SkidorJumpDockToSprite2(token.m_first, (UAction)0x52);
		break;
	case 11:
		if (token.m_first->GetAdjValue((EAdj)8) == 100)
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)16);
		else
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)4);
		return;
	case 12:
		pet.PlayUAction4((UAction)token.m_28, false, token.m_first, token.m_second, true);
		break;
	case 16:
		pet.DetachSprites(-1, 666);
		pet.HandleRewarded(pet.m_goalManager->GetActiveGoalToken()->m_first, g_EmptySprite, true, false);
		pet.m_goalManager->PlanSuccess();
		return;
	}
	if (index != token.m_index)
		return;
	if (token.m_step % 4 == 1 && (pet.IsSpriteInContainer1(token.m_first) || pet.IsSpriteBeingHeldByCursor1(token.m_first) || pet.IsSpriteBeingHeldByAPetOrMouse1(token.m_first))) {
		pet.DetachSprites(-1, 666);
		pet.m_goalManager->PlanFailure();
		return;
	}
	if (token.m_step % 4 == 2) {
		token.m_state = 5;
		pet.m_goalManager->UpdatePlan(token);
	} else if (token.m_step % 4 == 3) {
		pet.DetachSprites(-1, 666);
		pet.m_goalManager->PlanFailure();
	}
}

PlanTrickFetchSprite::PlanTrickFetchSprite() : Plan((PetPlanName)-1, PetPlanNameStrings[101], 101)
{
}

PlanTrickFetchSprite::PlanTrickFetchSprite(const PlanTrickFetchSprite &other) : Plan(other)
{
}

void PlanTrickFetchSprite::Execute(CharacterSprite &sprite, PlanToken &token)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	int index = token.m_index;
	if (!token.m_state) {
		token.m_state = 1;
		if (token.m_30 == 3) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)4);
			return;
		}
	}
	switch (token.m_step) {
	case 0: {
		AlpoSprite *prop;
		if (token.m_2c != -1)
			prop = g_Oberon.FindPet(token.m_2c);
		else
			prop = pet.FindAFetchProp();
		if (!prop) {
			pet.m_goalManager->PlanFailure();
			return;
		}
		pet.m_other = prop;
		if (pet.IsSpriteInContainer1(prop))
			token.m_30 = 1;
		else if (!pet.AmIAttachedToSprite1(prop))
			token.m_30 = 2;
		else
			token.m_30 = 3;
		pet.HandleRewarded(pet.m_goalManager->GetActiveGoalToken()->m_first, g_EmptySprite, true, false);
		pet.m_goalManager->PlanSuccess();
		return;
	}
	case 4:
		pet.ResetLocomoteVariables0();
		pet.m_locomote.m_reach = pet.m_internals.m_0000;
		pet.m_locomote.m_mostTurn = 64;
		pet.m_locomote.m_0018 = true;
		pet.LocomoteToSprite1(token.m_second);
		pet.PushUAction((UAction)0x5d);
		break;
	case 8:
		if (!pet.AmIAttachedToSprite1(token.m_first)) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)12);
			return;
		}
		pet.DropSprite2((UAction)0x4e, 0);
		break;
	case 12:
		pet.HandleRewarded(pet.m_goalManager->GetActiveGoalToken()->m_first, g_EmptySprite, true, false);
		pet.m_goalManager->PlanSuccess();
		return;
	}
	if (index != token.m_index)
		return;
	if (token.m_step % 4 == 1 && (pet.IsSpriteInContainer1(token.m_first) || pet.IsSpriteBeingHeldByCursor1(token.m_first) || pet.IsSpriteBeingHeldByAPetOrMouse1(token.m_first))) {
		pet.DetachSprites(-1, 666);
		pet.m_goalManager->PlanFailure();
		return;
	}
	if (token.m_step % 4 == 2) {
		token.m_state = 5;
		pet.m_goalManager->UpdatePlan(token);
	} else if (token.m_step % 4 == 3) {
		pet.DetachSprites(-1, 666);
		pet.m_goalManager->PlanFailure();
	}
}

PlanTrickPerformLeftOrRight::PlanTrickPerformLeftOrRight() : Plan((PetPlanName)-1, PetPlanNameStrings[102], 102)
{
}

PlanTrickPerformLeftOrRight::PlanTrickPerformLeftOrRight(const PlanTrickPerformLeftOrRight &other) : Plan(other)
{
}

void PlanTrickPerformLeftOrRight::Execute(CharacterSprite &sprite, PlanToken &token)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	int index = token.m_index;
	if (!token.m_state) {
		token.m_state = 1;
		if (token.m_30 == 0) {
			token.m_30 = 3;
			pet.m_other = token.m_first;
			pet.HandleRewarded(pet.m_goalManager->GetActiveGoalToken()->m_first, g_EmptySprite, true, false);
			pet.m_goalManager->PlanSuccess();
			return;
		}
		if (Abs(pet.GetSpriteRotation1(&pet) - token.m_2c) <= 16) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)4);
			return;
		}
		int angle = rand2(-16, 16) + token.m_2c;
		token.m_vars.m_50 = NormalizeAngleFunc(angle);
	}
	switch (token.m_step) {
	case 0:
		pet.LookAtSprite1(token.m_first);
		pet.BounceToRotation1(token.m_vars.m_50);
		break;
	case 4:
		pet.LookAtSprite1(token.m_first);
		pet.PlayUAction4((UAction)token.m_28, false, token.m_first, token.m_second, true);
		break;
	case 8:
		pet.HandleRewarded(pet.m_goalManager->GetActiveGoalToken()->m_first, g_EmptySprite, true, false);
		pet.m_goalManager->PlanSuccess();
		return;
	}
	if (index != token.m_index)
		return;
	if (token.m_step % 4 == 1 && pet.IsSpriteInContainer1(token.m_first)) {
		pet.m_goalManager->PlanFailure();
		return;
	}
	if (token.m_step % 4 == 2) {
		token.m_state = 5;
		pet.m_goalManager->UpdatePlan(token);
	} else if (token.m_step % 4 == 3)
		pet.m_goalManager->PlanFailure();
}

PlanTrickPerformMetascript::PlanTrickPerformMetascript() : Plan((PetPlanName)-1, PetPlanNameStrings[103], 103)
{
}

PlanTrickPerformMetascript::PlanTrickPerformMetascript(const PlanTrickPerformMetascript &other) : Plan(other)
{
}

void PlanTrickPerformMetascript::Execute(CharacterSprite &sprite, PlanToken &token)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	int index = token.m_index;
	if (!token.m_state) {
		token.m_state = 1;
		if (token.m_30 == 0) {
			token.m_30 = 3;
			pet.m_other = token.m_first;
			pet.HandleRewarded(pet.m_goalManager->GetActiveGoalToken()->m_first, g_EmptySprite, true, false);
			pet.m_goalManager->PlanSuccess();
			return;
		}
	}
	switch (token.m_step) {
	case 0:
		pet.LookAtSprite1(token.m_first);
		pet.PlayUAction4((UAction)token.m_28, false, token.m_first, token.m_second, true);
		break;
	case 4:
		pet.HandleRewarded(pet.m_goalManager->GetActiveGoalToken()->m_first, g_EmptySprite, true, false);
		pet.m_goalManager->PlanSuccess();
		return;
	}
	if (index != token.m_index)
		return;
	if (token.m_step % 4 == 1 && pet.IsSpriteInContainer1(token.m_first)) {
		pet.m_goalManager->PlanFailure();
		return;
	}
	if (token.m_step % 4 == 2) {
		token.m_state = 5;
		pet.m_goalManager->UpdatePlan(token);
	} else if (token.m_step % 4 == 3)
		pet.m_goalManager->PlanFailure();
}

PlanTrickPreWait::PlanTrickPreWait() : Plan((PetPlanName)-1, PetPlanNameStrings[104], 104)
{
}

PlanTrickPreWait::PlanTrickPreWait(const PlanTrickPreWait &other) : Plan(other)
{
}

void PlanTrickPreWait::Execute(CharacterSprite &sprite, PlanToken &token)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	int index = token.m_index;
	if (!token.m_state) {
		token.m_state = 1;
		token.m_vars.m_tries = 0;
		BannerAble::s_BEvent = g_BannerSprite->m_banners[PickFrom5(1, 2, 3, 4, 5)];
	}
	PetPlanName plan;
	switch (token.m_step) {
	case 0:
		token.m_vars.m_e0 = -1;
		token.m_vars.m_e4 = 0;
		pet.DetachSprites(-1, 666);
		pet.ResetLocomoteVariables0();
		pet.m_locomote.m_reach = pet.m_internals.m_0000;
		pet.LocomoteToSprite1(token.m_second);
		pet.PushUAction((UAction)0x5e);
		break;
	case 2:
		token.m_vars.m_50 = rand2(-20, 20);
		if (Abs(pet.GetSpriteRotation1(&pet)) < 40) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)8);
			return;
		}
		break;
	case 4:
		pet.BounceToRotation1(token.m_vars.m_50);
		if (index != token.m_index)
			return;
		pet.LookAtSprite1(token.m_first);
		break;
	case 7:
		pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)8);
		return;
	case 8:
		pet.LookAtSprite1(token.m_first);
		pet.PlayUAction4((UAction)(token.m_28 ? 0x212 : 0x210), false, token.m_first, token.m_second, true);
		break;
	case 9: {
		XTPoint<int> mouth = pet.GetUBallPoint((UBall)10);
		AlpoSprite *held = pet.GetWhatThisSpriteIsHolding1(g_CursorSprite);
		if (!held) {
			pet.m_goalManager->PlanFailure();
			return;
		}
		if (pet.GetDistanceFromPointToSprite2(mouth, held) < 10) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)40);
			return;
		}
		if (pet.GetDistanceToSprite1(token.m_first) > pet.m_internals.m_0000 * 3) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)0);
			return;
		}
		if (g_CursorSprite->m_gesture != -1) {
			if (token.m_28 > 0)
				pet.LearnTrick(false);
			token.m_vars.m_e0 = g_CursorSprite->m_gesture;
			token.m_vars.m_e4 = g_CursorSprite->m_ball;
			pet.ResetStack((ResetType)1, 5);
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)12);
			return;
		}
		break;
	}
	case 10:
		if (++token.m_vars.m_tries <= 3) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)8);
			return;
		}
		if (token.m_28 > 0)
			pet.LearnTrick(false);
		token.m_vars.m_e0 = 0;
		token.m_vars.m_e4 = 0;
		pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)16);
		return;
	case 12:
		pet.WaitAndWatchSprite3(token.m_first, (UAction)0x211, false);
		break;
	case 16: {
		int first, second;
		pet.GetTrickToDo(token.m_first, (GestureType)token.m_vars.m_e0, token.m_vars.m_e4, &plan, &first, &second);
		GoalToken *active = pet.m_goalManager->GetActiveGoalToken();
		active->m_28 = first;
		active->m_2c = second;
		active->m_30 = plan;
		pet.HandleRewarded(pet.m_goalManager->GetActiveGoalToken()->m_first, g_EmptySprite, true, false);
		pet.m_goalManager->PlanSuccess();
		return;
	}
	case 40:
		pet.EatFromHand0();
		break;
	case 43:
		pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)0);
		return;
	case 44:
		if (pet.m_internals.m_0028 != -1)
			pet.LearnTrick(true);
		pet.HandleRewarded(pet.m_goalManager->GetActiveGoalToken()->m_first, g_EmptySprite, true, false);
		pet.m_goalManager->PlanSuccess();
		return;
	}
	if (index != token.m_index)
		return;
	if (token.m_step % 4 == 1 && pet.IsSpriteInContainer1(token.m_first)) {
		pet.m_goalManager->PlanFailure();
		return;
	}
	if (token.m_step % 4 == 2) {
		token.m_state = 5;
		pet.m_goalManager->UpdatePlan(token);
	} else if (token.m_step % 4 == 3)
		pet.m_goalManager->PlanFailure();
}

PlanTrickSlideOnWall::PlanTrickSlideOnWall() : Plan((PetPlanName)-1, PetPlanNameStrings[105], 105)
{
}

PlanTrickSlideOnWall::PlanTrickSlideOnWall(const PlanTrickSlideOnWall &other) : Plan(other)
{
}

void PlanTrickSlideOnWall::Execute(CharacterSprite &sprite, PlanToken &token)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	int index = token.m_index;
	if (!token.m_state) {
		token.m_state = 1;
		if (token.m_30 == 0) {
			token.m_30 = 3;
			pet.m_other = token.m_first;
			pet.HandleRewarded(pet.m_goalManager->GetActiveGoalToken()->m_first, g_EmptySprite, true, false);
			pet.m_goalManager->PlanSuccess();
			return;
		}
		token.m_vars.m_90 = GetScreen();
		int rotation = pet.GetSpriteRotation1(&pet);
		XTPoint<int> point = pet.GetSpriteLocation1(&pet);
		if (token.m_28 == 1) {
			token.m_vars.m_edge = (EdgeName)5;
			if (Abs(rotation) < 50)
				pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)8);
			else
				pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)4);
			return;
		} else if (token.m_28 == 3) {
			token.m_vars.m_edge = (EdgeName)1;
			if (point.x - GetScreen().left < pet.m_internals.m_0000 * 2) {
				if (Abs(rotation - 64) < 50)
					pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)8);
				else
					pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)4);
				return;
			}
			point.x = GetScreen().left + pet.m_internals.m_0000 * 2;
			pet.m_4ae4->SetDrawPoint(point);
		} else if (token.m_28 == 4) {
			token.m_vars.m_edge = (EdgeName)2;
			if (GetScreen().right - point.x < pet.m_internals.m_0000 * 2) {
				if (Abs(rotation - 64) < 50)
					pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)8);
				else
					pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)4);
				return;
			}
			point.x = GetScreen().right - pet.m_internals.m_0000 * 2;
			pet.m_4ae4->SetDrawPoint(point);
		} else {
			if (Abs(rotation - 64) < 50 && point.x - GetScreen().left < pet.m_internals.m_0000 * 2) {
				token.m_vars.m_edge = (EdgeName)1;
				pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)8);
				return;
			}
			if (Abs(rotation + 64) < 50 && GetScreen().right - point.x < pet.m_internals.m_0000 * 2) {
				token.m_vars.m_edge = (EdgeName)2;
				pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)8);
				return;
			}
			int turn = Abs(rotation);
			token.m_vars.m_edge = (EdgeName)5;
			if (turn < 50)
				pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)8);
			else
				pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)4);
			return;
		}
	}
	switch (token.m_step) {
	case 0:
		pet.ResetLocomoteVariables0();
		pet.m_locomote.m_0015 = false;
		pet.LocomoteToSprite1(pet.m_4ae4);
		break;
	case 2:
		if (Abs(pet.GetSpriteRotation1(&pet) - (token.m_vars.m_edge == 1 ? 64 : -64)) < 50) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)8);
			return;
		}
		break;
	case 4:
		pet.BounceToRotation1(0);
		break;
	case 8:
		pet.JumpToEdgeAndClimb2(token.m_vars.m_edge, true);
		break;
	case 12:
		pet.HandleRewarded(pet.m_goalManager->GetActiveGoalToken()->m_first, g_EmptySprite, true, false);
		pet.m_goalManager->PlanSuccess();
		return;
	}
	if (index != token.m_index)
		return;
	if (token.m_step % 4 == 1 && token.m_vars.m_90 != GetScreen()) {
		pet.m_goalManager->PlanFailure();
		return;
	}
	if (token.m_step % 4 == 2) {
		token.m_state = 5;
		pet.m_goalManager->UpdatePlan(token);
	} else if (token.m_step % 4 == 3)
		pet.m_goalManager->PlanFailure();
}

PlanTrickToyBalance::PlanTrickToyBalance() : Plan((PetPlanName)-1, PetPlanNameStrings[106], 106)
{
}

PlanTrickToyBalance::PlanTrickToyBalance(const PlanTrickToyBalance &other) : Plan(other)
{
}

void PlanTrickToyBalance::Execute(CharacterSprite &sprite, PlanToken &token)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	int index = token.m_index;
	if (!token.m_state) {
		token.m_state = 1;
		if (token.m_30 == 3) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)4);
			return;
		}
	}
	switch (token.m_step) {
	case 0: {
		AlpoSprite *prop;
		if (token.m_2c != -1)
			prop = g_Oberon.FindPet(token.m_2c);
		else
			prop = pet.FindABouncyBallishProp();
		if (!prop) {
			pet.m_goalManager->PlanFailure();
			return;
		}
		pet.m_other = prop;
		if (pet.IsSpriteInContainer1(prop))
			token.m_30 = 1;
		else if (!pet.AmIAttachedToSprite1(prop))
			token.m_30 = 2;
		else
			token.m_30 = 3;
		pet.HandleRewarded(pet.m_goalManager->GetActiveGoalToken()->m_first, g_EmptySprite, true, false);
		pet.m_goalManager->PlanSuccess();
		return;
	}
	case 4:
		pet.DetachSprites(-1, 666);
		pet.AttachSprite(token.m_first, pet.MapFromUBall((UBall)20), (E3DToyAttach)0, -1, 0, true, (EStackMode)0);
		pet.PlayUAction4((UAction)token.m_28, false, token.m_first, token.m_second, true);
		break;
	case 8:
		pet.DetachSprites(-1, 666);
		pet.HandleRewarded(pet.m_goalManager->GetActiveGoalToken()->m_first, g_EmptySprite, true, false);
		pet.m_goalManager->PlanSuccess();
		return;
	}
	if (index != token.m_index)
		return;
	if (token.m_step % 4 == 1 && (pet.IsSpriteInContainer1(token.m_first) || pet.IsSpriteBeingHeldByCursor1(token.m_first) || pet.IsSpriteBeingHeldByAPetOrMouse1(token.m_first))) {
		pet.DetachSprites(-1, 666);
		pet.m_goalManager->PlanFailure();
		return;
	}
	if (token.m_step % 4 == 2) {
		token.m_state = 5;
		pet.m_goalManager->UpdatePlan(token);
	} else if (token.m_step % 4 == 3) {
		pet.DetachSprites(-1, 666);
		pet.m_goalManager->PlanFailure();
	}
}

PlanNaughtyHideAllToys::PlanNaughtyHideAllToys() : Plan((PetPlanName)-1, PetPlanNameStrings[57], 57)
{
}

PlanNaughtyHideAllToys::PlanNaughtyHideAllToys(const PlanNaughtyHideAllToys &other) : Plan(other)
{
}

void PlanNaughtyHideAllToys::Execute(CharacterSprite &sprite, PlanToken &token)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	int index = token.m_index;
	if (!token.m_state) {
		token.m_state = 1;
		if (g_ShlGlobals && g_ShlGlobals->m_2b) {
			pet.m_goalManager->PlanFailure();
			return;
		}
		token.m_vars.m_50 = pet.GetAllToys(true, 0, pet.m_internals.m_0adc, true, false);
		if (token.m_vars.m_50 <= 0) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)72);
			return;
		}
		token.m_vars.m_tries = 0;
	}
	switch (token.m_step) {
	case 0:
		if (!pet.IsShelfHere0()) {
			pet.m_goalManager->PlanFailure();
			return;
		}
		token.m_first = pet.m_internals.m_0adc[token.m_vars.m_tries];
		if (!token.m_first) {
			dprintf("\n## WARNING: DESTROYED TOY IN PlanNaughtyHideAllToys\n");
			pet.m_goalManager->PlanFailure();
			return;
		}
		if (pet.IsSpriteInShelf1(token.m_first))
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)4);
		else
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)16);
		return;
	case 4:
		pet.ResetLocomoteVariables0();
		pet.m_locomote.m_reach = pet.m_internals.m_0000 / 2;
		pet.LocomoteToSprite1(token.m_first);
		break;
	case 8:
		token.m_4c = 4;
		pet.ResetDockingVariables0();
		pet.BounceDockToSprite2(token.m_first, -1);
		break;
	case 11:
		pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)4);
		return;
	case 12:
		pet.SwatSprite1(token.m_first);
		break;
	case 13:
		if (pet.GetDistanceToSprite1(token.m_first) > pet.m_internals.m_0000) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)4);
			return;
		}
		break;
	case 14:
		if (pet.IsSpriteInShelf1(token.m_first)) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)4);
			return;
		}
		break;
	case 16:
		pet.ResetLocomoteVariables0();
		pet.m_locomote.m_0018 = true;
		pet.m_locomote.m_reach = pet.m_internals.m_0000 / 2;
		pet.m_locomote.m_0014 = PercentChance(20);
		pet.LocomoteToSprite1(token.m_first);
		break;
	case 20:
		token.m_4c = 16;
		pet.ResetDockingVariables0();
		pet.PounceOnSprite1(token.m_first);
		break;
	case 23:
		pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)16);
		return;
	case 24:
		pet.ResetPickUpVariables0();
		pet.PickUpSprite4(token.m_first, (UAction)0x5a, 0, false);
		break;
	case 28: {
		pet.ResetLocomoteVariables0();
		XTPoint<int> corner;
		pet.TargetACornerToAvoidSprite(g_Case, &corner);
		pet.LocomoteToPoint2(corner.x, corner.y);
		break;
	}
	case 29:
		if (!pet.AmIOverlappingWithSprite1(g_Case)) {
			const XTRect<int, long> &screen = g_ShlGlobals->m_screen;
			if (screen.Contains(pet.GetSpriteLocation1(&pet))) {
				pet.SetDepth(g_Case, 0);
				token.m_first->SetDepth(g_Case, 0);
				pet.ResetStack((ResetType)0, 5);
				pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)32);
				return;
			}
		}
		break;
	case 30:
		if (pet.AmIOverlappingWithSprite1(g_Case)) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)28);
			return;
		}
		break;
	case 32:
		pet.m_locomote.m_0019 = true;
		pet.m_locomote.m_toMiddle = true;
		pet.LocomoteToSprite1(g_Case);
		break;
	case 36:
		pet.DropSprite2((UAction)0x4e, 0);
		break;
	case 40: {
		pet.ResetLocomoteVariables0();
		XTPoint<int> corner;
		pet.TargetACornerToAvoidSprite(g_Case, &corner);
		pet.LocomoteToPoint2(corner.x, corner.y);
		break;
	}
	case 41:
		if (!pet.AmIOverlappingWithSprite1(g_Case)) {
			const XTRect<int, long> &screen = g_ShlGlobals->m_screen;
			if (screen.Contains(pet.GetSpriteLocation1(&pet))) {
				pet.SetDepth(0, 0);
				pet.ResetStack((ResetType)0, 5);
				pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)68);
				return;
			}
		}
		break;
	case 42:
		if (pet.AmIOverlappingWithSprite1(g_Case)) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)40);
			return;
		}
		break;
	case 68:
		if (++token.m_vars.m_tries < token.m_vars.m_50)
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)0);
		else
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)72);
		return;
	case 72:
		pet.HandleRewarded(pet.m_goalManager->GetActiveGoalToken()->m_first, g_EmptySprite, true, false);
		pet.m_goalManager->PlanSuccess();
		return;
	}
	if (index != token.m_index)
		return;
	if (token.m_step % 4 == 1) {
		AlpoSprite *holder = pet.GetSpriteHoldingSprite1(token.m_first);
		if (token.m_step >= 4 && token.m_step < 68 && ((holder && holder != &pet) || pet.IsSpriteInStrongContainer1(token.m_first))) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)68);
			return;
		}
	}
	if (token.m_step % 4 == 2) {
		token.m_state = 5;
		pet.m_goalManager->UpdatePlan(token);
	} else if (token.m_step % 4 == 3)
		pet.m_goalManager->PlanFailure();
}

PlanNaughtyMakeAMess::PlanNaughtyMakeAMess() : Plan((PetPlanName)-1, PetPlanNameStrings[59], 59)
{
}

PlanNaughtyMakeAMess::PlanNaughtyMakeAMess(const PlanNaughtyMakeAMess &other) : Plan(other)
{
}

void PlanNaughtyMakeAMess::Execute(CharacterSprite &sprite, PlanToken &token)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	int index = token.m_index;
	if (!token.m_state) {
		token.m_state = 1;
		if (g_ShlGlobals && g_ShlGlobals->m_2b) {
			pet.m_goalManager->PlanFailure();
			return;
		}
		int inCase = pet.GetAllToys(false, g_Case, pet.m_internals.m_0adc, true, false);
		int all = pet.GetAllToys(false, 0, pet.m_internals.m_0adc, false, false);
		token.m_28 = (inCase < 5 && all - inCase > 10) || !g_ShlGlobals->m_shellMode ? 1 : 0;
		if (token.m_28 == 1) {
			token.m_vars.m_50 = all;
			token.m_vars.m_tries = 0;
		}
	}
	switch (token.m_step) {
	case 0:
		if (!pet.IsShelfHere0()) {
			pet.m_goalManager->PlanFailure();
			return;
		}
		if (token.m_28 == 1) {
			token.m_first = pet.m_internals.m_0adc[token.m_vars.m_tries];
			if (!token.m_first) {
				dprintf("\n## WARNING: DESTROYED TOY IN PlanNaughtyMakeAMess\n");
				pet.m_goalManager->PlanFailure();
				return;
			}
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)16);
			return;
		}
		token.m_vars.m_50 = pet.GetAllToys(false, g_Case, pet.m_internals.m_0adc, true, false);
		if (token.m_vars.m_50 <= 0) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)72);
			return;
		}
		token.m_vars.m_tries = 0;
		token.m_first = pet.m_internals.m_0adc[0];
		pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)4);
		return;
	case 4:
		pet.ResetLocomoteVariables0();
		pet.m_locomote.m_reach = pet.m_internals.m_0000 / 2;
		pet.LocomoteToSprite1(token.m_first);
		break;
	case 8:
		token.m_4c = 4;
		pet.ResetDockingVariables0();
		pet.BounceDockToSprite2(token.m_first, -1);
		break;
	case 11:
		pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)4);
		return;
	case 13:
		if (pet.GetDistanceToSprite1(token.m_first) > pet.m_internals.m_0000) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)4);
			return;
		}
		break;
	case 14:
		if (pet.IsSpriteInShelf1(token.m_first)) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)4);
			return;
		}
		break;
	case 16:
		pet.ResetLocomoteVariables0();
		pet.m_locomote.m_0018 = true;
		pet.m_locomote.m_reach = pet.m_internals.m_0000 / 2;
		pet.m_locomote.m_0014 = PercentChance(20);
		pet.LocomoteToSprite1(token.m_first);
		break;
	case 18:
		if (pet.GetSpriteSpeed1(token.m_first) > 0) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)68);
			return;
		}
		break;
	case 20:
		token.m_4c = 16;
		pet.ResetDockingVariables0();
		pet.BounceDockToSprite2(token.m_first, -1);
		break;
	case 12:
	case 24:
		pet.SwatSprite1(token.m_first);
		break;
	case 25:
		if (pet.GetDistanceToSprite1(token.m_first) > pet.m_internals.m_0000) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)16);
			return;
		}
		break;
	case 23:
	case 27:
		pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)16);
		return;
	case 26:
		pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)68);
		return;
	case 68:
		if (++token.m_vars.m_tries < token.m_vars.m_50)
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)0);
		else
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)72);
		return;
	case 72:
		pet.HandleRewarded(pet.m_goalManager->GetActiveGoalToken()->m_first, g_EmptySprite, true, false);
		pet.m_goalManager->PlanSuccess();
		return;
	}
	if (index != token.m_index)
		return;
	if (token.m_step % 4 == 1) {
		AlpoSprite *holder = pet.GetSpriteHoldingSprite1(token.m_first);
		if (token.m_step >= 4 && token.m_step < 68 && ((holder && holder != &pet) || pet.IsSpriteInStrongContainer1(token.m_first))) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)68);
			return;
		}
	}
	if (token.m_step % 4 == 2) {
		token.m_state = 5;
		pet.m_goalManager->UpdatePlan(token);
	} else if (token.m_step % 4 == 3)
		pet.m_goalManager->PlanFailure();
}

PlanNaughtyMetascript::PlanNaughtyMetascript() : Plan((PetPlanName)-1, PetPlanNameStrings[58], 58)
{
}

PlanNaughtyMetascript::PlanNaughtyMetascript(const PlanNaughtyMetascript &other) : Plan(other)
{
}

void PlanNaughtyMetascript::Execute(CharacterSprite &sprite, PlanToken &token)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	int index = token.m_index;
	if (!token.m_state) {
		token.m_state = 1;
		if (token.m_28 == 0x23f) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)4);
			return;
		} else if (token.m_28 == 0x240) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)4);
			return;
		} else if (token.m_28 == 0x241)
			pet.DetachSprites(-1, 666);
		else if (token.m_28 == 0x242)
			pet.DetachSprites(-1, 666);
		else {
			pet.m_goalManager->PlanFailure();
			return;
		}
		int low = -32;
		int high = 32;
		if (token.m_28 == 0x241) {
			low = 30;
			high = 50;
		}
		token.m_vars.m_50 = pet.GetSpriteRotation1(&pet);
		if (token.m_vars.m_50 < low)
			token.m_vars.m_50 = low;
		else if (token.m_vars.m_50 > high)
			token.m_vars.m_50 = high;
		else {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)4);
			return;
		}
	}
	switch (token.m_step) {
	case 0:
		pet.LookAtUser();
		pet.BounceToRotation1(token.m_vars.m_50);
		break;
	case 4:
		pet.PlayUAction4((UAction)token.m_28, false, token.m_first, token.m_second, true);
		break;
	case 8:
		pet.HandleRewarded(pet.m_goalManager->GetActiveGoalToken()->m_first, g_EmptySprite, true, false);
		pet.m_goalManager->PlanSuccess();
		return;
	}
	if (index != token.m_index)
		return;
	if (token.m_step % 4 == 2) {
		token.m_state = 5;
		pet.m_goalManager->UpdatePlan(token);
	} else if (token.m_step % 4 == 3)
		pet.m_goalManager->PlanFailure();
}

AlpoSprite *PetSprite::FindABouncyBallishProp()
{
	AlpoSprite *prop = MyGet1AlpoByAdj(false, 0, 25, eTestEqual, 100, 26, eTestEqual, 100, -1);
	if (prop)
		return prop;
	prop = MyGet1AlpoByAdj(false, 0, 26, eTestEqual, 100, -1);
	if (prop)
		return prop;
	prop = MyGet1AlpoByAdj(false, 0, 0, eTestEqual, 6, -1);
	if (!prop && IsShelfHere0()) {
		prop = MyGet1AlpoByAdj(false, g_Case, 25, eTestEqual, 100, 26, eTestEqual, 100, -1);
		if (!prop || IsSpriteInStrongContainer1(prop)) {
			prop = MyGet1AlpoByAdj(false, g_Case, 0, eTestEqual, 6, -1);
			if (prop && IsSpriteInStrongContainer1(prop))
				return 0;
		}
	}
	return prop;
}

AlpoSprite *PetSprite::FindAFetchProp()
{
	AlpoSprite *favorite = GetFavoriteToy();
	if (favorite && favorite->m_host && dynamic_cast<Area *>((Host *)favorite->m_host))
		return favorite;
	AlpoSprite *prop = MyGet1AlpoByAdj(false, 0, 25, eTestEqual, 100, 26, eTestEqual, 100, -1);
	if (prop)
		return prop;
	prop = MyGet1AlpoByAdj(false, 0, 19, eTestAtLeast, 1, -1);
	if (prop)
		return prop;
	prop = MyGet1AlpoByAdj(false, 0, 0, eTestEqual, 6, -1);
	if (prop)
		return prop;
	if (!favorite && IsShelfHere0()) {
		favorite = MyGet1AlpoByAdj(false, g_Case, 0, eTestEqual, 6, -1);
		if (IsSpriteInStrongContainer1(favorite))
			return 0;
	}
	return favorite;
}

AlpoSprite *PetSprite::FindBouncyBallishPropNearSprite(AlpoSprite *sprite)
{
	XTRect<int, long> rect = GetSpriteDrawRect1(sprite);
	rect.Size(20, 20);
	pfvector<XTSmartPtr<AlpoSprite *>, const char *> toys(0);
	int n = GetAllToys(false, 0, toys, true, false);
	for (int i = 0; i < n; i++) {
		AlpoSprite *toy = toys[i];
		if (toy && toy != sprite && toy->GetAdjValue((EAdj)0) == 6 && !IsSpriteBeingHeldByCursor1(toy)
			&& rect.DoesIsect(GetSpriteDrawRect1(toy)))
			return toy;
	}
	return 0;
}

AlpoSprite *PetSprite::FindAFoodProp()
{
	AlpoSprite *food = MyGet1AlpoByAdj(false, 0, 12, eTestEqual, 100, -1);
	if (!food && IsShelfHere0()) {
		food = MyGet1AlpoByAdj(false, g_Case, 12, eTestEqual, 100, -1);
		if (IsSpriteInStrongContainer1(food) || !food) {
			food = MyGet1AlpoByAdj(false, 0, 12, eTestAtLeast, 50, -1);
			if (food)
				return food;
			food = MyGet1AlpoByAdj(false, g_Case, 12, eTestAtLeast, 50, -1);
			if (IsSpriteInStrongContainer1(food))
				return 0;
		}
	}
	return food;
}

AlpoSprite *PetSprite::GenericFindToyMatch(const Match &match, bool withFavorite)
{
	pfvector<XTSmartPtr<AlpoSprite *>, const char *> toys(0);
	AlpoSprite *toy;
	if (!withFavorite || !(toy = GetFavoriteToy()) || IsSpriteInContainer1(toy) || percentChance(25)) {
		if ((GetAllToys(false, 0, toys, false, false) == 0 || percentChance(50)) && IsShelfHere0() && !IsShelfMinimized0())
			GetAllToys(false, g_Case, toys, false, true);
		RemoveSpritesWeDontKnowAbout(toys);
		int n = RemoveRootedSprites(toys);
		if (n == 0)
			return 0;
		n = match.ScreenList(toys, false);
		if (!n)
			return 0;
		toy = toys[Rand(n)];
	}
	return toy;
}

AlpoSprite *PetSprite::GenericFindDesktopToyMatch(const Match &match, bool withFavorite)
{
	pfvector<XTSmartPtr<AlpoSprite *>, const char *> toys(0);
	AlpoSprite *toy;
	if (!withFavorite || IsSpriteInContainer1(toy = GetFavoriteToy()) || !toy || IsSpriteInContainer1(toy) || percentChance(40)) {
		GetAllToys(false, 0, toys, false, false);
		int n = RemoveRootedSprites(toys);
		if (n == 0)
			return 0;
		n = match.ScreenList(toys, false);
		if (!n)
			return 0;
		toy = toys[(rand() >> 2) % n];
		if (IsSpriteInContainer1(toy)) {
			toy = toys[(rand() >> 2) % n];
			if (IsSpriteInContainer1(toy))
				toy = 0;
		}
	}
	return toy;
}

AlpoSprite *PetSprite::FindBuryToy()
{
	if (percentChance(50)) {
		AdjMatch match(eMatchAll);
		match.Append((EAdj)8, eTestAtMost, 99);
		return GenericFindToyMatch(match, false);
	}
	AdjMatch firstMatch(eMatchAll);
	firstMatch.Append((EAdj)2, eTestEqual, 29);
	AlpoSprite *first = GenericFindToyMatch(firstMatch, false);
	AdjMatch secondMatch(eMatchAll);
	secondMatch.Append((EAdj)2, eTestEqual, 4);
	AlpoSprite *second = GenericFindToyMatch(secondMatch, false);
	if ((first || second) && percentChance(75)) {
		if (first && second)
			return percentChance(50) ? first : second;
		return first ? first : second;
	}
	AdjMatch match(eMatchAll);
	match.Append((EAdj)8, eTestAtMost, 99);
	match.Append((EAdj)15, eTestAtMost, 0);
	match.Append((EAdj)16, eTestAtMost, 0);
	match.Append((EAdj)18, eTestAtMost, 0);
	match.Append((EAdj)30, eTestAtMost, 0);
	return GenericFindToyMatch(match, false);
}

AlpoSprite *PetSprite::FindChewToy()
{
	AdjMatch match(eMatchAll);
	if (percentChance(50)) {
		match.Append((EAdj)0, eTestEqual, 6);
		match.Append((EAdj)8, eTestAtMost, 99);
	} else {
		match.Append((EAdj)19, eTestAtLeast, 1);
		match.Append((EAdj)8, eTestAtMost, 99);
	}
	return GenericFindToyMatch(match, true);
}

AlpoSprite *PetSprite::FindPlayToy()
{
	AdjMatch match(eMatchAll);
	if (percentChance(50))
		match.Append((EAdj)0, eTestEqual, 6);
	else {
		match.Append((EAdj)15, eTestAtMost, 0);
		match.Append((EAdj)16, eTestAtMost, 0);
		match.Append((EAdj)18, eTestAtMost, 0);
		match.Append((EAdj)30, eTestAtMost, 0);
	}
	return GenericFindToyMatch(match, true);
}

AlpoSprite *PetSprite::FindSweetKindToy()
{
	AdjMatch firstMatch(eMatchAll);
	firstMatch.Append((EAdj)2, eTestEqual, 18);
	AlpoSprite *first = GenericFindToyMatch(firstMatch, true);
	AdjMatch secondMatch(eMatchAll);
	secondMatch.Append((EAdj)2, eTestEqual, 7);
	AlpoSprite *second = GenericFindToyMatch(secondMatch, true);
	if (first && second)
		return percentChance(50) ? first : second;
	if (first || second)
		return first ? first : second;
	return FindChildToy();
}

AlpoSprite *PetSprite::FindGroomVanityToy()
{
	AdjMatch firstMatch(eMatchAll);
	firstMatch.Append((EAdj)31, eTestAtLeast, 1);
	AlpoSprite *first = GenericFindToyMatch(firstMatch, false);
	AdjMatch secondMatch(eMatchAll);
	secondMatch.Append((EAdj)29, eTestAtLeast, 1);
	AlpoSprite *second = GenericFindToyMatch(secondMatch, false);
	if (first && second)
		return percentChance(50) ? first : second;
	return first ? first : second;
}

AlpoSprite *PetSprite::FindChildToy()
{
	AdjMatch childMatch(eMatchAll);
	childMatch.Append((EAdj)12, eTestAtLeast, 1);
	AlpoSprite *toy = GenericFindToyMatch(childMatch, false);
	if (toy && percentChance(50))
		return toy;
	AdjMatch match(eMatchAll);
	match.Append((EAdj)8, eTestAtMost, 99);
	match.Append((EAdj)15, eTestAtMost, 0);
	match.Append((EAdj)16, eTestAtMost, 0);
	match.Append((EAdj)18, eTestAtMost, 0);
	match.Append((EAdj)30, eTestAtMost, 0);
	return GenericFindToyMatch(match, true);
}

AlpoSprite *PetSprite::FindSmallDesktopToy()
{
	AdjMatch firstMatch(eMatchAll);
	firstMatch.Append((EAdj)8, eTestAtMost, 40);
	AlpoSprite *toy = GenericFindDesktopToyMatch(firstMatch, false);
	if (toy)
		return toy;
	AdjMatch match(eMatchAll);
	match.Append((EAdj)8, eTestAtMost, 80);
	return GenericFindDesktopToyMatch(match, false);
}

AlpoSprite *PetSprite::FindRomanticToy()
{
	AdjMatch firstMatch(eMatchAll);
	firstMatch.Append((EAdj)28, eTestAtLeast, 50);
	firstMatch.Append((EAdj)8, eTestAtMost, 99);
	AlpoSprite *toy = GenericFindToyMatch(firstMatch, false);
	if (toy && percentChance(50))
		return toy;
	AdjMatch match(eMatchAll);
	match.Append((EAdj)17, eTestAtLeast, 1);
	match.Append((EAdj)8, eTestAtMost, 99);
	return GenericFindToyMatch(match, false);
}

AlpoSprite *PetSprite::FindFetchToy()
{
	if (percentChance(25)) {
		AdjMatch match(eMatchAll);
		match.Append((EAdj)8, eTestAtMost, 99);
		return GenericFindToyMatch(match, false);
	}
	AdjMatch firstMatch(eMatchAll);
	firstMatch.Append((EAdj)2, eTestEqual, 29);
	AlpoSprite *first = GenericFindToyMatch(firstMatch, false);
	AdjMatch secondMatch(eMatchAll);
	secondMatch.Append((EAdj)2, eTestEqual, 1);
	AlpoSprite *second = GenericFindToyMatch(secondMatch, false);
	AdjMatch thirdMatch(eMatchAll);
	thirdMatch.Append((EAdj)2, eTestEqual, 34);
	AlpoSprite *third = GenericFindToyMatch(thirdMatch, false);
	if ((first || second || third) && percentChance(75)) {
		if (first && percentChance(30))
			return first;
		if (second && percentChance(30))
			return second;
		if (third && percentChance(30))
			return third;
		if (first)
			return first;
		return second ? second : third;
	}
	AdjMatch match(eMatchAll);
	match.Append((EAdj)8, eTestAtMost, 99);
	match.Append((EAdj)15, eTestAtMost, 0);
	match.Append((EAdj)16, eTestAtMost, 0);
	match.Append((EAdj)18, eTestAtMost, 0);
	match.Append((EAdj)30, eTestAtMost, 0);
	return GenericFindToyMatch(match, false);
}

AlpoSprite *PetSprite::FindRideableToy()
{
	AdjMatch match(eMatchAll);
	match.Append((EAdj)35, eTestAtLeast, PickFrom2(50, 90));
	return GenericFindToyMatch(match, false);
}

AlpoSprite *PetSprite::FindSharpenableToy()
{
	AdjMatch match(eMatchAll);
	match.Append((EAdj)35, eTestAtLeast, PickFrom2(50, 90));
	AlpoSprite *toy = GenericFindToyMatch(match, false);
	return toy ? toy : IsShelfHere0() ? (AlpoSprite *)(Sprite_Case *)g_Case : 0;
}

AlpoSprite *PetSprite::FindSniffableToy()
{
	AdjMatch match(eMatchAll);
	match.Append((EAdj)8, eTestEqual, 100);
	AlpoSprite *first = GenericFindToyMatch(match, false);
	AlpoSprite *second = 0;
	if (IsShelfHere0())
		second = g_Case;
	if (first && second)
		return percentChance(75) ? first : second;
	return first ? first : second;
}

AlpoSprite *PetSprite::FindAttackableToy()
{
	AdjMatch firstMatch(eMatchAll);
	firstMatch.Append((EAdj)36, eTestAtLeast, 1);
	firstMatch.Append((EAdj)8, eTestAtMost, 99);
	AlpoSprite *first = GenericFindToyMatch(firstMatch, false);
	AdjMatch secondMatch(eMatchAll);
	secondMatch.Append((EAdj)2, eTestEqual, 11);
	AlpoSprite *second = GenericFindToyMatch(secondMatch, false);
	AdjMatch thirdMatch(eMatchAll);
	thirdMatch.Append((EAdj)24, eTestAtLeast, 50);
	thirdMatch.Append((EAdj)8, eTestAtMost, 99);
	AlpoSprite *third = GenericFindToyMatch(thirdMatch, false);
	if (!third || percentChance(50)) {
		if (first && second)
			return percentChance(50) ? first : second;
		if (first || second)
			return first ? first : second;
	}
	return third && percentChance(75) ? third : FindPlayToy();
}

AlpoSprite *PetSprite::FindTossToy()
{
	AdjMatch firstMatch(eMatchAll);
	firstMatch.Append((EAdj)8, eTestAtMost, 40);
	AlpoSprite *toy = GenericFindToyMatch(firstMatch, false);
	if (toy)
		return toy;
	AdjMatch match(eMatchAll);
	match.Append((EAdj)8, eTestAtMost, 80);
	return GenericFindToyMatch(match, false);
}

AlpoSprite *PetSprite::FindTugToy()
{
	AdjMatch firstMatch(eMatchAll);
	firstMatch.Append((EAdj)2, eTestEqual, 35);
	AlpoSprite *toy = GenericFindToyMatch(firstMatch, false);
	if (toy)
		return toy;
	AdjMatch match(eMatchAll);
	match.Append((EAdj)2, eTestEqual, 29);
	return GenericFindToyMatch(match, false);
}

AlpoSprite *PetSprite::FindFetchPartner()
{
	XTSmartPtr<CharacterSprite *> partner;
	if (GetOtherSuitablePet(partner, (EChrz)-1)) {
		if (GetTraitValue2(partner, (BehaviorTrait)16) < 100)
			partner = 0;
		else {
			RelationshipType relationship;
			GetSpriteRelationship(partner, relationship, false);
			if (!relationship.m_8 || !IFeelOKAbout(partner))
				partner = 0;
		}
	}
	AlpoSprite *cursor = g_CursorSprite;
	if (!IFeelOKAbout(cursor))
		cursor = 0;
	if (cursor && partner)
		return percentChance(75) ? cursor : (AlpoSprite *)(CharacterSprite *)partner;
	return cursor ? cursor : (AlpoSprite *)(CharacterSprite *)partner;
}

AlpoSprite *PetSprite::FindTugPartner()
{
	return 0;
}

void PetSprite::DebugFindToy()
{
}
