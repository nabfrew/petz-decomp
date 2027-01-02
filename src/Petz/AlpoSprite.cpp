// What can be taken into the hand and thrown, and lies in a scene, the case or a pet.
#include "PetzCommon.h"
#include "XStruct.h"
#include "Sprites.h"
#include "Affinity.h"
#include "Area.h"
#include "PetzMatch.h"
#include "PetzInfo.h"
#include "StochasticsManager.h"
#include "DxSound.h"
#include "XCursor.h"
#include "Filmstrip.h"
#include "CDataFile.h"
#include "ShlGlobals.h"
#include "Personality.h"
#include "DownloadInfo.h"
#include "VoiceRec.h"

short GetNewSessionID(short id);
void PushEventToAllPetz(EventName event, AlpoSprite *, AlpoSprite *, AlpoSprite *);

// names of the constants true
static const short c_MinUniqueID = 100;
static const double c_Alpo_MinThrowSpeed = 30;
static const double c_Alpo_MaxThrowSpeed = 200;
static const double c_Alpo_MinDriftSpeed = 0.5;
static const double c_MinBounceyYVel = 15;
static const double c_Gravity = 6.5;

XTSmartPtr<AlpoSprite *> AlpoSprite::s_UserGrab;
XTSmartPtr<AlpoSprite *> AlpoSprite::s_UserStop;
XSound AlpoSprite::s_Sound;
bool AlpoSprite::s_SoundInit;

// guessed: all sprites of a host. That the Match is made inside of a function in place is supported by RunClicks and
// DoDefaultPhysics, where the constructor of XSmartObject is called.
template <class T> inline int GetAllAlpos(const Host &host, pfvector<T, const char *> &list, int flags)
{
	return GetAlpoList(host, list, Match(eMatchAll), flags);
}

// guessed: all sprites of the scene; proven by GetIsBefore and GetIsBehind is that there is such a function, and that
// the scene is read in it
inline int GetSceneAlpos(pfvector<AlpoSprite *, const char *> &list, int flags)
{
	return GetAlpoList(*g_Oberon.m_0004, list, Match(eMatchAll), flags);
}

// guessed: how far to the front; that it is a function is proven by GetIsBefore and GetIsBehind
inline int GetStackOrder(const AlpoSprite &sprite) { return sprite.m_3b98; }

// guessed: pfvector::InsertAt with a check before it. Two checks (or as much else without code) are proven
// by AlpoSprite::RunAlways: the second Insert has GrowSize called, the first in place.
template <class T> inline void Insert(pfvector<T, const char *> &list, int i, const T &item)
{
	PFVECTOR_CHECK(i >= 0);
	PFVECTOR_CHECK(i <= list.m_size);
	list.InsertAt(i, item);
}

// guessed: how far a point is from the corner; that floats are in it is proven
template <class T> inline float Length(const XTPoint<T> &p)
{
	float x = p.x, y = p.y;
	return (float)sqrt(x * x + y * y);
}

// guessed: the point at an angle and a distance from the corner
inline XTPoint<double> &SetPolar(XTPoint<double> &p, double length, double angle)
{
	p.x = cos(angle) * length;
	p.y = sin(angle) * length;
	return p;
}
// guessed, as SetPolar; that the length is read anew for the second half is proven by DoDefaultPhysics
inline void SetPolarBy(XTPoint<double> &p, const double &length, double angle)
{
	p.x = cos(angle) * length;
	p.y = sin(angle) * length;
}
// guessed: a point moved by as much
inline XTPoint<double> &AddPolar(XTPoint<double> &p, double length, double angle)
{
	p.x += cos(angle) * length;
	p.y += sin(angle) * length;
	return p;
}

// guessed: an angle brought to between minus pi and pi
inline void NormalizeAngle(double &angle)
{
	while (angle > pi)
		angle -= twoPi;
	while (angle < -pi)
		angle += twoPi;
}

// guessed: as MakePoint, but y is written first; supported by RunClicks
inline XTPoint<int> PointOf(int x, int y)
{
	XTPoint<int> p;
	p.y = y;
	p.x = x;
	return p;
}

// guessed: what is between two points, y first, as in StatesBasic.cpp; XTPoint's own operator- is compiled with x first
inline XTPoint<int> Between(const XTPoint<int> &from, const XTPoint<int> &to) { return PointOf(to.x - from.x, to.y - from.y); }

// guessed: how far a point is from the corner, all in double
inline double LengthOf(const XTPoint<double> &p)
{
	double x = p.x, y = p.y;
	return sqrt(y * y + x * x);
}
// guessed: how far it is from one point to another, and at which angle. DoDefaultPhysics works the differences out
// twice, in whole numbers and without a point of its own on the stack; so two functions that are given both points.
inline double LengthOf(const XTPoint<int> &from, const XTPoint<int> &to)
{
	int y = to.y - from.y, x = to.x - from.x;
	return sqrt((double)y * y + (double)x * x);
}
inline double AngleOf(const XTPoint<int> &from, const XTPoint<int> &to)
{
	int y = to.y - from.y, x = to.x - from.x;
	return x == 0 && y == 0 ? 0 : atan2f(y, x);
}

// guessed, as above: with three more calls in place behind it _fround is called in DoDefaultPhysics
inline int Rand() { return rand() >> 2; }
inline int Random(int n) { return Rand() % n; }

// guessed: where an angle leads to. That each is a function of its own is supported by the angle being kept in hand
// for the second comparison in Do2DPhysics.
inline bool GoesLeft(double angle) { return angle <= pi * -0.5 || angle >= pi * 0.5; }
inline bool GoesRight(double angle) { return angle >= pi * -0.5 && angle < pi * 0.5; }
inline bool GoesUp(double angle) { return angle >= -pi && angle <= 0; }
inline bool GoesDown(double angle) { return angle >= 0 && angle <= pi; }

