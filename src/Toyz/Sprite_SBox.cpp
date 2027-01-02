// Seeds that grow where there is earth, and the packet they come from.
#include "PetzCommon.h"
#include <stdlib.h>
#include "XStruct.h"
#include "Sprites.h"
#include "Affinity.h"
#include "Area.h"
#include "Filmstrip.h"
#include "Oberon.h"
#include "ShlGlobals.h"
#include "Sprite_SBox.h"

static const char *c_Seed_UsedComment[][6] = {
	{ "UsedAA", "UsedAB", "UsedAC", "UsedAD", "UsedAE", "UsedAF" },
	{ "UsedBA", "UsedBB", "UsedBC", "UsedBD", "UsedBE", "UsedBF" },
	{ "UsedCA", "UsedCB", "UsedCC", "UsedCD", "UsedCE", "UsedCF" },
};
static const char *c_Seed_GrowComment[][6] = {
	{ "BloomAA", "UsedAB", "UsedAC", "UsedAD", "UsedAE", "UsedAF" },
	{ "BloomBA", "UsedBB", "UsedBC", "UsedBD", "UsedBE", "UsedBF" },
	{ "BloomCA", "UsedCB", "UsedCC", "UsedCD", "UsedCE", "UsedCF" },
};
static const char *c_Seed_LiveComment[][6] = {
	{ "PlantedAA", "PlantedAB", "PlantedAC", "PlantedAD", "PlantedDE", "PlantedDF" },
	{ "PlantedBA", "PlantedBB", "PlantedBC", "PlantedBD", "PlantedBE", "PlantedBF" },
	{ "PlantedCA", "PlantedCB", "PlantedCC", "PlantedCD", "PlantedCE", "PlantedCF" },
};

// guessed name
inline void SetHeight(XTRect<int, long> &r, int h) { r.bottom = r.top + h; }

Sprite_Seed::Sprite_Seed()
{
	m_holeable = true;
	m_sBoxable = true;
	m_tBoxable = true;
	m_saveable = false;
	m_grabCurs = (CursorType)4;
	m_kind = Random() % 3;
	m_isNew = true;
	m_live = false;
	m_servings = 5;
	m_stage = 5;
	m_size = 1;
	m_rush = 0;
	m_timer = Random() % 896 + 112;
	m_fullyEatenSize = 10;
}

void Sprite_Seed::InitToyExtraCode(bool isNew, Host *)
{
	if (!isNew) {
		SetLive();
		m_stage = 1;
		m_rush = 0;
		m_size = (m_servings - m_stage) * 100 / m_servings;
		m_timer = Random() % 112 + 896;
		m_filmstrip->PushGroup(c_Seed_GrowComment[m_kind][m_stage]);
	}
}

// Guessed name. The timer and rush count down to zero, while the stage indexes a picture.
static inline int CountDown(int n) { return Max(0, n - 1); }

void Sprite_Seed::RunAlways()
{
	AlpoSprite::RunAlways();
	if (m_isNew && GetHostArea(*this) && !GetGrabbing()) {
		m_timer = CountDown(m_timer);
		if (!m_timer && g_Oberon.m_0004->GetAdjRegion((EAreaAdj)2).Contains(GetDrawPoint())) {
			SetLive();
			m_stage = m_servings;
			m_size = (m_servings - m_stage) * 100 / m_servings;
			m_rush = 0;
			m_timer = Random() % 112 + 896;
			m_filmstrip->PushGroup(c_Seed_GrowComment[m_kind][m_stage]);
		}
	}
	if (m_live) {
		m_timer = CountDown(m_timer);
		if (m_stage && !m_timer) {
			m_stage = Max(0, m_stage - 1);
			m_size = (m_servings - m_stage) * 100 / m_servings;
			m_timer = m_rush ? Random() % 56 + 224 : Random() % 112 + 896;
			m_rush = CountDown(m_rush);
			m_filmstrip->PushGroup(c_Seed_GrowComment[m_kind][m_stage]);
		}
		SetGrabable(m_stage == 0);
	}
	if (!GetGrabbing())
		m_3b70 = m_live ? -10000 : 0;
}

void Sprite_Seed::RunClicksGrabbed(const char *)
{
	if (m_isNew)
		ToySprite::RunClicksGrabbed("GrabbedA");
	else {
		SetDead();
		ToySprite::RunClicksGrabbed("GrabbedB");
	}
}

void Sprite_Seed::RunClicksDropped(const char *, const char *)
{
	if (m_isNew) {
		m_timer = Random() % 112 + 896;
		ToySprite::RunClicksDropped("DroppedA", "RestingA");
	} else
		ToySprite::RunClicksDropped("DroppedB", "RestingB");
}

