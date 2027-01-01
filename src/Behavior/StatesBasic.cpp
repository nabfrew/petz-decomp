// What a pet does when a script leads it, at the small doors, in the hand and after it, and when it looks about.
// The name of the file is guessed.
#include "PetzCommon.h"
#include <math.h>
#include <stdlib.h>
#include "XStruct.h"
#include "Sprites.h"
#include "Affinity.h"
#include "ShlGlobals.h"
#include "GoalManager.h"
#include "States.h"
#include "Oberon.h"
#include "Area.h"
#include "PetzMatch.h"
#include "DoorMatch.h"
#include "Sprite_Door.h"
#include "Sprite_Case.h"
#include "CursorSprite.h"
#include "BannerSprite.h"
#include "DlgGlobals.h"
#include "DxSound.h"
#include "ScriptVerbs.h"
#include "Sprite_Hole.h"
#include "Sprite_Dirt.h"
#include "VeterinaryInfo.h"
#include "WarnErr.h"
#include "EmotionToken.h"
#include "Ledge.h"
#include "EmotionManager.h"
#include "XCursor.h"
#include "CMouseTrap.h"

// The other one is known to be a pet here. How the authors wrote this is not known.
#define Pet(P) ((PetSprite *)(AlpoSprite *)(P))

// guessed: the number of calls put in place asks for one more there
static inline bool IsTalking(ScriptDialogState state) { return state == 1 || state == 2; }


inline Sprite_Door *GetDoor()
{
	pfvector<Sprite_Door *, const char *> doors(0);
	if (GetAlpoList(doors, DoorMatch((EMatch)0), 2) > 0)
		return doors[Random() % doors.GetSize()];
	return 0;
}

// guessed: asked for before the ball that it is compared with
static inline int GetTargetBall(const PetSprite &pet) { return pet.m_3310; }
// guessed names, as in Plans.cpp
static inline int Distance(const XTPoint<int> &a, const XTPoint<int> &b)
{
	int x = a.x - b.x;
	int y = a.y - b.y;
	double d = sqrt((double)(y * y + x * x));
	return _fround(d);
}

AlpoSprite *GetAlpoBySessionID(short id);

// guessed: whom a young pet belongs to, asked for before the list of the pets
static inline short GetMotherID(const PetSprite &pet) { return pet.m_internals.m_0afe; }

// fitted, StateWaitBehindPetDoor does not match yet: GetCenter() is called there, so it may stand in one more
// function that is put in place
static inline void SetPlace(PetSprite &pet, const Sprite_Door &door) { pet.m_4b80 = door.GetHole().GetCenter(); }

// guessed: how far the cursor moved last; x stands first here, unlike in Distance()
static inline int Speed()
{
	int x = g_ShlGlobals->m_mouse[0].x - g_ShlGlobals->m_mouse[1].x;
	int y = g_ShlGlobals->m_mouse[0].y - g_ShlGlobals->m_mouse[1].y;
	return _fround(sqrt((double)(x * x + y * y)));
}
static const float cScruffCursorGain = 0.8f;

static inline bool IsDoing(const PetSprite &pet, int action) { return pet.m_action == action; }

StateMetascript::StateMetascript() : State(1, 'DEF ')
{
}

StateMetascript::StateMetascript(const StateMetascript &other) : State(other)
{
}

void StateMetascript::Execute(CharacterSprite &sprite, bool isNew, bool isLeaving)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	if (isNew) {
		pet.m_4b7c = false;
		pet.m_internals.m_009c = pet.m_4b98;
		pet.m_4b99 = false;
		if (pet.m_action)
			pet.PushUAction(pet.m_action);
	}
	if (isLeaving) {
		if (pet.m_activities.m_180) {
			pet.m_activities.m_180->SetShouldIBeDeleted(true);
			pet.m_activities.m_180 = 0;
		}
		pet.StopAnySocialDiversion();
		pet.m_fudgers[0].SetDriftTarget(0);
		return;
	}
	pet.IfOffscreenThenAnimateOnscreen();
	int result;
	if (pet.PopScript(&result))
		return;
	if (pet.IsCued((CueType)5)) {
		if (pet.m_second == g_CursorSprite)
			pet.LookAtUser();
		else
			pet.SetHeadTracking(true, pet.m_second, (HeadTrackMode)0, 2500, false);
	}
	if (pet.IsCued((CueType)4) && (ScriptSprite *)pet.m_3300 != pet.m_other) {
		if (pet.m_other == g_CursorSprite)
			pet.LookAtUser();
		else
			pet.SetHeadTracking(true, pet.m_other, (HeadTrackMode)0, 2500, false);
	}
	if (pet.IsCued((CueType)6) && pet.m_4b9a) {
		if (pet.m_second->GetIsPetz()) {
			if (Pet(pet.m_second)->GetIsNewborn()) {
				Pet(pet.m_second)->ResetStack((ResetType)2, 5);
				Pet(pet.m_second)->SupressNextAutoTransition();
				Pet(pet.m_second)->PushUAction((UAction)0x20);
			} else {
				if (!pet.AmIAChildToYou(pet.m_second))
					Pet(pet.m_second)->m_goalManager->AddGoal(GoalToken(0x42, 100, XTSmartPtr<AlpoSprite *>(g_EmptySprite), XTSmartPtr<AlpoSprite *>(&pet), -1, -1, -1));
				pet.m_goalManager->SetPlanStepStatus((PlanStatus)3);
				return;
			}
		} else {
			pet.m_other->SetSpeed(rand2(5, 20));
			pet.m_other->SetAngle(NormalizeAngleFunc(pet.GetSpriteRotation1(&pet) < 0 ? pet.GetSpriteRotation1(&pet) + 128 : 128 - pet.GetSpriteRotation1(&pet)));
			pet.m_other->SetUsed(&pet);
		}
	}
	if (pet.IsCued((CueType)8)) {
		pet.m_other->PlayFoleySound((EFoleySound)2, (EFlavor)-1);
		if (pet.m_other->GetAdjValue((EAdj)7) != 12)
			pet.m_other->SetUsed(&pet);
	}
	if (pet.IsCued((CueType)9))
		pet.m_other->PlayFoleySound((EFoleySound)8, (EFlavor)-1);
	if (pet.IsCued((CueType)18) && pet.IsThisAPet(pet.m_second) && Pet(pet.m_second)->m_state == 1) {
		Pet(pet.m_second)->ResetStack((ResetType)2, 5);
		Pet(pet.m_second)->SupressNextAutoTransition();
		Pet(pet.m_second)->PushUAction((UAction)0x1fe);
	}
	if ((pet.IsCued((CueType)10) || pet.IsCued((CueType)11)) && pet.m_second->GetAdjValue((EAdj)2) == 16) {
		if (!pet.m_activities.m_180)
			pet.m_activities.m_180 = g_Oberon.m_0004->MakeDirtHere(pet.GetDrawPoint());
		if (pet.m_activities.m_180 && pet.IsShelfHere0())
			pet.m_activities.m_180->SetDepth(g_Case, 0);
		if (pet.IsCued((CueType)10)) {
			((Sprite_Hole *)(AlpoSprite *)pet.m_second)->Dig(true);
			pet.m_activities.m_180->DoDirtDigsAnimation(pet.GetBallPoint(pet.MapFromUBall((UBall)20)), NormalizeAngleFunc(pet.GetSpriteRotation1(&pet) + rand2(-15, 15)));
		}
		if (pet.IsCued((CueType)11)) {
			((Sprite_Hole *)(AlpoSprite *)pet.m_second)->Dig(false);
			int angle = NormalizeAngleFunc(pet.GetSpriteRotation1(&pet) + rand2(-5, 5));
			pet.m_activities.m_180->DoDirtFillAnimation(pet.GetBallPoint(pet.MapFromUBall((UBall)27)), angle);
		}
	}
	if (pet.IsCued((CueType)13) && !pet.GetIsNewborn())
		pet.m_4b99 = true;
	if (pet.m_action == 0x19b && pet.IsCued((CueType)3)) {
		pfvector<AlpoSprite *, const char *> toys(0);
		AdjMatch match((EMatch)0);
		match.Append((EAdj)7, (ETest)0, 17);
		int n = GetAlpoList(toys, match, 0);
		bool isBone = pet.GetTraitValue2(&pet, (BehaviorTrait)11) == 100 && PercentChance(50);
		ToySprite *toy;
		if (n < 3 && (toy = dynamic_cast<ToySprite *>(isBone ? XDownload::DLLNew((ELoadType)2, "\\Resource\\Toyz\\Fish Bone.toy", 0) : XDownload::DLLNew((ELoadType)2, "\\Resource\\Toyz\\Hair Ball.toy", 0))) != 0) {
			toy->InitToy(true, 0);
			g_Oberon.MoveAlpoToHere(*toy, -1);
			toy->SetDrawPoint(pet.GetBallPoint(pet.MapFromUBall((UBall)3)));
			XTPoint<int> push;
			push.x = push.y = 0;
			ProjectPoint(&push, pet.GetSpriteRotation1(&pet), 10);
			toy->SetVelocity(push);
			pet.m_goalManager->GetActiveGoalToken()->m_plan.m_first = toy;
		} else
			pet.m_goalManager->GetActiveGoalToken()->m_plan.m_first = g_CursorSprite;
		pet.m_internals.m_00d1 = pet.GetTraitValue2(&pet, (BehaviorTrait)11) > 0 && PercentChance(50);
	}
	if (pet.m_4b99) {
		if (pet.IsCued((CueType)14) && PercentChance(50)) {
			pet.m_petzInfo->m_biorhythms[0].Increment(pet.MapTraitToRange((BehaviorTrait)0, 1, 3));
			if (PercentChance(20))
				pet.MapAndPlayPetSound((PetSoundType)19);
		}
		if (pet.IsCued((CueType)15) && PercentChance(10))
			pet.MapAndPlayPetSound((PetSoundType)20);
		if (pet.IsCued((CueType)16))
			pet.MapAndPlayPetSound((PetSoundType)8);
	}
	if (result & 1)
		pet.m_goalManager->SetPlanStepStatus((PlanStatus)3);
}

