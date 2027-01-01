// What a pet can be told to do: each notes what it needs and goes into the state. The number at the end
// of a name is the count of the parameters. The name of the file is not known.
#include "PetzCommon.h"
#include <stdlib.h>
#include "XStruct.h"
#include "Sprites.h"
#include "ShlGlobals.h"
#include "GoalManager.h"
#include "Goal.h"

void PetSprite::BeContactedBySprite4(AlpoSprite *other, int how, UAction action, bool flag)
{
	m_other = other;
	m_action = action;
	m_3c94 = how;
	m_3c98 = flag;
	ResetStack((ResetType)0, 5);
	NewState((PetState)71);
}

void PetSprite::BeOnLedge1(const XTSmartPtr<Ledge *> &ledge)
{
	m_other = 0;
	m_activities.m_onLedge = XTSmartPtr<Ledge *>(ledge);
	ResetStack((ResetType)0, 5);
	NewState((PetState)48);
}

void PetSprite::BePaintedBySprite1(AlpoSprite *other)
{
	m_other = other;
	ResetStack((ResetType)0, 5);
	NewState((PetState)66);
}

void PetSprite::BeSprayedBySprite3(AlpoSprite *other, UAction action, bool flag)
{
	m_other = other;
	m_action = action;
	m_4b98 = flag;
	NewState((PetState)64);
}

void PetSprite::BlendDockToSprite1(AlpoSprite *other)
{
	m_other = other;
	ResetStack((ResetType)1, 5);
	NewState((PetState)18);
}

void PetSprite::BounceContactDockToSprite2(AlpoSprite *other, UAction action)
{
	m_other = other;
	m_action = action;
	ResetStack((ResetType)0, 5);
	NewState((PetState)21);
}

void PetSprite::BounceDockToSprite2(AlpoSprite *other, int how)
{
	m_other = other;
	m_second = other;
	ResetStack((ResetType)0, 5);
	m_3c84 = how;
	NewState((PetState)19);
}

void PetSprite::BounceDockToSpriteHeldBySprite2(AlpoSprite *other, AlpoSprite *holder)
{
	m_other = other;
	m_second = holder;
	ResetStack((ResetType)0, 5);
	NewState((PetState)19);
}

void PetSprite::BounceToRotation1(int angle)
{
	m_3cd4 = angle;
	ResetStack((ResetType)0, 5);
	NewState((PetState)23);
}

void PetSprite::CarryPetDockToPet1(AlpoSprite *other)
{
	m_other = other;
	ResetStack((ResetType)0, 5);
	NewState((PetState)22);
}

void PetSprite::CatFight2(AlpoSprite *other, bool flag)
{
	m_other = other;
	m_4b7c = false;
	ResetStack((ResetType)0, 5);
	NewState(flag ? (PetState)82 : (PetState)83);
}

void PetSprite::CatMoment0()
{
	ResetStack((ResetType)0, 5);
	NewState((PetState)51);
}

void PetSprite::CatStalkSprite1(AlpoSprite *other)
{
	m_other = other;
	ResetStack((ResetType)0, 5);
	NewState((PetState)31);
}

void PetSprite::Conceive2(UAction action, AlpoSprite *other)
{
	m_second = other;
	m_action = action;
	ResetStack((ResetType)0, 5);
	NewState((PetState)72);
}

void PetSprite::CrawlToSprite1(AlpoSprite *other)
{
	m_locomote.m_goTo = other;
	m_second = other;
	ResetStack((ResetType)0, 5);
	NewState((PetState)5);
}

void PetSprite::DropSprite2(UAction action, AlpoSprite *other)
{
	ResetStack((ResetType)0, 5);
	m_action = action;
	m_second = other;
	NewState((PetState)25);
}

void PetSprite::EatCapturedSprite0()
{
	ResetStack((ResetType)0, 5);
	NewState((PetState)36);
}

void PetSprite::EatDrinkFromBowl1(AlpoSprite *other)
{
	m_other = other;
	ResetStack((ResetType)0, 5);
	NewState((PetState)37);
}

void PetSprite::EatFromHand0()
{
	ResetStack((ResetType)0, 5);
	NewState((PetState)38);
}

void PetSprite::EnterPetDoor0()
{
	ResetStack((ResetType)0, 5);
	NewState((PetState)13);
}

