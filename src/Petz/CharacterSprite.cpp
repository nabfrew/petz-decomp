// What the pets and the mouse have in common: where others are, who holds whom, and what a body can do.
#include "PetzCommon.h"
#include "XStruct.h"
#include "Sprites.h"
#include "Affinity.h"
#include "Area.h"
#include "CharacterVoiceFocus.h"
#include "ChrzMatch.h"
#include "PetzMatch.h"
#include "BaskMatch.h"
#include "GoalManager.h"
#include "Personality.h"
#include "XBrain.h"
#include "Sprite_Adpt.h"
#include "Sprite_Crab.h"
#include "Sprite_Door.h"
#include "Sprite_PBru.h"
#include "Sprite_PCan.h"
#include "DownloadInfo.h"
#include "VoiceRec.h"
#include "ShlGlobals.h"
#include "DxSound.h"
#include "XCursor.h"

AlpoSprite *GetSpriteHoldingThis(AlpoSprite *sprite);
Sprite_Door *GetDoor();

XTSmartPtr<CharacterSprite *> CharacterSprite::s_DistanceSortReference;
pfarray<TerritoryMarking, 2> CharacterSprite::s_TerritoryMarkings;
CharacterVoiceFocus g_CharacterVoiceFocus;

// guessed: how far two points are from each other
inline int Distance(XTPoint<int> from, XTPoint<int> to)
{
	int x = to.x - from.x;
	int y = to.y - from.y;
	return _fround(sqrt((double)(y * y + x * x)));
}

// guessed: where the case is, or the adoption centre that stands in for it
inline XTPoint<int> GetShelfPoint()
{
	XTPoint<int> p = g_ShlGlobals->m_shellMode && g_ShlGlobals->m_30 ? g_Case->GetDrawPoint() : g_Adpt->GetDrawPoint();
	return p;
}

// guessed: the mouse lets go; with it XDLink::Detach is a call as in the exe
inline void LetGo(MouseSprite *mouse) { mouse->m_3d98 = 0; }

int CharacterSprite::GetDistanceToSprite1(AlpoSprite *sprite) const
{
	XTPoint<int> there = GetSpriteLocation1(sprite);
	XTPoint<int> here = GetSpriteLocation1((AlpoSprite *)this);
	return Distance(here, there);
}

XTPoint<int> CharacterSprite::GetSpriteLocation1(AlpoSprite *sprite) const
{
	if (!sprite)
		return GetDrawPoint();
	if (IsSpriteInShelf1(sprite) && IsShelfMinimized0())
		return g_ShlGlobals->m_shellMode && g_ShlGlobals->m_30 ? g_Case->GetDrawPoint() : g_Adpt->GetDrawPoint();
	return sprite->GetDrawPoint();
}

int CharacterSprite::GetAngleBetweenSprites2(AlpoSprite *from, AlpoSprite *to) const
{
	XTPoint<int> a = GetSpriteLocation1(from);
	XTPoint<int> b = GetSpriteLocation1(to);
	int angle = PtToPtAngle(&b, &a);
	if (angle == 0x7fff)
		angle = 0;
	return angle;
}

int CharacterSprite::GetDistanceFromPointToSprite2(XTPoint<int> point, AlpoSprite *sprite) const
{
	return Distance(point, GetSpriteLocation1(sprite));
}

int CharacterSprite::GetSpriteSpeed1(AlpoSprite *sprite) const
{
	if (!sprite)
		return 0;
	if (IsSpriteBeingHeldByCursor1(sprite))
		return Distance(g_ShlGlobals->m_mouse[1], g_ShlGlobals->m_mouse[0]);
	return (int)sprite->GetSpeed();
}

XTRect<int, long> CharacterSprite::GetSpriteDrawRect1(AlpoSprite *sprite) const
{
	if (!sprite)
		return g_CursorSprite->GetDrawRect();
	if (IsSpriteInShelf1(sprite) && IsShelfMinimized0()) {
		XTPoint<int> p = GetShelfPoint();
		return MakeRect(p.x - 10, p.y - 10, p.x + 10, p.y + 10);
	}
	return sprite->GetDrawRect();
}

bool CharacterSprite::IsSpriteBeingHeldByAPetOrMouse1(AlpoSprite *sprite) const
{
	pfvector<AlpoSprite *, const char *> list;
	GetAlpoList(list, ChrzMatch(eMatchAll), 0);
	for (int i = 0; i < list.GetSize(); i++) {
		if ((const AlpoSprite *)list[i] != this && list[i]->GetControlSprite() == sprite)
			return true;
	}
	return false;
}

