// A box that always holds one treat.
#include "PetzCommon.h"
#include <stdlib.h>
#include "XStruct.h"
#include "Sprites.h"
#include "Affinity.h"
#include "Area.h"
#include "Filmstrip.h"
#include "ShlGlobals.h"
#include "Sprite_TBox.h"

// guessed name; that it is a function in place is shown by the order in which FixRects loads the edges
inline void SetHeight(XTRect<int, long> &r, int h) { r.bottom = r.top + h; }

Sprite_Trea::Sprite_Trea()
{
	m_holeable = true;
	m_sBoxable = true;
	m_tBoxable = true;
	m_saveable = false;
}

Sprite_TBox::Sprite_TBox()
{
	m_baskable = true;
	m_caseable = true;
	m_holeable = true;
	m_presable = true;
	m_grabCurs = (CursorType)5;
	m_inside.SetNull();
}

void Sprite_TBox::InitToyHostStuff()
{
	InitHost((EOpen)1, false, 0);
	GetNewTrea();
}

EDrop Sprite_TBox::GetDropTest(const AlpoSprite &sprite) const
{
	if (m_inside.Contains(sprite.GetDrawPoint()) || m_inside.Contains(g_ShlGlobals->GetMouse(0))) {
		if (sprite.GetTBoxable() && GetMoreRoom())
			return (EDrop)2;
		if (GetHostArea(*this))
			return (EDrop)1;
	}
	return (EDrop)0;
}

bool Sprite_TBox::MoveAlpoInside(AlpoSprite &sprite, AlpoSprite *user)
{
	if (sprite.GetAdjValue((EAdj)2) == 33 && user) {
		sprite.SetShouldIBeDeleted(true);
		return true;
	}
	sprite.SetDrawPoint(m_inside.GetCenter());
	sprite.SetGrabRect(m_inside);
	return Host::MoveAlpoInside(sprite, user);
}

void Sprite_TBox::RemAlpoExtraCode(AlpoSprite &sprite)
{
	if (!GetHostSize(0))
		GetNewTrea();
	AlpoSprite::RemAlpoExtraCode(sprite);
}

void Sprite_TBox::FixRects(bool force)
{
	pfvector<AlpoSprite *, const char *> list(0);
	GetHostList(list, 0);
	if (GetMoved() || force) {
		SetMoved(false);
		m_inside = GetDrawRect();
		if ((m_host ? dynamic_cast<AlpoSprite *>((Host *)m_host) : 0) == g_Case)
			SetHeight(m_inside, 20);
		else
			SetHeight(m_inside, 25);
		for (int i = 0; i < list.GetSize(); i++)
			list[i]->SetDrawPoint(m_inside.GetCenter());
	}
	int n = list.GetSize();
	if (n)
		list[n - 1]->SetGrabRect(m_inside);
}

void Sprite_TBox::GetNewTrea()
{
	Sprite_Trea *treat = NewNewTrea();
	if (treat) {
		treat->InitToy(true, 0);
		MoveAlpoInside(*treat, 0);
	}
}
