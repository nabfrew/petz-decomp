// A hole that a pet digs; small things can be put into it.
#include "PetzCommon.h"
#include <stdlib.h>
#include "XStruct.h"
#include "Sprites.h"
#include "Affinity.h"
#include "Area.h"
#include "DlgGlobals.h"
#include "Filmstrip.h"
#include "ShlGlobals.h"
#include "Sprite_Hole.h"

Sprite_Hole::Sprite_Hole()
{
	m_grabable = false;
	m_physical = false;
	m_inside.SetNull();
}

void Sprite_Hole::InitHole(short id, const XTPoint<int> &place, const char *kind)
{
	char path[0x100] = "";
	InitAlpoSprite(LoadInfo(id, "Hole"), (EType)4);
	m_3b70 = -40000;
	m_3b7c = true;
	sprintf(path, "\\Art\\Sprites\\Hole\\Hole_%s.flm", kind);
	m_filmstrip = new Filmstrip(m_libraries);
	m_filmstrip->LoadFilmstrip(path);
	m_frames = m_filmstrip->GetCommentCount("HoleA") - 6;
	m_filmstrip->SetIndex(0);
	m_filmstrip->PushFrame(GetAdjValue((EAdj)8) * m_frames / 100);
	SetDrawRect(m_filmstrip->GetBounds("HoleA"));
	SetDrawPoint(place);
	SetAdjValue((EAdj)2, 16);
	SetAdjValue((EAdj)6, 1);
	SetAdjValue((EAdj)7, -1);
	SetAdjValue((EAdj)9, 0);
	SetAdjValue((EAdj)25, 60);
	PutStuffInShelf();
	g_Oberon.AddAlpo(*this);
	InitHost((EOpen)1, false, 0);
}

void Sprite_Hole::RunAlways()
{
	AlpoSprite::RunAlways();
	SetOpen((EOpen)(GetAdjValue((EAdj)8) >= 80));
}

EDrop Sprite_Hole::GetDropTest(const AlpoSprite &sprite) const
{
	if (m_inside.Contains(sprite.GetDrawPoint()) || m_inside.Contains(g_ShlGlobals->GetMouse(0))) {
		if (sprite.GetHoleable() && GetMoreRoom())
			return (EDrop)2;
		if (GetHostArea(*this))
			return (EDrop)1;
	}
	return (EDrop)0;
}

bool Sprite_Hole::MoveAlpoInside(AlpoSprite &sprite, AlpoSprite *user)
{
	sprite.SetDrawPoint(m_inside.GetCenter());
	sprite.SetGrabRect(m_inside);
	return Host::MoveAlpoInside(sprite, user);
}

void Sprite_Hole::FixRects(bool force)
{
	pfvector<AlpoSprite *, const char *> list(0);
	m_inside = GetDrawRect();
	GetHostList(list, 0);
	if (GetMoved() || force) {
		SetMoved(false);
		for (int i = 0; i < list.GetSize(); i++)
			list[i]->SetDrawPoint(m_inside.GetCenter());
	}
	for (int i = 0; i < list.GetSize(); i++) {
		SetDirty(list[i]->GetDrawRect(), false);
		SetDirty(list[i]->m_dirty, false);
	}
}

void Sprite_Hole::PutStuffInShelf()
{
	pfvector<AlpoSprite *, const char *> list(0);
	if (m_0008 && GetHostList(list, 0))
		for (int i = 0; i < list.GetSize(); i++)
			if (!list[i]->GetCaseable() || !g_Case->MoveAlpoInside(*list[i], this))
				g_Oberon.MoveAlpoToHere(*list[i], -1);
}

bool Sprite_Hole::Dig(bool deeper)
{
	int depth = GetAdjValue((EAdj)8);
	depth = deeper ? Min(depth + 3, 100) : Max(depth - 6, 0);
	SetAdjValue((EAdj)8, depth);
	m_filmstrip->PushFrame(depth * m_frames / 100);
	return deeper ? depth >= 100 : depth <= 0;
}

void Sprite_Hole::Draw(XTRect<int, long> *clip, XTRect<int, long> *place, XDrawPort *port, EStackDraw stack)
{
	if (GetAdjValue((EAdj)8) >= 3)
		AlpoSprite::Draw(clip, place, port, stack);
}
