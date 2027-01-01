// A cabinet for toys (`Sprite_Cabn`).
#include "PetzCommon.h"
#include <math.h>
#include <stdlib.h>
#include "XStruct.h"
#include "Sprites.h"
#include "Affinity.h"
#include "Area.h"
#include "CDataFile.h"
#include "DlgGlobals.h"
#include "DxSound.h"
#include "Filmstrip.h"
#include "LoadInfo.h"
#include "Oberon.h"
#include "ShlGlobals.h"
#include "Sprite_Cabn.h"
#include "Sprite_Util.h"
#include "ToyzMatch.h"
inline Host &GetHost(AlpoSprite &s) { return s; }

static const char c_Cabn_OpenKey[] = "%s %d's Openness";

void PushEventToAllPetz(EventName event, AlpoSprite *, AlpoSprite *, AlpoSprite *);

Sprite_Cabn::Sprite_Cabn()
{
	m_clipable = false;
	m_grabable = false;
	m_photable = false;
	m_physical = false;
	m_saveable = false;
	m_place.SetNull();
	m_columns = 0;
	m_rows = 0;
	m_count = 0;
	m_columnWidth = 0;
	m_rowHeight = 0;
}

Sprite_Cabn::~Sprite_Cabn()
{
	char key[256];
	EOpen open = GetOpen();
	sprintf(key, c_Cabn_OpenKey, m_loadInfo.m_file, m_loadInfo.m_id);
	g_DataFile.SetInstData(key, &open, sizeof(open), REG_BINARY);
}

void Sprite_Cabn::InitCabn(short id, const char *name, int kind, const XLibraryList *libraries, const char *filmstrip,
	int columns, int rows, const char *sounds)
{
	InitAlpoSprite(LoadInfo(id, name), (EType)5);
	m_3b70 = -50000;
	m_3b7c = true;
	if (m_136 != true) {
		m_isDirty = true;
		m_isMoved = true;
		m_136 = true;
	}
	m_kind = kind;
	m_libraries = libraries ? libraries->Clone() : 0;
	m_filmstrip = new Filmstrip(m_libraries);
	m_filmstrip->LoadFilmstrip(filmstrip);
	m_filmstrip->JumpCut("DoorA");
	SetDrawRect(m_filmstrip->GetBounds("DoorA"));
	XTRect<int, long> place = m_filmstrip->GetBounds("ToyzA");
	m_columns = columns;
	m_rows = rows;
	m_count = columns * rows;
	m_columnWidth = Width(place) / m_columns;
	m_rowHeight = Height(place) / m_rows;
	m_spots.SetSize(m_count).SetFull();
	m_offsets.SetSize(m_count).SetFull();
	for (int i = 0; i < m_count; i++) {
		m_offsets[i].x = Random() % 6 - 3;
		m_offsets[i].y = -5;
	}
	m_doDropSound = false;
	XSoundInit(sounds);
	g_Oberon.AddAlpo(*this);
	FixRects(true);
	EOpen open = (EOpen)0;
	char key[256];
	sprintf(key, c_Cabn_OpenKey, m_loadInfo.m_file, m_loadInfo.m_id);
	g_DataFile.GetInstData(key, &open, sizeof(open), REG_BINARY, false);
	InitHost(open, true, m_count);
	m_010a = true;
	LoadToyz();
}

void Sprite_Cabn::RunClicks()
{
	AlpoSprite::RunClicks();
	if (!GetGrabbing() && !s_UserGrab && !s_UserStop && g_ShlGlobals->m_2da[0] && !g_ShlGlobals->m_2da[1]) {
		if (m_open == 2) {
			if (m_shutDoor.Contains(g_ShlGlobals->GetMouse(0))) {
				SetDirty(true);
				SetOpen((EOpen)0);
				PlayFoleySound((EFoleySound)1, (EFlavor)-1);
				g_ShlGlobals->m_49c = 10;
				PushEventToAllPetz((EventName)18, this, g_EmptySprite, 0);
			}
		} else if (m_openDoor.Contains(g_ShlGlobals->GetMouse(0))) {
			SetDirty(true);
			SetOpen((EOpen)2);
			PlayFoleySound((EFoleySound)0, (EFlavor)-1);
			g_ShlGlobals->m_49c = 10;
			PushEventToAllPetz((EventName)17, this, g_EmptySprite, 0);
		}
	}
}

