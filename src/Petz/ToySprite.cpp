// The toys: flat ones of pictures, and round ones of balls that a pet can carry and tug at.
#include "PetzCommon.h"
#include <math.h>
#include <stdlib.h>
#include "XStruct.h"
#include "Sprites.h"
#include "Affinity.h"
#include "Area.h"
#include "Filmstrip.h"
#include "PetzMatch.h"
#include "ShlGlobals.h"
#include "Sprite_CClo.h"
#include "Sprite_TClo.h"
#include "XLinez.h"

static const double c_Alpo_MinThrowSpeed = 30;

#define TOY_DIR "\\Art\\Sprites\\Toyz\\"

// guessed: how far two points are from each other
inline int Distance(const XTPoint<int> &from, const XTPoint<int> &to)
{
	int x = to.x - from.x;
	int y = to.y - from.y;
	return _fround(sqrt((double)(y * y + x * x)));
}

// guessed: that the second distance in AlignToPoints lies one function deeper than the first is proven, _fround is
// called there
inline int GetLength(const XTPoint<int> &first, const XTPoint<int> &second) { return Distance(second, first); }

// guessed: that one call in place more stands in FindClosestPet is proven, what it is not
inline bool IsLess(int a, int b) { return a < b; }

// guessed: the way from one point to another; that it is a function is supported by MoreAwayFrameTo
inline void MoveRect(XTRect<int, long> &rect, const XTPoint<int> &to, const XTPoint<int> &from) { rect += to - from; }

// guessed: as MakePoint, but y is written first, as in AlpoSprite.cpp
inline XTPoint<int> PointOf(int x, int y)
{
	XTPoint<int> p;
	p.y = y;
	p.x = x;
	return p;
}

ToySprite::ToySprite()
{
	m_awayFilmstrip = 0;
}

void ToySprite::InitToy(bool b, Host *host)
{
	InitAlpoSprite(m_loadInfo, (EType)6);
	m_3b70 = 0;
	m_3b7c = true;
	InitToyResources();
	InitToyExtraCode(b, host);
	g_Oberon.AddAlpo(*this);
	InitToyHostStuff();
	FixRects(false);
}

void ToySprite::InitToyResources()
{
	char tag[256];
	char file[256];
	LoadString(*(m_libraries ? m_libraries->GetInstanceList() : &s_NullLibInstance), 1002, tag, sizeof(tag));
	sprintf(file, "%s%s\\%s.flm", TOY_DIR, tag, tag);
	m_filmstrip = new Filmstrip(m_libraries);
	m_filmstrip->LoadFilmstrip(file);
	m_filmstrip->SetIndex(0);
	sprintf(file, "%s%s\\%s_Away.flm", TOY_DIR, tag, tag);
	m_awayFilmstrip = new Filmstrip(m_libraries);
	m_awayFilmstrip->LoadFilmstrip(file);
	m_awayFilmstrip->SetIndex(0);
	sprintf(file, "%s%s\\Sounds_%s.txt", TOY_DIR, tag, tag);
	XSoundInit(file);
	sprintf(file, "%s%s\\BEvent_%s.txt", TOY_DIR, tag, tag);
	GetBannerDataFromFile(file, m_banners);
}

void ToySprite::RunUpdate()
{
	AlpoSprite::RunUpdate();
	UpdateFilmstripAndRect();
}

void ToySprite::RunClicksGrabbed(const char *grabbed)
{
	AlpoSprite::RunClicksGrabbed(grabbed);
	if (m_3666 && m_filmstrip && GetAdjValue((EAdj)5) == -1) {
		m_filmstrip->Reset(true);
		m_filmstrip->PushGroup(grabbed ? grabbed : "GrabbedA");
		UpdateFilmstripAndRect();
	}
	if (m_banners.GetSize())
		s_BEvent = m_banners[0];
}

void ToySprite::RunClicksDropped(const char *dropped, const char *resting)
{
	AlpoSprite::RunClicksDropped(dropped, resting);
	if (m_3666 && m_filmstrip && GetAdjValue((EAdj)5) == -1) {
		m_filmstrip->Reset(false);
		m_filmstrip->PushGroup(dropped ? dropped : "DroppedA");
		m_filmstrip->PushGroup(resting ? resting : "RestingA");
	} else
		ClipToPlaypen();
}