void Sprite_Seed::SetUsed(AlpoSprite *)
{
	if (m_live && m_filmstrip->GetStackDone()) {
		m_filmstrip->PushGroup(c_Seed_UsedComment[m_kind][m_stage]);
		m_filmstrip->PushGroup(c_Seed_LiveComment[m_kind][m_stage]);
	} else
		PlayFoleySound((EFoleySound)1, (EFlavor)-1);
}

int Sprite_Seed::SetRush(int rush)
{
	if (m_live && m_filmstrip->GetStackDone())
		m_filmstrip->PushGroup(c_Seed_UsedComment[m_kind][m_stage]);
	m_rush = Min(m_stage, rush);
	m_timer = Min(m_timer, m_rush ? Random() % 56 + 224 : Random() % 112 + 896);
	return m_rush;
}

void Sprite_Seed::SetLive()
{
	m_sBoxable = false;
	m_tBoxable = false;
	m_baskable = true;
	m_caseable = true;
	m_holeable = true;
	m_presable = true;
	m_saveable = true;
	m_clipable = false;
	m_grabable = false;
	m_grabCurs = (CursorType)5;
	m_isNew = false;
	m_live = true;
}

void Sprite_Seed::SetDead()
{
	m_clipable = true;
	m_saveable = false;
	m_live = false;
}

bool Sprite_Seed::Eat()
{
	bool isEmpty;
	if (m_servings) {
		m_size = Max(m_size - m_fullyEatenSize, 0);
		if (m_size)
			m_stage = m_servings - m_size / (100 / m_servings) - 1;
		else
			m_stage = m_servings;
		isEmpty = m_size == 0;
	} else
		isEmpty = false;
	m_timer = m_rush ? Random() % 56 + 224 : Random() % 112 + 896;
	if (m_filmstrip->GetStackDone())
		m_filmstrip->PushGroup(c_Seed_UsedComment[m_kind][m_stage]);
	return isEmpty;
}

XTPoint<int> Sprite_Seed::GetEatOffset(int distance)
{
	distance = Min(distance, 50);
	distance = Max(distance, -50);
	return MakePoint(-(distance / 4), -5);
}

bool Sprite_Seed::GetRooted()
{
	return m_live;
}

void Sprite_Seed::RemInHostExtraCode(Host &host, const char *, const char *)
{
	ToySprite::RemInHostExtraCode(host, m_isNew ? "GrabbedA" : "GrabbedB",
		m_isNew ? "RestingA" : m_live ? c_Seed_LiveComment[m_kind][m_stage] : "RestingB");
}

Sprite_SBox::Sprite_SBox()
{
	m_baskable = true;
	m_caseable = true;
	m_holeable = true;
	m_presable = true;
	m_grabCurs = (CursorType)5;
	m_inside.SetNull();
}

void Sprite_SBox::InitToyHostStuff()
{
	InitHost((EOpen)1, false, 0);
	GetNewSeed();
}

EDrop Sprite_SBox::GetDropTest(const AlpoSprite &sprite) const
{
	if (m_inside.Contains(sprite.GetDrawPoint()) || m_inside.Contains(g_ShlGlobals->GetMouse(0))) {
		if (sprite.GetSBoxable() && GetMoreRoom())
			return (EDrop)2;
		if (GetHostArea(*this))
			return (EDrop)1;
	}
	return (EDrop)0;
}

bool Sprite_SBox::MoveAlpoInside(AlpoSprite &sprite, AlpoSprite *user)
{
	if (sprite.GetAdjValue((EAdj)2) == 31 && user) {
		sprite.SetShouldIBeDeleted(true);
		return true;
	}
	sprite.SetDrawPoint(m_inside.GetCenter());
	sprite.SetGrabRect(m_inside);
	return Host::MoveAlpoInside(sprite, user);
}

void Sprite_SBox::RemAlpoExtraCode(AlpoSprite &sprite)
{
	if (!GetHostSize(0))
		GetNewSeed();
	AlpoSprite::RemAlpoExtraCode(sprite);
}

void Sprite_SBox::FixRects(bool force)
{
	pfvector<AlpoSprite *, const char *> list(0);
	GetHostList(list, 0);
	if (GetMoved() || force) {
		SetMoved(false);
		m_inside = GetDrawRect();
		if ((m_host ? dynamic_cast<AlpoSprite *>((Host *)m_host) : 0) == g_Case)
			SetHeight(m_inside, 15);
		else
			SetHeight(m_inside, 20);
		for (int i = 0; i < list.GetSize(); i++)
			list[i]->SetDrawPoint(m_inside.GetCenter());
	}
	int n = list.GetSize();
	if (n)
		list[n - 1]->SetGrabRect(m_inside);
}

void Sprite_SBox::GetNewSeed()
{
	Sprite_Seed *seed = NewNewSeed();
	if (seed) {
		seed->InitToy(true, 0);
		MoveAlpoInside(*seed, 0);
	}
}
