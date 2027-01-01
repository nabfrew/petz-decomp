// What the mouse does, and the cockroaches, which are the same class. The name of the file is guessed.
#include "PetzCommon.h"
#include <math.h>
#include <stdlib.h>
#include <time.h>
#include "XStruct.h"
#include "Sprites.h"
#include "Affinity.h"
#include "ShlGlobals.h"
#include "GlobalMouseStateMachine.h"
#include "Oberon.h"
#include "Area.h"
#include "Sprite_Lair.h"
#include "PetzMatch.h"
#include "Sprite_Case.h"
#include "Sprite_Food.h"
#include "CursorSprite.h"
#include "BannerSprite.h"
#include "XCursor.h"

// guessed names, true numbers
enum MouseState {
	eMouseWaitInHole = 1, eMouseMightComeOut = 2, eMouseLocomote = 3, eMouseSniffing = 4, eMouseLookAround = 5,
	eMouseDangling = 6, eMousePostDangling = 7, eMousePlayDead = 8
};
enum MouseBiorhythm { eMouseEnergy = 0, eMouseFear = 1, eMouseHunger = 2, eMouseCuriosity = 3 };
enum MouseInterestLevel { eMouseGoesTo = 1, eMouseGoesAway = 2 };

AlpoSprite *GetSpriteHoldingThis(AlpoSprite *sprite);

// guessed name
static inline int Distance(const XTPoint<int> &a, const XTPoint<int> &b)
{
	int x = a.x - b.x;
	int y = a.y - b.y;
	double distance = sqrt((double)(y * y + x * x));
	return _fround(distance);
}

void MouseSprite::DoGSInMouseHole(bool isNew, bool isLeaving)
{
	if (isNew) {
		AlpoSprite *held = (AlpoSprite *)(ScriptSprite *)m_3300;
		if (held) {
			DetachSprites(-1, 666);
			held->SetShouldIBeDeleted(true);
		}
		NewState(eMouseWaitInHole);
	}
}

