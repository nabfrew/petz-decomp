// States of a pet that swats something, and what they need. The name of the file is guessed.
#include "PetzCommon.h"
#include <stdlib.h>
#include "XStruct.h"
#include "Sprites.h"
#include "Affinity.h"
#include "ShlGlobals.h"
#include "GoalManager.h"
#include "States.h"
#include "ScriptVerbs.h"
#include "PetzInfo.h"
#include "Area.h"
#include "Oberon.h"
#include "CursorSprite.h"
#include "XCursor.h"
#include "DxSound.h"
#include "Sprite_Case.h"

// The other one is known to be a character here. How the authors wrote this is not known.
#define Pet(P) ((PetSprite *)(AlpoSprite *)(P))

// guessed name
static inline int Distance(const XTPoint<int> &a, const XTPoint<int> &b)
{
	int x = a.x - b.x;
	int y = a.y - b.y;
	return _fround(sqrt((double)(x * x + y * y)));
}

StateSwatting::StateSwatting() : State(0x3e, 'DEF ')
{
}

StateSwatting::StateSwatting(const StateSwatting &other) : State(other)
{
}

void StateSwatting::Execute(CharacterSprite &sprite, bool isNew, bool isLeaving)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	if (isNew) {
		pet.m_activities.m_hasMissed = false;
		pet.m_4b7c = false;
		bool isHeld = pet.IsSpriteBeingHeldByCursor1(pet.m_other);
		if (PercentChance(50) && (pet.m_other == g_CursorSprite || isHeld))
			pet.LookAtUser();
		else
			pet.SetHeadTracking(true, pet.m_other, (HeadTrackMode)0, 2500, false);
		pet.m_activities.m_swatPaw = PercentChance(50) ? 0 : 1;
		pet.m_activities.m_swatHeight = (TargetHeight)0;
		pet.m_activities.m_swatStyle = 1;
		pet.m_4b78 = 0;
	}
	if (isLeaving)
		return;
	int result;
	if (pet.PopScript(&result))
		return;
	if (pet.IsCued((CueType)7)) {
		XTPoint<int> mine, others, way;
		FacingDirection facing;
		pet.GetOrientationInfo(pet.MapFromUBall((UBall)4), &mine, pet.m_other, &others, &facing, &way);
		pet.SetHeadTracking(true, pet.m_other, (HeadTrackMode)0, 2500, false);
		switch (facing) {
		case 0:
		case 1:
		case 2:
		case 3:
			bool isMissed;
			if (pet.IsSpriteInContainer1(pet.m_other)) {
				AlpoSprite *host = pet.m_other->GetHostSprite();
				isMissed = true;
				if (host) {
					XTPoint<int> paw = pet.GetBallPoint(pet.m_activities.m_swatPaw == 0 ? pet.MapFromUBall((UBall)6) : pet.MapFromUBall((UBall)7));
					isMissed = !host->GetDrawRect().Contains(paw);
				}
			} else
				isMissed = pet.GetSwatMissDistance() > 50;
			if (isMissed) {
				if (!pet.m_activities.m_hasMissed) {
					pet.m_activities.m_hasMissed = true;
					pet.m_activities.m_swatPaw = pet.m_activities.m_swatPaw == 1 ? 0 : 1;
					if (PercentChance(25))
						pet.PushUAction((UAction)0x61);
					else if (PercentChance(25))
						pet.PushUAction((UAction)0x62);
				} else {
					pet.NewState((PetState)0x3f);
					return;
				}
			} else {
				pet.m_4b7c = true;
				bool isInShelf = pet.IsSpriteInShelf1(pet.m_other);
				bool isShelfSmall = isInShelf && pet.IsShelfMinimized0();
				bool isAtShelf = false;
				if (isInShelf && pet.IsShelfHere0()) {
					XTRect<int, long> rect = pet.GetDrawRect();
					XTRect<int, long> shelf = g_Case->GetDrawRect();
					isAtShelf = rect.DoesIsect(shelf) && shelf.bottom - rect.bottom > 10;
				}
				AlpoSprite *host = 0;
				bool isInHost = !isInShelf && pet.IsSpriteInContainer1(pet.m_other) && !pet.m_other->GetRooted();
				if (isInHost)
					host = pet.m_other->GetHostSprite();
				int angle = NormalizeAngleFunc(pet.m_activities.m_swatPaw == 0 ? pet.GetSpriteRotation1(&pet) + Random() % 50 : pet.GetSpriteRotation1(&pet) - Random() % 50);
				XTPoint<int> v;
				if (pet.m_other == g_CursorSprite && g_CursorSprite->m_3cc4 < 5880) {
					v = pet.GetSpriteLocation1(pet.m_other);
					ProjectPoint(&v, angle, 50);
					XCursor::theirCursor->SetCursorPosition(v);
				} else {
					if (isInShelf)
						angle = -angle;
					v.x = v.y = 0;
					if (isShelfSmall || isAtShelf) {
						ProjectPoint(&v, angle, 25);
						g_Case->SetVelocity(v);
						g_Case->PlaySoundIndex(Rand(7) + 5, false, 100, 0, 0);
					} else {
						bool isMoved = true;
						if (isInShelf && pet.m_other != g_Case || isInHost) {
							XTPoint<int> push;
							push.x = 0;
							push.y = 0;
							ProjectPoint(&push, angle, 10);
							if (isInShelf) {
								g_Case->SetVelocity(push);
								g_Case->PlaySoundIndex(Rand(7) + 5, false, 100, 0, 0);
							} else if (isInHost) {
								host->SetVelocity(push);
								host->SetUsed(&pet);
							}
							int goal = pet.m_goalManager->GetActiveGoalToken()->m_index;
							if (goal != 0x67 && goal != 0x2a && goal != 0x3e)
								isMoved = PercentChance(50);
						}
						if (isMoved && pet.m_other->GetAdjValue((EAdj)0) == 6) {
							if (!isInShelf && !isInHost) {
								int length = 100 - pet.m_other->GetAdjValue((EAdj)8) / 2;
								ProjectPoint(&v, angle, length);
							} else {
								g_Oberon.MoveAlpoToHere(*pet.m_other, -1);
								ProjectPoint(&v, angle, 10);
							}
							if (!pet.m_other->GetRooted() && !isInShelf)
								pet.m_other->SetVelocity(v);
							else if (isInShelf)
								pet.m_other->SpurtFromShelf(30, Rand(256) - 128);
							pet.m_other->SetUsed(&pet);
							if (pet.m_other->GetAdjValue((EAdj)2) == 32)
								pet.m_other->PlayFoleySound((EFoleySound)1, (EFlavor)-1);
							dprintf("### SWATTED TARGET %d to angle %d vector %d,%d pet %d ###", pet.m_other->GetID(), angle, v.x, v.y, pet.GetSpriteRotation1(&pet));
							if (isInShelf) {
								pet.m_goalManager->SetPlanStepStatus((PlanStatus)3);
								return;
							}
						}
					}
				}
				if (pet.m_4b7c && PercentChance(75)) {
					pet.m_goalManager->SetPlanStepStatus((PlanStatus)3);
					return;
				}
				pet.NewState((PetState)0x3e);
				return;
			}
		}
	}
	if (result & 1) {
		TargetHeight height = pet.GetTargetHeight(pet.m_other, pet.MapFromUBall((UBall)4));
		int left = -1;
		int right = -1;
		if (pet.AmICatlike()) {
			if (!g_ShlGlobals->m_30 && (height == 8 || height == 6))
				height = (TargetHeight)7;
			switch (height) {
			case 8:
				left = 0x5e;
				right = 0x5f;
				if (pet.m_activities.m_swatHeight == 8) {
					int chance = MapValue(10, 60, 100 - pet.m_petzInfo->m_biorhythms[8].GetVal());
					if (PercentChance(chance)) {
						pet.PushCatAction(0x135);
						if (PercentChance(75)) {
							pet.m_goalManager->SetPlanStepStatus((PlanStatus)4);
							return;
						}
						pet.NewState((PetState)0x3e);
						return;
					}
				}
				break;
			case 7:
				if (PercentChance(pet.m_petzInfo->m_biorhythms[8].GetVal() / 4))
					left = right = 0x225;
				else {
					left = 0xf3;
					right = 0xf4;
				}
				break;
			case 6:
				left = 0x53;
				right = 0x58;
				pet.m_activities.m_swatStyle = 2;
				break;
			case 4:
				left = right = 0x62;
				break;
			case 5:
				left = right = 0x65;
				break;
			case 3:
				left = pet.m_activities.m_swatStyle == 1 ? 0x4a : 0x52;
				right = pet.m_activities.m_swatStyle == 1 ? 0x4e : 0x57;
				break;
			case 2:
				left = pet.m_activities.m_swatStyle == 1 ? 0x4b : 0x54;
				right = pet.m_activities.m_swatStyle == 1 ? 0x4f : 0x59;
				break;
			case 1:
				left = 0x5b;
				right = 0x5c;
				break;
			}
		} else {
			if (!g_ShlGlobals->m_30)
				height = (TargetHeight)3;
			switch (height) {
			case 3:
			case 4:
			case 5:
			case 6:
			case 7:
			case 8:
				left = 0x239;
				right = 0x23c;
				break;
			case 1:
			case 2:
				left = 0x137;
				right = 0x138;
				break;
			}
		}
		int action = pet.m_activities.m_swatPaw == 0 ? left : right;
		if (PercentChance(75))
			pet.MapAndPlayPetSound((PetSoundType)0x1f);
		if (pet.AmICatlike())
			pet.PushCatAction(action);
		else
			pet.PushDogAction(action);
		pet.PetGetsTiredAndHungry(1, 1);
		if (height != pet.m_activities.m_swatHeight) {
			pet.m_activities.m_swatHeight = height;
			pet.m_activities.m_hasMissed = false;
		}
		if (pet.m_activities.m_swatHeight != 8)
			pet.m_4b78++;
		else
			pet.m_4b78 += 2;
		if (PercentChance(30) && g_ShlGlobals->m_30)
			pet.m_activities.m_swatPaw = PercentChance(50) ? 0 : 1;
		else if (PercentChance(20) && g_ShlGlobals->m_30)
			pet.m_activities.m_swatStyle = PercentChance(50) ? 1 : 2;
		if (pet.m_4b78 > pet.m_petzInfo->m_biorhythms[0].GetVal() / 20 && PercentChance(50) || pet.IsThisAMouse(pet.m_other) && Pet(pet.m_other)->GetCurState() == 1) {
			pet.NewState((PetState)0x3f);
			return;
		}
		pet.PopScript(&result);
	}
}

