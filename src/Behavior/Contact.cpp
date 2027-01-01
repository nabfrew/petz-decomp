// States of a pet that sits on, sniffs or throws another one, and of the other. The name of the file is guessed.
#include "PetzCommon.h"
#include <math.h>
#include <stdlib.h>
#include "XStruct.h"
#include "Sprites.h"
#include "Affinity.h"
#include "ShlGlobals.h"
#include "GoalManager.h"
#include "States.h"

// The other one is known to be a pet here. How the authors wrote this is not known.
#define Pet(P) ((PetSprite *)(AlpoSprite *)(P))

// Until ActivitiesType in PetSprite.h has them: where the other one was. Names guessed.
#define m_mountPlace(P) (*(XTPoint<int> *)((P).m_activities.m_0061 + 3))
#define m_sniffPlace(P) (*(XTPoint<int> *)((P).m_activities.m_004d + 3))
// The same for CharacterSprite: how the pet is turned at the start
#define m_contactAngle(P) (*(int *)((P).m_3c99 + 3))

// guessed name
static inline int Distance(const XTPoint<int> &a, const XTPoint<int> &b)
{
	int x = a.x - b.x;
	int y = a.y - b.y;
	return _fround(sqrt((double)(y * y + x * x)));
}

StateMounter::StateMounter() : State(69, 'DEF ')
{
}

StateMounter::StateMounter(const StateMounter &other) : State(other)
{
}

void StateMounter::Execute(CharacterSprite &sprite, bool isNew, bool isLeaving)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	if (isNew) {
		pet.m_4b78 = 0;
		pet.m_4b7c = false;
		pet.PushUAction((UAction)0x174);
	}
	if (isLeaving) {
		pet.m_activities.m_0060 = false;
		pet.DetachSprites(-1, 666);
		pet.StopAnySocialDiversion();
		return;
	}
	int result;
	if (pet.PopScript(&result))
		return;
	if (pet.m_4b78 == 1)
		pet.AttachSprite(pet.m_other, pet.MapFromUBall((UBall)20), (E3DToyAttach)0, Pet(pet.m_other)->AmICatlike() ? 3 : 49, 0, true, (EStackMode)0);
	if (pet.m_4b78 == 2)
		m_mountPlace(pet) = pet.GetSpriteLocation1(pet.m_other);
	const XTPoint<int> &there = pet.GetSpriteLocation1(pet.m_other);
	if (pet.m_4b78 >= 2 && pet.ArePointsTooFarApart(there, m_mountPlace(pet), 15)) {
		pet.ResetStack((ResetType)1, 5);
		pet.m_goalManager->SetPlanStepStatus((PlanStatus)4);
		return;
	}
	pet.m_4b78++;
	if (pet.IsCued((CueType)0))
		pet.m_4b7c = true;
	if (result & 1) {
		pet.DetachSprites(-1, 666);
		pet.m_goalManager->SetPlanStepStatus((PlanStatus)3);
	}
}

StateSniffer::StateSniffer() : State(70, 'DEF ')
{
}

StateSniffer::StateSniffer(const StateSniffer &other) : State(other)
{
}

void StateSniffer::Execute(CharacterSprite &sprite, bool isNew, bool isLeaving)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	if (isNew) {
		m_sniffPlace(pet) = pet.GetSpriteLocation1(pet.m_other);
		pet.PushLayeredUAction((UAction)0x20a, 2, 2);
		pet.PushUAction((UAction)1);
	}
	if (isLeaving) {
		pet.StopAnySocialDiversion();
		return;
	}
	int result;
	if (pet.PopScript(&result))
		return;
	const XTPoint<int> &there = pet.m_other->GetBallPoint(pet.m_other->MapFromUBall((UBall)18));
	pet.m_4ad4->SetDrawPoint(there);
	pet.SetHeadTracking(true, pet.m_4ad4, (HeadTrackMode)1, 2500, false);
	pet.m_303c = 4;
	const XTPoint<int> &here = pet.GetSpriteLocation1(pet.m_other);
	if (pet.ArePointsTooFarApart(here, m_sniffPlace(pet), 15)) {
		pet.ResetStack((ResetType)1, 5);
		pet.m_goalManager->SetPlanStepStatus((PlanStatus)4);
		return;
	}
	if (result & 1)
		pet.m_goalManager->SetPlanStepStatus((PlanStatus)3);
}

StateContactee::StateContactee() : State(71, 'DEF ')
{
}

StateContactee::StateContactee(const StateContactee &other) : State(other)
{
}

