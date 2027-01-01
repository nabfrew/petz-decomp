// A present: a box that a pet or a toy goes into, and its lid.
#include "PetzCommon.h"
#include <stdlib.h>
#include "XStruct.h"
#include "Sprites.h"
#include "Affinity.h"
#include "Area.h"
#include "DlgGlobals.h"
#include "Filmstrip.h"
#include "Oberon.h"
#include "ShlGlobals.h"
#include "Sprite_Case.h"
#include "Sprite_Pres.h"
#include "Sprite_TClo.h"

Sprite_PLid::Sprite_PLid()
{
	m_caseable = true;
	m_presable = true;
	m_3670 = 24;
}

void Sprite_PLid::RemInHostExtraCode(Host &host, const char *grabbed, const char *resting)
{
	if (m_grabbing && (&host == g_Case || &host == g_TClo)) {
		m_filmstrip->Reset(false);
		m_filmstrip->PushGroup("TakeOutA");
		m_filmstrip->PushGroup("GrabbedA");
		m_3666 = false;
	}
	ToySprite::RemInHostExtraCode(host, grabbed, resting);
}

Sprite_Pres::Sprite_Pres()
{
	m_caseable = true;
	m_3674 = eLidKind;
	m_inside.SetNull();
}

void Sprite_Pres::InitToyHostStuff()
{
	InitHost((EOpen)3, false, 0);
}

void Sprite_Pres::RealFillOnce(ERunMode, bool again)
{
	if (!again) {
		Sprite_PLid *lid = NewNewPLid();
		if (lid) {
			lid->InitToy(true, 0);
			lid->SetDrawPoint(GetDrawPoint() += MakePoint(0, -50));
			MoveAlpoInside(*lid, 0);
		}
	}
}

void Sprite_Pres::RunClicks()
{
	pfvector<AlpoSprite *, const char *> list(0);
	if (m_open == 0) {
		GetHostList(list, 0);
		for (int i = 0; i < list.GetSize(); i++)
			if (list[i]->GetAdjValue((EAdj)2) == eLidKind)
				list[i]->RunClicks();
	}
	AlpoSprite::RunClicks();
}

void Sprite_Pres::RunUpdate()
{
	AlpoSprite::RunUpdate();
	if (m_open == 0 && percentChance(2) && m_filmstrip->GetStackDone() && GetContainsPet())
		m_filmstrip->PushGroup("UsedA");
	UpdateFilmstripAndRect();
}

void Sprite_Pres::RunClicksGrabbed(const char *)
{
	ToySprite::RunClicksGrabbed(m_open ? "GrabbedB" : "GrabbedA");
}

void Sprite_Pres::RunClicksDropped(const char *, const char *)
{
	ToySprite::RunClicksDropped(m_open ? "DroppedB" : "DroppedA", m_open ? "RestingB" : "RestingA");
}

EDrop Sprite_Pres::GetDropTest(const AlpoSprite &sprite) const
{
	if ((m_inside.Contains(sprite.GetDrawPoint()) || m_inside.Contains(g_ShlGlobals->GetMouse(0))) && GetHostArea(*this)) {
		if (sprite.GetPresable() && GetMoreRoom())
			return (EDrop)2;
		return (EDrop)1;
	}
	return (EDrop)0;
}

bool Sprite_Pres::MoveAlpoInside(AlpoSprite &sprite, AlpoSprite *user)
{
	SetRects(sprite, true);
	SetDirty(sprite.GetDrawRect(), false);
	SetDirty(sprite.m_dirty, false);
	if (user)
		PlayFoleySound(sprite.GetAdjValue((EAdj)2) == eLidKind ? (EFoleySound)9 : (EFoleySound)11, (EFlavor)-1);
	return Host::MoveAlpoInside(sprite, user);
}

void Sprite_Pres::PutStuffInShelf()
{
	pfvector<AlpoSprite *, const char *> list(0);
	if (m_0008 && GetHostList(list, 0))
		for (int i = 0; i < list.GetSize(); i++)
			if (list[i]->GetAdjValue((EAdj)2) != eLidKind && (!list[i]->GetCaseable() || !g_Case->MoveAlpoInside(*list[i], this)))
				g_Oberon.MoveAlpoToHere(*list[i], -1);
}

void Sprite_Pres::AddAlpoExtraCode(AlpoSprite &sprite)
{
	if (sprite.GetAdjValue((EAdj)2) == eLidKind) {
		SetOpen((EOpen)0);
		m_filmstrip->PushGroup("RestingA");
		UpdateFilmstripAndRect();
	}
	m_138 += sprite.m_138;
	AlpoSprite::AddAlpoExtraCode(sprite);
}

void Sprite_Pres::RemAlpoExtraCode(AlpoSprite &sprite)
{
	if (sprite.GetAdjValue((EAdj)2) == eLidKind) {
		SetOpen((EOpen)3);
		m_filmstrip->PushGroup("RestingB");
		UpdateFilmstripAndRect();
		PlayFoleySound((EFoleySound)10, (EFlavor)-1);
	}
	m_138 -= sprite.m_138;
	AlpoSprite::RemAlpoExtraCode(sprite);
}

