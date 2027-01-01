// States of two cats that fight, and what they need. The name of the file is guessed.
#include "PetzCommon.h"
#include <stdlib.h>
#include "XStruct.h"
#include "Sprites.h"
#include "Affinity.h"
#include "ShlGlobals.h"
#include "GoalManager.h"
#include "States.h"
#include "Area.h"
#include "Oberon.h"
#include "Sprite_Case.h"
#include "DxSound.h"

// The other one is known to be a pet here. How the authors wrote this is not known.
#define Pet(P) ((PetSprite *)(AlpoSprite *)(P))

// Until ActivitiesType in PetSprite.h has it: by how much the other one is turned at each step. Name guessed.
#define m_fightTurn(P) (*(int *)((P).m_activities.m_0059 + 3))

// guessed, like AlpoSprite::GetHostSprite: the area that this one lies in, if it is one
static inline Area *GetArea(AlpoSprite *sprite) { return sprite->m_host ? dynamic_cast<Area *>((Host *)sprite->m_host) : 0; }

StateCatFighter::StateCatFighter() : State(82, 'DEF ')
{
}

StateCatFighter::StateCatFighter(const StateCatFighter &other) : State(other)
{
}

void StateCatFighter::Execute(CharacterSprite &sprite, bool isNew, bool isLeaving)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	if (isNew) {
		pet.m_internals.m_009c = false;
		pet.m_4b98 = false;
		pet.LookForward();
		if (!pet.m_4b7c) {
			pet.ResetStack((ResetType)2, 5);
			pet.SupressNextAutoTransition();
			pet.AttachSprite(pet.m_other, pet.MapFromUBall((UBall)20), (E3DToyAttach)0, pet.m_other->MapFromUBall((UBall)16), 0, true, (EStackMode)0);
			pet.ResetLayeredAction(0);
			pet.MapAndPlayPetSound((PetSoundType)PickFrom2(32, 24));
		}
		pet.m_4b7c = true;
		pet.m_action = pet.GetCatFighterAction();
		pet.m_4ba0 = 0;
		pet.m_4b78 = 0;
		m_fightTurn(pet) = 0;
		pet.m_4b9c = rand2(-1, 1);
		pet.PushUAction((UAction)0x61);
		pet.PushUAction(pet.m_action);
	}
	if (isLeaving) {
		int next = pet.GetNextState();
		if (next != 0x53 && next != 0x54)
			pet.CleanUpAfterCatFighting(false);
		return;
	}
	if (!isNew) {
		int state = Pet(pet.m_other)->GetCurState();
		if (state == 0x52) {
			pet.ResetStack((ResetType)2, 5);
			pet.SupressNextAutoTransition();
			pet.NewState((PetState)0x53);
			return;
		}
		if (state != 0x53) {
			pet.NewState((PetState)0x54);
			return;
		}
	}
	int result;
	if (pet.PopScript(&result))
		return;
	m_fightTurn(pet) = 5;
	if (PercentChance(10)) {
		pet.ResetLayeredAction(0);
		pet.MapAndPlayPetSound((PetSoundType)PickFrom3(55, 56, 24));
	}
	if (result & 1) {
		XTRect<int, long> rect = pet.GetSpriteDrawRect1(&pet);
		if (rect.left < g_ShlGlobals->m_screen.left || rect.right > g_ShlGlobals->m_screen.right || rect.top < g_ShlGlobals->m_screen.top || rect.bottom > g_ShlGlobals->m_screen.bottom)
			pet.m_4ba0++;
		if ((PercentChance(50) || pet.m_4ba0 > 2) && pet.m_4b78 > 3) {
			pet.NewState((PetState)0x54);
			return;
		}
		XTPoint<int> here = pet.GetSpriteLocation1(&pet);
		here.y = pet.GetSpriteDrawRect1(&pet).bottom;
		XTPoint<int> there = pet.GetSpriteLocation1(pet.m_other);
		there.y = pet.GetSpriteDrawRect1(pet.m_other).bottom;
		if (pet.IsPointAboveHorizon1(here) && pet.IsPointAboveHorizon1(there)) {
			pet.NewState((PetState)0x54);
			return;
		}
		pet.m_action = pet.GetCatFighterAction();
		if (pet.m_4b9c)
			pet.m_4b9c = PickFrom2(-1, 1);
		pet.PushUAction(pet.m_action);
		if (!pet.PopScript(&result))
			pet.m_4b78++;
	}
}

StateCatFightee::StateCatFightee() : State(83, 'DEF ')
{
}

StateCatFightee::StateCatFightee(const StateCatFightee &other) : State(other)
{
}