void MouseSprite::DoMouseWaitInHole(bool isNew, bool isLeaving)
{
	bool noRoaches = m_isCockroach && !g_Oberon.m_0004->GetHasCockroaches();
	bool noMice = !m_isCockroach && !g_Oberon.m_0004->GetHasMice();
	if (noRoaches || noMice)
		return;
	if (isNew) {
		m_nextBallState.m_rotation.m_angle = 0;
		m_3d6c = false;
		m_3d70 = 0;
		m_3d78 = 0;
		SetHeadTracking(false, 0, (HeadTrackMode)0, 2500, false);
		PushStoredAction(0x1c, -1, false);
		if (!MyGet1AlpoByAdj(false, 0, 2, eTestEqual, 32, -1))
			m_3da8 = true;
	}
	if (isLeaving) {
		m_3da8 = false;
		return;
	}
	if (m_3da9) {
		m_3da9 = false;
		SetGrabbing(g_CursorSprite, 0);
		m_3d98 = g_CursorSprite;
		PushLayeredAction(10, -1, 1, 0, -1);
		NewState(eMouseDangling);
		return;
	}
	if (m_3d70 < 0)
		m_3d70 = 0;
	if (m_3d70 > 100) {
		m_3d70 = 0;
		XTPoint<int> place = GetMouseHole()->GetDrawPoint();
		SetDrawPoint(place);
		m_biorhythms[eMouseEnergy].Increment(5);
		AlpoSprite *interest = 0;
		pfvector<AlpoSprite *, const char *> cheese(0);
		AdjMatch match(eMatchAll);
		match.Append((EAdj)7, eTestEqual, 7);
		int n = GetAlpoList(cheese, match, 0);
		AlpoSprite *food;
		if (m_isCockroach) {
			food = MyGet1AlpoByAdj(false, 0, 12, eTestAtLeast, 2, -1);
			if (IsSpriteAboveHorizon1(food))
				food = 0;
		} else {
			food = MyGet1AlpoByAdj(false, 0, 12, eTestAtLeast, 2, 8, eTestAtMost, 20, -1);
			if (IsSpriteAboveHorizon1(food))
				food = 0;
		}
		if (n <= 0) {
			if (food) {
				interest = food;
				m_biorhythms[eMouseEnergy].Increment(20);
				m_biorhythms[eMouseFear].Decrement(20);
				m_biorhythms[eMouseHunger].Decrement(20);
			}
		} else {
			for (int i = 0; i < n; i++) {
				if (!IsSpriteAboveHorizon1(cheese[i])) {
					XTPoint<int> there = GetSpriteLocation1(cheese[i]);
					if (Distance(there, GetDrawPoint()) < 100) {
						m_biorhythms[eMouseEnergy].Increment(10);
						m_biorhythms[eMouseFear].Decrement(10);
						m_biorhythms[eMouseHunger].Decrement(5);
					}
				}
			}
			interest = cheese[Rand(n)];
			if (IsSpriteAboveHorizon1(interest))
				interest = 0;
		}
		if (interest && !m_3dab && percentChance(90)) {
			m_biorhythms[eMouseEnergy].SetVal(100);
			m_biorhythms[eMouseFear].SetVal(10);
			m_biorhythms[eMouseHunger].SetVal(10);
		}
		if (m_isCockroach)
			m_3d78 = GetNextCuriosity();
		if (percentChance(MapBiorhythmToRange(eMouseHunger, 100, 0)) && interest)
			m_3d78 = interest;
		else if (percentChance(MapBiorhythmToRange(eMouseCuriosity, 0, 100)))
			m_3d78 = GetNextCuriosity();
		else
			m_3d78 = 0;
		bool isBold = percentChance(MapBiorhythmToRange(eMouseFear, 100, IsSaverOn() ? 70 : 0))
			&& !PositiveTrait(eMouseFear);
		if (percentChance(m_biorhythms[eMouseEnergy].GetVal()) && TechnicalConstraintsOkay() && m_3d78 && isBold
			&& !IsMouseInDanger() && !IsSpriteTooCloseForComfort(0) && !IsSpriteTooCloseForComfort(g_CursorSprite)
			&& (!m_isCockroach || food) && GetOther()->m_state != eMouseMightComeOut) {
			if (m_isCockroach && percentChance(25)) {
				m_biorhythms[eMouseFear].SetVal(100);
				m_biorhythms[eMouseEnergy].SetVal(0);
			} else {
				m_3d68 = GetNewMouseholeIndex();
				ResetStack((ResetType)2, 5);
				m_nextBallState.m_rotation.m_angle = 0;
				NewState(eMouseMightComeOut);
				return;
			}
		}
	} else
		m_3d70++;
	if (PopScript() & 1) {
		if (!m_3d6c) {
			m_3d6c = true;
			const pfvector_safe<Sprite_Lair *> &lairs = g_Oberon.m_0004->GetLairList();
			if (lairs.GetSize() > m_3d68)
				lairs[m_3d68]->MoveAlpoInside(*this, 0);
		}
	} else
		SetDrawPoint(GetMouseHole()->GetDrawPoint());
}

void MouseSprite::DoMouseMightComeOut(bool isNew, bool isLeaving)
{
	XTPoint<int> place = GetMouseHole()->GetDrawPoint();
	SetDrawPoint(place);
	if (isNew) {
		m_3d70 = 0;
		m_3d74 = 20;
		m_3d6c = false;
		if (m_isCockroach && (!m_3daa || percentChance(10))) {
			s_BEvent = g_BannerSprite->m_banners[20];
			g_MouseSprite[2]->m_3daa = true;
			g_MouseSprite[3]->m_3daa = true;
			g_MouseSprite[4]->m_3daa = true;
		}
		m_3dab = true;
		g_Oberon.MoveAlpoToHere(*this, -1);
		if (!m_isCockroach && IsShelfHere0()) {
			SetDepth(g_Case, 0);
			m_3b7c = true;
		}
		m_3d98 = 0;
		if (m_3d78)
			SetHeadTracking(true, m_3d78, (HeadTrackMode)0, 2500, false);
		if (!m_isCockroach && g_ShlGlobals->m_30 && !IsSaverOn())
			PushStoredAction(0x16, -1, false);
		else {
			m_3d50->NewState(eMouseExplore);
			return;
		}
	}
	if (isLeaving)
		return;
	int result = PopScript();
	if (!TechnicalConstraintsOkay()) {
		ResetStack((ResetType)2, 5);
		NewState(eMouseWaitInHole);
		return;
	}
	if (m_3d70 == 10)
		BumpAnyToys();
	if (m_3d70 >= m_3d74) {
		bool isCheese = false;
		if (s_UserGrab)
			isCheese = s_UserGrab->GetAdjValue((EAdj)7) == 7;
		if (IsMouseInDanger() || IsSpriteTooCloseForComfort(0)
			|| IsSpriteTooCloseForComfort(g_CursorSprite) && !isCheese) {
			ResetStack((ResetType)1, 5);
			NewState(eMouseWaitInHole);
			return;
		}
		if (percentChance(80) && m_3d6c) {
			ResetStack((ResetType)1, 5);
			m_3d50->NewState(eMouseExplore);
			return;
		}
		m_3d70 = 0;
		m_3d74 = Rand(m_biorhythms[eMouseFear].GetVal() + 10);
		if (percentChance(m_biorhythms[eMouseCuriosity].GetVal()) && !GetLayeredFramesRemaining(0))
			PushLayeredAction(0x15, -1, 1, 0, -1);
	} else
		m_3d70++;
	if (result & 1) {
		m_3d6c = true;
		PushStoredAction(0x16, -1, false);
		PopScript();
	}
}