StateMaltoscript::StateMaltoscript() : State(2, 'DEF ')
{
}

StateMaltoscript::StateMaltoscript(const StateMaltoscript &other) : State(other)
{
}

void StateMaltoscript::Execute(CharacterSprite &sprite, bool isNew, bool isLeaving)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	if (isNew) {
		pet.m_internals.m_009c = pet.m_4b98;
		pet.m_4b7c = false;
		pet.m_recentFlags.m_0001 = false;
		pet.m_4b78 = 0;
		pet.m_3cd8 = XTSmartPtr<CharacterSprite *>((CharacterSprite *)(AlpoSprite *)pet.m_second);
		if (Pet(pet.m_second)->m_action == pet.m_internals.m_0074)
			pet.m_action = pet.m_internals.m_0078;
		else
			pet.m_action = pet.m_internals.m_0074;
		if (pet.m_action)
			pet.PushUAction(pet.m_action);
	}
	if (isLeaving) {
		pet.StopAnySocialDiversion();
		pet.m_3cd8 = 0;
		pet.m_fudgers[0].SetDriftTarget(0);
		return;
	}
	pet.IfOffscreenThenAnimateOnscreen();
	ScriptDialogState other = Pet(pet.m_second)->GetScriptDialogState();
	if (!pet.m_4b7c) {
		ScriptDialogState mine = pet.GetScriptDialogState();
		pet.m_4b7c = mine == 1 && other == 2 || mine == 2 && other == 1;
		if (!pet.m_4b7c && ++pet.m_4b78 > 98) {
			pet.m_goalManager->SetPlanStepStatus((PlanStatus)4);
			return;
		}
	}
	if (pet.m_4b7c && !pet.m_recentFlags.m_0001 && !IsTalking(other)) {
		pet.m_goalManager->SetPlanStepStatus((PlanStatus)4);
		return;
	}
	int result;
	if (pet.PopScript(&result))
		return;
	if (pet.IsCued((CueType)5)) {
		if (pet.m_second == g_CursorSprite)
			pet.LookAtUser();
		else
			pet.SetHeadTracking(true, pet.m_second, (HeadTrackMode)(Abs(pet.GetSpriteRotation1(&pet)) > 96), 2500, false);
	}
	if (pet.IsCued((CueType)0x11)) {
		int by = pet.MapTraitToRange((BehaviorTrait)0xf, 3, 6);
		pet.m_petzInfo->m_biorhythms[1].Increment(by);
		by = pet.MapTraitToRange((BehaviorTrait)0xf, 1, 4);
		pet.m_petzInfo->m_biorhythms[2].Increment(by);
		pet.m_petzInfo->m_0038 = XTimestamp();
	}
	if (result & 1) {
		if (Pet(pet.m_second)->GetCurState() == 2)
			Pet(pet.m_second)->m_recentFlags.m_0001 = true;
		pet.m_goalManager->SetPlanStepStatus((PlanStatus)3);
	}
}

StateFailSafeState::StateFailSafeState() : State(0x55, 'DEF ')
{
}

StateFailSafeState::StateFailSafeState(const StateFailSafeState &other) : State(other)
{
}

void StateFailSafeState::Execute(CharacterSprite &sprite, bool isNew, bool isLeaving)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	if (isNew)
		pet.PushUAction((UAction)0x24);
	if (isLeaving) {
		if (!pet.m_goalManager->IsProcessing())
			pet.m_goalManager->SetGoalProcessing(true);
		return;
	}
	int result;
	if (!pet.PopScript(&result) && (result & 1)) {
		pet.m_goalManager->SetGoalProcessing(true);
		pet.m_goalManager->UpdateGoals();
	}
}

StatePreExitPetDoor::StatePreExitPetDoor() : State(0xe, 'DEF ')
{
}

StatePreExitPetDoor::StatePreExitPetDoor(const StatePreExitPetDoor &other) : State(other)
{
}

void StatePreExitPetDoor::Execute(CharacterSprite &sprite, bool isNew, bool isLeaving)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	int result = 0;
	Sprite_Door *door = GetDoor();
	bool isFirst = false;
	if (!door)
		return;
	if (isNew)
		pet.m_4b78 = 0;
	if (isLeaving)
		return;
	if (++pet.m_4b78 == 2) {
		Sprite_Door *host = GetDoor();
		if (host)
			host->MoveAlpoInside(pet, 0);
	}
	if (!pet.GetIsNewborn() && !pet.GetIsInfant()) {
		if (pet.GetDependentID() != -1) {
			if (!g_Oberon.FindPet(pet.GetDependentID())->m_recentFlags.m_0c) {
				isFirst = true;
				Sprite_Door *host = GetDoor();
				if (host)
					host->MoveAlpoInside(pet, 0);
			} else if (!g_Oberon.FindPet(pet.GetDependentID())->m_recentFlags.m_000b) {
				g_Oberon.FindPet(pet.GetDependentID())->m_recentFlags.m_000b = true;
				pet.m_recentFlags.m_000b = false;
			}
		} else if (!pet.m_recentFlags.m_0c) {
			isFirst = true;
			Sprite_Door *host = GetDoor();
			if (host)
				host->MoveAlpoInside(pet, 0);
		}
		if (!pet.m_recentFlags.m_000b) {
			pet.m_internals.m_isBehindPetDoor = true;
			pfvector<XTSmartPtr<CharacterSprite *>, const char *> others(0);
			if (pet.GetOtherPetSprites(others, (EChrz)-1)) {
				for (int i = 0; i < others.GetSize(); i++) {
					if (pet.GetDependentID() != -1 && g_Oberon.FindPet(pet.GetDependentID()) != others[i]
						&& (Pet((CharacterSprite *)others[i])->m_state == 14 || Pet((CharacterSprite *)others[i])->m_state == 15
							|| Pet((CharacterSprite *)others[i])->m_state == 16 || Pet((CharacterSprite *)others[i])->m_state == 13)) {
						pet.m_recentFlags.m_0c = false;
						return;
					}
				}
			}
			if (!isFirst && pet.GetDependentID() != -1)
				pet.m_recentFlags.m_0c = true;
			pet.m_recentFlags.m_000b = true;
			bool isWaiting;
			bool isLocked = door->m_isLocked;
			if (!g_ShlGlobals->m_30) {
				pfvector<XTSmartPtr<CharacterSprite *>, const char *> others(0);
				isWaiting = pet.GetOtherPetSprites(others, (EChrz)-1);
			} else if (!g_ShlGlobals->m_shellMode)
				isWaiting = isLocked && pet.m_recentFlags.m_0002;
			else
				isWaiting = isLocked && pet.m_recentFlags.m_0002
				|| pet.m_recentFlags.m_0002 && pet.GetPetBiorhythm2(&pet, (PetBiorhythm)7) < pet.m_petzInfo->m_001c && PercentChance(g_ShlGlobals->m_360 < 0x4ec ? 95 : 75)
				|| pet.m_recentFlags.m_0002 && pet.GetPetBiorhythm2(&pet, (PetBiorhythm)7) >= pet.m_petzInfo->m_001c && PercentChance(75);
			pet.m_4b98 = !isWaiting;
			pet.m_3b70 = 50;
			pet.m_nextBallState.m_isClipped = true;
			pet.m_nextBallState.m_clipBase = -32000;
			pet.m_nextBallState.m_clipZ = 0;
			pet.m_nextBallState.m_clipRect = door->GetHole();
			if (pet.GetDependentID() != -1) {
				PetSprite *baby = g_Oberon.FindPet(pet.GetDependentID());
				baby->m_nextBallState.m_isClipped = true;
				baby->m_nextBallState.m_clipBase = -32000;
				baby->m_nextBallState.m_clipZ = 0;
				baby->m_nextBallState.m_clipRect = door->GetHole();
			}
			pet.m_fudgers[0].SetFudgerNow(64);
			XTPoint<int> center = door->GetHole().GetCenter();
			center += MakePoint(50, -20);
			pet.SetDrawPoint(center);
			pet.ResetStack((ResetType)2, 5);
			pet.SupressNextAutoTransition();
			if (pet.m_4b98 && !isFirst) {
				XTRect<int, long> r = door->GetHole();
				if (!g_ShlGlobals->m_shellMode)
					r.left += 40;
				else
					r.left += 10;
				pet.PushScriptElements(VERB_SET_FUDGER_RATE, 0, 2000, VERB_SET_FUDGER_TARGET, 0, 0, VERB_ALIGN_BALL_TO_PT_SETUP, pet.MapFromUBall((UBall)7), r.left, r.bottom - 10, VERB_END);
			} else {
				XTPoint<int> p = door->GetHole().GetCenter();
				p.y += 5;
				pet.PushScriptElements(VERB_SET_FUDGER_RATE, 0, 2000, VERB_SET_FUDGER_TARGET, 0, 0, VERB_ALIGN_BALL_TO_PT_SETUP, pet.MapFromUBall((UBall)10), p.x, p.y, VERB_END);
			}
			pet.m_4b80 = door->GetHole().GetCenter();
			pet.SetHeadTracking(true, &pet, (HeadTrackMode)0, 2500, false);
			pet.LookAtUser();
			if (isFirst)
				pet.PushUAction((UAction)0x89);
			else
				pet.PushUAction((UAction)0x189);
		}
		XTPoint<int> center = door->GetHole().GetCenter();
		if (center != pet.m_4b80) {
			XTPoint<int> here = pet.GetSpriteLocation1(&pet);
			here.x += center.x - pet.m_4b80.x;
			here.y += center.y - pet.m_4b80.y;
			pet.SetDrawPoint(here);
			pet.m_nextBallState.m_clipRect = door->GetHole();
			pet.m_4b80 = door->GetHole().GetCenter();
		}
		if (pet.PopScript(&result))
			return;
		if (pet.m_4b98 && pet.IsCued((CueType)3) && !isFirst)
			door->SetOpen((EDoorOpen)1, true);
		if (result & 1) {
			if (isFirst)
				pet.PushUAction((UAction)0x89);
			else if (pet.m_4b98)
				pet.NewState((PetState)16);
			else
				pet.NewState((PetState)15);
		}
	} else {
		g_Oberon.MoveAlpoToCrib(pet);
		pet.ResetStack((ResetType)2, 5);
		pet.SupressNextAutoTransition();
	}
}

