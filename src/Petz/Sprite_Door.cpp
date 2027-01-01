// The pets' door (`Sprite_Door`): it opens for a pet or by a click, and has a lock.
#include "PetzCommon.h"
#include <stdio.h>
#include <stdlib.h>
#include "XStruct.h"
#include "Sprites.h"
#include "Affinity.h"
#include "Area.h"
#include "DxSound.h"
#include "Filmstrip.h"
#include "LoadInfo.h"
#include "Oberon.h"
#include "ShlGlobals.h"
#include "Sprite_Door.h"
#include "XCursor.h"

// guessed, as in AlpoSprite.cpp
inline XTPoint<int> TopLeft(const XTRect<int, long> &r)
{
	XTPoint<int> p;
	p.y = r.top;
	p.x = r.left;
	return p;
}
inline void SetClip(AlpoSprite &s, const XTRect<int, long> &r) { s.m_nextBallState.m_clipRect = r; }
inline EOpen GetOpen(const Host *host) { return host->m_open; }
inline bool IsHostOpen(const AlpoSprite *sprite) { return sprite->m_host && GetOpen(sprite->m_host) == 3; }
inline void SetUserStop(AlpoSprite *sprite) { AlpoSprite::s_UserStop = sprite; }

Sprite_Door::Sprite_Door()
{
	m_clipable = false;
	m_grabable = false;
	m_photable = false;
	m_physical = false;
	m_saveable = false;
	m_open = (EDoorOpen)0;
	m_staysOpen = false;
	m_isLocked = false;
	m_3c70.SetNull();
	m_3c80.SetNull();
	m_3c90 = 0;
	m_3c94 = 0;
	m_3c98 = 0;
}

void Sprite_Door::InitDoor(short id, const char *name)
{
	char path[256] = "";
	InitAlpoSprite(LoadInfo(id, "Door"), (EType)2);
	sprintf(path, "\\Art\\Sprites\\%s\\%sDoor.flm", name, name);
	m_filmstrip = new Filmstrip(m_libraries);
	m_filmstrip->LoadFilmstrip(path);
	m_filmstrip->JumpCut("DoorA");
	SetDrawRect(m_filmstrip->GetBounds("DoorA"));
	m_3c94 = m_3c90 = m_filmstrip->GetCommentIndex("LockA");
	m_3c98 = m_3c90 + m_filmstrip->GetCommentCount("LockA") - 1;
	XSoundInit("\\Art\\Sprites\\Door\\Sounds_Door.txt");
	g_Oberon.AddAlpo(*this);
	InitHost((EOpen)3, false, 0);
	FixRects(false);
}

void Sprite_Door::RunClicks()
{
	AlpoSprite::RunClicks();
	if (!GetGrabbing() && !s_UserGrab && !s_UserStop && GetDrawRect().Contains(g_ShlGlobals->m_mouse[0])) {
		if (GetHostArea(*this))
			SetUserStop(this);
		if (g_ShlGlobals->m_2da[0] && !g_ShlGlobals->m_2da[1]) {
			g_ShlGlobals->m_49c = 10;
			if (m_filmstrip->GetStackDone()) {
				if (m_3c80.Contains(g_ShlGlobals->m_mouse[0])) {
					g_ShlGlobals->m_wantDoorLocked = !m_isLocked;
					m_isLocked = !m_isLocked;
				} else {
					XCursor::theirCursor->PushTransitionToNeutral((CursorType)7);
					SetOpen((EDoorOpen)2, false);
				}
			}
		}
	}
}