void MouseSprite::DoGSMouseFlee(bool isNew, bool isLeaving)
{
	if (isNew && m_3d78)
		SetHeadTracking(true, m_3d78, (HeadTrackMode)0, 2500, false);
	if (isLeaving || m_state == eMousePlayDead || m_state == eMouseDangling || m_state == eMousePostDangling)
		return;
	if (m_3d98 && m_3d98->GetIsPetz()) {
		ResetStack((ResetType)2, 5);
		PushLayeredAction(10, -1, 1, 0, -1);
		NewState(eMouseDangling);
		return;
	}
	if (!(m_3d78 == GetMouseHole())) {
		ResetStack((ResetType)2, 5);
		ResetLayeredAction(0);
		if (!m_isCockroach)
			PushStoredAction(0x29, -1, false);
		m_3d78 = GetMouseHole();
		NewState(eMouseLocomote);
	}
}

void MouseSprite::DoGSMouseExplore(bool isNew, bool isLeaving)
{
	if (isNew) {
		if (m_3d78)
			SetHeadTracking(true, m_3d78, (HeadTrackMode)0, 2500, false);
		NewState(eMouseLocomote);
		return;
	}
	if (isLeaving)
		return;
	if (IsMouseInDanger()) {
		ResetStack((ResetType)2, 5);
		m_3d50->NewState(eMouseFlee);
		return;
	}
	if (m_biorhythms[eMouseEnergy].GetVal() < 10 && !(m_3d78 == GetMouseHole())) {
		m_3d78 = GetMouseHole();
		NewState(eMouseLocomote);
	}
}