StateWaitBehindPetDoor::StateWaitBehindPetDoor() : State(0xf, 'DEF ')
{
}

StateWaitBehindPetDoor::StateWaitBehindPetDoor(const StateWaitBehindPetDoor &other) : State(other)
{
}

void StateWaitBehindPetDoor::Execute(CharacterSprite &sprite, bool isNew, bool isLeaving)
{
	PetSprite &pet = (PetSprite &)sprite;
	int result = 0;
	Sprite_Door *door = GetDoor();
	if (!door)
		return;
	if (isNew) {
		pet.m_4b7c = false;
		SetPlace(pet, *door);
		if (!g_ShlGlobals->m_30)
			pet.m_4b99 = true;
		else if (!g_ShlGlobals->m_shellMode)
			pet.m_4b99 = false;
		else
			pet.m_4b99 = pet.m_recentFlags.m_0002 && !door->m_isLocked;
		if (g_ShlGlobals->m_2c8 == &pet || pet.GetDependentID() != -1 && g_ShlGlobals->m_2c8 == g_Oberon.FindPet(pet.GetDependentID()))
			g_ShlGlobals->m_2c8 = 0;
		if (!g_ShlGlobals->m_30) {
			XTSmartPtr<CharacterSprite *> other;
			pet.m_second = pet.GetOtherSuitablePet(other, (EChrz)-1) ? (CharacterSprite *)other : 0;
			pet.PushUAction((UAction)0x261);
			if (pet.m_second)
				Pet(pet.m_second)->PushEvent((EventName)0x2e, g_EmptySprite, &pet);
		} else {
			bool isBold = pet.GetPetBiorhythm2(&pet, (PetBiorhythm)7) >= pet.m_petzInfo->m_001c;
			pet.PushUAction((UAction)(isBold ? 0x87 : 0x88));
			XTSmartPtr<CharacterSprite *> other;
			if (pet.GetOtherSuitablePet(other, (EChrz)-1))
				Pet((CharacterSprite *)other)->PushEvent((EventName)0x2e, g_EmptySprite, &pet);
			if (isBold)
				BannerAble::s_BEvent = g_BannerSprite->m_banners[PickFrom2(16, 17)];
		}
		pet.m_4b9a = false;
	}
	if (isLeaving) {
		pet.m_effects.m_volume = 100;
		return;
	}
	pet.m_effects.m_volume = 86;
	if (pet.PopScript(&result))
		return;
	if (pet.IsCued((CueType)5) && pet.m_second)
		pet.SetHeadTracking(true, pet.m_second, (HeadTrackMode)1, 2500, false);
	bool isShut = door->m_open == 0;
	bool isLocked = door->m_isLocked;
	bool isOtherBehind = false;
	XTSmartPtr<CharacterSprite *> other;
	if (pet.GetOtherSuitablePet(other, (EChrz)-1) && Pet((CharacterSprite *)other)->m_internals.m_isBehindPetDoor)
		isOtherBehind = true;
	if (!pet.m_4b7c && !pet.m_4b99 && (!isLocked || !isShut) || !pet.m_4b7c && isOtherBehind) {
		if (isShut)
			door->SetOpen((EDoorOpen)1, true);
		pet.ResetStack((ResetType)1, 5);
		pet.NewState((PetState)16);
		return;
	}
	if (!pet.m_4b7c && pet.m_4b99 && !isShut) {
		pet.ResetStack((ResetType)0, 5);
		pfvector<XTSmartPtr<CharacterSprite *>, const char *> others(0);
		if (PercentChance(pet.MapTraitToRange((BehaviorTrait)3, 100, 0)) || !g_ShlGlobals->m_30 && pet.GetOtherPetSprites(others, (EChrz)-1))
			pet.m_4b9a = true;
		else {
			pet.ResetStack((ResetType)1, 5);
			pet.NewState((PetState)16);
			return;
		}
	}
	if (pet.IsCued((CueType)7) && g_ShlGlobals->m_shellMode) {
		door->PlaySoundIndex(PercentChance(75) ? Rand(4) + 16 : Rand(8), false, 100, 0, 0);
	}
	if (pet.IsCued((CueType)5)) {
		if (pet.m_second == g_CursorSprite)
			pet.LookAtUser();
		else
			pet.SetHeadTracking(true, pet.m_second, (HeadTrackMode)0, 2500, false);
	}
	if (pet.IsCued((CueType)4) && (ScriptSprite *)pet.m_3300 != pet.m_other)
		pet.SetHeadTracking(true, pet.m_other, (HeadTrackMode)0, 2500, false);
	if (pet.m_4b7c && !pet.GetSpriteDrawRect1(&pet).DoesIsect(door->GetHole())) {
		pet.SetDepth(0, -1);
		pet.EnterBackyard();
		return;
	}
	if (result & 1) {
		if (pet.m_4b7c) {
			pet.PushScriptElements(VERB_SET_FUDGER_RATE, 0, 2000, VERB_SET_FUDGER_TARGET, 0, 32, VERB_END);
			pet.PushUAction((UAction)0x8c);
		} else if (!PercentChance(60) && !pet.m_4b9a) {
			if (!g_ShlGlobals->m_30) {
				pet.PushUAction((UAction)0x261);
				if (pet.m_second) {
					Pet(pet.m_second)->PushEvent((EventName)0x2e, g_EmptySprite, &pet);
					pet.SetHeadTracking(true, pet.m_second, (HeadTrackMode)1, 2500, false);
				}
			} else {
				pet.PushUAction((UAction)(pet.GetPetBiorhythm2(&pet, (PetBiorhythm)7) < pet.m_petzInfo->m_001c ? 0x88 : 0x87));
				XTSmartPtr<CharacterSprite *> another;
				if (pet.GetOtherSuitablePet(another, (EChrz)-1))
					Pet((CharacterSprite *)another)->PushEvent((EventName)0x2e, g_EmptySprite, &pet);
			}
		} else {
			pet.m_4b7c = true;
			if (!PercentChance(25) && !pet.m_4b9a && g_ShlGlobals->m_30)
				pet.PushUAction((UAction)0x8a);
			else {
				pet.PushUAction((UAction)0x8b);
				pet.PushScriptElements(VERB_SET_FUDGER_RATE, 0, 2000, VERB_SET_FUDGER_TARGET, 0, 32, VERB_END);
				pet.PushUAction((UAction)0x8c);
			}
		}
		if (pet.PopScript(&result))
			return;
	}
}

StateExitPetDoor::StateExitPetDoor() : State(0x10, 'DEF ')
{
}

StateExitPetDoor::StateExitPetDoor(const StateExitPetDoor &other) : State(other)
{
}