void ToySprite::MoveAwayFrameTo(int picture, XTRect<int, long> &place, XTPoint<int> &offset)
{
	MoreAwayFrameTo(m_awayFilmstrip->GetCommentIndex("AwayA") + picture, place, offset);
}

// The picture stands on the bottom of its place, in the middle, and is moved in if it is too far to one side.
void ToySprite::MoreAwayFrameTo(short index, XTRect<int, long> &place, XTPoint<int> &offset)
{
	XTRect<int, long> rect;
	rect = m_awayFilmstrip->GetBounds(index);
	MoveRect(rect, place.GetCenter(), rect.GetCenter());
	rect += PointOf(offset.x, offset.y - rect.bottom + place.bottom);
	if (rect.right > place.right)
		rect += MakePoint(place.right - rect.right, 0);
	if (rect.left < place.left)
		rect += MakePoint(place.left - rect.left, 0);
	m_awayFilmstrip->SetIndex(index);
	SetDrawRect(rect);
	FixRects(false);
}

void ToySprite::DrawAwayFrameTo(XDrawPort *port)
{
	XTRect<int, long> rect = GetDrawRect();
	m_awayFilmstrip->DrawFilmstripImage(m_awayFilmstrip->GetIndex(), port, &rect, &rect, 253, false);
}

void ToySprite::AddInHostExtraCode(Host &host)
{
	AlpoSprite::AddInHostExtraCode(host);
	if (m_filmstrip && m_3666 && GetAdjValue((EAdj)4) == -1 && GetAdjValue((EAdj)5) == -1 && host.m_open != 3)
		UpdateFilmstripAndRect();
}

void ToySprite::RemInHostExtraCode(Host &host, const char *grabbed, const char *resting)
{
	AlpoSprite::RemInHostExtraCode(host, grabbed, resting);
	if (m_filmstrip && m_3666 && GetAdjValue((EAdj)4) == -1 && GetAdjValue((EAdj)5) == -1) {
		if (GetGrabbing() && (GetGrabbing() == g_CursorSprite || m_3314)) {
			m_filmstrip->Reset(false);
			m_filmstrip->PushGroup(grabbed ? grabbed : "GrabbedA");
			if (GetGrabbing() == g_CursorSprite)
				RunUpdateGrabbed();
		} else {
			m_filmstrip->Reset(false);
			m_filmstrip->PushGroup(resting ? resting : "RestingA");
		}
	}
}

AlignToyPoints::AlignToyPoints()
{
	m_canShrink = false;
	m_canStretch = false;
	m_firstBall = -1;
	m_secondBall = -1;
	m_isFirstHeld = true;
	m_isSecondHeld = false;
	m_preRotation = NOT_GIVEN;
	m_preRoll = NOT_GIVEN;
	m_preTilt = NOT_GIVEN;
	m_maxLength = -1;
}

ToySprite3D::ToySprite3D()
{
	m_mouthBall = -1;
	m_3c74 = -1;
	m_canBeTugged = false;
	m_maxLength = 1000;
	m_preTilt[0] = 12;
	m_preRotation[0] = 0;
	m_preRoll[0] = 64;
	m_preTilt[1] = 0;
	m_preRotation[1] = 0;
	m_preRoll[1] = 0;
	m_preTilt[2] = 0;
	m_preRotation[2] = -64;
	m_preRoll[2] = 0;
	m_linez = 0;
	m_tuggingPet = 0;
	m_3cac = 1;
}

ToySprite3D::~ToySprite3D()
{
	SafeDelete(m_linez);
}

void ToySprite3D::InitToyResources()
{
	char tag[256];
	char file[256];
	LoadString(*(m_libraries ? m_libraries->GetInstanceList() : &s_NullLibInstance), 1002, tag, sizeof(tag));
	sprintf(file, "%s%s\\%s_Away.flm", TOY_DIR, tag, tag);
	m_awayFilmstrip = new Filmstrip(m_libraries);
	m_awayFilmstrip->LoadFilmstrip(file);
	m_awayFilmstrip->SetIndex(0);
	sprintf(file, "%s%s\\Sounds_%s.txt", TOY_DIR, tag, tag);
	XSoundInit(file);
	sprintf(file, "%s%s\\BEvent_%s.txt", TOY_DIR, tag, tag);
	GetBannerDataFromFile(file, m_banners);
}

