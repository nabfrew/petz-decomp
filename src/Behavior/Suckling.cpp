// How a young pet drinks from the bottle, standing and on its back. The name of the file is guessed.
#include "PetzCommon.h"
#include <stdlib.h>
#include "XStruct.h"
#include "Sprites.h"
#include "Affinity.h"
#include "ShlGlobals.h"
#include "GoalManager.h"
#include "States.h"
#include "CursorSprite.h"
#include "ScriptVerbs.h"
#include "XBallz.h"

// The sprite is known to be the bottle here. How the authors wrote this is not known.
#define Bottle(P) ((ToySprite3D *)(AlpoSprite *)(P))

StateSucklingStand::StateSucklingStand() : State(67, 'DEF ')
{
}

StateSucklingStand::StateSucklingStand(const StateSucklingStand &other) : State(other)
{
}

void StateSucklingStand::Execute(CharacterSprite &sprite, bool isNew, bool isLeaving)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	int flags;
	if (isNew) {
		pet.m_activities.m_140 = pet.m_other;
		Bottle(pet.m_activities.m_140)->m_tuggingPet = &pet;
		Bottle(pet.m_activities.m_140)->m_3cac = 3;
		pet.m_ballz->ShowOrHideBall(pet.MapFromUBall((UBall)19), false);
		pet.m_activities.m_140->m_ballz->ShowOrHideBall(3, false);
		pet.m_activities.m_140->SetDepth(&pet, 2);
		pet.LookAtSprite1(g_CursorSprite);
		pet.m_4b78 = 0;
		pet.m_action = (UAction)(pet.GetIsNewborn() ? 0x1af : 0x118);
		pet.PushUAction(pet.m_action);
	}
	if (isLeaving) {
		if (pet.m_activities.m_140) {
			Bottle(pet.m_activities.m_140)->m_tuggingPet = 0;
			Bottle(pet.m_activities.m_140)->m_3cac = 0;
			pet.m_activities.m_140->SetDepth(0, 0);
		}
		if (pet.GetNextState() != 68) {
			if (pet.m_activities.m_140) {
				pet.m_activities.m_140->PlayFoleySound((EFoleySound)5, (EFlavor)-1);
				pet.m_activities.m_140->m_ballz->ShowOrHideBall(3, true);
			}
			pet.m_ballz->ShowOrHideBall(pet.MapFromUBall((UBall)19), true);
		}
		pet.m_fudgers[5].Reset();
		pet.m_fudgers[6].Reset();
		pet.m_fudgers[7].Reset();
		if (pet.GetIsNewborn())
			pet.EyesClosed();
		return;
	}
	int distance = Bottle(pet.m_activities.m_140)->GetHandDistFromPetMouth(&pet);
	if (!pet.GetIsNewborn() && pet.m_action != 0x119 && (distance > 75 || rand2(0, 200) == 1)) {
		pet.ResetStack((ResetType)1, 5);
		pet.m_fudgers[0].SetAimRate(100);
		pet.PushScriptElements(VERB_TARGET_SPRITE, g_CursorSprite->GetID(), pet.m_internals.m_0000, pet.m_internals.m_0004, 3, VERB_END);
		pet.m_action = (UAction)0x119;
		pet.PushUAction(pet.m_action);
		pet.PushScriptElements(VERB_TARGET_SPRITE, 0, 0, 0, 0, VERB_END);
		pet.m_activities.m_140->PlayFoleySound((EFoleySound)0, (EFlavor)-1);
	}
	bool isLost = distance > 100 || (pet.AmIDoglike() || !g_ShlGlobals->m_30 || pet.GetIsNewborn()) && !pet.IsSpriteBeingHeldByCursor1(pet.m_activities.m_140);
	if (isLost) {
		pet.m_goalManager->SetPlanStepStatus((PlanStatus)4);
		return;
	}
	if (!pet.IsSpriteBeingHeldByCursor1(pet.m_activities.m_140) && pet.AmICatlike() && g_ShlGlobals->m_30 && !pet.GetIsNewborn()) {
		pet.AttachSprite(pet.m_activities.m_140, pet.MapFromUBall((UBall)19), (E3DToyAttach)0, -1, 0, true, (EStackMode)0);
		pet.ResetStack((ResetType)1, 5);
		pet.NewState((PetState)68);
		return;
	}
	if (!pet.PopScript(&flags) && flags & 1) {
		if (pet.m_4b78 % 10 == 0)
			pet.PetJustAteSomething(pet.m_activities.m_140);
		bool isFull = pet.GetPetBiorhythm2(&pet, (PetBiorhythm)1) > 95 && PercentChance(pet.GetTraitValue2(&pet, (BehaviorTrait)0) < 30 ? 5 : 20);
		pet.m_4b78++;
		if (isFull && pet.m_4b78 > 10) {
			pet.m_goalManager->SetPlanStepStatus((PlanStatus)3);
			return;
		}
		if (PercentChance(20) || pet.GetIsNewborn())
			pet.EyesClosed();
		else
			pet.EyesNormal();
		pet.m_action = (UAction)(pet.GetIsNewborn() ? 0x1af : 0x118);
		pet.PushUAction(pet.m_action);
		pet.PopScript(&flags);
	}
}