bool CharacterSprite::IsSpriteBeingHeldByCursor1(AlpoSprite *sprite) const
{
	return sprite && (sprite->GetGrabbing() == g_CursorSprite || sprite == g_CursorSprite);
}

bool CharacterSprite::IsSpriteBeingHeldBySprite2(AlpoSprite *sprite, AlpoSprite *holder) const
{
	if (holder == g_CursorSprite)
		return IsSpriteBeingHeldByCursor1(sprite);
	return IsSpriteBeingHeldByThisPetOrMouse2(sprite, holder);
}

bool CharacterSprite::IsSpriteBeingHeldByThisPetOrMouse2(AlpoSprite *sprite, AlpoSprite *holder) const
{
	if ((IsThisAPet(holder) || IsThisAMouse(holder)) && holder->GetControlSprite() == sprite)
		return true;
	return false;
}

bool CharacterSprite::IsSpriteInShelf1(AlpoSprite *sprite) const
{
	if (sprite && sprite->GetIsMice())
		return ((MouseSprite *)sprite)->GetCurState() == 1;
	if (!IsShelfHere0())
		return false;
	return sprite && sprite->GetHostSprite() == g_Case;
}

bool CharacterSprite::IsShelfMinimized0() const
{
	return IsShelfHere0() && g_Case->m_size == 0;
}

bool CharacterSprite::IsShelfHere0() const
{
	return g_Case && GetHostArea(*g_Case) == g_Oberon.m_0004;
}

bool CharacterSprite::IsSpriteJuxtaposedWithShelf1(AlpoSprite *sprite, bool onlyEdges)
{
	if (sprite && IsShelfHere0()) {
		XTRect<int, long> rect = sprite->GetDrawRect();
		int height = Height(rect);
		XTRect<int, long> shelf = g_Case->GetDrawRect();
		bool isBeside = rect.left >= shelf.left && rect.left <= shelf.right || rect.right >= shelf.left && rect.right <= shelf.right;
		sprite->GetDrawPoint();
		bool isLevel = rect.bottom > shelf.top - height / 2 && rect.bottom < shelf.bottom;
		bool isTouching = isBeside && isLevel;
		if (onlyEdges)
			return isTouching;
		if (!isTouching) {
			if (sprite->GetDrawPoint().y <= shelf.GetCenter().y)
				return false;
		}
		return true;
	}
	return false;
}

bool CharacterSprite::IsSpriteInContainer1(AlpoSprite *sprite) const
{
	if (!sprite)
		return false;
	AlpoSprite *holder = GetSpriteHoldingThis(sprite);
	if (holder && holder->GetIsPetz())
		return false;
	return sprite->GetHostSprite() && !sprite->GetHostSprite()->GetIsPetz() || sprite->GetRooted();
}

bool CharacterSprite::IsSpriteInStrongContainer1(AlpoSprite *sprite) const
{
	if (!sprite)
		return false;
	AlpoSprite *holder = GetSpriteHoldingThis(sprite);
	if (holder && holder->GetIsPetz())
		return false;
	if (sprite->GetIsMice())
		return ((MouseSprite *)sprite)->GetCurState() == 1;
	bool isFixed = sprite->GetAdjValue((EAdj)2) == 10 && !((Sprite_Crab *)sprite)->GetIsOut();
	return !sprite->GetGrabable() && !sprite->GetNonGrabbableFlyingSprite()
		|| sprite->GetHostSprite() == g_Case && IsShelfHere0() && IsShelfMinimized0()
		|| sprite->GetRooted()
		|| isFixed
		|| sprite->GetHostSprite() && (!sprite->GetHostSprite()->m_open || GetAdjValue((EAdj)2) == 16);
}

bool CharacterSprite::IsSpriteInThisContainer2(AlpoSprite *sprite, AlpoSprite *container) const
{
	dprintf("CharacterSprite::IsSpriteInThisContainer2() - This is a crappy old function, replace!");
	return sprite && container && sprite->GetIsInside(*container);
}

bool CharacterSprite::IsSpriteAboveHorizon1(AlpoSprite *sprite) const
{
	if (!sprite)
		return false;
	bool isAbove = IsPointAboveHorizon1(GetSpriteLocation1(sprite));
	return isAbove;
}

bool CharacterSprite::IsPointAboveHorizon1(XTPoint<int> point) const
{
	return g_Oberon.m_0004->GetHorizonAt(point) > point.y;
}

bool CharacterSprite::AmIAttachedToSprite1(AlpoSprite *sprite) const
{
	return GetControlSprite() == sprite;
}

AlpoSprite *CharacterSprite::GetSpriteHoldingSprite1(AlpoSprite *sprite) const
{
	if (!sprite)
		return 0;
	return GetSpriteHoldingThis(sprite);
}

