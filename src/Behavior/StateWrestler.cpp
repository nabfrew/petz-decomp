// States of two pets that wrestle. The name of the file is guessed.
#include "PetzCommon.h"
#include <stdlib.h>
#include "XStruct.h"
#include "Sprites.h"
#include "Affinity.h"
#include "ShlGlobals.h"
#include "GoalManager.h"
#include "States.h"

// The other one is known to be a pet here. How the authors wrote this is not known.
#define Pet(P) ((PetSprite *)(AlpoSprite *)(P))

StateWrestler::StateWrestler() : State(0x49, 'DEF ')
{
}

StateWrestler::StateWrestler(const StateWrestler &other) : State(other)
{
}

void StateWrestler::Execute(CharacterSprite &sprite, bool isNew, bool isLeaving)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	if (isNew) {
		pet.m_internals.m_009c = false;
		pet.SetDepth(0, -1);
		pet.m_3b70 = 50;
		pet.m_4b98 = false;
		pet.LookForward();
		if (!pet.m_4b7c) {
			pet.ResetStack((ResetType)2, 5);
			pet.SupressNextAutoTransition();
			pet.AttachSprite(Pet(pet.m_other), pet.MapFromUBall((UBall)0x14), (E3DToyAttach)0, Pet(pet.m_other)->MapFromUBall((UBall)0x10), 0, true, (EStackMode)0);
			pet.m_action = (UAction)0xe4;
		} else
			pet.m_action = pet.GetWrestlerAction();
		pet.m_4b7c = true;
		pet.m_4ba0 = 0;
		pet.m_4b78 = 0;
		pet.m_activities.m_48 = 0;
		pet.m_4b9c = rand2(-1, 1);
		RelationshipType relation;
		pet.GetSpriteRelationship(Pet(pet.m_other), relation, false);
		if (relation.m_8 == 0)
			pet.PushUAction((UAction)0x61);
		else
			pet.PushUAction((UAction)0x5d);
		pet.PushUAction(pet.m_action);
	}
	if (isLeaving) {
		if (pet.GetNextState() != 0x4b)
			pet.CleanUpAfterWrestling(false);
		return;
	}
	if (!isNew) {
		int state = Pet(pet.m_other)->GetCurState();
		if (state == 0x4b) {
			pet.NewState((PetState)0x4b);
			return;
		}
		if (state != 0x4a) {
			pet.CleanUpAfterWrestling(true);
			return;
		}
	}
	int result;
	if (!pet.PopScript(&result)) {
		if (pet.m_action == 0xe8 && pet.m_4b9c != 0 && PercentChance(50)) {
			pet.m_activities.m_48 = pet.m_4b9c * rand2(1, 5);
			pet.m_fudgers[0].SetFudgerNow(AddAngles(pet.m_activities.m_48, pet.m_nextBallState.m_rotation.m_angle));
		} else
			pet.m_activities.m_48 = 0;
		if (PercentChance(pet.m_action == 0xe8 ? 10 : 2))
			pet.MapAndPlayPetSound((PetSoundType)9);
		if (result & 1) {
			XTRect<int, long> rect = pet.GetSpriteDrawRect1(&pet);
			if (rect.left < GetScreen().left || rect.right > GetScreen().right || rect.top < GetScreen().top || rect.bottom > GetScreen().bottom)
				pet.m_4ba0++;
			if (PercentChance(5) && pet.m_4b78 > 1 || pet.m_4ba0 > 0) {
				pet.CleanUpAfterWrestling(true);
				return;
			}
			pet.m_action = pet.GetWrestlerAction();
			if (pet.m_4b9c)
				pet.m_4b9c = PickFrom2(-1, 1);
			pet.PushUAction(pet.m_action);
			if (!pet.PopScript(&result))
				pet.m_4b78++;
		}
	}
}

StateWrestlee::StateWrestlee() : State(0x4a, 'DEF ')
{
}

StateWrestlee::StateWrestlee(const StateWrestlee &other) : State(other)
{
}

