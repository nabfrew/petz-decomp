// Baskets and beds: several things and a pet have room in them.
#include "PetzCommon.h"
#include <stdlib.h>
#include "XStruct.h"
#include "Sprites.h"
#include "Affinity.h"
#include "Area.h"
#include "Filmstrip.h"
#include "Oberon.h"
#include "ShlGlobals.h"
#include "Sprite_Bask.h"
#include "Sprite_TClo.h"

Sprite_Bask::Sprite_Bask()
{
	m_caseable = true;
	m_inside.SetNull();
}

void Sprite_Bask::InitToyHostStuff()
{
	InitHost((EOpen)3, false, 0);
}

void Sprite_Bask::RunUpdate()
{
	AlpoSprite::RunUpdate();
	if (m_grabbing && m_filmstrip->GetStackDone())
		m_filmstrip->PushGroup("GrabbedA");
	UpdateFilmstripAndRect();
}

EDrop Sprite_Bask::GetDropTest(const AlpoSprite &sprite) const
{
	if ((m_inside.Contains(sprite.GetDrawPoint()) || m_inside.Contains(g_ShlGlobals->GetMouse(0))) && GetHostArea(*this)) {
		if (sprite.GetBaskable() && GetMoreRoom())
			return (EDrop)2;
		return (EDrop)1;
	}
	return (EDrop)0;
}

bool Sprite_Bask::MoveAlpoInside(AlpoSprite &sprite, AlpoSprite *user)
{
	SetRects(sprite, true);
	return Host::MoveAlpoInside(sprite, user);
}

void Sprite_Bask::PutStuffInShelf()
{
	pfvector<AlpoSprite *, const char *> list(0);
	if (m_0008 && GetHostList(list, 0))
		for (int i = 0; i < list.GetSize(); i++)
			if (!list[i]->GetCaseable() || !g_Case->MoveAlpoInside(*list[i], this))
				g_Oberon.MoveAlpoToHere(*list[i], -1);
}

void Sprite_Bask::AddAlpoExtraCode(AlpoSprite &sprite)
{
	m_138 += sprite.m_138;
	AlpoSprite::AddAlpoExtraCode(sprite);
}

void Sprite_Bask::RemAlpoExtraCode(AlpoSprite &sprite)
{
	m_138 -= sprite.m_138;
	AlpoSprite::RemAlpoExtraCode(sprite);
}

void Sprite_Bask::RemInHostExtraCode(Host &host, const char *grabbed, const char *resting)
{
	if (m_grabbing && (&host == g_Case || &host == g_TClo)) {
		m_filmstrip->Reset(false);
		m_filmstrip->PushGroup("TakeOutA");
		m_filmstrip->PushGroup("GrabbedA");
		m_3666 = false;
	}
	ToySprite::RemInHostExtraCode(host, grabbed, resting);
}

// guessed: where a sprite was some pictures ago, and by what it has moved since; the same in Sprite_Pres.cpp
inline XTPoint<int> GetOldPoint(const AlpoSprite &sprite, int ago) { return sprite.m_3ba4[ago].GetCenter(); }
inline XTPoint<int> GetWay(const XTPoint<int> &to, const XTPoint<int> &from)
{
	XTPoint<int> way;
	way.Set(to.x - from.x, to.y - from.y);
	return way;
}

void Sprite_Bask::FixRects(bool force)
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
			m_inside.bottom = m_inside.top;
		else {
			m_inside.top += 55;
			m_inside.bottom = m_inside.top + 40;
		}
	}
	for (int i = 0; i < list.GetSize(); i++) {
		if (list[i]->GetIsToyz())
			SetRects(*list[i], force);
		SetDirty(list[i]->GetDrawRect(), false);
		SetDirty(list[i]->m_dirty, false);
	}
	if (GetHostArea(*this)) {
		m_grabRect = GetDrawRect();
		m_grabRect.bottom = m_inside.top;
	} else
		m_grabRect.SetNull();
}

void Sprite_Bask::SetRects(AlpoSprite &sprite, bool moves)
{
	XTRect<int, long> rect = sprite.GetDrawRect();
	if (moves) {
		if (rect.left < m_inside.left + 20)
			rect.Offset(m_inside.left - rect.left + 20, 0);
		if (rect.right > m_inside.right - 20)
			rect.Offset(m_inside.right - rect.right - 20, 0);
		if (rect.top > m_inside.bottom - 20)
			rect.Offset(0, m_inside.bottom - rect.top - 20);
		if (rect.top < m_inside.top)
			rect.Offset(0, m_inside.top - rect.top);
		if (rect.bottom > m_inside.bottom + 10)
			rect.Offset(0, m_inside.bottom - rect.bottom + 10);
		sprite.SetDrawRect(rect);
	}
	rect.bottom = m_inside.bottom;
	sprite.SetGrabRect(rect);
}

// guessed: copies the last comment and tells whether the film is past a group; the same in Sprite_Pres.cpp
inline bool IsPast(Filmstrip *const &film, char *comment, const char *group)
{
	strcpy(comment, film->GetLastComment());
	if (film->GetCommentIndex(comment) > film->GetCommentIndex(group))
		return true;
	return false;
}

void Sprite_Bask::Draw(XTRect<int, long> *clip, XTRect<int, long> *place, XDrawPort *port, EStackDraw stack)
{
	XTRect<int, long> rect;
	pfvector<AlpoSprite *, const char *> list(0);
	AlpoSprite::Draw(clip, place, port, stack);
	GetHostList(list, 0);
	for (int i = 0; i < list.GetSize(); i++)
		list[i]->DrawStacked(port, (EStackDraw)0);
	char comment[256];
	if (IsPast(m_filmstrip, comment, "TakeOutA")) {
		rect = GetDrawRect();
		short current = m_filmstrip->GetIndex();
		short count = m_filmstrip->GetCommentCount(comment);
		short front = count + current;
		m_filmstrip->MoveFrameRect(rect, front, current);
		m_filmstrip->DrawFilmstripImage(front, port, &rect, &rect, 253, false);
	}
}
