// A brush and a can with paint for the pets.
#include "PetzCommon.h"
#include <stdlib.h>
#include "XStruct.h"
#include "Sprites.h"
#include "Affinity.h"
#include "Area.h"
#include "CDataFile.h"
#include "ChrzMatch.h"
#include "CursorSprite.h"
#include "Filmstrip.h"
#include "Oberon.h"
#include "PetSprite.h"
#include "PetzApp.h"
#include "ShlGlobals.h"
#include "Sprite_Case.h"
#include "Sprite_PBru.h"
#include "Sprite_PCan.h"
#include "SSvGlobals.h"
#include "XBallz.h"

static const XTPoint<int> c_PBru_HotSpot = { -18, -10 };
static const char c_PBru_PaintColorKey[] = "%s %d's Paint Color";
static const char c_PCan_PaintColorKey[] = "%s %d's Paint Color";

Sprite_PBru::Sprite_PBru()
{
	m_baskable = true;
	m_caseable = true;
	m_holeable = true;
	m_pCanable = true;
	m_presable = true;
	m_3670 = 20;
	m_ticks = 0;
	m_color = 7;
}

// guessed, the same as in Sprite_Cloc.cpp
inline bool IsToBeSaved(const AlpoSprite &sprite)
{
	return g_ShlGlobals && g_ShlGlobals->m_2c && g_ShlGlobals->m_30 && !g_SSvGlobals->m_10 && sprite.GetSaveable()
		&& !(sprite.m_loadInfo.m_flags & 0x200);
}

Sprite_PBru::~Sprite_PBru()
{
	if (IsToBeSaved(*this)) {
		char key[256];
		sprintf(key, c_PBru_PaintColorKey, m_loadInfo.m_file, m_loadInfo.m_id);
		if (g_ShlGlobals->m_2d)
			g_DataFile.SetInstData(key, &m_color, sizeof(m_color), 3);
		else
			g_DataFile.DelInstData(key);
	}
}

void Sprite_PBru::InitToyExtraCode(bool, Host *)
{
	char key[256];
	sprintf(key, c_PBru_PaintColorKey, m_loadInfo.m_file, m_loadInfo.m_id);
	g_DataFile.GetInstData(key, &m_color, sizeof(m_color), 3, false);
	SetColor(m_color);
}

void Sprite_PBru::RunUpdate()
{
	AlpoSprite::RunUpdate();
	m_ticks = Max(0, m_ticks - 1);
	if (m_grabbing && m_ticks == 0)
		Paint();
	UpdateFilmstripAndRect();
}

void Sprite_PBru::SetUsed(AlpoSprite *sprite)
{
	if (m_ticks == 0)
		Paint();
	AlpoSprite::SetUsed(sprite);
}

int Sprite_PBru::SetColor(int color)
{
	m_color = color;
	int ramp = (color * 5 + 5) * 2;
	m_filmstrip->RemapColor(80, ramp, 10);
	m_awayFilmstrip->RemapColor(80, ramp, 10);
	SetDirty(true);
	return m_color;
}

void Sprite_PBru::Paint()
{
	pfvector<AlpoSprite *, const char *> list(0);
	if (g_CursorSprite->m_3cc4 > 5880 && !IsSaverOn())
		return;
	GetAlpoList(list, ChrzMatch(eMatchAll), 0);
	bool painted = false;
	XTRect<int, long> rect;
	XTPoint<int> at = GetDrawPoint() += c_PBru_HotSpot;
	for (int i = list.GetSize() - 1; i >= 0; i--) {
		if (list[i]->GetDrawRect().Contains(at)) {
			if (!list[i]->GetIsBehind(*g_Case, true) || !g_Case->GetDrawRect().Contains(at)) {
				if (list[i]->GetIsPetz()) {
					PetSprite *pet = (PetSprite *)list[i];
					rect = pet->GetDrawRect();
					int area = pet->m_ballz->HitColorGroupTest(rect, pet->m_nextBallState, at);
					if (area >= 0 && (!IsSaverOn() || pet->m_loadInfo.m_flags & 0x200)) {
						pet->m_ballz->SetGroupColor(area, m_color);
						pet->PushEvent((EventName)14, this, m_grabbing ? (AlpoSprite *)m_grabbing : g_CursorSprite);
						if (!IsSaverOn())
							pet->CreateHeadShot((ColorTypes)243);
						painted = true;
					}
				}
				if (list[i]->GetIsMice()) {
					CharacterSprite *mouse = (CharacterSprite *)list[i];
					mouse->m_ballz->SetGroupBallColor(9, m_color);
					painted = true;
				}
				if (painted) {
					m_ticks = m_filmstrip->GetCommentCount("UsedA");
					if (m_grabbing && m_filmstrip->GetStackDone())
						m_filmstrip->PushGroup("UsedA");
					PlayFoleySound((EFoleySound)8, (EFlavor)-1);
				}
			}
			break;
		}
	}
}