void PetSprite::EyeTrackSprite1(AlpoSprite *other)
{
	SetHeadTracking(true, other, (HeadTrackMode)0, 2500, true);
}

void PetSprite::GimmeSpace0()
{
	ResetStack((ResetType)0, 5);
	NewState((PetState)11);
}

void PetSprite::InBasket3(AlpoSprite *other, bool sleep, bool flag)
{
	GoalToken *goal = m_goalManager->GetActiveGoalToken();
	goal->m_38 = 100;
	m_goalManager->PrintOutGoals();
	m_other = other;
	ResetStack((ResetType)0, 5);

	if (!flag) {
		if (sleep) {
			NewState((PetState)0x27);
			return;
		}
		if (m_internals.m_0080 == 1) {
			NewState((PetState)0x28);
			return;
		}
	}
	NewState((PetState)0x29);
}

void PetSprite::JumpToCeiling1(AlpoSprite *other)
{
	m_other = other;
	ResetStack((ResetType)0, 5);
	NewState((PetState)50);
}

void PetSprite::JumpToClosestEdgeAndClimb0()
{
	m_activities.m_edge = PutUtilityAtClosestEdge();
	m_4b98 = true;
	ResetStack((ResetType)0, 5);
	NewState((PetState)43);
}

void PetSprite::JumpToEdgeAndClimb2(EdgeName edge, bool flag)
{
	PutUtilityAtJumpOnEdge(XTSmartPtr<Ledge *>(), edge);
	m_activities.m_edge = edge;
	m_4b98 = flag;
	ResetStack((ResetType)0, 5);
	NewState((PetState)43);
}

void PetSprite::JumpOnAndRideSprite1(AlpoSprite *other)
{
	m_other = other;
	ResetStack((ResetType)0, 5);
	NewState((PetState)28);
}

void PetSprite::JumpToLedge2(const XTSmartPtr<Ledge *> &ledge, EdgeName edge)
{
	m_other = 0;
	m_activities.m_onLedge = XTSmartPtr<Ledge *>(ledge);
	PutUtilityAtJumpOnEdge(m_activities.m_onLedge, edge);
	m_activities.m_edge = edge;
	m_4b98 = false;
	ResetStack((ResetType)0, 5);
	NewState((PetState)43);
}

void PetSprite::LeanOnLedge2(const XTSmartPtr<Ledge *> &, AlpoSprite *other)
{
	m_other = other;
	ResetStack((ResetType)0, 5);
	NewState((PetState)29);
}

void PetSprite::LocomoteToPoint2(int x, int y)
{
	m_3ccc.x = x;
	m_3ccc.y = y;
	m_locomote.m_goTo = 0;
	ResetStack((ResetType)0, 5);
	NewState((PetState)3);
}

void PetSprite::LocomoteToSprite1(AlpoSprite *other)
{
	m_locomote.m_goTo = other;
	ResetStack((ResetType)0, 5);
	NewState((PetState)3);
}

void PetSprite::LookAroundAtToys1(UAction action)
{
	m_action = action;
	ResetStack((ResetType)0, 5);
	NewState((PetState)35);
}

void PetSprite::LookAtSprite1(AlpoSprite *other)
{
	SetHeadTracking(true, other, (HeadTrackMode)0, 2500, false);
}

void PetSprite::LookAtUserEarCock()
{
	m_303c = 4;
	SetHeadTracking(false, 0, (HeadTrackMode)0, 2500, false);
	int turn = (percentChance(50) ? 1 : -1) * rand2(10, 20);
	int nod = rand2(0, 15);
	int tilt = (percentChance(50) ? 1 : -1) * rand2(5, 22);
	m_fudgers[3].SetAimTarget(NormalizeAngleFunc(turn - m_nextBallState.m_rotation.m_angle));
	m_fudgers[4].SetAimTarget(nod);
	m_fudgers[5].SetAimTarget(tilt);
	m_nextBallState.m_0088 = 2;
	m_nextBallState.m_eyeGrow = 0;
}

void PetSprite::MountSprite1(AlpoSprite *other)
{
	m_other = other;
	ResetStack((ResetType)0, 5);
	NewState((PetState)69);
}

