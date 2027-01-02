// What a pet does in every frame beside its state: blinking, purring, pushing the carrying case, the slow changes of
// its biorhythms, and what petting, tugging and catnip begin. The name of the file is guessed.
#include "PetzCommon.h"
#include <stdlib.h>
#include "XStruct.h"
#include "Sprites.h"
#include "Affinity.h"
#include "ShlGlobals.h"
#include "GoalManager.h"
#include "Goal.h"
#include "EmotionManager.h"
#include "CursorSprite.h"
#include "BannerSprite.h"
#include "PetzInfo.h"
#include "VeterinaryInfo.h"
#include "Personality.h"
#include "DataValue.h"
#include "XBallz.h"
#include "DxSound.h"
#include "Area.h"
#include "Oberon.h"
#include "Sprite_Case.h"
#include "Sprite_Adpt.h"

void PetSprite::HandleMiscLayering()
{
	HandleBlinking();
	if (m_locomote.m_60 && !GetLayeredFramesRemaining(1))
		PushLayeredUAction(m_locomote.m_60, 1, 1);
	if (m_internals.m_purring && !GetLayeredFramesRemaining(0))
		PushLayeredUAction((UAction)(m_internals.m_purring == 1 ? 0x267 : 0x268), 1, 0);
	if (m_internals.m_0094 <= 0) {
		if (!GetLayeredFramesRemaining(0) && percentChance(25) && m_internals.m_007c != 100 && !AreWeAsleep()) {
			if (percentChance(50) && (GetAdjValue((EAdj)1) || g_ShlGlobals->m_30))
				PushLayeredUAction((UAction)0x20b, 1, 0);
			else if (!m_nextBallState.m_head.m_tilt)
				PushLayeredUAction((UAction)0x20c, 1, 2);
		}
		m_internals.m_0094 = Rand(200) + 60;
	} else
		m_internals.m_0094--;
	if (m_recentFlags.m_0004) {
		PushLayeredUAction((UAction)0x263, rand2(1, 2), 0);
		PushLayeredUAction((UAction)0x264, 1, 0);
		m_recentFlags.m_0004 = false;
	}
}

void PetSprite::HandleBlinking()
{
	if (m_internals.m_002c <= 0) {
		if (m_internals.m_0030) {
			m_nextBallState.m_eyelidRight = m_nextBallState.m_eyelidLeft = m_internals.m_0034;
			m_internals.m_002c = Rand(100) + 30;
			m_internals.m_0030 = false;
			if (m_internals.m_0031 && g_ShlGlobals->m_30 && !AreWeAsleep()) {
				MapAndPlayPetSound((PetSoundType)10);
				if (percentChance(50))
					m_internals.m_002c *= 2;
				if (percentChance(5))
					m_internals.m_0031 = false;
			} else if ((m_petzInfo->m_biorhythms[1].GetVal() >= 98 || m_petzInfo->m_biorhythms[2].GetVal() >= 90) && percentChance(10))
				MapAndPlayPetSound((PetSoundType)4);
		} else {
			m_internals.m_0034 = m_nextBallState.m_eyelidLeft;
			m_nextBallState.m_eyelidRight = m_nextBallState.m_eyelidLeft = 100;
			m_internals.m_002c = Rand(2) + 2;
			m_internals.m_0030 = true;
		}
	} else
		m_internals.m_002c--;
}

void PetSprite::HandleMiscEnvironment()
{
	if (m_3b70 == -30000 && !m_internals.m_00f4 && IsShelfHere0() && !AmIOverlappingWithSprite1(g_Case))
		m_3b70 = 50;
	if (m_recentFlags.m_0008) {
		PushEvent((EventName)0x17, g_EmptySprite, g_EmptySprite);
		m_recentFlags.m_0008 = false;
	}
}