AlpoSprite *CharacterSprite::GetWhatThisSpriteIsHolding1(AlpoSprite *sprite) const
{
	if (sprite == g_CursorSprite)
		return s_UserGrab;
	if (IsThisAPet(sprite))
		return (AlpoSprite *)sprite->GetControlSprite();
	if (IsThisAMouse(sprite))
		return (AlpoSprite *)sprite->GetControlSprite();
	return 0;
}

int CharacterSprite::GetSecondsSinceFrame(long frame) const
{
	return (g_ShlGlobals->m_360 - frame) / 14;
}

bool CharacterSprite::CanIPounce() const
{
	return true;
}

bool CharacterSprite::AmIOverlappingWithSprite1(AlpoSprite *sprite) const
{
	return GetSpriteDrawRect1(sprite).DoesIsect(GetDrawRect());
}

int CharacterSprite::GetSpriteRotation1(AlpoSprite *sprite) const
{
	if (IsThisAPet(sprite))
		return sprite->m_nextBallState.m_0124;
	if (IsThisAMouse(sprite))
		return sprite->m_nextBallState.m_rotation.m_angle;
	return 0;
}

void CharacterSprite::GetGoalInfo5(AlpoSprite *sprite, int *goal, int *plan, AlpoSprite **first, AlpoSprite **second) const
{
	GoalToken *token = ((PetSprite *)sprite)->m_goalManager->GetActiveGoalToken();
	*goal = token->m_index;
	*plan = token->m_plan.m_index;
	*first = token->m_plan.m_first;
	*second = token->m_plan.m_second;
}

int CharacterSprite::PtToPtAngle(XTPoint<int> *to, XTPoint<int> *from) const
{
	int y = to->y - from->y;
	int x = to->x - from->x;
	if (x == 0 && y == 0)
		return 0x7fff;
	return NormalizeAngleFunc(ArcTan(x, y) + 64);
}

AlpoSprite *__cdecl CharacterSprite::MyGet1AlpoByAdj(bool isVisible, AlpoSprite *host, ...) const
{
	pfvector<AlpoSprite *, const char *> list;
	AdjMatch match(eMatchAll);
	va_list arguments;
	va_start(arguments, host);
	while (true) {
		EAdj adj = va_arg(arguments, EAdj);
		if (adj == (EAdj)-1)
			break;
		ETest test = va_arg(arguments, ETest);
		int value = va_arg(arguments, int);
		match.Append(adj, test, value);
	}
	va_end(arguments);
	if (!host) {
		GetAlpoList(*g_Oberon.m_0004, list, match, isVisible ? 2 : 0);
		pfvector<XTSmartPtr<PetSprite *>, const char *> pets;
		GetAlpoList(pets, PetzMatch(eMatchAll), 0);
		for (int i = 0; i < pets.GetSize(); i++)
			pets[i]->GetHostList(list, match, 0);
	} else
		GetAlpoList(*host, list, match, isVisible ? 2 : 0);
	return list.GetSize() ? list[Rand(list.GetSize())] : 0;
}

int CharacterSprite::GetAllToys(bool isVisible, AlpoSprite *host, pfvector<XTSmartPtr<AlpoSprite *>, const char *> &list, bool isCarriable, bool keep)
{
	pfvector<XTSmartPtr<AlpoSprite *>, const char *> toys;
	AdjMatch match(eMatchAll);
	match.Append((EAdj)0, eTestEqual, 6);
	match.Append((EAdj)2, eTestNotEqual, 16);
	match.Append((EAdj)2, eTestNotEqual, 28);
	if (isCarriable) {
		match.Append((EAdj)2, eTestNotEqual, 33);
		match.Append((EAdj)8, eTestAtMost, 99);
	}
	if (!host) {
		GetAlpoList(toys, match, isVisible ? 2 : 0);
		pfvector<XTSmartPtr<PetSprite *>, const char *> pets;
		GetAlpoList(pets, PetzMatch(eMatchAll), 0);
		for (int i = 0; i < pets.GetSize(); i++)
			pets[i]->GetHostList(toys, match, 0);
	} else
		GetAlpoList(*host, toys, match, isVisible ? 2 : 0);
	if (!keep)
		list.SetNull();
	for (int i = 0; i < toys.GetSize(); i++) {
		if (toys[i])
			list.Append(toys[i]);
	}
	return list.GetSize();
}

ScriptDialogState CharacterSprite::GetScriptDialogState() const
{
	return m_dialogState;
}