void StateExitPetDoor::Execute(CharacterSprite &sprite, bool isNew, bool isLeaving)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	int result = 0;
	Sprite_Door *door = GetDoor();
	if (!door)
		return;
	if (isNew) {
		g_ShlGlobals->m_2c8 = &pet;
		pet.m_recentFlags.m_03 = true;
		BannerAble::s_BEvent = pet.m_petzInfo->m_5bba4->m_purebred ? pet.m_banners[0] : pet.m_banners[Rand(pet.m_banners.GetSize())];
		if (pet.GetDependentID() != -1) {
			pfvector<PetSprite *, const char *> pets(0);
			short id = pet.GetID();
			GetAlpoList(pets, PetzMatch((EMatch)0), 0);
			for (int i = 0; i < pets.GetSize(); i++) {
				if (pets[i]->m_internals.m_dependentID != -1 && pets[i]->m_loadInfo.m_id != id) {
					WarnErr::WarningMessageWithShutoff((ErrorType)0x3a, 0x15a7, 0x15a8, &g_DlgGlobals->m_warnPerformance, 0, 0, 0, 0);
					break;
				}
			}
		}
		pet.m_4b7c = false;
		pet.m_4b78 = 0;
		if (!g_ShlGlobals->m_shellMode)
			pet.PushUAction((UAction)0x18b);
		else {
			XTRect<int, long> rect = pet.GetDrawRect();
			if (Height(rect) > 130 && g_ShlGlobals->m_30) {
				if (pet.AmICatlike() && pet.GetPetBiorhythm2(&pet, (PetBiorhythm)0) > 50 && PercentChance(50))
					pet.PushUAction((UAction)0x18a);
				else
					pet.PushUAction((UAction)0x18d);
			} else if (pet.GetPetBiorhythm2(&pet, (PetBiorhythm)0) > 50 && PercentChance(50))
				pet.PushUAction((UAction)0x18a);
			else if (pet.GetPetBiorhythm2(&pet, (PetBiorhythm)0) > 20 && PercentChance(75))
				pet.PushUAction((UAction)0x18b);
			else
				pet.PushUAction((UAction)0x18c);
		}
	}
	if (isLeaving) {
		door->SetOpen((EDoorOpen)0, true);
		pet.SetDepth(0, -1);
		pet.m_nextBallState.m_isClipped = false;
		if (pet.GetDependentID() != -1)
			g_Oberon.FindPet(pet.GetDependentID())->m_nextBallState.m_isClipped = false;
		return;
	}
	if (pet.m_4b78++ > 5 && PercentChance(10))
		pet.MakeVocalSound(0);
	if (pet.PopScript(&result))
		return;
	if (pet.IsCued((CueType)0)) {
		pet.m_4b7c = true;
		pet.m_4b80 = door->GetHole().GetCenter();
		pet.m_nextBallState.m_isClipped = true;
		pet.m_nextBallState.m_clipZ = 0;
		pet.m_nextBallState.m_clipBase = -20;
		pet.m_nextBallState.m_clipRect = door->GetHole();
		if (pet.GetDependentID() != -1) {
			PetSprite *baby = g_Oberon.FindPet(pet.GetDependentID());
			baby->m_nextBallState.m_isClipped = true;
			baby->m_nextBallState.m_clipBase = 0;
			baby->m_nextBallState.m_clipZ = -20;
			baby->m_nextBallState.m_clipRect = door->GetHole();
		}
		pet.m_internals.m_isBehindPetDoor = false;
		g_Oberon.MoveAlpoToHere(pet, -1);
		if (g_DlgGlobals->m_24)
			PostMessage(g_DlgGlobals->m_24, 0x85d, 0x84a50000, 0);
		if (pet.GetDependentID() != -1) {
			PetSprite *baby = g_Oberon.FindPet(pet.GetDependentID());
			baby->m_internals.m_isBehindPetDoor = false;
			int ball = pet.MapFromUBall((UBall)3);
			pet.SetControlSprite(baby, (EShiftMode)0, (EStackMode)0, ball, baby->AmICatlike() ? 0x24 : 0x36);
			g_Oberon.MoveAlpoToHost(*baby, pet, 0);
		}
		pfvector<AlpoSprite *, const char *> pets(0);
		GetAlpoList(pets, PetzMatch((EMatch)0), 0);
		if (pet.GetPetBiorhythm2(&pet, (PetBiorhythm)7) < pet.m_petzInfo->m_001c)
			pet.PushEvent((EventName)0, g_EmptySprite, &pet);
		for (int i = 0; i < pets.GetSize(); i++) {
			if (pets[i] != &pet)
				pet.PushEvent((EventName)0, g_EmptySprite, pets[i]);
		}
	}
	XTPoint<int> center = door->GetHole().GetCenter();
	if (pet.m_4b7c && center != pet.m_4b80) {
		XTPoint<int> here = pet.GetSpriteLocation1(&pet);
		here.x += center.x - pet.m_4b80.x;
		here.y += center.y - pet.m_4b80.y;
		pet.SetDrawPoint(here);
		pet.m_nextBallState.m_clipRect = door->GetHole();
		pet.m_4b80 = door->GetHole().GetCenter();
	}
	if (result & 1)
		pet.m_goalManager->SetGoalProcessing(true);
}

StateEnterPetDoor::StateEnterPetDoor() : State(0xd, 'DEF ')
{
}

StateEnterPetDoor::StateEnterPetDoor(const StateEnterPetDoor &other) : State(other)
{
}

void StateEnterPetDoor::Execute(CharacterSprite &sprite, bool isNew, bool isLeaving)
{
	PetSprite &pet = (PetSprite &)sprite;
	PetSprite *baby = 0;
	int result = 0;
	Sprite_Door *door = GetDoor();
	if (!isLeaving && pet.GetDependentID() != -1) {
		PetSprite *found = g_Oberon.FindPet(pet.GetDependentID());
		baby = found;
		if (pet.GetPetIAmCarrying() != found) {
			dprintf("====> Mommy Abadandoned Baby!!! <====");
			pet.m_goalManager->SetPlanStepStatus((PlanStatus)4);
			return;
		}
	}
	if (!door)
		return;
	if (isNew) {
		bool isFree = !pet.m_goalManager->IsProcessing();
		if (pet.GetDependentID() == -1)
			pet.DetachSprites(75, 90);
		pet.m_4b78 = 0;
		pet.m_4b7c = false;
		pet.m_goalManager->SetGoalProcessing(false);
		if (isFree) {
			pet.ResetStack((ResetType)2, 5);
			pet.SupressNextAutoTransition();
		}
		XTPoint<int> center = door->GetHole().GetCenter();
		pet.LookForward();
		if (isFree) {
			center.y += 20;
			pet.PushScriptElements(VERB_SET_FUDGER_RATE, 0, 2000, VERB_SET_FUDGER_TARGET, 0, pet.GetSpriteRotation1(&pet) > 0 ? 128 : -128, VERB_ALIGN_BALL_TO_PT_SETUP, pet.MapFromUBall((UBall)1), center.x, center.y, VERB_END);
			pet.m_action = (UAction)0x7f;
		} else {
			center.y -= 20;
			pet.PushScriptElements(VERB_SET_FUDGER_RATE, 0, 2000, VERB_SET_FUDGER_TARGET, 0, pet.GetSpriteRotation1(&pet) > 0 ? 128 : -128, VERB_ALIGN_BALL_TO_PT_SETUP, pet.MapFromUBall((UBall)1), center.x, center.y, VERB_END);
			pet.m_action = (UAction)0x86;
		}
		pet.PushUAction(pet.m_action);
		pet.m_4b80 = door->GetHole().GetCenter();
	}
	if (isLeaving)
		return;
	if (pet.m_4b7c) {
		if (!g_ShlGlobals->m_dialogs) {
			pet.SetDepth(0, -1);
			pet.EnterBackyard();
		}
		return;
	}
	XTPoint<int> center = door->GetHole().GetCenter();
	if (center != pet.m_4b80) {
		XTPoint<int> here = pet.GetSpriteLocation1(&pet);
		here.x += center.x - pet.m_4b80.x;
		here.y += center.y - pet.m_4b80.y;
		pet.SetDrawPoint(here);
		pet.m_nextBallState.m_clipRect = door->GetHole();
		pet.m_4b80 = door->GetHole().GetCenter();
	}
	if (pet.PopScript(&result))
		return;
	if (result & 1) {
		if (pet.m_action == 0x3e) {
			pet.m_goalManager->SetGoalProcessing(true);
			pet.m_goalManager->SetPlanStepStatus((PlanStatus)4);
			return;
		}
		bool isLocked = door->m_isLocked;
		if (pet.m_action == 0x86 && isLocked && g_ShlGlobals->m_30 && pet.GetDependentID() == -1) {
			pet.ResetStack((ResetType)2, 5);
			pet.SupressNextAutoTransition();
			pet.m_action = (UAction)0x3e;
			pet.PushUAction((UAction)0x3e);
			XTPoint<int> push;
			push.x = push.y = 0;
			ProjectPoint(&push, pet.GetSpriteRotation1(&pet), 25);
			if (pet.GetDependentID() == -1)
				pet.DetachSprites(75, 90);
			g_Case->SetVelocity(push);
			g_Case->PlaySoundIndex(Rand(7) + 5, false, 100, 0, 0);
			pet.PopScript(&result);
			return;
		}
		pet.m_action = (UAction)0x13;
		pet.PushUAction((UAction)0x13);
		if (pet.m_4b78 == 1) {
			door->MoveAlpoInside(pet, 0);
			pet.m_fudgers[0].m_isAimOff = false;
			pet.m_fudgers[0].SetDriftTarget(2);
			door->SetOpen((EDoorOpen)0, true);
			if (g_ShlGlobals->m_2c8 == &pet) {
				XTSmartPtr<CharacterSprite *> other;
				g_ShlGlobals->m_2c8 = pet.GetOtherSuitablePet(other, (EChrz)-1) ? (CharacterSprite *)other : 0;
			}
			if (baby && pet.m_4b98)
				baby->m_recentFlags.m_03 = false;
			pet.m_recentFlags.m_03 = false;
			if (g_DlgGlobals->m_24)
				PostMessage(g_DlgGlobals->m_24, 0x85d, 0x84a50000, 0);
			PushEventToAllPetz((EventName)1, &pet, &pet, &pet);
			if (baby && pet.m_4b98)
				PushEventToAllPetz((EventName)1, baby, baby, baby);
		}
		if (pet.m_4b78 == 0) {
			pet.m_internals.m_isBehindPetDoor = true;
			pet.m_nextBallState.m_isClipped = true;
			pet.m_nextBallState.m_clipBase = -32000;
			pet.m_nextBallState.m_clipZ = 0;
			pet.m_nextBallState.m_clipRect = door->GetHole();
			if (baby && pet.m_4b98) {
				baby->m_internals.m_isBehindPetDoor = true;
				baby->m_nextBallState.m_isClipped = true;
				baby->m_nextBallState.m_clipBase = -32000;
				baby->m_nextBallState.m_clipZ = 0;
				baby->m_nextBallState.m_clipRect = door->GetHole();
			}
			pet.m_fudgers[0].SetFudgerNow(128);
			pet.m_fudgers[2].SetIsAimOff(false);
			pet.m_fudgers[2].SetAimTarget(10);
			if (g_ShlGlobals->m_shellMode) {
				pet.m_fudgers[17].SetDefaultAimRate(200, 3, 90, 0);
				pet.m_fudgers[17].SetIsAimOff(false);
				pet.m_fudgers[17].SetAimTarget(-30);
				pet.m_fudgers[18].SetDefaultAimRate(200, 3, 90, 0);
				pet.m_fudgers[18].SetIsAimOff(false);
				pet.m_fudgers[18].SetAimTarget(-30);
			}
			door->SetOpen((EDoorOpen)2, true);
		} else {
			XTRect<int, long> r = door->GetHole();
			if (!r.DoesIsect(pet.GetSpriteDrawRect1(&pet)))
				pet.m_4b7c = true;
		}
		pet.m_4b78++;
	}
}