void StateWrestlee::Execute(CharacterSprite &sprite, bool isNew, bool isLeaving)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	if (isNew) {
		pet.m_internals.m_009c = false;
		pet.m_4b78 = 0;
		pet.SetDepth(0, -1);
		pet.m_3b70 = 50;
		pet.LookForward();
		PetSprite *other = Pet(pet.m_other);
		if (!pet.m_4b7c) {
			pet.ResetStack((ResetType)2, 5);
			pet.SupressNextAutoTransition();
			pet.m_action = (UAction)0xe5;
			pet.m_fudgers[0].SetFudgerNow(AddAngles(other->m_nextBallState.m_rotation.m_angle, -64));
		} else
			pet.m_action = pet.MapWrestlerMasterToSlave(other);
		pet.m_4b7c = true;
		if (pet.m_action) {
			pet.PushUAction(pet.m_action);
			RelationshipType relation;
			pet.GetSpriteRelationship(Pet(pet.m_other), relation, false);
			if (relation.m_8 == 0)
				pet.PushUAction((UAction)0x61);
			else
				pet.PushUAction((UAction)0x5d);
		}
	}
	if (isLeaving) {
		if (pet.GetNextState() != 0x4b)
			pet.CleanUpAfterWrestling(false);
		return;
	}
	int state = Pet(pet.m_other)->GetCurState();
	if (state != 0x49 && state != 0x4b && state != 0x4e) {
		pet.CleanUpAfterWrestling(true);
		return;
	}
	if (Pet(pet.m_other)->m_activities.m_48)
		pet.m_fudgers[0].SetFudgerNow(AddAngles(pet.m_nextBallState.m_rotation.m_angle, Pet(pet.m_other)->m_activities.m_48));
	int result;
	if (!pet.PopScript(&result)) {
		if (PercentChance(pet.m_action == 0xe9 ? 10 : 2))
			pet.MapAndPlayPetSound((PetSoundType)9);
		if (result & 1) {
			if (PercentChance(5) && pet.m_4b78 > 2) {
				pet.CleanUpAfterWrestling(true);
				return;
			}
			pet.m_action = pet.MapWrestlerMasterToSlave(Pet(pet.m_other));
			if (PercentChance(pet.GetIsAdult() ? 25 : 80) && pet.m_action) {
				pet.NewState((PetState)0x4b);
				return;
			}
			if (pet.m_action) {
				pet.PushUAction(pet.m_action);
				if (pet.PopScript(&result))
					return;
			}
			pet.m_4b78++;
		}
	}
}

StateWrestleSwitch::StateWrestleSwitch() : State(0x4b, 'DEF ')
{
}

StateWrestleSwitch::StateWrestleSwitch(const StateWrestleSwitch &other) : State(other)
{
}