void Sprite_Cabn::RunUpdate()
{
	AlpoSprite::RunUpdate();
	FixRects(false);
}

EDrop Sprite_Cabn::GetDropTest(const AlpoSprite &sprite) const
{
	if (GetDrawRect().Contains(sprite.GetDrawPoint()) || GetDrawRect().Contains(g_ShlGlobals->GetMouse(0))) {
		if (sprite.GetCaseable() && !sprite.GetContainsPet() && m_open == 2
			&& (m_place.Contains(sprite.GetDrawPoint()) || m_place.Contains(g_ShlGlobals->GetMouse(0))))
			return (EDrop)2;
		if (GetHostArea(*this))
			return (EDrop)1;
	}
	return (EDrop)0;
}

// guessed name and form
inline double GetDistance(const XTPoint<int> &a, const XTPoint<int> &b)
{
	double x = a.x - b.x;
	double y = a.y - b.y;
	double sum = x * x + y * y;
	return sqrt(sum);
}

// guessed names and forms: of what toys stand in this one, and what stands in such toys as this one
inline int GetPlaceOf(const AlpoSprite &sprite) { return sprite.m_3670; }
inline int GetPlaceFor(const AlpoSprite &sprite) { return sprite.m_3674; }

// Into what holds such things, if one stands here; else, if it holds things itself, what stands here into it, and in
// any case into the nearest free spot.
bool Sprite_Cabn::MoveAlpoInside(AlpoSprite &sprite, AlpoSprite *user)
{
	pfvector<AlpoSprite *, const char *> toys;
	int best = -1;
	XTPoint<int> point = sprite.GetDrawPoint();
	GetHostList(toys, 1);
	double nearest = 32000;
	int i;
	if (sprite.m_3670 != -1) {
		for (i = 0; i < m_count; i++) {
			if (toys[i] && toys[i]->GetAdjValue((EAdj)2) == GetPlaceOf(sprite) && toys[i]->GetMoreRoom()) {
				double distance = GetDistance(m_spots[i].GetCenter(), point);
				if (nearest > distance) {
					nearest = distance;
					best = i;
				}
			}
		}
		if (best != -1)
			return toys[best]->MoveAlpoInside(sprite, 0);
	}
	nearest = 32000;
	if (sprite.m_3674 != -1 && sprite.GetMoreRoom()) {
		for (i = 0; i < m_count; i++) {
			if (toys[i] && toys[i]->GetAdjValue((EAdj)2) == GetPlaceFor(sprite)) {
				double distance = GetDistance(m_spots[i].GetCenter(), point);
				if (nearest > distance) {
					nearest = distance;
					best = i;
				}
			}
		}
		if (best != -1) {
			sprite.MoveAlpoInside(*toys[best], 0);
			goto place;
		}
	}
	nearest = 32000;
	for (i = 0; i < m_count; i++) {
		if (!toys[i]) {
			double distance = GetDistance(m_spots[i].GetCenter(), point);
			if (nearest > distance) {
				nearest = distance;
				best = i;
			}
		}
	}
	if (best == -1) {
		cprintf(2, "ShelfSprite::MoveAlpoInside() - No available spot!");
		if (user && user->IsBasketLike())
			sprite.SpurtFromShelf(30, Random() % 256 - 128);
		return false;
	}
place:
	g_Oberon.MoveAlpoToHost(sprite, *this, best);
	if (user) {
		PushEventToAllPetz((EventName)1, &sprite, user, 0);
		if (m_doDropSound)
			PlaySoundIndex(Random() % 2 + 7, false, 100, 0, 0);
	}
	m_offsets[best].x = Random() % 6 - 3;
	m_offsets[best].y = -5;
	sprite.MoveAwayFrameTo(best / m_columns - m_rows + 5, m_spots[best], m_offsets[best]);
	sprite.PutStuffInShelf();
	return true;
}