void PetSprite::HandleCaseZSort()
{
	m_recentFlags.m_0018 = 0;
	XTPoint<int> hand = GetHandBorderPoint();
	bool isHeld = IsSpriteBeingHeldByCursor1(g_Case);
	if (isHeld)
		m_recentFlags.m_0020 = 0;
	if (IsShelfHere0() && m_recentFlags.m_0014 && !isHeld && !IsSaverOn() && !m_internals.m_isBehindPetDoor
		&& m_state != 0x10 && m_state != 0xd && m_state != 9 && m_state != 0xa && m_state != 0x2c && m_state != 0x2f && m_state != 0x30
		&& !(m_state == 0x41 && GetGrabbing()) && !GetHostSprite()) {
		XTRect<int, long> rect = g_Case->GetDrawRect();
		bool isBeside = hand.x > rect.left - 25 && hand.x < rect.right + 25;
		bool isFromAbove = hand.y >= rect.bottom - 2 && m_hand.y <= rect.bottom + 2;
		bool isFromBelow = hand.y <= rect.bottom + 2 && m_hand.y >= rect.bottom - 2;
		bool isNear = isBeside && (isFromAbove || isFromBelow);
		if (!m_recentFlags.m_0020 && !isNear) {
			if (m_push.x || m_push.y)
				g_Case->SetVelocity(m_push);
			m_push.x = 0;
			m_push.y = 0;
			m_3e04 = 0;
		} else {
			if (isNear) {
				m_recentFlags.m_0018 = isFromBelow ? 1 : 2;
				if (!m_recentFlags.m_0020)
					m_recentFlags.m_0020 = m_recentFlags.m_0018;
			}
			int angle = GetSpriteRotation1(this);
			int strength;
			if (GetIsNewborn() || GetIsInfant())
				strength = 0;
			else if (percentChance(25))
				strength = 1;
			else
				strength = GetPetBiorhythm2(this, (PetBiorhythm)8) / 50;
			if (rect.bottom - g_Oberon.m_0004->GetHorizonAt(rect.GetCenter()) < 75)
				strength = 0;
			int maxX = Min(strength, Abs(m_push.x) + 1);
			int maxY = Min(strength, Abs(m_push.y) + 1);
			int dx = hand.x - m_hand.x;
			if (dx > maxX)
				dx = maxX;
			else if (dx < -maxX)
				dx = -maxX;
			int dy = hand.y - m_hand.y;
			if (dy > maxY)
				dy = maxY;
			else if (dy < -maxY)
				dy = -maxY;
			if (dy > 0 && m_recentFlags.m_0020 == 1 || dy < 0 && m_recentFlags.m_0020 == 2)
				dy = 0;
			bool isRight = angle > 0;
			if (dx > 0 && isRight || dx < 0 && !isRight)
				dx = 0;
			XTPoint<int> p = g_Case->GetDrawPoint();
			p.x += dx;
			p.y += dy;
			g_Case->SetDrawPoint(p);
			g_Case->FixRects(false);
			if ((dx > 0 || dy > 0) && g_ShlGlobals->m_360 % 5 == 0)
				PlaySoundIndex(Rand(7) + (AmICatlike() ? 0x132 : 0x165), false, 90, 0, 0);
			SetHandBorderPoint(hand, dx, dy);
			m_push.x = dx;
			m_push.y = dy;
		}
		rect = g_Case->GetDrawRect();
		bool isOver = rect.DoesIsect(GetDrawRect());
		bool isClose = isNear ? true : isOver;
		if (!isOver)
			m_recentFlags.m_0020 = 0;
		if (isClose) {
			bool isBehind;
			if (m_recentFlags.m_0020 == 2)
				isBehind = true;
			else if (m_recentFlags.m_0020 == 1)
				isBehind = false;
			else {
				hand = GetHandBorderPoint();
				isBehind = hand.y < rect.bottom;
			}
			if (isBehind)
				SetDepth(g_Case, 0);
			else
				SetDepth(g_Case, 3);
			m_3b7c = true;
		}
	}
	m_hand = GetHandBorderPoint();
	m_3df4 = GetDrawPoint();
}

