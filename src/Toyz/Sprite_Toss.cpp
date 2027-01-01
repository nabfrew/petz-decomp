// A disc to throw: it flies out of the picture and comes back in from there.
#include "PetzCommon.h"
#include <stdlib.h>
#include "XStruct.h"
#include "Area.h"
#include "CursorSprite.h"
#include "Filmstrip.h"
#include "Oberon.h"
#include "ShlGlobals.h"
#include "Sprite_Toss.h"

static const double c_Alpo_MinThrowSpeed = 30;
static const double c_Toss_FlySpeed = 20;

Sprite_Toss::Sprite_Toss()
{
	m_baskable = true;
	m_caseable = true;
	m_holeable = true;
	m_presable = true;
	m_rise = 0;
	m_passes = 0;
	m_wait = 0;
	m_height = 0;
	m_rounds = 0;
	m_isLanding = false;
	strcpy(m_loop, "");
}

// guessed: an angle is brought back between -pi and pi
inline void FixAngle(double &angle)
{
	while (angle > pi)
		angle -= twoPi;
	while (angle < -pi)
		angle += twoPi;
}

void Sprite_Toss::RunUpdate()
{
	AlpoSprite::RunUpdate();
	if (!GetPhysical()) {
		if (m_wait) {
			m_wait--;
			UpdateFilmstripAndRect();
			return;
		}
		m_height = Max(m_isLanding ? m_height - 1 : m_height + 1, 0);
		m_speed = m_passes * 2 + c_Toss_FlySpeed;
		SmoothPolarOffset(m_speed, m_angle);
		m_rise = Max(Min(m_rise + Rand(3) - 1, 5), m_isLanding ? 0 : -5);
		XTPoint<int> place = GetDrawPoint() += MakePoint(0, m_rise);
		SetDrawPoint(place);
		if (m_filmstrip->GetStackDone()) {
			if (m_isLanding && m_height == 0) {
				m_filmstrip->PushGroup("DroppedA");
				m_filmstrip->PushGroup("RestingA");
				SetClipable(true);
				SetPhysical(true);
				m_speed = c_Toss_FlySpeed + 10.0;
				PlayFoleySound((EFoleySound)1, (EFlavor)-1);
			} else
				m_filmstrip->PushGroup(m_loop);
		}
		if (m_rounds++ == 0) {
			PlayFoleySound((EFoleySound)6, (EFlavor)-1);
			PushEventToAllPetz((EventName)5, this, g_CursorSprite, 0);
		}
		if (!m_isLanding && !GetDrawRect().DoesIsect(g_ShlGlobals->m_screen)) {
			SetFlyingLoop(false);
			int quarter = Height(g_ShlGlobals->m_screen) / 4;
			int y = Rand(quarter * 2) - quarter + place.y;
			y = Min(y, quarter * 3);
			y = Max(y, quarter);
			if (-halfpi < m_angle && m_angle < halfpi) {
				place.x = Width(GetDrawRect()) / 2 + g_ShlGlobals->m_screen.right + 2;
				place.y = y;
				m_angle = pi;
			} else {
				place.x = g_ShlGlobals->m_screen.left - Width(GetDrawRect()) / 2 - 2;
				place.y = y;
				m_angle = 0;
			}
			FixAngle(m_angle);
			m_rise = -m_rise;
			if (--m_passes == 0) {
				m_height = m_height > 10 ? Random() % (m_height / 2) + m_height / 4 : 10;
				m_isLanding = true;
				int ground = g_Oberon.m_0004->GetHorizonAt(place);
				if (place.y < ground)
					place.y = Rand(100) + ground + 100;
			} else
				m_height = 0;
			m_wait = 14;
			m_rounds = 0;
			SetDrawPoint(place);
		}
	}
	UpdateFilmstripAndRect();
}

// guessed: how far two points are from each other
inline int GetDistance(const XTPoint<int> &a, const XTPoint<int> &b)
{
	float x = a.x - b.x;
	float y = a.y - b.y;
	return sqrtf(y * y + x * x) - c_Alpo_MinThrowSpeed;
}

void Sprite_Toss::RunClicksDropped(const char *dropped, const char *resting)
{
	if (c_Toss_FlySpeed + 10.0 > m_speed) {
		ToySprite::RunClicksDropped(dropped, resting);
		SetClipable(true);
		SetPhysical(true);
	} else {
		SetClipable(false);
		SetPhysical(false);
		m_rise = 0;
		m_passes = Min(GetDistance(g_ShlGlobals->m_mouse[1], g_ShlGlobals->m_mouse[0]) / 25, 7) + 1;
		m_wait = 0;
		m_height = 0;
		m_rounds = 0;
		m_isLanding = false;
		m_speed = m_passes * 2 + c_Toss_FlySpeed;
		SetFlyingLoop(true);
		m_filmstrip->Reset(false);
		m_filmstrip->PushGroup(m_loop);
		PushEventToAllPetz((EventName)5, this, m_grabbingOld, 0);
	}
}

void Sprite_Toss::SetFlyingLoop(bool isNew)
{
	if (isNew)
		strcpy(m_loop, "UsedB");
	else
		strcpy(m_loop, Random() % 4 ? "UsedB" : "UsedA");
}
