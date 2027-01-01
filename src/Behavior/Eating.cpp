// States of a pet that eats or drinks, and what it likes. The name of the file is guessed.
#include "PetzCommon.h"
#include <math.h>
#include <stdlib.h>
#include "XStruct.h"
#include "Sprites.h"
#include "Affinity.h"
#include "ShlGlobals.h"
#include "GoalManager.h"
#include "States.h"
#include "Area.h"
#include "Oberon.h"
#include "CursorSprite.h"
#include "XCursor.h"
#include "Match.h"
#include "Personality.h"
#include "VeterinaryInfo.h"
#include "SpriteDrinkable.h"
#include "Sprite_Bowl.h"
#include "XBrain.h"

// guessed names
static inline int Magnitude(int n) { return n < 0 ? -n : n; }
static inline bool IsEatenUp(AlpoSprite *food) { return food->GetEatenSize() <= food->GetFullyEatenSize(); }
static inline bool IsFull(const PetSprite &pet) { return pet.m_petzInfo->m_biorhythms[1].GetVal() == 100; }

StateEatCapturedSprite::StateEatCapturedSprite() : State(36, 'DEF ')
{
}

StateEatCapturedSprite::StateEatCapturedSprite(const StateEatCapturedSprite &other) : State(other)
{
}

void StateEatCapturedSprite::Execute(CharacterSprite &sprite, bool isNew, bool isLeaving)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	if (isNew) {
		pet.m_4b7c = false;
		pet.PushUAction((UAction)0x9f);
	}
	if (isLeaving) {
		pet.StopAnySocialDiversion();
		return;
	}
	int result;
	if (pet.PopScript(&result))
		return;
	if (pet.IsCued((CueType)2)) {
		int ball = pet.m_3310;
		if (ball != pet.MapFromUBall((UBall)3))
			pet.AttachSprite(pet.m_other, pet.MapFromUBall((UBall)3), (E3DToyAttach)0, -1, 0, true, (EStackMode)0);
	}
	if (!pet.m_4b7c && !pet.m_3300) {
		pet.m_goalManager->SetPlanStepStatus((PlanStatus)4);
		return;
	}
	if (pet.IsCued((CueType)0)) {
		pet.m_4b7c = true;
		pet.IngestSprite((AlpoSprite *)(ScriptSprite *)pet.m_3300);
		pet.m_internals.m_009c = true;
		pet.m_goalManager->SetPlanStepStatus((PlanStatus)3);
		return;
	}
	if (result & 1)
		pet.m_goalManager->SetPlanStepStatus((PlanStatus)4);
}

StateEatDrinkFromBowl::StateEatDrinkFromBowl() : State(37, 'DEF ')
{
}

StateEatDrinkFromBowl::StateEatDrinkFromBowl(const StateEatDrinkFromBowl &other) : State(other)
{
}

