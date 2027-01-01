// A stool that pets can jump on.
#include "PetzCommon.h"
#include <stdlib.h>
#include "XStruct.h"
#include "Area.h"
#include "Filmstrip.h"
#include "Oberon.h"
#include "ShlGlobals.h"
#include "Sprite_Stol.h"

Sprite_Stol::Sprite_Stol()
{
	m_caseable = true;
	m_baskable = false;
	m_holeable = false;
	m_presable = false;
	m_saveable = true;
	m_grabCurs = (CursorType)5;
	m_top = 0;
	m_petLedge = 0;
	m_isStanding = false;
}

void Sprite_Stol::AddInHostExtraCode(Host &host)
{
	ToySprite::AddInHostExtraCode(host);
	Area *area = dynamic_cast<Area *>(&host);
	if (area) {
		XTRect<int, long> place = g_ShlGlobals->m_screen;
		place.left = place.right - 1;
		place.top = place.bottom - 1;
		m_top = new Ledge(place, false, false);
		area->AddLedge(m_top);
		m_petLedge = new Ledge(place, false, true);
		area->AddLedge(m_petLedge);
	}
}

void Sprite_Stol::RemInHostExtraCode(Host &host, const char *grabbed, const char *resting)
{
	ToySprite::RemInHostExtraCode(host, grabbed, resting);
	Area *area = dynamic_cast<Area *>(&host);
	if (m_top && area) {
		area->RemoveLedge(m_top);
		delete m_top;
		m_top = 0;
		area->RemoveLedge(m_petLedge);
		delete m_petLedge;
		m_petLedge = 0;
	}
}

void Sprite_Stol::DumpRestingObjects()
{
	pfvector<AlpoSprite *, const char *> list(0);
	GetAlpoList(list, 8);
	for (int i = 0; i < list.GetSize(); i++)
		if (list[i]->m_otherLedge == m_top || list[i]->m_otherLedge == m_petLedge)
			list[i]->DoDefaultPhysics(true);
}

bool Sprite_Stol::CanBeGrabbed()
{
	return !m_petLedge || !m_petLedge->m_2c;
}

void Sprite_Stol::UpdateZOrder()
{
	pfvector<AlpoSprite *, const char *> list(0);
	GetAlpoList(list, 8);
	for (int i = 0; i < list.GetSize(); i++) {
		AlpoSprite *sprite = list[i];
		AlpoSprite *other = sprite->m_3b80;
		if (sprite->m_otherLedge == m_top || sprite->m_otherLedge == m_petLedge) {
			if (!other || other != this) {
				sprite->SetDepth(this, 3);
				sprite->m_3b7c = true;
			}
		} else if (other == this) {
			sprite->SetDepth(0, -1);
			sprite->m_3b7c = true;
		}
	}
}

void Sprite_Stol::RunUpdate()
{
	char comment[256];
	ToySprite::RunUpdate();
	strcpy(comment, m_filmstrip->GetLastComment());
	XTRect<int, long> place;
	if (strcmp(comment, "RestingA") == 0) {
		m_caseable = m_grabable = CanBeGrabbed();
		UpdateZOrder();
		place = ComputeLedgeRect(GetDrawRect());
		m_top->SetBounds(place);
		place.left += 15;
		place.right -= 15;
		m_petLedge->SetBounds(place);
		m_isStanding = true;
	} else {
		place = g_ShlGlobals->m_screen;
		place.left = place.right - 1;
		place.top = place.bottom - 1;
		m_top->SetBounds(place);
		m_petLedge->SetBounds(place);
		if (m_isStanding) {
			DumpRestingObjects();
			m_isStanding = false;
		}
	}
}