void MouseSprite::DoMouseLocomote(bool isNew, bool isLeaving)
{
	int angle = m_nextBallState.m_rotation.m_angle;
	if (isNew)
		m_3d70 = 0;
	if (isLeaving)
		return;
	int result = PopScript();
	int weight;
	int action;
	if (m_isCockroach) {
		weight = 100;
		action = 30;
	} else if (m_3d78 != 0 && (g_ShlGlobals->m_360 % 14 != 0 || m_3d78 == GetMouseHole() || !IsSpriteAboveHorizon1(m_3d78))) {
		if (m_3d78 == GetMouseHole()) {
			weight = m_biorhythms[eMouseFear].GetVal();
			action = 30;
			AlpoSprite *hole = GetMouseHole();
			if (hole && !GetScreen().DoesIsect(hole->GetDrawRect()) && !GetScreen().DoesIsect(GetDrawRect())) {
				ResetStack((ResetType)1, 5);
				m_3d50->NewState(eMouseInHole);
				return;
			}
		} else if (m_3d78->GetAdjValue((EAdj)7) == 7) {
			weight = MapBiorhythmToRange(eMouseHunger, 100, 0);
			action = 1;
		} else {
			weight = m_biorhythms[eMouseCuriosity].GetVal();
			action = m_biorhythms[eMouseEnergy].GetVal() > 25 ? 1 : 19;
		}
	} else {
		m_3d78 = GetNextCuriosity();
		weight = m_biorhythms[eMouseCuriosity].GetVal();
		action = m_biorhythms[eMouseEnergy].GetVal() > 25 ? 1 : 19;
	}
	int fear = m_biorhythms[eMouseFear].GetVal() * 2;
	if (weight < 25)
		weight = 25;
	XTPoint<int> way = { 0, 0 };
	bool isScared = false;
	pfvector<PetSprite *, const char *> pets(0);
	GetAlpoList(pets, PetzMatch(eMatchAll), 0);
	for (int i = 0; i < pets.GetSize(); i++) {
		if (IsSpriteTooCloseForComfort(pets[i])) {
			isScared = true;
			ModifyVector(&way, pets[i], eMouseGoesAway, fear);
		}
	}
	if (IsSpriteTooCloseForComfort(g_CursorSprite)) {
		isScared = true;
		ModifyVector(&way, g_CursorSprite, eMouseGoesAway, fear);
	}
	if (!isScared || percentChance(MapBiorhythmToRange(eMouseFear, 100, 0)))
		ModifyVector(&way, m_3d78, eMouseGoesTo, weight);
	if (way.x != 0 || way.y != 0)
		angle = NormalizeAngleFunc(_fround(atan2(way.y, way.x) * 256.0 / twoPi) - 64);
	m_fudgers[0].SetAimTarget(angle);
	if (!(result & 1))
		return;
	if (m_3d70 > 30 && action != 30) {
		if (!m_isCockroach && PositiveTrait(eMouseCuriosity)) {
			m_3d78 = GetNextCuriosity();
			NewState(eMouseLookAround);
		} else {
			m_3d78 = GetMouseHole();
			NewState(eMouseLocomote);
		}
		return;
	}
	if (percentChance(50) && !GetLayeredFramesRemaining(0))
		PushLayeredAction(0x15, -1, 1, 0, -1);
	if (CollisionDetect(m_3d78)) {
		if (m_3d78 == GetMouseHole()) {
			if (g_ShlGlobals->m_shellMode == 0)
				m_biorhythms[eMouseFear].SetVal(100);
			ResetStack((ResetType)1, 5);
			m_3d50->NewState(eMouseInHole);
			return;
		}
		if (!isScared && !IsSpriteInShelf1(m_3d78)) {
			NewState(eMouseSniffing);
			return;
		}
	} else if (!m_isCockroach && !(m_3d78 == GetMouseHole()) && percentChance(5)) {
		NewState(eMouseLookAround);
		return;
	}
	PushStoredAction(action, -1, false);
	m_3d70++;
	m_biorhythms[eMouseEnergy].Decrement(1);
	PopScript();
	BumpAnyToys();
}

void MouseSprite::DoMouseSniffingInterest(bool isNew, bool isLeaving)
{
	if (isNew)
		PushStoredAction(7, -1, false);
	if (isLeaving)
		return;
	int result = PopScript();
	if (IsSpriteTooCloseForComfort(0) || IsSpriteTooCloseForComfort(g_CursorSprite) || !CollisionDetect(m_3d78)) {
		ResetStack((ResetType)1, 5);
		NewState(eMouseLocomote);
		return;
	}
	if (!(result & 1))
		return;
	if (m_3d78->GetAdjValue((EAdj)12) >= 2) {
		XTPoint<int> nose;
		m_ballz->GetBallOffset(&nose, &m_nextBallState, GetDrawRect(), 10);
		XTRect<int, long> rect = GetSpriteDrawRect1(m_3d78);
		rect.left -= 5;
		rect.top -= 5;
		rect.right += 5;
		rect.bottom += 5;
		if (!m_isCockroach && (nose.x >= rect.left && nose.x < rect.right && nose.y >= rect.top && nose.y < rect.bottom
			|| Abs(m_nextBallState.m_rotation.m_angle) > 96)) {
			if (m_3d78->GetAdjValue((EAdj)8) > 10) {
				if (m_3d78->GetAdjValue((EAdj)2) != 14)
					goto sniff;
				AlpoSprite *crumb = ((Sprite_Food *)(AlpoSprite *)m_3d78)->GetNewCrum();
				if (!crumb)
					goto sniff;
				PushLayeredAction(0x1f, -1, 1, 0, -1);
				m_3d78 = crumb;
			}
			if (s_UserGrab == m_3d78) {
				s_UserGrab->SetGrabbing(0, 0);
				XCursor::theirCursor->PushTransitionToNeutral((CursorType)0);
			}
			AttachSprite(m_3d78, 10, (E3DToyAttach)0, -1, 0, true, (EStackMode)0);
			PushStoredAction(11, -1, false);
			m_3d78 = GetMouseHole();
			NewState(eMouseLocomote);
			return;
		}
sniff:
		if (percentChance(50) && !GetLayeredFramesRemaining(0)) {
			PushLayeredAction(0x1f, -1, 1, 0, -1);
			m_biorhythms[eMouseHunger].Increment(10);
		}
		if (m_biorhythms[eMouseHunger].GetVal() >= Random() % 30 + 70) {
			m_3d78 = GetNextCuriosity();
			NewState(eMouseLookAround);
			return;
		}
	} else {
		m_biorhythms[eMouseEnergy].Decrement(5);
		if (percentChance(20) && !GetLayeredFramesRemaining(0))
			PushLayeredAction(0x15, -1, 1, 0, -1);
		if (percentChance(m_biorhythms[eMouseCuriosity].GetVal()))
			m_3d78 = GetNextCuriosity();
		if (percentChance(10)) {
			NewState(eMouseLookAround);
			return;
		}
	}
	PushStoredAction(7, -1, false);
	PopScript();
}

