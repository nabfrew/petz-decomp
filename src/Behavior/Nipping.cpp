// States of two pets that nip each other. The name of the file is guessed.
#include "PetzCommon.h"
#include <stdlib.h>
#include "XStruct.h"
#include "Sprites.h"
#include "Affinity.h"
#include "ShlGlobals.h"
#include "GoalManager.h"
#include "States.h"
#include "ScriptVerbs.h"

// The other one is known to be a pet here. How the authors wrote this is not known.
#define Pet(P) ((PetSprite *)(AlpoSprite *)(P))

StateNipper::StateNipper() : State(0x4c, 'DEF ')
{
}

StateNipper::StateNipper(const StateNipper &other) : State(other)
{
}

void StateNipper::Execute(CharacterSprite &sprite, bool isNew, bool isLeaving)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	if (isNew) {
		pet.m_internals.m_009c = false;
		pet.LookForward();
		pet.EyeTrackSprite1(pet.m_other);
		if (Abs(pet.GetSpriteRotation1(&pet)) > 64) {
			pet.m_other->SetDepth(0, -1);
			pet.SetDepth(pet.m_other, 2);
			pet.m_3b7c = true;
		}
		pet.m_4b7c = true;
		pet.m_action = pet.GetNipperAction();
		RelationshipType relation;
		pet.GetSpriteRelationship(Pet(pet.m_other), relation, false);
		if (relation.m_8 != 0 && !PercentChance(50))
			pet.PushUAction((UAction)0x5d);
		else
			pet.PushUAction((UAction)0x61);
		pet.PushUAction(pet.m_action);
		pet.m_4b9a = false;
		pet.m_4b9c = 0;
		pet.m_4b78 = 0;
	}
	if (isLeaving) {
		pet.SetDepth(0, -1);
		int next = pet.GetNextState();
		if (next != 0x4d && next != 0x4e)
			pet.CleanUpAfterNipping(false);
		return;
	}
	int state = Pet(pet.m_other)->GetCurState();
	if (!isNew) {
		int now = Pet(pet.m_other)->GetCurState();
		if (now == 0x4c) {
			pet.ResetStack((ResetType)2, 5);
			pet.SupressNextAutoTransition();
			pet.NewState((PetState)0x4d);
			return;
		}
		if (now != 0x4d) {
			pet.CleanUpAfterNipping(true);
			return;
		}
	}
	int result;
	if (!pet.PopScript(&result)) {
		if (++pet.m_4b9c == 2 ? pet.m_action == 0xfe || pet.m_action == 0x100 : pet.m_4b9c == 3 && (pet.m_action == 0x102 || pet.m_action == 0x104 || pet.m_action == 0x106 || pet.m_action == 0x47))
			pet.m_4b9a = true;
		if (result & 1) {
			if (PercentChance(5) && pet.m_4b78 >= 2 && pet.m_4b78 <= 4 || PercentChance(10) && pet.m_4b78 > 4) {
				pet.CleanUpAfterNipping(true);
				return;
			}
			pet.m_action = pet.GetNipperAction();
			if (PercentChance(25) && !pet.AmIAnAdultToYou(pet.m_other) && !pet.AmIAChildToYou(pet.m_other) && pet.m_4b78 > 1 && state != 0x4e) {
				pet.m_4b99 = true;
				pet.NewState((PetState)0x4e);
				return;
			}
			pet.PushUAction(pet.m_action);
			if (!pet.PopScript(&result)) {
				pet.m_4b9c = 0;
				pet.m_4b78++;
			}
		}
	}
}

StateNippee::StateNippee() : State(0x4d, 'DEF ')
{
}

StateNippee::StateNippee(const StateNippee &other) : State(other)
{
}