void StateCatFightee::Execute(CharacterSprite &sprite, bool isNew, bool isLeaving)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	if (isNew) {
		pet.m_internals.m_009c = false;
		pet.m_4b78 = 0;
		pet.LookForward();
		PetSprite *other = Pet(pet.m_other);
		if (!pet.m_4b7c) {
			pet.ResetStack((ResetType)2, 5);
			pet.SupressNextAutoTransition();
			int angle = other->m_nextBallState.m_rotation.m_angle + 64;
			pet.m_fudgers[0].SetFudgerNow(NormalizeAngleFunc(angle));
			pet.ResetLayeredAction(0);
			pet.MapAndPlayPetSound((PetSoundType)PickFrom2(32, 24));
		}
		pet.m_4b7c = true;
		pet.m_action = pet.MapCatFighterMasterToSlave(other);
		if (pet.m_action) {
			pet.PushUAction(pet.m_action);
			pet.PushUAction((UAction)0x61);
		}
	}
	if (isLeaving) {
		int next = pet.GetNextState();
		if (next != 0x52 && next != 0x54)
			pet.CleanUpAfterCatFighting(false);
		return;
	}
	if (pet.GetControlSprite() && PercentChance(25))
		pet.DetachSprites(300, 666);
	if (Pet(pet.m_other)->GetCurState() != 0x52) {
		pet.NewState((PetState)0x54);
		return;
	}
	int turn = m_fightTurn(*Pet(pet.m_other));
	if (turn)
		pet.m_fudgers[0].SetFudgerNow(NormalizeAngleFunc(pet.m_nextBallState.m_rotation.m_angle + turn));
	int result;
	if (pet.PopScript(&result))
		return;
	if (PercentChance(10)) {
		pet.ResetLayeredAction(0);
		pet.MapAndPlayPetSound((PetSoundType)PickFrom3(55, 56, 24));
	}
	if (result & 1) {
		if (!pet.GetControlSprite()) {
			bool isFound = false;
			XTRect<int, long> rect;
			rect.Union(pet.GetDrawRect(), pet.GetSpriteDrawRect1(pet.m_other));
			pfvector<XTSmartPtr<AlpoSprite *>, const char *> toys(0);
			int n = pet.GetAllToys(true, 0, toys, true, false);
			for (int i = 0; i < n && !isFound; i++) {
				if (toys[i] && rect.Contains(pet.GetSpriteLocation1(toys[i]))) {
					if (pet.IsShelfHere0() && toys[i]->GetHostSprite() == g_Case && !pet.IsShelfMinimized0()) {
						g_Oberon.MoveAlpoToHere(*toys[i], -1);
						XTPoint<int> push;
						push.x = rand2(-20, 20);
						push.y = rand2(-20, 20);
						g_Case->SetVelocity(push);
						g_Case->PlaySoundIndex(Rand(7) + 5, false, 100, 0, 0);
					}
					if (GetArea(toys[i])) {
						pet.AttachSprite(toys[i], pet.MapFromUBall((UBall)3), (E3DToyAttach)0, -1, 0, true, (EStackMode)0);
						isFound = true;
						toys[i]->SetUsed(&pet);
					}
				}
			}
		}
		pet.m_action = pet.MapCatFighterMasterToSlave(Pet(pet.m_other));
		if (PercentChance(25) && pet.m_action) {
			pet.ResetStack((ResetType)2, 5);
			pet.SupressNextAutoTransition();
			Pet(pet.m_other)->DetachSprites(-1, 666);
			pet.AttachSprite(pet.m_other, pet.MapFromUBall((UBall)20), (E3DToyAttach)0, pet.m_other->MapFromUBall((UBall)16), 0, true, (EStackMode)0);
			pet.NewState((PetState)0x52);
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

StateCatFightEnd::StateCatFightEnd() : State(84, 'DEF ')
{
}

StateCatFightEnd::StateCatFightEnd(const StateCatFightEnd &other) : State(other)
{
}

void StateCatFightEnd::Execute(CharacterSprite &sprite, bool isNew, bool isLeaving)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	if (isNew) {
		pet.DetachSprites(-1, 666);
		pet.ResetStack((ResetType)2, 5);
		pet.SupressNextAutoTransition();
		pet.PushUAction((UAction)0x111);
		pet.ResetLayeredAction(0);
		pet.MapAndPlayPetSound((PetSoundType)PickFrom2(32, 24));
	}
	if (isLeaving) {
		pet.CleanUpAfterCatFighting(true);
		return;
	}
	int result;
	if (pet.PopScript(&result))
		return;
	if (result & 1)
		pet.CleanUpAfterCatFighting(true);
}

void PetSprite::CleanUpAfterCatFighting(bool isOver)
{
	if (m_activities.m_0058) {
		m_activities.m_0058 = false;
		if (IsThisAPet(GetControlSprite()))
			DetachSprites(-1, 666);
		if (isOver) {
			ResetStack((ResetType)0, 5);
			m_goalManager->SetPlanStepStatus((PlanStatus)3);
		}
	}
}

UAction PetSprite::GetCatFighterAction()
{
	m_4b98 = true;
	int n = Rand(101);
	if (n < 30)
		return (UAction)0x10b;
	return n < 60 ? (UAction)0x10c : (UAction)0x10d;
}

UAction PetSprite::MapCatFighterMasterToSlave(PetSprite *master)
{
	if (!master->m_4b98)
		return (UAction)0;
	master->m_4b98 = false;
	switch (master->m_action) {
	case 0x10b:
		return (UAction)0x10e;
	case 0x10c:
		return (UAction)0x10f;
	case 0x10d:
		return (UAction)0x110;
	}
	return (UAction)0;
}
