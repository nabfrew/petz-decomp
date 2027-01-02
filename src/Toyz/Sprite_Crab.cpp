// A crab that hides, comes out and walks about; a hand or a pet drives it back.
#include "PetzCommon.h"
#include <stdlib.h>
#include "XStruct.h"
#include "Sprites.h"
#include "Affinity.h"
#include "Area.h"
#include "Filmstrip.h"
#include "Oberon.h"
#include "ShlGlobals.h"
#include "Sprite_Crab.h"

Sprite_Crab::Sprite_Crab()
{
	m_timer = Random() % 1400 + 210;
	m_isOut = false;
	m_isChanging = false;
	m_isSlowing = true;
	m_3664 = true;
	m_walkSpeed = 0;
	m_walkAngle = 0;
}

#define TOY_DIR "\\Art\\Sprites\\Toyz\\"

void Sprite_Crab::InitToyResources()
{
	char tag[256];
	char file[256];
	LoadString(*(m_libraries ? m_libraries->GetInstanceList() : &s_NullLibInstance), 1002, tag, sizeof(tag));
	sprintf(file, "%s%s\\%s.flm", TOY_DIR, tag, tag);
	m_filmstrip = new Filmstrip(m_libraries);
	m_filmstrip->LoadFilmstrip(file);
	m_filmstrip->SetIndex(0);
	sprintf(file, "%s%s\\Sounds_%s.txt", TOY_DIR, tag, tag);
	XSoundInit(file);
	sprintf(file, "%s%s\\BEvent_%s.txt", TOY_DIR, tag, tag);
	GetBannerDataFromFile(file, m_banners);
}

// guessed: the angle of the way from one point to another
inline float AngleTo(const XTPoint<int> &from, const XTPoint<int> &to)
{
	if (to.y - from.y == 0 && to.x - from.x == 0)
		return 0;
	float y = to.y - from.y;
	float x = to.x - from.x;
	return atan2f(y, x);
}

// guessed: an angle is brought back between -pi and pi
inline void FixAngle(double &angle)
{
	while (angle > pi)
		angle -= twoPi;
	while (angle < -pi)
		angle += twoPi;
}

void Sprite_Crab::RunUpdate()
{
	pfvector<AlpoSprite *, const char *> list(0);
	AlpoSprite::RunUpdate();
	if (m_isOut) {
		XTRect<int, long> rect;
		GetAlpoList(list, 0);
		bool isFree = true;
		for (int i = 0; i < list.GetSize(); i++)
			if (list[i]->GetIsPetz() && list[i]->GetDrawRect().DoesIsect(GetDrawRect())) {
				Hide();
				isFree = false;
				break;
			}
		if (isFree && GetDrawRect().Contains(g_ShlGlobals->GetMouse(0)))
			Hide();
		else if (m_timer) {
			m_timer = Max(m_timer - 1, 0);
			if (m_isChanging && m_filmstrip->GetStackDone())
				m_isChanging = false;
			if (!m_isChanging) {
				if (m_isSlowing) {
					m_walkSpeed = Clamp(m_walkSpeed - 0.2, 0.0, 4.0);
					m_walkAngle += (Random() % 5 - 2) * 0.1;
					if (m_filmstrip->GetStackDone() && percentChance(5))
						m_filmstrip->PushGroup("WalkA");
					if (percentChance(5))
						m_isSlowing = false;
				} else {
					m_walkSpeed = Clamp(m_walkSpeed + (Random() % 5 - 2) * 0.1, 0.5, 6.0);
					m_walkAngle += (Random() % 3 - 1) * 0.1;
					if (m_filmstrip->GetStackDone())
						m_filmstrip->PushGroup(m_walkSpeed < 1.5 ? "WalkA" : m_walkSpeed < 3.0 ? "WalkB" : "WalkC");
					if (percentChance(2))
						m_isSlowing = true;
				}
				if (!GetDrawRect().DoesIsect(g_ShlGlobals->m_screen)) {
					XTPoint<int> center = g_ShlGlobals->m_screen.GetCenter();
					m_walkAngle = AngleTo(GetDrawPoint(), center);
				}
				FixAngle(m_walkAngle);
				SmoothPolarOffset(m_walkSpeed, m_walkAngle);
				int depth = g_Oberon.m_0004->GetHorizonAt(GetDrawRect().GetCenter()) - GetDrawRect().top;
				if (depth > 0) {
					rect = GetDrawRect();
					rect.Offset(0, depth);
					SetDrawRect(rect);
				}
			}
		} else
			Hide();
	} else if (GetGrabbing())
		m_timer = Random() % 1400 + 210;
	else if (m_timer) {
		m_timer = Max(m_timer - 1, 0);
		if (m_isChanging && m_filmstrip->GetStackDone()) {
			m_isChanging = false;
			SetGrabable(true);
		}
	} else
		Open();
	UpdateFilmstripAndRect();
}

void Sprite_Crab::Open()
{
	m_timer = Random() % 140 + 700;
	m_isOut = true;
	m_isChanging = true;
	m_isSlowing = true;
	m_walkSpeed = 0;
	m_walkAngle = Random() % 2 ? 0.0 : pi;
	m_filmstrip->PushGroup("CrabA");
	SetGrabable(false);
}

void Sprite_Crab::Hide()
{
	m_timer = Random() % 1400 + 210;
	m_isOut = false;
	m_isChanging = true;
	m_isSlowing = true;
	m_walkSpeed = 0;
	m_walkAngle = Random() % 2 ? 0.0 : pi;
	m_filmstrip->Reset(false);
	m_filmstrip->PushGroup("HideA");
}
