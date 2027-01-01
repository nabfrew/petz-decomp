// The lair of a pet: a picture from a library, or only a place.
#include "PetzCommon.h"
#include <stdlib.h>
#include "XStruct.h"
#include "Filmstrip.h"
#include "Oberon.h"
#include "Sprite_Lair.h"

Sprite_Lair::Sprite_Lair()
{
	m_clipable = false;
	m_grabable = false;
	m_photable = false;
	m_physical = false;
	m_saveable = false;
}

void Sprite_Lair::InitLair(short id, const XLibraryList *libraries, const char *name, const XTRect<int, long> &place)
{
	InitAlpoSprite(LoadInfo(id, "Lair"), (EType)3);
	m_3b70 = -50000;
	m_3b7c = true;
	if (m_136 != true) {
		m_isDirty = true;
		m_isMoved = true;
		m_136 = true;
	}
	SetAdjValue((EAdj)6, 1);
	SetAdjValue((EAdj)7, -1);
	SetAdjValue((EAdj)8, 0);
	SetAdjValue((EAdj)9, 0);
	SetAdjValue((EAdj)25, 60);
	if (libraries && name) {
		m_libraries = libraries->Clone();
		m_filmstrip = new Filmstrip(m_libraries);
		m_filmstrip->LoadFilmstrip(name);
		m_filmstrip->JumpCut("LairA");
		SetDrawRect(m_filmstrip->GetBounds("LairA"));
	} else
		SetDrawRect(place);
	g_Oberon.AddAlpo(*this);
	InitHost((EOpen)3, false, 0);
}

void Sprite_Lair::RunUpdate()
{
	AlpoSprite::RunUpdate();
	FixRects(false);
}

bool Sprite_Lair::MoveAlpoInside(AlpoSprite &sprite, AlpoSprite *user)
{
	sprite.SetDrawPoint(GetDrawPoint());
	return Host::MoveAlpoInside(sprite, user);
}

void Sprite_Lair::FixRects(bool force)
{
	pfvector<AlpoSprite *, const char *> list(0);
	GetHostList(list, 0);
	if (GetMoved() || force) {
		SetMoved(false);
		for (int i = 0; i < list.GetSize(); i++)
			list[i]->SetDrawPoint(GetDrawPoint());
	}
	for (int i = 0; i < list.GetSize(); i++) {
		SetDirty(list[i]->GetDrawRect(), false);
		SetDirty(list[i]->m_dirty, false);
	}
}

void Sprite_Lair::FixFrame(bool isOpen)
{
	if (m_filmstrip) {
		m_filmstrip->JumpCut(isOpen ? "LairB" : "LairA");
		SetDrawRect(m_filmstrip->GetBounds(isOpen ? "LairB" : "LairA"));
		SetDirty(true);
	}
}