XSprite *CharacterSprite::GetSpritePtrFromGenericType(EScriptSpriteToken token) const
{
	XTSmartPtr<CharacterSprite *> other;
	if (token >= 100)
		return g_Oberon.FindPet(token);
	if (token >= 0 && token < 7) {
		switch (token) {
		case 0:
			return 0;
		case 1:
			return g_CursorSprite;
		case 2:
			return g_Case;
		case 3:
			if (GetOtherSuitablePet(other, (EChrz)-1))
				return other;
			return 0;
		}
	}
	return 0;
}

bool CharacterSprite::IsSafeToAttachSprite(AlpoSprite *sprite, int ball, int distance) const
{
	if (IsSpriteBeingHeldByAPetOrMouse1(sprite) || sprite->GetAdjValue((EAdj)8) == 100)
		return false;
	if (IsThisAMouse(sprite)) {
		int state = ((MouseSprite *)sprite)->GetCurState();
		if (state == 1 || state == 2)
			return false;
	} else {
		bool isHeld = false;
		if (GetIsPetz() && ((PetSprite *)this)->m_state != 33)
			isHeld = sprite->GetGrabbing() == g_CursorSprite;
		if (IsSpriteInContainer1(sprite) || isHeld)
			return false;
	}
	return IsPositionSafeToAttachSprite(sprite, ball, distance);
}

bool CharacterSprite::IsPositionSafeToAttachSprite(AlpoSprite *sprite, int ball, int distance) const
{
	XTPoint<int> p;
	if (GetIsPetz())
		p = ((CharacterSprite *)this)->GetBallPoint(ball);
	else
		p.Set(0, 0);
	XTRect<int, long> mine;
	mine.left = p.x - distance;
	mine.right = p.x + distance;
	mine.top = p.y - distance;
	mine.bottom = p.y + distance;
	XTRect<int, long> rect = GetSpriteDrawRect1(sprite);
	if (rect.left == rect.right && rect.top == rect.bottom)
		rect.Size(1, 1);
	return mine.DoesIsect(rect);
}

void CharacterSprite::AttachSprite(AlpoSprite *sprite, int ball, E3DToyAttach attach, int toyBall, AlpoSprite *other, bool b, EStackMode stack)
{
	if (!sprite)
		return;
	if (IsSpriteInContainer1(sprite))
		return;
	if (sprite == g_CursorSprite)
		return;
	if (sprite->GetAdjValue((EAdj)8) == 100)
		return;
	if (sprite->GetAdjValue((EAdj)2) == 16)
		return;
	if (!sprite->GetGrabable())
		return;
	if (IsShelfHere0()) {
		bool isAtShelf = IsSpriteJuxtaposedWithShelf1(sprite, true);
		if (IsSpriteJuxtaposedWithShelf1(this, true) != isAtShelf)
			return;
	}
	if (IsThisAMouse(sprite)) {
		int state = ((MouseSprite *)sprite)->GetCurState();
		if (state == 1 || state == 2)
			return;
	}
	DetachSprites(-1, 666);
	if (sprite->GetAdjValue((EAdj)5) == 100 && toyBall == -1) {
		sprite->GetFreeBallToAttachTo(attach, IsThisAPet(other) ? ((CharacterSprite *)other)->m_3cbc : -1, &m_3cbc, &m_3cc0);
		toyBall = m_3cbc;
		if (sprite->GetAdjValue((EAdj)0) == 6) {
			bool isPaw = false;
			if (GetIsPetz())
				isPaw = ball == MapFromUBall((UBall)20);
			((ToySprite3D *)sprite)->m_3cac = isPaw ? 1 : 0;
		}
	}
	if (sprite->GetIsPetz())
		((CharacterSprite *)sprite)->DetachSprites(-1, 666);
	else if (sprite->GetIsMice()) {
		((MouseSprite *)sprite)->m_biorhythms[1].SetVal(100);
		((CharacterSprite *)sprite)->DetachSprites(-1, 666);
	} else {
		sprite->EndControlSprite();
		sprite->SetGrabbing(this, 0);
		sprite->SetSpeed(0);
	}
	SetControlSprite(sprite, (EShiftMode)(b ? 0 : -1), stack, ball, toyBall);
	g_Oberon.MoveAlpoToHost(*sprite, *(Host *)this, 0);
}

