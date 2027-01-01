// The plans. The name of the file is guessed.
#include <math.h>
#include "PetzCommon.h"
#include <stdlib.h>
#include "XStruct.h"
#include "Sprites.h"
#include "Affinity.h"
#include "GoalManager.h"
#include "Goal.h"
#include "Plans.h"
#include "BannerSprite.h"
#include "Area.h"
#include "DxSound.h"
#include "DoorMatch.h"
#include "Sprite_Door.h"
#include "Sprite_Case.h"
#include "Oberon.h"
#include "VeterinaryInfo.h"
#include "Personality.h"
#include "ShlGlobals.h"
#include "DlgGlobals.h"
#include "ToySprite.h"
#include "MouseSprite.h"

// GetScreen(): PlanSSBringProp needs it (calls of smart pointers), PlanDig must not have it, the other plans here take both
// guessed: as in StatesBasic.cpp
static inline int GetTargetBall(const PetSprite &pet) { return pet.m_3310; }

// Where Execute is missing it is not written yet.

Sprite_Door *GetDoor();

PlanActNeglected::PlanActNeglected() : Plan((PetPlanName)-1, PetPlanNameStrings[0], 'DEF ')
{
}

PlanActNeglected::PlanActNeglected(const PlanActNeglected &other) : Plan(other)
{
}

void PlanActNeglected::Execute(CharacterSprite &sprite, PlanToken &token)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	int index = token.m_index;
	if (!token.m_state)
		token.m_state = 1;
	switch (token.m_step) {
	case 0: {
		pet.EyesSad();
		int rotation = pet.GetSpriteRotation1(&pet);
		if ((rotation < 0 ? -rotation : rotation) < 96) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)4);
			return;
		}
		pet.PlayUAction4((UAction)(PercentChance(50) ? 0x42 : 0x43), false, token.m_first, token.m_first, true);
		break;
	}
	case 4:
		BannerAble::s_BEvent = g_BannerSprite->m_banners[PickFrom2(16, 17)];
		pet.PlayUAction4((UAction)0x1f5, false, token.m_first, token.m_first, true);
		break;
	case 8:
		pet.HandleRewarded(pet.m_goalManager->GetActiveGoalToken()->m_first, g_EmptySprite, true, false);
		pet.m_goalManager->PlanSuccess();
		return;
	}
	if (token.m_step % 4 == 1 && pet.GetPetBiorhythm2(&pet, (PetBiorhythm)7) < pet.m_petzInfo->m_001c) {
		pet.ResetStack((ResetType)0, 5);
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

PlanAdoptionKitFaceoff::PlanAdoptionKitFaceoff() : Plan((PetPlanName)-1, PetPlanNameStrings[1], 'DEF ')
{
}

PlanAdoptionKitFaceoff::PlanAdoptionKitFaceoff(const PlanAdoptionKitFaceoff &other) : Plan(other)
{
}

void PlanAdoptionKitFaceoff::Execute(CharacterSprite &sprite, PlanToken &token)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	int index = token.m_index;
	if (!token.m_state) {
		token.m_state = 1;
		token.m_vars.m_tries = 0;
	}
	switch (token.m_step) {
	case 0: {
		pet.ResetLocomoteVariables0();
		XTPoint<int> point = pet.GetSpriteLocation1(token.m_second);
		point.x += 200;
		point.y += 100;
		pet.m_locomote.m_mostTurn = 128;
		pet.m_locomote.m_7c = token.m_second;
		pet.LocomoteToPoint2(point.x, point.y);
		if (index != token.m_index)
			return;
		pet.LookAtSprite1(token.m_second);
		break;
	}
	case 4:
		pet.ResetLocomoteVariables0();
		pet.m_locomote.m_mostTurn = 64;
		pet.LocomoteToSprite1(token.m_second);
		break;
	case 8:
		pet.PlayUAction4((UAction)0x261, false, token.m_second, token.m_second, true);
		break;
	case 10:
		if (PercentChance(75)) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)8);
			return;
		}
		break;
	case 12:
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

PlanAffectionToCursor::PlanAffectionToCursor() : Plan((PetPlanName)-1, PetPlanNameStrings[2], 'DEF ')
{
}

PlanAffectionToCursor::PlanAffectionToCursor(const PlanAffectionToCursor &other) : Plan(other)
{
}

void PlanAffectionToCursor::Execute(CharacterSprite &sprite, PlanToken &token)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	int index = token.m_index;
	if (!token.m_state) {
		token.m_state = 1;
		token.m_vars.m_tries = 0;
	}
	switch (token.m_step) {
	case 0:
		token.m_second = g_CursorSprite;
		pet.ResetLocomoteVariables0();
		pet.m_locomote.m_mostTurn = 64;
		pet.LocomoteToSprite1(token.m_second);
		break;
	case 2:
		token.m_vars.m_70 = pet.GetSpriteLocation1(token.m_second);
		break;
	case 4:
		token.m_4c = 0;
		pet.LookForward();
		pet.EyeTrackSprite1(token.m_second);
		pet.ResetDockingVariables0();
		pet.m_3cb8 = pet.MapFromUBall((UBall)10);
		pet.m_3c88 = pet.GetSpriteRotation1(&pet);
		if (pet.m_3c88 < -64)
			pet.m_3c88 = -64;
		if (pet.m_3c88 > 64)
			pet.m_3c88 = 64;
		pet.BounceDockToSprite2(token.m_second, -1);
		break;
	case 5:
		if (token.m_vars.m_70 != pet.GetSpriteLocation1(token.m_second)) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)20);
			return;
		}
		break;
	case 7:
		if (token.m_40 > 10)
			pet.m_goalManager->PlanFailure();
		else
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)4);
		return;
	case 8:
		if (++token.m_vars.m_tries > 2) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)12);
			return;
		}
		pet.LookForward();
		pet.EyeTrackSprite1(token.m_second);
		pet.PlayUAction4((UAction)0x180, false, token.m_second, token.m_second, true);
		break;
	case 9:
		if (token.m_vars.m_70 != pet.GetSpriteLocation1(token.m_second)) {
			pet.ResetStack((ResetType)0, 5);
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)20);
			return;
		}
		break;
	case 10:
		if (token.m_40 < 10 || PercentChance(50)) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)8);
			return;
		}
		break;
	case 12:
		if (!g_ShlGlobals->m_30) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)16);
			return;
		}
		pet.PlayUAction4((UAction)0x1df, false, token.m_second, token.m_second, true);
		break;
	case 16:
		pet.HandleRewarded(pet.m_goalManager->GetActiveGoalToken()->m_first, g_EmptySprite, true, false);
		pet.m_goalManager->PlanSuccess();
		return;
	case 20:
		if (!g_ShlGlobals->m_30) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)16);
			return;
		}
		pet.PlayUAction4((UAction)0x181, false, token.m_second, token.m_second, true);
		break;
	case 22:
		pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)16);
		return;
	}
	if (index != token.m_index)
		return;
	if (token.m_step % 4 == 1 && token.m_3c > 30) {
		pet.m_goalManager->PlanFailure();
		return;
	}
	if (token.m_step % 4 == 2) {
		token.m_state = 5;
		pet.m_goalManager->UpdatePlan(token);
	} else if (token.m_step % 4 == 3)
		pet.m_goalManager->PlanFailure();
}

PlanAmbushPet::PlanAmbushPet() : Plan((PetPlanName)-1, PetPlanNameStrings[3], 'DEF ')
{
}

PlanAmbushPet::PlanAmbushPet(const PlanAmbushPet &other) : Plan(other)
{
}

void PlanAmbushPet::Execute(CharacterSprite &sprite, PlanToken &token)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	int index = token.m_index;
	if (!token.m_state) {
		token.m_state = 1;
		RelationshipType relationship;
		pet.GetSpriteRelationship(token.m_second, relationship, false);
		int kind = relationship.m_8;
		token.m_vars.m_6c = kind == 0;
		pet.ResetStack((ResetType)0, 5);
		if (token.m_28 == 0) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)40);
			return;
		}
	}
	switch (token.m_step) {
	case 0:
		token.m_vars.m_tries = 0;
		pet.ResetLocomoteVariables0();
		pet.m_locomote.m_0014 = token.m_3c == 0 && PercentChance(50);
		pet.m_locomote.m_mostTurn = 64;
		pet.m_locomote.m_0015 = false;
		pet.LocomoteToSprite1(token.m_second);
		if (token.m_vars.m_6c)
			pet.PushUAction((UAction)0x61);
		break;
	case 4:
		token.m_vars.m_tries = 0;
		pet.ResetLocomoteVariables0();
		pet.m_locomote.m_mostTurn = 32;
		pet.m_locomote.m_0015 = false;
		pet.LocomoteToSprite1(token.m_second);
		if (token.m_vars.m_6c)
			pet.PushUAction((UAction)0x61);
		break;
	case 8:
		if (pet.GetNeutral() != pet.MapFromUNeutral((UNeutral)5)) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)28);
			return;
		}
		pet.ResetDockingVariables0();
		pet.m_3c80 = pet.MapFromUBall((UBall)20);
		pet.m_3c84 = token.m_second->MapFromUBall((UBall)16);
		pet.m_3c88 = -999;
		pet.LookForward();
		pet.BounceContactDockToSprite2(token.m_second, (UAction)0xe0);
		break;
	case 10:
		token.m_2c = PercentChance(80) || (!pet.GetAdjValue((EAdj)1) && token.m_second && !token.m_second->GetAdjValue((EAdj)1)) ? 1 : 0;
		if (token.m_2c == 1)
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)32);
		else {
			((PetSprite *)(AlpoSprite *)token.m_second)->PushEvent((EventName)0x27, g_EmptySprite, &pet);
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)12);
		}
		return;
	case 12:
		pet.PlayUAction4((UAction)0xe1, false, token.m_first, token.m_second, true);
		break;
	case 11:
		pet.m_goalManager->PlanFailure();
		return;
	case 28:
		pet.PlayUAction4((UAction)0x29, false, token.m_first, token.m_second, true);
		break;
	case 30:
		pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)8);
		return;
	case 14:
		pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)32);
		return;
	case 40:
		pet.ResetStack((ResetType)2, 5);
		pet.SupressNextAutoTransition();
		pet.LookAtSprite1(token.m_second);
		pet.PlayUAction4((UAction)0xe3, false, token.m_first, token.m_second, true);
		break;
	case 32:
	case 44:
		pet.HandleRewarded(pet.m_goalManager->GetActiveGoalToken()->m_first, g_EmptySprite, true, false);
		pet.m_goalManager->PlanSuccess();
		return;
	}
	if (index != token.m_index)
		return;
	if (token.m_step % 4 == 1 && (pet.IsSpriteInContainer1(token.m_second) || pet.IsSpriteBeingHeldByCursor1(token.m_second) || ((PetSprite *)(AlpoSprite *)token.m_second)->m_internals.m_isBehindPetDoor)) {
		pet.m_goalManager->PlanFailure();
		return;
	}
	if (token.m_step % 4 == 2) {
		token.m_state = 5;
		pet.m_goalManager->UpdatePlan(token);
	} else if (token.m_step % 4 == 3)
		pet.m_goalManager->PlanFailure();
}

PlanBattEyes::PlanBattEyes() : Plan((PetPlanName)-1, PetPlanNameStrings[4], 'DEF ')
{
}

PlanBattEyes::PlanBattEyes(const PlanBattEyes &other) : Plan(other)
{
}

void PlanBattEyes::Execute(CharacterSprite &sprite, PlanToken &token)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	int index = token.m_index;
	if (!token.m_state) {
		token.m_state = 1;
		if (token.m_28 == 1) {
			if (token.m_2c == 1) {
				GoalManager *manager = ((PetSprite *)(AlpoSprite *)token.m_second)->m_goalManager;
				GoalToken *active = pet.m_goalManager->GetActiveGoalToken();
				manager->AddGoal(GoalToken(active->m_index, active->m_38, g_EmptySprite, &pet, 1, 0, 0));
				token.m_step = 0;
			} else
				token.m_step = 24;
		} else
			token.m_step = 0;
	}
	switch (token.m_step) {
	case 0:
		pet.ResetLocomoteVariables0();
		pet.m_locomote.m_mostTurn = 32;
		pet.m_locomote.m_0015 = false;
		pet.m_locomote.m_0014 = false;
		pet.m_locomote.m_reach = pet.m_internals.m_0000 * 2;
		pet.m_locomote.m_sound = (PetSoundType)5;
		pet.LocomoteToSprite1(token.m_second);
		break;
	case 4:
		pet.GimmeSpace0();
		break;
	case 6:
		if (token.m_28 == 1 && token.m_2c == 1)
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)20);
		else
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)8);
		return;
	case 8:
		pet.LookAtSprite1(token.m_second);
		pet.PlayUAction4((UAction)0x1d7, false, token.m_first, token.m_second, true);
		break;
	case 12:
		pet.LookAtSprite1(token.m_second);
		pet.PlayUAction4((UAction)0x1d7, false, token.m_first, token.m_second, true);
		break;
	case 16:
		if (token.m_28 == 1 && token.m_2c == 1)
			token.m_second->ResetStack((ResetType)0, 5);
		pet.HandleRewarded(pet.m_goalManager->GetActiveGoalToken()->m_first, g_EmptySprite, true, false);
		pet.m_goalManager->PlanSuccess();
		return;
	case 20:
		token.m_4c = 0;
		pet.WaitAndWatchSprite3(token.m_second, (UAction)27, true);
		break;
	case 21:
		if (((PetSprite *)(AlpoSprite *)token.m_second)->m_goalManager->GetActiveGoalToken()->m_plan.m_index == token.m_index) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)8);
			return;
		}
		if (token.m_40 > 8) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)16);
			return;
		}
		break;
	case 24:
		token.m_4c = 24;
		pet.WaitAndWatchSprite3(token.m_second, (UAction)27, true);
		break;
	case 25: {
		GoalToken *active = ((PetSprite *)(AlpoSprite *)token.m_second)->m_goalManager->GetActiveGoalToken();
		if (active->m_plan.m_index == token.m_index && active->m_plan.m_step >= 8) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)8);
			return;
		}
		if (token.m_40 > 10) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)16);
			return;
		}
		break;
	}
	case 26:
		pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)24);
		return;
	}
	if (index != token.m_index)
		return;
	if (token.m_step % 4 == 1 && token.m_28 == 1 && ((PetSprite *)(AlpoSprite *)token.m_second)->m_goalManager->GetActiveGoalToken()->m_plan.m_index != token.m_index) {
		token.m_second->ResetStack((ResetType)0, 5);
		pet.m_goalManager->PlanFailure();
		return;
	}
	if (token.IsStepDone()) {
		token.m_state = 5;
		pet.m_goalManager->UpdatePlan(token);
	} else if (token.IsStepFailed())
		pet.m_goalManager->PlanFailure();
}

PlanBeOnLedge::PlanBeOnLedge() : Plan((PetPlanName)-1, PetPlanNameStrings[5], 'DEF ')
{
}

PlanBeOnLedge::PlanBeOnLedge(const PlanBeOnLedge &other) : Plan(other)
{
}

void PlanBeOnLedge::Execute(CharacterSprite &sprite, PlanToken &token)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	int index = token.m_index;
	if (!token.m_state) {
		token.m_state = 1;
		token.m_vars.m_6e = false;
		if (token.m_28 == 1) {
			token.m_vars.m_c0 = pet.m_activities.m_onLedge;
			token.m_vars.m_6e = true;
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)8);
			return;
		}
	}
	switch (token.m_step) {
	case 0: {
		bool sink = pet.m_goalManager->GetActiveGoalToken()->m_index == 0x56;
		if (token.m_first == g_EmptySprite) {
			bool gravity = pet.m_goalManager->GetActiveGoalToken()->m_index == 0x21;
			pfvector<XTSmartPtr<Ledge *>, const char *> ledges;
			g_Oberon.m_0004->GetLedgeList(ledges, !gravity && !sink && !pet.AmIDoglike(), false);
			int count = ledges.GetSize();
			if (!count) {
				pet.m_goalManager->PlanFailure();
				return;
			}
			if (sink) {
				if (--count < 1) {
					pet.m_goalManager->PlanFailure();
					return;
				}
				token.m_vars.m_c0 = ledges[1];
			} else
				token.m_vars.m_c0 = ledges[Random() % ledges.GetSize()];
		} else {
			if (!token.m_first->m_ledge->m_petsAllowed) {
				pet.m_goalManager->PlanFailure();
				return;
			}
			token.m_vars.m_c0 = XTSmartPtr<Ledge *>(token.m_first->m_ledge);
			if (!token.m_vars.m_c0) {
				pet.m_goalManager->PlanFailure();
				return;
			}
		}
		XTPoint<int> point;
		int a, b;
		pet.ResetLocomoteVariables0();
		token.m_vars.m_edge = pet.TryToTargetAnEdge6((EdgeName)8, true, &point, &a, &b, token.m_vars.m_c0);
		if (!token.m_vars.m_edge) {
			pet.m_goalManager->PlanFailure();
			return;
		}
		pet.m_locomote.m_lowest = a;
		pet.m_locomote.m_highest = b;
		if (!sink)
			pet.m_locomote.m_0014 = PercentChance(50);
		else
			pet.m_locomote.m_0018 = true;
		pet.m_4ae4->SetDrawPoint(MakePoint((token.m_vars.m_c0->m_bounds.right - token.m_vars.m_c0->m_bounds.left) / 2, token.m_vars.m_c0->m_bounds.top + 40));
		pet.m_locomote.m_7c = (AlpoSprite *)pet.m_4ae4;
		pet.LocomoteToPoint2(point.x, point.y);
		break;
	}
	case 1:
		if (token.m_first != g_EmptySprite && token.m_first->m_ledge && !(token.m_vars.m_c0->GetRect() == token.m_first->m_ledge->GetRect())) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)0);
			return;
		}
		break;
	case 4:
		if (token.m_first != g_EmptySprite) {
			pet.SetDepth(token.m_first, 3);
			pet.JumpToSpriteLedge2(token.m_first, token.m_vars.m_edge);
		} else {
			pet.JumpToLedge2(token.m_vars.m_c0, token.m_vars.m_edge);
		}
		token.m_vars.m_6e = true;
		break;
	case 5:
		if (token.m_first != g_EmptySprite && token.m_first->m_ledge && !(token.m_vars.m_c0->GetRect() == token.m_first->m_ledge->GetRect())) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)0);
			return;
		}
		break;
	case 6:
		if (!token.m_2c) {
			pet.HandleRewarded(pet.m_goalManager->GetActiveGoalToken()->m_first, g_EmptySprite, true, false);
			pet.m_goalManager->PlanSuccess();
			return;
		}
		break;
	case 8:
		if (!token.m_vars.m_6e) {
			pet.m_goalManager->PlanFailure();
			return;
		}
		token.m_vars.m_6e = false;
		if (token.m_first != g_EmptySprite)
			pet.SitOnSpriteLedge1(token.m_first);
		else
			pet.BeOnLedge1(token.m_vars.m_c0);
		break;
	case 12:
		pet.HandleRewarded(pet.m_goalManager->GetActiveGoalToken()->m_first, g_EmptySprite, true, false);
		pet.m_goalManager->PlanSuccess();
		return;
	}
	if (index != token.m_index)
		return;
	if (token.m_step % 4 == 1 && token.m_first != g_Case && pet.IsSpriteInContainer1(token.m_first)) {
		pet.m_goalManager->PlanFailure();
		return;
	}
	if (token.m_step % 4 == 2) {
		token.m_state = 5;
		pet.m_goalManager->UpdatePlan(token);
	} else if (token.m_step % 4 == 3)
		pet.m_goalManager->PlanFailure();
}

PlanBringSpriteToSprite::PlanBringSpriteToSprite() : Plan((PetPlanName)-1, PetPlanNameStrings[6], 'DEF ')
{
}

PlanBringSpriteToSprite::PlanBringSpriteToSprite(const PlanBringSpriteToSprite &other) : Plan(other)
{
}

void PlanBringSpriteToSprite::Execute(CharacterSprite &sprite, PlanToken &token)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	int index = token.m_index;
	if (!token.m_state) {
		token.m_state = 1;
		int ball = GetTargetBall(pet);
		if (ball == pet.MapFromUBall((UBall)3)) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)4);
			return;
		}
	}
	switch (token.m_step) {
	case 0:
		pet.ResetPickUpVariables0();
		pet.PickUpSprite4(token.m_first, (UAction)0x5a, 0, false);
		break;
	case 4:
		pet.ResetLocomoteVariables0();
		pet.m_locomote.m_reach = pet.m_internals.m_0000 / 2;
		pet.m_locomote.m_mostTurn = 32;
		pet.LocomoteToSprite1(token.m_second);
		break;
	case 8:
		token.m_4c = 4;
		if (!pet.AmIAttachedToSprite1(token.m_first)) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)12);
			return;
		}
		pet.DropSprite2((UAction)0x4e, 0);
		break;
	case 12:
		pet.WaitAndWatchSprite3(token.m_second, (UAction)1, false);
		break;
	case 14:
		if (PercentChance(75) && token.m_28 == 0) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)12);
			return;
		}
		break;
	case 16:
		pet.HandleRewarded(pet.m_goalManager->GetActiveGoalToken()->m_first, g_EmptySprite, true, false);
		pet.m_goalManager->PlanSuccess();
		return;
	}
	if (index != token.m_index)
		return;
	if (token.m_step % 4 == 1 && token.m_step < 8 && !pet.AmIAttachedToSprite1(token.m_first)) {
		pet.m_goalManager->PlanFailure();
		return;
	}
	if (token.m_step % 4 == 2) {
		token.m_state = 5;
		pet.m_goalManager->UpdatePlan(token);
	} else if (token.m_step % 4 == 3)
		pet.m_goalManager->PlanFailure();
}

PlanBringToyInShame::PlanBringToyInShame() : Plan((PetPlanName)-1, PetPlanNameStrings[7], 'DEF ')
{
}

PlanBringToyInShame::PlanBringToyInShame(const PlanBringToyInShame &other) : Plan(other)
{
}

void PlanBringToyInShame::Execute(CharacterSprite &sprite, PlanToken &token)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	int index = token.m_index;
	if (!token.m_state)
		token.m_state = 1;
	switch (token.m_step) {
	case 0:
		pet.ResetLocomoteVariables0();
		pet.m_locomote.m_reach = pet.m_internals.m_0000;
		pet.m_locomote.m_0014 = true;
		pet.m_locomote.m_sound = (PetSoundType)0x16;
		pet.m_locomote.m_layer = (UAction)0x70;
		pet.LocomoteToSprite1(g_CursorSprite);
		pet.EyesSad();
		break;
	case 4:
		token.m_4c = 8;
		pet.DropSprite2((UAction)0x4e, 0);
		break;
	case 8:
		pet.PlayUAction4((UAction)0x1f4, false, token.m_first, token.m_first, true);
		break;
	case 12:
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

PlanBounceOffShelf::PlanBounceOffShelf() : Plan((PetPlanName)-1, PetPlanNameStrings[8], 'DEF ')
{
}

PlanBounceOffShelf::PlanBounceOffShelf(const PlanBounceOffShelf &other) : Plan(other)
{
}

void PlanBounceOffShelf::Execute(CharacterSprite &sprite, PlanToken &token)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	if (!token.m_state) {
		token.m_state = 1;
		token.m_vars.m_6c = pet.GetOverallEmotionValue(6) > 50;
		pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)56);
		return;
	}
	switch (token.m_step) {
	case 56:
		if (!pet.IsShelfHere0()) {
			pet.m_goalManager->PlanFailure();
			return;
		}
		pet.ResetLocomoteVariables0();
		pet.m_locomote.m_0015 = false;
		pet.m_locomote.m_topSpeed = -1;
		pet.m_locomote.m_0016 = true;
		pet.m_locomote.m_sound = (PetSoundType)(pet.GetAdjValue((EAdj)1) == 1 ? 0x2e : 0x39);
		pet.LocomoteToSprite1(g_Case);
		pet.EyesClosed();
		break;
	case 57: {
		XTRect<int, long> rect = g_Case->GetDrawRect();
		rect.left += 20;
		rect.top += 20;
		rect.right -= 20;
		rect.bottom -= 20;
		XTPoint<int> ball = pet.GetBallPoint(pet.MapFromUBall((UBall)10));
		if (rect.Contains(ball)) {
			int rotation = pet.GetSpriteRotation1(&pet);
			if ((rotation < 0 ? -rotation : rotation) > 75) {
				pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)60);
				return;
			}
		}
		if (token.m_40 > 5) {
			pet.m_goalManager->PlanFailure();
			return;
		}
		break;
	}
	case 60: {
		XTPoint<int> speed;
		speed.y = 0;
		speed.x = 0;
		ProjectPoint(&speed, pet.GetSpriteRotation1(&pet), 25);
		g_Case->SetVelocity(speed);
		g_Case->PlaySoundIndex(Random() % 7 + 5, false, 100, 0, 0);
		if (pet.m_goalManager->GetActiveGoalToken()->m_index == 0x2f && !pet.IsShelfMinimized0()) {
			pfvector<XTSmartPtr<AlpoSprite *>, const char *> toys;
			int count = pet.GetAllToys(true, 0, toys, true, false);
			bool thrown = false;
			for (int i = 0; i < count && !thrown; i++) {
				if (toys[i] && PercentChance(90) && toys[i]->GetHostSprite() == g_Case && !pet.IsShelfMinimized0()) {
					g_Oberon.MoveAlpoToHere(*toys[i], -1);
					XTPoint<int> flight;
					flight.x = PickFrom2(rand2(-50, -35), rand2(35, 50));
					flight.y = PickFrom2(rand2(-50, -35), rand2(35, 50));
					toys[i]->SetVelocity(flight);
					toys[i]->SetUsed(&pet);
					thrown = true;
				}
			}
		}
		pet.ResetStack((ResetType)2, 5);
		pet.SupressNextAutoTransition();
		int rotation = pet.GetSpriteRotation1(&pet);
		if (rotation > 0 && rotation < 75)
			pet.m_fudgers[0].SetFudgerNow(rand2(90, 100));
		else if (rotation < 0 && rotation > -75)
			pet.m_fudgers[0].SetFudgerNow(rand2(-100, -90));
		pet.PlayUAction4((UAction)0x3e, false, token.m_first, token.m_second, true);
		break;
	}
	case 62:
		if (PercentChance(80)) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)56);
			return;
		}
		break;
	case 64:
		pet.HandleRewarded(pet.m_goalManager->GetActiveGoalToken()->m_first, g_EmptySprite, true, false);
		pet.m_goalManager->PlanSuccess();
		return;
	}
	if (token.m_index != 8)
		return;
	if (token.m_step % 4 == 2) {
		token.m_state = 5;
		pet.m_goalManager->UpdatePlan(token);
	} else if (token.m_step % 4 == 3)
		pet.m_goalManager->PlanFailure();
}

PlanCaptureSprite::PlanCaptureSprite() : Plan((PetPlanName)-1, PetPlanNameStrings[9], 'DEF ')
{
}

PlanCaptureSprite::PlanCaptureSprite(const PlanCaptureSprite &other) : Plan(other)
{
}

void PlanCaptureSprite::Execute(CharacterSprite &sprite, PlanToken &token)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	int index = token.m_index;
	if (!token.m_state) {
		token.m_state = 1;
		pet.AmIAttachedToSprite1(token.m_first);	// the original's: what it answers is not used
		if (token.m_first->GetAdjValue((EAdj)8) == 100) {
			pet.m_goalManager->PlanFailure();
			return;
		}
	}
	switch (token.m_step) {
	case 0:
		if (token.m_first->m_otherLedge) {
			if (pet.GetAdjValue((EAdj)1) != 1 || pet.GetPetBiorhythm2(&pet, (PetBiorhythm)8) < PetzInfo::GetJuvenileAge()) {
				pet.m_goalManager->PlanFailure();
				return;
			}
			token.m_vars.m_c0 = token.m_first->m_otherLedge;
			if (token.m_vars.m_c0->m_28) {
				pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)36);
				return;
			}
		}
		pet.ResetLocomoteVariables0();
		pet.m_locomote.m_0014 = PercentChance(10);
		pet.m_locomote.m_headTrack = (HeadTrackMode)1;
		pet.m_locomote.m_mostTurn = 64;
		pet.m_locomote.m_area = (ScreenArea)2;
		pet.LocomoteToSprite1(token.m_first);
		break;
	case 4:
		token.m_4c = 0;
		pet.ResetDockingVariables0();
		pet.PounceOnSprite1(token.m_first);
		break;
	case 7:
		pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)0);
		return;
	case 8:
		pet.HandleRewarded(pet.m_goalManager->GetActiveGoalToken()->m_first, g_EmptySprite, true, false);
		pet.m_goalManager->PlanSuccess();
		return;
	case 36: {
		XTPoint<int> point = pet.GetSpriteLocation1(token.m_first);
		point.x -= 25;
		point.y = g_Oberon.m_0004->GetHorizonAt(point) + 5;
		pet.m_4ae4->SetDrawPoint(point);
		pet.ResetLocomoteVariables0();
		pet.m_locomote.m_lowest = 100;
		pet.m_locomote.m_highest = -100;
		pet.m_locomote.m_7c = token.m_first;
		pet.LocomoteToSprite1(pet.m_4ae4);
		break;
	}
	case 40:
		token.m_4c = 0;
		pet.ResetDockingVariables0();
		pet.m_3cb8 = pet.MapFromUBall((UBall)6);
		pet.m_3c88 = 128;
		pet.BounceDockToSprite2(pet.m_4ae4, -1);
		break;
	case 43:
		if (token.m_40 > 10)
			pet.m_goalManager->PlanFailure();
		else
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)40);
		return;
	case 44:
		token.m_4c = 0;
		pet.LeanOnLedge2(token.m_vars.m_c0, token.m_first);
		break;
	case 48:
		pet.HandleRewarded(pet.m_goalManager->GetActiveGoalToken()->m_first, g_EmptySprite, true, false);
		pet.m_goalManager->PlanSuccess();
		return;
	}
	if (index != token.m_index)
		return;
	if (token.m_step % 4 == 1) {
		AlpoSprite *holder = pet.GetSpriteHoldingSprite1(token.m_first);
		if (pet.IsSpriteInContainer1(token.m_first) || (holder && holder != &pet)) {
			pet.m_goalManager->PlanFailure();
			return;
		}
	}
	if (token.m_step % 4 == 2) {
		token.m_state = 5;
		pet.m_goalManager->UpdatePlan(token);
	} else if (token.m_step % 4 == 3)
		pet.m_goalManager->PlanFailure();
}

PlanCarryPet::PlanCarryPet() : Plan((PetPlanName)-1, PetPlanNameStrings[10], 'DEF ')
{
}

PlanCarryPet::PlanCarryPet(const PlanCarryPet &other) : Plan(other)
{
}

void PlanCarryPet::Execute(CharacterSprite &sprite, PlanToken &token)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	int index = token.m_index;
	if (!token.m_state) {
		token.m_state = 1;
		pet.m_4b9a = false;
		token.m_vars.m_6c = false;
		if (token.m_28 == 1) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)16);
			return;
		}
	}
	switch (token.m_step) {
	case 0:
		token.m_vars.m_tries = 0;
		pet.ResetLocomoteVariables0();
		pet.m_locomote.m_headTrack = (HeadTrackMode)1;
		pet.m_locomote.m_area = (ScreenArea)2;
		pet.LocomoteToSprite1(token.m_second);
		break;
	case 1: {
		const XTRect<int, long> &screen = g_ShlGlobals->m_screen;
		if (!screen.DoesIsect(pet.GetSpriteDrawRect1(&pet))) {
			token.m_vars.m_6c = pet.IfOffscreenThenAnimateOnscreen();
			if (token.m_vars.m_6c) {
				pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)16);
				return;
			}
		}
		break;
	}
	case 2:
		if (token.m_2c == 1) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)8);
			return;
		}
		break;
	case 4:
		pet.WaitAndWatchSprite3(token.m_second, (UAction)1, true);
		break;
	case 5: {
		int neutral = ((PetSprite *)(AlpoSprite *)token.m_second)->m_neutral;
		int first = ((PetSprite *)(AlpoSprite *)token.m_second)->MapFromUNeutral((UNeutral)1);
		int second = ((PetSprite *)(AlpoSprite *)token.m_second)->MapFromUNeutral((UNeutral)2);
		int third = ((PetSprite *)(AlpoSprite *)token.m_second)->MapFromUNeutral((UNeutral)0x17);
		if (neutral != first && neutral != second && neutral != third && !((PetSprite *)(AlpoSprite *)token.m_second)->GetIsNewborn()) {
			const XTRect<int, long> &screen = g_ShlGlobals->m_screen;
			if (!screen.DoesIsect(pet.GetSpriteDrawRect1(&pet))) {
				token.m_vars.m_6c = pet.IfOffscreenThenAnimateOnscreen();
				if (token.m_vars.m_6c) {
					pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)16);
					return;
				}
			}
		} else {
			pet.ResetStack((ResetType)0, 5);
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)8);
			return;
		}
		break;
	}
	case 6:
		if (token.m_40 > 15)
			pet.m_goalManager->PlanFailure();
		else
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)4);
		return;
	case 8:
		pet.ResetDockingVariables0();
		pet.CarryPetDockToPet1(token.m_second);
		break;
	case 11:
		if (++token.m_vars.m_tries > 3) {
			pet.m_goalManager->PlanFailure();
			return;
		}
		pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)0);
		return;
	case 12:
		token.m_4c = 0;
		pet.ResetPickUpVariables0();
		pet.PickUpSprite4(token.m_second, (UAction)0x4c, 0, false);
		break;
	case 14:
		if (token.m_2c == 1) {
			if (token.m_30 == 1)
				pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)28);
			else
				pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)36);
			return;
		}
		break;
	case 15:
		if (token.m_3c < 20)
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)0);
		else
			pet.m_goalManager->PlanFailure();
		return;
	case 16:
		token.m_4c = 0;
		if (token.m_first != g_EmptySprite && (pet.IsSpriteInContainer1(token.m_first) || pet.GetSpriteHoldingSprite1(token.m_first) != g_EmptySprite))
			token.m_first = g_EmptySprite;
		pet.ResetLocomoteVariables0();
		pet.m_locomote.m_headTrack = (HeadTrackMode)1;
		pet.m_locomote.m_0018 = true;
		if (token.m_first && token.m_first != g_EmptySprite) {
			pet.m_locomote.m_reach = pet.m_internals.m_0000 / 2;
			pet.LocomoteToSprite1(token.m_first);
		} else if (token.m_28 == 1) {
			XTPoint<int> point;
			Sprite_Door *door = GetDoor();
			if (!door) {
				point.x = (g_ShlGlobals->m_screen.right + g_ShlGlobals->m_screen.left) / 2;
				point.y = (g_ShlGlobals->m_screen.bottom + g_ShlGlobals->m_screen.top) / 2;
			} else
				point = door->m_3c70.GetCenter();
			point.x += PickFrom2(rand2(-100, -50), rand2(50, 100));
			point.y += PickFrom2(rand2(-100, -50), rand2(50, 100));
			if (point.x - g_ShlGlobals->m_screen.left <= 300)
				point.x += 300;
			if (g_ShlGlobals->m_screen.right - point.x <= 300)
				point.x -= 300;
			if (point.y - g_ShlGlobals->m_screen.top <= 300)
				point.y += 300;
			if (g_ShlGlobals->m_screen.bottom - point.y <= 300)
				point.y -= 300;
			pet.m_locomote.m_reach = pet.m_internals.m_0000;
			pet.m_locomote.m_gait = 9;
			if (token.m_vars.m_6c)
				pet.m_locomote.m_0014 = true;
			pet.LocomoteToPoint2(point.x, point.y);
		} else {
			const XTRect<int, long> &screen = g_ShlGlobals->m_screen;
			pet.LocomoteToPoint2(rand2(screen.left, screen.right), rand2(g_ShlGlobals->m_screen.top, g_ShlGlobals->m_screen.bottom));
		}
		break;
	case 17:
		if (token.m_first != g_EmptySprite && (pet.IsSpriteInContainer1(token.m_first) || pet.GetSpriteHoldingSprite1(token.m_first) != g_EmptySprite)) {
			token.m_first = g_EmptySprite;
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)16);
			return;
		}
		if (token.m_40 > 8 && token.m_28 == 1) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)20);
			return;
		}
		break;
	case 20:
		token.m_4c = 0;
		pet.DropSprite2((UAction)0x4e, 0);
		break;
	case 24:
		if (token.m_first && token.m_first != g_EmptySprite)
			((PetSprite *)(AlpoSprite *)token.m_second)->PushEvent((EventName)0x15, token.m_first, g_EmptySprite);
		pet.HandleRewarded(pet.m_goalManager->GetActiveGoalToken()->m_first, g_EmptySprite, true, false);
		pet.m_goalManager->PlanSuccess();
		return;
	case 28:
		if (PercentChance(50))
			pet.LookAtUser();
		pet.PlayUAction4((UAction)2, false, token.m_first, token.m_second, true);
		break;
	case 32:
		pet.ResetPickUpVariables0();
		pet.LookForward();
		pet.m_3cc8 = pet.MapFromUBall((UBall)0x14);
		((PetSprite *)(AlpoSprite *)token.m_second)->m_4b99 = true;
		pet.PickUpSprite4(token.m_second, (UAction)0x5c, 0, false);
		break;
	case 36:
		pet.HandleRewarded(pet.m_goalManager->GetActiveGoalToken()->m_first, g_EmptySprite, true, false);
		pet.m_goalManager->PlanSuccess();
		return;
	}
	if (index != token.m_index)
		return;
	if (token.m_step % 4 == 1 && (pet.IsSpriteInContainer1(token.m_second) || pet.IsSpriteBeingHeldByCursor1(token.m_second) || ((PetSprite *)(AlpoSprite *)token.m_second)->m_internals.m_isBehindPetDoor)) {
		pet.m_goalManager->PlanFailure();
		return;
	}
	if (token.m_step % 4 == 2) {
		token.m_state = 5;
		pet.m_goalManager->UpdatePlan(token);
	} else if (token.m_step % 4 == 3)
		pet.m_goalManager->PlanFailure();
}

Sprite_Door *GetDoor()
{
	pfvector<Sprite_Door *, const char *> doors;
	if (GetAlpoList(*g_Oberon.m_0004, doors, DoorMatch(eMatchAll), 2) > 0)
		return doors[Random() % doors.GetSize()];
	return 0;
}

PlanCatFight::PlanCatFight() : Plan((PetPlanName)-1, PetPlanNameStrings[11], 'DEF ')
{
}

PlanCatFight::PlanCatFight(const PlanCatFight &other) : Plan(other)
{
}

void PlanCatFight::Execute(CharacterSprite &sprite, PlanToken &token)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	int index = token.m_index;
	if (!token.m_state) {
		token.m_state = 1;
		pet.m_activities.m_0058 = true;
		if (token.m_28 == 0) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)40);
			return;
		}
	}
	switch (token.m_step) {
	case 0:
		if (pet.GetNeutral() != pet.MapFromUNeutral((UNeutral)0x10)) {
			pet.m_goalManager->PlanFailure();
			return;
		}
		if (!pet.m_activities.m_0058) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)4);
			return;
		}
		token.m_4c = 0;
		((PetSprite *)(AlpoSprite *)token.m_second)->PushEvent((EventName)0x29, g_EmptySprite, &pet);
		pet.CatFight2(token.m_second, true);
		break;
	case 4:
		pet.HandleRewarded(pet.m_goalManager->GetActiveGoalToken()->m_first, g_EmptySprite, true, false);
		pet.m_goalManager->PlanSuccess();
		return;
	case 40:
		if (!pet.m_activities.m_0058) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)44);
			return;
		}
		pet.CatFight2(token.m_second, false);
		break;
	case 44:
		pet.HandleRewarded(pet.m_goalManager->GetActiveGoalToken()->m_first, g_EmptySprite, true, false);
		pet.m_goalManager->PlanSuccess();
		return;
	}
	if (index != token.m_index)
		return;
	if (token.m_step % 4 == 1 && (pet.IsSpriteInContainer1(token.m_second) || pet.IsSpriteBeingHeldByCursor1(token.m_second) || ((PetSprite *)(AlpoSprite *)token.m_second)->m_internals.m_isBehindPetDoor)) {
		pet.m_goalManager->PlanFailure();
		return;
	}
	if (token.m_step % 4 == 2) {
		token.m_state = 5;
		pet.m_goalManager->UpdatePlan(token);
	} else if (token.m_step % 4 == 3)
		pet.m_goalManager->PlanFailure();
}

PlanCatMoment::PlanCatMoment() : Plan((PetPlanName)-1, PetPlanNameStrings[12], 'DEF ')
{
}

PlanCatMoment::PlanCatMoment(const PlanCatMoment &other) : Plan(other)
{
}

void PlanCatMoment::Execute(CharacterSprite &sprite, PlanToken &token)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	int index = token.m_index;
	if (!token.m_state)
		token.m_state = 1;
	switch (token.m_step) {
	case 0:
		pet.CatMoment0();
		break;
	case 4:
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

const char *PlanCatNap::c_planName = "catNap";

PlanCatNap::PlanCatNap() : Plan((PetPlanName)-1, PetPlanNameStrings[13], 'DEF ')
{
}

PlanCatNap::PlanCatNap(const PlanCatNap &other) : Plan(other)
{
}

void PlanCatNap::Execute(CharacterSprite &sprite, PlanToken &token)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	int index = token.m_index;
	if (!token.m_state) {
		token.m_state = 1;
		if (token.m_28 != -1) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)token.m_28);
			return;
		}
	}
	switch (token.m_step) {
	case 0:
		pet.ResetLocomoteVariables0();
		pet.m_locomote.m_0014 = PercentChance(10);
		pet.LocomoteToSprite1(token.m_first);
		break;
	case 1:
		if (token.m_40 >= 8) {
			token.m_first = g_EmptySprite;
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)8);
			return;
		}
		break;
	case 4:
		token.m_4c = 0;
		pet.SetDepth(token.m_first, 3);
		pet.ResetDockingVariables0();
		pet.m_fudgers[43].SetFudgerNow(100);
		pet.m_3cb8 = pet.MapFromUBall((UBall)0x1b);
		pet.m_3c88 = pet.GetSpriteRotation1(&pet);
		pet.BounceDockToSprite2(token.m_first, -1);
		break;
	case 5:
		if (token.m_40 >= 8) {
			token.m_first = g_EmptySprite;
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)8);
			return;
		}
		break;
	case 7:
		pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)0);
		return;
	case 8:
		token.m_4c = 0;
		pet.PlayUAction4((UAction)0x1b9, false, token.m_first, token.m_second, true);
		break;
	case 12:
		token.m_4c = 0;
		pet.PlayUAction4((UAction)0x1c6, false, token.m_first, token.m_second, true);
		break;
	case 9:
	case 13:
		if (token.m_first && pet.GetSpriteHoldingSprite1(token.m_first) && pet.GetWhatThisSpriteIsHolding1(&pet) != token.m_first) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)20);
			return;
		}
		break;
	case 16:
		pet.HandleRewarded(pet.m_goalManager->GetActiveGoalToken()->m_first, g_EmptySprite, true, false);
		pet.m_goalManager->PlanSuccess();
		return;
	case 20:
		pet.SetDepth(0, -1);
		pet.ResetStack((ResetType)2, 5);
		pet.SupressNextAutoTransition();
		pet.PlayUAction4((UAction)0x1fe, false, token.m_first, token.m_second, true);
		break;
	case 22:
		pet.m_goalManager->PlanFailure();
		return;
	case 36:
		pet.PlayUAction4((UAction)token.m_2c, false, token.m_first, token.m_second, true);
		break;
	case 38:
		pet.HandleRewarded(pet.m_goalManager->GetActiveGoalToken()->m_first, g_EmptySprite, true, false);
		pet.m_goalManager->PlanSuccess();
		return;
	}
	if (index != token.m_index)
		return;
	if (token.m_step % 4 == 1) {
		if (token.m_first && !(token.m_first == XTSmartPtr<AlpoSprite *>(g_EmptySprite)) && pet.IsSpriteInContainer1(token.m_first)) {
			pet.m_goalManager->PlanFailure();
			return;
		}
		if (token.m_step < 8 && token.m_3c >= 20) {
			token.m_first = g_EmptySprite;
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)8);
			return;
		}
	}
	if (token.m_step % 4 == 2) {
		token.m_state = 5;
		pet.m_goalManager->UpdatePlan(token);
	} else if (token.m_step % 4 == 3)
		pet.m_goalManager->PlanFailure();
}

PlanChaseFlirt::PlanChaseFlirt() : Plan((PetPlanName)-1, PetPlanNameStrings[14], 'DEF ')
{
}

PlanChaseFlirt::PlanChaseFlirt(const PlanChaseFlirt &other) : Plan(other)
{
}

void PlanChaseFlirt::Execute(CharacterSprite &sprite, PlanToken &token)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	int index = token.m_index;
	if (!token.m_state)
		token.m_state = 1;
	switch (token.m_step) {
	case 0:
		pet.GimmeSpace0();
		break;
	case 4:
		pet.LookAtSprite1(token.m_second);
		pet.PlayUAction4((UAction)0x1d6, false, token.m_first, token.m_second, true);
		break;
	case 8:
		pet.PlayUAction4((UAction)0x1d7, false, token.m_first, token.m_second, true);
		break;
	case 9: {
		GoalToken *active = ((PetSprite *)(AlpoSprite *)token.m_second)->m_goalManager->GetActiveGoalToken();
		if (active->m_index == 0x51 && active->m_plan.m_step >= 16) {
			pet.ResetStack((ResetType)1, 5);
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)12);
			return;
		}
		break;
	}
	case 10:
		pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)8);
		return;
	case 12:
		pet.ResetLocomoteVariables0();
		pet.m_locomote.m_7c = token.m_second;
		pet.m_locomote.m_mostTurn = 32;
		pet.m_locomote.m_0018 = true;
		pet.m_locomote.m_sound = (PetSoundType)PickFrom3(27, 8, 31);
		pet.LocomoteToSprite1(token.m_second);
		pet.PushUAction((UAction)0x5e);
		break;
	case 16:
		pet.LookAtSprite1(token.m_second);
		pet.PlayUAction4((UAction)0x1fa, false, token.m_first, token.m_second, true);
		if (index != token.m_index)
			return;
		break;
	case 17: {
		GoalToken *active = ((PetSprite *)(AlpoSprite *)token.m_second)->m_goalManager->GetActiveGoalToken();
		if (active->m_index == 0x51 && active->m_plan.m_step >= 32) {
			pet.ResetStack((ResetType)1, 5);
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)12);
			return;
		}
		break;
	}
	case 18:
		if (((PetSprite *)(AlpoSprite *)token.m_second)->m_goalManager->GetActiveGoalToken()->m_index != 0x51)
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)20);
		else
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)16);
		return;
	case 20:
		pet.HandleRewarded(pet.m_goalManager->GetActiveGoalToken()->m_first, g_EmptySprite, true, false);
		pet.m_goalManager->PlanSuccess();
		return;
	}
	if (index != token.m_index)
		return;
	if (token.m_step % 4 == 1 && ((PetSprite *)(AlpoSprite *)token.m_second)->m_goalManager->GetActiveGoalToken()->m_plan.m_index != 0x4c) {
		pet.m_goalManager->PlanFailure();
		return;
	}
	if (token.m_step % 4 == 2) {
		token.m_state = 5;
		pet.m_goalManager->UpdatePlan(token);
	} else if (token.m_step % 4 == 3)
		pet.m_goalManager->PlanFailure();
}

PlanChaseSprite::PlanChaseSprite() : Plan((PetPlanName)-1, PetPlanNameStrings[15], 'DEF ')
{
}

PlanChaseSprite::PlanChaseSprite(const PlanChaseSprite &other) : Plan(other)
{
}

void PlanChaseSprite::Execute(CharacterSprite &sprite, PlanToken &token)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	int index = token.m_index;
	if (!token.m_state) {
		token.m_state = 1;
		if (pet.IsThisAPet(token.m_first) && token.m_28 == 1)
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)0);
		else
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)4);
		return;
	}
	switch (token.m_step) {
	case 0:
		((PetSprite *)(AlpoSprite *)token.m_first)->PushEvent((EventName)0x22, g_EmptySprite, &pet);
		pet.LookAtSprite1(token.m_first);
		pet.PlayUAction4((UAction)0x1cf, false, token.m_first, token.m_second, true);
		break;
	case 1:
		if (((PetSprite *)(AlpoSprite *)token.m_first)->m_goalManager->GetActiveGoalToken()->m_index == 0x52) {
			pet.ResetStack((ResetType)1, 5);
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)4);
			return;
		}
		break;
	case 2:
		if (token.m_40 > 5)
			pet.m_goalManager->PlanFailure();
		else
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)0);
		return;
	case 4:
		pet.ResetLocomoteVariables0();
		pet.m_locomote.m_mostTurn = 32;
		pet.m_locomote.m_0016 = true;
		pet.m_locomote.m_0018 = true;
		pet.m_locomote.m_sound = (PetSoundType)25;
		pet.LocomoteToSprite1(token.m_first);
		pet.PushUAction((UAction)0x61);
		break;
	case 8:
		pet.PlayUAction4((UAction)0x1cf, false, token.m_first, token.m_second, true);
		if (index != token.m_index)
			return;
		pet.LookAtSprite1(token.m_first);
		break;
	case 9:
		if (pet.GetDistanceToSprite1(token.m_first) < token.m_28) {
			pet.m_goalManager->PlanFailure();
			return;
		}
		break;
	case 12:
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

PlanChewOnSprite::PlanChewOnSprite() : Plan((PetPlanName)-1, PetPlanNameStrings[16], 'DEF ')
{
}

PlanChewOnSprite::PlanChewOnSprite(const PlanChewOnSprite &other) : Plan(other)
{
}

void PlanChewOnSprite::Execute(CharacterSprite &sprite, PlanToken &token)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	int index = token.m_index;
	if (!token.m_state) {
		token.m_state = 1;
		token.m_vars.m_b4 = 0;
		token.m_vars.m_tries = 0;
	}
	switch (token.m_step) {
	case 0: {
		pet.ResetLocomoteVariables0();
		pet.m_locomote.m_0014 = PercentChance(25);
		const XTRect<int, long> &screen = g_ShlGlobals->m_screen;
		pet.LocomoteToPoint2(rand2(screen.left, screen.right), rand2(g_ShlGlobals->m_screen.top, g_ShlGlobals->m_screen.bottom));
		break;
	}
	case 2: {
		token.m_3c = 0;
		XTPoint<int> point = pet.GetSpriteLocation1(&pet);
		if (point.x <= Width(g_ShlGlobals->m_screen) / 2 + g_ShlGlobals->m_screen.left && point.y <= Height(g_ShlGlobals->m_screen) / 2 + g_ShlGlobals->m_screen.top)
			token.m_vars.m_50 = -32;
		else if (point.x >= Width(g_ShlGlobals->m_screen) / 2 + g_ShlGlobals->m_screen.left && point.y <= Height(g_ShlGlobals->m_screen) / 2 + g_ShlGlobals->m_screen.top)
			token.m_vars.m_50 = 32;
		else if (point.x <= Width(g_ShlGlobals->m_screen) / 2 + g_ShlGlobals->m_screen.left && point.y >= Height(g_ShlGlobals->m_screen) / 2 + g_ShlGlobals->m_screen.top)
			token.m_vars.m_50 = -64;
		else
			token.m_vars.m_50 = 64;
		int angle = token.m_vars.m_50;
		int turn = pet.GetSpriteRotation1(&pet) - angle;
		if ((turn < 0 ? -turn : turn) < 32) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)8);
			return;
		}
		token.m_vars.m_50 = rand2(angle - 32, angle + 32);
		break;
	}
	case 4:
		pet.LookForward();
		pet.BounceToRotation1(token.m_vars.m_50);
		break;
	case 7:
		if (token.m_40 > 10)
			pet.m_goalManager->PlanFailure();
		else
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)4);
		return;
	case 8:
		if (token.m_vars.m_b4 && !PercentChance(10)) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)16);
			return;
		}
		if (g_ShlGlobals->m_30 && pet.AmIDoglike() && PercentChance(pet.MapTraitToRange((BehaviorTrait)0, 10, 50))) {
			token.m_vars.m_b4 = 0xa0;
			token.m_vars.m_5c = pet.MapFromUBall((UBall)3);
			if (GetTargetBall(pet) == token.m_vars.m_5c) {
				pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)16);
				return;
			}
			token.m_vars.m_b0 = 0x5a;
			break;
		}
		if (!g_ShlGlobals->m_30)
			token.m_vars.m_b4 = 0x25c;
		else {
			int kind = token.m_first->GetAdjValue((EAdj)7);
			token.m_vars.m_b4 = PercentChance(kind == 12 ? 90 : 50) ? 0xa2 : 0xa1;
		}
		token.m_vars.m_5c = pet.MapFromUBall((UBall)0x14);
		if (GetTargetBall(pet) == token.m_vars.m_5c) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)16);
			return;
		}
		token.m_vars.m_b0 = 0x5c;
		break;
	case 12:
		token.m_4c = 0;
		pet.ResetPickUpVariables0();
		pet.m_3cc8 = token.m_vars.m_5c;
		pet.PickUpSprite4(token.m_first, (UAction)token.m_vars.m_b0, 0, false);
		break;
	case 16:
		token.m_4c = 0;
		pet.PlayUAction4((UAction)token.m_vars.m_b4, false, token.m_first, token.m_second, false);
		break;
	case 18: {
		if (token.m_3c < 45 || PercentChance(pet.MapTraitToRange((BehaviorTrait)0, 75, 25))) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)8);
			return;
		}
		int ball = GetTargetBall(pet);
		if (ball == pet.MapFromUBall((UBall)3)) {
			pet.HandleRewarded(pet.m_goalManager->GetActiveGoalToken()->m_first, g_EmptySprite, true, false);
			pet.m_goalManager->PlanSuccess();
			return;
		}
		break;
	}
	case 20:
		pet.ResetPickUpVariables0();
		pet.m_3cc8 = pet.MapFromUBall((UBall)3);
		pet.PickUpSprite4(token.m_first, (UAction)0x5a, 0, false);
		break;
	case 22:
		pet.HandleRewarded(pet.m_goalManager->GetActiveGoalToken()->m_first, g_EmptySprite, true, false);
		pet.m_goalManager->PlanSuccess();
		return;
	}
	if (index != token.m_index)
		return;
	if (token.m_step % 4 == 1 && (pet.IsSpriteInContainer1(token.m_first) || !pet.AmIAttachedToSprite1(token.m_first))) {
		pet.m_goalManager->PlanFailure();
		return;
	}
	if (token.m_step % 4 == 2) {
		token.m_state = 5;
		pet.m_goalManager->UpdatePlan(token);
	} else if (token.m_step % 4 == 3)
		pet.m_goalManager->PlanFailure();
}

PlanCircleTogether::PlanCircleTogether() : Plan((PetPlanName)-1, PetPlanNameStrings[17], 'DEF ')
{
}

PlanCircleTogether::PlanCircleTogether(const PlanCircleTogether &other) : Plan(other)
{
}

void PlanCircleTogether::Execute(CharacterSprite &sprite, PlanToken &token)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	int index = token.m_index;
	if (!token.m_state) {
		token.m_state = 1;
		GoalManager *manager = ((PetSprite *)(AlpoSprite *)token.m_second)->m_goalManager;
		if (token.m_28 == 1) {
			GoalToken *active = pet.m_goalManager->GetActiveGoalToken();
			manager->AddGoal(GoalToken(16, active->m_38, &pet, &pet, 0, token.m_2c, 0));
		}
	}
	switch (token.m_step) {
	case 0:
		token.m_4c = 0;
		pet.ResetLocomoteVariables0();
		if (PercentChance(40))
			pet.m_locomote.m_sound = (PetSoundType)PickFrom2(27, 8);
		pet.m_locomote.m_mostTurn = 32;
		pet.m_locomote.m_7c = token.m_second;
		pet.m_locomote.m_topSpeed = -1;
		pet.m_locomote.m_reach = pet.m_internals.m_0000 / 2;
		token.m_vars.m_tries++;
		pet.m_locomote.m_sound = (PetSoundType)5;
		pet.LocomoteToSprite1(token.m_second);
		break;
	case 1:
		if (token.m_40 >= token.m_2c) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)4);
			return;
		}
		break;
	case 4:
		token.m_4c = 4;
		pet.LookAtSprite1(token.m_second);
		pet.PlayUAction4((UAction)0x1d7, false, token.m_first, token.m_second, true);
		break;
	case 6:
		((PetSprite *)(AlpoSprite *)token.m_second)->m_goalManager->GetActiveGoalToken();	// the original's: what it answers is not used
		if (token.m_vars.m_tries < 3 && PercentChance((4 - token.m_vars.m_tries) * 20)) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)0);
			return;
		}
		pet.HandleRewarded(pet.m_goalManager->GetActiveGoalToken()->m_first, g_EmptySprite, true, false);
		pet.m_goalManager->PlanSuccess();
		return;
	}
	if (index != token.m_index)
		return;
	if (token.m_step % 4 == 1 && ((PetSprite *)(AlpoSprite *)token.m_second)->m_goalManager->GetActiveGoalToken()->m_plan.m_index != token.m_index) {
		pet.HandleRewarded(pet.m_goalManager->GetActiveGoalToken()->m_first, g_EmptySprite, true, false);
		pet.m_goalManager->PlanSuccess();
		return;
	}
	if (token.m_step % 4 == 2) {
		token.m_state = 5;
		pet.m_goalManager->UpdatePlan(token);
	} else if (token.m_step % 4 == 3)
		pet.m_goalManager->PlanFailure();
}

PlanClimbWall::PlanClimbWall() : Plan((PetPlanName)-1, PetPlanNameStrings[18], 'DEF ')
{
}

PlanClimbWall::PlanClimbWall(const PlanClimbWall &other) : Plan(other)
{
}

void PlanClimbWall::Execute(CharacterSprite &sprite, PlanToken &token)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	int index = token.m_index;
	if (!token.m_state) {
		token.m_state = 1;
		token.m_vars.m_90 = g_ShlGlobals->m_screen;
		if (token.m_28 == 1) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)4);
			return;
		}
		token.m_vars.m_edge = (EdgeName)PickFrom3(2, 1, 5);
	}
	switch (token.m_step) {
	case 0: {
		XTPoint<int> point;
		int a, b;
		token.m_vars.m_edge = pet.TryToTargetAnEdge6(token.m_vars.m_edge, true, &point, &a, &b, XTSmartPtr<Ledge *>());
		if (!token.m_vars.m_edge) {
			pet.m_goalManager->PlanFailure();
			return;
		}
		pet.ResetLocomoteVariables0();
		pet.m_locomote.m_lowest = a;
		pet.m_locomote.m_highest = b;
		pet.m_locomote.m_0014 = PercentChance(50);
		pet.LocomoteToPoint2(point.x, point.y);
		break;
	}
	case 4:
		if (token.m_28 == 1)
			pet.JumpToClosestEdgeAndClimb0();
		else
			pet.JumpToEdgeAndClimb2(token.m_vars.m_edge, false);
		break;
	case 8:
		pet.HandleRewarded(pet.m_goalManager->GetActiveGoalToken()->m_first, g_EmptySprite, true, false);
		pet.m_goalManager->PlanSuccess();
		return;
	}
	if (index != token.m_index)
		return;
	if (token.m_step % 4 == 1 && !(token.m_vars.m_90 == g_ShlGlobals->m_screen)) {
		pet.m_goalManager->PlanFailure();
		return;
	}
	if (token.m_step % 4 == 2) {
		token.m_state = 5;
		pet.m_goalManager->UpdatePlan(token);
	} else if (token.m_step % 4 == 3)
		pet.m_goalManager->PlanFailure();
}

PlanComfortPet::PlanComfortPet() : Plan((PetPlanName)-1, PetPlanNameStrings[19], 'DEF ')
{
}

PlanComfortPet::PlanComfortPet(const PlanComfortPet &other) : Plan(other)
{
}

void PlanComfortPet::Execute(CharacterSprite &sprite, PlanToken &token)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	int index = token.m_index;
	if (!token.m_state) {
		token.m_state = 1;
		if (token.m_28 == 0) {
			((PetSprite *)(AlpoSprite *)token.m_second)->PushEvent((EventName)0x1f, g_EmptySprite, &pet);
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)40);
			return;
		}
	}
	switch (token.m_step) {
	case 0:
	case 8:
		pet.WaitAndWatchSprite3(token.m_second, (UAction)1, false);
		break;
	case 2:
		if (PercentChance(50)) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)0);
			return;
		}
		break;
	case 4:
		pet.ResetLocomoteVariables0();
		pet.m_locomote.m_0015 = false;
		pet.m_locomote.m_reach = pet.m_internals.m_0000 / 2;
		pet.m_locomote.m_mostTurn = 32;
		pet.LocomoteToSprite1(token.m_second);
		break;
	case 10:
		if (PercentChance(50)) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)8);
			return;
		}
		break;
	case 12:
		pet.HandleRewarded(pet.m_goalManager->GetActiveGoalToken()->m_first, g_EmptySprite, true, false);
		pet.m_goalManager->PlanSuccess();
		return;
	case 40:
		pet.PlayUAction4((UAction)1, false, token.m_first, token.m_second, true);
		pet.EyesSad();
		break;
	case 44:
		pet.PlayUAction4((UAction)0x1e1, false, token.m_first, token.m_second, true);
		break;
	case 45:
		if (pet.GetDistanceToSprite1(token.m_second) < pet.m_internals.m_0000) {
			pet.ResetStack((ResetType)0, 5);
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)48);
			return;
		}
		break;
	case 46:
		pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)44);
		return;
	case 48:
		pet.WaitAndWatchSprite3(token.m_second, (UAction)0x1f8, false);
		break;
	case 50:
		if (PercentChance(50)) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)48);
			return;
		}
		break;
	case 52:
		pet.HandleRewarded(pet.m_goalManager->GetActiveGoalToken()->m_first, g_EmptySprite, true, false);
		pet.m_goalManager->PlanSuccess();
		return;
	}
	if (index != token.m_index)
		return;
	if (token.m_step % 4 == 1) {
		if (pet.IsSpriteInContainer1(token.m_second) || pet.IsSpriteBeingHeldByCursor1(token.m_second) || ((PetSprite *)(AlpoSprite *)token.m_second)->m_internals.m_isBehindPetDoor) {
			pet.m_goalManager->PlanFailure();
			return;
		}
		if ((token.m_step <= 36 || token.m_step >= 44) && ((PetSprite *)(AlpoSprite *)token.m_second)->m_goalManager->GetActiveGoalToken()->m_plan.m_index != token.m_index) {
			pet.m_goalManager->PlanFailure();
			return;
		}
	}
	if (token.m_step % 4 == 2) {
		token.m_state = 5;
		pet.m_goalManager->UpdatePlan(token);
	} else if (token.m_step % 4 == 3)
		pet.m_goalManager->PlanFailure();
}

PlanDefendMe::PlanDefendMe() : Plan((PetPlanName)-1, PetPlanNameStrings[20], 'DEF ')
{
}

PlanDefendMe::PlanDefendMe(const PlanDefendMe &other) : Plan(other)
{
}

void PlanDefendMe::Execute(CharacterSprite &sprite, PlanToken &token)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	int index = token.m_index;
	if (!token.m_state)
		token.m_state = 1;
	short id = pet.m_internals.m_0afe;
	PetSprite *defender = g_Oberon.FindPet(id);
	GoalManager *manager = defender->m_goalManager;
	const Goal *goal = defender->GetActiveGoal();
	switch (token.m_step) {
	case 0:
		if (goal && goal->IsBusy()) {
			pet.m_goalManager->PlanFailure();
			return;
		}
		manager->AddGoal(GoalToken(0x23, 99, g_EmptySprite, &pet, -1, -1, -1));
		pet.PlayUAction4((UAction)0x1ab, false, token.m_first, token.m_second, true);
		break;
	case 4:
		if (goal && goal->IsBusy()) {
			pet.m_goalManager->PlanFailure();
			return;
		}
		manager->AddGoal(GoalToken(0x3a, 99, token.m_second, token.m_second, 0x1d1, 0, -1));
		pet.PlayUAction4((UAction)0x1ab, false, token.m_first, token.m_second, true);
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

PlanDefendToy::PlanDefendToy() : Plan((PetPlanName)-1, PetPlanNameStrings[21], 'DEF ')
{
}

PlanDefendToy::PlanDefendToy(const PlanDefendToy &other) : Plan(other)
{
}

void PlanDefendToy::Execute(CharacterSprite &sprite, PlanToken &token)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	int index = token.m_index;
	if (!token.m_state)
		token.m_state = 1;
	switch (token.m_step) {
	case 0:
		if (!((PetSprite *)(AlpoSprite *)token.m_second)->m_3300) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)4);
			return;
		}
		pet.TugOfWarWithSprite1(token.m_second);
		break;
	case 4:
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

PlanDig::PlanDig() : Plan((PetPlanName)-1, PetPlanNameStrings[22], 'DEF ')
{
}

PlanDig::PlanDig(const PlanDig &other) : Plan(other)
{
}

// guessed name
static inline bool IsInside(const XTPoint<int> &p, const XTRect<int, long> &r) { return r.Contains(p); }

void PlanDig::Execute(CharacterSprite &sprite, PlanToken &token)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	int index = token.m_index;
	if (!token.m_state) {
		token.m_state = 1;
		if (!token.m_second) {
			token.m_second = pet.GetHoleToBuryInto();
			if (!token.m_second) {
				const XRegion &region = g_Oberon.m_0004->GetAdjRegion((EAreaAdj)0);
				if (!region.GetN()) {
					pet.m_goalManager->PlanFailure();
					return;
				}
				XTRect<int, long> rect = region[Random() % region.GetN()];
				token.m_vars.m_70.x = rand2(rect.left, rect.right);
				token.m_vars.m_70.y = rand2(rect.top, rect.bottom);
				AlpoSprite *hole = (AlpoSprite *)g_Oberon.m_0004->MakeHoleHere(token.m_vars.m_70);
				if (!hole) {
					pet.DetachSprites(5, 666);
					pet.m_goalManager->PlanFailure();
					return;
				}
				token.m_second = hole;
			}
		}
	}
	switch (token.m_step) {
	case 0: {
		if (!pet.IsShelfHere0()) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)4);
			return;
		}
		pet.ResetLocomoteVariables0();
		XTPoint<int> point;
		pet.TargetACornerToAvoidSprite(g_Case, &point);
		pet.LocomoteToPoint2(point.x, point.y);
		break;
	}
	case 1:
		if (!pet.AmIOverlappingWithSprite1(g_Case) && IsInside(pet.GetSpriteLocation1(&pet), g_ShlGlobals->m_screen)) {
			pet.SetDepth(g_Case, 0);
			pet.ResetStack((ResetType)0, 5);
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)4);
			return;
		}
		break;
	case 2:
		pet.m_goalManager->PlanFailure();
		return;
	case 4:
		token.m_4c = 0;
		pet.ResetLocomoteVariables0();
		if (!token.m_28) {
			pet.m_locomote.m_gait = 4;
			pet.m_locomote.m_0015 = false;
			pet.LookForward();
		}
		pet.m_locomote.m_0014 = PercentChance(25);
		pet.m_locomote.m_mostTurn = 32;
		pet.m_locomote.m_lowest = -96;
		pet.m_locomote.m_highest = 96;
		pet.LocomoteToSprite1(token.m_second);
		break;
	case 6:
		token.m_vars.m_54 = rand2(-64, 64);
		break;
	case 8:
		token.m_4c = 0;
		pet.ResetDockingVariables0();
		pet.m_fudgers[43].SetFudgerNow(100);
		pet.m_3cb8 = pet.MapFromUBall((UBall)0x19);
		pet.m_3c88 = token.m_vars.m_54;
		pet.BounceDockToSprite2(token.m_second, -1);
		if (index != token.m_index)
			return;
		pet.LookAtSprite1(token.m_second);
		break;
	case 11:
		if (token.m_40 > 10)
			pet.m_goalManager->PlanFailure();
		else
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)8);
		return;
	case 12:
		token.m_4c = 0;
		pet.PlayUAction4((UAction)0x112, false, token.m_first, token.m_second, true);
		break;
	case 14:
		if (token.m_second->GetAdjValue((EAdj)8) < 100) {
			if (PercentChance(10)) {
				token.m_vars.m_54 = rand2(-64, 64);
				pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)8);
			} else
				pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)12);
			return;
		}
		break;
	case 16:
		token.m_4c = 0;
		if (token.m_28 == 1)
			pet.DropSprite2((UAction)0x114, token.m_second);
		else {
			AlpoSprite *toy = pet.MyGet1AlpoByAdj(false, token.m_second, -1);
			if (!toy) {
				pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)28);
				return;
			}
			token.m_first = toy;
			pet.PickUpSprite4(token.m_first, (UAction)0x115, token.m_second, false);
		}
		break;
	case 18:
		pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)28);
		return;
	case 20: {
		if (!pet.IsShelfHere0()) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)24);
			return;
		}
		pet.ResetLocomoteVariables0();
		XTPoint<int> point;
		pet.TargetACornerToAvoidSprite(g_Case, &point);
		pet.LocomoteToPoint2(point.x, point.y);
		break;
	}
	case 21:
		if (!pet.AmIOverlappingWithSprite1(g_Case) && IsInside(pet.GetSpriteLocation1(&pet), g_ShlGlobals->m_screen)) {
			pet.SetDepth(g_Case, 0);
			pet.ResetStack((ResetType)0, 5);
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)24);
			return;
		}
		break;
	case 22:
		pet.m_goalManager->PlanFailure();
		return;
	case 24:
		token.m_4c = 20;
		pet.ResetLocomoteVariables0();
		pet.m_locomote.m_mostTurn = 32;
		pet.LocomoteToSprite1(token.m_second);
		break;
	case 28: {
		token.m_4c = 20;
		pet.ResetDockingVariables0();
		pet.m_fudgers[43].SetFudgerNow(100);
		pet.m_3cb8 = pet.MapFromUBall((UBall)0x1a);
		int angle = pet.GetSpriteRotation1(&pet);
		angle += rand2(-64, 64);
		pet.m_3c88 = NormalizeAngleFunc(angle);
		pet.m_3c78 = 5;
		pet.BounceDockToSprite2(token.m_second, -1);
		if (index != token.m_index)
			return;
		pet.LookAtSprite1(token.m_second);
		break;
	}
	case 32:
		token.m_4c = 20;
		pet.PlayUAction4((UAction)0x113, false, token.m_first, token.m_second, true);
		break;
	case 34:
		if (token.m_second->GetAdjValue((EAdj)8) > 0) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)32);
			return;
		}
		break;
	case 36:
		pet.HandleRewarded(pet.m_goalManager->GetActiveGoalToken()->m_first, g_EmptySprite, true, false);
		pet.m_goalManager->PlanSuccess();
		return;
	}
	if (index != token.m_index)
		return;
	if (token.m_step % 4 == 1 && token.m_28 && token.m_step < 16 && !pet.AmIAttachedToSprite1(token.m_first)) {
		pet.m_goalManager->PlanFailure();
		return;
	}
	if (token.IsStepDone()) {
		token.m_state = 5;
		pet.m_goalManager->UpdatePlan(token);
	} else if (token.IsStepFailed())
		pet.m_goalManager->PlanFailure();
}

PlanDropZone::PlanDropZone() : Plan((PetPlanName)-1, PetPlanNameStrings[23], 'DEF ')
{
}

PlanDropZone::PlanDropZone(const PlanDropZone &other) : Plan(other)
{
}

void PlanDropZone::Execute(CharacterSprite &sprite, PlanToken &token)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	int index = token.m_index;
	if (!token.m_state) {
		token.m_state = 1;
		if (token.m_28 == 1) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)4);
			return;
		}
	}
	switch (token.m_step) {
	case 0:
		token.m_4c = 8;
		pet.ResetLocomoteVariables0();
		pet.m_locomote.m_reach = pet.m_internals.m_0000 / 3;
		pet.m_locomote.m_0015 = false;
		pet.LocomoteToPoint2(pet.m_4b80.x, pet.m_4b80.y);
		break;
	case 1:
		if (pet.GetSpriteHoldingSprite1(token.m_first) != &pet) {
			pet.m_goalManager->PlanFailure();
			return;
		}
		if (token.m_40 >= 10) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)4);
			return;
		}
		break;
	case 4:
		token.m_4c = 8;
		if (!pet.AmIAttachedToSprite1(token.m_first)) {
			pet.m_goalManager->PlanFailure();
			return;
		}
		pet.DropSprite2((UAction)0x4e, 0);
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

PlanEatCapturedSprite::PlanEatCapturedSprite() : Plan((PetPlanName)-1, PetPlanNameStrings[24], 'DEF ')
{
}

PlanEatCapturedSprite::PlanEatCapturedSprite(const PlanEatCapturedSprite &other) : Plan(other)
{
}

void PlanEatCapturedSprite::Execute(CharacterSprite &sprite, PlanToken &token)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	int index = token.m_index;
	if (!token.m_state) {
		token.m_state = 1;
		int ball = GetTargetBall(pet);
		if (ball == pet.MapFromUBall((UBall)3)) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)4);
			return;
		}
	}
	switch (token.m_step) {
	case 0:
		pet.ResetPickUpVariables0();
		pet.PickUpSprite4(token.m_first, (UAction)0x5a, 0, true);
		break;
	case 4:
		pet.m_petzInfo->m_5bb78->Record('TREA', pet.GetPetBiorhythm2(&pet, (PetBiorhythm)2), 60);
		pet.EatCapturedSprite0();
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

PlanEatDrinkFromBowl::PlanEatDrinkFromBowl() : Plan((PetPlanName)-1, PetPlanNameStrings[25], 'DEF ')
{
}

PlanEatDrinkFromBowl::PlanEatDrinkFromBowl(const PlanEatDrinkFromBowl &other) : Plan(other)
{
}

void PlanEatDrinkFromBowl::Execute(CharacterSprite &sprite, PlanToken &token)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	int index = token.m_index;
	if (!token.m_state) {
		token.m_state = 1;
		token.m_vars.m_6c = false;
	}
	switch (token.m_step) {
	case 0:
		if (pet.AmIAttachedToSprite1(token.m_first))
			pet.DetachSprites(-1, 666);
		pet.ResetLocomoteVariables0();
		pet.m_locomote.m_0014 = PercentChance(10);
		pet.m_locomote.m_headTrack = (HeadTrackMode)1;
		pet.m_locomote.m_mostTurn = 64;
		pet.m_locomote.m_0018 = token.m_vars.m_6c;
		pet.LocomoteToSprite1(token.m_first);
		break;
	case 4: {
		pet.DetachSprites(-1, 666);
		token.m_4c = 0;
		pet.ResetDockingVariables0();
		pet.m_3c74 = 73;
		pet.m_3cb8 = pet.MapFromUBall((UBall)10);
		pet.LookForward();
		pet.EyeTrackSprite1(token.m_first);
		int angle = pet.GetSpriteRotation1(&pet);
		if (token.m_first->GetAdjValue((EAdj)7) == 6)
			pet.SetDepth(token.m_first, 3);
		else {
			if (angle > 64 && angle < 128)
				pet.m_3c88 = 50;
			else if (angle > -128 && angle < -64)
				pet.m_3c88 = -50;
			else
				pet.m_3c88 = angle;
			pet.SetDepth(token.m_first, 1);
		}
		pet.m_3c8c = token.m_first->GetEatOffset(pet.m_3c88 == -999 ? angle : pet.m_3c88);
		pet.BounceDockToSprite2(token.m_first, -1);
		break;
	}
	case 5:
		if (token.m_3c > 30) {
			pet.m_goalManager->PlanFailure();
			return;
		}
		break;
	case 7:
		token.m_vars.m_6c = true;
		pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)0);
		return;
	case 8:
		token.m_4c = 0;
		pet.EatDrinkFromBowl1(token.m_first);
		pet.m_petzInfo->m_5bb78->Record('BFED', pet.GetPetBiorhythm2(&pet, (PetBiorhythm)2), 60);
		break;
	case 10:
		if (PercentChance(pet.MapTraitToRange((BehaviorTrait)0, 25, 90))) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)72);
			return;
		}
		break;
	case 12:
		token.m_4c = 72;
		pet.PlayUAction4((UAction)(pet.GetPetBiorhythm2(&pet, (PetBiorhythm)1) > 95 ? 0x200 : 0x19e), true, token.m_first, g_CursorSprite, true);
		break;
	case 14:
		pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)72);
		return;
	case 36:
		pet.ResetLocomoteVariables0();
		pet.m_locomote.m_mostTurn = 32;
		pet.LocomoteToSprite1(token.m_first);
		break;
	case 37:
		if (!pet.GetSpriteHoldingSprite1(token.m_first)) {
			pet.ResetStack((ResetType)0, 5);
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)0);
			return;
		}
		break;
	case 40:
		token.m_4c = 36;
		pet.PlayUAction4((UAction)0x210, false, token.m_first, pet.GetSpriteHoldingSprite1(token.m_first), true);
		break;
	case 41:
		if (pet.IsLocomotionTargetReached(token.m_first) != true) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)36);
			return;
		}
		if (!pet.GetSpriteHoldingSprite1(token.m_first)) {
			pet.ResetStack((ResetType)0, 5);
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)0);
			return;
		}
		break;
	case 42:
		if (token.m_40 > 10)
			pet.m_goalManager->PlanFailure();
		else
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)40);
		return;
	case 72:
		pet.HandleRewarded(pet.m_goalManager->GetActiveGoalToken()->m_first, g_EmptySprite, true, false);
		pet.m_goalManager->PlanSuccess();
		return;
	}
	if (index != token.m_index)
		return;
	if (token.m_step % 4 == 1) {
		if (pet.IsSpriteInContainer1(token.m_first) && !token.m_first->GetRooted() && token.m_step / 4 + 1 != 4) {
			pet.m_goalManager->PlanFailure();
			return;
		}
		AlpoSprite *holder = pet.GetSpriteHoldingSprite1(token.m_first);
		if (holder && holder != &pet && token.m_step < 12) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)36);
			return;
		}
	}
	if (token.m_step % 4 == 2) {
		token.m_state = 5;
		pet.m_goalManager->UpdatePlan(token);
	} else if (token.m_step % 4 == 3)
		pet.m_goalManager->PlanFailure();
}

PlanEmotional::PlanEmotional() : Plan((PetPlanName)-1, PetPlanNameStrings[26], 'DEF ')
{
}

PlanEmotional::PlanEmotional(const PlanEmotional &other) : Plan(other)
{
}

void PlanEmotional::Execute(CharacterSprite &sprite, PlanToken &token)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	int index = token.m_index;
	if (!token.m_state) {
		token.m_state = 1;
		if (token.m_30 == 1)
			pet.EyesMean();
		else if (token.m_30 == 0)
			pet.EyesSad();
	}
	switch (token.m_step) {
	case 0: {
		int angle;
		if (token.m_first == g_EmptySprite)
			angle = rand2(-10, 10);
		else
			angle = AddAngles(pet.GetAngleBetweenSprites2(&pet, token.m_first), 128);
		int turn = angle - pet.GetSpriteRotation1(&pet);
		if ((turn < 0 ? -turn : turn) < 25 || !token.m_2c) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)4);
			return;
		}
		pet.BounceToRotation1(angle);
		if (token.m_first != g_EmptySprite) {
			if (index != token.m_index)
				return;
			pet.LookAtSprite1(token.m_first);
		}
		break;
	}
	case 3:
		if (token.m_40 > 10)
			pet.m_goalManager->PlanFailure();
		else
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)0);
		return;
	case 4: {
		UAction action = (UAction)token.m_28;
		switch (action) {
		case 0x1f1:
			if (pet.IsThisAPet(token.m_first)) {
				GoalToken *active = pet.m_goalManager->GetActiveGoalToken();
				active->m_28 = pet.GetAdjValue((EAdj)1) == 0 && token.m_first && token.m_first->GetAdjValue((EAdj)1) == 0 && PercentChance(80) && pet.GetPetBiorhythm2(token.m_first, (PetBiorhythm)8) > 20 ? 11 : 0x6c;
				active->m_2c = 1;
			} else if (PercentChance(pet.MapTraitToRange((BehaviorTrait)1, 80, 10)) && pet.AmIDoglike() && token.m_first != g_CursorSprite)
				pet.m_goalManager->GetActiveGoalToken()->m_28 = 9;
			break;
		case 0x1f4:
			if (!pet.IsThisAPet(token.m_first) && PercentChance(75)) {
				pet.m_goalManager->GetActiveGoalToken()->m_28 = 8;
				dprintf("%d %d", 8, 8);
			}
			break;
		}
		pet.PlayUAction4(action, false, token.m_first, token.m_second, true);
		break;
	}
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

PlanEnterPetDoor::PlanEnterPetDoor() : Plan((PetPlanName)-1, PetPlanNameStrings[27], 'DEF ')
{
}

PlanEnterPetDoor::PlanEnterPetDoor(const PlanEnterPetDoor &other) : Plan(other)
{
}

void PlanEnterPetDoor::Execute(CharacterSprite &sprite, PlanToken &token)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	int index = token.m_index;
	if (!token.m_state) {
		token.m_state = 1;
		token.m_vars.m_6c = pet.GetOverallEmotionValue(6) > 50;
		short id = pet.m_internals.m_dependentID;
		if (id != -1) {
			token.m_second = g_Oberon.FindPet(id);
			if (!pet.IsThisAPet(token.m_second)) {
				dprintf("WARNING: for some reason, mom's baby isn't out");
				token.m_second = g_EmptySprite;
			} else
				pet.m_4b98 = true;
		}
	}
	switch (token.m_step) {
	case 0: {
		Sprite_Door *door = GetDoor();
		if (!door) {
			pet.m_goalManager->PlanFailure();
			return;
		}
		pet.ResetLocomoteVariables0();
		XTPoint<int> point = door->m_3c70.GetCenter();
		if (pet.m_4b98 && pet.DetermineDistance(pet.GetSpriteLocation1(&pet), point) >= pet.m_internals.m_0000 * 4)
			pet.m_locomote.m_0016 = true;
		if (!g_ShlGlobals->m_shellMode) {
			point.x += 400;
			point.y += 150;
		} else
			point.y += 300;
		pet.m_4ae4->SetDrawPoint(point);
		if (token.m_vars.m_6c && !pet.m_4b98) {
			pet.m_locomote.m_sound = (PetSoundType)22;
			pet.EyesSad();
		}
		pet.m_locomote.m_area = (ScreenArea)2;
		pet.LocomoteToSprite1(pet.m_4ae4);
		break;
	}
	case 1: {
		XTPoint<int> point = GetDoor()->m_3c70.GetCenter();
		if (!g_ShlGlobals->m_shellMode) {
			point.x += 400;
			point.y += 150;
		} else
			point.y += 300;
		pet.m_4ae4->SetDrawPoint(point);
		break;
	}
	case 4: {
		Sprite_Door *door = GetDoor();
		pet.ResetLocomoteVariables0();
		pet.m_locomote.m_mostTurn = 32;
		XTPoint<int> point = door->m_3c70.GetCenter();
		point.y += 50;
		pet.m_4ae4->SetDrawPoint(point);
		if (token.m_vars.m_6c && !pet.m_4b98) {
			pet.m_locomote.m_sound = (PetSoundType)22;
			pet.EyesSad();
		}
		pet.m_locomote.m_area = (ScreenArea)2;
		pet.m_locomote.m_0021 = true;
		pet.LocomoteToSprite1(pet.m_4ae4);
		break;
	}
	case 5: {
		XTPoint<int> point = GetDoor()->m_3c70.GetCenter();
		point.y += 50;
		pet.m_4ae4->SetDrawPoint(point);
		break;
	}
	case 8:
		pet.EnterPetDoor0();
		break;
	case 11:
		pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)16);
		return;
	case 12:
		pet.HandleRewarded(pet.m_goalManager->GetActiveGoalToken()->m_first, g_EmptySprite, true, false);
		pet.m_goalManager->PlanSuccess();
		return;
	case 16:
		pet.PlayUAction4((UAction)0x1f5, false, token.m_first, token.m_first, true);
		break;
	case 20:
		pet.m_goalManager->PlanFailure();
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

PlanExploreOceanWaves::PlanExploreOceanWaves() : Plan((PetPlanName)-1, PetPlanNameStrings[28], 'DEF ')
{
}

PlanExploreOceanWaves::PlanExploreOceanWaves(const PlanExploreOceanWaves &other) : Plan(other)
{
}

void PlanExploreOceanWaves::Execute(CharacterSprite &, PlanToken &)
{
}

PlanFierceInfant::PlanFierceInfant() : Plan((PetPlanName)-1, PetPlanNameStrings[29], 'DEF ')
{
}

PlanFierceInfant::PlanFierceInfant(const PlanFierceInfant &other) : Plan(other)
{
}

void PlanFierceInfant::Execute(CharacterSprite &sprite, PlanToken &token)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	int index = token.m_index;
	if (!token.m_state) {
		token.m_state = 1;
		if (token.m_28 == 1) {
			GoalManager *manager = ((PetSprite *)(AlpoSprite *)token.m_second)->m_goalManager;
			GoalToken *active = pet.m_goalManager->GetActiveGoalToken();
			manager->AddGoal(GoalToken(28, active->m_38, &pet, &pet, 0, 0, 0));
		} else {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)52);
			return;
		}
	}
	switch (token.m_step) {
	case 0:
		token.m_vars.m_tries = 0;
		pet.WaitAndWatchSprite3(token.m_second, (UAction)0x1e9, false);
		break;
	case 1:
		if (((PetSprite *)(AlpoSprite *)token.m_second)->m_goalManager->GetActiveGoalToken()->m_plan.m_index == token.m_index) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)4);
			return;
		}
		if (token.m_40 > 15) {
			pet.m_goalManager->PlanFailure();
			return;
		}
		break;
	case 2:
		pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)0);
		return;
	case 4:
		pet.ResetLocomoteVariables0();
		pet.m_locomote.m_0015 = false;
		pet.m_locomote.m_reach = pet.m_internals.m_0000;
		pet.m_locomote.m_mostTurn = 32;
		pet.m_303c = 4;
		pet.LocomoteToSprite1(token.m_first);
		break;
	case 8: {
		token.m_4c = 0;
		pet.ResetDockingVariables0();
		pet.m_fudgers[43].SetFudgerNow(100);
		pet.m_4ae4->SetDrawPoint(pet.GetSpriteLocation1(token.m_first));
		pet.m_3cb8 = pet.MapFromUBall((UBall)0x18);
		pet.GetSpriteDrawRect1(&pet);	// the original's: what it answers is not used
		int angle = AddAngles(pet.GetAngleBetweenSprites2(&pet, token.m_first), 128);
		int turn = angle - pet.GetSpriteRotation1(&pet);
		if ((turn < 0 ? -turn : turn) > 25)
			pet.m_3c88 = angle;
		pet.BounceDockToSprite2(pet.m_4ae4, -1);
		break;
	}
	case 11:
		pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)4);
		return;
	case 12:
		pet.EyesWideOpen();
		pet.PlayUAction4((UAction)0x1d1, false, token.m_first, token.m_second, true);
		break;
	case 16:
		pet.EyesMean();
		pet.PlayUAction4((UAction)0x1d1, false, token.m_first, token.m_second, true);
		break;
	case 24:
		pet.m_4b9a = true;
		pet.LookForward();
		pet.PlayUAction4((UAction)0x56, false, token.m_first, g_EmptySprite, true);
		break;
	case 28:
		pet.PlayUAction4((UAction)0x1fe, false, token.m_first, token.m_second, true);
		break;
	case 32: {
		pet.ResetDockingVariables0();
		XTPoint<int> point = token.m_second->GetBallPoint(token.m_second->MapFromUBall((UBall)0x10));
		if (pet.GetSpriteRotation1(token.m_second) > 0) {
			pet.m_3c88 = 40;
			point.x += 15;
		} else {
			pet.m_3c88 = -40;
			point.x -= 15;
		}
		pet.m_4ae4->SetDrawPoint(point);
		pet.BounceDockToSprite2(pet.m_4ae4, -1);
		break;
	}
	case 36:
		pet.PlayMaltoUAction4((UAction)0x15f, (UAction)0x160, false, token.m_second);
		break;
	case 48:
		pet.HandleRewarded(pet.m_goalManager->GetActiveGoalToken()->m_first, g_EmptySprite, true, false);
		pet.m_goalManager->PlanSuccess();
		return;
	case 52:
		pet.EyesNormal();
		pet.ResetLocomoteVariables0();
		pet.m_locomote.m_0015 = true;
		pet.m_locomote.m_reach = pet.m_internals.m_0000 / 2;
		pet.m_locomote.m_ball = token.m_second->MapFromUBall((UBall)0x11);
		pet.m_locomote.m_mostTurn = 32;
		pet.LocomoteToSprite1(token.m_second);
		break;
	case 56:
		pet.PlayUAction4((UAction)0x1b0, false, token.m_first, token.m_second, true);
		break;
	case 57: {
		GoalToken *active = ((PetSprite *)(AlpoSprite *)token.m_second)->m_goalManager->GetActiveGoalToken();
		if (active->m_plan.m_index == token.m_index && active->m_plan.m_step >= 36) {
			pet.ResetStack((ResetType)0, 5);
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)36);
			return;
		}
		break;
	}
	case 58:
		pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)52);
		return;
	}
	if (index != token.m_index)
		return;
	if (token.m_step % 4 == 1) {
		if (pet.IsSpriteInContainer1(token.m_first) || pet.IsSpriteBeingHeldByCursor1(token.m_second) || ((PetSprite *)(AlpoSprite *)token.m_second)->m_internals.m_isBehindPetDoor) {
			pet.m_goalManager->PlanFailure();
			return;
		}
		if (((PetSprite *)(AlpoSprite *)token.m_second)->m_goalManager->GetActiveGoalToken()->m_plan.m_index != token.m_index) {
			pet.m_goalManager->PlanFailure();
			return;
		}
	}
	if (token.IsStepDone()) {
		token.m_state = 5;
		pet.m_goalManager->UpdatePlan(token);
	} else if (token.IsStepFailed())
		pet.m_goalManager->PlanFailure();
}

PlanFollowSprite::PlanFollowSprite() : Plan((PetPlanName)-1, PetPlanNameStrings[30], 'DEF ')
{
}

PlanFollowSprite::PlanFollowSprite(const PlanFollowSprite &other) : Plan(other)
{
}

void PlanFollowSprite::Execute(CharacterSprite &sprite, PlanToken &token)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	int index = token.m_index;
	if (!token.m_state) {
		token.m_state = 1;
		if (token.m_30 == 1)
			((PetSprite *)(AlpoSprite *)token.m_first)->PushEvent((EventName)0x20, g_EmptySprite, &pet);
		token.m_vars.m_50 = rand2(10, 20);
	}
	switch (token.m_step) {
	case 0:
		pet.ResetLocomoteVariables0();
		pet.m_locomote.m_mostTurn = 32;
		if (token.m_28 != -1)
			pet.m_locomote.m_reach = token.m_28;
		if (token.m_2c == 0x1cf) {
			pet.m_locomote.m_sound = (PetSoundType)25;
			pet.m_locomote.m_0014 = false;
		} else
			pet.m_locomote.m_0014 = !token.m_3c && PercentChance(50);
		pet.LocomoteToSprite1(token.m_first);
		break;
	case 4:
		token.m_4c = 0;
		pet.WaitAndWatchSprite3(token.m_first, (UAction)token.m_2c, true);
		break;
	case 5:
		if (pet.IsLocomotionTargetReached(token.m_first) != true) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)0);
			return;
		}
		break;
	case 6:
		if (pet.IsThisAPet(token.m_first)) {
			GoalToken *active = ((PetSprite *)(AlpoSprite *)token.m_first)->m_goalManager->GetActiveGoalToken();
			if (active->m_plan.m_index == token.m_index && active->m_plan.m_step / 4 + 1 == token.m_step / 4 + 1) {
				pet.HandleRewarded(pet.m_goalManager->GetActiveGoalToken()->m_first, g_EmptySprite, true, false);
				pet.m_goalManager->PlanSuccess();
				return;
			}
		}
		if (token.m_40 > 5) {
			pet.HandleRewarded(pet.m_goalManager->GetActiveGoalToken()->m_first, g_EmptySprite, true, false);
			pet.m_goalManager->PlanSuccess();
			return;
		}
		pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)4);
		return;
	}
	if (index != token.m_index)
		return;
	if (token.m_step % 4 == 1) {
		if (pet.IsSpriteInContainer1(token.m_first) && !token.m_first->GetRooted()) {
			pet.m_goalManager->PlanFailure();
			return;
		}
		if (token.m_3c >= token.m_vars.m_50) {
			pet.HandleRewarded(pet.m_goalManager->GetActiveGoalToken()->m_first, g_EmptySprite, true, false);
			pet.m_goalManager->PlanSuccess();
			return;
		}
	}
	if (token.m_step % 4 == 2) {
		token.m_state = 5;
		pet.m_goalManager->UpdatePlan(token);
	} else if (token.m_step % 4 == 3)
		pet.m_goalManager->PlanFailure();
}

PlanGetFaceToFace::PlanGetFaceToFace() : Plan((PetPlanName)-1, PetPlanNameStrings[31], 'DEF ')
{
}

PlanGetFaceToFace::PlanGetFaceToFace(const PlanGetFaceToFace &other) : Plan(other)
{
}

// guessed names; that something stands in place here is proven by what the inliner has left for the rest
static inline int Magnitude(int n) { return n < 0 ? -n : n; }
// guessed name
static inline int Distance(const XTPoint<int> &a, const XTPoint<int> &b)
{
	int x = a.x - b.x;
	int y = a.y - b.y;
	return _fround(sqrt((double)(y * y + x * x)));
}
// guessed: a point straight ahead, for a turn; -2 stands for ten
static inline XTPoint<int> Ahead(int distance)
{
	XTPoint<int> p = { 0, distance == -2 ? 10 : distance };
	return p;
}

void PlanGetFaceToFace::Execute(CharacterSprite &sprite, PlanToken &token)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	int index = token.m_index;
	if (!token.m_state) {
		token.m_state = 1;
		pet.ResetStack((ResetType)0, 5);
		token.m_vars.m_tries = 0;
		token.m_vars.m_6c = token.m_30 >= 100;
		if (!token.m_28) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)40);
			return;
		}
	}
	switch (token.m_step) {
	case 0: {
		AffinityDescriptor affinity;
		pet.GetPersonality()->GetAffinity(token.m_second->m_loadInfo.m_guid, affinity);
		if (!affinity.m_type)
			pet.EyesMean();
		pet.ResetLocomoteVariables0();
		pet.m_locomote.m_0015 = false;
		pet.m_locomote.m_reach = pet.m_internals.m_0000;
		pet.m_locomote.m_mostTurn = 32;
		pet.LocomoteToSprite1(token.m_second);
		break;
	}
	case 4:
		pet.WaitAndWatchSprite3(token.m_second, (UAction)1, false);
		pet.m_303c = 4;
		break;
	case 5:
		if (pet.GetPetCurrentState1(token.m_second) == 0x47) {
			pet.ResetStack((ResetType)1, 5);
			if (token.m_vars.m_6c) {
				pet.HandleRewarded(pet.m_goalManager->GetActiveGoalToken()->m_first, g_EmptySprite, true, false);
				pet.m_goalManager->PlanSuccess();
				return;
			}
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)20);
			return;
		}
		if (token.m_vars.m_tries > 3) {
			pet.m_goalManager->PlanFailure();
			return;
		}
		break;
	case 6:
		token.m_vars.m_tries++;
		pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)4);
		return;
	case 20: {
		XTPoint<int> nose = ((PetSprite *)(AlpoSprite *)token.m_second)->GetNosePointIfFacingForward();
		Sprite_Util *util = pet.m_4ae4;
		util->SetDrawPoint(pet.ProjectPointGivenRotation(nose, pet.GetSpriteRotation1(token.m_second), Ahead(token.m_30), false));
		pet.ResetLocomoteVariables0();
		pet.m_locomote.m_mostTurn = 32;
		pet.m_locomote.m_0015 = false;
		pet.m_locomote.m_7c = token.m_second;
		if (pet.IsShelfHere0() && pet.IsSpriteJuxtaposedWithShelf1(&pet, true) != pet.IsSpriteJuxtaposedWithShelf1(token.m_second, true))
			pet.m_locomote.m_0018 = true;
		pet.LocomoteToSprite1(pet.m_4ae4);
		pet.m_locomote.m_area = (ScreenArea)2;
		pet.m_303c = 4;
		break;
	}
	case 24:
		token.m_4c = 0;
		pet.LookForward();
		pet.EyeTrackSprite1(token.m_second);
		pet.ResetDockingVariables0();
		pet.m_3c80 = pet.m_3cb8 = pet.MapFromUBall((UBall)10);
		if (token.m_30 == -2) {
			XTPoint<int> point = token.m_second->GetBallPoint(token.m_second->MapFromUBall((UBall)0x10));
			if (pet.GetSpriteRotation1(token.m_second) > 0) {
				pet.m_3c88 = 40;
				point.x += 15;
			} else {
				pet.m_3c88 = -40;
				point.x -= 15;
			}
			pet.m_4ae4->SetDrawPoint(point);
			pet.SetDepth(token.m_second, 3);
		} else
			pet.m_3c88 = rand2(120, 136);
		pet.m_3c78 = 20;
		pet.BounceDockToSprite2(token.m_second, pet.MapFromUBall((UBall)0x1d));
		break;
	case 27:
		pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)20);
		return;
	case 28:
		pet.HandleRewarded(pet.m_goalManager->GetActiveGoalToken()->m_first, g_EmptySprite, true, false);
		pet.m_goalManager->PlanSuccess();
		return;
	case 40: {
		XTPoint<int> point;
		if (!pet.GetOnscreenIfNeeded(&point)) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)44);
			return;
		}
		pet.ResetLocomoteVariables0();
		pet.m_locomote.m_7c = token.m_second;
		pet.LocomoteToPoint2(point.x, point.y);
		break;
	}
	case 44: {
		AffinityDescriptor affinity;
		pet.GetPersonality()->GetAffinity(token.m_second->m_loadInfo.m_guid, affinity);
		if (!affinity.m_type)
			pet.EyesMean();
		pet.ResetLocomoteVariables0();
		pet.m_locomote.m_0015 = false;
		pet.m_locomote.m_reach = pet.m_internals.m_0000 * 2;
		pet.m_locomote.m_7c = token.m_second;
		pet.LocomoteToSprite1(token.m_second);
		break;
	}
	case 48: {
		XTRect<int, long> rect = pet.GetSpriteDrawRect1(&pet);
		bool isAnywhere = token.m_2c == 2;
		int angle;
		if (token.m_30 == -2)
			angle = PercentChance(rect.left > Width(g_ShlGlobals->m_screen) / 2 + g_ShlGlobals->m_screen.left) ? 32 : -32;	// the original's: yes or no as a chance out of a hundred
		else if (g_ShlGlobals->m_screen.right - rect.right < pet.m_internals.m_0000 && !isAnywhere)
			angle = 64;
		else if (rect.left - g_ShlGlobals->m_screen.left < pet.m_internals.m_0000 && !isAnywhere)
			angle = -64;
		else
			angle = AddAngles(pet.GetAngleBetweenSprites2(&pet, token.m_second), 128);
		int turn = angle - pet.GetSpriteRotation1(&pet);
		if (Magnitude(turn) < 25) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)52);
			return;
		}
		pet.BounceToRotation1(angle);
		if (index != token.m_index)
			return;
		pet.LookAtSprite1(token.m_second);
		pet.m_303c = 4;
		break;
	}
	case 51:
		if (token.m_40 > 10)
			pet.m_goalManager->PlanFailure();
		else
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)48);
		return;
	case 52: {
		RelationshipType relationship;
		pet.GetSpriteRelationship(token.m_second, relationship, false);
		UAction action;
		if (!relationship.m_4) {
			action = (UAction)1;
			pet.EyesSad();
		} else
			action = (UAction)(relationship.m_0 > 25 ? 0x10a : 0x1d4);
		token.m_vars.m_tries = 0;
		pet.BeContactedBySprite4(token.m_second, token.m_2c, action, true);
		break;
	}
	case 53:
		if (pet.IsThisAPet(token.m_second) && ((PetSprite *)(AlpoSprite *)token.m_second)->m_goalManager->GetActiveGoalToken()->m_plan.m_index != token.m_index)
			token.m_vars.m_tries++;
		if (token.m_vars.m_tries > 5) {
			pet.m_goalManager->PlanFailure();
			return;
		}
		break;
	case 56:
		pet.HandleRewarded(pet.m_goalManager->GetActiveGoalToken()->m_first, g_EmptySprite, true, false);
		pet.m_goalManager->PlanSuccess();
		return;
	}
	if (index != token.m_index)
		return;
	if (token.IsStepRunning() && (pet.IsSpriteInContainer1(token.m_second) || pet.IsSpriteBeingHeldByCursor1(token.m_second) || ((PetSprite *)(AlpoSprite *)token.m_second)->m_internals.m_isBehindPetDoor)) {
		pet.m_goalManager->PlanFailure();
		return;
	}
	if (token.IsStepDone()) {
		token.m_state = 5;
		pet.m_goalManager->UpdatePlan(token);
	} else if (token.IsStepFailed())
		pet.m_goalManager->PlanFailure();
}

PlanGivingGifts::PlanGivingGifts() : Plan((PetPlanName)-1, PetPlanNameStrings[32], 'DEF ')
{
}

PlanGivingGifts::PlanGivingGifts(const PlanGivingGifts &other) : Plan(other)
{
}

void PlanGivingGifts::Execute(CharacterSprite &sprite, PlanToken &token)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	int index = token.m_index;
	if (!token.m_state) {
		token.m_state = 1;
		pet.m_internals.m_0ae8.SetNull();
		token.m_vars.m_tries = 0;
		token.m_vars.m_54 = pet.GetSpriteRotation1(&pet);
		pet.DetachSprites(-1, 666);
		if (!token.m_28) {
			pet.m_4ae4->SetDrawPoint(token.m_second->GetBallPoint(token.m_second->MapFromUBall((UBall)10)));
			((PetSprite *)(AlpoSprite *)token.m_second)->m_4ae4->SetDrawPoint(pet.GetUBallPoint((UBall)10));
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)40);
			return;
		}
	}
	switch (token.m_step) {
	case 0:
		pet.WaitAndWatchSprite3(token.m_second, (UAction)1, false);
		break;
	case 4: {
		if (pet.GetAllToys(false, 0, pet.m_internals.m_0adc, true, false) <= 0) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)72);
			return;
		}
		AlpoSprite *toy = 0;
		bool isNew = false;
		for (int i = 0; i < pet.m_internals.m_0adc.m_size && !isNew; i++) {
			if (!pet.m_internals.m_0adc.m_data[i]) {
				isNew = false;
				break;
			}
			toy = pet.m_internals.m_0adc.m_data[i];
			isNew = true;
			for (int j = 0; j < pet.m_internals.m_0ae8.m_size; j++)
				if (toy == pet.m_internals.m_0ae8.m_data[j])
					isNew = false;
		}
		if (!isNew || !toy) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)72);
			return;
		}
		token.m_first = toy;
		token.m_vars.m_70 = pet.GetSpriteLocation1(&pet);
		pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)8);
		return;
	}
	case 8:
		pet.ResetLocomoteVariables0();
		pet.m_locomote.m_0014 = true;
		pet.m_locomote.m_reach = pet.m_internals.m_0000 / 2;
		pet.LocomoteToSprite1(token.m_first);
		break;
	case 10:
		if (!pet.CanIPounce()) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)56);
			return;
		}
		break;
	case 12:
		pet.ResetDockingVariables0();
		pet.PounceOnSprite1(token.m_first);
		break;
	case 15:
		pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)8);
		return;
	case 16:
		pet.ResetPickUpVariables0();
		pet.PickUpSprite4(token.m_first, (UAction)0x5a, 0, false);
		break;
	case 20:
		pet.ResetLocomoteVariables0();
		pet.m_locomote.m_mostTurn = 32;
		pet.m_locomote.m_0015 = false;
		pet.LocomoteToSprite1(pet.m_4ae4);
		break;
	case 24:
		pet.ResetDockingVariables0();
		pet.m_3c80 = pet.m_3cb8 = pet.MapFromUBall((UBall)10);
		pet.m_3c88 = token.m_vars.m_54;
		pet.m_3c78 = 20;
		pet.BounceDockToSprite2(pet.m_4ae4, -1);
		break;
	case 27:
		pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)20);
		return;
	case 28:
		pet.DropSprite2((UAction)0x4e, 0);
		break;
	case 32:
		pet.m_internals.m_0ae8.Append(token.m_first);
		((PetSprite *)(AlpoSprite *)token.m_second)->m_internals.m_0ae8.Append(token.m_first);
		token.m_vars.m_tries++;
		pet.PlayUAction4((UAction)0x1fb, false, token.m_first, token.m_second, true);
		break;
	case 34:
		pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)40);
		return;
	case 40:
		pet.WaitAndWatchSprite3(token.m_second, (UAction)1, false);
		break;
	case 41: {
		GoalToken *active = ((PetSprite *)(AlpoSprite *)token.m_second)->m_goalManager->GetActiveGoalToken();
		if (active->m_plan.m_step >= 20 && active->m_plan.m_step < 40) {
			pet.ResetStack((ResetType)0, 5);
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)44);
			return;
		}
		break;
	}
	case 42:
		pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)40);
		return;
	case 44:
		pet.PlayUAction4((UAction)0x1f9, false, token.m_first, token.m_second, true);
		break;
	case 48:
		pet.WaitAndWatchSprite3(token.m_second, (UAction)0x1b, false);
		break;
	case 49:
		if (((PetSprite *)(AlpoSprite *)token.m_second)->m_goalManager->GetActiveGoalToken()->m_plan.m_step >= 32) {
			pet.ResetStack((ResetType)0, 5);
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)52);
			return;
		}
		break;
	case 50:
		pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)48);
		return;
	case 52:
		pet.PlayUAction4((UAction)0x1f8, false, token.m_first, token.m_second, true);
		break;
	case 54:
		if (PercentChance(50)) {
			pet.m_goalManager->DeleteAllGoalsBeyondIndex(0, false);
			pet.PushEvent((EventName)0x15, pet.m_internals.m_0ae8.m_data[token.m_vars.m_tries], g_EmptySprite);
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)72);
		} else {
			token.m_vars.m_tries++;
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)4);
		}
		return;
	case 56:
		token.m_4c = 0;
		pet.ResetDockingVariables0();
		pet.m_3c74 = 74;
		pet.BounceDockToSprite2(token.m_first, -1);
		break;
	case 59:
		pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)8);
		return;
	case 60:
		pet.ResetPickUpVariables0();
		pet.m_3cc4 = token.m_28;
		pet.PickUpSprite4(token.m_first, (UAction)0x4c, 0, false);
		break;
	case 62:
		pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)20);
		return;
	case 72:
		pet.HandleRewarded(pet.m_goalManager->GetActiveGoalToken()->m_first, g_EmptySprite, true, false);
		pet.m_goalManager->PlanSuccess();
		return;
	}
	if (index != token.m_index)
		return;
	if (token.m_step % 4 == 1) {
		if (pet.IsSpriteInContainer1(token.m_second) || pet.IsSpriteBeingHeldByCursor1(token.m_second) || ((PetSprite *)(AlpoSprite *)token.m_second)->m_internals.m_isBehindPetDoor) {
			pet.m_goalManager->PlanFailure();
			return;
		}
		if (token.m_step >= 4 && ((PetSprite *)(AlpoSprite *)token.m_second)->m_goalManager->GetActiveGoalToken()->m_plan.m_index != token.m_index) {
			pet.m_goalManager->PlanFailure();
			return;
		}
		if (token.m_step >= 8 && token.m_step < 40 && (pet.IsSpriteInContainer1(token.m_first) || pet.IsSpriteBeingHeldByCursor1(token.m_first))) {
			pet.m_goalManager->PlanFailure();
			return;
		}
	}
	if (token.m_step % 4 == 2) {
		token.m_state = 5;
		pet.m_goalManager->UpdatePlan(token);
	} else if (token.m_step % 4 == 3)
		pet.m_goalManager->PlanFailure();
}

PlanGoToOpenArea::PlanGoToOpenArea() : Plan((PetPlanName)-1, PetPlanNameStrings[33], 'DEF ')
{
}

PlanGoToOpenArea::PlanGoToOpenArea(const PlanGoToOpenArea &other) : Plan(other)
{
}

void PlanGoToOpenArea::Execute(CharacterSprite &sprite, PlanToken &token)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	int index = token.m_index;
	if (!token.m_state)
		token.m_state = 1;
	switch (token.m_step) {
	case 0: {
		pet.ResetLocomoteVariables0();
		pet.m_locomote.m_0016 = true;
		const XTRect<int, long> &screen = GetScreen();
		pet.LocomoteToPoint2(rand2(Width(screen) / 2 + GetScreen().left - 100, Width(GetScreen()) / 2 + screen.left + 100), rand2(Height(screen) / 2 + GetScreen().top - 100, Height(GetScreen()) / 2 + GetScreen().top + 100));
		break;
	}
	case 4:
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

PlanGoToOpenFullscreenArea::PlanGoToOpenFullscreenArea() : Plan((PetPlanName)-1, PetPlanNameStrings[34], 'DEF ')
{
}

PlanGoToOpenFullscreenArea::PlanGoToOpenFullscreenArea(const PlanGoToOpenFullscreenArea &other) : Plan(other)
{
}

void PlanGoToOpenFullscreenArea::Execute(CharacterSprite &sprite, PlanToken &token)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	int index = token.m_index;
	if (!token.m_state)
		token.m_state = 1;
	switch (token.m_step) {
	case 0:
		pet.ResetLocomoteVariables0();
		pet.m_locomote.m_lowest = -64;
		pet.m_locomote.m_highest = 64;
		pet.m_locomote.m_0016 = true;
		pet.LocomoteToPoint2(token.m_28, token.m_2c);
		break;
	case 4:
		if (pet.GetOverallEmotionValue(6) <= 50 && pet.GetOverallEmotionValue(1) >= 50 && PercentChance(25)) {
			pet.PlayUAction4((UAction)0x1f9, false, token.m_first, token.m_second, true);
			pet.LookAtUser();
			pet.EyesNormal();
		} else
			pet.WaitAndWatchSprite3(g_CursorSprite, (UAction)1, false);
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

PlanGoToSprite::PlanGoToSprite() : Plan((PetPlanName)-1, PetPlanNameStrings[35], 'DEF ')
{
}

PlanGoToSprite::PlanGoToSprite(const PlanGoToSprite &other) : Plan(other)
{
}

// guessed name
static inline bool DoRectsMeet(const XTRect<int, long> &r, const XTRect<int, long> &screen) { return screen.DoesIsect(r); }

void PlanGoToSprite::Execute(CharacterSprite &sprite, PlanToken &token)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	int index = token.m_index;
	if (!token.m_state) {
		if (!token.m_first || token.m_first == XTSmartPtr<AlpoSprite *>(g_EmptySprite)) {
			if (!token.m_second || token.m_second == XTSmartPtr<AlpoSprite *>(g_EmptySprite)) {
				pet.m_goalManager->PlanFailure();
				return;
			}
			token.m_first = token.m_second;
		}
		token.m_state = 1;
		token.m_vars.m_90 = g_ShlGlobals->m_screen;
	}
	switch (token.m_step) {
	case 0:
		pet.ResetLocomoteVariables0();
		if (token.m_28 == 1) {
			pet.m_303c = 4;
			pet.m_locomote.m_mostTurn = 32;
		}
		pet.m_locomote.m_reach = token.m_2c;
		if (token.m_30 != -1)
			pet.m_locomote.m_0021 = token.m_30 != 0;
		pet.m_locomote.m_0021 = true;	// the original's: so the line before is for nothing
		pet.LocomoteToSprite1(token.m_first);
		break;
	case 1:
		if (pet.AmIHostChar() && pet.m_4b9a && !DoRectsMeet(pet.GetDrawRect(), g_ShlGlobals->m_screen)) {
			g_Oberon.m_0004->SetHostCharacterInfo(&pet);
			pet.SetShouldIBeDeleted(true);
			HWND window = g_DlgGlobals->m_24;
			if (window)
				PostMessageA(window, 0x85d, 0x84a50000, 0);
		}
		break;
	case 2:
		if (pet.AmIHostChar() && pet.m_4b9a && !DoRectsMeet(pet.GetDrawRect(), g_ShlGlobals->m_screen)) {
			g_Oberon.m_0004->SetHostCharacterInfo(&pet);
			pet.SetShouldIBeDeleted(true);
			HWND window = g_DlgGlobals->m_24;
			if (window)
				PostMessageA(window, 0x85d, 0x84a50000, 0);
		} else if (token.m_28 == -3) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)8);
			return;
		} else if (token.m_28 == -4) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)12);
			return;
		}
		break;
	case 4:
		pet.HandleRewarded(pet.m_goalManager->GetActiveGoalToken()->m_first, g_EmptySprite, true, false);
		pet.m_goalManager->PlanSuccess();
		return;
	case 8:
		pet.BounceToRotation1(PickFrom2(64, -64));
		break;
	case 10:
		pet.HandleRewarded(pet.m_goalManager->GetActiveGoalToken()->m_first, g_EmptySprite, true, false);
		pet.m_goalManager->PlanSuccess();
		return;
	case 12: {
		token.m_4c = 0;
		pet.ResetDockingVariables0();
		pet.m_fudgers[43].SetFudgerNow(100);
		XTPoint<int> point = pet.GetSpriteLocation1(token.m_first);
		point.x += rand2(10, 20);
		point.y += rand2(10, 20);
		if (pet.IsPointAboveHorizon1(point)) {
			pet.BounceToRotation1(AddAngles(pet.GetSpriteRotation1(token.m_first), 128));
			break;
		}
		pet.m_4ae4->SetDrawPoint(point);
		pet.m_3cb8 = pet.MapFromUBall((UBall)0x18);
		pet.BounceDockToSprite2(pet.m_4ae4, -1);
		break;
	}
	case 14:
		pet.HandleRewarded(pet.m_goalManager->GetActiveGoalToken()->m_first, g_EmptySprite, true, false);
		pet.m_goalManager->PlanSuccess();
		return;
	}
	if (index != token.m_index)
		return;
	if (pet.AmIHostChar() && pet.m_4b9a && token.IsStepRunning() && !(token.m_vars.m_90 == g_ShlGlobals->m_screen)) {
		pet.m_goalManager->PlanFailure();
		return;
	}
	if (token.IsStepDone()) {
		token.m_state = 5;
		pet.m_goalManager->UpdatePlan(token);
	} else if (token.IsStepFailed())
		pet.m_goalManager->PlanFailure();
}

PlanGroomCapturedSprite::PlanGroomCapturedSprite() : Plan((PetPlanName)-1, PetPlanNameStrings[36], 'DEF ')
{
}

PlanGroomCapturedSprite::PlanGroomCapturedSprite(const PlanGroomCapturedSprite &other) : Plan(other)
{
}

void PlanGroomCapturedSprite::Execute(CharacterSprite &sprite, PlanToken &token)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	int index = token.m_index;
	if (!token.m_state)
		token.m_state = 1;
	switch (token.m_step) {
	case 0:
		pet.PlayUAction4((UAction)0x5c, false, token.m_first, token.m_second, true);
		break;
	case 4:
		pet.LookAtSprite1(token.m_second);
		pet.PlayUAction4((UAction)0x195, false, token.m_first, token.m_second, true);
		break;
	case 8:
		pet.ResetPickUpVariables0();
		pet.PickUpSprite4(token.m_second, (UAction)0x5a, 0, false);
		break;
	case 12:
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

PlanGuardSprites::PlanGuardSprites() : Plan((PetPlanName)-1, PetPlanNameStrings[37], 'DEF ')
{
}

PlanGuardSprites::PlanGuardSprites(const PlanGuardSprites &other) : Plan(other)
{
}

void PlanGuardSprites::Execute(CharacterSprite &sprite, PlanToken &token)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	int index = token.m_index;
	if (!token.m_state)
		token.m_state = 1;
	switch (token.m_step) {
	case 0:
		pet.ResetLocomoteVariables0();
		pet.m_locomote.m_0015 = false;
		pet.LocomoteToPoint2(pet.m_internals.m_0b00.x, pet.m_internals.m_0b00.y);
		break;
	case 4:
		token.m_4c = 0;
		pet.PlayUAction4((UAction)0x1a4, false, token.m_first, pet.m_4ae4, true);
		break;
	case 6:
		if (PercentChance(50)) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)12);
			return;
		}
		break;
	case 8:
		token.m_4c = 0;
		pet.PlayUAction4((UAction)0x1a4, false, token.m_first, pet.m_4ae4, true);
		break;
	case 12:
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

PlanHairball::PlanHairball() : Plan((PetPlanName)-1, PetPlanNameStrings[38], 'DEF ')
{
}

PlanHairball::PlanHairball(const PlanHairball &other) : Plan(other)
{
}

void PlanHairball::Execute(CharacterSprite &sprite, PlanToken &token)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	int index = token.m_index;
	if (!token.m_state)
		token.m_state = 1;
	switch (token.m_step) {
	case 0: {
		pet.ResetLocomoteVariables0();
		pet.m_locomote.m_0014 = PercentChance(25);
		pet.m_locomote.m_lowest = -64;
		pet.m_locomote.m_highest = 64;
		const XTRect<int, long> &screen = g_ShlGlobals->m_screen;
		pet.LocomoteToPoint2(rand2(screen.left + 100, screen.right - 100), rand2(g_ShlGlobals->m_screen.top + 100, g_ShlGlobals->m_screen.bottom - 100));
		break;
	}
	case 4:
		token.m_4c = 0;
		pet.PlayUAction4((UAction)0x19a, false, token.m_first, token.m_second, true);
		break;
	case 8:
		if (PercentChance(10)) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)16);
			return;
		}
		token.m_4c = 0;
		pet.PlayUAction4((UAction)0x19b, false, token.m_first, token.m_second, true);
		break;
	case 12:
		pet.WaitAndWatchSprite3(token.m_first, (UAction)1, false);
		break;
	case 16:
		token.m_4c = 20;
		pet.PlayUAction4((UAction)0x194, false, token.m_first, token.m_second, true);
		break;
	case 20:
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

PlanHideBehindSprite::PlanHideBehindSprite() : Plan((PetPlanName)-1, PetPlanNameStrings[39], 'DEF ')
{
}

PlanHideBehindSprite::PlanHideBehindSprite(const PlanHideBehindSprite &other) : Plan(other)
{
}

void PlanHideBehindSprite::Execute(CharacterSprite &sprite, PlanToken &token)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	int index = token.m_index;
	if (!token.m_state) {
		token.m_state = 1;
		token.m_vars.m_60 = rand2(15, 30);
	}
	switch (token.m_step) {
	case 0:
		pet.ResetLocomoteVariables0();
		token.m_vars.m_b8 = pet.AmICatlike() ? PickFrom3(29, 27, 1) : 1;
		pet.m_locomote.m_7c = token.m_first;
		pet.m_locomote.m_gait = 8;
		pet.m_locomote.m_sound = (PetSoundType)(token.m_28 == 1 ? (pet.AmIDoglike() ? 33 : 22) : 22);
		pet.m_locomote.m_0019 = true;
		pet.m_internals.m_00f4 = g_Case;
		pet.m_3b70 = -30000;
		pet.m_locomote.m_area = (ScreenArea)2;
		pet.LocomoteToSprite1(pet.m_internals.m_00f4);
		pet.ResetStack((ResetType)1, 5);
		pet.PushUAction((UAction)0x60);
		break;
	case 1:
		if (token.m_40 > 1 && pet.m_locomote.m_sound == 33) {
			pet.m_locomote.m_sound = (PetSoundType)22;
			token.m_28 = 0;
		}
		break;
	case 4:
		token.m_4c = 0;
		pet.WaitAndWatchSprite3(token.m_first, (UAction)token.m_vars.m_b8, false);
		break;
	case 5:
		if (!pet.AmIOverlappingWithSprite1(pet.m_internals.m_00f4)) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)0);
			return;
		}
		break;
	case 8:
		if (token.m_3c >= token.m_vars.m_60) {
			pet.HandleRewarded(pet.m_goalManager->GetActiveGoalToken()->m_first, g_EmptySprite, true, false);
			pet.m_goalManager->PlanSuccess();
			return;
		}
		pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)4);
		return;
	}
	if (index != token.m_index)
		return;
	if (token.IsStepRunning()) {
		if (pet.IsSpriteInContainer1(token.m_first)) {
			pet.HandleRewarded(pet.m_goalManager->GetActiveGoalToken()->m_first, g_EmptySprite, true, false);
			pet.m_goalManager->PlanSuccess();
			return;
		}
		if (token.m_first->m_3b70 == -30000) {
			pet.m_goalManager->PlanFailure();
			return;
		}
	}
	if (token.IsStepDone()) {
		token.m_state = 5;
		pet.m_goalManager->UpdatePlan(token);
	} else if (token.IsStepFailed())
		pet.m_goalManager->PlanFailure();
}

PlanHoardSprites::PlanHoardSprites() : Plan((PetPlanName)-1, PetPlanNameStrings[40], 'DEF ')
{
}

PlanHoardSprites::PlanHoardSprites(const PlanHoardSprites &other) : Plan(other)
{
}

void PlanHoardSprites::Execute(CharacterSprite &sprite, PlanToken &token)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	int index = token.m_index;
	if (!token.m_state) {
		token.m_state = 1;
		pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)4);
		return;
	}
	switch (token.m_step) {
	case 4:
		pet.ResetLocomoteVariables0();
		pet.m_locomote.m_0015 = false;
		pet.LocomoteToPoint2(pet.m_internals.m_0b00.x, pet.m_internals.m_0b00.y);
		break;
	case 5:
		if (pet.GetSpriteHoldingSprite1(token.m_first) != &pet) {
			pet.m_goalManager->PlanFailure();
			return;
		}
		break;
	case 8:
		token.m_4c = 4;
		pet.DropSprite2((UAction)0x4e, 0);
		break;
	case 12:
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

PlanInBasket::PlanInBasket() : Plan((PetPlanName)-1, PetPlanNameStrings[41], 'DEF ')
{
}

PlanInBasket::PlanInBasket(const PlanInBasket &other) : Plan(other)
{
}

void PlanInBasket::Execute(CharacterSprite &sprite, PlanToken &token)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	int index = token.m_index;
	if (!token.m_state) {
		token.m_state = 1;
		token.m_vars.m_6c = pet.IsSpriteInThisContainer2(&pet, token.m_first);
		if (token.m_vars.m_6c) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)8);
			return;
		}
		if (pet.GetSpriteHoldingSprite1(token.m_first)) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)4);
			return;
		}
	}
	switch (token.m_step) {
	case 0:
		pet.WaitAndWatchSprite3(token.m_first, (UAction)1, false);
		break;
	case 2:
		if (pet.GetSpriteHoldingSprite1(token.m_first)) {
			if (token.m_40 > 10) {
				pet.m_goalManager->PlanFailure();
				return;
			}
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)0);
			return;
		}
		break;
	case 4: {
		pet.ResetLocomoteVariables0();
		XTPoint<int> point = pet.GetSpriteLocation1(token.m_first);
		pet.m_locomote.m_mostTurn = 128;
		point.y -= 200;
		pet.m_locomote.m_7c = token.m_first;
		pet.LocomoteToPoint2(point.x, point.y);
		if (index != token.m_index)
			return;
		pet.LookAtSprite1(token.m_first);
		break;
	}
	case 8:
		pet.InBasket3(token.m_first, !token.m_vars.m_6c, token.m_28 == 1);
		break;
	case 12:
		pet.HandleRewarded(pet.m_goalManager->GetActiveGoalToken()->m_first, g_EmptySprite, true, false);
		pet.m_goalManager->PlanSuccess();
		return;
	}
	if (index != token.m_index)
		return;
	if (token.m_step % 4 == 1) {
		if (pet.IsSpriteInContainer1(token.m_first)) {
			pet.m_goalManager->PlanFailure();
			return;
		}
		if (pet.GetSpriteHoldingSprite1(token.m_first) && token.m_step >= 4 && token.m_step < 8) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)0);
			return;
		}
	}
	if (token.m_step % 4 == 2) {
		token.m_state = 5;
		pet.m_goalManager->UpdatePlan(token);
	} else if (token.m_step % 4 == 3)
		pet.m_goalManager->PlanFailure();
}

PlanInsanity::PlanInsanity() : Plan((PetPlanName)-1, PetPlanNameStrings[42], 'DEF ')
{
}

PlanInsanity::PlanInsanity(const PlanInsanity &other) : Plan(other)
{
}

void PlanInsanity::Execute(CharacterSprite &sprite, PlanToken &token)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	int index = token.m_index;
	if (!token.m_state) {
		token.m_vars.m_6c = false;
		token.m_state = 1;
		if (token.m_30 == 1) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)32);
			return;
		}
		if (PercentChance(50) && !token.m_vars.m_6c) {
			token.m_vars.m_6c = true;
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)16);
			return;
		}
	}
	switch (token.m_step) {
	case 0:
		pet.PlayUAction4((UAction)0x1e6, false, token.m_first, token.m_second, true);
		break;
	case 4:
		pet.HandleRewarded(pet.m_goalManager->GetActiveGoalToken()->m_first, g_EmptySprite, true, false);
		pet.m_goalManager->PlanSuccess();
		return;
	case 16: {
		if (PercentChance(20))
			token.m_vars.m_6c = false;
		const XTRect<int, long> &screen = g_ShlGlobals->m_screen;
		pet.LocomoteToPoint2(rand2(Width(screen) / 2 + g_ShlGlobals->m_screen.left - 100, Width(g_ShlGlobals->m_screen) / 2 + screen.left + 100), rand2(Height(screen) / 2 + g_ShlGlobals->m_screen.top - 100, Height(g_ShlGlobals->m_screen) / 2 + g_ShlGlobals->m_screen.top + 100));
		break;
	}
	case 17:
		if (token.m_40 > 7) {
			pet.HandleRewarded(pet.m_goalManager->GetActiveGoalToken()->m_first, g_EmptySprite, true, false);
			pet.m_goalManager->PlanSuccess();
			return;
		}
		break;
	case 20:
		pet.PlayUAction4((UAction)0x1f7, false, token.m_first, token.m_second, true);
		break;
	case 24: {
		if (PercentChance(40))
			token.m_vars.m_6c = false;
		const XTRect<int, long> &screen = g_ShlGlobals->m_screen;
		pet.LocomoteToPoint2(rand2(Width(screen) / 2 + g_ShlGlobals->m_screen.left - 100, Width(g_ShlGlobals->m_screen) / 2 + screen.left + 100), rand2(Height(screen) / 2 + g_ShlGlobals->m_screen.top - 100, Height(g_ShlGlobals->m_screen) / 2 + g_ShlGlobals->m_screen.top + 100));
		break;
	}
	case 28: {
		token.m_vars.m_6c = false;
		const XTRect<int, long> &screen = g_ShlGlobals->m_screen;
		pet.LocomoteToPoint2(rand2(Width(screen) / 2 + screen.left - 100, Width(screen) / 2 + screen.left + 100), rand2(Height(screen) / 2 + g_ShlGlobals->m_screen.top - 100, Height(g_ShlGlobals->m_screen) / 2 + g_ShlGlobals->m_screen.top + 100));
		break;
	}
	case 32:
		pet.PlayUAction4((UAction)0x1e5, false, token.m_first, token.m_second, true);
		break;
	}
	if (index != token.m_index)
		return;
	if (token.m_step % 4 == 2) {
		if (token.m_step > 16 && !token.m_vars.m_6c && token.m_30 == 0) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)4);
			return;
		}
		if (token.m_step >= 28) {
			pet.HandleRewarded(pet.m_goalManager->GetActiveGoalToken()->m_first, g_EmptySprite, true, false);
			pet.m_goalManager->PlanSuccess();
			return;
		}
		token.m_state = 5;
		pet.m_goalManager->UpdatePlan(token);
	} else if (token.m_step % 4 == 3)
		pet.m_goalManager->PlanFailure();
}

PlanInvestigateSprite::PlanInvestigateSprite() : Plan((PetPlanName)-1, PetPlanNameStrings[43], 'DEF ')
{
}

PlanInvestigateSprite::PlanInvestigateSprite(const PlanInvestigateSprite &other) : Plan(other)
{
}

void PlanInvestigateSprite::Execute(CharacterSprite &sprite, PlanToken &token)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	int index = token.m_index;
	if (!token.m_state) {
		token.m_state = 1;
		if (!token.m_first) {
			pet.m_goalManager->PlanFailure();
			return;
		}
		if (token.m_first->GetAdjValue((EAdj)2) == 18 || token.m_first->GetAdjValue((EAdj)2) == 35 || token.m_first->GetAdjValue((EAdj)2) == 11) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)20);
			return;
		}
		token.m_vars.m_tries = 0;
	}
	switch (token.m_step) {
	case 0:
		pet.ResetLocomoteVariables0();
		pet.m_locomote.m_mostTurn = 32;
		pet.m_locomote.m_0014 = true;
		pet.m_locomote.m_reach = pet.m_internals.m_0000 * 2;
		pet.m_locomote.m_0021 = true;
		pet.LocomoteToSprite1(token.m_first);
		break;
	case 1:
		if (token.m_40 > 15 && pet.IsThisAMouse(token.m_first)) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)20);
			return;
		}
		break;
	case 2:
		if (token.m_first == g_CursorSprite) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)24);
			return;
		}
		break;
	case 4:
		if (PercentChance(pet.MapTraitToRange((BehaviorTrait)3, 0, 50)) && token.m_first->GetAdjValue((EAdj)8) < 100 && !token.m_first->GetRooted() && !pet.GetSpriteHoldingSprite1(token.m_first)) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)8);
			return;
		}
		token.m_4c = 0;
		pet.WaitAndWatchSprite3(token.m_first, PercentChance(pet.MapTraitToRange((BehaviorTrait)3, 75, 25)) ? (UAction)0x1de : (UAction)0x1dd, true);
		break;
	case 5:
		if (pet.IsLocomotionTargetReached(token.m_first) != true) {
			pet.ResetStack((ResetType)0, 5);
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)0);
			return;
		}
		break;
	case 6:
		if (PercentChance(50) || pet.GetSpriteHoldingSprite1(token.m_first) || token.m_first->GetRooted()) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)20);
			return;
		}
		break;
	case 8:
		pet.ResetLocomoteVariables0();
		pet.m_locomote.m_headTrack = (HeadTrackMode)1;
		pet.m_locomote.m_mostTurn = 32;
		pet.m_locomote.m_0015 = false;
		pet.LocomoteToSprite1(token.m_first);
		break;
	case 9:
		if (token.m_40 > 15 && pet.IsThisAMouse(token.m_first)) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)20);
			return;
		}
		break;
	case 10:
		if (!pet.CanIPounce() || token.m_first->GetAdjValue((EAdj)8) == 100) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)20);
			return;
		}
		break;
	case 12:
		token.m_4c = 0;
		if (pet.GetSpriteHoldingSprite1(token.m_first)) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)0);
			return;
		}
		pet.ResetDockingVariables0();
		pet.PounceOnSprite1(token.m_first);
		break;
	case 15:
		pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)8);
		return;
	case 16:
		token.m_4c = 0;
		pet.PlayUAction4((UAction)0x9a, false, token.m_first, token.m_second, true);
		break;
	case 17:
		if (!pet.AmIAttachedToSprite1(token.m_first)) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)20);
			return;
		}
		break;
	case 20:
		pet.GetPersonality()->LearnAboutSprite(XTSmartPtr<AlpoSprite *>(token.m_first));
		pet.PushEvent((EventName)0x15, token.m_first, g_EmptySprite);
		pet.HandleRewarded(pet.m_goalManager->GetActiveGoalToken()->m_first, g_EmptySprite, true, false);
		pet.m_goalManager->PlanSuccess();
		return;
	case 24:
		token.m_first = g_CursorSprite;
		pet.ResetLocomoteVariables0();
		pet.m_locomote.m_mostTurn = 64;
		pet.LocomoteToSprite1(token.m_first);
		break;
	case 26:
		token.m_vars.m_70 = pet.GetSpriteLocation1(token.m_first);
		break;
	case 28:
		token.m_4c = 24;
		pet.LookForward();
		pet.EyeTrackSprite1(token.m_first);
		pet.ResetDockingVariables0();
		pet.m_3cb8 = pet.MapFromUBall((UBall)10);
		pet.m_3c88 = pet.GetSpriteRotation1(&pet);
		if (pet.m_3c88 < -64)
			pet.m_3c88 = -64;
		if (pet.m_3c88 > 64)
			pet.m_3c88 = 64;
		pet.BounceDockToSprite2(token.m_first, -1);
		break;
	case 29:
		if (token.m_vars.m_70 != pet.GetSpriteLocation1(token.m_first)) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)20);
			return;
		}
		break;
	case 31:
		if (token.m_40 > 10)
			pet.m_goalManager->PlanFailure();
		else
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)28);
		return;
	case 32:
		if (++token.m_vars.m_tries > 1) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)20);
			return;
		}
		pet.LookForward();
		pet.EyeTrackSprite1(token.m_first);
		pet.PlayUAction4((UAction)0x182, false, token.m_first, token.m_first, true);
		break;
	case 33:
		if (token.m_vars.m_70 != pet.GetSpriteLocation1(token.m_first)) {
			pet.ResetStack((ResetType)0, 5);
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)24);
			return;
		}
		break;
	case 34:
		if (token.m_40 >= 10 && !PercentChance(50))
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)20);
		else
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)32);
		return;
	}
	if (index != token.m_index)
		return;
	if (token.m_step % 4 == 1) {
		if (token.m_first != g_CursorSprite && pet.IsSpriteInContainer1(token.m_first) && !token.m_first->GetRooted()) {
			pet.m_goalManager->PlanFailure();
			return;
		}
		if (token.m_3c >= 30 && (token.m_step == 0 || token.m_step == 24)) {	// the original's: never so here
			pet.m_goalManager->PlanFailure();
			return;
		}
	}
	if (token.m_step % 4 == 2) {
		token.m_state = 5;
		pet.m_goalManager->UpdatePlan(token);
	} else if (token.m_step % 4 == 3)
		pet.m_goalManager->PlanFailure();
}

PlanJumpThroughHoop::PlanJumpThroughHoop() : Plan((PetPlanName)-1, PetPlanNameStrings[44], 'DEF ')
{
}

PlanJumpThroughHoop::PlanJumpThroughHoop(const PlanJumpThroughHoop &other) : Plan(other)
{
}

void PlanJumpThroughHoop::Execute(CharacterSprite &sprite, PlanToken &token)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	int index = token.m_index;
	if (!token.m_state) {
		token.m_vars.m_tries = 0;
		token.m_state = 1;
	}
	switch (token.m_step) {
	case 0:
		pet.ResetLocomoteVariables0();
		pet.m_locomote.m_mostTurn = 64;
		pet.m_locomote.m_reach = pet.m_internals.m_0000 / 2;
		pet.LocomoteToSprite1(token.m_first);
		break;
	case 2:
		token.m_vars.m_70 = pet.GetSpriteLocation1(token.m_first);
		break;
	case 4: {
		token.m_4c = 0;
		pet.LookForward();
		pet.EyeTrackSprite1(token.m_first);
		pet.ResetDockingVariables0();
		pet.m_fudgers[43].SetFudgerNow(100);
		if (pet.GetSpriteRotation1(&pet) <= 0) {
			pet.m_3c88 = rand2(-10, 10) - 64;
			pet.m_3cb8 = pet.MapFromUBall((UBall)0x16);
		} else {
			pet.m_3c88 = rand2(-10, 10) + 64;
			pet.m_3cb8 = pet.MapFromUBall((UBall)10);
		}
		XTPoint<int> point = pet.GetSpriteLocation1(token.m_first);
		point.y += 25;
		pet.m_4ae4->SetDrawPoint(point);
		pet.BounceDockToSprite2(pet.m_4ae4, -1);
		break;
	}
	case 5:
		if (token.m_vars.m_70 != pet.GetSpriteLocation1(token.m_first)) {
			if (token.m_vars.m_tries <= 2 && !PercentChance(70)) {
				token.m_vars.m_tries++;
				pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)0);
			} else
				pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)16);
			return;
		}
		break;
	case 7:
		if (token.m_40 > 10)
			pet.m_goalManager->PlanFailure();
		else
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)4);
		return;
	case 8:
		token.m_vars.m_tries = 0;
		if (pet.m_3c88 == 64)
			pet.SetDepth(token.m_first, 2);
		else
			pet.SetDepth(token.m_first, 1);
		pet.m_3b7c = true;
		pet.PlayUAction4((UAction)0x20e, false, token.m_first, token.m_second, true);
		break;
	case 9:
		if (++token.m_vars.m_tries > 2) {
			if (pet.m_3c88 == 64)
				pet.SetDepth(token.m_first, 1);
			else
				pet.SetDepth(token.m_first, 2);
			pet.m_3b7c = true;
		}
		break;
	case 12:
		pet.HandleRewarded(pet.m_goalManager->GetActiveGoalToken()->m_first, g_EmptySprite, true, false);
		pet.m_goalManager->PlanSuccess();
		return;
	case 16:
		pet.m_goalManager->PlanFailure();
		return;
	}
	if (index != token.m_index)
		return;
	if (token.m_step % 4 == 1 && !pet.IsSpriteBeingHeldByCursor1(token.m_first)) {
		pet.m_goalManager->PlanFailure();
		return;
	}
	if (token.m_step % 4 == 2) {
		token.m_state = 5;
		pet.m_goalManager->UpdatePlan(token);
	} else if (token.m_step % 4 == 3)
		pet.m_goalManager->PlanFailure();
}

PlanJumpToCeiling::PlanJumpToCeiling() : Plan((PetPlanName)-1, PetPlanNameStrings[45], 'DEF ')
{
}

PlanJumpToCeiling::PlanJumpToCeiling(const PlanJumpToCeiling &other) : Plan(other)
{
}

void PlanJumpToCeiling::Execute(CharacterSprite &sprite, PlanToken &token)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	int index = token.m_index;
	if (!token.m_state)
		token.m_state = 1;
	switch (token.m_step) {
	case 0:
		pet.JumpToCeiling1(token.m_first);
		break;
	case 4:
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

PlanLeanOnLedge::PlanLeanOnLedge() : Plan((PetPlanName)-1, PetPlanNameStrings[46], 'DEF ')
{
}

PlanLeanOnLedge::PlanLeanOnLedge(const PlanLeanOnLedge &other) : Plan(other)
{
}

void PlanLeanOnLedge::Execute(CharacterSprite &, PlanToken &)
{
}

PlanLonely::PlanLonely() : Plan((PetPlanName)-1, PetPlanNameStrings[47], 'DEF ')
{
}

PlanLonely::PlanLonely(const PlanLonely &other) : Plan(other)
{
}

void PlanLonely::Execute(CharacterSprite &sprite, PlanToken &token)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	int index = token.m_index;
	if (!token.m_state) {
		token.m_state = 1;
		token.m_vars.m_tries = 0;
		XTSmartPtr<CharacterSprite *> other;
		if (pet.GetOtherSuitablePet(other, (EChrz)-1))
			pet.m_4bb0 = other;
		else
			pet.m_4bb0 = 0;
	}
	switch (token.m_step) {
	case 0: {
		int rotation = rand2(-10, 10);
		int turn = rotation - pet.GetSpriteRotation1(&pet);
		if ((turn < 0 ? -turn : turn) < 25) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)4);
			return;
		}
		pet.BounceToRotation1(rotation);
		pet.LookForward();
		break;
	}
	case 3:
		if (token.m_40 > 10) {
			pet.m_goalManager->PlanFailure();
			return;
		}
		pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)0);
		return;
	case 4:
		pet.PlayUAction4((UAction)0x1f6, false, token.m_first, token.m_second, true);
		pet.EyesSad();
		break;
	case 5:
		if (g_CursorSprite->m_3cc4 < 10) {
			token.m_first = g_CursorSprite;
			pet.ResetStack((ResetType)1, 5);
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)8);
			return;
		}
		if (!pet.m_4bb0) {
			XTSmartPtr<CharacterSprite *> other;
			if (pet.GetOtherSuitablePet(other, (EChrz)-1)) {
				token.m_first = other;
				pet.ResetStack((ResetType)1, 5);
				pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)8);
				return;
			}
		}
		break;
	case 6:
		if (++token.m_vars.m_tries >= 3 && !PercentChance(75)) {
			pet.m_goalManager->PlanFailure();
			return;
		}
		pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)4);
		return;
	case 8:
		pet.PlayUAction4((UAction)0x1f9, false, token.m_first, token.m_second, true);
		if (token.m_first == g_CursorSprite) {
			pet.LookAtUser();
			pet.EyesNormal();
		} else {
			if (index != token.m_index)
				return;
			pet.LookAtSprite1(token.m_first);
			pet.EyesNormal();
		}
		break;
	case 12:
		pet.m_goalManager->GetActiveGoalToken()->m_first = token.m_first;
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

PlanLookAroundAtToys::PlanLookAroundAtToys() : Plan((PetPlanName)-1, PetPlanNameStrings[48], 'DEF ')
{
}

PlanLookAroundAtToys::PlanLookAroundAtToys(const PlanLookAroundAtToys &other) : Plan(other)
{
}

void PlanLookAroundAtToys::Execute(CharacterSprite &sprite, PlanToken &token)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	int index = token.m_index;
	if (!token.m_state)
		token.m_state = 1;
	switch (token.m_step) {
	case 0:
		pet.LookAroundAtToys1((UAction)1);
		break;
	case 4:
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

PlanLookAtLover::PlanLookAtLover() : Plan((PetPlanName)-1, PetPlanNameStrings[49], 'DEF ')
{
}

PlanLookAtLover::PlanLookAtLover(const PlanLookAtLover &other) : Plan(other)
{
}

void PlanLookAtLover::Execute(CharacterSprite &sprite, PlanToken &token)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	int index = token.m_index;
	if (!token.m_state) {
		token.m_state = 1;
		if (token.m_28 == 1) {
			GoalManager *manager = ((PetSprite *)&*token.m_second)->m_goalManager;
			GoalToken *goal = pet.m_goalManager->GetActiveGoalToken();
			manager->AddGoal(GoalToken(0x35, goal->m_38, &pet, &pet, 0, 0, 0));
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)8);
			return;
		}
	}
	switch (token.m_step) {
	case 0:
		pet.LookAtSprite1(token.m_second);
		pet.PlayUAction4((UAction)0x1d6, false, token.m_second, token.m_second, true);
		break;
	case 4:
		pet.HandleRewarded(pet.m_goalManager->GetActiveGoalToken()->m_first, g_EmptySprite, true, false);
		pet.m_goalManager->PlanSuccess();
		return;
	case 8:
		token.m_4c = 0;
		pet.WaitAndWatchSprite3(token.m_second, (UAction)PickFrom2(0x1b, 1), true);
		break;
	case 9:
		if (((PetSprite *)&*token.m_second)->m_goalManager->GetActiveGoalToken()->m_plan.m_index == token.m_index) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)0);
			return;
		}
		if (token.m_40 > 4) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)12);
			return;
		}
		break;
	case 12:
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

PlanLureMouse::PlanLureMouse() : Plan((PetPlanName)-1, PetPlanNameStrings[50], 'DEF ')
{
}

PlanLureMouse::PlanLureMouse(const PlanLureMouse &other) : Plan(other)
{
}

void PlanLureMouse::Execute(CharacterSprite &sprite, PlanToken &token)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	int index = token.m_index;
	if (!token.m_state) {
		token.m_state = 1;
		if (token.m_28 == 1) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)4);
			return;
		}
	}
	switch (token.m_step) {
	case 0:
		if (!pet.PutUtilityAtMouseHole()) {
			pet.m_goalManager->PlanFailure();
			return;
		}
		pet.PlayUAction4((UAction)0x92, false, token.m_first, pet.m_4ae4, true);
		break;
	case 2:
		pet.HandleRewarded(pet.m_goalManager->GetActiveGoalToken()->m_first, g_EmptySprite, true, false);
		pet.m_goalManager->PlanSuccess();
		return;
	case 4:
		if (g_ShlGlobals->m_coverMouseHole) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)56);
			return;
		}
		if (!pet.GetPointNearMouseHole(&token.m_vars.m_70) || !pet.PutUtilityAtMouseHole()) {
			pet.m_goalManager->PlanFailure();
			return;
		}
		token.m_vars.m_78 = pet.m_4ae4->GetDrawPoint();
		pet.ResetLocomoteVariables0();
		pet.m_locomote.m_7c = pet.m_4ae4;
		pet.m_locomote.m_0015 = false;
		if (token.m_vars.m_70.x < pet.m_4ae4->GetDrawPoint().x) {
			pet.m_locomote.m_lowest = -96;
			pet.m_locomote.m_highest = -32;
		} else {
			pet.m_locomote.m_lowest = 32;
			pet.m_locomote.m_highest = 96;
		}
		pet.LocomoteToPoint2(token.m_vars.m_70.x, token.m_vars.m_70.y);
		pet.EyesMean();
		break;
	case 5:
		if (pet.GetSpriteHoldingSprite1(token.m_first) != &pet) {
			pet.m_goalManager->PlanFailure();
			return;
		}
		break;
	case 8:
		token.m_4c = 0;
		pet.PlayUAction4((UAction)0x93, false, token.m_first, token.m_second, true);
		break;
	case 9:
		if (pet.GetSpriteHoldingSprite1(token.m_first) != &pet) {
			pet.m_goalManager->PlanFailure();
			return;
		}
		break;
	case 12:
		token.m_4c = 0;
		pet.m_4ae4->SetDrawPoint(token.m_vars.m_78);
		pet.ResetLocomoteVariables0();
		pet.m_locomote.m_0015 = false;
		pet.m_locomote.m_mostTurn = 64;
		pet.m_locomote.m_gait = 6;
		pet.m_locomote.m_reach = pet.m_internals.m_0000 / 3;
		pet.LocomoteToSprite1(pet.m_4ae4);
		break;
	case 13:
		if (pet.GetSpriteHoldingSprite1(token.m_first) != &pet) {
			pet.m_goalManager->PlanFailure();
			return;
		}
		break;
	case 16:
		token.m_4c = 0;
		token.m_vars.m_tries = 0;
		pet.DropSprite2((UAction)0x4e, 0);
		break;
	case 20:
		token.m_4c = 0;
		pet.PlayUAction4((UAction)7, false, token.m_first, token.m_second, true);
		break;
	case 22: {
		bool there = token.m_vars.m_70.x < pet.m_4ae4->GetDrawPoint().x ? pet.GetSpriteDrawRect1(&pet).left <= token.m_vars.m_70.x : pet.GetSpriteDrawRect1(&pet).right >= token.m_vars.m_70.x;
		if (!there && ++token.m_vars.m_tries < 4) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)20);
			return;
		}
		break;
	}
	case 24:
		token.m_4c = 0;
		pet.PlayUAction4((UAction)0x95, false, token.m_first, token.m_second, true);
		break;
	case 25:
		if (pet.AreAnyMiceOut(false)) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)28);
			return;
		}
		break;
	case 26:
		if (token.m_40 < pet.MapBiorhythmToRange((PetBiorhythm)1, 45, 15))
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)24);
		else
			pet.m_goalManager->PlanFailure();
		return;
	case 28:
		token.m_4c = 0;
		pet.PlayUAction4((UAction)0x1c, false, token.m_first, token.m_second, true);
		break;
	case 30:
		pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)28);
		return;
	case 32:
		pet.HandleRewarded(pet.m_goalManager->GetActiveGoalToken()->m_first, g_EmptySprite, true, false);
		pet.m_goalManager->PlanSuccess();
		return;
	case 56:
		token.m_4c = 0;
		pet.m_4ae4->SetDrawPoint(token.m_vars.m_78);
		pet.ResetLocomoteVariables0();
		pet.m_locomote.m_0015 = false;
		pet.m_locomote.m_mostTurn = 64;
		pet.LocomoteToSprite1(pet.m_4ae4);
		break;
	case 60:
		token.m_4c = 0;
		pet.PlayUAction4((UAction)0x94, false, pet.m_4ae4, token.m_second, true);
		break;
	case 64:
		pet.m_goalManager->PlanFailure();
		return;
	}
	if (index != token.m_index)
		return;
	if (token.m_step % 4 == 1) {
		pet.m_4ae4->SetDrawPoint(token.m_vars.m_78);
		if (pet.AreAnyMiceOut(true)) {
			pet.HandleRewarded(pet.m_goalManager->GetActiveGoalToken()->m_first, g_EmptySprite, true, false);
			pet.m_goalManager->PlanSuccess();
			return;
		}
	}
	if (token.m_step % 4 == 2) {
		token.m_state = 5;
		pet.m_goalManager->UpdatePlan(token);
	} else if (token.m_step % 4 == 3)
		pet.m_goalManager->PlanFailure();
}

PlanMaltoscript::PlanMaltoscript() : Plan((PetPlanName)-1, PetPlanNameStrings[51], 'DEF ')
{
}

PlanMaltoscript::PlanMaltoscript(const PlanMaltoscript &other) : Plan(other)
{
}

void PlanMaltoscript::Execute(CharacterSprite &sprite, PlanToken &token)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	int index = token.m_index;
	if (!token.m_state)
		token.m_state = 1;
	switch (token.m_step) {
	case 0:
		pet.PlayMaltoUAction4((UAction)token.m_28, (UAction)token.m_2c, token.m_30 != 0, token.m_second);
		break;
	case 4:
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

PlanMarkTerritory::PlanMarkTerritory() : Plan((PetPlanName)-1, PetPlanNameStrings[52], 'DEF ')
{
}

PlanMarkTerritory::PlanMarkTerritory(const PlanMarkTerritory &other) : Plan(other)
{
}

void PlanMarkTerritory::Execute(CharacterSprite &sprite, PlanToken &token)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	int index = token.m_index;
	if (!token.m_state) {
		token.m_state = 1;
		if (!pet.GetStrongestTerritoryMarking(&token.m_vars.m_78)) {
			if (Width(g_ShlGlobals->m_screen) >= 200 && Height(g_ShlGlobals->m_screen) >= 200) {
				token.m_vars.m_78.x = rand2(100, Width(g_ShlGlobals->m_screen) - 100);
				token.m_vars.m_78.y = rand2(100, Height(g_ShlGlobals->m_screen) - 100);
			} else {
				token.m_vars.m_78.x = Width(g_ShlGlobals->m_screen) / 2 + g_ShlGlobals->m_screen.left;
				token.m_vars.m_78.y = Height(g_ShlGlobals->m_screen) / 2 + g_ShlGlobals->m_screen.top;
			}
		}
	}
	switch (token.m_step) {
	case 0:
		pet.ResetLocomoteVariables0();
		pet.m_locomote.m_0014 = PercentChance(25);
		pet.m_locomote.m_gait = 4;
		pet.m_locomote.m_0015 = false;
		pet.LookForward();
		pet.LocomoteToPoint2(token.m_vars.m_78.x, token.m_vars.m_78.y);
		break;
	case 4:
		token.m_44 = 0;
		token.m_vars.m_64 = rand2(1, 10);
		pet.ResetLocomoteVariables0();
		pet.m_locomote.m_gait = 4;
		pet.m_locomote.m_0015 = false;
		pet.m_locomote.m_topSpeed = -1;
		pet.LocomoteToPoint2(token.m_vars.m_78.x, token.m_vars.m_78.y);
		break;
	case 5:
		if (token.m_3c >= token.m_vars.m_64) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)8);
			return;
		}
		break;
	case 8:
		pet.SetTerritoryMarking(pet.GetSpriteLocation1(&pet), 100);
		pet.PlayUAction4((UAction)0x1a1, true, token.m_first, token.m_second, true);
		break;
	case 12:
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

PlanMate::PlanMate() : Plan((PetPlanName)-1, PetPlanNameStrings[53], 'DEF ')
{
}

PlanMate::PlanMate(const PlanMate &other) : Plan(other)
{
}

void PlanMate::Execute(CharacterSprite &sprite, PlanToken &token)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	int index = token.m_index;
	if (!token.m_state) {
		token.m_state = 1;
		if (token.m_28 == 1) {
			GoalManager *manager = ((PetSprite *)&*token.m_second)->m_goalManager;
			GoalToken *goal = pet.m_goalManager->GetActiveGoalToken();
			manager->AddGoal(GoalToken(0x39, goal->m_38, &pet, &pet, 0, 0, 0));
		} else {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)52);
			return;
		}
	}
	switch (token.m_step) {
	case 0:
		if (pet.AmIHostChar() || ((PetSprite *)&*token.m_second)->AmIHostChar() || (!pet.GetIsCatz() && !pet.GetIsDogz())) {
			token.m_second->ResetStack((ResetType)0, 5);
			pet.m_goalManager->PlanFailure();
			return;
		}
		pet.DetachSprites(-1, 0x29a);
		pet.ResetLocomoteVariables0();
		pet.m_locomote.m_reach = pet.m_internals.m_0000 / 2;
		pet.m_locomote.m_0015 = false;
		XTPoint<int> point;
		point.x = Width(g_ShlGlobals->m_screen) / 2 + g_ShlGlobals->m_screen.left;
		int horizon;
		horizon = g_Oberon.m_0004->GetHorizonAt(point);
		point.y = (Height(g_ShlGlobals->m_screen) / 2 + g_ShlGlobals->m_screen.top - horizon) / 2 + horizon;
		pet.m_4ba4 = PickFrom2(64, -64);
		pet.m_locomote.m_lowest = 64;
		pet.m_locomote.m_highest = -64;
		pet.m_4ae4->SetDrawPoint(point);
		pet.LocomoteToPoint2(point.x, point.y);
		break;
	case 1:
		if (token.m_40 > 10) {
			pet.m_goalManager->PlanFailure();
			return;
		}
		break;
	case 4: {
		int turn = NormalizeAngleFunc(pet.GetSpriteRotation1(&pet) - pet.m_4ba4);
		if ((turn < 0 ? -turn : turn) > 20)
			pet.BounceToRotation1(turn);
		else {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)8);
			return;
		}
		break;
	}
	case 8:
		pet.WaitAndWatchSprite3(token.m_second, (UAction)0x1d7, true);
		break;
	case 9: {
		GoalToken *goal = ((PetSprite *)&*token.m_second)->m_goalManager->GetActiveGoalToken();
		if (goal->m_plan.m_index == token.m_index && goal->m_plan.m_step >= 8 && goal->m_plan.m_step < 20) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)12);
			return;
		}
		if (token.m_40 > 20) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)15);
			return;
		}
		break;
	}
	case 10:
		pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)8);
		return;
	case 12:
		pet.PlayMaltoUAction4((UAction)0x14f, (UAction)0x150, false, token.m_second);
		break;
	case 15:
		token.m_second->ResetStack((ResetType)0, 5);
		pet.m_goalManager->PlanFailure();
		return;
	case 16:
		if (token.m_28 == 1) {
			token.m_vars.m_6c = true;
			pet.m_4ba4 = PickFrom2(64, -64);
			((PetSprite *)&*token.m_second)->m_4ba4 = -pet.m_4ba4;
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)24);
			return;
		}
		break;
	case 20:
		pet.WaitAndWatchSprite3(token.m_second, (UAction)0x1d8, true);
		break;
	case 21: {
		GoalToken *goal = ((PetSprite *)&*token.m_second)->m_goalManager->GetActiveGoalToken();
		if (goal->m_plan.m_index == token.m_index && goal->m_plan.m_step >= 36) {
			token.m_vars.m_6c = true;
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)24);
			return;
		}
		break;
	}
	case 22:
		pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)20);
		return;
	case 24: {
		pet.ResetLocomoteVariables0();
		pet.m_locomote.m_mostTurn = 32;
		pet.m_locomote.m_reach = pet.m_internals.m_0000 / 2;
		if (PercentChance(50))
			pet.m_locomote.m_sound = (PetSoundType)5;
		pet.m_locomote.m_7c = token.m_second;
		XTPoint<int> point2;
		point2.x = Width(g_ShlGlobals->m_screen) / 2 + g_ShlGlobals->m_screen.left;
		int horizon = g_Oberon.m_0004->GetHorizonAt(point2);
		point2.y = (Height(g_ShlGlobals->m_screen) / 2 + g_ShlGlobals->m_screen.top - horizon) / 2 + horizon;
		pet.m_locomote.m_reach = pet.m_internals.m_0000 / 2;
		pet.LocomoteToPoint2(point2.x, point2.y);
		break;
	}
	case 28: {
		int rotation = pet.m_4ba4;
		int turn = pet.GetSpriteRotation1(&pet) - rotation;
		if ((turn < 0 ? -turn : turn) > 20)
			pet.BounceToRotation1(rotation);
		break;
	}
	case 30:
		pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)40);
		return;
	case 40:
		if (token.m_28 == 1)
			pet.WaitAndWatchSprite3(token.m_second, (UAction)0x1d8, true);
		else {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)44);
			return;
		}
		break;
	case 41: {
		GoalToken *goal = ((PetSprite *)&*token.m_second)->m_goalManager->GetActiveGoalToken();
		if (goal->m_plan.m_index == token.m_index && goal->m_plan.m_step >= 44) {
			token.m_vars.m_6c = true;
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)44);
			return;
		}
		break;
	}
	case 42:
		pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)40);
		return;
	case 44:
		pet.m_4ba0 = token.m_28;
		pet.Conceive2((UAction)0x1d8, token.m_second);
		break;
	case 48:
		pet.HandleRewarded(pet.m_goalManager->GetActiveGoalToken()->m_first, g_EmptySprite, true, false);
		pet.m_goalManager->PlanSuccess();
		return;
	case 52:
		if (pet.AmIHostChar() || ((PetSprite *)&*token.m_second)->AmIHostChar()) {
			token.m_second->ResetStack((ResetType)0, 5);
			pet.m_goalManager->PlanFailure();
			return;
		}
		pet.DetachSprites(-1, 0x29a);
		pet.GimmeSpace0();
		break;
	case 56:
		pet.WaitAndWatchSprite3(token.m_second, (UAction)0x185, true);
		break;
	case 57: {
		GoalToken *goal = ((PetSprite *)&*token.m_second)->m_goalManager->GetActiveGoalToken();
		if (goal->m_plan.m_index == token.m_index && goal->m_plan.m_step >= 8 && goal->m_plan.m_step <= 10) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)60);
			return;
		}
		if (token.m_40 > 25) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)15);
			return;
		}
		break;
	}
	case 58:
		pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)56);
		return;
	case 60:
		pet.ResetLocomoteVariables0();
		pet.m_locomote.m_mostTurn = 32;
		pet.m_locomote.m_reach = pet.m_internals.m_0000;
		if (PercentChance(50))
			pet.m_locomote.m_sound = (PetSoundType)5;
		pet.LocomoteToSprite1(token.m_second);
		break;
	case 61:
		if (token.m_40 > 20) {
			token.m_second->ResetStack((ResetType)0, 5);
			pet.m_goalManager->PlanFailure();
			return;
		}
		break;
	case 64:
		pet.ResetLocomoteVariables0();
		pet.m_locomote.m_gait = 1;
		pet.m_locomote.m_ball = token.m_second->MapFromUBall((UBall)10);
		pet.m_locomote.m_mostTurn = 32;
		pet.LocomoteToSprite1(token.m_second);
		break;
	case 68: {
		XTPoint<int> point3 = ((PetSprite *)&*token.m_second)->GetNosePointIfFacingForward();
		point3 = pet.ProjectPointGivenRotation(point3, pet.GetSpriteRotation1(token.m_second), MakePoint(0, 15), false);
		if (pet.IsPointAboveHorizon1(point3))
			point3.y = g_Oberon.m_0004->GetHorizonAt(point3) + 10;
		pet.m_4ae4->SetDrawPoint(point3);
		pet.ResetLocomoteVariables0();
		pet.m_locomote.m_mostTurn = 32;
		pet.m_locomote.m_0015 = false;
		pet.m_303c = 4;
		pet.m_locomote.m_0021 = true;
		pet.LocomoteToSprite1(pet.m_4ae4);
		break;
	}
	case 72:
		pet.LookForward();
		pet.EyeTrackSprite1(token.m_second);
		pet.ResetDockingVariables0();
		pet.m_3c80 = pet.m_3cb8 = pet.MapFromUBall((UBall)10);
		pet.m_3c88 = rand2(0x78, 0x88);
		pet.m_3c78 = 20;
		pet.BounceDockToSprite2(token.m_second, pet.MapFromUBall((UBall)0x1d));
		break;
	case 75:
		pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)60);
		return;
	case 74:
		pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)12);
		return;
	}
	if (index != token.m_index)
		return;
	if (token.m_step % 4 == 1 && ((PetSprite *)&*token.m_second)->m_goalManager->GetActiveGoalToken()->m_plan.m_index != token.m_index) {
		token.m_second->ResetStack((ResetType)0, 5);
		pet.m_goalManager->PlanFailure();
		return;
	}
	if (token.m_step % 4 == 2) {
		token.m_state = 5;
		pet.m_goalManager->UpdatePlan(token);
	} else if (token.m_step % 4 == 3) {
		token.m_second->ResetStack((ResetType)0, 5);
		pet.m_goalManager->PlanFailure();
	}
}

PlanMetascript::PlanMetascript() : Plan((PetPlanName)-1, PetPlanNameStrings[54], 'DEF ')
{
}

PlanMetascript::PlanMetascript(const PlanMetascript &other) : Plan(other)
{
}

void PlanMetascript::Execute(CharacterSprite &sprite, PlanToken &token)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	int index = token.m_index;
	if (!token.m_state) {
		token.m_state = 1;
		if (token.m_30 == 1) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)8);
			return;
		}
	}
	switch (token.m_step) {
	case 0:
		if (token.m_28 >= 100000) {
			if (pet.AmIDoglike())
				pet.PlayDogAction4(token.m_28, token.m_2c != 0, token.m_first, token.m_second);
			else
				pet.PlayCatAction4(token.m_28, token.m_2c != 0, token.m_first, token.m_second);
		} else
			pet.PlayUAction4((UAction)token.m_28, token.m_2c != 0, token.m_first, token.m_second, true);
		break;
	case 4:
		pet.HandleRewarded(pet.m_goalManager->GetActiveGoalToken()->m_first, g_EmptySprite, true, false);
		pet.m_goalManager->PlanSuccess();
		return;
	case 8:
		pet.GimmeSpace0();
		break;
	case 10:
		pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)0);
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

PlanMothering::PlanMothering() : Plan((PetPlanName)-1, PetPlanNameStrings[55], 'DEF ')
{
}

PlanMothering::PlanMothering(const PlanMothering &other) : Plan(other)
{
}

static inline XTPoint<int> Before(PetSprite &pet, AlpoSprite *other, const XTPoint<int> &point, int distance) { return pet.ProjectPointGivenRotation(point, pet.GetSpriteRotation1(other), MakePoint(0, distance), false); }
void PlanMothering::Execute(CharacterSprite &sprite, PlanToken &token)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	int index = token.m_index;
	if (!token.m_state)
		token.m_state = 1;
	switch (token.m_step) {
	case 0:
		pet.ResetLocomoteVariables0();
		pet.m_locomote.m_mostTurn = 32;
		pet.m_locomote.m_7c = token.m_second;
		pet.LocomoteToSprite1(token.m_second);
		break;
	case 1:
		if (token.m_40 > 10 && PercentChance(pet.MapTraitToRange((BehaviorTrait)2, 3, 8))) {
			pet.HandleRewarded(pet.m_goalManager->GetActiveGoalToken()->m_first, g_EmptySprite, true, false);
			pet.m_goalManager->PlanSuccess();
			return;
		}
		break;
	case 4: {
		pet.DetachSprites(-1, 0x29a);
		XTPoint<int> point = ((PetSprite *)&*token.m_second)->GetNosePointIfFacingForward();
		int distance = token.m_28;
		if (distance == -2)
			distance = 10;
		pet.m_4ae4->SetDrawPoint(Before(pet, token.m_second, point, distance));
		pet.ResetLocomoteVariables0();
		pet.m_locomote.m_mostTurn = 32;
		pet.m_locomote.m_0015 = false;
		pet.m_locomote.m_sound = (PetSoundType)5;
		pet.LocomoteToSprite1(pet.m_4ae4);
		pet.m_303c = 4;
		break;
	}
	case 5:
		if (token.m_40 > 10 && PercentChance(pet.MapTraitToRange((BehaviorTrait)2, 3, 8))) {
			pet.HandleRewarded(pet.m_goalManager->GetActiveGoalToken()->m_first, g_EmptySprite, true, false);
			pet.m_goalManager->PlanSuccess();
			return;
		}
		break;
	case 8:
		pet.LookForward();
		pet.EyeTrackSprite1(token.m_second);
		pet.ResetDockingVariables0();
		pet.m_3c80 = pet.m_3cb8 = pet.MapFromUBall((UBall)10);
		if (token.m_28 == -2) {
			XTPoint<int> point = token.m_second->GetBallPoint(token.m_second->MapFromUBall((UBall)0x10));
			if (pet.GetSpriteRotation1(token.m_second) > 0) {
				pet.m_3c88 = 40;
				point.x += 15;
			} else {
				pet.m_3c88 = -40;
				point.x -= 15;
			}
			pet.m_4ae4->SetDrawPoint(point);
			pet.SetDepth(token.m_second, 3);
		} else
			pet.m_3c88 = rand2(0x78, 0x88);
		pet.m_3c78 = 20;
		pet.BounceDockToSprite2(token.m_second, pet.MapFromUBall((UBall)0x1d));
		break;
	case 11:
		pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)0);
		return;
	case 12:
		pet.PlayUAction4((UAction)0x1b0, false, token.m_first, token.m_second, true);
		break;
	case 16:
		pet.HandleRewarded(pet.m_goalManager->GetActiveGoalToken()->m_first, g_EmptySprite, true, false);
		pet.m_goalManager->PlanSuccess();
		return;
	}
	if (index != token.m_index)
		return;
	if (token.m_step % 4 == 1 && token.m_3c > 10) {
		pet.HandleRewarded(pet.m_goalManager->GetActiveGoalToken()->m_first, g_EmptySprite, true, false);
		pet.m_goalManager->PlanSuccess();
		return;
	}
	if (token.m_step % 4 == 2) {
		token.m_state = 5;
		pet.m_goalManager->UpdatePlan(token);
	} else if (token.m_step % 4 == 3)
		pet.m_goalManager->PlanFailure();
}

PlanMountSprite::PlanMountSprite() : Plan((PetPlanName)-1, PetPlanNameStrings[56], 'DEF ')
{
}

PlanMountSprite::PlanMountSprite(const PlanMountSprite &other) : Plan(other)
{
}

void PlanMountSprite::Execute(CharacterSprite &sprite, PlanToken &token)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	int index = token.m_index;
	if (!token.m_state) {
		token.m_state = 1;
		if (!pet.IsThisAPet(token.m_first)) {
			if (token.m_first->GetAdjValue((EAdj)8) < 100)
				pet.m_goalManager->PlanFailure();
			else
				pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)20);
			return;
		}
		if (token.m_28 == 0) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)40);
			return;
		}
	}
	switch (token.m_step) {
	case 0:
		token.m_vars.m_tries = 0;
		token.m_vars.m_50 = token.m_3c;
		((PetSprite *)&*token.m_first)->PushEvent((EventName)0x19, g_EmptySprite, &pet);
		pet.ResetLocomoteVariables0();
		pet.m_locomote.m_0014 = token.m_3c == 0 && PercentChance(50);
		pet.m_locomote.m_mostTurn = 32;
		pet.m_locomote.m_beside.y = -pet.m_internals.m_0000;
		pet.LocomoteToSprite1(token.m_first);
		break;
	case 1:
		if (token.m_3c - token.m_vars.m_50 > 10) {
			pet.m_goalManager->PlanFailure();
			return;
		}
		break;
	case 4:
		pet.WaitAndWatchSprite3(token.m_first, (UAction)1, false);
		break;
	case 5:
		if (pet.GetPetCurrentState1(token.m_first) == 0x47) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)8);
			return;
		}
		if (pet.GetPetCurrentState1(token.m_first) == 0x45 || token.m_vars.m_tries > 3) {
			pet.m_goalManager->PlanFailure();
			return;
		}
		break;
	case 6:
		token.m_vars.m_tries++;
		pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)4);
		return;
	case 8:
		token.m_4c = 0;
		pet.ResetDockingVariables0();
		pet.m_3c88 = 0;
		pet.BounceContactDockToSprite2(token.m_first, (UAction)0x47);
		break;
	case 11:
		if (++token.m_vars.m_tries > 2) {
			pet.m_goalManager->PlanFailure();
			return;
		}
		pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)0);
		return;
	case 10:
		pet.m_activities.m_0060 = true;
		pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)12);
		return;
	case 12:
		token.m_4c = 0;
		if (!pet.m_activities.m_0060) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)16);
			return;
		}
		pet.MountSprite1(token.m_first);
		break;
	case 15:
		pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)16);
		return;
	case 16:
		pet.HandleRewarded(pet.m_goalManager->GetActiveGoalToken()->m_first, g_EmptySprite, true, false);
		pet.m_goalManager->PlanSuccess();
		return;
	case 20: {
		token.m_vars.m_place = pet.GetSpriteDrawRect1(token.m_first);
		token.m_vars.m_place.left -= 15;
		token.m_vars.m_place.top -= 15;
		token.m_vars.m_place.right += 15;
		token.m_vars.m_place.bottom += 15;
		XTPoint<int> point = pet.GetSpriteLocation1(token.m_first);
		XTRect<int, long> rect = pet.GetSpriteDrawRect1(token.m_first);
		int x;
		if (pet.IsShelfHere0() && token.m_first == g_Case && Width(rect) > 200)
			x = rand2(-100, 100) + point.x - 10;
		else
			x = point.x - 10;
		pet.m_4ae4->SetDrawPoint(MakePoint(x, rect.bottom));
		pet.ResetLocomoteVariables0();
		pet.m_locomote.m_lowest = 64;
		pet.m_locomote.m_highest = -64;
		pet.m_locomote.m_0014 = PercentChance(50);
		pet.m_locomote.m_7c = token.m_first;
		pet.m_locomote.m_mostTurn = 64;
		pet.LocomoteToSprite1(pet.m_4ae4);
		break;
	}
	case 24: {
		XTSmartPtr<CharacterSprite *> other;
		if (pet.GetOtherSuitablePet(other, (EChrz)-1) && ((PetSprite *)&*other)->m_goalManager->GetActiveGoalToken()->m_plan.m_index == token.m_index) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)32);
			return;
		}
		pet.SetDepth(token.m_first, 3);
		pet.ResetDockingVariables0();
		pet.m_3cb8 = pet.MapFromUBall((UBall)6);
		pet.m_3c88 = 0x80;
		pet.m_3c78 = 10;
		pet.BounceDockToSprite2(pet.m_4ae4, -1);
		break;
	}
	case 27:
		if (token.m_40 > 10)
			pet.m_goalManager->PlanFailure();
		else
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)24);
		return;
	case 28:
		pet.PlayUAction4((UAction)0x178, true, token.m_first, token.m_second, true);
		break;
	case 32:
		pet.HandleRewarded(pet.m_goalManager->GetActiveGoalToken()->m_first, g_EmptySprite, true, false);
		pet.m_goalManager->PlanSuccess();
		return;
	case 40:
		pet.BeContactedBySprite4(token.m_first, 0x38, (UAction)0x175, true);
		break;
	case 41:
		if (pet.GetPetCurrentState1(token.m_first) == 0x45 && ((PetSprite *)&*token.m_first)->m_4b7c == true) {
			pet.ResetStack((ResetType)1, 5);
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)44);
			return;
		}
		break;
	case 42:
		pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)48);
		return;
	case 44:
		pet.PlayUAction4(PercentChance(pet.MapTraitToRange((BehaviorTrait)3, 100, 0)) && pet.AmIDoglike() ? (UAction)0x177 : (UAction)0x176, false, token.m_first, token.m_second, true);
		if (index != token.m_index)
			return;
		pet.LookAtSprite1(token.m_first);
		break;
	case 48:
		pet.HandleRewarded(pet.m_goalManager->GetActiveGoalToken()->m_first, g_EmptySprite, true, false);
		pet.m_goalManager->PlanSuccess();
		return;
	}
	if (index != token.m_index)
		return;
	if (token.m_step % 4 == 1) {
		if (pet.IsThisAPet(token.m_first)) {
			if (pet.IsSpriteInContainer1(token.m_first) || pet.IsSpriteBeingHeldByCursor1(token.m_first) || ((PetSprite *)&*token.m_first)->m_internals.m_isBehindPetDoor) {
				pet.m_goalManager->PlanFailure();
				return;
			}
		} else {
			if (token.m_first != g_Case && pet.IsSpriteInContainer1(token.m_first)) {
				pet.m_goalManager->PlanFailure();
				return;
			}
			if (!token.m_vars.m_place.Contains(pet.GetSpriteDrawRect1(token.m_first))) {
				pet.ResetStack((ResetType)0, 5);
				pet.m_goalManager->PlanFailure();
				return;
			}
		}
	}
	if (token.m_step % 4 == 2) {
		token.m_state = 5;
		pet.m_goalManager->UpdatePlan(token);
	} else if (token.m_step % 4 == 3)
		pet.m_goalManager->PlanFailure();
}

PlanNewbornCrawl::PlanNewbornCrawl() : Plan((PetPlanName)-1, PetPlanNameStrings[60], 'DEF ')
{
}

PlanNewbornCrawl::PlanNewbornCrawl(const PlanNewbornCrawl &other) : Plan(other)
{
}

void PlanNewbornCrawl::Execute(CharacterSprite &sprite, PlanToken &token)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	int index = token.m_index;
	if (!token.m_state) {
		pet.m_fudgers[0].SetIsAimOff(false);
		pet.m_fudgers[0].SetAimRate(1);
		token.m_state = 1;
		token.m_vars.m_tries = 0;
		short id = pet.m_internals.m_0afe;
		pet.m_4b9c = NormalizeAngleFunc(pet.GetAngleBetweenSprites2(&pet, g_Oberon.FindPet(id)));
		if (PercentChance(40)) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)8);
			return;
		}
		if (PercentChance(50)) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)4);
			return;
		}
	}
	switch (token.m_step) {
	case 0: {
		int rotation = pet.GetSpriteRotation1(&pet);
		pet.m_fudgers[0].SetFudgerNow(NormalizeAngleFunc(pet.GetSpriteRotation1(&pet) + 2));
		token.m_vars.m_tries++;
		pet.PlayUAction4((UAction)0x22, false, token.m_first, token.m_second, true);
		break;
	}
	case 2:
		if (PercentChance(75) && token.m_vars.m_tries <= 10)
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)0);
		else
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)16);
		return;
	case 4: {
		int rotation = pet.GetSpriteRotation1(&pet);
		pet.m_fudgers[0].SetFudgerNow(NormalizeAngleFunc(pet.GetSpriteRotation1(&pet) - 2));
		token.m_vars.m_tries++;
		pet.PlayUAction4((UAction)0x21, false, token.m_first, token.m_second, true);
		break;
	}
	case 6:
		if (PercentChance(75) && token.m_vars.m_tries <= 10)
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)4);
		else
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)16);
		return;
	case 8: {
		int rotation = pet.GetSpriteRotation1(&pet);
		XTPoint<int> point = pet.GetSpriteLocation1(&pet);
		bool isRoom = false;
		if (rotation >= -32 && rotation < 32) {
			if (point.y < g_ShlGlobals->m_screen.bottom - pet.m_internals.m_0000 * 2)
				isRoom = true;
		} else if (rotation >= 32 && rotation < 96) {
			if (point.x > g_ShlGlobals->m_screen.left + pet.m_internals.m_0000 * 2)
				isRoom = true;
		} else if (rotation >= -96 && rotation < -32) {
			if (point.x < g_ShlGlobals->m_screen.right - pet.m_internals.m_0000 * 2)
				isRoom = true;
		} else {
			if (point.y < g_Oberon.m_0004->GetHorizonAt(g_ShlGlobals->m_screen.GetTL()) + pet.m_internals.m_0000 * 2)
				isRoom = true;
		}
		if (isRoom) {
		token.m_vars.m_tries++;
		pet.PlayUAction4((UAction)0x20, false, token.m_first, token.m_second, true);
		} else {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)20);
			return;
		}
		break;
	}
	case 10:
		if (PercentChance(75) && token.m_vars.m_tries <= 4) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)8);
			return;
		}
		pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)20);
		return;
	case 16:
		pet.m_fudgers[0].SetDriftTarget(0);
		pet.m_fudgers[0].SetIsAimOff(true);
		pet.HandleRewarded(pet.m_goalManager->GetActiveGoalToken()->m_first, g_EmptySprite, true, false);
		pet.m_goalManager->PlanSuccess();
		return;
	case 20:
		pet.m_fudgers[0].SetDriftTarget(0);
		pet.m_fudgers[0].SetIsAimOff(true);
		pet.m_goalManager->PlanFailure();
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

PlanNipAtPet::PlanNipAtPet() : Plan((PetPlanName)-1, PetPlanNameStrings[61], 'DEF ')
{
}

PlanNipAtPet::PlanNipAtPet(const PlanNipAtPet &other) : Plan(other)
{
}

void PlanNipAtPet::Execute(CharacterSprite &sprite, PlanToken &token)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	int index = token.m_index;
	if (!token.m_state) {
		token.m_state = 1;
		pet.m_activities.m_004c = true;
		if (token.m_28 == 0) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)40);
			return;
		}
	}
	switch (token.m_step) {
	case 0:
		if (!pet.m_activities.m_004c) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)4);
			return;
		}
		token.m_4c = 0;
		pet.NipAtPet2(token.m_second, true);
		break;
	case 4:
		pet.HandleRewarded(pet.m_goalManager->GetActiveGoalToken()->m_first, g_EmptySprite, true, false);
		pet.m_goalManager->PlanSuccess();
		return;
	case 40:
		if (!pet.m_activities.m_004c) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)44);
			return;
		}
		token.m_4c = 40;
		pet.NipAtPet2(token.m_second, false);
		break;
	case 44:
		pet.HandleRewarded(pet.m_goalManager->GetActiveGoalToken()->m_first, g_EmptySprite, true, false);
		pet.m_goalManager->PlanSuccess();
		return;
	}
	if (index != token.m_index)
		return;
	if (token.m_step % 4 == 1) {
		if (pet.IsSpriteInContainer1(token.m_second) || pet.IsSpriteBeingHeldByCursor1(token.m_second) || ((PetSprite *)&*token.m_second)->m_internals.m_isBehindPetDoor) {
			pet.m_goalManager->PlanFailure();
			return;
		}
	}
	if (token.m_step % 4 == 2) {
		token.m_state = 5;
		pet.m_goalManager->UpdatePlan(token);
	} else if (token.m_step % 4 == 3)
		pet.m_goalManager->PlanFailure();
}

PlanNudged::PlanNudged() : Plan((PetPlanName)-1, PetPlanNameStrings[62], 'DEF ')
{
}

PlanNudged::PlanNudged(const PlanNudged &other) : Plan(other)
{
}

void PlanNudged::Execute(CharacterSprite &sprite, PlanToken &token)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	int index = token.m_index;
	if (!token.m_state)
		token.m_state = 1;
	switch (token.m_step) {
	case 0: {
		int ball = GetTargetBall(pet);
		if (ball != pet.MapFromUBall((UBall)3))
			pet.DetachSprites(-1, 0x29a);
		pet.ResetStack((ResetType)2, 5);
		pet.SupressNextAutoTransition();
		int turn = pet.GetSpriteRotation1(token.m_second) - pet.GetSpriteRotation1(&pet);
		int action;
		if (turn > -32 && turn < 32)
			action = 0x1ec;
		else if (turn > -96 && turn < -32)
			action = 0x1ee;
		else if (turn > 32 && turn < 96)
			action = 0x1ef;
		else
			action = 0x1ed;
		pet.PlayUAction4((UAction)action, false, token.m_second, token.m_second, true);
		if (pet.AmICatlike()) {
			if (index != token.m_index)
				return;
			pet.LookAtSprite1(token.m_second);
		}
		break;
	}
	case 2:
		if (pet.AmICatlike()) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)8);
			return;
		}
		break;
	case 4:
		pet.LookAtSprite1(token.m_second);
		pet.PlayUAction4((UAction)0x1f0, false, token.m_second, token.m_second, true);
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

PlanNurse::PlanNurse() : Plan((PetPlanName)-1, PetPlanNameStrings[63], 'DEF ')
{
}

PlanNurse::PlanNurse(const PlanNurse &other) : Plan(other)
{
}

void PlanNurse::Execute(CharacterSprite &sprite, PlanToken &token)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	int index = token.m_index;
	int action = 0;
	if (!token.m_state) {
		token.m_state = 1;
		if (token.m_28 == 1) {
			GoalManager *manager = ((PetSprite *)&*token.m_second)->m_goalManager;
			GoalToken *goal = pet.m_goalManager->GetActiveGoalToken();
			manager->AddGoal(GoalToken(0x43, goal->m_38, &pet, &pet, -1, -1, -1));
		} else {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)32);
			return;
		}
	}
	switch (token.m_step) {
	case 0:
		token.m_4c = 48;
		pet.DetachSprites(-1, 0x29a);
		pet.ResetLocomoteVariables0();
		pet.m_locomote.m_mostTurn = 32;
		pet.m_locomote.m_7c = token.m_second;
		pet.LocomoteToSprite1(token.m_second);
		break;
	case 1:
		if (token.m_40 > 15) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)27);
			return;
		}
		break;
	case 4: {
		XTPoint<int> point = pet.GetSpriteLocation1(token.m_second);
		point.y -= 55;
		pet.m_4ae4->SetDrawPoint(point);
		if (PercentChance(50)) {
			token.m_vars.m_6c = true;
			pet.m_3cb8 = pet.MapFromUBall((UBall)0x10);
		} else {
			token.m_vars.m_6c = false;
			pet.m_3cb8 = pet.MapFromUBall((UBall)10);
		}
		pet.m_locomote.m_headTrack = (HeadTrackMode)1;
		pet.m_3c78 = 0;
		pet.m_locomote.m_lowest = -64;
		pet.m_locomote.m_highest = 64;
		pet.BounceDockToSprite2(pet.m_4ae4, -1);
		break;
	}
	case 8: {
		token.m_4c = 48;
		pet.EyeTrackSprite1(token.m_second);
		pet.ResetDockingVariables0();
		int rotation = pet.GetSpriteRotation1(&pet);
		int target;
		if (token.m_vars.m_6c)
			target = rotation < 0 ? rand2(-70, -50) : rand2(50, 70);
		else
			target = rand2(-20, 20);
		int turn = target - rotation;
		if ((turn < 0 ? -turn : turn) < 25) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)12);
			return;
		}
		pet.LookForward();
		pet.BounceToRotation1(target);
		break;
	}
	case 12:
		token.m_4c = 48;
		pet.PlayUAction4((UAction)0x1b2, false, token.m_first, token.m_second, true);
		break;
	case 16: {
		token.m_4c = 48;
		int rotation = pet.GetSpriteRotation1(&pet);
		if (token.m_28 == 1) {
			if (token.m_vars.m_6c) {
				if (rotation > 0) {
					pet.m_4b9c = -5;
					action = 0x1b8;
					token.m_vars.m_b0 = 0x166;
				} else {
					pet.m_4b9c = -6;
					action = 0x1b7;
					token.m_vars.m_b0 = 0x165;
				}
			} else if (PercentChance(50)) {
				pet.m_4b9c = -6;
				action = 0x1b5;
				token.m_vars.m_b0 = 0x165;
			} else {
				pet.m_4b9c = -5;
				action = 0x1b6;
				token.m_vars.m_b0 = 0x166;
			}
		}
		pet.PlayUAction4((UAction)action, false, token.m_first, token.m_second, true);
		break;
	}
	case 20:
		token.m_4c = 48;
		if (PercentChance(25))
			pet.LookAtSprite1(token.m_second);
		else if (PercentChance(25))
			pet.LookAtUser();
		if (token.m_vars.m_b0 == 0x166)
			pet.PlayUAction4((UAction)0x1b4, false, token.m_first, token.m_second, true);
		else
			pet.PlayUAction4((UAction)0x1b3, false, token.m_first, token.m_second, true);
		break;
	case 21: {
		GoalToken *goal = ((PetSprite *)&*token.m_second)->m_goalManager->GetActiveGoalToken();
		if (goal->m_plan.m_index == token.m_index && goal->m_plan.m_step >= 44) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)24);
			return;
		}
		if (token.m_40 > 20 || goal->m_plan.m_index != token.m_index) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)27);
			return;
		}
		break;
	}
	case 22:
		pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)20);
		return;
	case 24:
		token.m_4c = 48;
		if (token.m_28 == 1)
			action = token.m_vars.m_b0;
		else {
			GoalToken *goal = ((PetSprite *)&*token.m_second)->m_goalManager->GetActiveGoalToken();
			if (goal->m_plan.m_index != token.m_index) {
				pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)27);
				return;
			}
			action = goal->m_plan.m_vars.m_b0;
			pet.SetDepth(token.m_first, 3);
			if (!action) {
				pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)27);
				return;
			}
		}
		pet.PlayMaltoUAction4((UAction)action, (UAction)0x167, false, token.m_second);
		break;
	case 28:
		pet.HandleRewarded(pet.m_goalManager->GetActiveGoalToken()->m_first, g_EmptySprite, true, false);
		pet.m_goalManager->PlanSuccess();
		return;
	case 32:
		token.m_4c = 48;
		pet.PlayUAction4((UAction)0x1ae, false, token.m_first, token.m_second, true);
		break;
	case 33: {
		GoalToken *goal = ((PetSprite *)&*token.m_second)->m_goalManager->GetActiveGoalToken();
		if (goal->m_plan.m_index == token.m_index && goal->m_plan.m_step >= 20) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)36);
			return;
		}
		if (goal->m_plan.m_index != token.m_index) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)51);
			return;
		}
		break;
	}
	case 34:
		pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)32);
		return;
	case 36:
		token.m_4c = 48;
		pet.ResetStack((ResetType)0, 5);
		pet.SetDepth(token.m_first, 3);
		pet.PlayUAction4((UAction)0x1ab, false, token.m_first, token.m_second, true);
		break;
	case 40:
		token.m_4c = 48;
		pet.SetDepth(token.m_first, 3);
		pet.m_locomote.m_ball = token.m_second->MapFromUBall((UBall)0x10);
		pet.CrawlToSprite1(token.m_second);
		break;
	case 41: {
		GoalToken *goal = ((PetSprite *)&*token.m_second)->m_goalManager->GetActiveGoalToken();
		if (token.m_40 > 20 || goal->m_plan.m_index != token.m_index) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)51);
			return;
		}
		break;
	}
	case 44:
		token.m_4c = 48;
		pet.SetDepth(token.m_first, 3);
		pet.PlayUAction4((UAction)0x1ab, false, token.m_first, token.m_second, true);
		break;
	case 45: {
		GoalToken *goal = ((PetSprite *)&*token.m_second)->m_goalManager->GetActiveGoalToken();
		if (goal->m_plan.m_index == token.m_index && goal->m_plan.m_step >= 24) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)24);
			return;
		}
		break;
	}
	case 46:
		pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)40);
		return;
	case 27:
	case 48:
		token.m_second->ResetStack((ResetType)0, 5);
		pet.m_goalManager->PlanFailure();
		return;
	}
	if (index != token.m_index)
		return;
	if (token.m_step % 4 == 1)
		((PetSprite *)&*token.m_second)->m_goalManager->GetActiveGoalToken();	// the original's: asks for it and does nothing with it
	if (token.m_step % 4 == 2) {
		token.m_state = 5;
		pet.m_goalManager->UpdatePlan(token);
	} else if (token.m_step % 4 == 3)
		pet.m_goalManager->PlanFailure();
}

PlanPainted::PlanPainted() : Plan((PetPlanName)-1, PetPlanNameStrings[64], 'DEF ')
{
}

PlanPainted::PlanPainted(const PlanPainted &other) : Plan(other)
{
}

void PlanPainted::Execute(CharacterSprite &sprite, PlanToken &token)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	int index = token.m_index;
	if (!token.m_state)
		token.m_state = 1;
	switch (token.m_step) {
	case 0: {
		int rotation = pet.GetSpriteRotation1(&pet);
		int target = rotation < 0 ? rand2(-70, -50) : rand2(50, 70);
		int turn = target - rotation;
		if ((turn < 0 ? -turn : turn) < 25) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)4);
			return;
		}
		pet.BounceToRotation1(target);
		if (index != token.m_index)
			return;
		pet.LookAtSprite1(token.m_first);
		break;
	}
	case 3:
		if (token.m_40 > 10) {
			pet.m_goalManager->PlanFailure();
			return;
		}
		pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)0);
		return;
	case 4:
		pet.BePaintedBySprite1(token.m_first);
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

PlanPickUpSprite::PlanPickUpSprite() : Plan((PetPlanName)-1, PetPlanNameStrings[65], 'DEF ')
{
}

PlanPickUpSprite::PlanPickUpSprite(const PlanPickUpSprite &other) : Plan(other)
{
}

void PlanPickUpSprite::Execute(CharacterSprite &sprite, PlanToken &token)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	int index = token.m_index;
	if (!token.m_state) {
		token.m_state = 1;
		token.m_vars.m_6c = false;
	}
	switch (token.m_step) {
	case 0:
		if (token.m_first == g_EmptySprite) {
			pet.m_goalManager->PlanFailure();
			return;
		}
		if (token.m_first->m_otherLedge) {
			if (pet.GetAdjValue((EAdj)1) != 1 || pet.GetPetBiorhythm2(&pet, (PetBiorhythm)8) < PetzInfo::GetJuvenileAge()) {
				pet.m_goalManager->PlanFailure();
				return;
			}
			token.m_vars.m_c0 = token.m_first->m_otherLedge;
			if (token.m_vars.m_c0->m_28) {
				pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)36);
				return;
			}
		}
		if (pet.AmIAttachedToSprite1(token.m_first)) {
			int ball = GetTargetBall(pet);
			if (ball == pet.MapFromUBall((UBall)3)) {
				pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)28);
				return;
			}
		}
		if (pet.AmIAttachedToSprite1(token.m_first)) {
			int ball = GetTargetBall(pet);
			if (ball == pet.MapFromUBall((UBall)20)) {
				pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)20);
				return;
			}
		}
		pet.DetachSprites(-1, 0x29a);
		pet.ResetLocomoteVariables0();
		pet.m_locomote.m_0014 = PercentChance(10);
		if (pet.AreWeAsleep())
			pet.m_locomote.m_sound = (PetSoundType)0;
		if (token.m_2c == 0)
			pet.m_locomote.m_gait = 1;
		pet.m_locomote.m_headTrack = (HeadTrackMode)1;
		if (!pet.CanISnagHang() && pet.GetSpriteHoldingSprite1(token.m_first))
			pet.m_locomote.m_mostTurn = 32;
		if (token.m_vars.m_6c && pet.IsShelfHere0() && pet.IsSpriteJuxtaposedWithShelf1(&pet, true) != pet.IsSpriteJuxtaposedWithShelf1(token.m_first, true))
			pet.m_locomote.m_0018 = true;
		pet.m_locomote.m_area = (ScreenArea)2;
		pet.LocomoteToSprite1(token.m_first);
		break;
	case 1:
		if (pet.m_locomote.m_002c == true && pet.GetSpriteSpeed1(token.m_first) == 0) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)4);
			return;
		}
		break;
	case 2:
		if (!pet.CanISnagHang() && pet.GetSpriteHoldingSprite1(token.m_first) && pet.GetSpriteHoldingSprite1(token.m_first) != &pet) {
			token.m_vars.m_tries = 0;
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)24);
			return;
		}
		if (pet.GetSpriteSpeed1(token.m_first) > 5) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)(pet.CanIPounce() ? 16 : 8));
			return;
		}
		pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)8);
		return;
	case 4:
		token.m_4c = 0;
		pet.ResetDockingVariables0();
		pet.m_3c7c = true;
		pet.BlendDockToSprite1(token.m_first);
		break;
	case 7:
		pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)0);
		return;
	case 6:
		pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)28);
		return;
	case 8:
		token.m_4c = 0;
		pet.ResetDockingVariables0();
		pet.m_3c74 = 74;
		pet.BounceDockToSprite2(token.m_first, -1);
		break;
	case 11:
		token.m_vars.m_6c = true;
		pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)0);
		return;
	case 12: {
		if (token.m_first == g_EmptySprite) {
			pet.m_goalManager->PlanFailure();
			return;
		}
		pet.ResetPickUpVariables0();
		pet.m_3cc4 = token.m_28;
		XTSmartPtr<AlpoSprite *> sprite(token.m_first);
		if (token.m_2c == 1 && token.m_first->GetIsChrz())
			token.m_2c = 0;
		if (token.m_2c == 1) {
			if (token.m_first == pet.m_goalManager->GetActiveGoalToken()->m_first)
				pet.m_goalManager->GetActiveGoalToken()->m_first = g_EmptySprite;
			token.m_first = g_EmptySprite;
		} else
			token.m_4c = 0;
		pet.PickUpSprite4(sprite, (UAction)0x4c, 0, token.m_2c != 0);
		break;
	}
	case 14:
		pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)28);
		return;
	case 16:
		token.m_4c = 0;
		pet.ResetDockingVariables0();
		pet.PounceOnSprite1(token.m_first);
		break;
	case 19:
		token.m_vars.m_6c = true;
		pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)0);
		return;
	case 20: {
		pet.ResetPickUpVariables0();
		pet.m_3cc4 = token.m_28;
		XTSmartPtr<AlpoSprite *> sprite(token.m_first);
		if (token.m_2c == 1 && token.m_first->GetIsChrz())
			token.m_2c = 0;
		if (token.m_2c == 1) {
			if (token.m_first == pet.m_goalManager->GetActiveGoalToken()->m_first)
				pet.m_goalManager->GetActiveGoalToken()->m_first = g_EmptySprite;
			token.m_first = g_EmptySprite;
		} else
			token.m_4c = 0;
		if (pet.AmIDoglike())
			pet.PickUpSprite4(sprite, (UAction)(pet.IsThisADogLieDownNeutral(pet.m_neutral) ? 0x5b : 0x5a), 0, token.m_2c != 0);
		else
			pet.PickUpSprite4(sprite, (UAction)0x5a, 0, token.m_2c != 0);
		break;
	}
	case 22:
		pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)28);
		return;
	case 24:
		pet.PlayUAction4((UAction)0x262, false, token.m_first, token.m_second, true);
		break;
	case 25:
		if (pet.GetSpriteHoldingSprite1(token.m_first) && pet.GetDistanceToSprite1(token.m_first) <= pet.m_internals.m_0000 * 2) {
			if (++token.m_vars.m_tries > pet.MapTraitToRange((BehaviorTrait)2, 8, 2) * 14) {
				pet.ResetStack((ResetType)0, 5);
				pet.m_goalManager->PlanFailure();
				return;
			}
		} else {
			pet.ResetStack((ResetType)0, 5);
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)0);
			return;
		}
		break;
	case 26:
		pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)24);
		return;
	case 28:
		pet.HandleRewarded(pet.m_goalManager->GetActiveGoalToken()->m_first, g_EmptySprite, true, false);
		pet.m_goalManager->PlanSuccess();
		return;
	case 36: {
		token.m_4c = 0;
		XTPoint<int> point = pet.GetSpriteLocation1(token.m_first);
		point.x -= 25;
		point.y = g_Oberon.m_0004->GetHorizonAt(point) + 5;
		pet.m_4ae4->SetDrawPoint(point);
		pet.ResetLocomoteVariables0();
		pet.m_locomote.m_lowest = 100;
		pet.m_locomote.m_highest = -100;
		pet.m_locomote.m_7c = token.m_first;
		pet.LocomoteToSprite1(pet.m_4ae4);
		break;
	}
	case 40:
		token.m_4c = 0;
		pet.ResetDockingVariables0();
		pet.m_3cb8 = pet.MapFromUBall((UBall)6);
		pet.m_3c88 = 128;
		pet.BounceDockToSprite2(pet.m_4ae4, -1);
		break;
	case 43:
		if (token.m_40 > 10) {
			pet.m_goalManager->PlanFailure();
			return;
		}
		pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)40);
		return;
	case 44:
		token.m_4c = 0;
		pet.LeanOnLedge2(token.m_vars.m_c0, token.m_first);
		break;
	case 48:
		pet.HandleRewarded(pet.m_goalManager->GetActiveGoalToken()->m_first, g_EmptySprite, true, false);
		pet.m_goalManager->PlanSuccess();
		return;
	}
	if (index != token.m_index)
		return;
	if (token.m_step % 4 == 1 && token.m_first) {
		AlpoSprite *holder = pet.GetSpriteHoldingSprite1(token.m_first);
		if (holder == &pet) {
			if (token.m_step < 16 && token.m_step >= 24) {	// the original's: never so
				pet.HandleRewarded(pet.m_goalManager->GetActiveGoalToken()->m_first, g_EmptySprite, true, false);
				pet.m_goalManager->PlanSuccess();
				return;
			}
		} else if (pet.IsSpriteInContainer1(token.m_first) || (holder && pet.CanISnagHang())) {
			pet.m_goalManager->PlanFailure();
			return;
		}
	}
	if (token.m_step % 4 == 2) {
		token.m_state = 5;
		pet.m_goalManager->UpdatePlan(token);
	} else if (token.m_step % 4 == 3)
		pet.m_goalManager->PlanFailure();
}

PlanPlayFetch::PlanPlayFetch() : Plan((PetPlanName)-1, PetPlanNameStrings[66], 'DEF ')
{
}

PlanPlayFetch::PlanPlayFetch(const PlanPlayFetch &other) : Plan(other)
{
}

void PlanPlayFetch::Execute(CharacterSprite &sprite, PlanToken &token)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	int index = token.m_index;
	if (!token.m_state) {
		token.m_state = 1;
		if (!token.m_first) {
			pet.m_goalManager->PlanFailure();
			return;
		}
		if (token.m_first->GetAdjValue((EAdj)8) == 100) {
			pet.m_goalManager->PlanFailure();
			return;
		}
		token.m_vars.m_6d = PercentChance(20) && pet.GetAdjValue((EAdj)1) == 1;
		pet.LookAtSprite1(token.m_first);
		if (!pet.IsSpriteBeingHeldBySprite2(token.m_first, token.m_second)) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)12);
			return;
		}
	}
	XTPoint<int> corner;
	switch (token.m_step) {
	case 0:
		if (pet.AmIAttachedToSprite1(token.m_first)) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)20);
			return;
		}
		pet.ResetLocomoteVariables0();
		pet.m_locomote.m_reach = pet.m_internals.m_0000 * 2;
		pet.LocomoteToSprite1(token.m_first);
		pet.PushUAction((UAction)0x5d);
		break;
	case 1:
		if (!pet.IsSpriteBeingHeldBySprite2(token.m_first, token.m_second)) {
			pet.ResetStack((ResetType)1, 5);
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)12);
			return;
		}
		break;
	case 4:
		token.m_4c = 0;
		pet.LookAtSprite1(token.m_first);
		pet.PlayUAction4((UAction)(!g_ShlGlobals->m_30 ? 0x25a : pet.GetIsAdult() ? 0x1d2 : 0x1d3), true, token.m_first, token.m_second, true);
		break;
	case 5:
		if (pet.IsLocomotionTargetReached(token.m_first) == true) {
			if (!pet.IsSpriteBeingHeldBySprite2(token.m_first, token.m_second)) {
				pet.ResetStack((ResetType)1, 5);
				pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)12);
				return;
			}
		} else {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)0);
			return;
		}
		if (pet.IsSpriteBeingHeldBySprite2(token.m_first, token.m_second) && pet.GetAdjValue((EAdj)1) == 1 && pet.GetSpriteSpeed1(token.m_first) > 100) {
			pet.ResetStack((ResetType)1, 5);
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)8);
			return;
		}
		break;
	case 6:
		if (pet.IsThisAPet(token.m_second))
			((PetSprite *)&*token.m_second)->PushEvent((EventName)0x18, g_EmptySprite, &pet);
		if (pet.IsSpriteBeingHeldBySprite2(token.m_first, token.m_second)) {
			pet.ResetStack((ResetType)1, 5);
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)4);
			return;
		}
		break;
	case 8:
		pet.PushDogAction(0x144);
		break;
	case 9:
		if (!pet.IsSpriteBeingHeldBySprite2(token.m_first, token.m_second)) {
			pet.ResetStack((ResetType)1, 5);
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)12);
			return;
		}
		break;
	case 10:
		pet.ResetStack((ResetType)1, 5);
		pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)0);
		return;
	case 12:
		if (pet.AmIAttachedToSprite1(token.m_first)) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)20);
			return;
		}
		if (token.m_first->GetAdjValue((EAdj)0x22) >= 50 && pet.GetSpriteSpeed1(token.m_first) > 0) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)56);
			return;
		}
		pet.ResetLocomoteVariables0();
		pet.m_locomote.m_0017 = true;
		pet.m_locomote.m_topSpeed = -1;
		if (pet.CanIPounce())
			pet.m_locomote.m_gait = 2;
		pet.LocomoteToSprite1(token.m_first);
		break;
	case 13:
		if (pet.m_locomote.m_catchAction != -1) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)16);
			return;
		}
		if (pet.IsSpriteBeingHeldBySprite2(token.m_first, token.m_second)) {
			pet.ResetStack((ResetType)1, 5);
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)0);
			return;
		}
		if (pet.IsSpriteBeingHeldByAPetOrMouse1(token.m_first) || pet.IsSpriteBeingHeldByCursor1(token.m_first)) {
			pet.ResetStack((ResetType)1, 5);
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)20);
			return;
		}
		if (pet.GetSpriteSpeed1(token.m_first) < 5) {
			pet.m_locomote.m_gait = 0;
			pet.m_locomote.m_topSpeed = 5;
		}
		break;
	case 14:
		pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)(pet.CanIPounce() ? 48 : 76));
		return;
	case 16:
		token.m_4c = 0;
		pet.ResetDockingVariables0();
		pet.SkidorJumpDockToSprite2(token.m_first, pet.m_locomote.m_catchAction);
		break;
	case 17:
		if (pet.IsSpriteBeingHeldBySprite2(token.m_first, token.m_second)) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)0);
			return;
		}
		break;
	case 18:
		if (token.m_3c > 15 && PercentChance(pet.MapTraitToRange((BehaviorTrait)2, 3, 8))) {
			pet.HandleRewarded(pet.m_goalManager->GetActiveGoalToken()->m_first, g_EmptySprite, true, false);
			pet.m_goalManager->PlanSuccess();
			return;
		}
		break;
	case 19:
		pet.ResetStack((ResetType)1, 5);
		pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)0);
		return;
	case 20:
		pet.ResetLocomoteVariables0();
		pet.m_locomote.m_reach = pet.m_internals.m_0000;
		pet.m_locomote.m_0018 = true;
		pet.m_locomote.m_mostTurn = 64;
		pet.LocomoteToSprite1(token.m_second);
		pet.PushUAction((UAction)0x5d);
		break;
	case 22:
		if (!pet.AmIAttachedToSprite1(token.m_first)) {
			token.m_vars.m_tries = 0;
			pet.ResetStack((ResetType)1, 5);
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)28);
			return;
		}
		if (token.m_vars.m_6d && PercentChance(50)) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)32);
			return;
		}
		break;
	case 24:
		if (!pet.AmIAttachedToSprite1(token.m_first)) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)28);
			return;
		}
		if (token.m_second == g_CursorSprite)
			pet.DropSprite2((UAction)0x4e, 0);
		else
			pet.ThrowSprite1((UAction)0x50);
		break;
	case 26:
		if (token.m_3c > 15 && PercentChance(pet.MapTraitToRange((BehaviorTrait)2, 3, 8))) {
			pet.HandleRewarded(pet.m_goalManager->GetActiveGoalToken()->m_first, g_EmptySprite, true, false);
			pet.m_goalManager->PlanSuccess();
			return;
		}
		if (token.m_vars.m_6d) {
			token.m_vars.m_80 = pet.GetSpriteLocation1(token.m_first);
			token.m_vars.m_88 = pet.GetSpriteLocation1(token.m_second);
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)32);
			return;
		}
		token.m_vars.m_tries = 0;
		break;
	case 28:
		token.m_vars.m_70 = pet.GetSpriteLocation1(token.m_first);
		if (g_ShlGlobals->m_30 && PercentChance(20))
			pet.PlayUAction4((UAction)0x1df, false, token.m_first, token.m_second, true);
		else
			pet.PlayUAction4((UAction)PickFrom2(!g_ShlGlobals->m_30 ? 0x25a : pet.GetIsAdult() ? 0x1d2 : 0x1d3, 3), true, token.m_first, token.m_second, true);
		break;
	case 29: {
		if (pet.IsSpriteBeingHeldBySprite2(token.m_first, token.m_second)) {
			pet.ResetStack((ResetType)1, 5);
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)0);
			return;
		}
		XTPoint<int> point = pet.GetSpriteLocation1(token.m_first);
		if (Distance(token.m_vars.m_70, point) > pet.m_internals.m_0000) {
			AlpoSprite *holder = pet.GetSpriteHoldingSprite1(token.m_first);
			if (!holder) {
				pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)12);
				return;
			}
			if (pet.IsThisAPet(holder)) {
				int goal;
				int plan;
				AlpoSprite *first, *second;
				pet.GetGoalInfo5(holder, &goal, &plan, &first, &second);
				if (plan != 0x42) {
					pet.m_goalManager->PlanFailure();
					return;
				}
			}
		}
		break;
	}
	case 30:
		if (pet.IsThisAPet(token.m_second))
			((PetSprite *)&*token.m_second)->PushEvent((EventName)0x18, g_EmptySprite, &pet);
		if (++token.m_vars.m_tries >= 2 && PercentChance(pet.MapTraitToRange((BehaviorTrait)2, 25, 75))) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)72);
			return;
		}
		pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)28);
		return;
	case 32:
		pet.PlayDogAction4(0x149, true, token.m_first, token.m_second);
		break;
	case 33:
		if (pet.IsSpriteBeingHeldBySprite2(token.m_first, token.m_second) || (!pet.AmIAttachedToSprite1(token.m_first) && token.m_vars.m_80 != pet.GetSpriteLocation1(token.m_first))) {
			pet.ResetStack((ResetType)1, 5);
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)0);
			return;
		}
		if (token.m_vars.m_88 != pet.GetSpriteLocation1(token.m_second) && pet.GetDistanceToSprite1(token.m_second) < 200) {
			if (!pet.AmIAttachedToSprite1(token.m_first)) {
				pet.ResetStack((ResetType)1, 5);
				pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)36);
				return;
			}
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)40);
			return;
		}
		if (PercentChance(5)) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)72);
			return;
		}
		break;
	case 36:
		pet.ResetPickUpVariables0();
		pet.PickUpSprite4(token.m_first, (UAction)0x4c, 0, false);
		break;
	case 39:
		pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)0);
		return;
	case 40: {
		pet.ResetLocomoteVariables0();
		pet.TargetACornerToAvoidSprite(token.m_second, &corner);
		pet.m_locomote.m_0016 = true;
		pet.m_locomote.m_7c = token.m_second;
		pet.LocomoteToPoint2(corner.x, corner.y);
		break;
	}
	case 44:
		pet.WaitAndWatchSprite3(token.m_second, (UAction)1, true);
		break;
	case 45:
		if (pet.GetDistanceToSprite1(token.m_second) < pet.m_internals.m_0000 * 2) {
			if (PercentChance(50)) {
				pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)40);
				return;
			}
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)46);
			return;
		}
		break;
	case 46:
		token.m_vars.m_6d = false;
		pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)20);
		return;
	case 48:
		token.m_4c = 0;
		pet.ResetDockingVariables0();
		pet.PounceOnSprite1(token.m_first);
		break;
	case 51:
		pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)0);
		return;
	case 52:
		pet.ResetPickUpVariables0();
		pet.PickUpSprite4(token.m_first, (UAction)0x5a, 0, false);
		break;
	case 53:
		if (!pet.AmIAttachedToSprite1(token.m_first)) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)0);
			return;
		}
		break;
	case 54:
		pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)20);
		return;
	case 55:
		pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)0);
		return;
	case 56: {
		pet.ResetLocomoteVariables0();
		int left = g_ShlGlobals->m_screen.left + pet.m_internals.m_0000 * 2;
		int right = g_ShlGlobals->m_screen.right - pet.m_internals.m_0000 * 2;
		if (left > right)
			left = right = Width(g_ShlGlobals->m_screen) / 2 + g_ShlGlobals->m_screen.left;
		int x = rand2(left, right);
		int y = pet.GetSpriteLocation1(token.m_first).y + pet.m_internals.m_0000;
		pet.m_locomote.m_0016 = true;
		pet.m_locomote.m_0015 = false;
		pet.LocomoteToPoint2(x, y);
		if (index != token.m_index)
			return;
		pet.LookAtSprite1(token.m_first);
		break;
	}
	case 57:
		if (pet.GetSpriteSpeed1(token.m_first) <= 0) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)12);
			return;
		}
		break;
	case 60:
		pet.WaitAndWatchSprite3(token.m_first, (UAction)0x1e, false);
		break;
	case 61: {
		if (pet.GetSpriteSpeed1(token.m_first) <= 0) {
			pet.ResetStack((ResetType)1, 5);
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)12);
			return;
		}
		XTPoint<int> here = pet.GetSpriteLocation1(&pet);
		XTPoint<int> there = pet.GetSpriteLocation1(token.m_first);
		if (pet.GetAdjValue((EAdj)1) == 1 && here.y - there.y < pet.m_internals.m_0000 * 2 && Magnitude(here.x - there.x) < pet.m_internals.m_0000) {
			int neutral = pet.m_neutral;
			if (neutral == pet.MapFromUNeutral((UNeutral)11)) {
				pet.ResetStack((ResetType)1, 5);
				pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)64);
				return;
			}
		}
		if (here.y - there.y <= pet.m_internals.m_0000 * 2 && here.y - there.y >= 25) {
			if (pet.IsSpriteBeingHeldBySprite2(token.m_first, token.m_second)) {
				pet.ResetStack((ResetType)1, 5);
				pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)0);
				return;
			}
		} else {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)56);
			return;
		}
		break;
	}
	case 62:
		pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)60);
		return;
	case 64:
		token.m_4c = 0;
		pet.ResetDockingVariables0();
		pet.m_3ccc = pet.GetAndrewFuturePoint(7, pet.GetSpriteDrawPointLog(token.m_first, 0), pet.GetSpriteDrawPointLog(token.m_first, 1));
		pet.SkidorJumpDockToSprite2(token.m_first, (UAction)0x39);
		break;
	case 65:
		if (pet.IsSpriteBeingHeldBySprite2(token.m_first, token.m_second)) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)0);
			return;
		}
		break;
	case 66:
		if (token.m_3c > 15 && PercentChance(pet.MapTraitToRange((BehaviorTrait)2, 3, 8))) {
			pet.HandleRewarded(pet.m_goalManager->GetActiveGoalToken()->m_first, g_EmptySprite, true, false);
			pet.m_goalManager->PlanSuccess();
			return;
		}
		pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)12);
		return;
	case 67:
		pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)68);
		return;
	case 68:
		pet.WaitAndWatchSprite3(token.m_first, (UAction)1, false);
		break;
	case 70:
		pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)56);
		return;
	case 72:
		pet.HandleRewarded(pet.m_goalManager->GetActiveGoalToken()->m_first, g_EmptySprite, true, false);
		pet.m_goalManager->PlanSuccess();
		return;
	case 76:
		pet.ResetDockingVariables0();
		pet.m_3c74 = 74;
		pet.BounceDockToSprite2(token.m_first, -1);
		break;
	case 79:
		pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)0);
		return;
	case 80:
		pet.ResetPickUpVariables0();
		pet.PickUpSprite4(token.m_first, (UAction)0x4c, 0, false);
		break;
	case 82:
		pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)20);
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

PlanPlayWithCapturedSprite::PlanPlayWithCapturedSprite() : Plan((PetPlanName)-1, PetPlanNameStrings[67], 'DEF ')
{
}

PlanPlayWithCapturedSprite::PlanPlayWithCapturedSprite(const PlanPlayWithCapturedSprite &other) : Plan(other)
{
}

void PlanPlayWithCapturedSprite::Execute(CharacterSprite &sprite, PlanToken &token)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	int index = token.m_index;
	if (!token.m_state) {
		token.m_state = 1;
		int ball = GetTargetBall(pet);
		if (ball == pet.MapFromUBall((UBall)20)) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)4);
			return;
		}
	}
	switch (token.m_step) {
	case 0:
		pet.ResetPickUpVariables0();
		pet.m_3cc8 = pet.MapFromUBall((UBall)20);
		pet.PickUpSprite4(token.m_first, (UAction)0x5c, 0, false);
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
	if (token.m_step % 4 == 1 && !pet.AmIAttachedToSprite1(token.m_first)) {
		pet.m_goalManager->PlanFailure();
		return;
	}
	if (token.m_step % 4 == 2) {
		token.m_state = 5;
		pet.m_goalManager->UpdatePlan(token);
	} else if (token.m_step % 4 == 3)
		pet.m_goalManager->PlanFailure();
}

PlanPostMating::PlanPostMating() : Plan((PetPlanName)-1, PetPlanNameStrings[68], 'DEF ')
{
}

PlanPostMating::PlanPostMating(const PlanPostMating &other) : Plan(other)
{
}

void PlanPostMating::Execute(CharacterSprite &, PlanToken &)
{
}

PlanPotatoBug::PlanPotatoBug() : Plan((PetPlanName)-1, PetPlanNameStrings[69], 'DEF ')
{
}

PlanPotatoBug::PlanPotatoBug(const PlanPotatoBug &other) : Plan(other)
{
}

void PlanPotatoBug::Execute(CharacterSprite &sprite, PlanToken &token)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	int index = token.m_index;
	if (!token.m_state)
		token.m_state = 1;
	switch (token.m_step) {
	case 0:
		pet.PlayUAction4((UAction)0x1e2, false, token.m_first, token.m_second, true);
		break;
	case 4: {
		const XTPoint<int> &location = pet.GetSpriteLocation1(&pet);
		XTPoint<int> point = location;
		ProjectPoint(&point, pet.GetSpriteRotation1(&pet), (long)(pet.m_internals.m_0000 * 2.2));
		if (IsInside(point, g_ShlGlobals->m_screen) && !PercentChance(20))
			pet.PotatoBug2(0x1e7, 50);
		else {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)8);
			return;
		}
		break;
	}
	case 6:
		pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)12);
		return;
	case 8:
		pet.PotatoBug2(0x1e8, 0);
		break;
	case 12:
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

PlanPushWithNose::PlanPushWithNose() : Plan((PetPlanName)-1, PetPlanNameStrings[70], 'DEF ')
{
}

PlanPushWithNose::PlanPushWithNose(const PlanPushWithNose &other) : Plan(other)
{
}

void PlanPushWithNose::Execute(CharacterSprite &sprite, PlanToken &token)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	int index = token.m_index;
	if (!token.m_state) {
		token.m_state = 1;
		pet.m_4ba4 = 0;
		if (token.m_first->GetAdjValue((EAdj)8) == 100) {
			pet.m_goalManager->PlanFailure();
			return;
		}
	}
	switch (token.m_step) {
	case 0:
		pet.DetachSprites(-1, 0x29a);
		pet.ResetLocomoteVariables0();
		pet.m_locomote.m_headTrack = (HeadTrackMode)1;
		pet.m_locomote.m_mostTurn = 32;
		pet.LocomoteToSprite1(token.m_first);
		break;
	case 4:
		token.m_4c = 0;
		pet.ResetDockingVariables0();
		pet.m_fudgers[43].SetFudgerNow(100);
		pet.m_4ae4->SetDrawPoint(pet.GetSpriteLocation1(token.m_first));
		pet.m_3cb8 = pet.MapFromUBall((UBall)0x18);
		pet.SetHeadTracking(true, token.m_first, (HeadTrackMode)1, 2500, false);
		pet.BounceDockToSprite2(pet.m_4ae4, -1);
		break;
	case 6:
		pet.m_4ba4 = 0;
		break;
	case 7:
		if (pet.m_4ba4 >= 3) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)24);
			return;
		}
		pet.m_4ba4++;
		pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)0);
		return;
	case 8:
		pet.m_4b9a = true;
		pet.LookForward();
		if (pet.GetDistanceToSprite1(token.m_first) > pet.m_internals.m_0000) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)24);
			return;
		}
		pet.PlayUAction4((UAction)0x56, false, token.m_first, token.m_second, true);
		token.m_vars.m_tries++;
		break;
	case 12:
		pet.LookAtSprite1(token.m_first);
		pet.WaitAndWatchSprite3(token.m_first, (UAction)PickFrom2(0x1b, 2), true);
		break;
	case 13:
		if (token.m_first->GetSpeed() == 0) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)16);
			return;
		}
		if (token.m_40 >= 10) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)24);
			return;
		}
		break;
	case 14:
		pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)12);
		return;
	case 16:
		pet.m_4b9a = false;
		if ((!token.m_second || token.m_second == XTSmartPtr<AlpoSprite *>(g_EmptySprite)) && token.m_vars.m_tries < 4 && PercentChance((16 - token.m_vars.m_tries) * 5)) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)0);
			return;
		}
		break;
	case 20:
		pet.HandleRewarded(pet.m_goalManager->GetActiveGoalToken()->m_first, g_EmptySprite, true, false);
		pet.m_goalManager->PlanSuccess();
		return;
	case 24:
		pet.m_goalManager->PlanFailure();
		return;
	}
	if (index != token.m_index)
		return;
	if (token.m_step % 4 == 1 && token.m_first && (pet.GetSpriteHoldingSprite1(token.m_first) || pet.IsSpriteInContainer1(token.m_first))) {
		pet.m_goalManager->PlanFailure();
		return;
	}
	if (token.m_step % 4 == 2) {
		token.m_state = 5;
		pet.m_goalManager->UpdatePlan(token);
	} else if (token.m_step % 4 == 3)
		pet.m_goalManager->PlanFailure();
}

PlanPutToBed::PlanPutToBed() : Plan((PetPlanName)-1, PetPlanNameStrings[71], 'DEF ')
{
}

PlanPutToBed::PlanPutToBed(const PlanPutToBed &other) : Plan(other)
{
}

void PlanPutToBed::Execute(CharacterSprite &sprite, PlanToken &token)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	int index = token.m_index;
	if (!token.m_state) {
		token.m_state = 1;
		if (token.m_28 == 1) {
			GoalManager *manager = ((PetSprite *)&*token.m_second)->m_goalManager;
			GoalToken *goal = pet.m_goalManager->GetActiveGoalToken();
			manager->AddGoal(GoalToken(0x4b, goal->m_38, &pet, &pet, 0, 0, 0));
		} else {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)24);
			return;
		}
	}
	switch (token.m_step) {
	case 0:
		pet.ResetLocomoteVariables0();
		pet.m_locomote.m_mostTurn = 32;
		pet.m_locomote.m_reach = pet.m_internals.m_0000 / 2;
		pet.LocomoteToSprite1(token.m_first);
		break;
	case 1:
		if (token.m_40 >= 20) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)8);
			return;
		}
		break;
	case 4:
		token.m_4c = 0;
		pet.ResetDockingVariables0();
		pet.m_fudgers[43].SetFudgerNow(100);
		pet.m_3cb8 = pet.MapFromUBall((UBall)0x1c);
		pet.m_3c88 = rand2(32, 64);
		pet.m_3c78 = 20;
		pet.BounceDockToSprite2(token.m_first, -1);
		break;
	case 5:
		if (token.m_40 >= 15) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)8);
			return;
		}
		break;
	case 7:
		pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)0);
		return;
	case 8:
		token.m_second->SetDepth(token.m_first, 3);
		pet.DropSprite2((UAction)0x4e, 0);
		break;
	case 12:
		if (PercentChance(1) && !((PetSprite *)&*token.m_second)->GetIsNewborn() && !pet.GetIsNewborn())
			pet.PlayMaltoUAction4((UAction)0x161, (UAction)0x162, false, token.m_second);
		else
			pet.PlayMaltoUAction4((UAction)0x163, (UAction)0x164, false, token.m_second);
		break;
	case 16:
		if (token.m_28 == 0)
			pet.PlayUAction4((UAction)0x1c7, false, token.m_first, token.m_second, true);
		else {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)20);
			return;
		}
		break;
	case 20:
		pet.HandleRewarded(pet.m_goalManager->GetActiveGoalToken()->m_first, g_EmptySprite, true, false);
		pet.m_goalManager->PlanSuccess();
		return;
	case 24:
		token.m_4c = 0;
		pet.WaitAndWatchSprite3(token.m_second, (UAction)0x1b, true);
		break;
	case 25:
		if (((PetSprite *)&*token.m_second)->m_goalManager->GetActiveGoalToken()->m_plan.m_step >= 12) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)12);
			return;
		}
		if (token.m_40 > 10)
			pet.m_goalManager->PlanFailure();
		else
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)24);
		return;
	case 26:
		pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)24);
		return;
	}
	if (index != token.m_index)
		return;
	if (token.m_step % 4 == 1) {
		if (((PetSprite *)&*token.m_second)->m_goalManager->GetActiveGoalToken()->m_index != 0x4b) {
			pet.m_goalManager->PlanFailure();
			return;
		}
		if (token.m_28 == 1) {
			if (token.m_step < 8 && pet.GetPetIAmCarrying() != token.m_second) {
				pet.m_goalManager->PlanFailure();
				return;
			}
			if (pet.IsSpriteInContainer1(token.m_first) || pet.GetSpriteHoldingSprite1(token.m_first)) {
				pet.m_goalManager->PlanFailure();
				return;
			}
		}
	}
	if (token.m_step % 4 == 2) {
		token.m_state = 5;
		pet.m_goalManager->UpdatePlan(token);
	} else if (token.m_step % 4 == 3) {
		token.m_second->ResetStack((ResetType)0, 5);
		pet.m_goalManager->PlanFailure();
	}
}

PlanReactToSound::PlanReactToSound() : Plan((PetPlanName)-1, PetPlanNameStrings[72], 'DEF ')
{
}

PlanReactToSound::PlanReactToSound(const PlanReactToSound &other) : Plan(other)
{
}

void PlanReactToSound::Execute(CharacterSprite &sprite, PlanToken &token)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	int index = token.m_index;
	if (!token.m_state) {
		token.m_state = 1;
		token.m_vars.m_50 = rand2(5, 12);
		pet.EyesWideOpen();
		int rotation = pet.GetSpriteRotation1(&pet);
		if ((rotation < 0 ? -rotation : rotation) > 95 && PercentChance(70)) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)8);
			return;
		}
	}
	VoicePhraseToken phrase;
	int time = token.m_3c + 1;
	if (pet.m_voicePhrases.GetPhrase(0, phrase))
		time = pet.GetSecondsSinceFrame(phrase.m_0008);
	token.m_vars.m_tries--;
	switch (token.m_step) {
	case 0:
		pet.LookAtUserEarCock();
		pet.PlayUAction4((UAction)token.m_28, true, token.m_first, token.m_second, true);
		break;
	case 4:
		pet.HandleRewarded(pet.m_goalManager->GetActiveGoalToken()->m_first, g_EmptySprite, true, false);
		pet.m_goalManager->PlanSuccess();
		return;
	case 8:
		pet.LookAtUser();
		if (PercentChance(50))
			pet.BounceToRotation1(pet.GetSpriteRotation1(&pet) < 0 ? rand2(-64, 0) : rand2(0, 64));
		else
			pet.PlayUAction4((UAction)0x23, true, token.m_first, token.m_second, true);
		break;
	case 10:
		pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)0);
		return;
	}
	if (index != token.m_index)
		return;
	if (token.m_step % 4 == 1 && time > 7) {
		pet.m_goalManager->PlanFailure();
		return;
	}
	if (token.m_step % 4 == 2) {
		token.m_state = 5;
		pet.m_goalManager->UpdatePlan(token);
	} else if (token.m_step % 4 == 3)
		pet.m_goalManager->PlanFailure();
}

PlanRideOnSprite::PlanRideOnSprite() : Plan((PetPlanName)-1, PetPlanNameStrings[73], 'DEF ')
{
}

PlanRideOnSprite::PlanRideOnSprite(const PlanRideOnSprite &other) : Plan(other)
{
}

void PlanRideOnSprite::Execute(CharacterSprite &sprite, PlanToken &token)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	int index = token.m_index;
	if (!token.m_state) {
		token.m_state = 1;
		token.m_vars.m_tries = 0;
	}
	switch (token.m_step) {
	case 0:
		pet.ResetLocomoteVariables0();
		pet.m_locomote.m_gait = 3;
		pet.m_locomote.m_topSpeed = -1;
		pet.LocomoteToSprite1(token.m_first);
		break;
	case 1:
		if (pet.m_locomote.m_catchAction != -1) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)4);
			return;
		}
		if (pet.GetSpriteSpeed1(token.m_first) < 5) {
			pet.m_goalManager->PlanFailure();
			return;
		}
		break;
	case 2:
		pet.m_goalManager->PlanFailure();
		return;
	case 4:
		token.m_4c = 0;
		pet.RideOnSprite1(token.m_first);
		break;
	case 7:
		if (++token.m_vars.m_tries >= 2 && PercentChance(50)) {
			pet.m_goalManager->PlanFailure();
			return;
		}
		pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)0);
		return;
	case 8:
		pet.HandleRewarded(pet.m_goalManager->GetActiveGoalToken()->m_first, g_EmptySprite, true, false);
		pet.m_goalManager->PlanSuccess();
		return;
	}
	if (index != token.m_index)
		return;
	if (token.m_step % 4 == 1) {
		if (pet.IsSpriteInContainer1(token.m_first) || pet.GetSpriteHoldingSprite1(token.m_first)) {
			pet.m_goalManager->PlanFailure();
			return;
		}
	}
	if (token.m_step % 4 == 2) {
		token.m_state = 5;
		pet.m_goalManager->UpdatePlan(token);
	} else if (token.m_step % 4 == 3)
		pet.m_goalManager->PlanFailure();
}

PlanRollOnGround::PlanRollOnGround() : Plan((PetPlanName)-1, PetPlanNameStrings[74], 'DEF ')
{
}

PlanRollOnGround::PlanRollOnGround(const PlanRollOnGround &other) : Plan(other)
{
}

void PlanRollOnGround::Execute(CharacterSprite &sprite, PlanToken &token)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	int index = token.m_index;
	if (!token.m_state)
		token.m_state = 1;
	switch (token.m_step) {
	case 0: {
		const XRegion &region = g_Oberon.m_0004->GetAdjRegion((EAreaAdj)8);
		if (region.GetN() <= 0) {
			pet.m_goalManager->PlanFailure();
			return;
		}
		pet.m_4b88 = region[Random() % region.GetN()];
		token.m_vars.m_70.x = rand2(pet.m_4b88.left, pet.m_4b88.right);
		token.m_vars.m_70.y = rand2(pet.m_4b88.top, pet.m_4b88.bottom);
		pet.ResetLocomoteVariables0();
		pet.LocomoteToPoint2(token.m_vars.m_70.x, token.m_vars.m_70.y);
		break;
	}
	case 4:
		token.m_4c = 0;
		pet.PlayUAction4((UAction)0x1aa, false, token.m_first, token.m_second, true);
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

PlanRunAround::PlanRunAround() : Plan((PetPlanName)-1, PetPlanNameStrings[75], 'DEF ')
{
}

PlanRunAround::PlanRunAround(const PlanRunAround &other) : Plan(other)
{
}

void PlanRunAround::Execute(CharacterSprite &sprite, PlanToken &token)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	int index = token.m_index;
	if (!token.m_state)
		token.m_state = 1;
	switch (token.m_step) {
	case 0: {
		if (token.m_28 == 0x24) {
			pet.m_4b88 = g_ShlGlobals->m_screen;
			pet.m_4ae4->SetDrawPoint(MakePoint(Width(g_ShlGlobals->m_screen) / 2 + g_ShlGlobals->m_screen.left, pet.m_4b88.bottom + 1000));
			pet.m_4b88.left += 50;
			pet.m_4b88.right -= 50;
			pet.m_4b88.top = pet.m_4b88.bottom - 50;
			pet.m_4b88.bottom -= 25;
		} else {
			const XRegion &region = g_Oberon.m_0004->GetAdjRegion((EAreaAdj)4);
			if (region.GetN() <= 0) {
				pet.m_goalManager->PlanFailure();
				return;
			}
			pet.m_4b88 = region[Random() % region.GetN()];
		}
		token.m_vars.m_70.x = PickFrom2(pet.m_4b88.left, pet.m_4b88.right);
		pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)4);
		return;
	}
	case 4:
		token.m_4c = 0;
		pet.ResetLocomoteVariables0();
		pet.m_locomote.m_0016 = true;
		pet.m_locomote.m_reach = pet.m_internals.m_0000 * 2;
		pet.m_locomote.m_area = (ScreenArea)2;
		token.m_vars.m_70.x = token.m_vars.m_70.x == pet.m_4b88.left ? pet.m_4b88.right : pet.m_4b88.left;
		token.m_vars.m_70.y = PickFrom2(pet.m_4b88.top, pet.m_4b88.bottom);
		pet.LocomoteToPoint2(token.m_vars.m_70.x, token.m_vars.m_70.y);
		break;
	case 5:
		if (token.m_28 == 0x24)
			pet.LookAtSprite1(pet.m_4ae4);
		break;
	case 6:
		if (token.m_28 == 0x24) {
			if (token.m_3c < rand2(4, 7)) {
				pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)4);
				return;
			}
			if (pet.AmIDoglike() && PercentChance(50)) {
				pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)12);
				return;
			}
		} else {
			if (token.m_3c < 15 || PercentChance(50)) {
				pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)4);
				return;
			}
		}
		break;
	case 8:
		pet.HandleRewarded(pet.m_goalManager->GetActiveGoalToken()->m_first, g_EmptySprite, true, false);
		pet.m_goalManager->PlanSuccess();
		return;
	case 12:
		pet.PlayDogAction4(0x7d, true, token.m_first, token.m_second);
		break;
	case 14:
		pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)8);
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

PlanRunAwayFlirt::PlanRunAwayFlirt() : Plan((PetPlanName)-1, PetPlanNameStrings[76], 'DEF ')
{
}

PlanRunAwayFlirt::PlanRunAwayFlirt(const PlanRunAwayFlirt &other) : Plan(other)
{
}

void PlanRunAwayFlirt::Execute(CharacterSprite &sprite, PlanToken &token)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	int index = token.m_index;
	XTPoint<int> corner, onscreen;
	if (!token.m_state) {
		token.m_state = 1;
		token.m_vars.m_tries = 0;
		if (token.m_28 == 1) {
			GoalManager *manager = ((PetSprite *)(AlpoSprite *)token.m_second)->m_goalManager;
			GoalToken *active = pet.m_goalManager->GetActiveGoalToken();
			manager->AddGoal(GoalToken(13, active->m_38, &pet, &pet, 0, 0, 0));
		}
	}
	switch (token.m_step) {
	case 0:
		pet.EyesPleased();
	case 40:
		pet.PlayUAction4((UAction)0x1d6, false, token.m_first, token.m_second, true);
		break;
	case 4:
		pet.ResetLocomoteVariables0();
		pet.m_locomote.m_reach = pet.m_internals.m_0000 * 3;
		pet.m_locomote.m_7c = token.m_second;
		pet.m_locomote.m_mostTurn = 32;
		pet.m_locomote.m_sound = (PetSoundType)5;
		pet.LocomoteToSprite1(token.m_second);
		break;
	case 5:
		if (token.m_40 > 5) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)8);
			return;
		}
		break;
	case 8:
		pet.GimmeSpace0();
		break;
	case 12:
		pet.LookAtSprite1(token.m_second);
		pet.PlayUAction4((UAction)0x1dc, false, token.m_first, token.m_second, true);
		break;
	case 14:
		if (((PetSprite *)(AlpoSprite *)token.m_second)->m_goalManager->GetActiveGoalToken()->m_index == 13)
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)16);
		else
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)12);
		return;
	case 16:
		pet.ResetLocomoteVariables0();
		pet.TargetACornerToAvoidSprite(token.m_second, &corner);
		pet.m_locomote.m_7c = token.m_second;
		pet.m_locomote.m_0018 = true;
		pet.m_locomote.m_sound = (PetSoundType)31;
		token.m_vars.m_tries = 0;
		pet.LocomoteToPoint2(corner.x, corner.y);
		break;
	case 20:
		pet.ResetLocomoteVariables0();
		pet.TargetACornerToAvoidSprite(token.m_second, &corner);
		pet.m_locomote.m_7c = token.m_second;
		pet.m_locomote.m_0018 = true;
		pet.m_locomote.m_sound = (PetSoundType)31;
		pet.LocomoteToPoint2(corner.x, corner.y);
		break;
	case 22:
		if (token.m_vars.m_tries <= 2 && PercentChance(40)) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)20);
			return;
		}
		break;
	case 24:
		if (!pet.GetOnscreenIfNeeded(&onscreen)) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)28);
			return;
		}
		pet.ResetLocomoteVariables0();
		pet.LocomoteToPoint2(onscreen.x, onscreen.y);
		break;
	case 28:
		pet.LookAtSprite1(token.m_second);
		pet.PlayUAction4((UAction)0x1d6, false, token.m_first, token.m_second, true);
		break;
	case 32:
		pet.ResetLocomoteVariables0();
		pet.TargetACornerToAvoidSprite(token.m_second, &corner);
		pet.m_locomote.m_7c = token.m_second;
		pet.m_locomote.m_0018 = true;
		pet.m_locomote.m_sound = (PetSoundType)31;
		pet.ResetStack((ResetType)0, 5);
		pet.LocomoteToPoint2(corner.x, corner.y);
		break;
	case 36:
		pet.ResetLocomoteVariables0();
		pet.TargetACornerToAvoidSprite(token.m_second, &corner);
		pet.m_locomote.m_7c = token.m_second;
		pet.m_locomote.m_0018 = true;
		pet.m_locomote.m_sound = (PetSoundType)31;
		pet.ResetStack((ResetType)0, 5);
		token.m_vars.m_tries++;
		pet.LocomoteToPoint2(corner.x, corner.y);
		break;
	case 38:
		if (token.m_vars.m_tries <= 2 && PercentChance(25)) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)32);
			return;
		}
		break;
	case 44:
		pet.HandleRewarded(pet.m_goalManager->GetActiveGoalToken()->m_first, g_EmptySprite, true, false);
		pet.m_goalManager->PlanSuccess();
		return;
	}
	if (index != token.m_index)
		return;
	if (token.m_step % 4 == 1 && token.m_3c > 10 && ((PetSprite *)(AlpoSprite *)token.m_second)->m_goalManager->GetActiveGoalToken()->m_index != 13) {
		pet.HandleRewarded(pet.m_goalManager->GetActiveGoalToken()->m_first, g_EmptySprite, true, false);
		pet.m_goalManager->PlanSuccess();
		return;
	}
	if (token.IsStepDone()) {
		token.m_state = 5;
		pet.m_goalManager->UpdatePlan(token);
	} else if (token.IsStepFailed())
		pet.m_goalManager->PlanFailure();
}

PlanRunAwayFromSprite::PlanRunAwayFromSprite() : Plan((PetPlanName)-1, PetPlanNameStrings[77], 'DEF ')
{
}

PlanRunAwayFromSprite::PlanRunAwayFromSprite(const PlanRunAwayFromSprite &other) : Plan(other)
{
}

void PlanRunAwayFromSprite::Execute(CharacterSprite &sprite, PlanToken &token)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	int index = token.m_index;
	if (!token.m_state) {
		token.m_state = 1;
		if (pet.GetSpriteHoldingSprite1(token.m_first) == &pet)
			pet.DetachSprites(-1, 0x29a);
	}
	switch (token.m_step) {
	case 0:
		token.m_vars.m_b8 = pet.AmICatlike() ? PickFrom3(29, 28, 1) : 1;
		if (pet.GetDistanceToSprite1(token.m_first) < pet.m_internals.m_0000 * 2 || PercentChance(70)) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)4);
			return;
		}
		pet.PlayUAction4((UAction)0x1dc, false, token.m_first, token.m_second, true);
		break;
	case 1:
		if (pet.GetDistanceToSprite1(token.m_first) < pet.m_internals.m_0000 * 2) {
			pet.ResetStack((ResetType)1, 5);
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)4);
			return;
		}
		break;
	case 4: {
		pet.ResetLocomoteVariables0();
		XTPoint<int> point;
		pet.TargetACornerToAvoidSprite(token.m_first, &point);
		pet.m_locomote.m_7c = token.m_first;
		pet.m_locomote.m_gait = 8;
		pet.m_locomote.m_sound = (PetSoundType)(token.m_28 != 0 && pet.AmIDoglike() ? 33 : 22);
		pet.ResetStack((ResetType)0, 5);
		pet.LocomoteToPoint2(point.x, point.y);
		pet.PushUAction((UAction)0x60);
		break;
	}
	case 5:
		if (token.m_40 > 1 && pet.m_locomote.m_sound == 33) {
			pet.m_locomote.m_sound = (PetSoundType)22;
			token.m_28 = 0;
		}
		break;
	case 8:
		token.m_28 = 0;
		pet.WaitAndWatchSprite3(token.m_first, (UAction)token.m_vars.m_b8, false);
		break;
	case 9:
		if (pet.GetDistanceToSprite1(token.m_first) < pet.m_internals.m_0000 * 2) {
			pet.ResetStack((ResetType)0, 5);
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)0);
			return;
		}
		break;
	case 10:
		pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)8);
		return;
	}
	if (index != token.m_index)
		return;
	if (token.m_step % 4 == 1) {
		if (pet.IsSpriteInContainer1(token.m_first)) {
			pet.HandleRewarded(pet.m_goalManager->GetActiveGoalToken()->m_first, g_EmptySprite, true, false);
			pet.m_goalManager->PlanSuccess();
			return;
		}
		if (token.m_3c > 10 && (!pet.IsThisAPet(token.m_first) || ((PetSprite *)&*token.m_first)->m_goalManager->GetActiveGoalToken()->m_index != 0xe)) {
			pet.HandleRewarded(pet.m_goalManager->GetActiveGoalToken()->m_first, g_EmptySprite, true, false);
			pet.m_goalManager->PlanSuccess();
			return;
		}
	}
	if (token.IsStepDone()) {
		token.m_state = 5;
		pet.m_goalManager->UpdatePlan(token);
	} else if (token.IsStepFailed())
		pet.m_goalManager->PlanFailure();
}

PlanScarePet::PlanScarePet() : Plan((PetPlanName)-1, PetPlanNameStrings[78], 'DEF ')
{
}

PlanScarePet::PlanScarePet(const PlanScarePet &other) : Plan(other)
{
}

void PlanScarePet::Execute(CharacterSprite &sprite, PlanToken &token)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	int index = token.m_index;
	if (!token.m_state) {
		token.m_state = 1;
		if (!token.m_28) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)40);
			return;
		}
		((PetSprite *)&*token.m_second)->PushEvent((EventName)0x1e, g_EmptySprite, &pet);
	}
	switch (token.m_step) {
	case 0:
		pet.ResetLocomoteVariables0();
		pet.m_locomote.m_7c = token.m_second;
		pet.LocomoteToPoint2(PercentChance(50) ? g_ShlGlobals->m_screen.left + 50 : g_ShlGlobals->m_screen.right - 50, g_ShlGlobals->m_screen.top + 20);
		pet.EyesMean();
		break;
	case 4:
		pet.WaitAndWatchSprite3(token.m_second, (UAction)1, false);
		break;
	case 6:
		if (((PetSprite *)&*token.m_second)->m_goalManager->GetActiveGoalToken()->m_plan.m_step >= 48 && PercentChance(50)) {
			pet.ResetStack((ResetType)0, 5);
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)8);
			return;
		}
		pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)4);
		return;
	case 8:
		if (Magnitude(pet.GetSpriteRotation1(token.m_second)) > 50) {
			pet.m_goalManager->PlanFailure();
			return;
		}
		pet.ResetLocomoteVariables0();
		pet.m_locomote.m_0015 = false;
		pet.m_locomote.m_reach = pet.m_internals.m_0000;
		pet.m_locomote.m_mostTurn = 0x20;
		pet.m_locomote.m_gait = 6;
		pet.LocomoteToSprite1(token.m_second);
		break;
	case 9:
		if (pet.GetSpriteLocation1(&pet).y > pet.GetSpriteLocation1(token.m_second).y) {
			pet.m_goalManager->PlanFailure();
			return;
		}
		break;
	case 12:
		pet.ResetLocomoteVariables0();
		pet.m_locomote.m_0015 = false;
		pet.m_locomote.m_reach = 0;
		pet.m_locomote.m_mostTurn = 0x20;
		pet.m_locomote.m_gait = 7;
		pet.LocomoteToSprite1(token.m_second);
		break;
	case 13:
		if (pet.GetSpriteDrawRect1(&pet).DoesIsect(pet.GetSpriteDrawRect1(token.m_second))) {
			pet.ResetStack((ResetType)0, 5);
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)16);
			return;
		}
		if (pet.GetSpriteLocation1(&pet).y > pet.GetSpriteLocation1(token.m_second).y) {
			pet.m_goalManager->PlanFailure();
			return;
		}
		break;
	case 16:
		pet.PlayUAction4((UAction)0x1d5, false, token.m_second, token.m_second, true);
		break;
	case 20:
		pet.ResetLocomoteVariables0();
		pet.m_locomote.m_7c = token.m_second;
		pet.m_locomote.m_0016 = true;
		pet.LocomoteToPoint2(PercentChance(50) ? g_ShlGlobals->m_screen.left + 50 : g_ShlGlobals->m_screen.right - 50, g_ShlGlobals->m_screen.top + 20);
		pet.EyesMean();
		break;
	case 40: {
		pet.ResetLocomoteVariables0();
		pet.m_locomote.m_0014 = PercentChance(25);
		int size = pet.m_internals.m_0000;
		const XTRect<int, long> &screen = g_ShlGlobals->m_screen;
		pet.LocomoteToPoint2(rand2(screen.left + size, screen.right - size), rand2((screen.bottom - screen.top) / 2 + g_ShlGlobals->m_screen.top, g_ShlGlobals->m_screen.bottom - size));
		break;
	}
	case 42:
		if (Magnitude(pet.GetSpriteRotation1(&pet)) < 32) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)48);
			return;
		}
		token.m_vars.m_50 = rand2(-32, 32);
		break;
	case 44:
		pet.LookForward();
		pet.BounceToRotation1(token.m_vars.m_50);
		break;
	case 47:
		if (token.m_40 > 10) {
			pet.m_goalManager->PlanFailure();
			return;
		}
		pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)44);
		return;
	case 48:
		pet.PlayUAction4((UAction)0x1be, false, token.m_second, token.m_second, true);
		break;
	case 50:
		if (((PetSprite *)&*token.m_second)->m_goalManager->GetActiveGoalToken()->m_plan.m_step >= 20) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)52);
			return;
		}
		pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)48);
		return;
	case 52:
		pet.m_internals.m_0031 = false;
		pet.WaitAndWatchSprite3(token.m_second, (UAction)1, false);
		pet.EyesMean();
		break;
	case 54:
		if (PercentChance(50)) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)52);
			return;
		}
		break;
	case 24:
	case 56:
		pet.HandleRewarded(pet.m_goalManager->GetActiveGoalToken()->m_first, g_EmptySprite, true, false);
		pet.m_goalManager->PlanSuccess();
		return;
	}
	if (index != token.m_index)
		return;
	if (token.m_step % 4 == 1) {
		if (pet.IsSpriteInContainer1(token.m_second) || pet.IsSpriteBeingHeldByCursor1(token.m_second) || ((PetSprite *)(AlpoSprite *)token.m_second)->m_internals.m_isBehindPetDoor) {
			pet.m_goalManager->PlanFailure();
			return;
		}
		if (token.m_step > 0 && ((PetSprite *)&*token.m_second)->m_goalManager->GetActiveGoalToken()->m_plan.m_index != token.m_index) {
			pet.m_goalManager->PlanFailure();
			return;
		}
	}
	if (token.IsStepDone()) {
		token.m_state = 5;
		pet.m_goalManager->UpdatePlan(token);
	} else if (token.IsStepFailed())
		pet.m_goalManager->PlanFailure();
}

PlanSharpenClawsOnSprite::PlanSharpenClawsOnSprite() : Plan((PetPlanName)-1, PetPlanNameStrings[79], 'DEF ')
{
}

PlanSharpenClawsOnSprite::PlanSharpenClawsOnSprite(const PlanSharpenClawsOnSprite &other) : Plan(other)
{
}

void PlanSharpenClawsOnSprite::Execute(CharacterSprite &sprite, PlanToken &token)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	int index = token.m_index;
	if (!token.m_state) {
		token.m_state = 1;
		token.m_vars.m_tries = 0;
	}
	switch (token.m_step) {
	case 0: {
		XTPoint<int> point;
		int a, b;
		pet.ResetLocomoteVariables0();
		AlpoSprite *perch = pet.m_4ae4;
		if (token.m_first == perch) {
			a = 100;
			b = -100;
			point = pet.m_4ae4->GetDrawPoint();
			point.y += 50;
		} else {
			token.m_vars.m_place = pet.GetSpriteDrawRect1(token.m_first);
			XTSmartPtr<Ledge *> ledge(token.m_first->m_ledge);
			if (!ledge) {
				pet.m_goalManager->PlanFailure();
				return;
			}
			token.m_vars.m_edge = pet.TryToTargetAnEdge6((EdgeName)8, false, &point, &a, &b, ledge);
			if (!token.m_vars.m_edge) {
				pet.m_goalManager->PlanFailure();
				return;
			}
			XTRect<int, long> rect = pet.GetSpriteDrawRect1(token.m_first);
			point.x = token.m_vars.m_edge == 6 ? rect.left - pet.m_internals.m_0000 : rect.right + pet.m_internals.m_0000;
			point.y = rect.bottom;
		}
		pet.m_locomote.m_lowest = a;
		pet.m_locomote.m_highest = b;
		pet.m_locomote.m_0014 = PercentChance(50);
		pet.m_locomote.m_7c = token.m_first;
		pet.LocomoteToPoint2(point.x, point.y);
		break;
	}
	case 4: {
		int turn;
		if (token.m_first == pet.m_4ae4)
			turn = 128;
		else {
			pet.SetDepth(token.m_first, 3);
			XTPoint<int> point = pet.GetSpriteLocation1(token.m_first);
			XTRect<int, long> rect = pet.GetSpriteDrawRect1(token.m_first);
			int x, y;
			if (token.m_first->GetAdjValue((EAdj)2) == 23) {
				x = point.x + (token.m_vars.m_edge == 6 ? -10 : 10);
				point.y = rect.top + 20;
			} else {
				x = token.m_vars.m_edge == 6 ? rect.left : rect.right;
				point.y = rect.top + 20;
			}
			turn = token.m_vars.m_edge == 6 ? -64 : 64;
			XTPoint<int> target;
			target.x = x;
			target.y = point.y;
			XTPoint<int> paw = pet.GetBallPointAfterSimulation(pet.MapFromUBall((UBall)4), pet.MapFromUAction((UAction)0x4b), -1, turn, target, pet.MapFromUBall((UBall)6));
			int below = rect.bottom - paw.y - 20;
			if (below > 0)
				paw.y += below;
			pet.m_4ae4->SetDrawPoint(paw);
		}
		pet.ResetDockingVariables0();
		pet.m_3cb8 = pet.MapFromUBall((UBall)4);
		pet.m_3c88 = turn;
		pet.BounceDockToSprite2(pet.m_4ae4, -1);
		break;
	}
	case 7:
		if (++token.m_vars.m_tries > 2)
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)12);
		else
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)4);
		return;
	case 8:
		pet.PlayUAction4((UAction)0x1a3, true, token.m_first, token.m_second, true);
		break;
	case 12:
		if (token.m_first != pet.m_4ae4)
			pet.PushEvent((EventName)0x15, token.m_first, g_EmptySprite);
		pet.HandleRewarded(pet.m_goalManager->GetActiveGoalToken()->m_first, g_EmptySprite, true, false);
		pet.m_goalManager->PlanSuccess();
		return;
	}
	if (index != token.m_index)
		return;
	if (token.m_step % 4 == 1 && token.m_first != pet.m_4ae4) {
		if (token.m_first != g_Case && pet.IsSpriteInContainer1(token.m_first)) {
			pet.m_goalManager->PlanFailure();
			return;
		}
		XTRect<int, long> now = pet.GetSpriteDrawRect1(token.m_first);
		if (now.left != token.m_vars.m_place.left || now.right != token.m_vars.m_place.right || now.top != token.m_vars.m_place.top) {
			pet.ResetStack((ResetType)0, 5);
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)0);
			return;
		}
	}
	if (token.m_step % 4 == 2) {
		token.m_state = 5;
		pet.m_goalManager->UpdatePlan(token);
	} else if (token.m_step % 4 == 3)
		pet.m_goalManager->PlanFailure();
}

PlanSinkDrink::PlanSinkDrink() : Plan((PetPlanName)-1, PetPlanNameStrings[80], 'DEF ')
{
}

PlanSinkDrink::PlanSinkDrink(const PlanSinkDrink &other) : Plan(other)
{
}

void PlanSinkDrink::Execute(CharacterSprite &sprite, PlanToken &token)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	int index = token.m_index;
	if (!token.m_state)
		token.m_state = 1;
	switch (token.m_step) {
	case 0:
		pet.ResetDockingVariables0();
		pet.m_fudgers[43].SetFudgerNow(100);
		pet.m_3cb8 = pet.MapFromUBall((UBall)0x19);
		pet.m_3c88 = pet.GetSpriteRotation1(&pet);
		pet.m_locomote.m_0021 = true;
		pet.BounceDockToSprite2(token.m_first, -1);
		break;
	case 4:
		pet.PlayCatAction4(0x660, false, token.m_first, token.m_second);
		break;
	case 8:
		pet.PlayCatAction4(0x149, false, token.m_first, token.m_second);
		break;
	case 12:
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

PlanSleepOnSprite::PlanSleepOnSprite() : Plan((PetPlanName)-1, PetPlanNameStrings[81], 'DEF ')
{
}

PlanSleepOnSprite::PlanSleepOnSprite(const PlanSleepOnSprite &other) : Plan(other)
{
}

void PlanSleepOnSprite::Execute(CharacterSprite &sprite, PlanToken &token)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	int index = token.m_index;
	if (!token.m_state) {
		token.m_state = 1;
		if (pet.GetSpriteHoldingSprite1(token.m_first)) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)4);
			return;
		}
		if (token.m_30 == 1) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)12);
			return;
		}
	}
	switch (token.m_step) {
	case 0:
		pet.WaitAndWatchSprite3(token.m_first, (UAction)1, false);
		pet.EyesTired();
		break;
	case 2:
		if (pet.GetSpriteHoldingSprite1(token.m_first)) {
			if (token.m_40 > 10) {
				pet.m_goalManager->PlanFailure();
				return;
			}
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)0);
			return;
		}
		break;
	case 4:
		pet.ResetLocomoteVariables0();
		pet.m_locomote.m_0014 = PercentChance(10);
		pet.LocomoteToSprite1(token.m_first);
		break;
	case 8:
		token.m_4c = 0;
		pet.SetDepth(token.m_first, 3);
		pet.ResetDockingVariables0();
		pet.m_fudgers[43].SetFudgerNow(100);
		pet.m_3cb8 = pet.MapFromUBall((UBall)0x1b);
		pet.m_3c88 = pet.GetSpriteRotation1(&pet);
		pet.BounceDockToSprite2(token.m_first, -1);
		break;
	case 11:
		pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)4);
		return;
	case 12:
		if ((PercentChance(50) && !token.m_2c) || pet.IsThisAPet(token.m_first)) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)16);
			return;
		}
		token.m_4c = 0;
		pet.PlayUAction4((UAction)0x1b9, false, token.m_first, token.m_second, true);
		break;
	case 14:
		if (token.m_2c == 1) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)20);
			return;
		}
		break;
	case 16:
		token.m_4c = 0;
		pet.PlayUAction4((UAction)token.m_28, false, token.m_first, token.m_second, true);
		break;
	case 13:
	case 17:
		if (pet.GetSpriteHoldingSprite1(token.m_first)) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)24);
			return;
		}
		break;
	case 20:
		pet.HandleRewarded(pet.m_goalManager->GetActiveGoalToken()->m_first, g_EmptySprite, true, false);
		pet.m_goalManager->PlanSuccess();
		return;
	case 24:
		pet.SetDepth(0, 3);
		pet.ResetStack((ResetType)2, 5);
		pet.SupressNextAutoTransition();
		pet.PlayUAction4((UAction)0x1fe, false, token.m_first, token.m_second, true);
		break;
	case 26:
		pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)0);
		return;
	}
	if (index != token.m_index)
		return;
	if (token.m_step % 4 == 1) {
		if (pet.IsSpriteInContainer1(token.m_first)) {
			pet.m_goalManager->PlanFailure();
			return;
		}
		if (pet.GetSpriteHoldingSprite1(token.m_first) && token.m_step >= 4 && token.m_step < 12) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)0);
			return;
		}
	}
	if (token.m_step % 4 == 2) {
		token.m_state = 5;
		pet.m_goalManager->UpdatePlan(token);
	} else if (token.m_step % 4 == 3)
		pet.m_goalManager->PlanFailure();
}

PlanSleepTogether::PlanSleepTogether() : Plan((PetPlanName)-1, PetPlanNameStrings[82], 'DEF ')
{
}

PlanSleepTogether::PlanSleepTogether(const PlanSleepTogether &other) : Plan(other)
{
}

static inline XTPoint<int> Beside(PetSprite &pet, AlpoSprite *other, const XTPoint<int> &point, int distance) { return pet.ProjectPointGivenRotation(point, pet.GetSpriteRotation1(other), MakePoint(distance, 0), false); }
void PlanSleepTogether::Execute(CharacterSprite &sprite, PlanToken &token)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	int index = token.m_index;
	if (!token.m_state) {
		token.m_state = 1;
		if (!token.m_28) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)40);
			return;
		}
		if (token.m_30 == 1) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)8);
			return;
		}
	}
	switch (token.m_step) {
	case 0: {
		pet.ResetLocomoteVariables0();
		pet.m_locomote.m_0014 = PercentChance(25);
		int size = pet.m_internals.m_0000 * 2;
		XTPoint<int> point;
		point.x = rand2(g_ShlGlobals->m_screen.left + size, g_ShlGlobals->m_screen.right - size);
		point.y = rand2(g_Oberon.m_0004->GetHorizonAt(point) + size, g_ShlGlobals->m_screen.bottom - size);
		pet.LocomoteToPoint2(point.x, point.y);
		break;
	}
	case 2:
		if (Magnitude(pet.GetSpriteRotation1(&pet)) < 32) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)8);
			return;
		}
		token.m_vars.m_50 = rand2(-32, 32);
		break;
	case 4:
		pet.LookForward();
		pet.BounceToRotation1(token.m_vars.m_50);
		break;
	case 7:
		if (token.m_40 > 10) {
			pet.m_goalManager->PlanFailure();
			return;
		}
		pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)4);
		return;
	case 8:
		if (token.m_30 == 1) {
			GoalManager *manager = ((PetSprite *)&*token.m_second)->m_goalManager;
			GoalToken *goal = pet.m_goalManager->GetActiveGoalToken();
			manager->AddGoal(GoalToken(0x58, goal->m_38, &pet, &pet, 0, token.m_2c, token.m_30));
		} else
			((PetSprite *)&*token.m_second)->PushEvent((EventName)(0x24 + (token.m_2c != 0)), g_EmptySprite, &pet);
		pet.PlayUAction4((UAction)(token.m_2c ? 0x1c1 : 0x1be), false, token.m_second, token.m_second, true);
		break;
	case 9:
		if (token.m_30 == 1 && pet.GetSpriteHoldingSprite1(token.m_first)) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)24);
			return;
		}
		break;
	case 12:
		pet.HandleRewarded(pet.m_goalManager->GetActiveGoalToken()->m_first, g_EmptySprite, true, false);
		pet.m_goalManager->PlanSuccess();
		return;
	case 24:
		pet.ResetStack((ResetType)2, 5);
		pet.SupressNextAutoTransition();
		pet.PlayUAction4((UAction)0x1fe, false, token.m_first, token.m_second, true);
		break;
	case 28:
		pet.HandleRewarded(pet.m_goalManager->GetActiveGoalToken()->m_first, g_EmptySprite, true, false);
		pet.m_goalManager->PlanSuccess();
		return;
	case 40:
		pet.PlayUAction4((UAction)1, false, token.m_second, token.m_second, true);
		pet.EyesTired();
		break;
	case 44:
		pet.ResetLocomoteVariables0();
		pet.m_locomote.m_0015 = false;
		pet.m_locomote.m_reach = pet.m_internals.m_0000;
		pet.m_locomote.m_0014 = true;
		pet.m_locomote.m_mostTurn = 0x20;
		pet.m_locomote.m_beside.y = -pet.m_internals.m_0000 * 2;
		pet.LocomoteToSprite1(token.m_second);
		break;
	case 45:
		if (token.m_40 > 5) {
			pet.m_goalManager->PlanFailure();
			return;
		}
		break;
	case 48: {
		token.m_4c = 40;
		int side = PercentChance(50) ? 6 : 7;
		int other = side == 6 ? 7 : 6;
		int rotation = pet.GetSpriteRotation1(token.m_second);
		if ((other == 7 && rotation < 0) || (other == 6 && rotation > 0))
			pet.SetDepth(token.m_second, 3);
		else
			token.m_second->SetDepth(&pet, 3);
		XTPoint<int> ball = token.m_second->GetBallPoint(token.m_second->MapFromUBall((UBall)other));
		ball = pet.ProjectPointGivenRotation(ball, pet.GetSpriteRotation1(token.m_second), MakePoint(other == 6 ? -10 : 10, 0), false);
		pet.m_4ae4->SetDrawPoint(ball);
		pet.ResetDockingVariables0();
		pet.m_3c80 = pet.m_3cb8 = pet.MapFromUBall((UBall)side);
		pet.m_3c78 = 20;
		pet.m_3c88 = rand2(-15, 15);
		pet.BounceDockToSprite2(token.m_second, pet.MapFromUBall((UBall)0x1d));
		break;
	}
	case 51:
		pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)44);
		return;
	case 52:
		pet.PlayUAction4((UAction)(token.m_2c ? 0x1c1 : 0x1be), false, token.m_second, token.m_second, true);
		break;
	case 53:
		if (token.m_30 == 1 && pet.GetSpriteHoldingSprite1(token.m_first)) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)24);
			return;
		}
		break;
	case 56:
		pet.HandleRewarded(pet.m_goalManager->GetActiveGoalToken()->m_first, g_EmptySprite, true, false);
		pet.m_goalManager->PlanSuccess();
		return;
	}
	if (index != token.m_index)
		return;
	if (token.m_step % 4 == 1 && (pet.IsSpriteInContainer1(token.m_second) || pet.IsSpriteBeingHeldByCursor1(token.m_second) || ((PetSprite *)(AlpoSprite *)token.m_second)->m_internals.m_isBehindPetDoor)) {
		pet.m_goalManager->PlanFailure();
		return;
	}
	if (token.m_step % 4 == 2) {
		token.m_state = 5;
		pet.m_goalManager->UpdatePlan(token);
	} else if (token.m_step % 4 == 3)
		pet.m_goalManager->PlanFailure();
}

PlanSleepWalk::PlanSleepWalk() : Plan((PetPlanName)-1, PetPlanNameStrings[83], 'DEF ')
{
}

PlanSleepWalk::PlanSleepWalk(const PlanSleepWalk &other) : Plan(other)
{
}

void PlanSleepWalk::Execute(CharacterSprite &sprite, PlanToken &token)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	int index = token.m_index;
	if (!token.m_state) {
		token.m_state = 1;
		if (token.m_30 == 1) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)8);
			return;
		}
	}
	switch (token.m_step) {
	case 0:
		pet.PlayDogSleepWalkAction4(token.m_28, token.m_2c != 0, token.m_first, token.m_second);
		break;
	case 4:
		pet.HandleRewarded(pet.m_goalManager->GetActiveGoalToken()->m_first, g_EmptySprite, true, false);
		pet.m_goalManager->PlanSuccess();
		return;
	case 8:
		pet.GimmeSpace0();
		break;
	case 10:
		pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)0);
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

PlanSnagHangFromSprite::PlanSnagHangFromSprite() : Plan((PetPlanName)-1, PetPlanNameStrings[84], 'DEF ')
{
}

PlanSnagHangFromSprite::PlanSnagHangFromSprite(const PlanSnagHangFromSprite &other) : Plan(other)
{
}

void PlanSnagHangFromSprite::Execute(CharacterSprite &sprite, PlanToken &token)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	int index = token.m_index;
	if (!token.m_state)
		token.m_state = 1;
	switch (token.m_step) {
	case 0:
		pet.ResetLocomoteVariables0();
		pet.m_locomote.m_reach = pet.m_internals.m_0000 * 2;
		if (pet.AmIDoglike())
			pet.m_locomote.m_mostTurn = 32;
		pet.m_locomote.m_0014 = PercentChance(50);
		pet.LocomoteToSprite1(token.m_first);
		break;
	case 1:
		if (!pet.IsSpriteBeingHeldByCursor1(token.m_first)) {
			pet.m_goalManager->PlanFailure();
			return;
		}
		break;
	case 4:
		if (pet.AmIDoglike()) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)8);
			return;
		}
		pet.CatStalkSprite1(token.m_first);
		break;
	case 5:
		if (!pet.IsSpriteBeingHeldByCursor1(token.m_first)) {
			pet.m_goalManager->PlanFailure();
			return;
		}
		break;
	case 8:
		token.m_4c = 0;
		pet.SnagPounceOnSprite1(token.m_first);
		break;
	case 12:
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

PlanSniffPet::PlanSniffPet() : Plan((PetPlanName)-1, PetPlanNameStrings[85], 'DEF ')
{
}

PlanSniffPet::PlanSniffPet(const PlanSniffPet &other) : Plan(other)
{
}

void PlanSniffPet::Execute(CharacterSprite &sprite, PlanToken &token)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	int index = token.m_index;
	if (!token.m_state) {
		token.m_state = 1;
		if (!token.m_28) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)40);
			return;
		}
		GoalManager *manager = ((PetSprite *)&*token.m_second)->m_goalManager;
		GoalToken *goal = pet.m_goalManager->GetActiveGoalToken();
		manager->AddGoal(GoalToken(0x5a, goal->m_38, &pet, &pet, 0, 0, 0));
		pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)4);
		return;
	}
	switch (token.m_step) {
	case 0:
		pet.ResetLocomoteVariables0();
		pet.m_locomote.m_reach = pet.m_internals.m_0000;
		pet.m_locomote.m_mostTurn = 0x20;
		pet.LocomoteToSprite1(token.m_second);
		break;
	case 1:
		if (token.m_3c > 15) {
			pet.m_goalManager->PlanFailure();
			return;
		}
		break;
	case 4:
		pet.ResetLocomoteVariables0();
		pet.m_locomote.m_gait = 1;
		pet.m_locomote.m_ball = token.m_second->MapFromUBall((UBall)10);
		pet.m_locomote.m_mostTurn = 0x10;
		pet.LocomoteToSprite1(token.m_second);
		break;
	case 5:
		if (pet.m_locomote.m_002c == true) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)8);
			return;
		}
		break;
	case 6:
		pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)12);
		return;
	case 8:
		token.m_4c = 0;
		pet.ResetDockingVariables0();
		pet.BlendDockToSprite1(pet.m_4ad4);
		break;
	case 11:
		pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)12);
		return;
	case 10:
		pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)20);
		return;
	case 12: {
		XTPoint<int> ball = pet.GetBallPoint(pet.MapFromUBall((UBall)10));
		XTPoint<int> other = token.m_second->GetBallPoint(token.m_second->MapFromUBall((UBall)10));
		int x = ball.x - other.x;
		int y = ball.y - other.y;
		if (_fround(sqrt((double)(y * y + x * x))) < 50) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)20);
			return;
		}
		pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)16);
		return;
	}
	case 16:
		token.m_4c = 0;
		pet.ResetDockingVariables0();
		pet.m_3c80 = pet.MapFromUBall((UBall)10);
		pet.m_3c84 = token.m_second->MapFromUBall((UBall)10);
		pet.m_3c88 = 0;
		pet.BounceContactDockToSprite2(token.m_second, (UAction)0x47);
		break;
	case 19:
		pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)0);
		return;
	case 20:
		pet.HandleRewarded(pet.m_goalManager->GetActiveGoalToken()->m_first, g_EmptySprite, true, false);
		pet.m_goalManager->PlanSuccess();
		return;
	case 40:
		pet.BeContactedBySprite4(token.m_second, 0x33, (UAction)1, true);
		break;
	case 44:
		pet.HandleRewarded(pet.m_goalManager->GetActiveGoalToken()->m_first, g_EmptySprite, true, false);
		pet.m_goalManager->PlanSuccess();
		return;
	}
	if (index != token.m_index)
		return;
	if (token.m_step % 4 == 1 && (pet.IsSpriteInContainer1(token.m_second) || pet.IsSpriteBeingHeldByCursor1(token.m_second) || ((PetSprite *)(AlpoSprite *)token.m_second)->m_internals.m_isBehindPetDoor)) {
		pet.m_goalManager->PlanFailure();
		return;
	}
	if (token.m_step % 4 == 2) {
		token.m_state = 5;
		pet.m_goalManager->UpdatePlan(token);
	} else if (token.m_step % 4 == 3)
		pet.m_goalManager->PlanFailure();
}

PlanSniffSprite::PlanSniffSprite() : Plan((PetPlanName)-1, PetPlanNameStrings[86], 'DEF ')
{
}

PlanSniffSprite::PlanSniffSprite(const PlanSniffSprite &other) : Plan(other)
{
}

void PlanSniffSprite::Execute(CharacterSprite &sprite, PlanToken &token)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	int index = token.m_index;
	if (!token.m_state)
		token.m_state = 1;
	switch (token.m_step) {
	case 0:
		if (token.m_first == g_EmptySprite) {
			pet.m_goalManager->PlanFailure();
			return;
		}
		pet.ResetLocomoteVariables0();
		pet.m_locomote.m_reach = 50;
		pet.m_locomote.m_mostTurn = 0x20;
		pet.m_locomote.m_gait = 5;
		pet.m_locomote.m_0015 = false;
		pet.m_locomote.m_area = (ScreenArea)2;
		pet.LocomoteToSprite1(token.m_first);
		break;
	case 4:
		pet.PlayUAction4((UAction)0x1a2, false, token.m_first, token.m_second, true);
		break;
	case 6:
		if (PercentChance(80)) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)12);
			return;
		}
		break;
	case 8:
		token.m_4c = 0;
		pet.ResetLocomoteVariables0();
		pet.m_locomote.m_gait = 4;
		pet.m_locomote.m_0015 = false;
		pet.m_locomote.m_topSpeed = -1;
		pet.m_locomote.m_0018 = true;
		pet.LookForward();
		if (token.m_first == g_EmptySprite)
			pet.LocomoteToSprite1(pet.m_4ae4);
		else
			pet.LocomoteToSprite1(token.m_first);
		break;
	case 10:
		if (token.m_3c < 15 || PercentChance(20)) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)8);
			return;
		}
		break;
	case 12:
		pet.HandleRewarded(pet.m_goalManager->GetActiveGoalToken()->m_first, g_EmptySprite, true, false);
		pet.m_goalManager->PlanSuccess();
		return;
	}
	if (index != token.m_index)
		return;
	if (token.m_step % 4 == 1 && token.m_first != g_EmptySprite) {
		AlpoSprite *holder = pet.GetSpriteHoldingSprite1(token.m_first);
		if (pet.IsSpriteInContainer1(token.m_first) || (holder && holder != &pet)) {
			pet.m_goalManager->PlanFailure();
			return;
		}
	}
	if (token.m_step % 4 == 2) {
		token.m_state = 5;
		pet.m_goalManager->UpdatePlan(token);
	} else if (token.m_step % 4 == 3)
		pet.m_goalManager->PlanFailure();
}

PlanSnubSprite::PlanSnubSprite() : Plan((PetPlanName)-1, PetPlanNameStrings[87], 'DEF ')
{
}

PlanSnubSprite::PlanSnubSprite(const PlanSnubSprite &other) : Plan(other)
{
}

void PlanSnubSprite::Execute(CharacterSprite &sprite, PlanToken &token)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	int index = token.m_index;
	if (!token.m_state)
		token.m_state = 1;
	switch (token.m_step) {
	case 0:
		pet.EyesMean();
		pet.ResetLocomoteVariables0();
		pet.m_locomote.m_mostTurn = 0x20;
		pet.m_locomote.m_reach = pet.m_internals.m_0000 / 2;
		pet.LocomoteToSprite1(token.m_first);
		break;
	case 4:
		pet.PlayUAction4((UAction)0x130, false, token.m_first, token.m_second, true);
		pet.SetHeadTracking(true, token.m_first, (HeadTrackMode)1, 2500, false);
		break;
	case 6:
		if (pet.m_goalManager->GetActiveGoalToken()->m_index == 24 && pet.MeetFoodFinickinessRequirement(token.m_first)) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)20);
			return;
		}
		break;
	case 8:
		pet.PlayUAction4((UAction)0x132, false, token.m_first, token.m_second, true);
		pet.SetHeadTracking(true, token.m_first, (HeadTrackMode)1, 2500, false);
		break;
	case 10:
		if (pet.m_goalManager->GetActiveGoalToken()->m_index == 24 && pet.MeetFoodFinickinessRequirement(token.m_first)) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)20);
			return;
		}
		if (PercentChance(50)) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)16);
			return;
		}
		break;
	case 12: {
		pet.ResetLocomoteVariables0();
		XTPoint<int> point;
		pet.TargetACornerToAvoidSprite(token.m_first, &point);
		token.m_vars.m_70 = point;
		pet.m_locomote.m_0016 = true;
		pet.m_locomote.m_sound = (PetSoundType)7;
		pet.m_locomote.m_7c = token.m_first;
		pet.LocomoteToPoint2(point.x, point.y);
		break;
	}
	case 14: {
		if (pet.m_goalManager->GetActiveGoalToken()->m_index == 24 && pet.MeetFoodFinickinessRequirement(token.m_first)) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)20);
			return;
		}
		XTPoint<int> point;
		pet.TargetACornerToAvoidSprite(token.m_first, &point);
		if (token.m_vars.m_70 != point) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)12);
			return;
		}
		break;
	}
	case 20:
		pet.PushEvent((EventName)0x15, token.m_first, g_EmptySprite);
	case 16:
		pet.HandleRewarded(pet.m_goalManager->GetActiveGoalToken()->m_first, g_EmptySprite, true, false);
		pet.m_goalManager->PlanSuccess();
		return;
	}
	if (index != token.m_index)
		return;
	if (token.m_step % 4 == 1 && pet.IsSpriteInContainer1(token.m_first) && !token.m_first->GetRooted()) {
		pet.m_goalManager->PlanFailure();
		return;
	}
	if (token.m_step % 4 == 2) {
		token.m_state = 5;
		pet.m_goalManager->UpdatePlan(token);
	} else if (token.m_step % 4 == 3)
		pet.m_goalManager->PlanFailure();
}

PlanSnubSpriteFinicky::PlanSnubSpriteFinicky() : Plan((PetPlanName)-1, PetPlanNameStrings[88], 'DEF ')
{
}

PlanSnubSpriteFinicky::PlanSnubSpriteFinicky(const PlanSnubSpriteFinicky &other) : Plan(other)
{
}

void PlanSnubSpriteFinicky::Execute(CharacterSprite &sprite, PlanToken &token)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	int index = token.m_index;
	if (!token.m_state) {
		token.m_state = 1;
		pet.ResetStack((ResetType)0, 5);
		if (pet.InMySnubCone(token.m_first)) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)0);
			return;
		}
		pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)4);
		return;
	}
	switch (token.m_step) {
	case 0:
		pet.SetHeadTracking(false, 0, (HeadTrackMode)0, 2500, false);
		pet.PlayUAction4((UAction)0x131, false, token.m_first, token.m_second, true);
		pet.EyeTrackSprite1(token.m_first);
		break;
	case 2:
		pet.m_recentFlags.m_10 = XTimestamp(time(0));
		if (pet.m_goalManager->GetActiveGoalToken()->m_index == 24 && pet.MeetFoodFinickinessRequirement(token.m_first)) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)24);
			return;
		}
		if (PercentChance(50)) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)12);
			return;
		}
		pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)20);
		return;
	case 4:
		pet.EyesMean();
		pet.ResetLocomoteVariables0();
		pet.m_locomote.m_mostTurn = 0x20;
		if (token.m_first->GetIsMice())
			pet.m_locomote.m_reach = pet.m_internals.m_0000 * 2;
		else
			pet.m_locomote.m_reach = pet.m_internals.m_0000 / 2;
		pet.LocomoteToSprite1(token.m_first);
		break;
	case 6:
		pet.m_recentFlags.m_10 = XTimestamp(time(0));
		break;
	case 8:
		if (token.m_first == g_CursorSprite) {
			pet.PlayDogAction4(0x131, false, token.m_first, token.m_second);
			pet.LookAtUser();
		} else {
			pet.PlayUAction4((UAction)0x130, false, token.m_first, token.m_second, true);
			pet.SetHeadTracking(true, token.m_first, (HeadTrackMode)1, 2500, false);
		}
		break;
	case 10:
		if (pet.m_goalManager->GetActiveGoalToken()->m_index == 24 && pet.MeetFoodFinickinessRequirement(token.m_first)) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)24);
			return;
		}
		break;
	case 12:
		pet.PlayUAction4((UAction)0x132, false, token.m_first, token.m_second, true);
		pet.SetHeadTracking(true, token.m_first, (HeadTrackMode)1, 2500, false);
		break;
	case 14:
		if (pet.m_goalManager->GetActiveGoalToken()->m_index == 24 && pet.MeetFoodFinickinessRequirement(token.m_first)) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)24);
			return;
		}
		if (PercentChance(50)) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)20);
			return;
		}
		break;
	case 16: {
		pet.ResetLocomoteVariables0();
		XTPoint<int> point;
		pet.TargetACornerToAvoidSprite(token.m_first, &point);
		token.m_vars.m_70 = point;
		pet.m_locomote.m_0016 = true;
		pet.m_locomote.m_sound = (PetSoundType)7;
		pet.m_locomote.m_7c = token.m_first;
		pet.LocomoteToPoint2(point.x, point.y);
		break;
	}
	case 18: {
		if (pet.m_goalManager->GetActiveGoalToken()->m_index == 24 && pet.MeetFoodFinickinessRequirement(token.m_first)) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)24);
			return;
		}
		XTPoint<int> point;
		pet.TargetACornerToAvoidSprite(token.m_first, &point);
		if (token.m_vars.m_70 != point) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)16);
			return;
		}
		break;
	}
	case 24:
		pet.PushEvent((EventName)0x15, token.m_first, g_EmptySprite);
	case 20:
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

PlanSprayed::PlanSprayed() : Plan((PetPlanName)-1, PetPlanNameStrings[89], 'DEF ')
{
}

PlanSprayed::PlanSprayed(const PlanSprayed &other) : Plan(other)
{
}

void PlanSprayed::Execute(CharacterSprite &sprite, PlanToken &token)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	int index = token.m_index;
	if (!token.m_state) {
		token.m_state = 1;
		pet.m_internals.m_0031 = false;
		DataValue value;
		pet.GetPersonality()->GetSpriteAttitude(0x25, value);
		if (value.PickState() == 2)
			pet.m_internals.m_0031 = true;
	}
	switch (token.m_step) {
	case 0:
		pet.BeSprayedBySprite3(token.m_first, (UAction)token.m_28, token.m_2c != 0);
		break;
	case 4:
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

PlanSpraySprite::PlanSpraySprite() : Plan((PetPlanName)-1, PetPlanNameStrings[90], 'DEF ')
{
}

PlanSpraySprite::PlanSpraySprite(const PlanSpraySprite &other) : Plan(other)
{
}

void PlanSpraySprite::Execute(CharacterSprite &sprite, PlanToken &token)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	int index = token.m_index;
	if (!token.m_state)
		token.m_state = 1;
	switch (token.m_step) {
	case 0:
		pet.ResetLocomoteVariables0();
		pet.m_locomote.m_mostTurn = 0x40;
		pet.LocomoteToSprite1(token.m_second);
		break;
	case 4: {
		token.m_4c = 0;
		XTPoint<int> point = pet.GetSpriteLocation1(token.m_second);
		point.x += pet.m_internals.m_0000;
		pet.m_4ae4->SetDrawPoint(point);
		pet.ResetDockingVariables0();
		pet.m_3cb8 = pet.MapFromUBall((UBall)10);
		pet.m_3c88 = rand2(32, 64);
		pet.m_3c78 = 20;
		pet.BounceDockToSprite2(pet.m_4ae4, -1);
		break;
	}
	case 7:
		if (token.m_40 > 10) {
			pet.m_goalManager->PlanFailure();
			return;
		}
		pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)4);
		return;
	case 8:
		token.m_4c = 0;
		pet.DropSprite2((UAction)0x4e, 0);
		break;
	case 12:
		pet.HandleRewarded(pet.m_goalManager->GetActiveGoalToken()->m_first, g_EmptySprite, true, false);
		pet.m_goalManager->PlanSuccess();
		return;
	}
	if (index != token.m_index)
		return;
	if (token.m_step % 4 == 1 && token.m_step < 8 && !pet.AmIAttachedToSprite1(token.m_first)) {
		pet.m_goalManager->PlanFailure();
		return;
	}
	if (token.m_step % 4 == 2) {
		token.m_state = 5;
		pet.m_goalManager->UpdatePlan(token);
	} else if (token.m_step % 4 == 3)
		pet.m_goalManager->PlanFailure();
}

PlanSSBringProp::PlanSSBringProp() : Plan((PetPlanName)-1, PetPlanNameStrings[91], 'DEF ')
{
}

PlanSSBringProp::PlanSSBringProp(const PlanSSBringProp &other) : Plan(other)
{
}

void PlanSSBringProp::Execute(CharacterSprite &sprite, PlanToken &token)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	int index = token.m_index;
	if (!token.m_state) {
		token.m_state = 1;
		if (!token.m_28) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)36);
			return;
		}
	}
	switch (token.m_step) {
	case 0:
		pet.ResetLocomoteVariables0();
		pet.m_locomote.m_0014 = PercentChance(25);
		if (PercentChance(50))
			pet.LocomoteToPoint2(rand2(g_ShlGlobals->m_screen.left, g_ShlGlobals->m_screen.right), PercentChance(50) ? g_ShlGlobals->m_screen.top - 1000 : g_ShlGlobals->m_screen.bottom + 1000);
		else
			pet.LocomoteToPoint2(PercentChance(50) ? g_ShlGlobals->m_screen.left - 1000 : g_ShlGlobals->m_screen.right + 1000, rand2(g_ShlGlobals->m_screen.top, g_ShlGlobals->m_screen.bottom));
		break;
	case 1:
		if (!DoRectsMeet(pet.GetSpriteDrawRect1(&pet), GetScreen())) {
			if (PercentChance(30)) {
				g_ShlGlobals->m_368 = 20;
				pet.EnterBackyard();
				return;
			}
			token.m_first = pet.GetNewSSProp();
			if (!token.m_first) {
				pet.m_goalManager->PlanFailure();
				return;
			}
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)4);
			return;
		}
		break;
	case 4:
		pet.ResetLocomoteVariables0();
		pet.LocomoteToPoint2(rand2(Width(GetScreen()) / 2 + GetScreen().left - 100, Width(GetScreen()) / 2 + GetScreen().left + 100),
			rand2(Height(g_ShlGlobals->m_screen) / 2 + g_ShlGlobals->m_screen.top - 100, Height(g_ShlGlobals->m_screen) / 2 + g_ShlGlobals->m_screen.top + 100));
		break;
	case 8:
		token.m_4c = 12;
		pet.DropSprite2((UAction)0x4e, 0);
		break;
	case 12:
		pet.PushEvent((EventName)0x15, token.m_first, g_EmptySprite);
		pet.HandleRewarded(pet.m_goalManager->GetActiveGoalToken()->m_first, g_EmptySprite, true, false);
		pet.m_goalManager->PlanSuccess();
		return;
	case 36:
		if (!pet.AmIAttachedToSprite1(token.m_first) || (token.m_first && token.m_first->GetAdjValue((EAdj)4) == 100)) {
			pet.m_goalManager->PlanFailure();
			return;
		}
		pet.ResetLocomoteVariables0();
		pet.m_locomote.m_0014 = PercentChance(25);
		if (PercentChance(50))
			pet.LocomoteToPoint2(rand2(g_ShlGlobals->m_screen.left, g_ShlGlobals->m_screen.right), PercentChance(50) ? g_ShlGlobals->m_screen.top - 1000 : g_ShlGlobals->m_screen.bottom + 1000);
		else
			pet.LocomoteToPoint2(PercentChance(50) ? g_ShlGlobals->m_screen.left - 1000 : g_ShlGlobals->m_screen.right + 1000, rand2(g_ShlGlobals->m_screen.top, g_ShlGlobals->m_screen.bottom));
		break;
	case 37:
		if (!DoRectsMeet(pet.GetSpriteDrawRect1(&pet), GetScreen())) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)40);
			return;
		}
		break;
	case 38:
		pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)36);
		return;
	case 40:
		pet.ReturnSSProp();
		pet.HandleRewarded(pet.m_goalManager->GetActiveGoalToken()->m_first, g_EmptySprite, true, false);
		pet.m_goalManager->PlanSuccess();
		return;
	}
	if (index != token.m_index)
		return;
	if (token.IsStepDone()) {
		token.m_state = 5;
		pet.m_goalManager->UpdatePlan(token);
	} else if (token.IsStepFailed())
		pet.m_goalManager->PlanFailure();
}

PlanSSIdle::PlanSSIdle() : Plan((PetPlanName)-1, PetPlanNameStrings[92], 'DEF ')
{
}

PlanSSIdle::PlanSSIdle(const PlanSSIdle &other) : Plan(other)
{
}

void PlanSSIdle::Execute(CharacterSprite &sprite, PlanToken &token)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	int index = token.m_index;
	if (!token.m_state)
		token.m_state = 1;
	switch (token.m_step) {
	case 0: {
		pet.ResetLocomoteVariables0();
		pet.m_locomote.m_0016 = true;
		const XTRect<int, long> &screen = g_ShlGlobals->m_screen;
		int width = screen.right - screen.left;
		pet.LocomoteToPoint2(rand2(-200, 200) + width / 2 + screen.left, rand2(-100, 100) + (screen.bottom - screen.top) / 2 + g_ShlGlobals->m_screen.top);
		break;
	}
	case 1:
		pet.LookAtUser();
		break;
	case 4:
		pet.PlayUAction4((UAction)PickFrom2(0x1f9, 0x1df), false, token.m_first, token.m_second, true);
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

PlanStalkAttackSprite::PlanStalkAttackSprite() : Plan((PetPlanName)-1, PetPlanNameStrings[93], 'DEF ')
{
}

PlanStalkAttackSprite::PlanStalkAttackSprite(const PlanStalkAttackSprite &other) : Plan(other)
{
}

void PlanStalkAttackSprite::Execute(CharacterSprite &sprite, PlanToken &token)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	int index = token.m_index;
	if (!token.m_state) {
		pet.ResetStack((ResetType)0, 5);
		token.m_state = 1;
		if (pet.AmIAttachedToSprite1(token.m_first)) {
			int ball = GetTargetBall(pet);
			if (ball == pet.MapFromUBall((UBall)3)) {
				pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)44);
				return;
			}
		}
	}
	switch (token.m_step) {
	case 0: {
		pet.ResetLocomoteVariables0();
		if (PercentChance(50)) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)8);
			return;
		}
		XTPoint<int> point;
		pet.TargetACornerToAvoidSprite(token.m_first, &point);
		pet.m_locomote.m_7c = token.m_first;
		pet.m_locomote.m_lowest = -96;
		pet.m_locomote.m_highest = 96;
		pet.m_locomote.m_0014 = PercentChance(50);
		pet.LocomoteToPoint2(point.x, point.y);
		pet.PushUAction((UAction)0x61);
	}	// the original has no break here
	case 1:
		if (pet.GetDistanceToSprite1(token.m_first) < pet.m_internals.m_0000 * 3) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)8);
			return;
		}
		if (pet.IsSpriteInContainer1(token.m_first)) {
			pet.m_goalManager->PlanFailure();
			return;
		}
		break;
	case 4:
		pet.PreStalkSprite1(token.m_first);
		break;
	case 8:
		pet.CatStalkSprite1(token.m_first);
		pet.PushUAction((UAction)0x61);
		break;
	case 12:
		token.m_4c = 8;
		pet.ResetDockingVariables0();
		pet.PounceOnSprite1(token.m_first);
		break;
	case 15:
		if (pet.GetPetBiorhythm2(&pet, (PetBiorhythm)0) > 50 && PercentChance(75)) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)8);
			return;
		}
		pet.m_goalManager->PlanFailure();
		return;
	case 16:
		if (pet.m_goalManager->GetActiveGoalToken()->m_index == 24 && PercentChance(80)) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)24);
			return;
		}
		if (!PercentChance(20) && g_ShlGlobals->m_30) {
			pet.PlayUAction4((UAction)0x99, false, token.m_first, token.m_second, true);
			break;
		}
		if (pet.IsThisAMouse(token.m_first)) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)36);
			return;
		}
		pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)20);
		return;
	case 18:
		if (pet.IsThisAMouse(token.m_first)) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)36);
			return;
		}
		break;
	case 20:
		if (!g_ShlGlobals->m_30)
			pet.PlayUAction4((UAction)0x260, false, token.m_first, token.m_second, true);
		else
			pet.PlayUAction4((UAction)PickFrom3(0x9a, 0x9e, 0x9d), false, token.m_first, token.m_second, true);
		break;
	case 24:
		pet.HandleRewarded(pet.m_goalManager->GetActiveGoalToken()->m_first, g_EmptySprite, true, false);
		pet.m_goalManager->PlanSuccess();
		return;
	case 36:
		if (PercentChance(pet.MapTraitToRange((BehaviorTrait)1, 90, 60))) {
			if (PercentChance(50)) {
				pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)56);
				return;
			}
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)40);
			return;
		}
		pet.PlayUAction4((UAction)0x9e, false, token.m_first, token.m_second, true);
		break;
	case 38:
		if (PercentChance(75)) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)24);
			return;
		}
		break;
	case 40:
		pet.ResetPickUpVariables0();
		pet.m_3cc8 = pet.MapFromUBall((UBall)3);
		pet.PickUpSprite4(token.m_first, (UAction)0x5a, 0, false);
		break;
	case 42:
		((MouseSprite *)&*token.m_first)->m_3d98 = &pet;
		break;
	case 44: {
		pet.ResetLocomoteVariables0();
		pet.m_locomote.m_0014 = PercentChance(25);
		pet.m_locomote.m_0018 = true;
		const XTRect<int, long> &screen = g_ShlGlobals->m_screen;
		pet.LocomoteToPoint2(rand2(screen.left, screen.right), rand2(g_ShlGlobals->m_screen.top, g_ShlGlobals->m_screen.bottom));
		break;
	}
	case 46:
		if (PercentChance(25)) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)52);
			return;
		}
		break;
	case 48:
		pet.WaitAndWatchSprite3(g_CursorSprite, (UAction)1, false);
		break;
	case 50:
		if (PercentChance(50)) {
			if (PercentChance(50)) {
				pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)24);
				return;
			}
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)44);
			return;
		}
		break;
	case 52:
		pet.ResetPickUpVariables0();
		pet.m_3cc8 = pet.MapFromUBall((UBall)20);
		pet.PickUpSprite4(token.m_first, (UAction)0x5c, 0, false);
		break;
	case 56:
		pet.ThrowSprite1((UAction)0x51);
		break;
	case 58:
		pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)24);
		return;
	}
	if (index != token.m_index)
		return;
	if (token.m_step % 4 == 1) {
		if (pet.IsSpriteInContainer1(token.m_first)) {
			pet.m_goalManager->PlanFailure();
			return;
		}
		if (token.m_step >= 16 && token.m_step < 24 && !pet.AmIAttachedToSprite1(token.m_first)) {
			pet.m_goalManager->PlanFailure();
			return;
		}
	}
	if (token.m_step % 4 == 2) {
		token.m_state = 5;
		pet.m_goalManager->UpdatePlan(token);
	} else if (token.m_step % 4 == 3)
		pet.m_goalManager->PlanFailure();
}

PlanStealToy::PlanStealToy() : Plan((PetPlanName)-1, PetPlanNameStrings[94], 'DEF ')
{
}

PlanStealToy::PlanStealToy(const PlanStealToy &other) : Plan(other)
{
}

void PlanStealToy::Execute(CharacterSprite &sprite, PlanToken &token)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	int index = token.m_index;
	if (!token.m_state) {
		token.m_state = 1;
		pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)8);
		return;
	}
	switch (token.m_step) {
	case 8:
		pet.ResetLocomoteVariables0();
		pet.m_fudgers[43].SetFudgerNow(100);
		pet.m_3cb8 = pet.MapFromUBall((UBall)0x17);
		pet.m_locomote.m_mostTurn = 0x40;
		pet.LocomoteToSprite1(token.m_first);
		break;
	case 9:
		if (pet.m_locomote.m_002c == true) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)12);
			return;
		}
		break;
	case 10:
		pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)20);
		return;
	case 12:
		token.m_4c = 8;
		pet.ResetDockingVariables0();
		pet.m_3cb8 = pet.MapFromUBall((UBall)0x17);
		pet.BlendDockToSprite1(pet.m_4ad4);
		break;
	case 15:
		pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)20);
		return;
	case 14:
		pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)24);
		return;
	case 20:
		token.m_4c = 8;
		pet.ResetDockingVariables0();
		pet.m_3cb8 = pet.MapFromUBall((UBall)0x17);
		pet.m_3c78 = 25;
		pet.m_3c88 = 128;
		pet.m_3c84 = -1;
		pet.BounceDockToSpriteHeldBySprite2(token.m_first, token.m_second);
		break;
	case 23:
		pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)8);
		return;
	case 24:
		token.m_4c = 28;
		pet.StealToyFromSprite1(token.m_second);
		break;
	case 28:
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

PlanSuckleSprite::PlanSuckleSprite() : Plan((PetPlanName)-1, PetPlanNameStrings[95], 'DEF ')
{
}

PlanSuckleSprite::PlanSuckleSprite(const PlanSuckleSprite &other) : Plan(other)
{
}

void PlanSuckleSprite::Execute(CharacterSprite &sprite, PlanToken &token)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	int index = token.m_index;
	XTSmartPtr<CharacterSprite *> other;
	if (!token.m_state) {
		if (pet.GetIsNewborn()) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)20);
			return;
		}
		token.m_state = 1;
	}
	switch (token.m_step) {
	case 0:
		pet.DetachSprites(-1, 0x29a);
		pet.ResetLocomoteVariables0();
		pet.m_locomote.m_lowest = -64;
		pet.m_locomote.m_mostTurn = 0x40;
		pet.m_locomote.m_highest = 64;
		pet.m_locomote.m_0014 = PercentChance(50);
		pet.LocomoteToSprite1(token.m_first);
		break;
	case 4:
		pet.WaitAndWatchSprite3(token.m_first, (UAction)1, false);
		break;
	case 5:
		if (!pet.IsSpriteBeingHeldByCursor1(token.m_first)) {
			pet.m_goalManager->PlanFailure();
			return;
		}
		if (pet.IsLocomotionTargetReached(token.m_first) != true) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)0);
			return;
		}
		if (((ToySprite3D *)&*token.m_first)->GetToyDistFromPetMouth(&pet) < 20) {
			if (pet.GetOtherSuitablePet(other, (EChrz)-1)) {
				int state = pet.GetPetCurrentState1(other);
				if (state == 0x43 || state == 0x44)
					break;
			}
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)8);
			return;
		}
		break;
	case 6:
		pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)4);
		return;
	case 8:
		token.m_4c = 0;
		pet.SuckleSprite1(token.m_first);
		break;
	case 10:
		if (pet.GetPetBiorhythm2(&pet, (PetBiorhythm)1) < 95 || pet.GetIsNewborn()) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)16);
			return;
		}
		break;
	case 12:
		pet.PlayUAction4((UAction)0x194, false, token.m_first, token.m_second, true);
		break;
	case 16:
		pet.HandleRewarded(pet.m_goalManager->GetActiveGoalToken()->m_first, g_EmptySprite, true, false);
		pet.m_goalManager->PlanSuccess();
		return;
	case 20:
		pet.WaitAndWatchSprite3(token.m_first, (UAction)0x1ad, false);
		break;
	case 21:
		if (!pet.IsSpriteBeingHeldByCursor1(token.m_first)) {
			pet.m_goalManager->PlanFailure();
			return;
		}
		if (((ToySprite3D *)&*token.m_first)->GetToyDistFromPetMouth(&pet) < 20) {
			if (pet.GetOtherSuitablePet(other, (EChrz)-1)) {
				int state = pet.GetPetCurrentState1(other);
				if (state == 0x43 || state == 0x44)
					break;
			}
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)8);
			return;
		}
		break;
	case 22:
		pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)20);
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

PlanSunYourself::PlanSunYourself() : Plan((PetPlanName)-1, PetPlanNameStrings[96], 'DEF ')
{
}

PlanSunYourself::PlanSunYourself(const PlanSunYourself &other) : Plan(other)
{
}

void PlanSunYourself::Execute(CharacterSprite &sprite, PlanToken &token)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	int index = token.m_index;
	if (!token.m_state)
		token.m_state = 1;
	switch (token.m_step) {
	case 0: {
		const XRegion &region = g_Oberon.m_0004->GetAdjRegion((EAreaAdj)7);
		if (region.GetN() <= 0) {
			pet.m_goalManager->PlanFailure();
			return;
		}
		pet.m_4b88 = region[Random() % region.GetN()];
		token.m_vars.m_70.x = rand2(pet.m_4b88.left, pet.m_4b88.right);
		token.m_vars.m_70.y = rand2(pet.m_4b88.top, pet.m_4b88.bottom);
		pet.ResetLocomoteVariables0();
		pet.m_locomote.m_lowest = -64;
		pet.m_locomote.m_highest = 64;
		pet.LocomoteToPoint2(token.m_vars.m_70.x, token.m_vars.m_70.y);
		break;
	}
	case 4:
		token.m_4c = 0;
		pet.PlayUAction4((UAction)1, false, token.m_first, token.m_second, true);
		break;
	case 8:
		token.m_4c = 0;
		pet.PlayUAction4((UAction)0x1a8, false, token.m_first, token.m_second, true);
		break;
	case 12:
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

PlanSwatSprite::PlanSwatSprite() : Plan((PetPlanName)-1, PetPlanNameStrings[97], 'DEF ')
{
}

PlanSwatSprite::PlanSwatSprite(const PlanSwatSprite &other) : Plan(other)
{
}

void PlanSwatSprite::Execute(CharacterSprite &sprite, PlanToken &token)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	int index = token.m_index;
	int cone = pet.GetSwatCone(false);
	if (!token.m_state) {
		token.m_state = 1;
		token.m_vars.m_6c = false;
		if (pet.IsSpriteInContainer1(token.m_first)) {
			token.m_vars.m_50 = rand2(20, 30);
			cone = pet.GetSwatCone(true);
		} else if (PercentChance(50))
			token.m_vars.m_50 = rand2(10, 15);
		else
			token.m_vars.m_50 = rand2(10, 30);
	}
	switch (token.m_step) {
	case 0:
		pet.ResetLocomoteVariables0();
		pet.m_locomote.m_mostTurn = cone;
		pet.m_locomote.m_reach = pet.m_internals.m_0000 / 2;
		if (pet.IsShelfHere0() && pet.IsSpriteInShelf1(token.m_first)) {
			int top = pet.GetSpriteDrawRect1(g_Case).top;
			XTPoint<int> point = pet.GetSpriteLocation1(token.m_first);
			if (point.y - top < 100)
				pet.m_locomote.m_reach = pet.m_internals.m_0000;
		}
		pet.m_locomote.m_0018 = token.m_vars.m_6c;
		token.m_vars.m_6c = false;
		pet.m_locomote.m_area = (ScreenArea)2;
		pet.LocomoteToSprite1(token.m_first);
		break;
	case 4:
		token.m_4c = 0;
		pet.SwatSprite1(token.m_first);
		break;
	case 5:
		if (!pet.IsSpriteInContainer1(token.m_first) && pet.GetDistanceToSprite1(token.m_first) > pet.m_internals.m_0000) {
			token.m_vars.m_6c = true;
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)0);
			return;
		}
		break;
	case 8:
		pet.HandleRewarded(pet.m_goalManager->GetActiveGoalToken()->m_first, g_EmptySprite, true, false);
		pet.m_goalManager->PlanSuccess();
		return;
	}
	if (index != token.m_index)
		return;
	if (token.m_step % 4 == 1) {
		if (token.m_3c > token.m_vars.m_50) {
			pet.HandleRewarded(pet.m_goalManager->GetActiveGoalToken()->m_first, g_EmptySprite, true, false);
			pet.m_goalManager->PlanSuccess();
			return;
		}
		if (pet.IsThisAMouse(token.m_first) && pet.IsSpriteInContainer1(token.m_first)) {
			pet.m_goalManager->PlanFailure();
			return;
		}
	}
	if (token.m_step % 4 == 2) {
		token.m_state = 5;
		pet.m_goalManager->UpdatePlan(token);
	} else if (token.m_step % 4 == 3)
		pet.m_goalManager->PlanFailure();
}

PlanSwitchSprite::PlanSwitchSprite() : Plan((PetPlanName)-1, PetPlanNameStrings[98], 'DEF ')
{
	m_toy = PercentChance(50) ? 29 : 4;
}

PlanSwitchSprite::PlanSwitchSprite(const PlanSwitchSprite &other) : Plan(other), m_toy(other.m_toy)
{
}

void PlanSwitchSprite::Execute(CharacterSprite &sprite, PlanToken &token)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	int index = token.m_index;
	if (!token.m_state) {
		token.m_state = 1;
		token.m_vars.m_90 = g_ShlGlobals->m_screen;
		pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)36);
		return;
	}
	switch (token.m_step) {
	case 36:
		if (!GetEdgePoint(sprite, token.m_vars.m_70)) {
			pet.m_goalManager->PlanFailure();
			return;
		}
		pet.ResetLocomoteVariables0();
		pet.m_locomote.m_0015 = false;
		pet.LocomoteToPoint2(token.m_vars.m_70.x, token.m_vars.m_70.y);
		break;
	case 37:
		if (pet.GetSpriteHoldingSprite1(token.m_first) != &pet) {
			pet.m_goalManager->PlanFailure();
			return;
		}
		break;
	case 40:
		pet.PlayDogAction4(0x5c2, false, token.m_first, token.m_second);
		break;
	case 41:
		if (pet.GetSpriteHoldingSprite1(token.m_first) != &pet) {
			pet.m_goalManager->PlanFailure();
			return;
		}
		break;
	case 44:
		token.m_vars.m_tries = 0;
		pet.GetOffEdgePoint(sprite, token.m_vars.m_78);
		pet.ResetLocomoteVariables0();
		pet.m_locomote.m_0015 = false;
		if (PercentChance(50))
			pet.m_locomote.m_gait = 7;
		pet.LocomoteToPoint2(token.m_vars.m_78.x, token.m_vars.m_78.y);
		break;
	case 45:
		if (!DoRectsMeet(pet.GetDrawRect(), g_ShlGlobals->m_screen) && token.m_vars.m_tries++ > 28) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)48);
			return;
		}
		if (pet.GetSpriteHoldingSprite1(token.m_first) != &pet) {
			pet.m_goalManager->PlanFailure();
			return;
		}
		break;
	case 48: {
		AlpoSprite *old = (AlpoSprite *)&*pet.m_3300;
		pet.DetachSprites(-1, 0x29a);
		AlpoSprite *toy = GetNewToy(pet);
		if (!toy) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)64);
			return;
		}
		token.m_first = toy;
		pet.m_goalManager->GetActiveGoalToken()->m_first = toy;
		if (old && old->GetAdjValue((EAdj)4) != 100)
			old->SetShouldIBeDeleted(true);
		pet.ResetLocomoteVariables0();
		pet.m_locomote.m_0015 = false;
		pet.LocomoteToPoint2(token.m_vars.m_70.x, token.m_vars.m_70.y);
		break;
	}
	case 52:
		pet.PlayDogAction4(0x5c2, false, token.m_first, token.m_second);
		pet.LookAtUser();
		break;
	case 53:
		if (pet.GetSpriteHoldingSprite1(token.m_first) != &pet) {
			pet.m_goalManager->PlanFailure();
			return;
		}
		break;
	case 54:
		if (PercentChance(50)) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)60);
			return;
		}
		break;
	case 56:
		pet.DropSprite2((UAction)0x4e, 0);
		break;
	case 60:
		pet.HandleRewarded(pet.m_goalManager->GetActiveGoalToken()->m_first, g_EmptySprite, true, false);
		pet.m_goalManager->PlanSuccess();
		return;
	case 64:
		pet.m_goalManager->PlanFailure();
		return;
	}
	if (index != token.m_index)
		return;
	if (token.m_step % 4 == 1 && !(token.m_vars.m_90 == g_ShlGlobals->m_screen)) {
		pet.m_goalManager->PlanFailure();
		return;
	}
	if (token.m_step % 4 == 2) {
		token.m_state = 5;
		pet.m_goalManager->UpdatePlan(token);
	} else if (token.m_step % 4 == 3)
		pet.m_goalManager->PlanFailure();
}

AlpoSprite *PlanSwitchSprite::GetNewToy(CharacterSprite &sprite) const
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	char path[256];
	sprintf(path, "%s%s%s", "\\Resource\\Toyz\\", m_toy == 29 ? "Stick" : "Bone", ".toy");
	ToySprite *toy = dynamic_cast<ToySprite *>(XDownload::DLLNew((ELoadType)2, path, 0));
	if (toy) {
		toy->InitToy(true, 0);
		if (toy->GetAdjValue((EAdj)8) == 100) {
			delete toy;
			return 0;
		}
		g_Oberon.MoveAlpoToHere(*toy, -1);
		pet.AttachSprite(toy, pet.MapFromUBall((UBall)3), (E3DToyAttach)0, -1, 0, true, (EStackMode)0);
		toy->SetUsed(&pet);
	}
	return toy;
}

// The place at the left or right edge of the screen that this pet has to turn least for, seen by the way to it
bool PlanSwitchSprite::GetEdgePoint(CharacterSprite &sprite, XTPoint<int> &point) const
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	float left = 1000;
	float right = 1000;
	int margin = pet.m_internals.m_0000 / 4;
	if (g_ShlGlobals->m_screen.right - g_ShlGlobals->m_screen.left < pet.m_internals.m_0000 * 3)
		return false;
	XTPoint<int> here, leftPoint, rightPoint;
	here = leftPoint = rightPoint = pet.GetSpriteLocation1(&pet);
	leftPoint.x = g_ShlGlobals->m_screen.left + margin;
	rightPoint.x = g_ShlGlobals->m_screen.right - margin;
	int rotation = pet.GetSpriteRotation1(&pet);
	if (here.y < g_ShlGlobals->m_screen.top + pet.m_internals.m_0004)
		leftPoint.y = rightPoint.y = g_ShlGlobals->m_screen.top + pet.m_internals.m_0004;
	if (here.y > g_ShlGlobals->m_screen.bottom - pet.m_internals.m_0004)
		leftPoint.y = rightPoint.y = g_ShlGlobals->m_screen.bottom - pet.m_internals.m_0004;
	if (abs(MinDiffAngle(rotation, 64)) < 5) {
		point = leftPoint;
		return true;
	}
	if (abs(MinDiffAngle(rotation, -64)) < 5) {
		point = rightPoint;
		return true;
	}
	int distance = here.x - leftPoint.x;
	if (distance > 0)
		left = (float)abs(MinDiffAngle(rotation, 64)) / distance;
	int distance2 = rightPoint.x - here.x;
	if (distance2 > 0)
		right = (float)abs(MinDiffAngle(rotation, -64)) / distance2;
	if (left < right) {
		if (left < 0.4) {
			point = leftPoint;
			return true;
		}
	} else if (right < 0.4) {
		point = rightPoint;
		return true;
	}
	return false;
}

PlanTossSpriteWithPet::PlanTossSpriteWithPet() : Plan((PetPlanName)-1, PetPlanNameStrings[99], 'DEF ')
{
}

PlanTossSpriteWithPet::PlanTossSpriteWithPet(const PlanTossSpriteWithPet &other) : Plan(other)
{
}

void PlanTossSpriteWithPet::Execute(CharacterSprite &sprite, PlanToken &token)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	int index = token.m_index;
	if (!token.m_state) {
		token.m_state = 1;
		if (!token.m_28) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)40);
			return;
		}
	}
	switch (token.m_step) {
	case 0:
		token.m_4c = 0;
		pet.ResetLocomoteVariables0();
		pet.m_locomote.m_reach = pet.m_internals.m_0000 / 2;
		pet.LocomoteToPoint2(g_ShlGlobals->m_screen.left + 50, g_ShlGlobals->m_screen.bottom - 150);
		break;
	case 4:
		if (Magnitude(-64 - pet.GetSpriteRotation1(&pet)) < 10) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)8);
			return;
		}
		pet.BounceToRotation1(-64);
		break;
	case 7:
		if (token.m_40 > 10) {
			pet.m_goalManager->PlanFailure();
			return;
		}
		pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)4);
		return;
	case 8:
		pet.m_4b80 = pet.GetBallPointAfterSimulation(pet.MapFromUBall((UBall)20), pet.MapFromUAction((UAction)0x208), -1, pet.GetSpriteRotation1(&pet), pet.GetBallPoint(pet.MapFromUBall((UBall)4)), pet.MapFromUBall((UBall)4));
		((PetSprite *)&*token.m_second)->PushEvent((EventName)0x1d, token.m_first, &pet);
		pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)12);
		return;
	case 12:
		pet.WaitAndWatchSprite3(token.m_second, (UAction)1, false);
		break;
	case 16:
		pet.WaitAndWatchSprite3(token.m_second, (UAction)1, false);
		break;
	case 17:
		if (((PetSprite *)&*token.m_second)->m_goalManager->GetActiveGoalToken()->m_plan.m_step >= 52) {
			pet.ResetStack((ResetType)0, 5);
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)20);
			return;
		}
		break;
	case 18:
		pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)16);
		return;
	case 20:
		pet.TossSpriteWithPet2(token.m_first, token.m_second);
		break;
	case 40:
		token.m_vars.m_54 = NormalizeAngleFunc(pet.GetSpriteRotation1(token.m_second) + 128);
		pet.m_4b80 = pet.GetBallPointAfterSimulation(pet.MapFromUBall((UBall)4), pet.MapFromUAction((UAction)0x208), -1, token.m_vars.m_54, ((PetSprite *)&*token.m_second)->m_4b80, pet.MapFromUBall((UBall)20));
		pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)44);
		return;
	case 44:
		token.m_4c = 0;
		pet.ResetLocomoteVariables0();
		pet.m_locomote.m_reach = pet.m_internals.m_0000 / 2;
		pet.m_locomote.m_7c = token.m_second;
		pet.LocomoteToPoint2(pet.m_4b80.x, pet.m_4b80.y);
		break;
	case 48:
		pet.m_4ae4->SetDrawPoint(pet.m_4b80);
		pet.ResetDockingVariables0();
		pet.m_3c80 = pet.m_3cb8 = pet.MapFromUBall((UBall)4);
		pet.m_3c88 = token.m_vars.m_54;
		pet.BounceDockToSprite2(pet.m_4ae4, -1);
		if (index != token.m_index)
			return;
		pet.LookAtSprite1(token.m_second);
		break;
	case 51:
		if (token.m_40 > 10) {
			pet.m_goalManager->PlanFailure();
			return;
		}
		pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)48);
		return;
	case 52:
		pet.TossSpriteWithPet2(0, token.m_second);
		break;
	case 24:
	case 56:
		pet.HandleRewarded(pet.m_goalManager->GetActiveGoalToken()->m_first, g_EmptySprite, true, false);
		pet.m_goalManager->PlanSuccess();
		return;
	}
	if (index != token.m_index)
		return;
	if (token.m_step % 4 == 1) {
		if (pet.IsSpriteInContainer1(token.m_second) || pet.IsSpriteBeingHeldByCursor1(token.m_second) || ((PetSprite *)(AlpoSprite *)token.m_second)->m_internals.m_isBehindPetDoor || (token.m_step >= 16 && ((PetSprite *)&*token.m_second)->m_goalManager->GetActiveGoalToken()->m_plan.m_index != token.m_index)) {
			pet.m_goalManager->PlanFailure();
			return;
		}
		if (pet.IsSpriteInContainer1(token.m_first) || pet.IsSpriteBeingHeldByCursor1(token.m_first)) {
			pet.m_goalManager->PlanFailure();
			return;
		}
	}
	if (token.m_step % 4 == 2) {
		token.m_state = 5;
		pet.m_goalManager->UpdatePlan(token);
	} else if (token.m_step % 4 == 3)
		pet.m_goalManager->PlanFailure();
}

PlanTugOnSprite::PlanTugOnSprite() : Plan((PetPlanName)-1, PetPlanNameStrings[107], 'DEF ')
{
}

PlanTugOnSprite::PlanTugOnSprite(const PlanTugOnSprite &other) : Plan(other)
{
}

void PlanTugOnSprite::Execute(CharacterSprite &sprite, PlanToken &token)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	int index = token.m_index;
	if (!token.m_state) {
		token.m_state = 1;
		token.m_vars.m_tries = 0;
		if (pet.IsThisAPet(token.m_second)) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)44);
			return;
		}
	}
	switch (token.m_step) {
	case 0:
		pet.ResetLocomoteVariables0();
		pet.m_locomote.m_lowest = -64;
		pet.m_locomote.m_mostTurn = 0x40;
		pet.m_locomote.m_highest = 64;
		pet.m_locomote.m_0014 = PercentChance(50);
		pet.LocomoteToSprite1(token.m_first);
		break;
	case 4:
		pet.WaitAndWatchSprite3(token.m_first, (UAction)0xde, false);
		pet.EyesMean();
		break;
	case 5:
		if (!pet.IsSpriteBeingHeldByCursor1(token.m_first)) {
			pet.m_goalManager->PlanFailure();
			return;
		}
		if (pet.IsLocomotionTargetReached(token.m_first) != true) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)0);
			return;
		}
		if (((ToySprite3D *)&*token.m_first)->GetToyDistFromPetMouth(&pet) < 20) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)8);
			return;
		}
		break;
	case 6:
		pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)4);
		return;
	case 8:
		token.m_4c = 0;
		pet.UserTugSprite1(token.m_first);
		break;
	case 12:
		pet.HandleRewarded(pet.m_goalManager->GetActiveGoalToken()->m_first, g_EmptySprite, true, false);
		pet.m_goalManager->PlanSuccess();
		return;
	case 44: {
		AffinityDescriptor affinity;
		pet.GetPersonality()->GetAffinity(token.m_second->m_loadInfo.m_guid, affinity);
		if (!affinity.m_type)
			pet.EyesMean();
		pet.ResetLocomoteVariables0();
		pet.m_locomote.m_0015 = false;
		pet.m_locomote.m_reach = pet.m_internals.m_0000 * 2;
		pet.LocomoteToSprite1(token.m_second);
		break;
	}
	case 48: {
		XTRect<int, long> rect = pet.GetSpriteDrawRect1(&pet);
		int rotation = g_ShlGlobals->m_screen.right - rect.right < pet.m_internals.m_0000 ? 64 : -64;
		if (Magnitude(rotation - pet.GetSpriteRotation1(&pet)) < 25) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)52);
			return;
		}
		pet.BounceToRotation1(rotation);
		if (index != token.m_index)
			return;
		pet.LookAtSprite1(token.m_second);
		pet.m_303c = 4;
		break;
	}
	case 51:
		if (token.m_40 > 10) {
			pet.m_goalManager->PlanFailure();
			return;
		}
		pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)48);
		return;
	case 52:
		((PetSprite *)&*token.m_second)->PushEvent((EventName)0x21, g_EmptySprite, &pet);
		pet.WaitAndWatchSprite3(token.m_second, (UAction)0x10a, false);
		break;
	case 53:
		if (token.m_vars.m_tries > 5) {
			pet.m_goalManager->PlanFailure();
			return;
		}
		break;
	case 54:
		token.m_vars.m_tries++;
		pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)52);
		return;
	case 56:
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

PlanWantAttention::PlanWantAttention() : Plan((PetPlanName)-1, PetPlanNameStrings[108], 'DEF ')
{
}

PlanWantAttention::PlanWantAttention(const PlanWantAttention &other) : Plan(other)
{
}

void PlanWantAttention::Execute(CharacterSprite &sprite, PlanToken &token)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	int index = token.m_index;
	if (!token.m_state) {
		token.m_state = 1;
		token.m_vars.m_tries = 0;
	}
	switch (token.m_step) {
	case 0:
		token.m_first = g_CursorSprite;
		pet.ResetLocomoteVariables0();
		pet.m_locomote.m_mostTurn = 0x40;
		pet.LocomoteToSprite1(token.m_first);
		break;
	case 4:
		token.m_4c = 0;
		pet.LookAtUser();
		pet.ResetDockingVariables0();
		pet.m_3cb8 = pet.MapFromUBall((UBall)0x11);
		pet.m_3c88 = pet.GetSpriteRotation1(&pet);
		if (pet.m_3c88 >= -128 && pet.m_3c88 <= 0)
			pet.m_3c88 = -64;
		else
			pet.m_3c88 = 64;
		pet.BounceDockToSprite2(token.m_first, -1);
		break;
	case 7:
		pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)8);
		return;
	case 8:
		token.m_vars.m_tries++;
		if (token.m_vars.m_tries > 2) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)12);
			return;
		}
		pet.LookForward();
		pet.PlayUAction4((UAction)0xc9, false, token.m_first, token.m_first, true);
		break;
	case 9:
		if (pet.GetDistanceToSprite1(token.m_first) > pet.m_internals.m_0000) {
			pet.ResetStack((ResetType)0, 5);
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)0);
			return;
		}
		break;
	case 10:
		if (token.m_40 < 10 || PercentChance(50)) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)8);
			return;
		}
		break;
	case 12:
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

PlanWatchClouds::PlanWatchClouds() : Plan((PetPlanName)-1, PetPlanNameStrings[109], 'DEF ')
{
}

PlanWatchClouds::PlanWatchClouds(const PlanWatchClouds &other) : Plan(other)
{
}

void PlanWatchClouds::Execute(CharacterSprite &sprite, PlanToken &token)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	int index = token.m_index;
	if (!token.m_state)
		token.m_state = 1;
	switch (token.m_step) {
	case 0: {
		if (g_Oberon.m_0004->GetAdjRegion((EAreaAdj)6).GetN() <= 0) {
			pet.m_goalManager->PlanFailure();
			return;
		}
		pet.ResetLocomoteVariables0();
		pet.m_locomote.m_lowest = 100;
		pet.m_locomote.m_highest = -100;
		const XTRect<int, long> &screen = g_ShlGlobals->m_screen;
		token.m_vars.m_70.x = rand2(-200, 200) + (screen.right - screen.left) / 2 + g_ShlGlobals->m_screen.left;
		token.m_vars.m_70.y = g_Oberon.m_0004->GetHorizonAt(token.m_vars.m_70) + 30;
		pet.LocomoteToPoint2(token.m_vars.m_70.x, token.m_vars.m_70.y);
		break;
	}
	case 4:
		token.m_4c = 0;
		pet.LookForward();
		pet.PlayUAction4((UAction)0x1a9, false, token.m_first, token.m_second, true);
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

PlanWrestlePet::PlanWrestlePet() : Plan((PetPlanName)-1, PetPlanNameStrings[110], 'DEF ')
{
}

PlanWrestlePet::PlanWrestlePet(const PlanWrestlePet &other) : Plan(other)
{
}

void PlanWrestlePet::Execute(CharacterSprite &sprite, PlanToken &token)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	int index = token.m_index;
	if (!token.m_state) {
		token.m_state = 1;
		pet.m_activities.m_isWrestling = true;
		if (!token.m_28) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)40);
			return;
		}
	}
	switch (token.m_step) {
	case 0: {
		int neutral = pet.m_neutral;
		if (neutral != pet.MapFromUNeutral((UNeutral)16)) {
			pet.m_goalManager->PlanFailure();
			return;
		}
		if (!pet.m_activities.m_isWrestling) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)4);
			return;
		}
		token.m_4c = 0;
		((PetSprite *)&*token.m_second)->PushEvent((EventName)0x28, g_EmptySprite, &pet);
		pet.WrestlePet2(token.m_second, true);
		break;
	}
	case 4:
		pet.HandleRewarded(pet.m_goalManager->GetActiveGoalToken()->m_first, g_EmptySprite, true, false);
		pet.m_goalManager->PlanSuccess();
		return;
	case 40:
		if (!pet.m_activities.m_isWrestling) {
			pet.m_goalManager->SetupGoToStep(token, (PlanStepIndex)44);
			return;
		}
		token.m_4c = 40;
		pet.WrestlePet2(token.m_second, false);
		break;
	case 44:
		pet.HandleRewarded(pet.m_goalManager->GetActiveGoalToken()->m_first, g_EmptySprite, true, false);
		pet.m_goalManager->PlanSuccess();
		return;
	}
	if (index != token.m_index)
		return;
	if (token.m_step % 4 == 1 && (pet.IsSpriteInContainer1(token.m_second) || pet.IsSpriteBeingHeldByCursor1(token.m_second) || ((PetSprite *)(AlpoSprite *)token.m_second)->m_internals.m_isBehindPetDoor)) {
		pet.m_goalManager->PlanFailure();
		return;
	}
	if (token.m_step % 4 == 2) {
		token.m_state = 5;
		pet.m_goalManager->UpdatePlan(token);
	} else if (token.m_step % 4 == 3)
		pet.m_goalManager->PlanFailure();
}