void StateWrestleSwitch::Execute(CharacterSprite &sprite, bool isNew, bool isLeaving)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	if (isNew) {
		pet.ResetStack((ResetType)2, 5);
		pet.SupressNextAutoTransition();
		int neutral = pet.GetNeutral();
		if (neutral == pet.MapFromUNeutral((UNeutral)0x11)) {
			pet.m_activities.m_46 = true;
			pet.m_action = pet.MapWrestlerSlaveToMaster(Pet(pet.m_other));
		} else if (neutral == pet.MapFromUNeutral((UNeutral)0x13)) {
			pet.m_activities.m_46 = true;
			pet.m_action = pet.MapWrestlerSlaveToMaster(Pet(pet.m_other));
		} else if (neutral == pet.MapFromUNeutral((UNeutral)0x12)) {
			pet.m_activities.m_46 = false;
			pet.m_action = PercentChance(pet.GetIsAdult() ? 25 : 80) ? (UAction)0xeb : (UAction)0xfc;
		} else if (neutral == pet.MapFromUNeutral((UNeutral)0x14)) {
			pet.m_activities.m_46 = false;
			pet.m_action = (UAction)0xf9;
		}
		if (!pet.m_action) {
			pet.CleanUpAfterWrestling(true);
			return;
		}
		pet.PushUAction(pet.m_action);
	}
	if (isLeaving) {
		int next = pet.GetNextState();
		if (next != 0x49 && next != 0x4a)
			pet.CleanUpAfterWrestling(false);
		return;
	}
	int result;
	if (!pet.PopScript(&result)) {
		if (pet.IsCued((CueType)2) && !pet.m_activities.m_46) {
			Pet(pet.m_other)->DetachSprites(-1, 666);
			pet.AttachSprite(Pet(pet.m_other), pet.MapFromUBall((UBall)0x14), (E3DToyAttach)0, Pet(pet.m_other)->MapFromUBall((UBall)0x10), 0, true, (EStackMode)0);
		}
		int state = Pet(pet.m_other)->GetCurState();
		if (!isNew && state != 0x4b && state != 0x4e && state != 0x49 && state != 0x4a) {
			pet.CleanUpAfterWrestling(true);
			return;
		}
		if (pet.m_activities.m_46 && state == 0x49) {
			pet.ResetStack((ResetType)2, 5);
			pet.SupressNextAutoTransition();
			pet.NewState((PetState)0x4a);
			return;
		}
		if (PercentChance(10))
			pet.MapAndPlayPetSound((PetSoundType)9);
		if (result & 1 && !pet.m_activities.m_46)
			pet.NewState((PetState)0x49);
	}
}

void PetSprite::CleanUpAfterWrestling(bool reset)
{
	if (m_activities.m_isWrestling) {
		m_activities.m_isWrestling = false;
		if (GetControlSprite() && GetControlSprite()->GetIsPetz())
			DetachSprites(-1, 666);
		if (reset) {
			ResetStack((ResetType)0, 5);
			m_goalManager->SetPlanStepStatus((PlanStatus)3);
		}
	}
}

UAction PetSprite::GetWrestlerAction()
{
	m_4b98 = true;
	int n = (rand() >> 2) % 101;
	if (GetNeutral() == MapFromUNeutral((UNeutral)0x11)) {
		if (n < 30)
			return (UAction)0xe6;
		if (n < 60)
			return (UAction)0xe8;
		return (UAction)0xec;
	}
	if (GetNeutral() == MapFromUNeutral((UNeutral)0x13)) {
		if (n < 15)
			return (UAction)0xf3;
		if (n < 30)
			return (UAction)0xf1;
		if (n < 55)
			return (UAction)0xf2;
		if (n < 60)
			return (UAction)0xee;
		if (n < 65)
			return (UAction)0xf0;
		return (UAction)0xfd;
	}
	return (UAction)0;
}

UAction PetSprite::MapWrestlerMasterToSlave(PetSprite *master)
{
	if (master->m_4b98) {
		master->m_4b98 = false;
		switch (master->m_action) {
		case 0xe6:
			return (UAction)0xe7;
		case 0xe8:
			return (UAction)0xe9;
		case 0xec:
			return (UAction)0xf5;
		case 0xfd:
			return (UAction)0xfb;
		case 0xf1:
			return (UAction)0xf6;
		case 0xf2:
			return (UAction)0xf7;
		case 0xf3:
			return (UAction)0xf8;
		case 0xee:
			return (UAction)0xed;
		case 0xf0:
			return (UAction)0xef;
		default:
			dprintf("## WARNING: Unknown wrestle master animation: MapWrestlerMasterToSlave");
		}
	}
	return (UAction)0;
}

UAction PetSprite::MapWrestlerSlaveToMaster(PetSprite *slave)
{
	switch (slave->m_action) {
	case 0xfc:
		return (UAction)0xfa;
	case 0xf9:
		return (UAction)0xf4;
	case 0xeb:
		return (UAction)0xea;
	default:
		dprintf("## WARNING: Unknown wrestle slave animation: MapWrestlerSlaveToMaster");
		return (UAction)0;
	}
}