void PetSprite::NipAtPet2(AlpoSprite *other, bool flag)
{
	m_other = other;
	m_4b7c = false;
	ResetStack((ResetType)0, 5);
	NewState(flag ? (PetState)76 : (PetState)77);
}

void PetSprite::PickUpSprite4(AlpoSprite *other, UAction action, AlpoSprite *second, bool flag)
{
	m_other = other;
	m_second = second;
	m_action = action;
	m_4b98 = flag;
	ResetStack((ResetType)0, 5);
	NewState((PetState)24);
}

void PetSprite::PlayCatAction4(int action, bool flag, AlpoSprite *other, AlpoSprite *second)
{
	m_4b98 = flag;
	ResetStack((ResetType)0, 5);
	m_action = (UAction)0;
	m_other = other;
	m_second = second;
	PushCatAction(action);
	NewState((PetState)1);
}

void PetSprite::PlayDogAction4(int action, bool flag, AlpoSprite *other, AlpoSprite *second)
{
	m_4b98 = flag;
	ResetStack((ResetType)0, 5);
	m_action = (UAction)0;
	m_other = other;
	m_second = second;
	PushDogAction(action);
	NewState((PetState)1);
}

void PetSprite::PlayDogSleepWalkAction4(int action, bool flag, AlpoSprite *other, AlpoSprite *second)
{
	m_4b98 = flag;
	ResetStack((ResetType)0, 5);
	m_action = (UAction)0;
	m_other = other;
	m_second = second;
	PushDogAction(action);
	NewState((PetState)12);
}

void PetSprite::PlayUAction4(UAction action, bool flag, AlpoSprite *other, AlpoSprite *second, bool reset)
{
	m_action = action;
	m_other = other;
	m_second = second;
	m_4b98 = flag;
	if (reset)
		ResetStack((ResetType)0, 5);
	NewState((PetState)1);
}

void PetSprite::PlayMaltoUAction4(UAction from, UAction to, bool flag, AlpoSprite *second)
{
	m_internals.m_0074 = from;
	m_internals.m_0078 = to;
	m_second = second;
	m_4b98 = flag;
	ResetStack((ResetType)0, 5);
	NewState((PetState)2);
}

void PetSprite::PounceOnSprite1(AlpoSprite *other)
{
	m_other = other;
	ResetStack((ResetType)0, 5);
	NewState((PetState)32);
}

void PetSprite::PreStalkSprite1(AlpoSprite *other)
{
	m_other = other;
	ResetStack((ResetType)0, 5);
	NewState((PetState)30);
}

void PetSprite::RegrabSprite1(AlpoSprite *other)
{
	m_other = other;
	ResetStack((ResetType)0, 5);
	NewState((PetState)27);
}

void PetSprite::RideOnSprite1(AlpoSprite *other)
{
	ResetStack((ResetType)1, 5);
	m_other = other;
	NewState((PetState)28);
}

void PetSprite::SitOnSpriteLedge1(AlpoSprite *other)
{
	m_other = other;
	m_activities.m_onLedge = XTSmartPtr<Ledge *>(other->m_ledge);
	if (m_activities.m_onLedge->GetRect().IsValid()) {
		ResetStack((ResetType)0, 5);
		NewState((PetState)0x30);
	}
}

void PetSprite::SkidorJumpDockToSprite2(AlpoSprite *other, UAction action)
{
	m_other = other;
	m_action = action;
	ResetStack((ResetType)1, 5);
	NewState((PetState)20);
}

void PetSprite::SnagPounceOnSprite1(AlpoSprite *other)
{
	m_other = other;
	ResetStack((ResetType)0, 5);
	NewState((PetState)33);
}

void PetSprite::StealToyFromSprite1(AlpoSprite *other)
{
	ResetStack((ResetType)0, 5);
	m_other = other;
	NewState((PetState)57);
}

void PetSprite::SuckleSprite1(AlpoSprite *other)
{
	m_other = other;
	ResetStack((ResetType)0, 5);
	NewState((PetState)67);
}

void PetSprite::SwatSprite1(AlpoSprite *other)
{
	ResetStack((ResetType)0, 5);
	m_other = other;
	NewState((PetState)62);
}

void PetSprite::ThrowSprite1(UAction action)
{
	m_action = action;
	ResetStack((ResetType)0, 5);
	NewState((PetState)26);
}