AlpoSprite::AlpoSprite()
{
	m_caseable = false;
	m_baskable = false;
	m_holeable = false;
	m_pCanable = false;
	m_presable = false;
	m_sBoxable = false;
	m_tBoxable = false;
	m_clipable = true;
	m_3666 = true;
	m_grabable = true;
	m_photable = true;
	m_physical = true;
	m_saveable = true;
	m_grabCurs = (CursorType)4;
	m_classID = -1;
	m_adj.Set(-1);
	m_host = 0;
	m_isFullyInitialized = false;
	m_3b70 = 0;
	m_3b74 = 0;
	m_3b78 = 0;
	m_3b7c = false;
	m_3b94 = false;
	m_3b80 = 0;
	m_3b90 = -1;
	m_3b98 = -1;
	m_cleanUpOrder = (ECleanUpOrder)1;
	m_3694 = true;
	m_bounced = false;
	m_3ba1 = false;
	m_falling = false;
	m_3670 = -1;
	m_3674 = -1;
	m_ledge = 0;
	m_otherLedge = 0;
	m_3680.SetNull();
	m_3ba4.SetSize(8);
	m_3bb0 = true;
	m_grabbing = 0;
	m_grabbingOld = 0;
	m_3c54 = 0;
	m_grabRect.SetNull();
	m_3bc8.Set(0, 0);
	m_3bc4 = false;
	m_moved = true;
	m_speed = 0;
	m_angle = 0;
	m_3be8.Set(0, 0);
	m_3bf8 = 0;
	m_3c00 = 0;
	m_3c08.SetNull();
	m_3c18 = 1;
	m_3c1c = true;
	m_filmstrip = 0;
	m_3663 = true;
	m_3664 = false;
	m_3c20.SetSize(5);
	m_3c20.SetN(5);



	m_adj[21] = 50;
	m_adj[22] = 0;
}

AlpoSprite::~AlpoSprite()
{
	if (s_UserGrab == this)
		s_UserGrab = 0;
	SafeDelete(m_filmstrip);
	if (!g_ShlGlobals->m_2d)
		PushEventToAllPetz((EventName)11, this, this, this);
	SafeDelete(m_ledge);
	g_Oberon.RemAlpo(*this);
}

const char *AlpoSprite::GetInHostName() const
{
	if (m_host)
		return m_host->m_name;
	return 0;
}

void AlpoSprite::InitAlpoSprite(const LoadInfo &info, EType type)
{
	SetLoadInfo(info);
	SetAdjValue((EAdj)0, type);
}

void AlpoSprite::DoInitDownload(const LoadInfo &info, XLibraryList *libraries)
{
	XDownload::DoInitDownload(info, libraries);
	m_loadInfo = info;
	m_loadInfo.m_id = -1;
	m_classID = info.m_id;
}

const LoadInfo &AlpoSprite::SetLoadInfo(const LoadInfo &info)
{
	if (&info != &m_loadInfo) {
		m_loadInfo.m_id = info.m_id;
		m_loadInfo.m_guid = info.m_guid;
		if (m_classID == -1) {
			strcpy(m_loadInfo.m_file, info.m_file);
			strcpy(m_loadInfo.m_baseName, info.m_baseName);
			strcpy(m_loadInfo.m_name, info.m_name);
			m_loadInfo.m_type = info.m_type;
			m_loadInfo.m_flags = info.m_flags;
		}
		if (GetIsPetz())
			strcpy(m_loadInfo.m_file, info.m_file);
	}
	if (g_ShlGlobals && g_ShlGlobals->m_2b && GetIsPetz())
		m_loadInfo.m_id = GetNewSessionID(4000);
	m_classID = GetClassID();
	FixSessionID();
	return m_loadInfo;
}

short AlpoSprite::GetClassID() const
{
	return m_classID;
}

short AlpoSprite::FixSessionID()
{
	bool isTaken = false;
	for (int i = 0; i < g_Oberon.m_sprites.GetSize(); i++)
		if (g_Oberon.m_sprites[i] != this && m_loadInfo.m_id == g_Oberon.m_sprites[i]->m_loadInfo.m_id) {
			isTaken = true;
			break;
		}
	if (isTaken || m_loadInfo.m_id < c_MinUniqueID) {
		short id = m_loadInfo.m_id;
		m_loadInfo.m_id = GetNewSessionID(max(id, c_MinUniqueID));
	}
	return m_loadInfo.m_id;
}

// guessed; that it is a function in place is supported by RunClicks
inline void SetUserStop(AlpoSprite *sprite) { AlpoSprite::s_UserStop = sprite; }
// guessed, both: whether the host is open. RunClicks supports two functions, one in the other
inline EOpen GetOpen(const Host *host) { return host->m_open; }
inline bool IsHostOpen(const AlpoSprite *sprite) { return sprite->m_host && GetOpen(sprite->m_host) == 3; }
void AlpoSprite::RunClicks()
{
	pfvector<AlpoSprite *, const char *> list;
	Host::RunClicks();
	m_grabbingOld = m_grabbing;
	if (m_3c54) {
		m_grabbingOld = m_3c54;
		m_3c54 = 0;
	}
	if (m_grabable) {
		if (!GetGrabbing() && !s_UserGrab && !s_UserStop) {
			if (GetDrawRect().Contains(g_ShlGlobals->m_mouse[0])) {
				if (GetHostArea(*this))
					SetUserStop(this);
				if (g_ShlGlobals->m_2d0[0] && !g_ShlGlobals->m_2d0[1])
					RunClicksClicked();
			}
			if (GetGrabRect().Contains(g_ShlGlobals->m_mouse[0]) && g_ShlGlobals->m_2da[0] && !g_ShlGlobals->m_2da[1]) {
				SetGrabbing(g_CursorSprite, 0);
				XCursor::theirCursor->JumpCutToCursor((CursorType)0, false);
				XCursor::theirCursor->PushTransitionToNeutral(GetGrabCurs());
				if (GetHostArea(*this) != g_Oberon.m_0004 && GetAdjValue((EAdj)4) == -1)
					g_Oberon.MoveAlpoToHere(*this, -1);
				g_ShlGlobals->m_49c = 10;
			}
		}
		if (m_grabbing == g_CursorSprite && !g_ShlGlobals->m_2da[0]) {
			SetGrabbing(0, 0);
			XCursor::theirCursor->PushTransitionToNeutral((CursorType)0);
			SetVelocity(PointOf(g_ShlGlobals->m_mouse[0].x - g_ShlGlobals->m_mouse[1].x, g_ShlGlobals->m_mouse[0].y - g_ShlGlobals->m_mouse[1].y));
			if (m_speed < c_Alpo_MinDriftSpeed && m_speed > -c_Alpo_MinDriftSpeed)
				m_speed = 0;
			if (m_speed > c_Alpo_MaxThrowSpeed)
				m_speed = c_Alpo_MaxThrowSpeed;
			if (m_speed < c_Alpo_MinThrowSpeed) {
				GetAllAlpos(*m_host, list, 4);
				for (int i = list.GetSize() - 1; i >= 0; i--) {
					if (list[i] != this && !list[i]->GetIsInside(*this)) {
						switch (list[i]->GetDropTest(*this)) {
						case 1:
							i = 0;
							break;
						case 2:
							list[i]->MoveAlpoInside(*this, g_CursorSprite);
							i = 0;
							break;
						}
					}
				}
			}
		}
		if (GetGrabbed() && IsHostOpen(this))
			RunClicksGrabbed(0);
		if (GetDropped() && IsHostOpen(this))
			RunClicksDropped(0, 0);
	}
}