void MouseSprite::DoMouseLookAround(bool isNew, bool isLeaving)
{
	if (isNew) {
		SetHeadTracking(false, 0, (HeadTrackMode)0, 2500, false);
		PushStoredAction(percentChance(20) ? 0x2b : 0x1d, -1, false);
	}
	if (isLeaving) {
		if (m_3d78)
			SetHeadTracking(true, m_3d78, (HeadTrackMode)0, 2500, false);
		return;
	}
	int result = PopScript();
	if (IsSpriteTooCloseForComfort(0) || IsSpriteTooCloseForComfort(g_CursorSprite)) {
		ResetStack((ResetType)1, 5);
		NewState(eMouseLocomote);
		return;
	}
	if (result & 1) {
		if (percentChance(30)) {
			PushStoredAction(0x20, -1, false);
			PopScript();
		} else
			NewState(eMouseLocomote);
	}
}

void MouseSprite::DoMousePlayDead(bool isNew, bool isLeaving)
{
	if (isLeaving)
		return;
	int result = PopScript();
	if (!m_3d98) {
		NewState(eMousePostDangling);
		return;
	}
	if (result & 1) {
		PushStoredAction(0x21, -1, false);
		PopScript();
	}
}

bool MouseSprite::IsSpriteTooCloseForComfort(AlpoSprite *sprite)
{
	if (!sprite) {
		pfvector<PetSprite *, const char *> pets(0);
		bool isTooClose = false;
		GetAlpoList(pets, PetzMatch(eMatchAll), 0);
		for (int i = 0; i < pets.GetSize(); i++) {
			if (ComputeComfort(pets[i]))
				isTooClose = true;
		}
		return isTooClose;
	}
	if (sprite == g_CursorSprite && g_CursorSprite->m_3cd0)
		return false;
	return ComputeComfort(sprite);
}

// whether it is too near for the comfort of the mouse
bool MouseSprite::ComputeComfort(AlpoSprite *sprite)
{
	XTPoint<int> there = GetSpriteLocation1(sprite);
	XTPoint<int> here = GetDrawPoint();
	int x = there.x - here.x;
	int y = there.y - here.y;
	int distance = _fround(sqrt((double)(y * y + x * x)));
	return distance < MapValue(100, 150, m_biorhythms[eMouseFear].GetVal());
}

bool MouseSprite::IsMouseInDanger()
{
	XTPoint<int> here = GetDrawPoint();
	if (m_biorhythms[eMouseFear].GetVal() > 90)
		return true;
	pfvector<PetSprite *, const char *> pets(0);
	if (GetAlpoList(pets, PetzMatch(eMatchAll), 0)) {
		for (int i = 0; i < pets.GetSize(); i++) {
			XTPoint<int> there = GetSpriteLocation1(pets[i]);
			int distance = Distance(there, here);
			if (PositiveTrait(eMouseFear) || distance <= 200
				&& pets[i]->m_petzInfo->m_biorhythms[8].GetVal() >= 20 && !pets[i]->AreWeAsleep()) {
				if (!PositiveTrait(eMouseFear)) {
					int fear = Rand(50) + 50;
					m_biorhythms[eMouseFear].SetVal(fear);
				}
				return true;
			}
		}
	}
	return false;
}

