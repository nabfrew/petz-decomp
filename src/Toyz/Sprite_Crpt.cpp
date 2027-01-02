// A carpet: dropped on the ground it unrolls, clicked it rolls up again, and it can float.
#include "PetzCommon.h"
#include <stdlib.h>
#include "XStruct.h"
#include "Sprites.h"
#include "Affinity.h"
#include "Area.h"
#include "CDataFile.h"
#include "Filmstrip.h"
#include "Oberon.h"
#include "ShlGlobals.h"
#include "Sprite_Case.h"
#include "Sprite_Crpt.h"
#include "SSvGlobals.h"

static const char c_Carpet_Rolled[] = "%s %d's rolled";

Sprite_Crpt::Sprite_Crpt() : m_state(eRolled), m_saved(0)
{
	m_physical = true;
	m_caseable = true;
	m_baskable = false;
	m_holeable = false;
	m_presable = false;
	m_saveable = true;
	m_grabable = true;
	m_grabCurs = (CursorType)4;
}

// guessed; that it is a function in place is proven, GetSaveable is called through the table
inline bool IsToBeSaved(const AlpoSprite &sprite)
{
	return g_ShlGlobals && g_ShlGlobals->m_2c && g_ShlGlobals->m_30 && !g_SSvGlobals->m_10 && sprite.GetSaveable()
		&& !(sprite.m_loadInfo.m_flags & 0x200);
}

Sprite_Crpt::~Sprite_Crpt()
{
	if (IsToBeSaved(*this)) {
		char key[256];
		sprintf(key, c_Carpet_Rolled, m_loadInfo.m_file, m_loadInfo.m_id);
		if (g_ShlGlobals->m_2d) {
			m_saved = m_state == eRolled ? 1 : 2;
			g_DataFile.SetInstData(key, &m_saved, sizeof(m_saved), 3);
		} else
			g_DataFile.DelInstData(key);
	}
}

void Sprite_Crpt::InitToyExtraCode(bool, Host *)
{
	char key[256];
	sprintf(key, c_Carpet_Rolled, m_loadInfo.m_file, m_loadInfo.m_id);
	g_DataFile.GetInstData(key, &m_saved, sizeof(m_saved), 3, false);
	if (m_saved == 2) {
		m_3b70 = -50000;
		m_3b7c = true;
		m_state = eUnrolled;
	} else
		m_state = eRolled;
}

void Sprite_Crpt::AddInHostExtraCode(Host &host)
{
	if (&host == g_Case) {
		m_grabable = true;
		m_state = eRolled;
	}
	ToySprite::AddInHostExtraCode(host);
}

void Sprite_Crpt::RemInHostExtraCode(Host &host, const char *from, const char *to)
{
	ToySprite::RemInHostExtraCode(host, from, m_state == eUnrolled ? "RestingB" : to);
}

void Sprite_Crpt::RunClicks()
{
	if (m_state == eUnrolled) {
		if (WasClicked()) {
			m_filmstrip->PushGroup("Roll");
			m_state = eRollingUp;
		}
	} else
		AlpoSprite::RunClicks();
}

void Sprite_Crpt::RunClicksDropped(const char *, const char *)
{
	m_filmstrip->PushGroup("DroppedA");
	m_state = eDropped;
	m_grabable = false;
}

// Guessed helper. With it CheckForUnroll calls GetTL for the current draw rectangle.
static inline XTRect<int, long> CurrentBounds(const Filmstrip &strip)
{
	return strip.GetBounds(strip.GetIndex());
}

XTRect<int, long> Sprite_Crpt::GetAreaRect(short index) const
{
	XTRect<int, long> here = GetDrawRect();
	XTRect<int, long> now = CurrentBounds(*m_filmstrip);
	XTRect<int, long> then = m_filmstrip->GetBounds(index);
	then += here.GetTL() - now.GetTL();
	return then;
}

bool IsGround(ESurface surface)
{
	return surface != 13 && surface != 14;
}

void Sprite_Crpt::GetNearItems(const XTRect<int, long> &rect, pfvector<AlpoSprite *, const char *> &list)
{
	pfvector<AlpoSprite *, const char *> all(0);
	GetAlpoList(all, 0);
	for (int i = 0; i < all.GetSize(); i++) {
		AlpoSprite *sprite = all[i];
		if (sprite != this && sprite->GetIsToyz()) {
			XTRect<int, long> other = sprite->GetDrawRect();
			if (other.DoesIsect(rect))
				list.Append(sprite);
		}
	}
}

void Sprite_Crpt::JostleItemsOnTop(const XTRect<int, long> &rect)
{
	pfvector<AlpoSprite *, const char *> list(0);
	GetNearItems(rect, list);
	for (int i = 0; i < list.GetSize(); i++)
		list[i]->SetUsed(0);
}

void Sprite_Crpt::CheckForUnroll()
{
	int count = m_filmstrip->GetCommentCount("Unroll");
	short first = m_filmstrip->GetCommentIndex("Unroll");
	XTRect<int, long> rect = GetAreaRect(count + first - 1);
	Area *area = GetHostArea(*this);
	if (IsGround(area->GetSurfaceAt(MakePoint(rect.left, rect.top)))
		&& IsGround(area->GetSurfaceAt(MakePoint(rect.right, rect.top)))) {
		m_filmstrip->PushGroup("Unroll");
		m_state = eUnrolled;
		JostleItemsOnTop(rect);
		SetAdjValue((EAdj)2, 68);
		m_3b70 = -50000;
		m_3b7c = true;
	} else {
		m_filmstrip->PushGroup("RestingA");
		m_state = eRolled;
		m_grabable = true;
	}
}

void Sprite_Crpt::ChangeState()
{
	if (m_state == eDropped)
		CheckForUnroll();
	else if (m_state == eRollingUp) {
		m_grabable = true;
		m_3b70 = 0;
		m_3b7c = true;
		SetDirty(true);
		m_state = eRolled;
	} else if (m_state == eFloating) {
		m_filmstrip->PushGroup("Float");
		m_state = eUnrolled;
	}
}

void Sprite_Crpt::RunUpdate()
{
	AlpoSprite::RunUpdate();
	if (m_filmstrip->GetStackDone())
		ChangeState();
	UpdateFilmstripAndRect();
}

bool Sprite_Crpt::DoFloatCarpet()
{
	bool isFree = m_state == eUnrolled;
	if (isFree) {
		XTRect<int, long> rect = GetDrawRect();
		pfvector<AlpoSprite *, const char *> list(0);
		GetAlpoList(list, 0);
		for (int i = 0; i < list.GetSize() && isFree; i++)
			if (list[i] != this)
				isFree = !list[i]->GetDrawRect().DoesIsect(rect);
		if (isFree)
			m_state = eFloating;
	}
	return isFree;
}