void CharacterSprite::DetachSprites(int speed, int angle)
{
	if (GetControlSprite()) {
		AlpoSprite *sprite = (AlpoSprite *)GetControlSprite();
		ScriptSprite::EndControlSprite();
		if (sprite) {
			if (sprite->GetIsMice())
				LetGo((MouseSprite *)sprite);
			if (sprite->GetIsToyz()) {
				sprite->SetGrabbing(0, this);
				sprite->SetSpeed(0);
			}
			if (speed != -1 && !IsThisAPet(sprite) && !IsThisAMouse(sprite)) {
				sprite->SetSpeed(speed);
				if (angle == 666)
					angle = Rand(256) - 128;
				sprite->SetAngle(angle);
			}
			g_Oberon.MoveAlpoToHere(*sprite, -1);
		}
		if (GetIsPetz()) {
			PetSprite *pet = (PetSprite *)this;
			if (pet->m_internals.m_carrying)
				pet->SetPetIAmCarrying(0);
			if (sprite) {
				if (Abs(GetSpriteRotation1(this)) < 64)
					sprite->SetDepth(this, 3);
				else
					sprite->SetDepth(this, 0);
				pet->m_recentFlags.m_24 = XTSmartPtr<AlpoSprite *>(sprite);
			}
		}
	}
}

void CharacterSprite::EnterBackyard()
{
	if (g_ShlGlobals->m_2c8 == this) {
		XTSmartPtr<CharacterSprite *> other;
		if (GetOtherSuitablePet(other, (EChrz)-1))
			g_ShlGlobals->m_2c8 = other;
		else
			g_ShlGlobals->m_2c8 = 0;
	}
	if (((PetSprite *)this)->m_internals.m_dependentID != -1)
		g_Oberon.FindPet(((PetSprite *)this)->m_internals.m_dependentID)->EnterBackyard();
	SetShouldIBeDeleted(true);
}

bool CharacterSprite::CanISnagHang() const
{
	return true;
}

void CharacterSprite::ResetEyelids()
{
	m_fudgers[6].Reset();
	m_fudgers[7].Reset();
	m_fudgers[8].Reset();
	m_fudgers[9].Reset();
	m_fudgers[7].SetAimTarget(20);
	m_fudgers[6].SetAimTarget(20);
	m_fudgers[9].SetAimTarget(0);
	m_fudgers[8].SetAimTarget(0);
}

void CharacterSprite::LookAtRandomPoint()
{
	SetHeadTracking(false, 0, (HeadTrackMode)0, 2500, false);
	XTPoint<int> p;
	int width = GetSpriteDrawRect1(this).right - GetSpriteDrawRect1(this).left;
	if (!width)
		width = 1;
	p.x = GetSpriteDrawRect1(this).left + Random() % width;
	int height = GetSpriteDrawRect1(this).bottom - GetSpriteDrawRect1(this).top;
	if (!height)
		height = 1;
	p.y = GetSpriteDrawRect1(this).top + Random() % height;
	SetHeadTarget(&p, 0);
}

void CharacterSprite::LookAtUser()
{
	SetHeadTracking(false, 0, (HeadTrackMode)0, 2500, false);
	m_fudgers[3].SetAimTarget(-m_nextBallState.m_rotation.m_angle);
	m_fudgers[4].SetAimTarget(0);
	m_fudgers[5].SetAimTarget(0);
	m_nextBallState.m_0088 = 2;
	m_nextBallState.m_eyeGrow = 0;
}

void CharacterSprite::LookForward()
{
	SetHeadTracking(false, 0, (HeadTrackMode)0, 2500, false);
	m_fudgers[3].SetAimTarget(0);
	m_fudgers[4].SetAimTarget(0);
	m_fudgers[5].SetAimTarget(0);
}

void CharacterSprite::EyesNormal()
{
	m_fudgers[7].SetAimTarget(20);
	m_fudgers[6].SetAimTarget(20);
	m_fudgers[9].SetAimTarget(10);
	m_fudgers[8].SetAimTarget(10);
}

void CharacterSprite::EyesClosed()
{
	m_fudgers[7].SetAimTarget(100);
	m_fudgers[6].SetAimTarget(100);
}

void CharacterSprite::EyesWideOpen()
{
	m_fudgers[7].SetAimTarget(0);
	m_fudgers[6].SetAimTarget(0);
}

void CharacterSprite::EyesSad()
{
	m_fudgers[7].SetAimTarget(30);
	m_fudgers[6].SetAimTarget(30);
	m_fudgers[9].SetAimTarget(40);
	m_fudgers[8].SetAimTarget(40);
}

void CharacterSprite::EyesMean()
{
	m_fudgers[7].SetAimTarget(30);
	m_fudgers[6].SetAimTarget(30);
	m_fudgers[9].SetAimTarget(-40);
	m_fudgers[8].SetAimTarget(-40);
}

void CharacterSprite::EyesPleased()
{
	m_fudgers[7].SetAimTarget(65);
	m_fudgers[6].SetAimTarget(65);
	m_fudgers[9].SetAimTarget(20);
	m_fudgers[8].SetAimTarget(20);
}