void MouseSprite::ModifyVector(XTPoint<int> *way, AlpoSprite *sprite, MouseInterestLevel level, int length)
{
	XTPoint<int> there = GetSpriteLocation1(sprite);
	XTPoint<int> here = GetDrawPoint();
	XTPoint<int> add;
	if (level == eMouseGoesTo) {
		add.x = there.x - here.x;
		add.y = there.y - here.y;
	} else {
		add.x = here.x - there.x;
		add.y = here.y - there.y;
	}
	NormalizeVector(&add, length);
	*way += add;
}

int MouseSprite::MouseToPtAngle(XTPoint<int> *p)
{
	XTPoint<int> here = GetDrawPoint();
	int y = here.y - p->y;
	int x = here.x - p->x;
	if (x == 0 && y == 0)
		return 0x7fff;
	return ShortestAngle(_fround(atan2(y, x) * 256.0 / twoPi) + 64);
}

bool MouseSprite::CollisionDetect(AlpoSprite *sprite)
{
	XTRect<int, long> focus;
	XTPoint<int> nose;
	XTRect<int, long> body = GetDrawRect();
	m_ballz->GetBallOffset(&nose, &m_nextBallState, body, 9);
	MakeFocusRect(&focus, &nose, 40, 40, 4);
	XTRect<int, long> rect;
	if (sprite == g_CursorSprite) {
		XTPoint<int> p = g_CursorSprite->GetDrawPoint();
		rect.Set(p.x - 15, p.y - 15, p.x + 15, p.y + 15);
	} else if (sprite == GetMouseHole()) {
		XTPoint<int> p = GetMouseHole()->GetDrawPoint();
		rect.Set(p.x - 5, p.y - 5, p.x + 5, p.y + 5);
	} else if (m_isCockroach) {
		XTPoint<int> p = GetSpriteLocation1(sprite);
		rect.left = p.x - 1;
		rect.right = p.x + 1;
		rect.top = p.y - 1;
		rect.bottom = p.y + 1;
		return GetDrawRect().DoesIsect(rect);
	} else
		rect = sprite->GetDrawRect();
	return focus.DoesIsect(rect);
}

AlpoSprite *MouseSprite::GetNextCuriosity()
{
	pfvector<AlpoSprite *, const char *> list(0);
	XTSmartPtr<AlpoSprite *> sprite;
	if (!m_isCockroach) {
		AdjMatch match(eMatchAll);
		match.Append((EAdj)7, eTestEqual, 7);
		int n = GetAlpoList(list, match, 0);
		if (n > 0) {
			sprite = list[Rand(n)];
			if (!IsSpriteAboveHorizon1(sprite))
				return sprite;
			for (int i = 0; i < n; i++) {
				if (!IsSpriteAboveHorizon1(list[i]))
					return list[i];
			}
		}
	}
	AdjMatch match(eMatchAll);
	list.SetNull();
	match.Append((EAdj)12, eTestAtLeast, 2);
	int n = GetAlpoList(list, match, 0);
	if (n > 0) {
		sprite = list[Rand(n)];
		if (!IsSpriteAboveHorizon1(sprite))
			return sprite;
		for (int i = 0; i < n; i++) {
			if (!IsSpriteAboveHorizon1(list[i]))
				return list[i];
		}
	}
	if (!m_isCockroach) {
		AdjMatch match(eMatchAll);
		list.SetNull();
		match.Append((EAdj)2, eTestEqual, 16);
		int n = GetAlpoList(list, match, 0);
		if (n > 0) {
			sprite = list[Rand(n)];
			if (!IsSpriteAboveHorizon1(sprite))
				return sprite;
			for (int i = 0; i < n; i++) {
				if (!IsSpriteAboveHorizon1(list[i]))
					return list[i];
			}
		}
	}
	AdjMatch last(eMatchAll);
	list.SetNull();
	last.Append((EAdj)0, eTestEqual, 6);
	n = GetAlpoList(list, last, 0);
	if (n > 0) {
		sprite = list[Rand(n)];
		if (!IsSpriteAboveHorizon1(sprite))
			return sprite;
		for (int i = 0; i < n; i++) {
			if (!IsSpriteAboveHorizon1(list[i]))
				return list[i];
		}
	}
	return m_isCockroach && IsShelfHere0() ? (AlpoSprite *)(Sprite_Case *)g_Case : g_CursorSprite;
}