void AlpoSprite::RunAlways()
{
	Host::RunAlways();
	m_3666 = true;
	m_3694 = true;
	m_bounced = false;
	if (m_3ba4.m_size >= 8) {
		m_3ba4.Pop();
		Insert(m_3ba4, 0, GetDrawRect());
	} else
		Insert(m_3ba4, 0, GetDrawRect());
}

void AlpoSprite::RunUpdate()
{
	Host::RunUpdate();
	if (m_grabbing == g_CursorSprite)
		RunUpdateGrabbed();
	if (!m_grabbing && GetPhysical() && GetHostArea(*this))
		DoPhysics();
}

void AlpoSprite::RunClicksClicked()
{
}

void AlpoSprite::RunClicksGrabbed(const char *)
{
	PlayFoleySound((EFoleySound)0, (EFlavor)-1);
	PushEventToAllPetz((EventName)2, this, m_grabbing, 0);
}

void AlpoSprite::RunClicksDropped(const char *, const char *)
{
	if (m_speed < c_Alpo_MinThrowSpeed) {
		PlayFoleySound((EFoleySound)1, (EFlavor)-1);
		PushEventToAllPetz((EventName)3, this, m_grabbingOld, 0);
	} else
		PushEventToAllPetz((EventName)5, this, m_grabbingOld, 0);
}

void AlpoSprite::RunUpdateGrabbed()
{
	if (m_3bb0) {
		XTPoint<int> point = g_ShlGlobals->m_mouse[0];
		XCursor::theirCursor->OffsetPointALittle(point);
		SetHoldPoint(point);
	} else {
		if (m_3bc4)
			m_3bc8 += g_ShlGlobals->m_mouse[0] - g_ShlGlobals->m_mouse[1];
		else {
			m_3bc8 = GetDrawPoint();
			m_3bc4 = true;
		}
		XTPoint<int> point = m_3bc8;
		XCursor::theirCursor->OffsetPointALittle(point);
		SetDrawPoint(point);
	}
}

EDrop AlpoSprite::GetDropTest(const AlpoSprite &other) const
{
	if ((GetDrawRect().Contains(other.GetDrawPoint()) || GetDrawRect().Contains(g_ShlGlobals->m_mouse[0])) && GetHostArea(*this))
		return (EDrop)1;
	return (EDrop)0;
}

bool AlpoSprite::GetIsBefore(const XSprite &sprite, bool byList) const
{
	if (!byList)
		return GetStackOrder(*this) > GetStackOrder(dynamic_cast<const AlpoSprite &>(sprite));
	pfvector<AlpoSprite *, const char *> list;
	GetSceneAlpos(list, 2);
	for (int i = 0; i < list.GetSize(); i++)
		if (list[i] == this)
			for (i++; i < list.GetSize(); i++)
				if (list[i] == &sprite)
					return false;
	return true;
}

bool AlpoSprite::GetIsBehind(const XSprite &sprite, bool byList) const
{
	pfvector<AlpoSprite *, const char *> list;
	if (!byList)
		return GetStackOrder(*this) < GetStackOrder(dynamic_cast<const AlpoSprite &>(sprite));
	GetSceneAlpos(list, 2);
	for (int i = 0; i < list.GetSize(); i++)
		if (list[i] == this)
			for (i++; i < list.GetSize(); i++)
				if (list[i] == &sprite)
					return true;
	return false;
}

bool AlpoSprite::GetIsInside(const AlpoSprite &other) const
{
	if (GetHostArea(*this))
		return false;
	if (GetHostSprite() == &other)
		return true;
	return GetHostSprite()->GetIsInside(other);
}

bool AlpoSprite::GetIsInHere() const
{
	if (GetHostArea(*this))
		return g_Oberon.m_0004 == GetHostArea(*this) ? true : false;
	return false;
}

const Ledge *AlpoSprite::SetLedge(Ledge *ledge)
{
	SafeDelete(m_ledge);
	return m_ledge = ledge;
}

bool AlpoSprite::SetDirty(bool dirty)
{
	if (GetHostSprite()) {
		if (m_isMoved) {
			GetHostSprite()->SetDirty(GetDrawRect(), dirty);
			GetHostSprite()->SetDirty(m_dirty, dirty);
		} else
			GetHostSprite()->SetDirty(m_dirty, dirty);
		return dirty;
	}
	if (dirty)
		m_isDirty = true;
	m_isMoved = true;
	return dirty;
}

void AlpoSprite::AddAlpoExtraCode(AlpoSprite &)
{
	if (GetHostSprite())
		GetHostSprite()->FixRects(true);
	SetDirty(true);
}

void AlpoSprite::RemAlpoExtraCode(AlpoSprite &)
{
	if (GetHostSprite())
		GetHostSprite()->FixRects(true);
	SetDirty(true);
}

void AlpoSprite::AddInHostExtraCode(Host &host)
{
	if (m_grabbingOld && &host == g_Case)
		PushEventToAllPetz((EventName)1, this, m_grabbingOld, 0);
}

void AlpoSprite::RemInHostExtraCode(Host &host, const char *, const char *)
{
	if (m_grabbing && &host == g_Case)
		PushEventToAllPetz((EventName)0, this, m_grabbing, 0);
}

void AlpoSprite::UpdateFilmstripAndRect()
{
	XTRect<int, long> rect = GetDrawRect();
	if (m_3694) {
		m_3694 = false;
		if (m_filmstrip && m_filmstrip->Update(rect)) {
			SetDrawRect(rect);
			if (GetHostSprite())
				GetHostSprite()->FixRects(true);
		}
		FixRects(false);
	}
}

const XTRect<int, long> &AlpoSprite::SetDrawRect(const XTRect<int, long> &rect)
{
	m_moved = true;
	m_grabRect.SetNull();
	m_drawRect = rect;
	SetDirty(true);
	ClipToPlaypen();
	return m_drawRect;
}

XTPoint<int> AlpoSprite::SetDrawPoint(XTPoint<int> point)
{
	m_moved = true;
	m_grabRect.SetNull();
	m_drawRect.SetCenter(point);
	SetDirty(true);
	ClipToPlaypen();
	return m_drawRect.GetCenter();
}

// guessed: the pet holds this one at that ball
inline bool IsHeldAt(ScriptSprite &pet, UBall ball)
{
	int at = pet.m_3310;
	return at == pet.MapFromUBall(ball);
}

XTPoint<int> AlpoSprite::GetHoldPoint() const
{
	if (m_filmstrip && GetAdjValue((EAdj)5) != 100) {
		if (m_3314 && m_3314->GetIsPetz() && m_3314 && IsHeldAt(*m_3314, (UBall)3)) {
			XTRect<int, long> rect;
			rect = GetDrawRect();
			rect.bottom = rect.top + 20;
			return rect.GetCenter();
		}
		return GetDrawPoint() += GetHoldMagic() - m_filmstrip->GetBounds(m_filmstrip->GetIndex()).GetCenter();
	}
	return ScriptSprite::GetHoldPoint();
}

