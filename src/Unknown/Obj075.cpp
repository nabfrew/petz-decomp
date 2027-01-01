// What a pet can be told to do: each notes what it needs and goes into the state. The number at the end
// of a name is the count of the parameters. The name of the file is not known.
#include "PetzCommon.h"
#include <stdlib.h>
#include "XStruct.h"
#include "Sprites.h"
#include "Affinity.h"
#include "ShlGlobals.h"
#include "GoalManager.h"
#include "Goal.h"
#include "Match.h"
#include "Oberon.h"
#include "XBrain.h"
#include "LnzInfo.h"

// guessed, as in StatesBasic.cpp: the ledge tells this one when it moves
static inline void AddInterested(Ledge &ledge, AlpoSprite *sprite)
{
	for (int i = 0; i < ledge.m_interested.GetSize(); i++)
		if (ledge.m_interested[i] == sprite)
			return;
	ledge.m_interested.Append(sprite);
}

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

void PetSprite::JumpToSpriteLedge2(AlpoSprite *other, EdgeName edge)
{
	m_other = other;
	m_activities.m_onLedge = XTSmartPtr<Ledge *>(other->m_ledge);
	if (m_activities.m_onLedge->m_bounds.IsValid()) {
		AddInterested(*m_activities.m_onLedge, this);
		PutUtilityAtJumpOnEdge(m_activities.m_onLedge, edge);
		m_activities.m_edge = edge;
		m_4b98 = false;
		ResetStack((ResetType)0, 5);
		NewState((PetState)43);
	}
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
	if (m_activities.m_onLedge->m_bounds.IsValid()) {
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
	m_locomote.m_reach = m_internals.m_0000;
	m_locomote.m_lowest = -128;
	m_locomote.m_mostTurn = m_locomote.m_highest = 128;
	m_locomote.m_area = (ScreenArea)1;
	m_locomote.m_0015 = true;
	m_locomote.m_7c = 0;
	m_locomote.m_0014 = false;
	m_locomote.m_0016 = false;
	m_locomote.m_0017 = false;
	m_locomote.m_0018 = false;
	m_locomote.m_0019 = false;
	m_locomote.m_sound = (PetSoundType)0;
	m_locomote.m_topSpeed = 10000;
	m_locomote.m_toMiddle = false;
	m_locomote.m_0021 = false;
	m_locomote.m_headTrack = (HeadTrackMode)0;
	m_locomote.m_beside.x = 0;
	m_locomote.m_beside.y = 0;
	m_locomote.m_ball = MapFromUBall((UBall)0);
	m_3cb8 = MapFromUBall((UBall)3);
	m_locomote.m_0058 = true;
	m_locomote.m_layer = (UAction)0;
	m_locomote.m_60 = (UAction)0;
	m_locomote.m_action = (UAction)0;
	m_locomote.m_gait = 0;
	m_locomote.m_002c = false;
	m_locomote.m_catchAction = (UAction)-1;
	m_locomote.m_68 = false;
	m_locomote.m_here.x = 0;
	m_locomote.m_here.y = 0;
	m_locomote.m_before.x = 0;
	m_locomote.m_before.y = 0;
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

PetState PetSprite::GetPetCurrentState1(AlpoSprite *pet) const
{
	return (PetState)((PetSprite *)pet)->m_state;
}

int PetSprite::GetPetBiorhythm2(const AlpoSprite *sprite, PetBiorhythm which) const
{
	if (!sprite->GetIsPetz())
		return 50;
	return ((PetSprite *)sprite)->m_petzInfo->m_biorhythms[which].GetVal();
}

void PetSprite::SetPetBiorhythm3(AlpoSprite *sprite, PetBiorhythm which, int value) const
{
	if (sprite->GetIsPetz())
		((PetSprite *)sprite)->m_petzInfo->m_biorhythms[which].SetVal(value);
}

// unlike the two before, this does not ask whether it is a pet
void PetSprite::IncrementPetBiorhythm3(AlpoSprite *sprite, PetBiorhythm which, int by) const
{
	((PetSprite *)sprite)->m_petzInfo->m_biorhythms[which].Increment(by);
}

void PetSprite::SetPetIAmCarrying(PetSprite *pet)
{
	if (m_internals.m_carrying) {
		m_internals.m_carrying->m_internals.m_carriedBy = 0;
		m_internals.m_carrying->m_recentFlags.m_0000 = true;
		m_internals.m_carrying->SetGrabbing(0, 0);
	}
	if (pet) {
		m_internals.m_carrying = pet;
		m_internals.m_carrying->m_internals.m_carriedBy = this;
		m_internals.m_carrying->SetGrabbing(this, 0);
		m_fudgers[4].SetLowerLim(30);
	} else {
		m_internals.m_carrying = 0;
		m_fudgers[4].SetLowerLim(m_petzInfo->m_lnzInfo.m_now.m_headTiltMin);
	}
}

// Where to go to come in over an edge, and how far off it starts and ends. Edge 1 is the left one of the screen, 2 the
// right one, 5 the lower one; 8 is a side of the ledge, 6 left or 7 right, whichever has room. 0: there is none.
EdgeName PetSprite::TryToTargetAnEdge6(EdgeName edge, bool isHighToo, XTPoint<int> *point, int *from, int *to, const XTSmartPtr<Ledge *> &ledge)
{
	bool isCat;	// guessed: that the answer is kept is proven for edge 5, and only there
	switch (edge) {
	case 1:
		point->x = g_ShlGlobals->m_screen.left + m_internals.m_0000;
		point->y = GetSpriteLocation1(this).y;
		*from = 0;
		*to = 128;
		break;
	case 2:
		point->x = g_ShlGlobals->m_screen.right - m_internals.m_0000;
		point->y = GetSpriteLocation1(this).y;
		*from = -128;
		*to = 0;
		break;
	case 5:
		point->x = GetSpriteLocation1(this).x;
		isCat = GetAdjValue((EAdj)1) == 1;
		point->y = GetSpriteLocation1(this).y + (isCat ? 50 : 150);
		if (point->y > g_ShlGlobals->m_screen.bottom - m_internals.m_0004 / 2 * 2)
			point->y = g_ShlGlobals->m_screen.top + m_internals.m_0004 / 2 * 2;
		*from = -32;
		*to = 32;
		break;
	case 8:
		if (ledge) {
		XTRect<int, long> rect;
		rect = ledge->GetRect();
		int half = m_internals.m_0000 / 2;
		bool isLeftFree = rect.left - half > g_ShlGlobals->m_screen.left + half
			&& (rect.top > g_ShlGlobals->m_screen.top + 20 || !isHighToo);
		bool isRightFree = half + rect.right < g_ShlGlobals->m_screen.right - half
			&& (rect.top > g_ShlGlobals->m_screen.top + 20 || !isHighToo);
		if (isLeftFree && isRightFree)
			edge = percentChance(50) ? (EdgeName)6 : (EdgeName)7;
		else if (!isLeftFree && !isRightFree)
			return (EdgeName)0;
		else
			edge = isLeftFree ? (EdgeName)6 : (EdgeName)7;
		if (edge == 6) {
			point->x = rect.left - m_internals.m_0000;
			point->y = rect.top + (GetAdjValue((EAdj)1) == 1 ? 50 : 150);
			*from = -128;
			*to = 0;
		} else {
			point->x = rect.right + m_internals.m_0000;
			point->y = rect.top + (GetAdjValue((EAdj)1) == 1 ? 50 : 150);
			*from = 0;
			*to = 128;
		}
		} else
			return (EdgeName)0;
		break;
	}
	return edge;
}

// guessed name; that it is a function of its own is likely: the value stays on the stack of the processor only so
static inline double Absolute(double x) { return x < 0 ? -x : x; }

void PetSprite::PotatoBug2(int action, int length)
{
	double angle = Absolute(sin(GetSpriteRotation1(this) * (pi / 128.0) + halfpi));
	m_4b9c = MapBiorhythmToRange((PetBiorhythm)8, 90, 100) * (length / (angle + 0.75)) * 0.01;
	m_action = (UAction)action;
	NewState((PetState)65);
}

// how many toys lie where it takes them to
int PetSprite::CountHoardedObjects(XTPoint<int>)
{
	pfvector<AlpoSprite *, const char *> toys;
	AdjMatch match(eMatchAll);
	match.Append((EAdj)0, eTestEqual, 6);
	match.Append((EAdj)8, eTestAtMost, 99);
	match.Append((EAdj)2, eTestNotEqual, 27);
	int n = GetAlpoList(toys, match, 0);
	int count = 0;
	for (int i = 0; i < n; i++)
		if (DetermineDistance(GetSpriteLocation1(toys[i]), m_internals.m_0b00) <= cHaulDistance)
			count++;
	return count;
}

void PetSprite::SnootyNose()
{
	EyeTrackSprite1(m_locomote.m_7c);
	m_fudgers[3].SetAimTarget(0);
	m_fudgers[4].SetAimTarget(42);
	m_fudgers[5].SetAimTarget(0);
	EyesTired();
}