void StateNippee::Execute(CharacterSprite &sprite, bool isNew, bool isLeaving)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	if (isNew) {
		pet.m_internals.m_009c = false;
		pet.LookForward();
		pet.EyeTrackSprite1(pet.m_other);
		if (Abs(pet.GetSpriteRotation1(&pet)) > 64) {
			pet.m_other->SetDepth(0, -1);
			pet.SetDepth(pet.m_other, 2);
			pet.m_3b7c = true;
		}
		PetSprite *other = Pet(pet.m_other);
		pet.m_4b7c = true;
		pet.m_action = pet.MapNipperMasterToSlave(other);
		if (pet.m_action) {
			pet.PushUAction(pet.m_action);
			RelationshipType relation;
			pet.GetSpriteRelationship(Pet(pet.m_other), relation, false);
			if (relation.m_8 != 0 && !PercentChance(50))
				pet.PushUAction((UAction)0x5d);
			else
				pet.PushUAction((UAction)0x61);
		}
		pet.m_4b78 = 0;
	}
	if (isLeaving) {
		pet.SetDepth(0, -1);
		int next = pet.GetNextState();
		if (next != 0x4c && next != 0x4e)
			pet.CleanUpAfterNipping(false);
		return;
	}
	int state = Pet(pet.m_other)->GetCurState();
	if (pet.m_action == 1 && Pet(pet.m_other)->m_4b9a) {
		pet.ResetStack((ResetType)2, 5);
		pet.SupressNextAutoTransition();
		if (state == 0x4e) {
			pet.m_4b99 = false;
			pet.NewState((PetState)0x4e);
			return;
		}
		pet.m_action = pet.MapNipperMasterToSlave(Pet(pet.m_other));
		pet.PushUAction(pet.m_action);
		RelationshipType relation;
		pet.GetSpriteRelationship(Pet(pet.m_other), relation, false);
		if (relation.m_8 != 0 && !PercentChance(50))
			pet.PushUAction((UAction)0x5d);
		else
			pet.PushUAction((UAction)0x61);
		Pet(pet.m_other)->m_4b9a = false;
	}
	if (state != 0x4c && state != 0x4e) {
		pet.CleanUpAfterNipping(true);
		return;
	}
	int result;
	if (!pet.PopScript(&result) && result & 1) {
		if (PercentChance(5) && pet.m_4b78 >= 2 && pet.m_4b78 <= 4 || PercentChance(10) && pet.m_4b78 > 4) {
			pet.CleanUpAfterNipping(true);
			return;
		}
		pet.m_action = pet.MapNipperMasterToSlave(Pet(pet.m_other));
		if (PercentChance(25) && !pet.AmIAnAdultToYou(pet.m_other) && !pet.AmIAChildToYou(pet.m_other) && pet.m_action && state != 0x4e) {
			Pet(pet.m_other)->DetachSprites(-1, 666);
			pet.NewState((PetState)0x4c);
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

StateNipToWrestle::StateNipToWrestle() : State(0x4e, 'DEF ')
{
}

StateNipToWrestle::StateNipToWrestle(const StateNipToWrestle &other) : State(other)
{
}

void StateNipToWrestle::Execute(CharacterSprite &sprite, bool isNew, bool isLeaving)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	int state = 0;
	if (pet.IsThisAPet(Pet(pet.m_other)))
		state = Pet(pet.m_other)->GetCurState();
	if (isNew) {
		pet.m_activities.m_isWrestling = true;
		pet.m_activities.m_004c = false;
		pet.m_activities.m_48 = 0;
		if (pet.m_4b99) {
			pet.m_4b9a = false;
			pet.m_3ca0 = pet.GetSpriteLocation1(pet.m_other);
			XTPoint<int> p = Pet(pet.m_other)->GetBallPoint(Pet(pet.m_other)->MapFromUBall((UBall)0x10));
			pet.PushScriptElements(VERB_ALIGN_BALL_TO_PT_SETUP, pet.MapFromUBall((UBall)0x14), p.x, p.y, VERB_END);
			pet.PushUAction((UAction)0x108);
		} else
			pet.PushUAction((UAction)0x109);
	}
	if (isLeaving) {
		pet.m_fudgers[0].Reset();
		int next = pet.GetNextState();
		if (next != 0x49 && next != 0x4a)
			pet.CleanUpAfterWrestling(false);
		return;
	}
	int result;
	if (!pet.PopScript(&result)) {
		if (pet.m_4b99) {
			if (!pet.m_4b9a && pet.ArePointsTooFarApart(XTPoint<int>(pet.GetSpriteLocation1(pet.m_other)), pet.m_3ca0, 30)) {
				pet.CleanUpAfterWrestling(true);
				return;
			}
			if (pet.IsCued((CueType)2)) {
				pet.m_4b9a = true;
				Pet(pet.m_other)->m_fudgers[0].SetFudgerNow(NormalizeAngleFunc(pet.GetSpriteRotation1(&pet) - 128));
				pet.AttachSprite(Pet(pet.m_other), pet.MapFromUBall((UBall)0x14), (E3DToyAttach)0, Pet(pet.m_other)->MapFromUBall((UBall)0x10), 0, true, (EStackMode)0);
			}
		} else if (state == 0x49) {
			pet.ResetStack((ResetType)2, 5);
			pet.SupressNextAutoTransition();
			pet.NewState((PetState)0x4a);
			return;
		}
		if (result & 1) {
			pet.m_4b7c = true;
			pet.NewState((PetState)(pet.m_4b99 ? 0x49 : 0x4a));
		}
	}
}

void PetSprite::CleanUpAfterNipping(bool reset)
{
	if (m_activities.m_004c) {
		m_activities.m_004c = false;
		if (m_3300 && m_3300->GetIsPetz())
			DetachSprites(-1, 666);
		if (reset) {
			ResetStack((ResetType)0, 5);
			m_goalManager->SetPlanStepStatus((PlanStatus)3);
		}
	}
}

UAction PetSprite::GetNipperAction()
{
	int angle = NormalizeAngleFunc(-128 - GetSpriteRotation1(m_other) + GetSpriteRotation1(this));
	int n = (rand() >> 2) % 101;
	if (Abs(angle) <= 30 && m_action != 0x106 && m_action != 0x102 && m_action != 0x104) {
		if (n < 10)
			return (UAction)0x106;
		if (n < 20)
			return (UAction)0x102;
		if (n < 30)
			return (UAction)0x104;
		return n < 65 ? (UAction)0xfe : (UAction)0x100;
	}
	XTPoint<int> nose = Pet(m_other)->GetNosePointIfFacingForward();
	m_3ccc = ProjectPointGivenRotation(nose, GetSpriteRotation1(m_other), MakePoint(0, 25), false);
	int turn = NormalizeAngleFunc(GetSpriteRotation1(m_other) + rand2(120, 136));
	PushScriptElements(VERB_SET_FUDGER_RATE, 0, 2000, VERB_SET_FUDGER_TARGET, 0, turn, VERB_ALIGN_BALL_TO_PT_SETUP, MapFromUBall((UBall)10), m_3ccc.x, m_3ccc.y, VERB_END);
	return (UAction)0x47;
}

UAction PetSprite::MapNipperMasterToSlave(PetSprite *master)
{
	if (!master->m_4b9a)
		return (UAction)1;
	switch (master->m_action) {
	case 0xfe:
		return (UAction)0xff;
	case 0x100:
		return (UAction)0x101;
	case 0x102:
		return (UAction)0x103;
	case 0x104:
		return (UAction)0x105;
	case 0x106:
		return (UAction)0x107;
	case 0x47:
		return (UAction)PickFrom2(1, 0xff);
	case 0x108:
		return (UAction)0x109;
	default:
		dprintf("## WARNING: Unknown nip master animation: MapWrestlerMasterToSlave");
		return (UAction)0;
	}
}