StateHeld::StateHeld() : State(9, 'DEF ')
{
}

StateHeld::StateHeld(const StateHeld &other) : State(other)
{
}

void StateHeld::Execute(CharacterSprite &sprite, bool isNew, bool isLeaving)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	int size = pet.m_ballz->GetBallSize(&pet.m_nextBallState, pet.MapFromUBall((UBall)2));
	bool isCarried = pet.m_internals.m_carriedBy != 0;
	bool isSleepy = pet.GetTraitValue2(&pet, (BehaviorTrait)7) == 100;
	if (isNew) {
		pet.m_goalManager->SetGoalProcessing(false);
		pet.m_recentFlags.m_0020 = 0;
		g_ShlGlobals->m_2c8 = &pet;
		pet.SetDepth(0, -1);
		pet.m_internals.m_009c = !isSleepy;
		pet.m_4b7c = false;
		pet.m_recentFlags.m_0005 = false;
		pet.m_internals.m_007c = 0;
		pet.m_activities.m_013c = false;
		pet.ResetStack((ResetType)2, 5);
		pet.SupressNextAutoTransition();
		pet.SetTargetSprite(0);
		if (!isCarried) {
			pet.m_4b99 = true;
			XCursor::theirCursor->JumpCutToCursor((CursorType)0, false);
			XCursor::theirCursor->PushTransitionToNeutral((CursorType)1);
			g_ShlGlobals->m_mouseTrap->SetGain(cScruffCursorGain);
		} else
			pet.m_4b99 = false;
		if (pet.m_3300 && GetTargetBall(pet) != pet.MapFromUBall((UBall)3))
			pet.DetachSprites(50, 666);
		if (pet.m_internals.m_carrying) {
			if (pet.GetDependentID() != -1) {
				if (g_Oberon.FindPet(pet.GetDependentID()) != XTSmartPtr<PetSprite *>(pet.m_internals.m_carrying))
					pet.DetachSprites(-1, 666);
			} else
				pet.DetachSprites(-1, 666);
		}
		if (pet.IsSpriteInContainer1(&pet))
			g_Oberon.MoveAlpoToHere(pet, -1);
		pet.ResetLayeredAction(0);
		pet.XSoundStopMine();
		if (pet.AreWeAsleep() && g_ShlGlobals->m_30 && pet.GetDependentID() == -1) {
			pet.EyesClosed();
			pet.PushUAction((UAction)0x80);
			if (isSleepy)
				pet.MapAndPlayPetSound((PetSoundType)19);
			pet.m_internals.m_007c = 100;
		} else if (pet.GetIsNewborn()) {
			if (isCarried && GetTargetBall(*pet.m_internals.m_carriedBy) != pet.MapFromUBall((UBall)3))
				pet.PushUAction((UAction)0x75);
			else
				pet.PushUAction((UAction)0x77);
		} else
			pet.PushUAction((UAction)(g_ShlGlobals->m_30 ? 0x73 : 0x255));
		pet.PushScriptElements(VERB_ENABLE_SWING, isCarried ? pet.m_internals.m_carriedBy->GetID() : g_CursorSprite->GetID(), VERB_END);
		pet.m_fudgers[0].SetIsAimOff(false);
		pet.LookForward();
		pet.m_4b78 = 0;
		pet.m_4b98 = false;
		pet.m_4b9c = 0;
		if (pet.GetIsDependent()) {
			if (!isCarried || XTSmartPtr<AlpoSprite *>(g_Oberon.FindPet(GetMotherID(pet))) != XTSmartPtr<AlpoSprite *>(pet.m_internals.m_carriedBy))
				pet.ILoveYouMom((PetGoalName)29);
		}
	}
	if (isLeaving) {
		pet.StopAnySocialDiversion();
		if (!isCarried) {
			XCursor::theirCursor->PushTransitionToNeutral((CursorType)0);
			g_ShlGlobals->m_mouseTrap->SetGain(1.0f);
			g_ShlGlobals->m_mouseTrap->Off();
		}
		if (pet.GetNextState() != 10) {
			pet.m_fudgers[0].SetDriftTarget(0);
			pet.m_fudgers[0].SetIsAimOff(true);
			pet.m_fudgers[2].Reset();
			pet.m_fudgers[1].Reset();
		}
		pet.SetSwingSprite(0);
		pet.SetGrabbing(0, 0);
		return;
	}
	if (pet.m_recentFlags.m_0000 || !isCarried && !g_ShlGlobals->m_2d0[0]) {
		pet.ResetStack((ResetType)2, 5);
		pet.SupressNextAutoTransition();
		pet.NewState((PetState)10);
		return;
	}
	bool isNearDoor = false;
	if (isCarried) {
		pet.m_fudgers[0].SetIsAimOff(false);
		pet.m_fudgers[0].SetAimTarget(NormalizeAngleFunc(pet.GetSpriteRotation1(pet.m_internals.m_carriedBy) + 64));
	} else if (pet.AreWeNearPetDoor()) {
		pet.m_fudgers[0].SetIsAimOff(false);
		pet.m_fudgers[0].SetAimTarget(pet.GetSpriteRotation1(&pet) > 0 ? 128 : -128);
		pet.m_4b7c = false;
		isNearDoor = true;
	} else if (!pet.m_4b7c) {
		pet.m_fudgers[0].SetDriftTarget(PercentChance(50) ? rand2(-3, -1) : rand2(1, 3));
		pet.m_4b7c = true;
	}
	int result;
	if (pet.PopScript(&result))
		return;
	if (result & 1) {
		bool isAfraid = pet.GetOverallEmotionValue(6) > 50 || PercentChance(pet.MapTraitToRange((BehaviorTrait)3, 25, 0)) && !pet.AmINeverAfraid();
		bool isAngry = pet.GetOverallEmotionValue(4) > 50;
		bool isBold = pet.GetTraitValue2(&pet, (BehaviorTrait)2) >= 50 && PercentChance(90);
		if (isSleepy)
			pet.m_internals.m_007c = PercentChance(65) ? 100 : 65;
		if (!g_ShlGlobals->m_30)
			pet.PushUAction((UAction)0x256);
		else if (pet.GetDependentID() != -1 && g_Oberon.FindPet(pet.GetDependentID()) != XTSmartPtr<PetSprite *>(pet.m_internals.m_carrying)
			&& Distance(pet.GetSpriteLocation1(&pet), pet.GetSpriteLocation1(g_Oberon.FindPet(pet.GetDependentID()))) > pet.m_internals.m_0000 * 2) {
			pet.MapAndPlayPetSound((PetSoundType)21);
			pet.PushUAction((UAction)0x79);
			if (pet.m_4b78 >= 1) {
				pet.ResetStack((ResetType)2, 5);
				pet.m_4ba0 = 1;
				pet.SupressNextAutoTransition();
				pet.NewState((PetState)10);
			}
		} else if (isCarried) {
			if (pet.GetIsNewborn() && GetTargetBall(*pet.m_internals.m_carriedBy) != pet.MapFromUBall((UBall)3)) {
				pet.EyesClosed();
				pet.PushUAction((UAction)0xa7);
			} else {
				pet.EyesClosed();
				pet.PushUAction((UAction)0x75);
			}
			pet.m_4b9c = 0;
		} else if (pet.GetIsNewborn()) {
			pet.EyesClosed();
			pet.PushUAction((UAction)0x75);
		} else if ((isAfraid || isBold && pet.m_4b78 > 10 || isNearDoor) && PercentChance(90) && !pet.m_internals.GetHeldTiredness()) {
			if (isAfraid) {
				pet.EyesSad();
				pet.MapAndPlayPetSound((PetSoundType)PickFrom3(22, pet.AmIDoglike() ? 46 : 57, 32));
				pet.PushUAction((UAction)0x78);
			} else {
				if (PercentChance(50)) {
					pet.EyesMean();
					pet.MapAndPlayPetSound((PetSoundType)21);
				}
				pet.PushUAction((UAction)0x78);
			}
			pet.m_4b9c = 0;
		} else if (!isAfraid && (isNearDoor && pet.m_4b78 > 4 || isAngry) && PercentChance(75) && !pet.m_internals.GetHeldTiredness()) {
			pet.EyesMean();
			pet.MapAndPlayPetSound((PetSoundType)PickFrom3(25, 7, pet.AmIDoglike() ? 48 : 54));
			pet.PushUAction((UAction)0x78);
			pet.m_4b9c = 0;
		} else if (pet.m_recentFlags.m_0005 || (isBold || pet.m_4b78 > 10) && PercentChance(75) && !pet.m_internals.GetHeldTiredness()) {
			if (pet.m_recentFlags.m_0005) {
				int emotion = PercentChance(pet.MapTraitToRange((BehaviorTrait)3, 100, 0)) && !pet.AmINeverAfraid() ? 6 : 4;
				pet.m_emotionManager->AddEmotion(EmotionToken(emotion, 90, XTSmartPtr<AlpoSprite *>(g_CursorSprite), XTSmartPtr<AlpoSprite *>(g_CursorSprite)));
				pet.MapAndPlayPetSound((PetSoundType)PickFrom3(22, 24, 21));
			} else if (PercentChance(30))
				pet.MapAndPlayPetSound((PetSoundType)21);
			pet.EyesMean();
			pet.PushUAction((UAction)0x7b);
			pet.m_4b9c = 0;
			pet.m_internals.m_007c = 0;
		} else {
			if (++pet.m_4b9c == 5 && PercentChance((100 - pet.m_petzInfo->m_biorhythms[8].GetVal()) / 3)) {
				pet.m_internals.m_007c += 50;
				if (pet.m_internals.GetHeldTiredness() > 100)
					pet.m_internals.m_007c = 100;
				pet.m_4b9c = 0;
			}
			if (pet.m_internals.GetHeldTiredness() == 100) {
				pet.EyesClosed();
				pet.LookForward();
				pet.PushUAction((UAction)0x81);
				if (PercentChance(20))
					pet.MapAndPlayPetSound((PetSoundType)19);
				else if (PercentChance(20))
					pet.MapAndPlayPetSound((PetSoundType)20);
				else if (PercentChance(10)) {
					pet.EyesTired();
					pet.m_internals.m_007c = 0;
				}
			} else if (pet.m_internals.GetHeldTiredness() >= 50) {
				pet.EyesTired();
				pet.PushUAction((UAction)0x7c);
			} else
				pet.PushUAction((UAction)0x74);
		}
		pet.m_recentFlags.m_0005 = false;
		pet.m_4b78++;
	}
	XTPoint<int> ball = pet.GetBallPoint(pet.MapFromUBall((UBall)2));
	XTRect<int, long> rect = pet.GetSpriteDrawRect1(&pet);
	if (!isCarried) {
		rect += g_ShlGlobals->m_mouse[0] - ball + MakePoint(0, size / 2);
		pet.SetDrawRect(rect);
	} else {
		XTPoint<int> mouth = pet.GetBallPoint(pet.m_internals.m_carriedBy->MapFromUBall((UBall)3));
		XTPoint<int> move = MakePoint(mouth.x - ball.x, mouth.y - ball.y + (pet.GetAdjValue((EAdj)1) == 0 ? size / 2 : 0));
		rect += move;
		pet.SetDrawRect(rect);
	}
}