XTPoint<int> AlpoSprite::SetHoldPoint(XTPoint<int> point)
{
	m_moved = true;
	m_grabRect.SetNull();
	m_drawRect.SetCenter(point + (GetDrawPoint() - GetHoldPoint()));
	SetDirty(true);
	ClipToPlaypen();
	return ScriptSprite::GetHoldPoint();
}

// guessed: that noting the move and setting the rectangle are a function of their own is shown by operator= being
// called in ClipToPlaypen; functions round the grab rectangle instead (five forms) leave it in place
inline void MoveTo(AlpoSprite &sprite, const XTRect<int, long> &rect)
{
	sprite.m_moved = true;
	sprite.XSprite::SetDrawRect(rect);
}

void AlpoSprite::ClipToPlaypen()
{
	if (GetClipable() && GetHostArea(*this)) {
		XTRect<int, long> bounds;
		if (g_Oberon.m_0004 && this != g_Case)
			g_Oberon.m_0004->GetWorldBoundary(bounds);
		else
			bounds = g_ShlGlobals->m_screen;
		XTRect<int, long> rect;
		rect = GetDrawRect();
		XTRect<int, long> grab;
		grab = GetGrabRect();
		XTPoint<int> center = rect.GetCenter();
		bool moved = false;
		if (rect.right > bounds.right) {
			rect.Offset(bounds.right - rect.right, 0);
			moved = true;
		}
		if (rect.bottom > bounds.bottom) {
			rect.Offset(0, bounds.bottom - rect.bottom);
			moved = true;
		}
		if (rect.left < bounds.left) {
			rect.Offset(bounds.left - rect.left, 0);
			moved = true;
		}
		if (rect.top < bounds.top) {
			rect.Offset(0, bounds.top - rect.top);
			moved = true;
		}
		if (moved) {
			MoveTo(*this, rect);
			if (!grab.IsNull()) {
				grab += rect.GetCenter() - center;
				SetGrabRect(grab);
			}
		}
	}
}

bool AlpoSprite::SetShouldIBeDeleted(bool b)
{
	if (b && m_isFullyInitialized)
		g_Oberon.MoveAlpoToHost(*this, *g_Oberon.GetArea("Crib"), -1);
	return XSprite::SetShouldIBeDeleted(b);
}

bool AlpoSprite::GetContainsPet() const
{
	return m_0008 && GetHostSize(PetzMatch(eMatchAll), 0);
}

AlpoSprite *AlpoSprite::SetGrabbing(AlpoSprite *sprite, AlpoSprite *old)
{
	if (m_grabbing == g_CursorSprite)
		s_UserGrab = 0;
	if (sprite == g_CursorSprite) {
		s_UserGrab = this;
		m_3bc4 = false;
		m_3b74 = m_3b70;
		m_3b70 = 10000;
		m_3b7c = true;
		m_3b80 = 0;
		m_3b90 = -1;
	}
	if (!sprite)
		m_3b70 = m_3b74;
	else {
		m_falling = false;
		m_3c18 = 1;
	}
	m_grabbing = sprite;
	m_3c54 = old;
	return m_grabbing;
}

void AlpoSprite::AttachedToGrabbing()
{
	SetGrabbing(g_CursorSprite, 0);
	SetHoldPoint(g_ShlGlobals->m_mouse[0]);
}

void AlpoSprite::SetUsed(AlpoSprite *user)
{
	if (m_filmstrip && m_filmstrip->GetCommentIndex("UsedA") >= 0) {
		if (m_filmstrip->GetStackDone()) {
			m_filmstrip->PushGroup("UsedA");
			m_filmstrip->PushGroup("RestingA");
		}
		PlayFoleySound((EFoleySound)1, (EFlavor)-1);
	} else {
		SetGrabbing(0, user);
		if (m_speed >= c_Alpo_MinThrowSpeed)
			PlayFoleySound((EFoleySound)1, (EFlavor)-1);
	}
}

void AlpoSprite::SetMagicked(AlpoSprite *)
{
}

XTPoint<double> AlpoSprite::GetVelocity()
{
	XTPoint<double> velocity;
	return SetPolar(velocity, m_speed, m_angle);
}

XTPoint<double> AlpoSprite::SetVelocity(XTPoint<int> velocity)
{
	m_speed = Length(velocity);
	m_angle = velocity.x == 0 && velocity.y == 0 ? 0 : atan2f(velocity.y, velocity.x);
	m_3be8.Set(0, 0);
	XTPoint<double> result;
	result.Set(velocity.x, velocity.y);
	return result;
}

XTPoint<double> AlpoSprite::SetVelocity(XTPoint<double> velocity)
{
	m_speed = Length(velocity);
	m_angle = velocity.x == 0 && velocity.y == 0 ? 0 : atan2f(velocity.y, velocity.x);
	m_3be8.Set(0, 0);
	return velocity;
}

XTPoint<double> AlpoSprite::SetVelocity(double speed, double angle)
{
	m_speed = speed;
	m_angle = angle;
	m_3be8.Set(0, 0);
	return AlpoSprite::GetVelocity();
}

XTPoint<double> AlpoSprite::AddVelocity(XTPoint<double> velocity)
{
	AddPolar(velocity, m_speed, m_angle);
	return SetVelocity(velocity);
}

XTPoint<double> AlpoSprite::AddVelocity(double speed, double angle)
{
	XTPoint<double> velocity;
	SetPolar(velocity, m_speed, m_angle);
	AddPolar(velocity, speed, angle);
	return SetVelocity(velocity);
}

DxSHandle AlpoSprite::PlaySoundIndex(int index, bool loop, int volume, int pan, int pitch) const
{
	XSoundFX effects;
	effects.m_loop = loop;
	effects.m_volume = volume;
	effects.m_pan = pan;
	effects.m_pitch = pitch;
	return ((AlpoSprite *)this)->XSoundPlay(index, effects, 0);
}

// guessed: one of several sounds that stand behind each other
#define PLAY(first, count) s_Sound.XSoundPlay((first) + Rand(count), m_effects, 0)