void PetSprite::TossSpriteWithPet2(AlpoSprite *other, AlpoSprite *toy)
{
	m_second = toy;
	ResetStack((ResetType)0, 5);
	if (other && AmIAttachedToSprite1(other)) {
		m_other = other;
		NewState((PetState)0x4f);
		return;
	}
	m_other = GetWhatThisSpriteIsHolding1(toy);
	NewState((PetState)0x50);
}

void PetSprite::TugOfWarWithSprite1(AlpoSprite *other)
{
	ResetStack((ResetType)0, 5);
	m_other = other;
	if (m_other != (AlpoSprite *)g_CursorSprite) {
		AlpoSprite *toy = (AlpoSprite *)(ScriptSprite *)other->m_3300;
		if (toy && toy->GetAdjValue((EAdj)5) == 100)
			toy->GetFreeBallToAttachTo((E3DToyAttach)1, ((CharacterSprite *)(AlpoSprite *)m_other)->m_3cbc, &m_3cbc, &m_3cc0);
	}
	NewState((PetState)59);
}

void PetSprite::UserTugSprite1(AlpoSprite *other)
{
	m_other = other;
	ResetStack((ResetType)0, 5);
	NewState((PetState)61);
}

void PetSprite::WaitAndWatchSprite3(AlpoSprite *other, UAction action, bool flag)
{
	if (other == (AlpoSprite *)g_CursorSprite && percentChance(90))
		LookAtUser();
	else
		SetHeadTracking(true, other, (HeadTrackMode)0, 2500, false);
	m_action = action;
	m_other = other;
	m_second = other;
	m_4b98 = flag;
	ResetStack((ResetType)0, 5);
	NewState((PetState)1);
}

void PetSprite::WrestlePet2(AlpoSprite *other, bool flag)
{
	m_other = other;
	m_4b7c = false;
	ResetStack((ResetType)0, 5);
	NewState(flag ? (PetState)73 : (PetState)74);
}

void PetSprite::ResetLocomoteVariables0()
{
	m_locomote.m_00 = m_internals.m_0000;
	m_locomote.m_0004 = -128;
	m_locomote.m_000c = m_locomote.m_0008 = 128;
	m_locomote.m_0010 = 1;
	m_locomote.m_0015 = true;
	m_locomote.m_7c = 0;
	m_locomote.m_0014 = false;
	m_locomote.m_0016 = false;
	m_locomote.m_0017 = false;
	m_locomote.m_0018 = false;
	m_locomote.m_0019 = false;
	m_locomote.m_0024 = 0;
	m_locomote.m_001c = 10000;
	m_locomote.m_0020 = false;
	m_locomote.m_0021 = false;
	m_locomote.m_0048 = 0;
	m_locomote.m_004c = 0;
	m_locomote.m_0050 = 0;
	m_locomote.m_0054 = MapFromUBall((UBall)0);
	m_3cb8 = MapFromUBall((UBall)3);
	m_locomote.m_0058 = true;
	m_locomote.m_005c = 0;
	m_locomote.m_60 = (UAction)0;
	m_locomote.m_64 = 0;
	m_locomote.m_0028 = 0;
	m_locomote.m_002c = false;
	m_locomote.m_0030 = -1;
	m_locomote.m_68 = false;
	m_locomote.m_0034 = 0;
	m_locomote.m_0038 = 0;
	m_locomote.m_003c = 0;
	m_locomote.m_0040 = 0;
}

void PetSprite::ResetDockingVariables0()
{
	m_3c74 = 1;
	m_3c7c = false;
	m_3c80 = MapFromUBall((UBall)22);
	m_3c84 = MapFromUBall((UBall)17);
	m_3c88 = -999;
	m_3c8c.y = m_3c8c.x = 0;
	m_3cb8 = MapFromUBall((UBall)3);
	m_3c78 = 2;
	m_second = 0;
}

void PetSprite::ResetPickUpVariables0()
{
	m_3cc4 = 0;
	m_3cc8 = MapFromUBall((UBall)3);
}

void PetSprite::SnootyNose()
{
	EyeTrackSprite1(m_locomote.m_7c);
	m_fudgers[3].SetAimTarget(0);
	m_fudgers[4].SetAimTarget(42);
	m_fudgers[5].SetAimTarget(0);
	EyesTired();
}