void CharacterSprite::EyesTired()
{
	m_fudgers[7].SetAimTarget(70);
	m_fudgers[6].SetAimTarget(70);
	m_fudgers[9].SetAimTarget(10);
	m_fudgers[8].SetAimTarget(10);
}

void CharacterSprite::GetOrientationInfo(int ball, XTPoint<int> *mine, AlpoSprite *sprite, XTPoint<int> *others, FacingDirection *facing, XTPoint<int> *way)
{
	bool isInShelf = IsSpriteInShelf1(sprite);
	int rotation = GetSpriteRotation1(this);
	if (!isInShelf) {
		if (rotation >= -96 && rotation <= -32)
			*facing = (FacingDirection)2;
		else if (rotation >= -32 && rotation <= 32)
			*facing = (FacingDirection)1;
		else if (rotation >= 32 && rotation <= 96)
			*facing = (FacingDirection)0;
		else
			*facing = (FacingDirection)3;
	} else {
		if (rotation >= 64 && rotation <= 96)
			*facing = (FacingDirection)2;
		else if (rotation >= 96 || rotation <= -96)
			*facing = (FacingDirection)1;
		else
			*facing = (FacingDirection)(rotation <= -64 ? 0 : 3);
	}
	*mine = GetBallPoint(ball);
	XTPoint<int> there = GetSpriteLocation1(sprite);
	*others = there;
	way->x = there.x - mine->x;
	way->y = others->y - mine->y;
}

bool CharacterSprite::ArePointsTooFarApart(XTPoint<int> a, XTPoint<int> b, int distance) const
{
	return Abs(a.x - b.x) > distance || Abs(a.y - b.y) > distance;
}

XTPoint<int> CharacterSprite::GetAndrewFuturePoint(int frames, XTPoint<int> now, XTPoint<int> before)
{
	return MakePoint((now.x - before.x) * frames + now.x, (now.y - before.y) * frames + now.y);
}

XTPoint<int> CharacterSprite::ProjectPointGivenRotation(XTPoint<int> point, int rotation, XTPoint<int> way, bool setArc)
{
	XTPoint<int> start = point;
	if (way.x)
		ProjectPoint(&point, AddAngles(rotation, 64), way.x);
	if (way.y)
		ProjectPoint(&point, rotation, way.y);
	int angle = PtToPtAngle(&point, &start);
	if (setArc && GetIsPetz()) {
		((PetSprite *)this)->m_locomote.m_lowest = AddAngles(angle, -32);
		((PetSprite *)this)->m_locomote.m_highest = AddAngles(angle, 32);
	}
	return point;
}

bool CharacterSprite::AreWeNearPetDoor() const
{
	Sprite_Door *door = GetDoor();
	if (!door)
		return false;
	XTPoint<int> here = GetSpriteLocation1((AlpoSprite *)this);
	return Distance(door->m_3c70.GetCenter(), here) < 75;
}

bool CharacterSprite::GetStrongestTerritoryMarking(XTPoint<int> *place)
{
	int strongest = -1;
	int most = 0;
	XTPoint<int> here = GetSpriteLocation1(this);
	for (int i = 0; i < 2; i++) {
		const TerritoryMarking &marking = s_TerritoryMarkings[i];
		if (marking.m_id && marking.m_id != m_loadInfo.m_id) {
			int strength = Max(marking.m_strength / Max(Distance(marking.m_place, here) / 10, 1), 1);
			if (strongest == -1 || strength > most) {
				strongest = i;
				most = strength;
			}
		}
	}
	if (strongest != -1) {
		*place = s_TerritoryMarkings[strongest].m_place;
		return true;
	}
	return false;
}

void CharacterSprite::SetTerritoryMarking(XTPoint<int> place, int strength)
{
	int unused = -1;
	int oldest = -1;
	int frame = 0;
	for (int i = 0; i < 2 && unused == -1; i++) {
		if (!s_TerritoryMarkings[i].m_id)
			unused = i;
		// the number of the pet, not the frame: one of the original's mistakes
		if (!frame || frame > s_TerritoryMarkings[i].m_id) {
			frame = s_TerritoryMarkings[i].m_frame;
			oldest = i;
		}
	}
	if (unused == -1)
		unused = oldest;
	s_TerritoryMarkings[unused].m_place = place;
	s_TerritoryMarkings[unused].m_strength = strength;
	s_TerritoryMarkings[unused].m_used = true;
	s_TerritoryMarkings[unused].m_id = m_loadInfo.m_id;
	s_TerritoryMarkings[unused].m_frame = g_ShlGlobals->m_360;
}