void AlpoSprite::PlayFoleySound(EFoleySound sound, EFlavor flavor)
{
	if (!s_SoundInit) {
		s_SoundInit = s_Sound.XSoundInit("\\Art\\AutoBuild\\Sounds_Global.txt");
		if (!s_SoundInit)
			return;
	}
	if (sound == 1)
		PlaySurfaceContactSound();
	if (flavor == -1)
		flavor = (EFlavor)GetAdjValue((EAdj)7);
	switch (flavor) {
	case 8:
		switch (sound) {
		case 0: PLAY(42, 3); break;
		case 1: PLAY(29, 3); break;
		case 2: PLAY(10, 6); break;
		case 3: PLAY(50, 8); break;
		case 4: PLAY(29, 3); break;
		}
		break;
	case 10:
	case 17:
	case 19:
	case 21:
		switch (sound) {
		case 0: PLAY(35, 4); break;
		case 1: PLAY(16, 7); break;
		case 2: PLAY(0, 5); break;
		case 3: PLAY(48, 2); break;
		case 4: PLAY(16, 7); break;
		}
		break;
	case 11:
	case 12:
	case 23:
		switch (sound) {
		case 0: PLAY(45, 3); break;
		case 1: PLAY(32, 3); break;
		case 2: PLAY(10, 6); break;
		case 3: PLAY(58, 4); break;
		case 4: PLAY(32, 3); break;
		}
		break;
	case 13:
		switch (sound) {
		case 0: PLAY(39, 3); break;
		case 1: PLAY(23, 3); break;
		case 2: PLAY(5, 5); break;
		case 3: PLAY(50, 2); break;
		case 4: PLAY(23, 3); break;
		}
		break;
	default:
		switch (sound) {
		case 0: PLAY(26, 2); break;
		case 1: PLAY(26, 2); break;
		case 2: PLAY(26, 2); break;
		case 3: PLAY(48, 2); break;
		case 4: PLAY(26, 2); break;
		case 15: s_Sound.XSoundPlay(62, m_effects, 0); break;
		case 16: s_Sound.XSoundPlay(63, m_effects, 0); break;
		case 17:
			XSoundStopAll();
			PLAY(65, 4);
			break;
		case 18:
			XSoundStopAll();
			s_Sound.XSoundPlay(64, m_effects, 0);
			break;
		case 19: s_Sound.XSoundPlay(69, m_effects, 0); break;
		case 20: s_Sound.XSoundPlay(70, m_effects, 0); break;
		case 21: s_Sound.XSoundPlay(71, m_effects, 0); break;
		}
		break;
	}
}

void AlpoSprite::PlaySurfaceContactSound()
{
	if (s_SoundInit) {
		switch (g_Oberon.m_0004->GetSurfaceAdjAt(GetDrawPoint())) {
		case 1:
		case 2:
			PLAY(72, 7);
			break;
		case 0:
			PLAY(79, 7);
			break;
		}
	}
}

bool AlpoSprite::percentChance(int n, const char *name) const
{
	m_3c30->RegisterLabel(name, n);
	return percentChance(m_3c30->GetLabelValue(name));
}

void AlpoSprite::DoPhysics()
{
	g_Oberon.m_0004->DoPhysics(this);
}

void AlpoSprite::Do2DPhysics()
{
	XTRect<int, long> old = GetDrawRect();
	XTRect<int, long> rect = GetDrawRect();
	XTRect<int, long> screen = g_ShlGlobals->m_screen;
	double keep = (100 - GetAdjValue((EAdj)10)) * 0.01;
	if (GetDropped()) {
		m_3be8.Set(0, 0);
	}
	NormalizeAngle(m_angle);
	XTPoint<double> v;
	v.x = cos(m_angle) * m_speed;
	v.y = sin(m_angle) * m_speed;
	if (rect.left < screen.left && GoesLeft(m_angle)) {
		v.x *= -1.0;
		if (m_speed > 0)
			PlayFoleySound((EFoleySound)4, (EFlavor)-1);
	}
	if (rect.right > screen.right && GoesRight(m_angle)) {
		v.x *= -1.0;
		if (m_speed > 0)
			PlayFoleySound((EFoleySound)4, (EFlavor)-1);
	}
	if (rect.top < screen.top && GoesUp(m_angle)) {
		v.y *= -1.0;
		if (m_speed > 0)
			PlayFoleySound((EFoleySound)4, (EFlavor)-1);
	}
	if (rect.bottom > screen.bottom && GoesDown(m_angle)) {
		v.y *= -1.0;
		if (m_speed > 0)
			PlayFoleySound((EFoleySound)4, (EFlavor)-1);
	}
	m_angle = atan2(v.y, v.x);
	m_speed = sqrt(v.y * v.y + v.x * v.x) * keep;
	if (m_speed < 1)
		m_speed = 0;
	NormalizeAngle(m_angle);
	XTPoint<double> w;
	w.x = cos(m_angle) * m_speed;
	w.y = sin(m_angle) * m_speed;
	rect.Offset((int)w.x, (int)w.y);
	m_3be8.x += w.x - (int)w.x;
	m_3be8.y += w.y - (int)w.y;
	if (m_3be8.x >= 1) {
		m_3be8.x -= 1;
		rect.Offset(1, 0);
	}
	if (m_3be8.x <= -1) {
		m_3be8.x += 1;
		rect.Offset(-1, 0);
	}
	if (m_3be8.y >= 1) {
		m_3be8.y -= 1;
		rect.Offset(0, 1);
	}
	if (m_3be8.y <= -1) {
		m_3be8.y += 1;
		rect.Offset(0, -1);
	}
	if (rect != old)
		SetDrawRect(rect);
}

void AlpoSprite::SpurtFromShelf(int speed, int angle)
{
	m_speed = speed;
	m_angle = angle;
	DoDefaultPhysics(true);
}

int AlpoSprite::GetAddH()
{
	int h = 0;
	if (m_3c18 == 0 || m_3c18 == 3) {
		const XTRect<int, long> &rect = GetDrawRect();
		int left = rect.left, right = rect.right;
		h = g_Oberon.m_0004->GetLowestHorizonAt(left, right) - m_3c08.bottom;
		if (h < 0)
			h = 0;
	}
	return h;
}

void AlpoSprite::SetGrabbingOldNull()
{
	m_grabbingOld = 0;
}

bool AlpoSprite::IsLevitatingOverCase(const XTRect<int, long> &rect) const
{
	return g_Case != this && rect.DoesIsect(GetDrawRect()) && rect.bottom > GetDrawRect().bottom + 10;
}