void ToySprite3D::InitToyLnzAndScp(const char *name, unsigned int id, const char *base)
{
	char linez[256] = "";
	char directory[256] = "";
	char scripts[256] = "";
	SetAdjValue((EAdj)5, 100);
	sprintf(linez, "\\PtzFiles\\%s\\%s.lnz", base ? base : name, name);
	sprintf(directory, "\\PtzFiles\\%s\\", base ? base : name);
	sprintf(scripts, "\\PtzFiles\\%s\\%s.scp", base ? base : name, name);
	m_linez = new Linez(m_libraries);
	m_linez->LoadLinezFile(linez, 0, 0);
	InitScriptSprite(directory, *m_linez, name, id, (ScriptSpriteInitMode)2);
	LoadScripts(scripts, 0, 0, 0);
	m_fudgers[2].SetLowerLim(-128);
	m_fudgers[0].SetLowerLim(-128);
	m_fudgers[1].SetLowerLim(-128);
	m_fudgers[2].SetUpperLim(128);
	m_fudgers[0].SetUpperLim(128);
	m_fudgers[1].SetUpperLim(128);
	m_nextBallState.m_petScale = m_ballz->m_owner->m_linez->m_defaultScale1;
	m_nextBallState.m_ballScale = m_ballz->m_owner->m_linez->m_defaultScale2;
	SetXYZRotation(GetRestingX(true), GetRestingY(true), GetRestingZ(true), true);
	m_ballState = m_nextBallState;
	PopScript();
}

void ToySprite3D::RunUpdate()
{
	AlpoSprite::RunUpdate();
	if (GetSpeed() > c_Alpo_MinThrowSpeed) {
		if (GetBounced())
			Toss();
	} else if (GetAdjValue((EAdj)10) == 3) {
		Rest(false);
		m_fudgers[2].SetIsAimOff(false);
		m_fudgers[0].SetIsAimOff(false);
		m_fudgers[1].SetIsAimOff(false);
		PopScriptOnHoldPoint();
		FixRects(false);
	}
}

void ToySprite3D::RunClicksGrabbed(const char *grabbed)
{
	ToySprite::RunClicksGrabbed(grabbed);
	m_3358 = GetGrabbing() == g_CursorSprite ? g_CursorSprite : 0;
}

void ToySprite3D::RunClicksDropped(const char *dropped, const char *resting)
{
	ToySprite::RunClicksDropped(dropped, resting);
	m_3358 = 0;
	m_tuggingPet = 0;
	if (GetSpeed() > c_Alpo_MinThrowSpeed)
		Toss();
	else
		Rest(true);
}

void ToySprite3D::RunUpdateTugging()
{
	if (GetGrabbing()) {
		if (GetGrabbing() == g_CursorSprite) {
			PetSprite *pet = m_tuggingPet;
			if (pet) {
				m_fudgers[39].SetAimTarget(m_preRotation[0]);
				m_fudgers[40].SetAimTarget(m_preRoll[0]);
				m_fudgers[41].SetAimTarget(m_preTilt[0]);
				if (m_canBeTugged) {
					AlignToyPoints points;
					points.m_canStretch = true;
					points.m_canShrink = true;
					points.m_isFirstHeld = true;
					points.m_isSecondHeld = false;
					XTPoint<int> mouth;
					pet->m_ballz->GetBallOffset(&mouth, &pet->m_nextBallState, pet->GetDrawRect(), pet->MapFromUBall(GetSnapToUBall()));
					AlignToPoints(&pet->m_nextBallState, mouth, g_ShlGlobals->m_mouse[0], &points);
				} else {
					AlignHeldToyToPet(pet);
					PutToyInMouth(pet);
				}
			} else {
				pet = FindClosestPet();
				if (pet) {
					AlignToyPoints points;
					points.m_isFirstHeld = true;
					points.m_canStretch = true;
					points.m_canShrink = false;
					points.m_isSecondHeld = false;
					XTPoint<int> mouth;
					pet->m_ballz->GetBallOffset(&mouth, &pet->m_nextBallState, pet->GetDrawRect(), pet->MapFromUBall(GetSnapToUBall()));
					AlignToPoints(&pet->m_nextBallState, mouth, g_ShlGlobals->m_mouse[0], &points);
					PutToyInHand();
				} else {
					m_3358 = g_CursorSprite;
					m_fudgers[41].SetAimTarget(0);
					m_fudgers[39].SetAimTarget(0);
					m_fudgers[40].SetAimTarget(0);
				}
			}
		} else if (!m_tuggingPet)
			Rest(true);
		ClipToPlaypen();
	}
}