AlpoSprite *CharacterSprite::GetHoleToBuryInto()
{
	AlpoSprite *hole = 0;
	pfvector<AlpoSprite *, const char *> holes;
	AdjMatch match(eMatchAll);
	match.Append((EAdj)2, eTestEqual, 16);
	int n = GetAlpoList(holes, match, 0);
	for (int i = 0; i < n; i++) {
		if (holes[i] && holes[i]->GetAdjValue((EAdj)8) > 0) {
			hole = holes[i];
			break;
		}
	}
	if (!hole && n >= 2) {
		if (n > 0)
			hole = holes[Rand(n)];
	}
	return hole;
}

AlpoSprite *CharacterSprite::GetHoleToDigUp()
{
	AlpoSprite *hole = 0;
	pfvector<AlpoSprite *, const char *> holes;
	AdjMatch match(eMatchAll);
	match.Append((EAdj)2, eTestEqual, 16);
	int n = GetAlpoList(holes, match, 0);
	for (int i = 0; i < n; i++) {
		if (holes[i] && holes[i]->GetHostSize(0)) {
			hole = holes[i];
			break;
		}
	}
	return hole;
}

AlpoSprite *CharacterSprite::GetBasketNearby()
{
	pfvector<AlpoSprite *, const char *> baskets;
	int n = GetAlpoList(baskets, BaskMatch(eMatchAll), 0);
	for (int i = 0; i < n; i++) {
		XTPoint<int> here = GetSpriteLocation1(this);
		XTRect<int, long> rect = GetSpriteDrawRect1(baskets[i]);
		rect.Offset(0, -50);
		if (rect.Contains(here))
			return baskets[i];
	}
	return 0;
}

AlpoSprite *CharacterSprite::GetNewSSProp()
{
	if (DownloadInfo::s_DownloadedToyz.GetSize() <= 0)
		return 0;
	const char *file = DownloadInfo::s_DownloadedToyz[Rand(DownloadInfo::s_DownloadedToyz.GetSize())].m_displayName;
	cprintf(0x40, "GetNewSSProp: Attempting to choose toy %s", file);
	ToySprite *toy = dynamic_cast<ToySprite *>(XDownload::DLLNew((ELoadType)2, file, 0));
	if (toy) {
		toy->InitToy(true, 0);
		toy->m_loadInfo.m_flags |= 0x200;
		if (toy->GetAdjValue((EAdj)0) != 6 || toy->GetAdjValue((EAdj)2) == 9 || toy->GetAdjValue((EAdj)8) == 100
			|| toy->GetDontBringToScreenSaver()) {
			delete toy;
			return 0;
		}
		cprintf(0x40, "GetNewSSProp: picked toy %s", file);
		if (toy->GetAdjValue((EAdj)2) == 20)
			((Sprite_PCan *)toy)->SetColor(Rand(14));
		if (toy->GetAdjValue((EAdj)2) == 19)
			((Sprite_PBru *)toy)->SetColor(Rand(14));
		g_Oberon.MoveAlpoToHere(*toy, -1);
		if (GetIsPetz())
			AttachSprite(toy, MapFromUBall((UBall)3), (E3DToyAttach)0, -1, 0, true, (EStackMode)0);
		toy->SetUsed(this);
	}
	return toy;
}

void CharacterSprite::ReturnSSProp()
{
	AlpoSprite *toy = (AlpoSprite *)(ScriptSprite *)m_3300;
	if (toy && toy->GetAdjValue((EAdj)4) != 100) {
		DetachSprites(-1, 666);
		cprintf(0x40, "ReturnSSProp: Killing %s", toy->m_loadInfo.m_displayName);
		toy->SetShouldIBeDeleted(true);
	}
}

bool CharacterSprite::IsUserHoldingBrush() const
{
	bool isBrush = false;
	AlpoSprite *toy = GetWhatThisSpriteIsHolding1(g_CursorSprite);
	if (toy && toy->GetAdjValue((EAdj)2) == 6)
		isBrush = true;
	return isBrush;
}

// guessed: the sprites of the scene, through the form with a host; GetPillowWeWereDroppedOn matches with it and not without
template <class T> inline int GetSceneList(pfvector<T, const char *> &list, const Match &match, int flags)
{
	return GetAlpoList(*g_Oberon.m_0004, list, match, flags);
}

AlpoSprite *CharacterSprite::GetPillowWeWereDroppedOn()
{
	XTPoint<int> here = GetDrawPoint();
	here.y = GetDrawRect().bottom + 15;
	pfvector<AlpoSprite *, const char *> pillows;
	AdjMatch match(eMatchAll);
	match.Append((EAdj)8, eTestAtLeast, 75);
	match.Append((EAdj)23, eTestAtLeast, 75);
	int n = GetSceneList(pillows, match, 0);
	for (int i = 0; i < n; i++) {
		XTRect<int, long> rect = GetSpriteDrawRect1(pillows[i]);
		rect.bottom += 40;
		if (rect.Contains(here))
			return pillows[i];
	}
	return 0;
}