XTPoint<int> PetSprite::GetHandBorderPoint()
{
	bool isAway = !IsSpriteJuxtaposedWithShelf1(this, false);
	XTPoint<int> left = !isAway && GetIfPawIsInAir((EBFF)8) ? GetBallPoint(MapFromUBall((UBall)8)) : GetBallPoint(MapFromUBall((UBall)6));
	XTPoint<int> right = !isAway && GetIfPawIsInAir((EBFF)16) ? GetBallPoint(MapFromUBall((UBall)9)) : GetBallPoint(MapFromUBall((UBall)7));
	int angle = GetSpriteRotation1(this);
	if (angle >= -64 && angle <= 64)
		return left.y > right.y ? left : right;
	return left.y < right.y ? left : right;
}

void PetSprite::SetHandBorderPoint(XTPoint<int> point, int dx, int dy)
{
	XTRect<int, long> rect = g_Case->GetDrawRect();
	XTPoint<int> p = GetDrawPoint();
	int distance = rect.bottom - point.y;
	bool isBehind = m_recentFlags.m_0020 == 2 && distance > 0 && Abs(GetSpriteRotation1(this)) > 96;
	bool isInFront = m_recentFlags.m_0020 == 1 && distance < 0 && Abs(GetSpriteRotation1(this)) < 32;
	if (!isBehind && !isInFront) {
		p.y += distance;
		SetDrawPoint(p);
	}
}

void PetSprite::HandleBiorhythms()
{
	for (int i = 0; i < 9; i++)
		m_petzInfo->m_biorhythms[i].Update();
	m_personality->RelaxAssociations();
	m_internals.m_0038++;
	if (m_internals.m_0038 >= 0x127500) {
		m_internals.m_0038 = 0;
		m_petzInfo->m_biorhythms[8].Increment(6);
	}
	if (m_petzInfo->m_biorhythms[8].GetVal() != m_internals.m_0040) {
		m_internals.m_0040 = m_petzInfo->m_biorhythms[8].GetVal();
		UpdateLinezFileStuff();
	}
	if (m_internals.m_0038 % 2520 == 0) {
		pfvector<XTSmartPtr<CharacterSprite *>, const char *> others(0);
		int count = GetOtherPetSprites(others, (EChrz)-1);
		for (int i = 0; i < count; i++)
			ModifyCourtshipStage((PetSprite *)(CharacterSprite *)others[i], false);
	} else if (m_internals.m_0038 % 1680 == 0) {
		pfvector<XTSmartPtr<CharacterSprite *>, const char *> others(0);
		int count = GetOtherPetSprites(others, (EChrz)-1);
		for (int i = 0; i < count; i++)
			ModifyCourtshipStage((PetSprite *)(CharacterSprite *)others[i], true);
	}
	int weight = m_petzInfo->m_biorhythms[2].GetVal();
	if (weight != m_internals.m_0044) {
		m_internals.m_0044 = weight;
		int high = MapTraitToRange((BehaviorTrait)15, 70, 80);
		int low = MapTraitToRange((BehaviorTrait)15, 10, 30);
		int fatness;
		if (weight > high)
			fatness = 50 - (int)((double)(weight - high) / (100 - high) * -50.0);
		else if (weight < low)
			fatness = 50 - (int)((double)(low - weight) / low * 50.0);
		else
			fatness = 50;
		m_ballz->SetFatness(fatness, false);
	}
	if (m_internals.m_003c > 0) {
		m_internals.m_003c--;
		return;
	}
	if (!GetActiveGoal() || !GetActiveGoal()->IsBusy()) {
		m_internals.m_003c = 140;
		m_goalManager->SearchAndAddGoal((GoalSearchContext)1, (EventName)-1, g_EmptySprite, g_EmptySprite, false);
		if (percentChance(IsSaverOn() ? 25 : 15))
			GenerateNewGoal();
		m_activities.m_isGoingToSleep = false;
		if (percentChance(1) && percentChance(30))
			m_internals.m_0031 = true;
		if (!g_ShlGlobals->m_shellMode && percentChance(5))
			PushEvent((EventName)0x33, g_EmptySprite, g_CursorSprite);
		if (GetPetBiorhythm2(this, (PetBiorhythm)2) > 90 || GetPetBiorhythm2(this, (PetBiorhythm)1) > 95) {
			DecrementTraitValue3(this, (BehaviorTrait)0, 25);
			DecrementTraitValue3(this, (BehaviorTrait)2, 25);
			IncrementTraitValue3(this, (BehaviorTrait)1, 25);
		}
		if (GetPetBiorhythm2(this, (PetBiorhythm)2) < 10 || GetPetBiorhythm2(this, (PetBiorhythm)1) < 10) {
			IncrementTraitValue3(this, (BehaviorTrait)0, 3);
			IncrementTraitValue3(this, (BehaviorTrait)2, 3);
			DecrementTraitValue3(this, (BehaviorTrait)1, 3);
		}
		if (GetTraitValue2(this, (BehaviorTrait)11) == 100) {
			m_petzInfo->m_biorhythms[5].SetVal(100);
			m_petzInfo->m_biorhythms[3].SetVal(100);
			InfectOthers(true);
		}
	}
}