void ToySprite3D::AlignToPet(PetSprite *pet, bool isNow, bool isWithHead, bool keepsRotation)
{
	XTPoint<int> first;
	XTPoint<int> second;
	if (m_3cac == 2) {
		AlignToyPoints points;
		pet->m_ballz->GetBallOffset(&first, &pet->m_nextBallState, pet->GetDrawRect(), pet->MapFromUBall((UBall)21));
		pet->m_ballz->GetBallOffset(&second, &pet->m_nextBallState, pet->GetDrawRect(), pet->MapFromUBall((UBall)20));
		points.m_canStretch = false;
		points.m_canShrink = false;
		points.m_isFirstHeld = false;
		points.m_isSecondHeld = false;
		AlignToPoints(&pet->m_nextBallState, first, second, &points);
	} else if (m_3cac == 3) {
		m_fudgers[41].SetAimTarget(12);
		m_fudgers[40].SetAimTarget(64);
		XTPoint<int> &paw = first;
		XTPoint<int> &mouth = second;
		pet->m_ballz->GetBallOffset(&paw, &pet->m_nextBallState, pet->GetDrawRect(), pet->MapFromUBall((UBall)20));
		pet->m_ballz->GetBallOffset(&mouth, &pet->m_nextBallState, pet->GetDrawRect(), pet->MapFromUBall(GetSnapToUBall()));
		XTVector3<int, long> d;
		d.x = mouth.x - paw.x;
		d.y = paw.y - mouth.y;
		d.z = theCosTable[m_nextBallState.m_rotation.m_angle + 128] / 5;
		int length = (int)sqrt(d.z * d.z + d.y * d.y);
		if ((length || d.x) && (d.z || d.y)) {
			int roll = ArcTan(d.x, length);
			int tilt = ArcTan(d.y, d.z);
			m_fudgers[1].SetAimTarget(roll - 64);
			m_fudgers[2].SetAimTarget(tilt);
		}
		PutToyInMouth(pet);
	} else {
		int tilt = NormalizeAngleFunc((isWithHead ? pet->m_nextBallState.m_head.m_tilt : 0) + pet->m_nextBallState.m_rotation.GetTilt());
		int rotation = keepsRotation ? 666 : NormalizeAngleFunc((isWithHead ? pet->m_nextBallState.m_head.m_rotation : 0) + pet->m_nextBallState.m_rotation.GetAngle());
		int roll = NormalizeAngleFunc((isWithHead ? pet->m_nextBallState.m_head.m_cock : 0) + pet->m_nextBallState.m_rotation.GetRoll());
		SetXYZRotation(tilt, rotation, roll, isNow);
		m_fudgers[39].SetAimTarget(m_preRotation[m_3cac + 1]);
		m_fudgers[40].SetAimTarget(m_preRoll[m_3cac + 1]);
		m_fudgers[41].SetAimTarget(m_preTilt[m_3cac + 1]);
	}
	pet->SetDirty(GetDrawRect(), false);
	pet->SetDirty(m_dirty, false);
}

PetSprite *ToySprite3D::FindClosestPet()
{
	pfvector<PetSprite *, const char *> pets;
	if (GetAlpoList(pets, PetzMatch(eMatchAll), 0)) {
		int closest = 0;
		int least = 0x7fffffff;
		for (int i = 0; i < pets.GetSize(); i++) {
			int distance = GetToyDistFromPetMouth(pets[i]);
			if (IsLess(distance, least)) {
				least = distance;
				closest = i;
			}
		}
		return pets[closest];
	}
	return 0;
}

