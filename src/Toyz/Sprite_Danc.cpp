// A toy of a stick, a string and a pompom on it that swings about after the stick.
#include "PetzCommon.h"
#include <stdlib.h>
#include "XStruct.h"

// stands before the tables of Sprites.h (proven by the order of the symbols), so probably in a header
static const double c_Alpo_MinThrowSpeed = 30;

#include "Sprites.h"
#include "Affinity.h"
#include "CharacterSprite.h"
#include "DlgGlobals.h"
#include "Filmstrip.h"
#include "Oberon.h"
#include "Sprite_Case.h"
#include "Sprite_Danc.h"
#include "XDrawPort.h"

Sprite_PPom::Sprite_PPom()
{
	m_clipable = false;
	m_isUsed = true;
}

void Sprite_PPom::InitToyExtraCode(bool, Host *)
{
	m_138 = 1;
}

void Sprite_PPom::RunUpdate()
{
	AlpoSprite::RunUpdate();
	if (m_filmstrip->GetStackDone() && m_isUsed) {
		m_filmstrip->PushGroup("UsedA");
		if (!(Random() % 5))
			PlayFoleySound((EFoleySound)1, (EFlavor)-1);
		m_isUsed = false;
	}
	m_3666 = false;
	UpdateFilmstripAndRect();
}

void Sprite_PPom::RunClicksGrabbed()
{
	PlayFoleySound((EFoleySound)0, (EFlavor)-1);
}

void Sprite_PPom::RunClicksDropped()
{
	PlayFoleySound((EFoleySound)1, (EFlavor)-1);
}

void Sprite_PPom::SetUsed(AlpoSprite *)
{
	m_isUsed = true;
}

Sprite_Danc::Sprite_Danc()
{
	m_baskable = true;
	m_caseable = true;
	m_holeable = true;
	m_presable = true;
	m_grabCurs = (CursorType)5;
	m_ppom = 0;
	m_place.Set(0, 0);
	m_ppomAngle = -0.5 * pi;
	m_ppomSpeed = 0;
	m_damping = 0.9;
	m_goal.Set(0, 0);
	m_swing = Random() % 20;
	m_tip.Set(0, 0);
}

void Sprite_Danc::InitToyExtraCode(bool, Host *)
{
	m_138 = 1;
}

void Sprite_Danc::InitToyHostStuff()
{
	InitHost((EOpen)3, false, 0);
	m_ppom = NewNewPPom();
	if (m_ppom) {
		m_ppom->InitToy(true, 0);
		MoveAlpoInside(*m_ppom, 0);
	}
}

// guessed: the angle of the way from one point to another
inline float Atan(double y, double x) { return (float)atan2(y, x); }
inline float AngleTo(const XTPoint<double> &from, const XTPoint<double> &to)
{
	double y = to.y - from.y;
	return y == 0 && to.x - from.x == 0 ? 0.0f : Atan(y, to.x - from.x);
}

inline double Squares(double x, double y) { return x * x + y * y; }
inline float LengthOf(float x, float y) { return sqrtf(Squares(x, y)); }
inline float Root(double x, double y) { float sum = Squares(x, y); return sqrtf(sum); }
inline float LengthTo(const XTPoint<double> &a, const XTPoint<double> &b) { double x = b.x - a.x; double y = b.y - a.y; float sum = x * x + y * y; return sqrtf(sum); }
inline double LengthD(double x, double y) { return sqrt(Squares(x, y)); }
inline double DistanceOf(const XTPoint<double> &a, const XTPoint<double> &b)
{
	double x = a.x - b.x, y = a.y - b.y;
	double sum = x * x + y * y;
	return sqrt(sum);
}

// guessed: a way of some length at an angle
inline void AddWay(XTPoint<double> &p, double length, double angle)
{
	p.x += cos(angle) * length;
	p.y += sin(angle) * length;
}
inline void SetWay(XTPoint<double> &p, double length, double angle)
{
	p.x = cos(angle) * length;
	p.y = sin(angle) * length;
}

// guessed: the rectangle around two others
inline void SetUnion(XTRect<int, long> &to, const XTRect<int, long> &a, const XTRect<int, long> &b)
{
	to.left = a.left < b.left ? a.left : b.left;
	int top = a.top < b.top ? a.top : b.top;
	to.top = top;
	int right = a.right > b.right ? a.right : b.right;
	to.right = right;
	int bottom = a.bottom > b.bottom ? a.bottom : b.bottom;
	to.bottom = bottom;
}