void PetSprite::HandleUserTugging()
{
	if (!m_activities.m_002c) {
		AlpoSprite *toy = (AlpoSprite *)GetControlSprite();
		if (toy && !IsThisAPet(toy) && g_ShlGlobals->m_2da[0] && !g_ShlGlobals->m_2da[1]) {
			XTPoint<int> cursor = GetSpriteLocation1(g_CursorSprite);
			XTRect<int, long> rect = GetSpriteDrawRect1(toy);
			if (rect.Contains(cursor)) {
				bool isInBasket = false;
				AlpoSprite *host = GetHostSprite();
				if (host)
					isInBasket = host->IsBasketLike();
				bool isUnwilling = percentChance(MapTraitToRange((BehaviorTrait)2, 80, 0)) && percentChance(MapTraitToRange((BehaviorTrait)4, 100, 0));
				int heldWith = m_3310;
				if (heldWith == MapFromUBall((UBall)3) && g_ShlGlobals->m_30 && GetAdjValue((EAdj)1) && !isInBasket && !isUnwilling) {
					m_activities.m_002c = true;
					m_other = g_CursorSprite;
					ResetStack((ResetType)1, 5);
					NewState((PetState)0x3b);
				} else {
					DetachSprites(-1, 666);
					toy->AttachedToGrabbing();
					MapAndPlayPetSound((PetSoundType)9);
				}
			}
		}
	} else if (m_goalManager->GetCurrentGoalOf(-1, 0, 0, 100))
		CleanUpAfterTugging(false);
}

void PetSprite::HandlePetting()
{
	bool isCaught = false;
	if (!m_activities.m_002c && m_goalManager->IsProcessing() && m_state != 0x41) {
		if (!AmIPetting() && !m_activities.m_isGoingToSleep && !m_activities.m_013c) {
			XTRect<int, long> rect = !g_ShlGlobals->m_shellMode ? g_Adpt->GetDrawRect() : g_Case->GetDrawRect();
			XTPoint<int> location = GetSpriteLocation1(this);
			bool isOver = rect.Contains(location);
			if (!m_recentFlags.m_000a && WhichBallBeingPet() != MapFromUBall((UBall)0) && (m_3b70 != -30000 || !isOver)) {
				bool isTraining = m_goalManager->GetCurrentGoalOf(-1, 0, 0, 100) != 0;
				isCaught = m_state == 0x30;
				AlpoSprite *held = s_UserGrab;
				bool isBusy;
				if (!held)
					isBusy = m_state == 0x43 || m_state == 0x3d;
				else
					isBusy = held->GetAdjValue((EAdj)2) != 6;
				for (int i = 0; i < 3; i++) {
					m_activities.m_balls[i] = MapFromUBall((UBall)0);
					m_activities.m_fuzz[i] = 0;
				}
				AlpoSprite *host = GetHostSprite();
				if (!isBusy && host && host->GetIsAlpo() && host->IsBasketLike()) {
					ResetStack((ResetType)0, 5);
					m_activities.m_013c = true;
					return;
				}
				if (!isTraining && !isCaught && !isBusy) {
					if (!held)
						held = g_EmptySprite;
					HandleRewarded(held, g_CursorSprite, false, true);
					GotPlayedWith();
					DataValue attitude;
					GetPersonality()->GetSpriteAttitude(0x25, attitude);
					if (attitude.PickState() == 1 && percentChance(75))
						m_internals.m_0031 = true;
					int heldWith = m_3310;
					if (heldWith != MapFromUBall((UBall)3))
						DetachSprites(-1, 666);
					m_activities.m_0135 = false;
					InitPettingModes();
					m_activities.m_0136 = false;
					m_activities.m_region = (PettingRegion)6;
					m_4ba0 = 0;
					BannerAble::s_BEvent = g_BannerSprite->m_banners[0];
					if (GetIsNewborn())
						ILoveYouMom((PetGoalName)0x23);
					PettingRegion region = WhichRegionBeingPet();
					ResetStack((ResetType)1, 5);
					PetRegionSwitch(region);
					return;
				}
			}
		}
		if (AmIPetting() || m_activities.m_013c || isCaught) {
			if (m_goalManager->GetCurrentGoalOf(-1, 0, 0, 100) && !m_activities.m_013c && !isCaught) {
				CleanUpAfterPetting();
				return;
			}
			if (!s_UserGrab || s_UserGrab->GetAdjValue((EAdj)2) == 6) {
				UpdatePettingCursor();
				UpdatePettingFuzz();
			}
		}
	}
}

