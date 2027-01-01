// The cup with something to drink.
#include "PetzCommon.h"
#include <stdlib.h>
#include "XStruct.h"
#include "Sprites.h"
#include "Affinity.h"
#include "Filmstrip.h"
#include "Sprite_HotC.h"

static const char *c_Bowl_GrabComment[] = { "GrabbedA", "GrabbedE" };
static const char *c_Bowl_DropComment[] = { "DroppedA", "DroppedE" };
static const char *c_Bowl_RestComment[] = { "RestingA", "RestingE" };
static const char *c_Bowl_DrinkComment[] = { "DrinkA", "DrinkE" };
static const char *c_Bowl_UsedComment[] = { "AnimateA", "AnimateE" };

Sprite_HotC::Sprite_HotC()
{
	m_baskable = true;
	m_caseable = true;
	m_holeable = true;
	m_presable = true;
	m_grabCurs = (CursorType)5;
	m_isEmpty = 0;
}

void Sprite_HotC::RunUpdate()
{
	AlpoSprite::RunUpdate();
	UpdateFilmstripAndRect();
}

void Sprite_HotC::RunClicksGrabbed(const char *)
{
	ToySprite::RunClicksGrabbed(c_Bowl_GrabComment[m_isEmpty]);
}

void Sprite_HotC::RunClicksDropped(const char *, const char *)
{
	ToySprite::RunClicksDropped(c_Bowl_DropComment[m_isEmpty], c_Bowl_RestComment[m_isEmpty]);
}

void Sprite_HotC::SetUsed(AlpoSprite *)
{
	if (m_filmstrip->GetStackDone()) {
		m_filmstrip->PushGroup(c_Bowl_UsedComment[m_isEmpty]);
		m_filmstrip->PushGroup(c_Bowl_RestComment[m_isEmpty]);
	}
	PlayFoleySound((EFoleySound)1, (EFlavor)-1);
}

void Sprite_HotC::DoDrink(PetSprite &)
{
	if (!m_isEmpty) {
		m_filmstrip->PushGroup("DrinkA");
		m_isEmpty = 1;
	}
}

bool Sprite_HotC::IsMoreToDrink()
{
	return !m_isEmpty;
}

XTPoint<int> Sprite_HotC::GetEatOffset(int angle)
{
	angle = Min(angle, 20);
	angle = Max(angle, -20);
	XTPoint<int> offset;
	offset.x = -(angle / 4);
	offset.y = -5;
	return offset;
}

void Sprite_HotC::AddInHostExtraCode(Host &host)
{
	AlpoSprite *sprite = dynamic_cast<AlpoSprite *>(&host);
	if (sprite && (sprite->GetAdjValue((EAdj)0) == 4 || sprite->GetAdjValue((EAdj)0) == 5))
		m_isEmpty = 0;
	ToySprite::AddInHostExtraCode(host);
}

void Sprite_HotC::RemInHostExtraCode(Host &host, const char *, const char *)
{
	ToySprite::RemInHostExtraCode(host, c_Bowl_GrabComment[m_isEmpty], c_Bowl_RestComment[m_isEmpty]);
}