void ToySprite3D::PutToyInMouth(PetSprite *pet)
{
	XTPoint<int> ball;
	XTPoint<int> mouth;
	m_ballz->GetBallOffset(&ball, &m_nextBallState, GetDrawRect(), m_mouthBall);
	pet->m_ballz->GetBallOffset(&mouth, &pet->m_nextBallState, pet->GetDrawRect(), pet->MapFromUBall(GetSnapToUBall()));
	XTRect<int, long> rect;
	rect = GetDrawRect();
	rect += mouth - ball;
	SetDrawRect(rect);
}

void ToySprite3D::PutToyInHand()
{
	XTPoint<int> ball;
	m_ballz->GetBallOffset(&ball, &m_nextBallState, GetDrawRect(), m_3c74);
	XTRect<int, long> rect;
	rect = GetDrawRect();
	rect += g_ShlGlobals->m_mouse[0] - ball;
	SetDrawRect(rect);
}

void ToySprite3D::AlignHeldToyToPet(PetSprite *pet)
{
	XTPoint<int> mouth;
	pet->m_ballz->GetBallOffset(&mouth, &pet->m_nextBallState, pet->GetDrawRect(), pet->MapFromUBall(GetSnapToUBall()));
	XTVector3<int, long> d;
	d.x = mouth.x - g_ShlGlobals->m_mouse[0].x;
	d.y = g_ShlGlobals->m_mouse[0].y - mouth.y;
	d.z = theCosTable[m_nextBallState.m_rotation.m_angle + 128] / 5;
	int length = (int)sqrt(d.z * d.z + d.y * d.y);
	if ((length || d.x) && (d.z || d.y)) {
		int roll = ArcTan(d.x, length);
		int tilt = ArcTan(d.y, d.z);
		m_fudgers[1].SetAimTarget(roll - 64);
		m_fudgers[2].SetAimTarget(tilt);
	}
	PutToyInHand();
}

int ToySprite3D::GetToyDistFromPetMouth(PetSprite *pet)
{
	XTPoint<int> ball;
	XTPoint<int> mouth;
	m_ballz->GetBallOffset(&ball, &m_nextBallState, GetDrawRect(), m_mouthBall);
	pet->m_ballz->GetBallOffset(&mouth, &pet->m_nextBallState, pet->GetDrawRect(), pet->MapFromUBall(GetSnapToUBall()));
	float x = mouth.x - ball.x;
	float y = mouth.y - ball.y;
	return (int)sqrtf(y * y + x * x);
}

int ToySprite3D::GetHandDistFromPetMouth(PetSprite *pet)
{
	XTPoint<int> hand = g_ShlGlobals->m_mouse[0];
	XTPoint<int> mouth;
	pet->m_ballz->GetBallOffset(&mouth, &pet->m_nextBallState, pet->GetDrawRect(), pet->MapFromUBall(GetSnapToUBall()));
	float x = mouth.x - hand.x;
	float y = mouth.y - hand.y;
	return (int)sqrtf(y * y + x * x);
}

int ToySprite3D::GetHandDistFromHandBall()
{
	XTPoint<int> hand = g_ShlGlobals->m_mouse[0];
	XTPoint<int> ball;
	m_ballz->GetBallOffset(&ball, &m_nextBallState, GetDrawRect(), m_3c74);
	float x = ball.x - hand.x;
	float y = ball.y - hand.y;
	return (int)sqrtf(y * y + x * x);
}

