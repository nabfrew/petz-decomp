// Props: things of the scenery that move now and then (`Sprite_Prop`).
#include "PetzCommon.h"
#include "XStruct.h"
#include "PfVector.h"
#include "XLibraryList.h"
#include "XStateMachine.h"
#include "XDLink.h"
#include "PetSprite.h"
#include "MouseSprite.h"
#include "CursorSprite.h"
#include "ToySprite.h"
#include "Sprite_Util.h"
#include "Sprite_Case.h"
#include "Filmstrip.h"
#include "LoadInfo.h"
#include "Oberon.h"
#include "Area.h"
#include "Sprite_Prop.h"

// A check that a release build empties; without it (or something like it) the compiler drops the loops round it in
// AddDependency, which stand in the exe. Guessed: the name, the form and what is checked. Probably the loops looked
// for the prop in the three lists.
#define PROP_ASSERT(condition) if (!(condition)) do { } while (0)

Sprite_Prop::Sprite_Prop()
{
	m_clipable = false;
	m_grabable = false;
	m_photable = false;
	m_physical = false;
	m_saveable = false;
	m_groups = 1;
	m_isWaiting = false;
	m_minWait = 0;
	m_waitRange = 0;
	m_group = 0;
	m_wait = 0;
	m_isLeaving = true;
	m_blockers.SetNull();
	m_sentAway.SetNull();
	m_starters.SetNull();
}

void Sprite_Prop::InitProp(short id, const XLibraryList *libraries, const char *filmstrip, int groups, bool isWaiting,
	int minWait, int waitRange)
{
	InitAlpoSprite(LoadInfo(id, "Prop"), (EType)4);
	m_13d = false;
	m_3b70 = -50000;
	m_3b7c = true;
	m_libraries = libraries ? libraries->Clone() : 0;
	m_filmstrip = new Filmstrip(GetLibraryList());
	m_filmstrip->LoadFilmstrip(filmstrip);
	m_groups = groups;
	m_isWaiting = isWaiting;
	m_minWait = minWait;
	m_waitRange = waitRange;
	g_Oberon.AddAlpo(*this);
}

void Sprite_Prop::RunUpdate()
{
	char group[] = "PropX";
	AlpoSprite::RunUpdate();
	if (m_filmstrip->GetStack()->GetSize() <= m_filmstrip->GetStack()->GetPosition() && !m_isLeaving) {
		if (m_isWaiting) {
			if (m_wait)
				m_wait = max(m_wait - 1, 0);
			else {
				m_isLeaving = true;
				group[4] = 'B' + m_group;
				m_filmstrip->PushGroup(group);
			}
		} else
			m_isLeaving = true;
	}
	if (m_filmstrip->GetStack()->GetSize() <= m_filmstrip->GetStack()->GetPosition() && m_isLeaving)
		Reset();
	UpdateFilmstripAndRect();
}

void Sprite_Prop::Start(int groups)
{
	char group[] = "PropX";
	if (GetHostArea(*this) == g_Oberon.m_0004)
		return;
	for (int i = 0; i < m_blockers.m_size; i++)
		if (!m_blockers[i])
			m_blockers.Remove(i--);
	for (i = 0; i < m_sentAway.m_size; i++)
		if (!m_sentAway[i])
			m_sentAway.Remove(i--);
	for (i = 0; i < m_starters.m_size; i++)
		if (!m_starters[i])
			m_starters.Remove(i--);
	for (int j = 0; j < m_blockers.m_size; j++)
		if (GetHostArea(*m_blockers[j]) == g_Oberon.m_0004)
			return;
	for (j = 0; j < m_sentAway.m_size; j++)
		if (GetHostArea(*m_sentAway[j]) == g_Oberon.m_0004)
			m_sentAway[j]->Reset();
	for (j = 0; j < m_starters.m_size; j++)
		if (GetHostArea(*m_starters[j]) != g_Oberon.m_0004)
			m_starters[j]->Start(1);
	m_3b7c = true;
	if (m_isWaiting) {
		m_group = Random() % (m_groups / 2) * 2;
		m_wait = m_minWait + Random() % m_waitRange;
		group[4] = 'A' + m_group;
		m_filmstrip->JumpCut(group);
		m_filmstrip->PushGroup(group);
		SetDrawRect(m_filmstrip->GetBounds(group));
	} else {
		group[4] = 'A' + Random() % m_groups;
		m_filmstrip->JumpCut(group);
		m_filmstrip->PushGroup(group);
		SetDrawRect(m_filmstrip->GetBounds(group));
		for (int k = 1; k < groups; k++) {
			group[4] = 'A' + Random() % m_groups;
			m_filmstrip->PushGroup(group);
		}
	}
	m_isLeaving = false;
	g_Oberon.MoveAlpoToHere(*this, -1);
}

void Sprite_Prop::Reset()
{
	g_Oberon.MoveAlpoToHost(*this, *g_Oberon.GetArea("Crib"), -1);
}

Sprite_Prop &Sprite_Prop::AddDependency(Sprite_Prop &prop, EPropNeed need)
{
	int i;
	for (i = 0; i < m_blockers.m_size; i++)
		PROP_ASSERT(i >= 0 && i < m_blockers.m_size);
	for (i = 0; i < m_sentAway.m_size; i++)
		PROP_ASSERT(i >= 0 && i < m_sentAway.m_size);
	for (i = 0; i < m_starters.m_size; i++)
		PROP_ASSERT(i >= 0 && i < m_starters.m_size);
	switch (need) {
	case eBlockedBy:
		m_blockers.Append(&prop);
		break;
	case eSendsAway:
		m_sentAway.Append(&prop);
		break;
	case eStartsToo:
		m_starters.Append(&prop);
		break;
	}
	return prop;
}

Sprite_Prop &Sprite_Prop::RemDependency(Sprite_Prop &prop)
{
	int i;
	for (i = 0; i < m_blockers.m_size; i++)
		if (m_blockers[i] == &prop) {
			m_blockers.Remove(i);
			return prop;
		}
	for (i = 0; i < m_sentAway.m_size; i++)
		if (m_sentAway[i] == &prop) {
			m_sentAway.Remove(i);
			return prop;
		}
	for (i = 0; i < m_starters.m_size; i++)
		if (m_starters[i] == &prop) {
			m_starters.Remove(i);
			return prop;
		}
	return prop;
}