// How a sprite flies, falls, bounces, rolls and lands on a ledge. What m_3c18 says: 0 falls to the floor, 1 rolls
// freely, 2 lies on a ledge, 3 falls into the case. Names of the locals guessed, in part after petz-re.
void AlpoSprite::DoDefaultPhysics(bool relaunch)
{
	bool bounced = false;
	XTPoint<double> move;
	int x, y;
	pfvector<XTSmartPtr<Ledge *>, const char *> ledges;
	ledges.m_size = 0;
	XTRect<int, long> rect, old, screen;
restart:
	rect = GetDrawRect();
	old = rect;
	screen = g_ShlGlobals->m_screen;
	int floor = g_Oberon.m_0004->GetLowestHorizonAt(rect.left, rect.right);
	XTRect<int, long> world;
	g_Oberon.m_0004->GetWorldBoundary(world);
	double keep = (100 - GetAdjValue((EAdj)10)) * 0.01;
	floor += GetAdjValue((EAdj)22);
	if (m_otherLedge && m_otherLedge->GetRect() != m_3680) {
		XTRect<int, long> ledge = m_otherLedge->GetRect();
		if (Width(ledge) == Width(m_3680) && Height(ledge) == Height(m_3680)) {
			double speed = LengthOf(g_ShlGlobals->m_mouse[3], g_ShlGlobals->m_mouse[2]);
			double angle = AngleOf(g_ShlGlobals->m_mouse[3], g_ShlGlobals->m_mouse[2]);
			double newSpeed = LengthOf(g_ShlGlobals->m_mouse[1], g_ShlGlobals->m_mouse[0]);
			double newAngle = AngleOf(g_ShlGlobals->m_mouse[1], g_ShlGlobals->m_mouse[0]);
			XTPoint<double> way;
			way.x = cos(newAngle) * newSpeed - cos(angle) * speed;
			way.y = sin(newAngle) * newSpeed - sin(angle) * speed;
			if (LengthOf(way) < 20) {
				rect.Move(Between(m_3680.GetTL(), ledge.GetTL()));
				m_3680 = ledge;
			} else {
				m_otherLedge = 0;
				m_3680.SetNull();
				m_3c18 = 0;
				m_speed = speed * 0.6 + (rand() % 2000) * 0.001;
				m_angle = angle - 0.3 + (rand() % 600) * 0.001;
				NormalizeAngle(m_angle);
				relaunch = true;
			}
		} else {
			int x = rect.GetCenter().x;
			if (x >= ledge.left && x <= ledge.right) {
				rect.Move(PointOf(0, ledge.bottom - m_3680.bottom));
				m_3680 = ledge;
			} else {
				m_otherLedge = 0;
				m_3680.SetNull();
				m_3c18 = 0;
				m_speed = 0;
				m_angle = pi * 0.5;
				relaunch = true;
			}
		}
	}
	if (floor > screen.bottom - 4)
		floor = screen.bottom - 4;
	// one variable for both: the exe keeps x in the place of gravity, and writes it there although nothing reads it
	int number = 100;
	g_DataFile.GetInstData("gravity", &number, 4, 4, false);
	double fall = number * c_Gravity * 0.01;
	int weight = GetAdjValue((EAdj)21);
	fall *= weight * 0.02;
	pfvector<AlpoSprite *, const char *> sprites;
	GetAllAlpos(*g_Oberon.m_0004, sprites, 0);
	XTRect<int, long> over;
	over.SetNull();
	if (!((GetAdjValue((EAdj)0) == 4 || GetAdjValue((EAdj)0) == 5) && this != g_Case)) {
		for (int i = 0; i < sprites.m_size; i++) {
			AlpoSprite *sprite = sprites[i];
			if (sprite != this && sprite != g_CursorSprite && GetIsBefore(*sprite, false) && sprite->GetSpeed() < 1
				&& !((sprite->GetAdjValue((EAdj)0) == 4 || sprite->GetAdjValue((EAdj)0) == 5) && sprite != g_Case)
				&& sprite != s_UserGrab && GetDrawRect().DoesIsect(sprite->GetLevitateRect()))
				over.Accumulate(sprite->GetLevitateRect());
		}
	}
	double spring = GetAdjValue((EAdj)26);
	if (spring < 0)
		spring = 0;
	spring *= 0.01;
	double bounce = g_Oberon.m_0004->GetBounceyAt(rect.GetCenter(), 100);
	if (bounce == 0)
		bounce = 1;
	if (g_ShlGlobals->m_wantBannerHelp)
		screen.bottom -= 35;
	m_falling = m_3c18 == 0 || m_3c18 == 3;
	if (m_3c1c) {
		m_3c1c = false;
		m_3c08 = GetDrawRect();
	}
	NormalizeAngle(m_angle);
	if (m_3ba1) {
		m_3ba1 = false;
		PlayFoleySound((EFoleySound)4, (EFlavor)-1);
	}
	if (GetDropped() || relaunch) {
		m_3ba1 = false;
		m_3be8.Set(0, 0);
		m_3680.SetNull();
		relaunch = false;
		m_otherLedge = 0;
		m_3bf8 = 0;
		m_3c00 = 1;
		m_3c08 = GetDrawRect();
		for (int i = 0; i < 5; i++)
			m_3c20.Set(GetDrawRect());
		if (this == g_Case && m_speed > 15)
			m_speed = 15;
		if (weight < 50)
			m_speed *= weight * 0.02;
		if (GetDrawRect().bottom < floor) {
			if (m_speed < c_MinBounceyYVel && IsLevitatingOverCase(over)) {
				m_3c18 = 3;
			} else {
				m_3c18 = 0;
				if (m_3663 && m_speed < c_MinBounceyYVel && !IsLevitatingOverCase(over)) {
					int width = Width(rect) / 4;
					g_Oberon.m_0004->GetLedgeList(ledges, false, true);
					for (int i = 0; i < ledges.m_size; i++) {
						XTRect<int, long> ledge = ledges[i]->GetRect();
						ledge.left -= width;
						ledge.top -= 27;
						ledge.right += width;
						ledge.bottom += 15;
						if (rect.left > ledge.left && rect.right < ledge.right && rect.bottom < ledge.bottom
							&& rect.bottom > ledge.top) {
							m_otherLedge = ledges[i];
							m_3680 = ledges[i]->GetRect();
							m_3c18 = 2;
							break;
						}
					}
				}
			}
		} else {
			if (IsLevitatingOverCase(over)) {
				m_3c18 = 3;
				m_3c00 = 1;
				m_3bf8 = (int)((m_3c08.bottom - floor) * (1 / 2.7));
				m_3bf8 += (over.bottom - GetDrawRect().bottom) / 3;
				number = (int)((rect.GetCenter().x + screen.GetCenter().x * (m_3bf8 * 0.006)) / (m_3bf8 * 0.006 + 1));
				y = (int)(m_3bf8 * -2.7);
				m_3c08.Move(PointOf(number - Width(m_3c08) / 2 - m_3c08.left, y));
				move.x = cos(m_angle) * m_speed;
				move.y = sin(m_angle) * m_speed;
				move.x *= 0.4;
				m_speed = sqrt(move.y * move.y + move.x * move.x);
				m_angle = atan2(move.y, move.x);
			} else if (GoesDown(m_angle)) {
				m_3c18 = 1;
			} else {
				m_3c18 = 0;
				m_3c00 = -1;
				m_3bf8 = (int)((m_3c08.bottom - floor) * (1 / 2.7));
				number = (int)((rect.GetCenter().x + screen.GetCenter().x * (m_3bf8 * 0.006)) / (m_3bf8 * 0.006 + 1));
				y = (int)(m_3bf8 * -2.7);
				m_3c08.Move(PointOf(number - Width(m_3c08) / 2 - m_3c08.left, y));
				move.x = cos(m_angle) * m_speed;
				move.y = sin(m_angle) * m_speed;
				move.x *= 0.4;
				m_speed = sqrt(move.y * move.y + move.x * move.x);
				m_angle = atan2(move.y, move.x);
				if (m_speed < 2) {
					m_3c18 = 1;
					m_3c08 = GetDrawRect();
				}
			}
		}
	}
	world = screen;
	world.Size(100, 100);
	if (m_3c18 == 2) {
		rect.Move(PointOf((int)(cos(m_angle) * m_speed), m_3680.bottom - rect.bottom));
		m_speed *= keep * 0.5;
		if (m_speed < 1) {
			m_speed = 0;
			m_3be8.x = m_3be8.y = 0;
		}
	} else if (m_3c18 == 0 || m_3c18 == 3) {
		m_3bf8 += m_3c00;
		if (m_3bf8 < 0) {
			m_3bf8 = 0;
			m_3c00 *= -1.0;
		}
		bool found = false;
		rect.Move(PointOf(m_3c08.GetCenter().x - rect.GetCenter().x, m_3c08.bottom - rect.bottom));
		bool above = false;
		XTRect<int, long> landing;
		landing.SetNull();
		Ledge *ledge;
		if (m_3663) {
			int width = Width(rect) / 3;
			g_Oberon.m_0004->GetLedgeList(ledges, false, true);
			for (int i = 0; i < ledges.m_size; i++) {
				XTRect<int, long> place = ledges[i]->GetRect();
				if (rect.left > place.left - width && rect.right < place.right + width && rect.bottom <= place.top) {
					found = true;
					landing = place;
					ledge = ledges[i];
					if (GetDrawRect().bottom <= place.top)
						above = true;
					break;
				}
			}
		}
		NormalizeAngle(m_angle);
		if (GoesDown(m_angle) && rect.bottom >= floor) {
			m_3ba1 = true;
			double down = sin(m_angle) * m_speed;
			if (down < c_MinBounceyYVel && down > -c_MinBounceyYVel && GoesDown(m_angle)) {
				if (IsLevitatingOverCase(over) && m_3c18 == 0) {
					m_3c18 = 3;
					m_3c08 = GetDrawRect();
					rect = m_3c08;
					m_3bf8 = (int)((rect.bottom - floor) * (1 / 2.7));
					m_3bf8 += (over.bottom - GetDrawRect().top) / 4;
					number = (int)((rect.GetCenter().x + screen.GetCenter().x * (m_3bf8 * 0.006)) / (m_3bf8 * 0.006 + 1));
					y = (int)(m_3bf8 * -2.7);
					m_3c08.Move(PointOf(number - Width(m_3c08) / 2 - m_3c08.left, y));
					goto restart;
				}
				m_3c18 = 1;
				m_3c08 = GetDrawRect();
				for (int i = 0; i < 5; i++) {
					if (Distance(m_3c08.GetCenter(), m_3c20[i].GetCenter()) > 25)
						break;
				}
				if (i == 5)
					i = 4;
				XTPoint<int> way = m_3c08.GetCenter() - m_3c20[i].GetCenter();
				m_angle = atan2(way.y, way.x);
				double slow = cos(m_angle) * 0.7;
				if (slow < 0)
					slow = -slow;
				m_speed *= slow + 0.05;
				if (m_speed < 2)
					m_speed = 2;
				goto restart;
			}
			if (!IsLevitatingOverCase(over)) {
				m_angle = -m_angle;
				bounced = true;
				m_bounced = true;
			}
		}
		NormalizeAngle(m_angle);
		if (rect.right > world.right && GoesRight(m_angle)) {
			m_angle += pi * 0.5;
			m_angle *= -1.0;
			m_angle -= pi * 0.5;
		}
		if (rect.left < world.left && GoesLeft(m_angle)) {
			m_angle += pi * 0.5;
			m_angle *= -1.0;
			m_angle -= pi * 0.5;
		}
		move.x = cos(m_angle) * m_speed;
		move.y = sin(m_angle) * m_speed * 0.97 + fall;
		if (bounced)
			move.y *= bounce * spring;
		m_speed = sqrt(move.y * move.y + move.x * move.x);
		m_angle = atan2(move.y, move.x);
		NormalizeAngle(m_angle);
		m_3c08.Move(PointOf((int)(cos(m_angle) * m_speed), (int)(sin(m_angle) * m_speed)));
		if (m_3c18 == 0 && m_3c08.bottom >= floor)
			m_3c08.Move(PointOf(0, floor - m_3c08.bottom + 1));
		number = (m_3c08.GetCenter().x - screen.GetCenter().x) * (int)m_3bf8 / 450;
		rect.Move(PointOf(m_3c08.GetCenter().x - rect.GetCenter().x, m_3c08.bottom - rect.bottom));
		y = (int)(m_3bf8 * 2.7);
		rect.Move(PointOf((int)(number * 2.7), y));
		if (bounced) {
			for (int i = 4; i != 0; i--)
				m_3c20[i] = m_3c20[i - 1];
			m_3c20[0] = rect;
		}
		if (found && !IsLevitatingOverCase(over) && above && rect.bottom >= landing.top) {
			x = rect.GetCenter().x;
			if (x > landing.left && x < landing.right) {
				m_angle *= -1.0;
				m_speed *= 0.7;
				if (Height(landing) < 4)
					landing.bottom = landing.top + 4;
				m_bounced = true;
				m_3ba1 = true;
				rect.Move(PointOf(0, landing.bottom - Random(Height(landing) / 4) - rect.bottom));
				if (m_speed < 12) {
					m_3c18 = 2;
					m_3c08 = rect;
					m_3bf8 = 0;
					m_3c00 = 0;
					m_3680 = landing;
					m_otherLedge = ledge;
				}
			}
		}
	} else if (m_3c18 == 1) {
		rect = GetDrawRect();
		if (rect.bottom > world.bottom && GoesDown(m_angle))
			m_angle = -m_angle;
		if (rect.right > world.right && GoesRight(m_angle)) {
			m_angle += pi * 0.5;
			m_angle *= -1.0;
			m_angle -= pi * 0.5;
		}
		if (rect.top < world.top && GoesUp(m_angle))
			m_angle *= -1.0;
		if (rect.left < world.left && GoesLeft(m_angle)) {
			m_angle += pi * 0.5;
			m_angle *= -1.0;
			m_angle -= pi * 0.5;
		}
		NormalizeAngle(m_angle);
		if (rect.top < floor && GoesUp(m_angle))
			m_angle *= -1.0;
		if (rect.top > floor && m_angle < -0.15 && m_angle > 0.15 - pi) {
			double y = sin(m_angle) * m_speed;
				if (y < 0)
					y = -y;
			y *= 1 / 700.0;
			double turn = (13 / ((double)rect.top - floor + 10) + y) * sin(-m_angle);
			m_angle = pi * -0.5 > m_angle ? m_angle - turn : m_angle + turn;
		}
		NormalizeAngle(m_angle);
		{
			SetPolarBy(move, m_speed, m_angle);
			m_3be8.x += move.x - (int)move.x;
			m_3be8.y += move.y - (int)move.y;
			if (m_3be8.x >= 1) {
				m_3be8.x -= 1;
				move.x += 1;
			}
			if (m_3be8.x <= -1) {
				m_3be8.x += 1;
				move.x -= 1;
			}
			if (m_3be8.y >= 1) {
				m_3be8.y -= 1;
				move.y += 1;
			}
			if (m_3be8.y <= -1) {
				m_3be8.y += 1;
				move.y -= 1;
			}
			rect.Move(PointOf((int)move.x, (int)move.y));
		}
		m_3c08 = rect;
		if (m_speed < 1) {
			m_speed = 0;
			m_3be8.x = m_3be8.y = 0;
		}
		m_speed *= keep;
		if (m_3680.IsNull() && m_speed == 0 && rect == old) {
			if (GetDrawRect().bottom < floor) {
				if (this == g_Case) {
				m_3c18 = 0;
			} else {
				g_Oberon.m_0004->GetLedgeList(ledges, false, true);
				for (int i = 0; i < ledges.m_size; i++) {
					XTRect<int, long> ledge = ledges[i]->GetRect();
					if (ledge.bottom == rect.bottom) {
						m_otherLedge = ledges[i];
						m_3680 = ledge;
						m_3c18 = 2;
						break;
					}
				}
				if (i == ledges.m_size)
					m_3c18 = 0;
			}
			}
		}
		if (g_Case != this && m_speed == 0 && rect == old && GetDrawRect().bottom > floor && IsLevitatingOverCase(over)) {
			relaunch = true;
			goto restart;
		}
	}
	if (!m_3664) {
		XTRect<int, long> grab = GetGrabRect();
		if (!(grab.right > screen.left && grab.left < screen.right && grab.top < screen.bottom) && m_speed == 0) {
			m_otherLedge = 0;
			m_3680.SetNull();
			XTRect<int, long> target;
			target.left = screen.left + 150;
			target.top = floor + 150;
			target.right = screen.right - 150;
			target.bottom = screen.bottom - 150;
			if (target.right <= target.left) {
				int more = (target.left - target.right + 2) / 2;
				target.left -= more;
				target.right += more;
			}
			if (target.bottom <= target.top) {
				int more = (target.top - target.bottom + 2) / 2;
				target.top -= more;
				target.bottom += more;
			}
			x = Random(Width(target)) + target.left;
			y = Random(Height(target)) + target.top;
			double dy = GetDrawPoint().y - y;
			double dx = x - GetDrawPoint().x;
			m_angle = -atan2(dy, dx);
			m_speed = (1 - keep) * 70 + 2;
			if (m_speed < 0)
				m_speed = 0;
			if (rect.right < screen.left)
				rect.Move(PointOf(screen.left - rect.right, 0));
			if (rect.left > screen.right)
				rect.Move(PointOf(screen.right - rect.left, 0));
			if (rect.top > screen.bottom)
				rect.Move(PointOf(0, screen.bottom - rect.top));
			m_3c18 = 1;
		}
	}
	if (old != rect)
		SetDrawRect(rect);
}