bool MouseSprite::TechnicalConstraintsOkay()
{
	bool noRoaches = m_isCockroach && !g_Oberon.m_0004->GetHasCockroaches();
	bool noMice = !m_isCockroach && !g_Oberon.m_0004->GetHasMice();
	bool isCovered = !m_isCockroach && IsMouseHoleCovered();
	bool isOnlyDogz = !m_isCockroach && g_ShlGlobals->m_runMode == 1;
	bool isPoisoned = m_isCockroach && (g_MouseSprite[2]->m_3dac || g_MouseSprite[3]->m_3dac || g_MouseSprite[4]->m_3dac);
	time_t now = time(0);
	int days = (int)(difftime(now, g_ShlGlobals->m_firstLaunched.m_time) * (1.0 / 86400.0));
	bool isTooEarly = m_isCockroach && (g_ShlGlobals->m_360 < 16800 || days < 7);
	return !isCovered && !noMice && !noRoaches && !isOnlyDogz && !isPoisoned && !isTooEarly;
}

void MouseSprite::CheeseJustTakenOut()
{
	if (m_biorhythms[eMouseFear].GetVal() < 90 && m_biorhythms[eMouseHunger].GetVal() < 90
		&& m_state == eMouseWaitInHole && TechnicalConstraintsOkay()) {
		if (g_ShlGlobals->m_shellMode == 0 || percentChance(50)) {
			m_biorhythms[eMouseFear].SetVal(10);
			m_biorhythms[eMouseHunger].SetVal(10);
		}
		m_3d78 = MyGet1AlpoByAdj(false, 0, 7, eTestEqual, 7, -1);
		NewState(eMouseMightComeOut);
	}
}

int MouseSprite::GetNewMouseholeIndex()
{
	int n = g_Oberon.m_0004->GetLairList().GetSize();
	if (n > 0)
		return Rand(n);
	return 0;
}

AlpoSprite *MouseSprite::GetMouseHole()
{
	const pfvector_safe<Sprite_Lair *> &lairs = g_Oberon.m_0004->GetLairList();
	if (!IsSaverOn() && lairs.GetSize() > 0) {
		if (m_3d68 >= lairs.GetSize())
			m_3d68 = GetNewMouseholeIndex();
		XTRect<int, long> rect = lairs[m_3d68]->GetDrawRect();
		m_3dc0->SetDrawPoint(rect.GetCenter());
		return m_3dc0;
	}
	m_3dc0->SetDrawPoint(MakePoint(g_ShlGlobals->m_screen.left - 25,
		Height(g_ShlGlobals->m_screen) / 2 + g_ShlGlobals->m_screen.top));
	return m_3dc0;
}

// guessed: the scene, if it is one and not a sprite
static inline Area *GetHostArea(Host *host) { return host ? dynamic_cast<Area *>(host) : 0; }

void MouseSprite::BumpAnyToys()
{
	if (m_isCockroach)
		return;
	pfvector<XTSmartPtr<AlpoSprite *>, const char *> toys(0);
	int n = GetAllToys(false, 0, toys, false, false);
	XTRect<int, long> rect = GetDrawRect();
	int inset = m_state == eMouseMightComeOut ? 15 : 10;
	rect.left += inset;
	rect.top += inset;
	rect.right -= inset;
	rect.bottom -= inset;
	for (int i = 0; i < n; i++) {
		if (toys[i] && toys[i] != m_3d78 && !GetSpriteHoldingThis(toys[i]) && toys[i]->GetAdjValue((EAdj)8) < 100
			&& GetHostArea((Host *)toys[i]->m_host)) {
			XTRect<int, long> other = GetSpriteDrawRect1(toys[i]);
			bool isTouched = rect.DoesIsect(other);
			if (!isTouched)
				continue;
			if (!toys[i]->GetRooted()) {
				XTPoint<int> v = { 0, 0 };
				ProjectPoint(&v, m_nextBallState.m_rotation.GetAngle() + rand2(-40, 40), rand2(2, 10));
				toys[i]->SetVelocity(v);
			}
			if (percentChance(25))
				toys[i]->SetUsed(this);
		}
	}
}