inline AlpoSprite *GetAlpo(Host &host) { return dynamic_cast<AlpoSprite *>(&host); }
inline void SetColorOf(Sprite_PBru &b, AlpoSprite *s) { b.SetColor(((Sprite_PCan *)s)->GetColor()); }

void Sprite_PBru::AddInHostExtraCode(Host &host)
{
	ToySprite::AddInHostExtraCode(host);
	if (AdjMatch((EAdj)2, eTestEqual, 20).ScreenAlpo(GetAlpo(host)))
		SetColorOf(*this, GetAlpo(host));
}

Sprite_PCan::Sprite_PCan()
{
	m_baskable = true;
	m_caseable = true;
	m_holeable = true;
	m_presable = true;
	m_grabCurs = (CursorType)5;
	m_3674 = 19;
	m_inside.SetNull();
	m_ticks = 0;
	m_color = 7;
}

Sprite_PCan::~Sprite_PCan()
{
	if (IsToBeSaved(*this)) {
		char key[256];
		sprintf(key, c_PCan_PaintColorKey, m_loadInfo.m_file, m_loadInfo.m_id);
		if (g_ShlGlobals->m_2d)
			g_DataFile.SetInstData(key, &m_color, sizeof(m_color), 3);
		else
			g_DataFile.DelInstData(key);
	}
}

void Sprite_PCan::InitToyExtraCode(bool, Host *)
{
	char key[256];
	sprintf(key, c_PCan_PaintColorKey, m_loadInfo.m_file, m_loadInfo.m_id);
	g_DataFile.GetInstData(key, &m_color, sizeof(m_color), 3, false);
	SetColor(m_color);
}

void Sprite_PCan::InitToyHostStuff()
{
	InitHost((EOpen)2, false, 0);
}

void Sprite_PCan::RealFillOnce(ERunMode, bool again)
{
	if (!again) {
		Sprite_PBru *brush = NewNewPBru();
		if (brush) {
			brush->InitToy(true, 0);
			MoveAlpoInside(*brush, 0);
		}
	}
}

void Sprite_PCan::RunUpdate()
{
	AlpoSprite::RunUpdate();
	m_ticks = Max(0, m_ticks - 1);
	UpdateFilmstripAndRect();
}

void Sprite_PCan::RunClicksClicked()
{
	AlpoSprite::RunClicksClicked();
	HMENU menu = g_ShlGlobals->NewPopupMenu();
	MENUITEMINFO info;
	memset(&info, 0, sizeof(info));
	for (int i = 0; i < 14; i++) {
		info.cbSize = sizeof(info);
		info.fMask = MIIM_ID | MIIM_STATE | MIIM_TYPE;
		info.fType = MFT_OWNERDRAW;
		info.fState = 0;
		info.wID = i + 100;
		info.hSubMenu = 0;
		info.hbmpChecked = 0;
		info.hbmpUnchecked = 0;
		info.dwItemData = 0;
		info.dwTypeData = 0;
		info.cch = 0;
		InsertMenuItem(menu, i, TRUE, &info);
	}
	XTPoint<int> at;
	at.x = GetDrawRect().right - 3;
	at.y = (GetDrawRect().bottom + GetDrawRect().top) / 2;
	ClientToScreen(g_ShlGlobals->m_window, (POINT *)&at);
	ShellRequest request(9);
	g_ShlGlobals->m_48c = at;
	g_ShlGlobals->m_494 = false;
	g_ShlGlobals->m_paintCan = this;
	request.m_4 = (int)g_ShlGlobals->m_popupMenu;
	g_PetzApp.m_commands.Push(request);
}

void Sprite_PCan::RunClicksGrabbed(const char *)
{
	ToySprite::RunClicksGrabbed(GetHostSize(0) ? "GrabbedB" : "GrabbedA");
}

void Sprite_PCan::RunClicksDropped(const char *, const char *)
{
	ToySprite::RunClicksDropped(GetHostSize(0) ? "DroppedB" : "DroppedA", GetHostSize(0) ? "RestingB" : "RestingA");
}

EDrop Sprite_PCan::GetDropTest(const AlpoSprite &sprite) const
{
	if (m_inside.Contains(sprite.GetDrawPoint()) || m_inside.Contains(g_ShlGlobals->GetMouse(0))) {
		if (sprite.GetPCanable() && GetMoreRoom())
			return (EDrop)2;
		if (GetHostArea(*this))
			return (EDrop)1;
	}
	return (EDrop)0;
}

bool Sprite_PCan::MoveAlpoInside(AlpoSprite &sprite, AlpoSprite *user)
{
	sprite.SetDrawPoint(m_inside.GetCenter());
	sprite.SetGrabRect(m_inside);
	if (user)
		PlayFoleySound((EFoleySound)5, (EFlavor)-1);
	return Host::MoveAlpoInside(sprite, user);
}