void Sprite_Pres::RemInHostExtraCode(Host &host, const char *, const char *)
{
	if (m_grabbing && (&host == g_Case || &host == g_TClo)) {
		m_filmstrip->Reset(false);
		m_filmstrip->PushGroup(m_open ? "TakeOutB" : "TakeOutA");
		m_filmstrip->PushGroup(m_open ? "GrabbedB" : "GrabbedA");
		m_3666 = false;
	}
	ToySprite::RemInHostExtraCode(host, m_open ? "GrabbedB" : "GrabbedA", m_open ? "RestingB" : "RestingA");
}

// guessed: where a sprite was some pictures ago, and by what it has moved since; the same in Sprite_Bask.cpp
inline XTPoint<int> GetOldPoint(const AlpoSprite &sprite, int ago) { return sprite.m_3ba4[ago].GetCenter(); }
inline XTPoint<int> GetWay(const XTPoint<int> &to, const XTPoint<int> &from)
{
	XTPoint<int> way;
	way.Set(to.x - from.x, to.y - from.y);
	return way;
}

inline bool IsToy(const AlpoSprite &s) { return s.GetIsToyz(); }
void Sprite_Pres::FixRects(bool force)
{
	pfvector<AlpoSprite *, const char *> list(0);
	GetHostList(list, 0);
	if (GetMoved() && m_3ba4.GetSize())
		for (int i = 0; i < list.GetSize(); i++)
			list[i]->SetDrawPoint(list[i]->GetDrawPoint() += GetWay(GetDrawPoint(), GetOldPoint(*this, 0)));
	if (GetMoved() || force) {
		force = true;
		SetMoved(false);
		m_inside = GetDrawRect();
		if (GetHostSprite())
			m_inside.bottom = m_inside.top + 10;
		else {
			if (m_open)
				m_inside.bottom = m_inside.top + 30;
			else
				m_inside.bottom = m_inside.top + 45;
			m_inside.top -= 10;
		}
	}
	for (int i = 0; i < list.GetSize(); i++) {
		if (IsToy(*list[i]))
			SetRects(*list[i], force);
		SetDirty(list[i]->GetDrawRect(), false);
		SetDirty(list[i]->m_dirty, false);
	}
	m_grabRect = GetDrawRect();
	m_grabRect.top = m_inside.bottom;
}

void Sprite_Pres::SetRects(AlpoSprite &sprite, bool moves)
{
	if (GetHostSprite()) {
		sprite.SetGrabRect(m_inside);
		return;
	}
	XTRect<int, long> rect;
	rect = sprite.GetDrawRect();
	if (moves) {
		XTRect<int, long> here;
		here = GetDrawRect();
		if (sprite.GetAdjValue((EAdj)2) != eLidKind) {
			if (rect.left < m_inside.left + 10)
				rect.Offset(m_inside.left - rect.left + 10, 0);
			if (rect.right > m_inside.right - 10)
				rect.Offset(m_inside.right - rect.right - 10, 0);
			if (rect.top > m_inside.bottom - 20)
				rect.Offset(0, m_inside.bottom - rect.top - 20);
			if (rect.top < m_inside.top - 5)
				rect.Offset(0, m_inside.top - rect.top - 5);
			if (rect.bottom > here.bottom - 10)
				rect.Offset(0, here.bottom - rect.bottom - 10);
		} else
			rect.Offset(here.left - rect.left, here.top - rect.top);
		sprite.SetDrawRect(rect);
	}
	rect.bottom = m_inside.bottom;
	sprite.SetGrabRect(rect);
}

void Sprite_Pres::SetUsed(AlpoSprite *sprite)
{
	if (m_filmstrip) {
		if (m_filmstrip->GetStackDone()) {
			m_filmstrip->PushGroup(m_open ? "UsedB" : "UsedA");
			m_filmstrip->PushGroup(m_open ? "RestingB" : "RestingA");
		}
		PlayFoleySound((EFoleySound)1, (EFlavor)-1);
	} else if (sprite)
		SetGrabbing(0, sprite);
}

void Sprite_Pres::MoveAwayFrameTo(int index, XTRect<int, long> &rect, XTPoint<int> &offset)
{
	MoreAwayFrameTo(m_awayFilmstrip->GetCommentIndex(m_open ? "AwayB" : "AwayA") + index, rect, offset);
}

// guessed: copies the last comment and tells whether the film is past a group; the same in Sprite_Bask.cpp

// guessed; that it takes the sprite, not the Host, is proven
inline EOpen GetOpen(const AlpoSprite &sprite) { return sprite.m_open; }

inline bool IsPast(Filmstrip *const &film, char *comment, const char *group)
{
	strcpy(comment, film->GetLastComment());
	if (film->GetCommentIndex(comment) > film->GetCommentIndex(group))
		return true;
	return false;
}

void Sprite_Pres::Draw(XTRect<int, long> *clip, XTRect<int, long> *place, XDrawPort *port, EStackDraw stack)
{
	XTRect<int, long> rect;
	pfvector<AlpoSprite *, const char *> list(0);
	AlpoSprite::Draw(clip, place, port, stack);
	if (GetOpen(*this)) {
		GetHostList(list, 0);
		for (int i = 0; i < list.GetSize(); i++)
			list[i]->DrawStacked(port, (EStackDraw)0);
		char comment[256];
		if (IsPast(m_filmstrip, comment, "TakeOutB")) {
			rect = GetDrawRect();
			short current = m_filmstrip->GetIndex();
			short front = m_filmstrip->GetCommentCount(comment) + current;
			m_filmstrip->MoveFrameRect(rect, front, current);
			m_filmstrip->DrawFilmstripImage(front, port, &rect, &rect, 253, false);
		}
	}
}
