// Bowls for food and water. What fills itself up does it step by step.
#include "PetzCommon.h"
#include <stdlib.h>
#include "XStruct.h"
#include "Sprites.h"
#include "Affinity.h"
#include "CursorSprite.h"
#include "Filmstrip.h"
#include "Host.h"
#include "Sprite_Bowl.h"

static const char *c_Bowl_GrabComment[] = {
	"GrabbedA\0", "GrabbedB\0", "GrabbedC\0", "GrabbedD\0", "GrabbedE\0", "GrabbedF\0",
};
static const char *c_Bowl_DropComment[] = {
	"DroppedA\0", "DroppedB\0", "DroppedC\0", "DroppedD\0", "DroppedE\0", "DroppedF\0",
};
static const char *c_Bowl_RestComment[] = {
	"RestingA\0", "RestingB\0", "RestingC\0", "RestingD\0", "RestingE\0", "RestingF\0",
};
static const char *c_Bowl_UsedComment[] = {
	"UsedA\0", "UsedB\0", "UsedC\0", "UsedD\0", "UsedE\0", "UsedF\0",
};

// guessed; that it is a function in place is likely, the host is loaded through a pointer to the sprite
inline bool IsHostOpen(const AlpoSprite &sprite) { return sprite.m_host && sprite.m_host->m_open == 3; }

Sprite_Bowl::Sprite_Bowl()
{
	m_baskable = true;
	m_caseable = true;
	m_holeable = true;
	m_presable = true;
	m_grabCurs = (CursorType)5;
	m_servings = 0;
	m_size = 100;
	m_stage = 0;
	m_refills = false;
	m_rush = 0;
	m_timer = Random() % 112 + 896;
	m_fullyEatenSize = 3;
	m_medicated = false;
}

void Sprite_Bowl::RunAlways()
{
	AlpoSprite::RunAlways();
	if (!GetGrabbing()) {
		m_timer = Max(0, m_timer - 1);
		if (m_servings && m_stage && m_refills && !m_timer) {
			m_stage = Max(0, m_stage - 1);
			m_size = (m_servings - m_stage) * 100 / m_servings;
			m_timer = m_rush ? Random() % 56 + 224 : Random() % 112 + 896;
			m_rush = Max(0, m_rush - 1);
			if (IsHostOpen(*this))
				m_filmstrip->PushGroup(c_Bowl_UsedComment[m_stage]);
			SetDirty(true);
		}
	}
}

void Sprite_Bowl::RunUpdate()
{
	AlpoSprite::RunUpdate();
	if (m_filmstrip->GetStackDone() && GetGrabbing() && (GetGrabbing() == g_CursorSprite || m_3314))
		m_filmstrip->PushGroup(c_Bowl_GrabComment[m_stage]);
	UpdateFilmstripAndRect();
}

void Sprite_Bowl::RunClicksGrabbed(const char *)
{
	ToySprite::RunClicksGrabbed(c_Bowl_GrabComment[m_stage]);
}

void Sprite_Bowl::RunClicksDropped(const char *, const char *)
{
	ToySprite::RunClicksDropped(c_Bowl_DropComment[m_stage], c_Bowl_RestComment[m_stage]);
}

void Sprite_Bowl::SetUsed(AlpoSprite *)
{
	if (m_filmstrip->GetStackDone()) {
		m_filmstrip->PushGroup(c_Bowl_UsedComment[m_stage]);
		m_filmstrip->PushGroup(c_Bowl_RestComment[m_stage]);
	}
	PlayFoleySound((EFoleySound)1, (EFlavor)-1);
}

int Sprite_Bowl::SetRush(int rush)
{
	if (m_refills) {
		if (m_filmstrip->GetStackDone())
			m_filmstrip->PushGroup(c_Bowl_UsedComment[m_stage]);
		m_rush = Min(m_stage, rush);
		m_timer = Min(m_timer, m_rush ? Random() % 56 + 224 : Random() % 112 + 896);
		return m_rush;
	}
	return 0;
}

bool Sprite_Bowl::Eat()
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
		m_filmstrip->PushGroup(c_Bowl_UsedComment[m_stage]);
	return isEmpty;
}

XTPoint<int> Sprite_Bowl::GetEatOffset(int distance)
{
	distance = Min(distance, 50);
	distance = Max(distance, -50);
	return MakePoint(-(distance / 4), -5);
}

void Sprite_Bowl::AddInHostExtraCode(Host &host)
{
	AlpoSprite *sprite = dynamic_cast<AlpoSprite *>(&host);
	if (sprite && (sprite->GetAdjValue((EAdj)0) == 4 || sprite->GetAdjValue((EAdj)0) == 5)) {
		if (!m_refills) {
			m_size = 100;
			m_stage = 0;
		}
		if (GetAdjValue((EAdj)7) == 6)
			SetAdjValue((EAdj)17, 0);
	}
	ToySprite::AddInHostExtraCode(host);
}

void Sprite_Bowl::RemInHostExtraCode(Host &host, const char *, const char *)
{
	ToySprite::RemInHostExtraCode(host, c_Bowl_GrabComment[m_stage], c_Bowl_RestComment[m_stage]);
}

void Sprite_Bowl::Draw(XTRect<int, long> *clip, XTRect<int, long> *place, XDrawPort *port, EStackDraw stack)
{
	switch (stack) {
	case 0:
	case 1:
		AlpoSprite::Draw(clip, place, port, stack);
		break;
	case 2: {
		short index = m_filmstrip->GetIndex();
		short front = m_filmstrip->GetCommentIndex("FrontA");
		if (index >= m_filmstrip->GetCommentIndex("RestingA") && front != -1) {
			XTRect<int, long> rect;
			rect = GetDrawRect();
			m_filmstrip->MoveFrameRect(rect, front, index);
			m_filmstrip->DrawFilmstripImage(front, port, &rect, &rect, 253, false);
		}
		break;
	}
	}
}