void StateEatDrinkFromBowl::Execute(CharacterSprite &sprite, bool isNew, bool isLeaving)
{
	PetSprite &pet = (PetSprite &)sprite;
	if (isNew) {
		if (!dynamic_cast<SpriteDrinkable *>((AlpoSprite *)pet.m_other) && pet.m_other->GetAdjValue((EAdj)7) != 14)
			pet.m_action = (UAction)0x19c;
		else
			pet.m_action = (UAction)0x19d;
		pet.PushUAction(pet.m_action);
		pet.m_4b78 = 0;
		if (Magnitude(pet.GetSpriteRotation1(&pet)) <= 64 && pet.m_other->GetAdjValue((EAdj)7) != 6)
			pet.AttachSprite(pet.m_other, pet.MapFromUBall((UBall)3), (E3DToyAttach)0, -1, 0, false, (EStackMode)1);
		pet.m_4b80 = pet.GetSpriteLocation1(pet.m_other);
	}
	if (isLeaving) {
		if (pet.GetPetBiorhythm2(&pet, (PetBiorhythm)4) > 10)
			pet.m_internals.m_00d0 = true;
		pet.DetachSprites(-1, 666);
		return;
	}
	int result;
	if (pet.PopScript(&result))
		return;
	if (pet.IsCued((CueType)4)) {
		pet.LookForward();
		pet.EyeTrackSprite1(pet.m_other);
	}
	if (pet.IsCued((CueType)17)) {
		if (pet.m_other->GetAdjValue((EAdj)2) == 5 && dynamic_cast<Sprite_Bowl *>((AlpoSprite *)pet.m_other)
			&& dynamic_cast<Sprite_Bowl *>((AlpoSprite *)pet.m_other)->GetMedicated()) {
			dynamic_cast<Sprite_Bowl *>((AlpoSprite *)pet.m_other)->SetMedicated(false);
			pet.m_petzInfo->m_5bb78->Record('MSCK', pet.GetPetBiorhythm2(&pet, (PetBiorhythm)3), 60);
			pet.SetPetBiorhythm3(&pet, (PetBiorhythm)3, 0);
		}
		if (pet.m_action != 0x19d) {
			if (PercentChance(75) || pet.m_other->GetAdjValue((EAdj)7) == 6)
				pet.PetJustAteSomething(pet.m_other);
			pet.m_other->Eat();
			if (IsEatenUp(pet.m_other))
				pet.ResetStack((ResetType)0, 5);
		} else {
			SpriteDrinkable *drink = dynamic_cast<SpriteDrinkable *>((AlpoSprite *)pet.m_other);
			if (drink) {
				drink->DoDrink(pet);
				if (!drink->IsMoreToDrink())
					pet.ResetStack((ResetType)0, 5);
			}
			pet.m_internals.m_0031 = false;
		}
	}
	XTPoint<int> there = pet.GetSpriteLocation1(pet.m_other);
	if (pet.m_4b80 != there) {
		if (Magnitude(pet.m_4b80.x - there.x) >= 3 || Magnitude(pet.m_4b80.y - there.y) >= 3) {
			pet.m_goalManager->SetPlanStepStatus((PlanStatus)4);
			return;
		}
		pet.m_4b80 = there;
	}
	XTPoint<int> chin = pet.GetBallPoint(pet.MapFromUBall((UBall)3));
	XTRect<int, long> rect = pet.GetSpriteDrawRect1(pet.m_other);
	int diff = chin.y - rect.bottom;
	if (diff >= 0) {
		cprintf(0x20, "chin diff %d", diff);
		pet.m_goalManager->SetPlanStepStatus((PlanStatus)4);
		return;
	}
	if (result & 1) {
		pet.m_4b78++;
		if (pet.m_action == 0x19d && pet.m_4b78 > 3 && PercentChance(10)) {
			pet.m_goalManager->SetPlanStepStatus((PlanStatus)3);
			return;
		}
		if (pet.m_action == 0x19c) {
			bool isFull = pet.m_petzInfo->m_biorhythms[1].GetVal() == 100;
			if (isFull && PercentChance(pet.MapTraitToRange((BehaviorTrait)0, 0, 100))) {
				pet.m_goalManager->SetPlanStepStatus((PlanStatus)3);
				return;
			}
			if (!isFull && IsEatenUp(pet.m_other)) {
				pet.m_goalManager->SetPlanStepStatus((PlanStatus)3);
				return;
			}
		}
		pet.PushUAction(pet.m_action);
		if (pet.PopScript(&result))
			return;
		if (pet.IsCued((CueType)4)) {
			pet.LookForward();
			pet.EyeTrackSprite1(pet.m_other);
		}
	}
}

StateEatFromHand::StateEatFromHand() : State(38, 'DEF ')
{
}

StateEatFromHand::StateEatFromHand(const StateEatFromHand &other) : State(other)
{
}

void StateEatFromHand::Execute(CharacterSprite &sprite, bool isNew, bool isLeaving)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	if (isNew) {
		pet.ResetLayeredAction(0);
		pet.PushLayeredUAction((UAction)0x209, 1, 0);
		pet.PushUAction((UAction)1);
	}
	if (isLeaving) {
		pet.StopAnySocialDiversion();
		return;
	}
	int result;
	if (pet.PopScript(&result))
		return;
	if (pet.IsLayerCued((CueType)2)) {
		AlpoSprite *food = pet.GetWhatThisSpriteIsHolding1(g_CursorSprite);
		const XTPoint<int> &mouth = pet.GetBallPoint(pet.MapFromUBall((UBall)10));
		if (food && pet.GetDistanceFromPointToSprite2(mouth, food) < 20) {
			pet.AttachSprite(food, pet.MapFromUBall((UBall)3), (E3DToyAttach)0, -1, 0, true, (EStackMode)0);
			pet.IngestSprite(food);
			pet.m_recentFlags.m_0004 = true;
			pet.m_internals.m_009c = true;
			pet.m_recentFlags.m_000a = true;
			XCursor::theirCursor->PushTransitionToNeutral((CursorType)0);
			pet.m_goalManager->SetPlanStepStatus((PlanStatus)3);
			return;
		}
	}
	if (result & 1)
		pet.m_goalManager->SetPlanStepStatus((PlanStatus)4);
}

void PetSprite::IngestSprite(AlpoSprite *food)
{
	PetJustAteSomething(food);
	if (food->GetAdjValue((EAdj)16) == 100 || food->GetAdjValue((EAdj)17) == 100)
		PushEvent((EventName)14, food, g_EmptySprite);
	PushEvent((EventName)10, food, g_EmptySprite);
	DataValue taste;
	GetPersonality()->GetSpriteAttitude(37, taste);
	int favourite = taste.PickState();
	if (food->GetAdjValue((EAdj)7) == 0 && favourite == 3 || food->GetAdjValue((EAdj)7) == 1 && favourite == 4
		|| food->GetAdjValue((EAdj)7) == 2 && favourite == 5 || food->GetAdjValue((EAdj)7) == 3 && favourite == 6
		|| food->GetAdjValue((EAdj)7) == 7 && favourite == 7)
		m_internals.m_0031 = true;
}

