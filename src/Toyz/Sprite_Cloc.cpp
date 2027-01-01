// A clock that shows the time; it can hang on the wall.
#include "PetzCommon.h"
#include <stdlib.h>
#include "XStruct.h"
#include "Area.h"
#include "CDataFile.h"
#include "CursorSprite.h"
#include "Filmstrip.h"
#include "Oberon.h"
#include "ShlGlobals.h"
#include "Sprite_Cloc.h"
#include "SSvGlobals.h"
#include "XDrawPort.h"

static const char c_Cloc_PhysicalKey[] = "%s %d's Physical";

Sprite_Cloc::Sprite_Cloc()
{
	m_baskable = true;
	m_caseable = true;
	m_holeable = true;
	m_presable = true;
	m_grabCurs = (CursorType)5;
	m_physical = false;
	m_face.SetNull();
}

// guessed; that it is a function in place is proven, GetSaveable is called through the table
inline bool IsToBeSaved(const AlpoSprite &sprite)
{
	return g_ShlGlobals && g_ShlGlobals->m_2c && g_ShlGlobals->m_30 && !g_SSvGlobals->m_10 && sprite.GetSaveable()
		&& !(sprite.m_loadInfo.m_flags & 0x200);
}

Sprite_Cloc::~Sprite_Cloc()
{
	if (IsToBeSaved(*this)) {
		char key[256];
		sprintf(key, c_Cloc_PhysicalKey, m_loadInfo.m_file, m_loadInfo.m_id);
		if (g_ShlGlobals->m_2d)
			g_DataFile.SetInstData(key, &m_physical, sizeof(m_physical), 3);
		else
			g_DataFile.DelInstData(key);
	}
}

void Sprite_Cloc::InitToyExtraCode(bool, Host *)
{
	char key[256];
	sprintf(key, c_Cloc_PhysicalKey, m_loadInfo.m_file, m_loadInfo.m_id);
	g_DataFile.GetInstData(key, &m_physical, sizeof(m_physical), 3, false);
	if (!m_physical) {
		m_filmstrip->PushGroup("HangingA");
		m_3b70 = -50000;
		m_3b7c = true;
	}
}

// guessed: whether a sprite lies whole in a part of its scene, 3: wall. That it is two functions deep is proven
inline bool LiesIn(const AlpoSprite &sprite, EAreaAdj adj) { return GetHostArea(sprite)->GetAdjRegion(adj).Contains(sprite.GetDrawRect()); }

void Sprite_Cloc::RunUpdate()
{
	AlpoSprite::RunUpdate();
	SetDirty(m_face, true);
	UpdateFilmstripAndRect();
}

void Sprite_Cloc::RunClicksDropped(const char *dropped, const char *resting)
{
	pfvector<AlpoSprite *, const char *> list(0);
	GetAlpoList(list, 0);
	bool isFree = true;
	for (int i = 0; i < list.GetSize(); i++)
		if (list[i] != this && list[i] != g_CursorSprite && list[i]->GetGrabable() && list[i]->GetDrawRect().DoesIsect(GetDrawRect())) {
			isFree = false;
			break;
		}
	if (isFree && m_speed <= 1.0 && LiesIn(*this, (EAreaAdj)3)) {
		SetPhysical(false);
		m_3b70 = -50000;
		m_3b7c = true;
		PlayFoleySound((EFoleySound)5, (EFlavor)-1);
		ToySprite::RunClicksDropped("MountedA", "HangingA");
	} else {
		SetPhysical(true);
		m_3b70 = 0;
		ToySprite::RunClicksDropped(dropped, resting);
	}
}

void Sprite_Cloc::FixRects(bool force)
{
	if (GetMoved() || force) {
		SetMoved(false);
		short index = Min(m_filmstrip->GetIndex(), m_filmstrip->GetCommentIndex("HangingA"));
		XTPoint<int> move = GetDrawRect().GetTL() - m_filmstrip->GetBounds(index).GetTL();
		m_face = m_filmstrip->GetBounds(index + 14);
		m_face += move;
	}
}

void Sprite_Cloc::RemInHostExtraCode(Host &host, const char *, const char *)
{
	ToySprite::RemInHostExtraCode(host, GetPhysical() ? "GrabbedA" : "MountedA", GetPhysical() ? "RestingA" : "HangingA");
}

// guessed
inline tm *GetLocalTime()
{
	time_t now = time(0);
	return localtime(&now);
}

// guessed; with 2.0 * part the compiler would make one constant of 2.0 / of
inline double HandAngle(double part, double of)
{
	part *= pi;
	return halfpi - (part + part) / of;
}

void Sprite_Cloc::DrawFace(XDrawPort &port)
{
	tm *local = GetLocalTime();
	double length = Width(m_face) / 8 + 1;
	XTPoint<int> center = m_face.GetCenter();
	XTPoint<int> end;
	end.x = center.x + _fround(cos(HandAngle(local->tm_min, 60.0)) * length * 3.0);
	end.y = center.y - _fround(sin(HandAngle(local->tm_min, 60.0)) * length * 3.0);
	port.XDrawLine(center, end, 244);
	end.x = center.x + _fround(cos(HandAngle(local->tm_min / 60.0 + local->tm_hour, 12.0)) * length * 2.0);
	end.y = center.y - _fround(sin(HandAngle(local->tm_min / 60.0 + local->tm_hour, 12.0)) * length * 2.0);
	port.XDrawLine(center, end, 244);
}

void Sprite_Cloc::Draw(XTRect<int, long> *clip, XTRect<int, long> *place, XDrawPort *port, EStackDraw stack)
{
	AlpoSprite::Draw(clip, place, port, stack);
	DrawFace(*port);
}