void ToySprite3D::AlignToPoints(const BallState *, const XTPoint<int> &first, const XTPoint<int> &second, const AlignToyPoints *points)
{
	bool canStretch = false;
	bool canShrink = false;
	bool isFirstHeld = true;
	bool isSecondHeld = false;
	int firstBall = m_mouthBall;
	int secondBall = m_3c74;
	int preRotation = m_preRotation[0];
	int preRoll = m_preRoll[0];
	int preTilt = m_preTilt[0];
	int maxLength = m_maxLength;
	if (points) {
		canStretch = points->m_canStretch;
		canShrink = points->m_canShrink;
		if (points->m_firstBall >= 0)
			firstBall = points->m_firstBall;
		if (points->m_secondBall >= 0)
			secondBall = points->m_secondBall;
		isFirstHeld = points->m_isFirstHeld;
		isSecondHeld = points->m_isSecondHeld;
		if (points->m_preRotation != AlignToyPoints::NOT_GIVEN)
			preRotation = points->m_preRotation;
		if (points->m_preRoll != AlignToyPoints::NOT_GIVEN)
			preRoll = points->m_preRoll;
		if (points->m_preTilt != AlignToyPoints::NOT_GIVEN)
			preTilt = points->m_preTilt;
		if (points->m_maxLength >= 0)
			maxLength = points->m_maxLength;
	}
	if (first != second) {
		m_fudgers[39].SetIsAimOff(false);
		m_fudgers[40].SetIsAimOff(false);
		m_fudgers[41].SetIsAimOff(false);
		m_fudgers[39].SetAimTarget(preRotation);
		m_fudgers[40].SetAimTarget(preRoll);
		m_fudgers[41].SetAimTarget(preTilt);
		m_nextBallState.m_scaleZ = 0;
		int y = second.y - first.y;
		int x = second.x - first.x;
		if (y || x) {
			m_nextBallState.m_rotation.m_roll = ArcTan(y, x);
		}
		XTRect<int, long> rect;
		for (int i = 0; i < 2; i++) {
			m_ballz->GetCartesianCoordinates(&m_nextBallState);
			rect = m_nextBallState.m_bounds;
			XTPoint<int> a = m_ballz->GetBallPoint(&m_nextBallState, rect, firstBall);
			XTPoint<int> b = m_ballz->GetBallPoint(&m_nextBallState, rect, secondBall);
			if (canShrink || canStretch) {
				int length = Distance(b, a);
				int wanted = GetLength(first, second);
				if (wanted > maxLength)
					wanted = maxLength;
				if (length) {
					m_nextBallState.m_scaleZ = (m_nextBallState.m_petScale + m_nextBallState.m_scaleZ) * wanted / length - m_nextBallState.m_petScale;
					if (!canShrink && m_nextBallState.m_scaleZ > 0)
						m_nextBallState.m_scaleZ = 0;
					if (!canStretch && m_nextBallState.m_scaleZ < 0)
						m_nextBallState.m_scaleZ = 0;
				}
			}
		}
		m_ballz->GetCartesianCoordinates(&m_nextBallState);
		rect = m_nextBallState.m_bounds;
		XTPoint<int> a = m_ballz->GetBallPoint(&m_nextBallState, rect, firstBall);
		XTPoint<int> b = m_ballz->GetBallPoint(&m_nextBallState, rect, secondBall);
		if (!isFirstHeld && !isSecondHeld)
			rect += ((first - a) + (second - b)) / 2;
		else if (isFirstHeld && !isSecondHeld)
			rect += first - a;
		else if (!isFirstHeld && isSecondHeld)
			rect += second - b;
		SetDrawRect(rect);
		m_ballState = m_nextBallState;
	}
}

UBall ToySprite3D::GetSnapToUBall()
{
	return (UBall)(GetAdjValue((EAdj)2) == 18 ? 19 : 3);
}

void ToySprite3D::RemInHostExtraCode(Host &host, const char *grabbed, const char *resting)
{
	if (&host == (Sprite_Case *)g_Case || &host == g_TClo || &host == g_CClo) {
		SetXYZRotation(GetGrabbedX(), GetGrabbedY(), GetGrabbedZ(), true);
		PopScriptOnHoldPoint();
		FixRects(false);
	}
	ToySprite::RemInHostExtraCode(host, grabbed, resting);
}

void ToySprite3D::Toss()
{
	SetAdjValue((EAdj)10, 3);
	m_fudgers[1].SetDriftTarget((Random() % 16 + 16) * (Random() % 2 ? 1 : -1));
}

void ToySprite3D::Rest(bool isNow)
{
	SetAdjValue((EAdj)10, 40);
	SetXYZRotation(GetRestingX(isNow), GetRestingY(isNow), GetRestingZ(isNow), false);
	m_fudgers[41].SetAimTarget(0);
	m_fudgers[39].SetAimTarget(0);
	m_fudgers[40].SetAimTarget(0);
}

void ToySprite3D::Draw(XTRect<int, long> *place, XTRect<int, long> *clip, XDrawPort *port, EStackDraw stack)
{
	ScriptSprite::Draw(place, clip, port, stack);
}