StateMayEndSwatting::StateMayEndSwatting() : State(0x3f, 'DEF ')
{
}

StateMayEndSwatting::StateMayEndSwatting(const StateMayEndSwatting &other) : State(other)
{
}

void StateMayEndSwatting::Execute(CharacterSprite &sprite, bool isNew, bool isLeaving)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	if (isNew) {
		pet.m_4b78 = 0;
		pet.m_4b7c = pet.GetSwatMissDistance() < 50;
	}
	if (isLeaving)
		return;
	int result;
	if (pet.PopScript(&result))
		return;
	bool isMouseGone = pet.IsThisAMouse(pet.m_other) && Pet(pet.m_other)->GetCurState() == 1;
	if (pet.GetSwatMissDistance() < 50 && (!pet.m_4b7c || PercentChance(20)) && !isMouseGone) {
		pet.ResetStack((ResetType)1, 5);
		pet.SetHeadTracking(true, pet.m_other, (HeadTrackMode)0, 2500, false);
		pet.NewState((PetState)0x3e);
		return;
	}
	if (result & 1) {
		pet.m_4b78++;
		if (pet.m_4b78 > pet.m_petzInfo->m_biorhythms[0].GetVal() / 20) {
			if (pet.GetSwatMissDistance() <= 50 && !isMouseGone) {
				pet.SetHeadTracking(true, pet.m_other, (HeadTrackMode)0, 2500, false);
				pet.NewState((PetState)0x3e);
				return;
			}
			pet.m_goalManager->SetPlanStepStatus((PlanStatus)4);
			return;
		}
		if (pet.m_4b78 > 1 && PercentChance(25))
			pet.LookAtRandomPoint();
		if (pet.AmICatlike()) {
			switch (pet.m_activities.m_swatHeight) {
			case 7:
			case 8:
				pet.PushCatAction(0x3f);
				break;
			case 2:
			case 3:
			case 4:
			case 5:
			case 6: {
				int left = pet.m_activities.m_swatStyle == 1 ? (g_ShlGlobals->m_30 ? 0x125 : 0xd2) : PercentChance(50) ? 0x255 : 0x124;
				int right = pet.m_activities.m_swatStyle == 1 ? (g_ShlGlobals->m_30 ? 0x128 : 0xd2) : PercentChance(50) ? 0x256 : 0x127;
				pet.PushCatAction(pet.m_activities.m_swatPaw == 0 ? left : right);
				break;
			}
			case 1:
				pet.PushCatAction(0x16);
				break;
			}
		} else {
			switch (pet.m_activities.m_swatHeight) {
			case 1:
			case 2:
			case 3:
			case 4:
			case 5:
			case 6:
			case 7:
			case 8:
				pet.PushDogAction(pet.m_activities.m_swatPaw == 0 ? 0x368 : 0x369);
				break;
			}
		}
		pet.PopScript(&result);
	}
}