void PetSprite::HandleSpriteDestroyed(AlpoSprite *sprite, short)
{
	m_goalManager->DeleteAllGoalsWithSprite(sprite, true);
	m_emotionManager->DeleteAllEmotionsWithSprite(sprite);
	if (m_internals.m_0134.m_0998 == sprite) {
		m_internals.m_0134.m_0998 = 0;
		StopAnySocialDiversion();
	}
	if (m_internals.m_0134.m_0988 == sprite)
		StopAnySocialDiversion();
	if (m_3378 == sprite)
		LookForward();
	if (m_internals.m_0124 == sprite)
		m_internals.m_0124 = 0;
}

void PetSprite::HandleCatnipped(bool isQuiet)
{
	m_petzInfo->m_5bb78->Record('CATN', GetPetBiorhythm2(this, (PetBiorhythm)4), 60);
	if (m_internals.m_0124)
		m_internals.m_0124->PlayFoleySound((EFoleySound)5, (EFlavor)-1);
	DataValue attitude;
	GetPersonality()->GetSpriteAttitude(0x26, attitude);
	int state = attitude.PickState();
	switch (state) {
	case 1:
		m_internals.m_0031 = true;
		break;
	case 2:
		m_goalManager->DeleteAllGoalsBeyondIndex(-1, false);
		SetPetBiorhythm3(this, (PetBiorhythm)0, 0);
		m_goalManager->AddGoal(GoalToken(0x57, 99, g_EmptySprite, g_EmptySprite, 1, 1, 0));
		break;
	case 3:
		m_goalManager->DeleteAllGoalsBeyondIndex(-1, false);
		SetPetBiorhythm3(this, (PetBiorhythm)3, 100);
		SetPetBiorhythm3(this, (PetBiorhythm)0, 25);
		DetachSprites(-1, 666);
		m_goalManager->AddGoal(GoalToken(0x19, 99, g_EmptySprite, g_EmptySprite, 0x198, 0, 0));
		isQuiet = true;
		break;
	case 4:
		IncrementTraitValue3(this, (BehaviorTrait)4, 100);
		m_goalManager->AddGoal(GoalToken(0x3e, 99, g_EmptySprite, g_EmptySprite, -1, -1, -1));
		isQuiet = true;
		break;
	case 5:
		SetPetBiorhythm3(this, (PetBiorhythm)5, 100);
		break;
	case 6:
		m_goalManager->AddGoal(GoalToken(0x2f, 99, g_EmptySprite, g_EmptySprite, -1, -1, -1));
		isQuiet = true;
		break;
	}
	if (!isQuiet)
		m_goalManager->AddGoal(GoalToken(0x19, 99, g_EmptySprite, g_EmptySprite, 0x12e, 0, -1));
}