StateDropped::StateDropped() : State(0xa, 'DEF ')
{
}

StateDropped::StateDropped(const StateDropped &other) : State(other)
{
}

void StateDropped::Execute(CharacterSprite &sprite, bool isNew, bool isLeaving)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	bool isAtShelf = pet.IsSpriteJuxtaposedWithShelf1(&pet, true);
	int result;
	if (isNew) {
		pet.m_action = (UAction)0;
		pet.m_fudgers[0].SetDriftTarget(0);
		pet.m_fudgers[0].SetIsAimOff(true);
		pet.m_internals.m_009c = true;
		pet.m_recentFlags.m_0009 = true;
		pet.m_4b80 = pet.GetBallPoint(pet.MapFromUBall((UBall)15));
		if (pet.AmIHostChar() && pet.AreWeNearPetDoor()) {
			pet.GetAnyOffEdgePoint(sprite, pet.m_4b80);
			pet.m_4ae4->SetDrawPoint(pet.m_4b80);
			AlpoSprite *target = pet.m_4ae4;
			pet.m_goalManager->DeleteAllGoalsBeyondIndex(-1, false);
			pet.DetachSprites(5, 666);
			pet.m_4b9a = true;
			pet.m_goalManager->AddGoal(GoalToken(35, 99, target, g_EmptySprite, pet.m_internals.m_0000, -1, -1));
		}
		bool isGoing = false;
		if (pet.m_internals.m_dependentID != -1) {
			if (pet.AreWeNearPetDoor()) {
				if (g_Oberon.FindPet(pet.GetDependentID()) != XTSmartPtr<PetSprite *>(pet.m_internals.m_carrying)) {
					isGoing = true;
					BannerAble::s_BEvent = g_BannerSprite->m_banners[19];
					PetSprite *dependent = g_Oberon.FindPet(pet.GetDependentID());
					if (dependent->GetIsInfant()) {
						dependent->m_goalManager->DeleteAllGoalsBeyondIndex(-1, false);
						dependent->DetachSprites(-1, 666);
						dependent->m_goalManager->AddGoal(GoalToken(69, 99, g_EmptySprite, g_EmptySprite, 5, -1, -1));
					}
					pet.m_goalManager->DeleteAllGoalsBeyondIndex(-1, false);
					pet.LookAtUser();
					pet.m_goalManager->AddGoal(GoalToken(26, 99, g_EmptySprite, GetAlpoBySessionID(pet.GetDependentID()), -1, -1, -1));
					pet.m_goalManager->AddGoal(GoalToken(10, 100, g_EmptySprite, GetAlpoBySessionID(pet.GetDependentID()), 0, 1, -1));
				}
			} else if (Distance(pet.GetSpriteLocation1(&pet), pet.GetSpriteLocation1(g_Oberon.FindPet(pet.GetDependentID()))) > pet.m_internals.m_0000 * 2)
				pet.m_goalManager->AddGoal(GoalToken(35, 99, g_EmptySprite, GetAlpoBySessionID(pet.GetDependentID()), -1, -1, -1));
		}
		if (pet.GetIsNewborn()) {
			if (Distance(pet.GetSpriteLocation1(&pet), pet.GetSpriteLocation1(g_Oberon.FindPet(GetMotherID(pet)))) > pet.m_internals.m_0000 / 2)
				pet.ILoveYouMom((PetGoalName)35);
		}
		if (pet.GetIsDependent() && pet.AreWeNearPetDoor() && !pet.m_recentFlags.m_0000) {
			BannerAble::s_BEvent = g_BannerSprite->m_banners[18];
			pet.ILoveYouMom((PetGoalName)26);
			if (pet.GetIsInfant()) {
				pet.m_goalManager->DeleteAllGoalsBeyondIndex(-1, false);
				pet.m_goalManager->AddGoal(GoalToken(69, 99, g_EmptySprite, g_EmptySprite, 5, -1, -1));
			}
		}
		if (pet.AreWeNearPetDoor() && !pet.GetIsDependent() && !isGoing && !pet.AmIHostChar()) {
			pet.m_fudgers[0].SetIsAimOff(true);
			pet.m_fudgers[0].SetFudgerNow(128);
			pet.PopScript(&result);
			if (pet.GetDependentID() != -1)
				pet.m_4b98 = true;
			pet.NewState((PetState)13);
			return;
		}
		AlpoSprite *basket = pet.GetBasketNearby();
		if (basket && pet.GetInitialBasketPeekType(basket) && !pet.GetIsDependent() && pet.GetDependentID() == -1) {
			pet.m_other = basket;
			pet.NewState((PetState)17);
			return;
		}
		pet.m_activities.m_onLedge = pet.GetLedgeNearby();
		if (pet.m_activities.m_onLedge && pet.m_activities.m_onLedge->GetRect().IsValid() && !pet.GetIsNewborn() && pet.GetDependentID() == -1 && pet.m_activities.m_onLedge->m_petsAllowed) {
			pet.m_activities.m_onLedge->AddInterested(&pet);
			pet.NewState((PetState)49);
			return;
		}
		if (pet.GetDependentID() != -1 && g_Oberon.FindPet(pet.GetDependentID()) == XTSmartPtr<PetSprite *>(pet.m_internals.m_carrying)) {
			pet.m_goalManager->DeleteAllGoalsBeyondIndex(-1, false);
			pet.m_goalManager->AddGoal(GoalToken(10, 99, g_EmptySprite, GetAlpoBySessionID(pet.GetDependentID()), 1, -1, -1));
		}
		int speed = Speed();
		int push = speed;
		bool isToWall = pet.AmICatlike() && g_ShlGlobals->m_30 && !pet.GetIsNewborn();
		if (isToWall) {
			isToWall = false;
			if (speed > 40 && speed < 150) {
			push = g_ShlGlobals->m_mouse[0].x - g_ShlGlobals->m_mouse[1].x;
			int x = pet.GetSpriteLocation1(&pet).x + push * 3;
			if (pet.GetSpriteRotation1(&pet) > 0 && Abs(x - g_ShlGlobals->m_screen.left) < pet.m_internals.m_0000
				|| pet.GetSpriteRotation1(&pet) < 0 && Abs(x - g_ShlGlobals->m_screen.right) < pet.m_internals.m_0000)
				isToWall = true;
		}}
		if (!isToWall)
			pet.PushScriptElements(VERB_THROW_ME, VERB_END);
		int height = Height(pet.GetDrawRect());
		XTPoint<int> point = pet.GetDrawPoint();
		int horizon = g_Oberon.m_0004->GetHorizonAt(point);
		int angle = pet.PtToPtAngle(&g_ShlGlobals->m_mouse[1], &g_ShlGlobals->m_mouse[0]);
		if (angle == 0x7fff)
			angle = 0;
		if (horizon - point.y > height / 2 || isAtShelf || (angle > 80 || angle < -80) && push > 50) {
			pet.m_action = (UAction)0x84;
			pet.PushUAction((UAction)0x84);
		}
		bool isLow = g_ShlGlobals->m_screen.bottom - pet.GetSpriteLocation1(&pet).y < pet.m_internals.m_0004 * 4;
		if (!IsDoing(pet, 0x84) && pet.AmICatlike() && g_ShlGlobals->m_30 && Abs(push) > 30 && !isToWall && !pet.GetIsNewborn())
			pet.PushCatAction(PickFrom2(0x20b, 0x181));
		else if (isToWall && !pet.GetIsNewborn()) {
			pet.SetSwingSprite(0);
			pet.m_fudgers[12].Reset();
			pet.m_fudgers[13].Reset();
			int x = pet.GetSpriteRotation1(&pet) > 0 ? g_ShlGlobals->m_screen.left + 4 : g_ShlGlobals->m_screen.right - 4;
			int y = pet.GetSpriteLocation1(&pet).y + pet.m_internals.m_0004;
			pet.PushScriptElements(VERB_ALIGN_FUDGE_BALL_TO_PT_SETUP, 0, pet.GetSpriteRotation1(&pet) > 0 ? 64 : -64, VERB_ALIGN_FUDGE_BALL_TO_PT_SETUP, 1, 0,
				VERB_ALIGN_FUDGE_BALL_TO_PT_SETUP, 2, 0, VERB_ALIGN_BALL_TO_PT_SETUP, pet.MapFromUBall((UBall)4), x, y, VERB_END);
			pet.PushCatAction(0x20c);
			pet.PushCatAction(0x130);
			pet.MapAndPlayPetSound((PetSoundType)PickFrom4(32, 25, 21, 24));
		} else if (!IsDoing(pet, 0x84)) {
			if (!g_ShlGlobals->m_30)
				pet.PushUAction((UAction)0x257);
			else if (!isLow && !pet.GetIsNewborn() && (pet.GetTraitValue2(&pet, (BehaviorTrait)5) == 0
				|| pet.GetPetBiorhythm2(&pet, (PetBiorhythm)1) > 98 && PercentChance(10)
				|| pet.GetPetBiorhythm2(&pet, (PetBiorhythm)2) > 75 && PercentChance(pet.MapBiorhythmToRange((PetBiorhythm)2, 0, 10))
				|| pet.AmICatlike() && PercentChance(25) && pet.GetTraitValue2(&pet, (BehaviorTrait)0) < 20
				&& pet.GetTraitValue2(&pet, (BehaviorTrait)1) > 80 && pet.GetTraitValue2(&pet, (BehaviorTrait)2) < 20))
				pet.PushUAction((UAction)0x7e);
			else if (pet.m_internals.GetHeldTiredness() == 100) {
				pet.PushUAction((UAction)0x83);
				pet.m_goalManager->DeleteAllGoalsBeyondIndex(-1, false);
				pet.m_goalManager->AddGoal(GoalToken(87, 98, g_EmptySprite, g_EmptySprite, 1, 1, 0));
			} else if (pet.GetIsNewborn()) {
				pet.EyesClosed();
				if (pet.m_4b9a == true) {
					pet.m_4b9a = false;
					pet.PushUAction((UAction)0x1ad);
				} else if (pet.m_4b99 == true) {
					pet.m_4b99 = false;
					pet.EyesClosed();
					pet.PushUAction((UAction)0x83);
				} else {
					pet.EyesClosed();
					pet.PushUAction((UAction)0x76);
				}
			} else
				pet.PushUAction((UAction)0x7d);
		}
	}
	if (isLeaving) {
		pet.StopAnySocialDiversion();
		pet.m_internals.m_007c = 0;
		pet.m_recentFlags.m_0009 = false;
		pet.m_3b70 = 50;
		return;
	}
	if (!isNew)
		pet.m_recentFlags.m_0009 = false;
	if (pet.PopScript(&result))
		return;
	if (pet.GetIsNewborn()) {
		pet.EyesClosed();
		if (!IsDoing(pet, 0x84) && !IsDoing(pet, 0x85) && !pet.IsSpriteAboveHorizon1(&pet)) {
			pet.m_4b80.y++;
			XTPoint<int> ball = pet.GetBallPoint(pet.MapFromUBall((UBall)15));
			XTRect<int, long> rect = pet.GetSpriteDrawRect1(&pet);
			rect += pet.m_4b80 - ball;
			pet.SetDrawRect(rect);
		}
	}
	if (isAtShelf)
		pet.m_3b70 = 20000;
	if (pet.IsCued((CueType)0)) {
		pet.m_internals.m_0104 = pet.GetPillowWeWereDroppedOn();
		if (pet.m_internals.m_0104) {
			pet.m_internals.m_0104->SetDepth(&pet, 0);
			pet.m_internals.m_0104->SetUsed(&pet);
		}
	}
	if (pet.IsCued((CueType)6) && pet.GetTraitValue2(&pet, (BehaviorTrait)5) == 0) {
		pet.m_internals.m_0104 = pet.GetPillowWeWereDroppedOn();
		if (!pet.m_internals.m_0104) {
			pet.DetachSprites(-1, 666);
			pet.BumpNearbyToys();
		}
	}
	if (result & 1) {
		if (pet.m_action == 0x84) {
			int height = Height(pet.GetDrawRect());
			XTPoint<int> point = pet.GetDrawPoint();
			if (g_Oberon.m_0004->GetHorizonAt(point) - point.y <= height / 3 && !isAtShelf && pet.GetSpeed() <= 10) {
				pet.m_action = (UAction)0x85;
				pet.PushUAction((UAction)0x85);
			} else {
				pet.m_action = (UAction)0x84;
				pet.PushUAction((UAction)0x84);
			}
			pet.PopScript(&result);
		} else if (pet.m_internals.GetHeldTiredness() == 100)
			pet.ResumeAfterHeld(true);
		else if (!pet.GetIsNewborn() && pet.m_goalManager->GetActiveGoalToken()->m_index != 75)
			pet.NewState((PetState)11);
		else
			pet.ResumeAfterHeld(true);
	}
}