StateSucklingOnBack::StateSucklingOnBack() : State(68, 'DEF ')
{
}

StateSucklingOnBack::StateSucklingOnBack(const StateSucklingOnBack &other) : State(other)
{
}

void StateSucklingOnBack::Execute(CharacterSprite &sprite, bool isNew, bool isLeaving)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	int flags;
	if (isNew) {
		pet.m_4b78 = 0;
		Bottle(pet.m_activities.m_140)->m_tuggingPet = &pet;
		Bottle(pet.m_activities.m_140)->m_3cac = 3;
		pet.LookForward();
		pet.m_ballz->ShowOrHideBall(pet.MapFromUBall((UBall)19), false);
		pet.m_activities.m_140->m_ballz->ShowOrHideBall(3, false);
		pet.m_activities.m_140->PlayFoleySound((EFoleySound)0, (EFlavor)-1);
		pet.PushUAction((UAction)0x11a);
	}
	if (isLeaving) {
		pet.DetachSprites(-1, 666);
		pet.m_ballz->ShowOrHideBall(pet.MapFromUBall((UBall)19), true);
		if (pet.m_activities.m_140) {
			Bottle(pet.m_activities.m_140)->m_tuggingPet = 0;
			Bottle(pet.m_activities.m_140)->m_3cac = 0;
			pet.m_activities.m_140->PlayFoleySound((EFoleySound)5, (EFlavor)-1);
			pet.m_activities.m_140->m_ballz->ShowOrHideBall(3, true);
		}
		return;
	}
	if (pet.IsSpriteBeingHeldByCursor1(pet.m_activities.m_140)) {
		pet.ResetStack((ResetType)1, 5);
		pet.m_goalManager->SetPlanStepStatus((PlanStatus)4);
		return;
	}
	if (!pet.PopScript(&flags) && flags & 1) {
		if (pet.m_4b78 % 10 == 0)
			pet.PetJustAteSomething(pet.m_activities.m_140);
		bool isFull = pet.GetPetBiorhythm2(&pet, (PetBiorhythm)1) > 95 && PercentChance(pet.GetTraitValue2(&pet, (BehaviorTrait)0) < 30 ? 5 : 20);
		pet.m_4b78++;
		if (isFull && pet.m_4b78 > 10) {
			pet.m_goalManager->SetPlanStepStatus((PlanStatus)3);
			return;
		}
		if (PercentChance(20))
			pet.EyesClosed();
		else
			pet.EyesNormal();
		pet.PushUAction((UAction)0x11a);
		pet.PopScript(&flags);
	}
}