int CharacterSprite::MapBiorhythmToRange(PetBiorhythm biorhythm, int from, int to)
{
	if (GetIsPetz())
		return Map0To100ToRange(((PetSprite *)this)->GetPetBiorhythm2(this, biorhythm), from, to);
	return 0;
}

int CharacterSprite::MapTraitToRange(BehaviorTrait trait, int from, int to)
{
	DataValue value;
	GetPersonality()->GetBehavioralAttitude(trait, value);
	return Map0To100ToRange(value.GetValue(), from, to);
}

int CharacterSprite::Map0To100ToRange(int value, int from, int to)
{
	bool isBackwards = false;
	if (to <= from) {
		int old = to;
		to = from;
		from = old;
		isBackwards = true;
	}
	double range = to - from;
	double part = value * 0.01;
	if (isBackwards)
		part = 1 - part;
	part *= range;
	return (int)part + from;
}

int CharacterSprite::MapValueTo0To100Range(int value, int from, int to)
{
	bool isBackwards = false;
	if (to <= from) {
		int old = to;
		to = from;
		from = old;
		isBackwards = true;
	}
	double part = (double)value / (double)(to - from);
	if (isBackwards)
		part = 1 - part;
	return (int)(part * 100);
}

int CharacterSprite::GetTraitValue2(const CharacterSprite *sprite, BehaviorTrait trait)
{
	DataValue value;
	sprite->GetPersonality()->GetBehavioralAttitude(trait, value);
	return value.GetValue();
}

void CharacterSprite::IncrementTraitValue3(const CharacterSprite *, BehaviorTrait, int)
{
}

void CharacterSprite::DecrementTraitValue3(const CharacterSprite *, BehaviorTrait, int)
{
}

bool CharacterSprite::GetOtherPetSprites(pfvector<XTSmartPtr<CharacterSprite *>, const char *> &list, EChrz kind) const
{
	pfvector<AlpoSprite *, const char *> pets;
	if (kind == -1)
		GetAlpoList(pets, PetzMatch(eMatchAll), 2);
	else
		GetAlpoList(pets, AdjMatch((EAdj)1, eTestEqual, kind), 2);
	for (int i = 0; i < pets.GetSize(); i++) {
		if ((const AlpoSprite *)pets[i] != this)
			list.Append((CharacterSprite *)pets[i]);
	}
	return list.GetSize() != 0;
}

bool CharacterSprite::GetOtherSuitablePet(XTSmartPtr<CharacterSprite *> &other, EChrz) const
{
	pfvector<XTSmartPtr<CharacterSprite *>, const char *> pets;
	if (GetOtherPetSprites(pets, (EChrz)-1)) {
		if (m_3cd8 && m_3cd8->GetIsPetz()) {
			other = m_3cd8;
			return true;
		}
		for (int i = 0; i < pets.GetSize(); i++) {
			if (!pets[i]->GetIsDependent()) {
				other = pets[i];
				return true;
			}
		}
	}
	other = XTSmartPtr<CharacterSprite *>(0);
	return false;
}

int __cdecl CharacterSprite::GetPetDistanceSort(const void *a, const void *b)
{
	int first = s_DistanceSortReference->GetDistanceToSprite1((AlpoSprite *)a);
	int second = s_DistanceSortReference->GetDistanceToSprite1((AlpoSprite *)b);
	if (first < second)
		return 1;
	return first > second ? -1 : 0;
}

bool CharacterSprite::IsMicOn() const
{
	return VoiceRec::s_Self->m_listening;
}

CharacterVoiceFocus::CharacterVoiceFocus()
{
	Clear();
}

CharacterVoiceFocus::CharacterVoiceFocus(const CharacterVoiceFocus &other) : m_sprite(other.m_sprite), m_frame(other.m_frame)
{
}

CharacterVoiceFocus &CharacterVoiceFocus::operator=(const CharacterVoiceFocus &other)
{
	m_sprite = other.m_sprite;
	m_frame = other.m_frame;
	return *this;
}

bool CharacterVoiceFocus::operator==(const CharacterVoiceFocus &other) const
{
	return m_sprite == other.m_sprite && m_frame == other.m_frame;
}

void CharacterVoiceFocus::Clear()
{
	m_sprite = 0;
	m_frame = 0;
}

void CharacterVoiceFocus::Update()
{
	if (m_sprite && g_ShlGlobals->m_360 - m_frame > 140)
		Clear();
}

void CharacterSprite::DoPhysics()
{
}