void Sprite_Cabn::FixRects(bool force)
{
	pfvector<AlpoSprite *, const char *> toys;
	if (GetMoved() || force) {
		SetMoved(false);
		XTPoint<int> offset = GetDrawRect().GetTL() - m_filmstrip->GetBounds(m_filmstrip->GetIndex()).GetTL();
		m_openDoor = m_filmstrip->GetBounds("OpenA");
		m_openDoor.Move(offset);
		m_shutDoor = m_filmstrip->GetBounds("ShutA");
		m_shutDoor.Move(offset);
		m_place = m_filmstrip->GetBounds("ToyzA");
		m_place.Move(offset);
		for (int i = 0; i < m_spots.GetSize(); i++) {
			m_spots[i].Set((i % m_columns) * m_columnWidth + m_place.left, (i / m_columns) * m_rowHeight + m_place.top,
				(i % m_columns + 1) * m_columnWidth + m_place.left, (i / m_columns + 1) * m_rowHeight + m_place.top);
		}
		if (m_0008) {
			GetHostList(toys, ToyzMatch(eMatchAll), 1);
			for (i = 0; i < m_count; i++)
				if (toys[i])
					toys[i]->MoveAwayFrameTo(i / m_columns - m_rows + 5, m_spots[i], m_offsets[i]);
		}
	}
}

void Sprite_Cabn::RealFillOnce(ERunMode mode, bool isLate)
{
	switch (m_kind) {
	case 0:
		if (!isLate)
			InitFillToyz("Plate of Leftovers", 0, 4);
		if (mode == 0 || mode == 2) {
			InitFillToyz("Milk Bottle", 0, 0);
			InitFillToyz("Cheese", 0, 2);
		}
		break;
	case 1:
		if (!isLate)
			InitFillToyz("Flea Spray Bottle", 0, 0);
		break;
	case 2:
		break;
	case 3:
		if (mode == 1 || mode == 2)
			InitFillToyz("Bone", 0, 1);
		break;
	case 4:
		if (mode == 0 || mode == 2)
			InitFillToyz("Fish Treat Box", 0, 2);
		if (mode == 1 || mode == 2)
			InitFillToyz("Chicken Treat Box", 0, 1);
		break;
	}
	FixRects(true);
}

void Sprite_Cabn::AddAlpoExtraCode(AlpoSprite &sprite)
{
	if (sprite.GetCleanUpOrder() == 1)
		sprite.SetCleanUpOrder((ECleanUpOrder)0);
	if (sprite.GetAdjValue((EAdj)14) == 1)
		sprite.SetAdjValue((EAdj)14, 0);
	AlpoSprite::AddAlpoExtraCode(sprite);
}

void Sprite_Cabn::PlayFoleySound(EFoleySound sound, EFlavor)
{
	switch (sound) {
	case 0:
		PlaySoundIndex(Random() % 4, false, 100, 0, 0);
		break;
	case 1:
		PlaySoundIndex(Random() % 3 + 4, false, 100, 0, 0);
		break;
	}
}

void Sprite_Cabn::Draw(XTRect<int, long> *clip, XTRect<int, long> *bounds, XDrawPort *port, EStackDraw stack)
{
	pfvector<AlpoSprite *, const char *> toys;
	if (m_open == 2) {
		AlpoSprite::Draw(clip, bounds, port, stack);
		GetHostList(toys, ToyzMatch(eMatchAll), 1);
		for (int i = 0; i < m_count; i++)
			if (toys[i])
				toys[i]->DrawAwayFrameTo(port);
	}
}