void Sprite_Danc::RunUpdate()
{
	XTPoint<double> end;
	end.Set(0, 0);
	XTRect<int, long> rect;
	rect.SetNull();
	pfvector<AlpoSprite *, const char *> list(0);
	AlpoSprite::RunUpdate();
	if (m_ppom) {
		XTPoint<int> place = GetDrawPoint();
		if (place != GetDrawPoint() || m_ppom->GetGrabbing()) {
			m_swing += 0.21;
			while (m_swing > pi)
				m_swing -= twoPi;
		}
		place = GetDrawPoint() += MakePoint(0, -90);
		double angle = m_swing;
		XTPoint<double> middle;
		m_goal.Set(cos(angle) * 60 + (middle.x = place.x), sin(angle) * 10 + (middle.y = place.y));
		if (m_ppom->GetGrabbing()) {
			m_place.x = m_ppom->GetDrawPoint().x;
			m_place.y = m_ppom->GetDrawPoint().y;
			m_ppomSpeed = 0;
			m_ppomAngle = 0;
		}
		if (m_ppom->GetDropped()) {
			m_ppomSpeed = m_ppom->GetSpeed();
			m_ppomAngle = m_ppom->GetAngle();
		}
		AddWay(m_place, m_ppomSpeed, m_ppomAngle);
		end = middle;
		angle = AngleTo(end, m_place);
		double c = cos(angle);
		double cx = c * 120;
		double s = sin(angle);
		double reach = LengthD(cx, s * 40);
		if (DistanceOf(m_place, end) > reach) {
			if (m_ppom->GetGrabbing()) {
				AddVelocity(DistanceOf(m_place, end) - reach, angle);
				double over = DistanceOf(m_place, end) - reach;
				end.x += over * c;
				end.y += over * s;
				SetDrawPoint(MakePoint(end.x, (int)end.y + 90));
				ScriptSprite *holder = m_3314;
				if (holder) {
					if (holder->GetIsChrz())
						((CharacterSprite *)holder)->DetachSprites(-1, 666);
					else
						holder->EndControlSprite();
				}
			}
			m_ppomSpeed *= 0.75;
			end.x += c * reach;
			end.y += s * reach;
			m_place = end;
		}
		SetWay(end, m_ppomSpeed, m_ppomAngle);
		AddWay(end, LengthTo(m_place, m_goal) / 3.0f, AngleTo(m_place, m_goal));
		m_ppomSpeed = LengthOf(end.x, end.y) * m_damping;
		m_ppomAngle = end.y == 0 && end.x == 0 ? 0 : atan2f(end.y, end.x);
		if (m_ppomSpeed < 0.25)
			m_ppomSpeed = 0;
		else {
			m_ppom->SetDrawPoint(MakePoint(m_place.x, m_place.y));
			m_ppom->SetUsed(0);
			SetDirty(true);
		}
		SetUnion(rect, GetDrawRect(), m_ppom->GetDrawRect());
		SetDirty(rect, false);
	}
	UpdateFilmstripAndRect();
}

void Sprite_Danc::RunClicksGrabbed(const char *command)
{
	ToySprite::RunClicksGrabbed(command);
	PushEventToAllPetz((EventName)2, m_ppom, m_grabbing, 0);
}

void Sprite_Danc::RunClicksDropped(const char *command, const char *from)
{
	ToySprite::RunClicksDropped(command, from);
	if (m_speed < c_Alpo_MinThrowSpeed)
		PushEventToAllPetz((EventName)3, m_ppom, m_grabbingOld, 0);
	else
		PushEventToAllPetz((EventName)5, m_ppom, m_grabbingOld, 0);
}

void Sprite_Danc::AddInHostExtraCode(Host &host)
{
	ToySprite::AddInHostExtraCode(host);
	if (m_grabbingOld && &host == g_Case)
		PushEventToAllPetz((EventName)1, m_ppom, m_grabbingOld, 0);
	if (m_0008)
		SetOpen((m_host ? m_host->m_open : 0) == 3 ? (EOpen)3 : (EOpen)0);
}

void Sprite_Danc::RemInHostExtraCode(Host &host, const char *from, const char *to)
{
	ToySprite::RemInHostExtraCode(host, from, to);
	if (dynamic_cast<AlpoSprite *>(&host)) {
		if (m_grabbing && &host == g_Case)
			PushEventToAllPetz((EventName)0, m_ppom, m_grabbing, 0);
		if (host.m_open != 3 && m_ppom) {
			XTPoint<int> place = GetDrawPoint();
			m_place.Set(place.x, place.y - 90);
			m_ppom->SetDrawPoint(MakePoint(m_place.x, m_place.y));
		}
	}
	if (m_0008)
		SetOpen((EOpen)3);
}

bool Sprite_Danc::SetShouldIBeDeleted(bool isToBe)
{
	if (m_ppom)
		m_ppom->SetShouldIBeDeleted(isToBe);
	return AlpoSprite::SetShouldIBeDeleted(isToBe);
}

void Sprite_Danc::Draw(XTRect<int, long> *to, XTRect<int, long> *from, XDrawPort *port, EStackDraw stack)
{
	AlpoSprite::Draw(to, from, port, stack);
	if (m_ppom) {
		XTPoint<int> tip = from->GetCenter() + m_tip, end;
		end.x = m_place.x;
		end.y = m_place.y;
		if (tip.y == end.y)
			tip.y++;
		if (tip.y >= end.y)
			port->XDrawCurveHack(tip, end, 244);
		if (tip.y <= end.y)
			port->XDrawCurveHack(end, tip, 244);
		m_ppom->DrawStacked(port, (EStackDraw)0);
	}
}