void StateContactee::Execute(CharacterSprite &sprite, bool isNew, bool isLeaving)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	if (isNew) {
		pet.m_internals.m_009c = false;
		pet.m_4b7c = false;
		pet.m_4b78 = 0;
		const int &angle = pet.m_nextBallState.m_rotation.m_angle;
		m_contactAngle(pet) = angle;
		pet.SetHeadTracking(true, pet.m_other, (HeadTrackMode)1, 2500, false);
		pet.PushUAction(pet.m_action);
	}
	if (isLeaving) {
		pet.StopAnySocialDiversion();
		return;
	}
	XTRect<int, long> rect = pet.GetSpriteDrawRect1(&pet);
	if (!rect.DoesIsect(g_ShlGlobals->m_screen) || m_contactAngle(pet) != pet.m_nextBallState.m_rotation.m_angle) {
		pet.m_goalManager->SetPlanStepStatus((PlanStatus)4);
		return;
	}
	int state = Pet(pet.m_other)->m_state;
	if (pet.m_3c98) {
		int plan = Pet(pet.m_other)->m_goalManager->GetActiveGoalToken()->m_plan.m_index;
		if (!pet.m_4b7c && plan == pet.m_3c94)
			pet.m_4b7c = true;
		if (pet.m_4b7c && plan != pet.m_3c94 || state == 0x47) {
			pet.m_goalManager->SetPlanStepStatus((PlanStatus)4);
			return;
		}
		if (pet.m_4b7c && plan != 0x38) {
			pet.m_goalManager->SetPlanStepStatus((PlanStatus)3);
			return;
		}
	} else {
		if (!pet.m_4b7c && state == pet.m_3c94)
			pet.m_4b7c = true;
		if (pet.m_4b7c && state != pet.m_3c94 || state == 0x47) {
			pet.m_goalManager->SetPlanStepStatus((PlanStatus)4);
			return;
		}
	}
	int result;
	if (pet.PopScript(&result))
		return;
	if (!pet.m_3c98 && pet.m_3c94 == 0x46) {
		XTPoint<int> there = pet.m_other->GetBallPoint(pet.m_other->MapFromUBall((UBall)18));
		const XTPoint<int> &here = pet.GetBallPoint(pet.MapFromUBall((UBall)10));
		if (Distance(here, there) < 30) {
			pet.m_4ad4->SetDrawPoint(there);
			pet.SetHeadTracking(true, pet.m_4ad4, (HeadTrackMode)1, 2500, false);
			pet.m_303c = 4;
			if (pet.GetLayeredFramesRemaining(2) == 0)
				pet.PushLayeredUAction((UAction)0x20a, 2, 2);
		} else {
			pet.SetHeadTracking(true, pet.m_other, (HeadTrackMode)1, 2500, false);
			pet.m_303c = 4;
		}
	}
	if (!pet.m_3c98 && pet.m_3c94 == 0x4c)
		pet.m_303c = 4;
	if (result & 1) {
		if (++pet.m_4b78 > 10) {
			pet.m_goalManager->SetPlanStepStatus((PlanStatus)4);
			return;
		}
		pet.PushUAction(pet.m_action);
		pet.PopScript(&result);
	}
}

StateTosser::StateTosser() : State(79, 'DEF ')
{
}

StateTosser::StateTosser(const StateTosser &other) : State(other)
{
}

void StateTosser::Execute(CharacterSprite &sprite, bool isNew, bool isLeaving)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	if (isNew) {
		if (pet.GetNeutral() != pet.MapFromUNeutral((UNeutral)26)) {
			pet.m_4b7c = false;
			pet.PushTransitionToNeutralPos(pet.MapFromUNeutral((UNeutral)1));
		} else {
			pet.m_4b7c = true;
			pet.PushUAction((UAction)0x206);
		}
	}
	if (isLeaving)
		return;
	int result;
	if (pet.PopScript(&result))
		return;
	if (result & 1) {
		if (pet.m_4b7c) {
			pet.DetachSprites(-1, 666);
			pet.NewState((PetState)80);
			return;
		}
		pet.m_4b7c = true;
		pet.DetachSprites(-1, 666);
		pet.AttachSprite(pet.m_other, pet.MapFromUBall((UBall)20), (E3DToyAttach)0, -1, 0, true, (EStackMode)0);
		pet.PushUAction((UAction)0x204);
		pet.PushUAction((UAction)0x206);
		pet.PopScript(&result);
	}
}

StateTossee::StateTossee() : State(80, 'DEF ')
{
}

StateTossee::StateTossee(const StateTossee &other) : State(other)
{
}

void StateTossee::Execute(CharacterSprite &sprite, bool isNew, bool isLeaving)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	if (isNew) {
		pet.m_4b7c = false;
		pet.SetHeadTracking(true, pet.m_other, (HeadTrackMode)1, 2500, false);
		pet.PushUAction((UAction)0x1b);
	}
	if (isLeaving)
		return;
	int result;
	if (pet.PopScript(&result))
		return;
	int state = Pet(pet.m_second)->GetCurState();
	if (pet.m_4b7c && state == 0x4f && Pet(pet.m_second)->m_4b7c) {
		pet.LookForward();
		if (pet.m_second->GetStackRemaining() == 4) {
			pet.NewState((PetState)81);
			return;
		}
	}
	if (result & 1) {
		pet.m_4b7c = true;
		pet.PushUAction((UAction)0x1b);
		pet.PopScript(&result);
	}
}

StateTosseeCatch::StateTosseeCatch() : State(81, 'DEF ')
{
}

StateTosseeCatch::StateTosseeCatch(const StateTosseeCatch &other) : State(other)
{
}

void StateTosseeCatch::Execute(CharacterSprite &sprite, bool isNew, bool isLeaving)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	if (isNew) {
		pet.m_4b78 = 0;
		pet.ResetStack((ResetType)2, 5);
		pet.SupressNextAutoTransition();
		pet.PushUAction((UAction)0x207);
		pet.PushUAction((UAction)0x205);
	}
	if (isLeaving)
		return;
	if (++pet.m_4b78 == 2) {
		pet.LookForward();
		Pet(pet.m_second)->DetachSprites(-1, 666);
		pet.AttachSprite(pet.m_other, pet.MapFromUBall((UBall)20), (E3DToyAttach)0, -1, 0, true, (EStackMode)0);
		pet.m_other->SetUsed(&pet);
	}
	int result;
	if (pet.PopScript(&result))
		return;
	if (result & 1) {
		if (PercentChance(15)) {
			pet.m_goalManager->SetPlanStepStatus((PlanStatus)3);
			return;
		}
		pet.NewState((PetState)79);
	}
}