StateGimmeSpace::StateGimmeSpace() : State(0xb, 'DEF ')
{
}

StateGimmeSpace::StateGimmeSpace(const StateGimmeSpace &other) : State(other)
{
}

void StateGimmeSpace::Execute(CharacterSprite &sprite, bool isNew, bool isLeaving)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	bool isFree = !pet.m_goalManager->IsProcessing();
	if (isNew) {
		pet.m_internals.m_0114 = 0;
		pet.m_4b7c = false;
		pfvector<PetSprite *, const char *> pets(0);
		GetAlpoList(pets, PetzMatch((EMatch)0), 0);
		for (int i = 0; i < pets.GetSize() && !pet.m_internals.m_0114; i++) {
			if (pets[i] != &pet && pet.m_internals.m_carrying != pets[i] && pet.AmITooCloseToSprite(pets[i]))
				pet.m_internals.m_0114 = pets[i];
		}
		pfvector<XTSmartPtr<CharacterSprite *>, const char *> others(0);
		int count = pet.GetOtherPetSprites(others, (EChrz)-1);
		for (int j = 0; j < count && !pet.m_internals.m_0114; j++) {
			if (others[j] != &pet && pet.m_internals.m_carrying != others[j] && pet.AmITooCloseToSprite(others[j]))
				pet.m_internals.m_0114 = (AlpoSprite *)others[j];
		}
		if (pet.m_internals.m_0114) {
			pet.SetHeadTracking(true, pet.m_internals.m_0114, (HeadTrackMode)0, 2500, false);
			pet.PushTransitionToNeutralPos(pet.MapFromUNeutral((UNeutral)9));
		} else if (isFree) {
			if (pet.m_internals.m_0104 && pet.m_goalManager->GetActiveGoalToken()->m_38 <= 98) {
				// fitted, this function does not match yet: the cast, for an `and ecx, 0xff` in the exe
				pet.m_goalManager->AddGoal(GoalToken(0x57, 98, pet.m_internals.m_0104, g_EmptySprite, (bool)(pet.GetPetBiorhythm2(&pet, (PetBiorhythm)0) < 40), 0, 1));
				pet.m_internals.m_0104 = 0;
				pet.ResumeAfterHeld(isFree);
				return;
			}
			pet.m_internals.m_0104 = 0;
			pet.m_internals.m_009c = true;
			XTPoint<int> place = pet.GetSpriteLocation1(&pet);
			bool isLeft = place.x < Width(g_ShlGlobals->m_screen) / 2 + g_ShlGlobals->m_screen.left;
			int rotation = pet.GetSpriteRotation1(&pet);
			if ((rotation < -96 || rotation > 96) && PercentChance(75)) {
				bool isHigh = pet.m_petzInfo->m_biorhythms[0].GetVal() >= 50;
				if (isHigh) {
					pet.PushUAction((UAction)(0x40 + (isLeft ? 1 : 0)));
					pet.PushUAction((UAction)0x44);
				} else {
					pet.PushUAction((UAction)(0x42 + (isLeft ? 1 : 0)));
					pet.PushUAction((UAction)0x44);
				}
			} else if (PercentChance(75) && g_ShlGlobals->m_30)
				pet.PushUAction((UAction)0x1df);
		}
	}
	if (isLeaving) {
		if (!pet.m_internals.m_0114)
			pet.StopAnySocialDiversion();
		return;
	}
	int result;
	if (pet.PopScript(&result))
		return;
	if ((result & 1) && pet.m_internals.m_0114) {
		if (pet.AmITooCloseToSprite(pet.m_internals.m_0114)) {
			pet.PushUAction((UAction)(pet.GetIsAdult() ? 0x13 : 0x14));
			if (pet.PopScript(&result))
				return;
		} else
			pet.m_internals.m_0114 = 0;
	}
	if (!pet.m_internals.m_0114 && !pet.m_4b7c) {
		pet.m_4b7c = true;
		pet.ResumeAfterHeld(isFree);
	}
}

StateCatMoment::StateCatMoment() : State(0x33, 'DEF ')
{
}

StateCatMoment::StateCatMoment(const StateCatMoment &other) : State(other)
{
}