void Sprite_PCan::SetUsed(AlpoSprite *sprite)
{
	if (m_ticks == 0)
		Paint();
	AlpoSprite::SetUsed(sprite);
}

inline Sprite_PBru *AsBrush(AlpoSprite *s) { return (Sprite_PBru *)s; }
// guessed; that it takes the sprite, not the Host, is proven
inline bool HoldsToyz(const AlpoSprite &sprite) { return sprite.m_0008; }

int Sprite_PCan::SetColor(int color)
{
	pfvector<AlpoSprite *, const char *> list(0);
	m_color = color;
	int ramp = (color * 5 + 5) * 2;
	m_filmstrip->RemapColor(80, ramp, 10);
	m_awayFilmstrip->RemapColor(80, ramp, 10);
	if (HoldsToyz(*this) && GetHostList(list, 0))
		for (int i = 0; i < list.GetSize(); i++)
			if (list[i]->GetAdjValue((EAdj)2) == 19)
				AsBrush(list[i])->SetColor(m_color);
	SetDirty(true);
	return m_color;
}

void Sprite_PCan::Paint()
{
	pfvector<AlpoSprite *, const char *> list(0);
	if (g_CursorSprite->m_3cc4 > 5880 && !IsSaverOn())
		return;
	GetAlpoList(list, ChrzMatch(eMatchAll), 0);
	bool painted = false;
	XTRect<int, long> rect;
	XTPoint<int> at = GetDrawPoint();
	for (int i = list.GetSize() - 1; i >= 0; i--) {
		if (list[i]->GetDrawRect().Contains(at)) {
			if (!list[i]->GetIsBehind(*g_Case, true) || !g_Case->GetDrawRect().Contains(at)) {
				if (list[i]->GetIsPetz()) {
					PetSprite *pet = (PetSprite *)list[i];
					rect = pet->GetDrawRect();
					int area = pet->m_ballz->HitColorGroupTest(rect, pet->m_nextBallState, at);
					if (area >= 0 && (!IsSaverOn() || pet->m_loadInfo.m_flags & 0x200)) {
						pet->m_ballz->SetGroupColor(area, m_color);
						pet->PushEvent((EventName)14, this, m_grabbing ? (AlpoSprite *)m_grabbing : g_CursorSprite);
						if (!IsSaverOn())
							pet->CreateHeadShot((ColorTypes)243);
						painted = true;
					}
				}
				if (list[i]->GetIsMice()) {
					CharacterSprite *mouse = (CharacterSprite *)list[i];
					mouse->m_ballz->SetGroupBallColor(9, m_color);
					painted = true;
				}
				if (painted) {
					m_ticks = 14;
					if (m_grabbing && m_filmstrip->GetStackDone())
						m_filmstrip->PushGroup("UsedA");
					PlayFoleySound((EFoleySound)8, (EFlavor)-1);
				}
			}
			break;
		}
	}
}

void Sprite_PCan::MoveAwayFrameTo(int index, XTRect<int, long> &rect, XTPoint<int> &offset)
{
	MoreAwayFrameTo(m_awayFilmstrip->GetCommentIndex(GetHostSize(0) ? "AwayA" : "AwayB") + index, rect, offset);
}

void Sprite_PCan::AddAlpoExtraCode(AlpoSprite &sprite)
{
	m_filmstrip->PushGroup("RestingB");
	UpdateFilmstripAndRect();
	AlpoSprite::AddAlpoExtraCode(sprite);
}

void Sprite_PCan::RemAlpoExtraCode(AlpoSprite &sprite)
{
	m_filmstrip->PushGroup("RestingA");
	UpdateFilmstripAndRect();
	PlayFoleySound((EFoleySound)3, (EFlavor)-1);
	AlpoSprite::RemAlpoExtraCode(sprite);
}

void Sprite_PCan::RemInHostExtraCode(Host &host, const char *, const char *)
{
	ToySprite::RemInHostExtraCode(host, GetHostSize(0) ? "GrabbedB" : "GrabbedA", GetHostSize(0) ? "RestingB" : "RestingA");
}

// guessed
inline XTPoint<int> CenterOf(const Sprite_PCan &can) { return can.m_inside.GetCenter(); }

void Sprite_PCan::FixRects(bool force)
{
	pfvector<AlpoSprite *, const char *> list(0);
	if (GetHostSprite() == g_Case) {
		m_inside = GetDrawRect();
		m_inside.bottom = m_inside.top + 15;
	} else {
		m_inside = GetDrawRect();
		m_inside.bottom = m_inside.top + 30;
	}
	GetHostList(list, 0);
	if (GetMoved() || force) {
		SetMoved(false);
		for (int i = 0; i < list.GetSize(); i++)
			list[i]->SetDrawPoint(CenterOf(*this));
	}
	for (int i = 0; i < list.GetSize(); i++) {
		list[i]->SetGrabRect(m_inside);
		SetDirty(list[i]->GetDrawRect(), false);
		SetDirty(list[i]->m_dirty, false);
	}
}