void PetSprite::PetJustAteSomething(AlpoSprite *food)
{
	int heat = food->GetAdjValue((EAdj)17);
	if (GetIsAtBreedableAge() && heat > 0) {
		if (GetPetBiorhythm2(this, (PetBiorhythm)6) < 50)
			m_petzInfo->m_biorhythms[6].Increment(heat);
		MapAndPlayPetSound((PetSoundType)1);
	}
	if (food->GetAdjValue((EAdj)7) == 6) {
		m_petzInfo->m_biorhythms[4].Increment(10);
		m_internals.m_0124 = food;
	} else {
		int filling = MapTraitToRange((BehaviorTrait)15, 3, 6);
		m_petzInfo->m_biorhythms[1].Increment(filling);
		int fat = food->GetAdjValue((EAdj)13);
		int weight = fat / MapTraitToRange((BehaviorTrait)15, 50, 20);
		if (fat > 0 && weight == 0 && percentChance(25))
			weight = 1;
		m_petzInfo->m_biorhythms[2].Increment(weight);
		m_petzInfo->m_0038 = XTimestamp();
	}
}

bool PetSprite::MeetFoodFinickinessRequirement(AlpoSprite *food)
{
	if (!food)
		return false;
	int flavor = food->GetAdjValue((EAdj)7);
	DataValue liking;
	GetPersonality()->GetSpriteAttitude(7, liking);
	bool isLiked = liking.HasState(flavor);
	DataValue value;
	GetPersonality()->GetSpriteAttitude(40, value);
	bool isTooPlain = flavor == 1 && food->GetAdjValue((EAdj)2) == 5 && GetTraitValue2(this, (BehaviorTrait)16) == 0
		&& (GetTraitValue2(this, (BehaviorTrait)2) < 50 || GetTraitValue2(this, (BehaviorTrait)9) > 0);
	bool isTooOdd = flavor == 7 && (GetTraitValue2(this, (BehaviorTrait)10) > 90 || GetTraitValue2(this, (BehaviorTrait)0) > 80);
	if (!isLiked && (isTooPlain || isTooOdd))
		return false;
	if (flavor != 14 && flavor != 6 && !isLiked && GetPetBiorhythm2(this, (PetBiorhythm)1) > value.Center()) {
		GetPersonality()->GetSpriteAttitude(39, value);
		switch (value.PickState()) {
		case 1:
			return false;
		case 3: {
			pfvector<AlpoSprite *, const char *> sprites(0);
			AdjMatch match(eMatchAll);
			match.Append((EAdj)8, eTestAtLeast, 75);
			match.Append((EAdj)23, eTestAtLeast, 75);
			int n = GetAlpoList(sprites, match, 0);
			bool isNear = false;
			XTPoint<int> here = GetSpriteLocation1(food);
			for (int i = 0; i < n; i++) {
				XTRect<int, long> rect = GetSpriteDrawRect1(sprites[i]);
				rect.Shrink(20, 0);
				if (here.x >= rect.left && here.x < rect.right && here.y >= rect.top && here.y < rect.bottom)
					isNear = true;
			}
			return isNear;
		}
		case 4:
			return GetPetBiorhythm2(this, (PetBiorhythm)4) > 0;
		case 2:
			return food->GetAdjValue((EAdj)14) > 0;
		}
	}
	return true;
}

AlpoSprite *PetSprite::FindSomethingToEat()
{
	AlpoSprite *food;
	if (GetPetBiorhythm2(this, (PetBiorhythm)1) < 50)
		food = MyGet1AlpoByAdj(false, 0, 12, eTestAtLeast, 50, 7, eTestNotEqual, 14, 7, eTestNotEqual, 6, -1);
	else
		food = MyGet1AlpoByAdj(false, 0, 12, eTestAtLeast, 50, 7, eTestNotEqual, 14, -1);
	if (!food) {
		if (GetPetBiorhythm2(this, (PetBiorhythm)1) < 50)
			food = MyGet1AlpoByAdj(true, 0, 12, eTestAtLeast, 50, 7, eTestNotEqual, 14, 7, eTestNotEqual, 6, 2, eTestNotEqual, 33, -1);
		else
			food = MyGet1AlpoByAdj(true, 0, 12, eTestAtLeast, 50, 7, eTestNotEqual, 14, 2, eTestNotEqual, 33, -1);
	}
	return food;
}