void StateCatMoment::Execute(CharacterSprite &sprite, bool isNew, bool isLeaving)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	if (isNew) {
		pet.m_4b78 = 0;
		pet.m_4b7c = false;
		pet.m_internals.m_009c = true;
		pet.m_internals.m_0088 = 0;
		pet.m_internals.m_008c = 1;
		pet.m_internals.m_0090 = Rand(3) + 1;
		int range = Width(g_ShlGlobals->m_screen);
		if (range == 0)
			range = 1;
		pet.m_4b88.left = Rand(range) + g_ShlGlobals->m_screen.left;
		range = Height(g_ShlGlobals->m_screen);
		if (range == 0)
			range = 1;
		pet.m_4b88.top = Rand(range) + g_ShlGlobals->m_screen.top;
		pet.m_4b88.right = pet.m_4b88.left + Rand(90);
		pet.m_4b88.bottom = pet.m_4b88.top + Rand(90);
		if (pet.m_4b88.left == pet.m_4b88.right)
			pet.m_4b88.right++;
		if (pet.m_4b88.top == pet.m_4b88.bottom)
			pet.m_4b88.bottom++;
	}
	if (isLeaving) {
		pet.StopAnySocialDiversion();
		pet.m_fudgers[5].SetAimTarget(0);
		pet.m_fudgers[5].Reset();
		pet.LookForward();
		return;
	}
	int result;
	if (pet.PopScript(&result))
		return;
	if (pet.IfOffscreenThenAnimateOnscreen()) {
		pet.m_goalManager->SetPlanStepStatus((PlanStatus)3);
		return;
	}
	if (pet.m_internals.m_0088 == 0) {
		pet.m_4b78++;
		pet.m_internals.m_0088 = Rand(40) + 9;
		if (PercentChance(75)) {
			int range = pet.m_4b88.right - pet.m_4b88.left;
			if (range == 0)
				range = 1;
			pet.m_3ccc.x = Rand(range) + pet.m_4b88.left;
			range = pet.m_4b88.bottom - pet.m_4b88.top;
			if (range == 0)
				range = 1;
			pet.m_3ccc.y = Rand(range) + pet.m_4b88.top;
			pet.LookForward();
			pet.m_fudgers[3].SetAimRate(2500);
			pet.m_fudgers[4].SetAimRate(2500);
			pet.SetHeadTarget(&pet.m_3ccc, 0);
		} else
			pet.LookAtUser();
		if (PercentChance(70)) {
			pet.m_fudgers[5].SetAimRate(2000);
			pet.m_fudgers[5].SetAimTarget(Rand(20) - 10);
		}
		if (pet.m_4b78 > 5 && PercentChance(40))
			pet.m_internals.m_008c = pet.m_internals.m_008c == 2 ? 27 : 2;
	} else
		pet.m_internals.m_0088--;
	if (result & 1) {
		if (pet.m_4b7c) {
			pet.m_goalManager->SetPlanStepStatus((PlanStatus)3);
			return;
		}
		if (pet.m_4b78 > pet.m_internals.m_0090) {
			int chance = 25;
			if (pet.m_4b78 >= 5)
				chance = 90;
			if (PercentChance(chance))
				pet.m_4b7c = true;
		}
		if (pet.m_4b7c != true)
			pet.PushUAction((UAction)pet.m_internals.m_008c);
		else
			pet.PushUAction((UAction)1);
		pet.PopScript(&result);
	}
}

StateLookAroundAtToys::StateLookAroundAtToys() : State(0x23, 'DEF ')
{
}

StateLookAroundAtToys::StateLookAroundAtToys(const StateLookAroundAtToys &other) : State(other)
{
}

void StateLookAroundAtToys::Execute(CharacterSprite &sprite, bool isNew, bool isLeaving)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	if (isNew) {
		if (pet.IsShelfHere0() && PercentChance(50) && !pet.IsShelfMinimized0())
			pet.GetAllToys(false, g_Case, pet.m_internals.m_0adc, false, false);
		else
			pet.GetAllToys(false, 0, pet.m_internals.m_0adc, false, false);
		pet.m_4ba0 = 0;
		pet.m_4b78 = 0;
		pet.m_internals.m_009c = false;
		if (pet.m_action)
			pet.PushUAction(pet.m_action);
		if (pet.m_internals.m_0adc.GetSize() > 0 && pet.m_internals.m_0adc[pet.m_4ba0])
			pet.SetHeadTracking(true, pet.m_internals.m_0adc[pet.m_4ba0], (HeadTrackMode)0, 2500, false);
		else
			pet.LookAtRandomPoint();
	}
	if (isLeaving) {
		pet.StopAnySocialDiversion();
		return;
	}
	pet.IfOffscreenThenAnimateOnscreen();
	int result;
	if (pet.PopScript(&result))
		return;
	if (++pet.m_4b78 > 8 && PercentChance(10)) {
		while (true) {
			pet.m_4ba0++;
			if (pet.m_4ba0 >= pet.m_internals.m_0adc.GetSize() || pet.m_internals.m_0adc[pet.m_4ba0])
				break;
		}
		if (pet.m_4ba0 < pet.m_internals.m_0adc.GetSize())
			pet.SetHeadTracking(true, pet.m_internals.m_0adc[pet.m_4ba0], (HeadTrackMode)0, 2500, false);
		pet.m_4b78 = 0;
	}
	if (result & 1) {
		int chance = Min(100, pet.m_4ba0 * 3 + 5);
		if (pet.m_4ba0 < pet.m_internals.m_0adc.GetSize() && !PercentChance(chance)) {
			pet.PushUAction(pet.m_action);
			pet.PopScript(&result);
		} else {
			XTSmartPtr<AlpoSprite *> toy(0);
			if (pet.m_internals.m_0adc.GetSize() > 0) {
				int i = Rand(pet.m_internals.m_0adc.GetSize());
				toy = pet.m_internals.m_0adc[i];
			}
			if (toy && pet.m_goalManager->GetActiveGoalToken()->m_38 <= 75)
				pet.PushEvent((EventName)0x15, toy, g_EmptySprite);
			pet.m_goalManager->SetPlanStepStatus((PlanStatus)3);
		}
	}
}

bool PetSprite::AmITooCloseToSprite(AlpoSprite *sprite)
{
	if (!sprite->m_host || !dynamic_cast<Area *>((Host *)sprite->m_host))
		return false;
	XTRect<int, long> mine = GetSpriteDrawRect1(this);
	XTRect<int, long> rect = GetSpriteDrawRect1(sprite);
	if (mine.DoesIsect(rect) && rect.bottom - mine.top > 50
		&& (g_ShlGlobals->m_screen.Contains(mine.GetCenter()) || g_ShlGlobals->m_screen.Contains(rect.GetCenter())))
		return true;
	return false;
}

// guessed name: that one more function stands in place is shown by the order of the moves
static inline PetSprite *FindPet(short id) { return g_Oberon.FindPet(id); }


bool PetSprite::IfOffscreenThenAnimateOnscreen()
{
	XTRect<int, long> rect = GetSpriteDrawRect1(this);
	if (Width(rect) > 20) {
		rect.left += 10;
		rect.right -= 10;
	}
	if (Height(rect) > 20) {
		rect.top += 10;
		rect.bottom -= 10;
	}
	if (rect.DoesIsect(g_ShlGlobals->m_screen) || m_4b7c)
		return false;
	m_4b7c = true;
	bool isBehind = false;
	bool isMovedX = true;
	bool isMovedY = true;
	PetSprite *other = 0;
	XTPoint<int> from = GetSpriteLocation1(this);
	XTPoint<int> to = from;
	if (GetIsNewborn()) {
		short id = m_internals.m_0afe;
		other = FindPet(id);
		if (!m_internals.m_carriedBy) {
			ILoveYouMom((PetGoalName)10);
			return false;
		}
	} else if (GetDependentID() != -1 && GetPetIAmCarrying() != FindPet(GetDependentID())) {
		other = FindPet(GetDependentID());
		XTRect<int, long> otherRect = GetSpriteDrawRect1(other);
		if (otherRect.DoesIsect(g_ShlGlobals->m_screen))
			return false;
		isBehind = true;
	}
	if (rect.right < g_ShlGlobals->m_screen.left)
		to.x = g_ShlGlobals->m_screen.left + m_internals.m_0000;
	else if (rect.left > g_ShlGlobals->m_screen.right)
		to.x = g_ShlGlobals->m_screen.right - m_internals.m_0000;
	else if (isBehind)
		isMovedX = false;
	if (rect.bottom < g_ShlGlobals->m_screen.top)
		to.y = g_ShlGlobals->m_screen.top + m_internals.m_0000;
	else if (rect.top > g_ShlGlobals->m_screen.bottom)
		to.y = g_ShlGlobals->m_screen.bottom - m_internals.m_0000;
	else if (isBehind)
		isMovedY = false;
	int angle = PtToPtAngle(&from, &to);
	if (angle == 0x7fff)
		angle = 0;
	int *rotation = &m_nextBallState.m_rotation.m_angle;
	*rotation = angle;
	dprintf("Pet %d IS OFFSCREEN; ARTIFICIALLY ROTATING IT to angle %d", GetID(), angle);
	if (isBehind && (isMovedX || isMovedY) && CarryBaby()) {
		PushUAction((UAction)0x36);
		other->m_goalManager->DeleteAllGoalsBeyondIndex(-1, false);
		return true;
	}
	ResetStack((ResetType)2, 5);
	SupressNextAutoTransition();
	if (GetAdjValue((EAdj)1) == 1 && AreWeAsleep()) {
		XTPoint<int> point = GetDrawPoint();
		EyesClosed();
		if (rect.right - 10 < g_ShlGlobals->m_screen.left)
			point.x += -(m_internals.m_0000 / 2);
		else if (rect.left + 10 > g_ShlGlobals->m_screen.right) {
			point.x += m_internals.m_0000 / 2;
			point.y += m_internals.m_0000 / 2;
		}
		if (rect.bottom - 10 < g_ShlGlobals->m_screen.top) {
			point.x -= m_internals.m_0004 / 2;
			point.y -= m_internals.m_0004 / 2;
		} else if (rect.top + 10 > g_ShlGlobals->m_screen.bottom) {
			point.x += m_internals.m_0004 / 2;
			point.y += m_internals.m_0004 / 2;
		}
		from = SetDrawPoint(point);
		PushStoredAction(0xbc, -1, false);
		return true;
	}
	PushUAction((UAction)(GetIsAdult() ? 0x13 : 0x14));
	return true;
}

void PetSprite::ResumeAfterHeld(bool isFree)
{
	if (isFree && !m_goalManager->IsProcessing())
		m_goalManager->SetGoalProcessing(true);
	else
		m_goalManager->SetPlanStepStatus((PlanStatus)3);
}