// moves by a distance at an angle; what is less than a pixel is kept for the next time
void AlpoSprite::SmoothPolarOffset(double length, double angle)
{
	XTPoint<int> old = GetDrawPoint();
	XTPoint<int> point = GetDrawPoint();
	XTPoint<double> place;
	place.Set(point.x, point.y);
	AddPolar(place, length, angle);
	point.x = (int)place.x;
	point.y = (int)place.y;
	m_3be8.x += place.x - point.x;
	m_3be8.y += place.y - point.y;
	point.x += (int)m_3be8.x;
	point.y += (int)m_3be8.y;
	m_3be8.x -= (int)m_3be8.x;
	m_3be8.y -= (int)m_3be8.y;
	SetDrawPoint(point);
	if (!m_grabRect.IsNull())
		m_grabRect += GetDrawPoint() - old;
}

void AlpoSprite::Draw(XTRect<int, long> *place, XTRect<int, long> *clip, XDrawPort *port, EStackDraw)
{
	if (m_filmstrip)
		m_filmstrip->DrawFilmstripImage(m_filmstrip->GetIndex(), port, clip, place, 253, false);
}

bool AlpoSprite::WasClicked()
{
	bool clicked = false;
	if (!GetGrabbing() && !s_UserGrab && !s_UserStop && g_ShlGlobals->m_2da[0] && !g_ShlGlobals->m_2da[1]) {
		XTRect<int, long> rect = GetDrawRect();
		if (rect.Contains(g_ShlGlobals->m_mouse[0])) {
			clicked = true;
			s_UserStop = this;
			g_ShlGlobals->m_49c = 10;
		}
	}
	return clicked;
}

short GetNewSessionID(short id)
{
	pfvector<AlpoSprite *, const char *> list;
	Match(eMatchAll).ScreenList(g_Oberon.m_sprites, list, false);
	bool isTaken;
	do {
		int i;
		isTaken = false;
		for (i = 0; i < list.GetSize(); i++)
			if (id == list[i]->GetID()) {
				id++;
				isTaken = true;
			}
		for (i = 0; i < PetzInfo::s_AdoptedPetLoadInfo.GetSize(); i++)
			if (id == PetzInfo::s_AdoptedPetLoadInfo[i].m_id) {
				id++;
				isTaken = true;
			}
	} while (isTaken);
	return id;
}

AlpoSprite *GetSpriteHoldingThis(AlpoSprite *sprite)
{
	pfvector<AlpoSprite *, const char *> list;
	if (sprite == g_CursorSprite || sprite->GetGrabbing() == g_CursorSprite)
		return g_CursorSprite;
	GetAlpoList(list, PetzMatch(eMatchAll), 0);
	for (int i = 0; i < list.GetSize(); i++)
		if (list[i]->GetControlSprite() == sprite)
			return list[i];
	return 0;
}