void Sprite_Door::RunUpdate()
{
	AlpoSprite::RunUpdate();
	if (m_isLocked != g_ShlGlobals->m_wantDoorLocked)
		m_isLocked = g_ShlGlobals->m_wantDoorLocked;
	if (m_filmstrip->GetStackDone()) {
		if (m_open) {
			if (!m_staysOpen && (!g_ShlGlobals->m_2da[0] || !GetDrawRect().Contains(g_ShlGlobals->m_mouse[0]))) {
				m_filmstrip->PushGroup(m_open == 1 ? "ShutForwA" : "ShutBackA");
				m_filmstrip->PushGroup("DoorA");
				PlaySoundIndex(Random() % 8 + 8, false, 100, 0, 0);
				XCursor::theirCursor->PushTransitionToNeutral((CursorType)0);
				m_open = (EDoorOpen)0;
				m_3c90 = m_3c94;
			}
		} else {
			int old = m_3c90;
			m_3c90 = m_isLocked ? min(m_3c90 + 1, m_3c98) : max(m_3c90 - 1, m_3c94);
			if (old != m_3c90) {
				if (m_isLocked) {
					if (old == m_3c94 + 1)
						PlaySoundIndex(Random() % 3 + 20, false, 100, 0, 0);
				} else if (old == m_3c98 - 1)
					PlaySoundIndex(Random() % 3 + 23, false, 100, 0, 0);
				SetDirty(m_3c80, true);
				if (GetHostSprite() && !IsHostOpen(this))
					GetHostSprite()->SetDirty(m_3c80, true);
			}
		}
	}
	UpdateFilmstripAndRect();
}

bool Sprite_Door::MoveAlpoInside(AlpoSprite &sprite, AlpoSprite *other)
{
	return Host::MoveAlpoInside(sprite, other);
}

void Sprite_Door::FixRects(bool force)
{
	pfvector<AlpoSprite *, const char *> list;
	if (GetMoved() || force) {
		SetMoved(false);
		XTPoint<int> offset = TopLeft(GetDrawRect()) - TopLeft(m_filmstrip->GetBounds(m_filmstrip->GetIndex()));
		XTPoint<int> center = m_3c70.GetCenter();
		m_3c70 = m_filmstrip->GetBounds("DoorA");
		m_3c70.Move(offset);
		m_3c80 = m_filmstrip->GetBounds("LockA");
		m_3c80.Move(offset);
		if (m_3ba4.GetSize()) {
			GetHostList(list, 0);
			for (int i = 0; i < list.GetSize(); i++) {
				offset = list[i]->GetDrawPoint();
				list[i]->SetDrawPoint(offset += m_3c70.GetCenter() - center);
				if (list[i]->GetIsPetz())
					SetClip(*list[i], m_3c70);
			}
		}
	}
}

void Sprite_Door::SetDone()
{
	m_open = (EDoorOpen)0;
	m_staysOpen = false;
	m_filmstrip->Reset(false);
	m_filmstrip->JumpCut("DoorA");
	SetDrawRect(m_filmstrip->GetBounds("DoorA"));
	UpdateFilmstripAndRect();
}

EDoorOpen Sprite_Door::SetOpen(EDoorOpen open, bool stays)
{
	if (!open)
		m_staysOpen = false;
	else {
		m_open = open;
		m_staysOpen = stays;
		m_filmstrip->Reset(true);
		m_filmstrip->PushGroup(m_open == 1 ? "OpenForwA" : "OpenBackA");
		m_filmstrip->PushGroup(m_open == 1 ? "OpenA" : "BackA");
		PlaySoundIndex(Random() % 8 + 8, false, 100, 0, 0);
		if (GetHostSprite())
			GetHostSprite()->SetDirty(GetDrawRect(), true);
	}
	return m_open;
}

void Sprite_Door::Draw(XTRect<int, long> *place, XTRect<int, long> *clip, XDrawPort *port, EStackDraw stack)
{
	pfvector<AlpoSprite *, const char *> list;
	GetHostList(list, 0);
	for (int i = 0; i < list.GetSize(); i++)
		list[i]->DrawStacked(port, (EStackDraw)0);
	AlpoSprite::Draw(place, clip, port, stack);
	if (!m_open && m_filmstrip->GetStackDone())
		m_filmstrip->DrawFilmstripImage(m_3c90, port, &m_3c80, &m_3c80, 0xfd, false);
}