// how far the paw is from the target; 1000 if the shelf stands between
int PetSprite::GetSwatMissDistance()
{
	int left = MapFromUBall((UBall)6);
	int right = MapFromUBall((UBall)7);
	XTPoint<int> paw = GetBallPoint(m_activities.m_swatPaw == 0 ? left : right);
	XTPoint<int> target = GetSpriteLocation1(m_other);
	int distance = Distance(target, paw);
	if (GetSpriteDrawRect1(m_other).Contains(paw))
		distance = 0;
	if (IsShelfHere0() && GetIsBehind(*g_Case, true) && g_Case->GetDrawRect().Contains(paw))
		return 1000;
	return distance;
}

TargetHeight PetSprite::GetTargetHeight(AlpoSprite *target, int ball)
{
	XTPoint<int> mine, others, way;
	FacingDirection facing;
	GetOrientationInfo(ball, &mine, target, &others, &facing, &way);
	int height = -way.y;
	double size = m_internals.m_0000;
	if (height > (int)(size * 0.8))
		return (TargetHeight)8;
	if (height > (int)(size * 0.45))
		return (TargetHeight)7;
	if (height > (int)(size * 0.3))
		return (TargetHeight)6;
	if (height > (int)(size * 0.2)) {
		if (way.x > 0 && facing == 1)
			return (TargetHeight)4;
		if (way.x < -40 && facing == 1)
			return (TargetHeight)5;
		return (TargetHeight)3;
	}
	return height > (int)(size * -0.2) ? (TargetHeight)2 : (TargetHeight)1;
}
