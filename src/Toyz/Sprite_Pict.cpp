// A picture frame that shows a bitmap of the user; it can hang on the wall.
#include "PetzCommon.h"
#include <stdlib.h>
#include "XStruct.h"
#include "Area.h"
#include "CDataFile.h"
#include "CursorSprite.h"
#include "Oberon.h"
#include "PetzApp.h"
#include "ShlGlobals.h"
#include "Sprite_Pict.h"
#include "SSvGlobals.h"
#include "WarnErr.h"
#include "XDrawPort.h"

static const char c_Pict_PhysicalKey[] = "%s %d's Physical";
static const char c_Pict_PictFileKey[] = "%s %d's PictFile";

Sprite_Pict::Sprite_Pict() : m_picture(0), m_scaled(0)
{
	m_caseable = true;
	m_grabCurs = (CursorType)5;
	m_physical = false;
	m_inside.SetNull();
	m_pictName[0] = 0;
}

// guessed, the same as in Sprite_Cloc.cpp
inline bool IsToBeSaved(const AlpoSprite &sprite)
{
	return g_ShlGlobals && g_ShlGlobals->m_2c && g_ShlGlobals->m_30 && !g_SSvGlobals->m_10 && sprite.GetSaveable()
		&& !(sprite.m_loadInfo.m_flags & 0x200);
}

Sprite_Pict::~Sprite_Pict()
{
	if (IsToBeSaved(*this)) {
		char physicalKey[256], fileKey[256];
		sprintf(physicalKey, c_Pict_PhysicalKey, m_loadInfo.m_file, GetID());
		sprintf(fileKey, c_Pict_PictFileKey, m_loadInfo.m_file, m_loadInfo.m_id);
		if (g_ShlGlobals->m_2d) {
			g_DataFile.SetInstData(physicalKey, &m_physical, sizeof(m_physical), 3);
			// '/0' is the original's, for '\0': two letters, so this is always true
			if (m_pictName[0] != '/0')
				g_DataFile.SetInstCString(fileKey, m_pictName);
			else
				g_DataFile.DelInstData(fileKey);
		} else {
			g_DataFile.DelInstData(physicalKey);
			g_DataFile.DelInstData(fileKey);
		}
	}
}

void Sprite_Pict::InitToyExtraCode(bool, Host *)
{
	char key[256];
	sprintf(key, c_Pict_PhysicalKey, m_loadInfo.m_file, m_loadInfo.m_id);
	g_DataFile.GetInstData(key, &m_physical, sizeof(m_physical), 3, false);
	if (!m_physical) {
		m_filmstrip->PushGroup("HangingA");
		m_3b70 = -50000;
		m_3b7c = true;
	}
	sprintf(key, c_Pict_PictFileKey, m_loadInfo.m_file, m_loadInfo.m_id);
	g_DataFile.GetInstCString(key, m_pictName, sizeof(m_pictName), false);
	LoadPicture(m_pictName, false);
}

void Sprite_Pict::RunClicksClicked()
{
	AlpoSprite::RunClicksClicked();
	ShellRequest request(12);
	request.m_c = (int)this;
	g_PetzApp.m_commands.Push(request);
}

// guessed: whether a place lies whole in a part of the scene of a sprite, 3: wall
inline bool LiesIn(const AlpoSprite &sprite, EAreaAdj adj, const XTRect<int, long> &rect) { return GetHostArea(sprite)->GetAdjRegion(adj).Contains(rect); }

inline double GetSpeedOf(const AlpoSprite &s) { return s.m_speed; }
void Sprite_Pict::RunClicksDropped(const char *dropped, const char *resting)
{
	pfvector<AlpoSprite *, const char *> list(0);
	XTRect<int, long> rect;
	rect = GetDrawRect();
	rect.bottom += 7;
	GetAlpoList(list, 0);
	bool isFree = true;
	for (int i = 0; i < list.GetSize(); i++)
		if (list[i] != this && list[i] != g_CursorSprite && list[i]->GetGrabable() && list[i]->GetDrawRect().DoesIsect(rect)) {
			isFree = false;
			break;
		}
	if (isFree && GetSpeedOf(*this) <= 1.0 && LiesIn(*this, (EAreaAdj)3, rect)) {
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

void Sprite_Pict::FixRects(bool force)
{
	if (GetMoved() || force) {
		SetMoved(false);
		short index = m_filmstrip->GetIndex();
		XTPoint<int> move = GetDrawRect().GetTL() - m_filmstrip->GetBounds(index).GetTL();
		m_inside = m_filmstrip->GetBounds(index + 9);
		m_inside += move;
	}
}

void Sprite_Pict::LoadPicture(const char *name, bool tell)
{
	if (name && name[0]) {
		try {
			Filmstrip film(0);
			BITMAPFILEHEADER file;
			BITMAPINFOHEADER info;
			if (!film.GetBitmapInfoHeader(name, file, info)) {
				if (tell)
					WarnErr::WarningMessageString((ErrorType)0x41, name, 0x15ad, 0x1589, WARNERR_DEFAULT_STYLE, true);
			} else if (info.biCompression != BI_RGB) {
				if (tell)
					WarnErr::WarningMessageString((ErrorType)0x40, name, 0x15ad, 0x1589, WARNERR_DEFAULT_STYLE, true);
			} else if (info.biPlanes != 1 || info.biBitCount != 8) {
				if (tell)
					WarnErr::WarningMessageString((ErrorType)0x3f, name, 0x15ad, 0x1589, WARNERR_DEFAULT_STYLE, true);
			} else {
				m_picture.LoadBMPFilmstrip(name, 250, true);
				strcpy(m_pictName, name);
				SetDirty(true);
				AlpoSprite *host = GetHostSprite();
				if (host) {
					host->FixRects(true);
					host->SetDirty(true);
				}
			}
		} catch (ErrorType) {
			m_picture.UnloadFilmstrip();
			XApex::ClearError();
		}
	}
	if (!m_picture.GetFilmstripLoaded()) {
		m_pictName[0] = 0;
		m_picture.LoadBMPFilmstrip("\\Art\\AutoBuild\\Picture.bmp", 250, true);
	}
	m_picture.SetIndex(0);
	FixRects(true);
	CreateScaled();
}

void Sprite_Pict::RemInHostExtraCode(Host &host, const char *, const char *)
{
	ToySprite::RemInHostExtraCode(host, GetPhysical() ? "GrabbedA" : "MountedA", GetPhysical() ? "RestingA" : "HangingA");
}

// guessed
inline void DrawCurrent(Filmstrip &film, XAbstractDraw *port, const XTRect<int, long> *place, const XTRect<int, long> *clip) { film.DrawFilmstripImage(film.GetIndex(), port, place, clip, -1, false); }
inline void DrawScaled(Filmstrip &film, XAbstractDraw &port, const XTRect<int, long> &place) { film.DrawFilmstripImageScaled(port, place, -1, -1); }
void Sprite_Pict::DrawPictureTo(XAbstractDraw &port, const XTRect<int, long> &rect)
{
	XTRect<int, long> inside = rect, place;
	bool isScaled = false;
	place = m_picture.GetBounds();
	place.CenterOn(inside);
	if (!inside.Contains(place)) {
		isScaled = true;
		inside.Size(-6, -6);
		place = m_picture.GetScaledRect(inside, -1);
	}
	port.XFillRect(rect, 40);
	XTRect<int, long> frame;
	frame = place;
	frame.Size(3, 3);
	frame.Isect(rect);
	port.XFillRect(frame, 96);
	if (isScaled)
		DrawScaled(m_picture, port, inside);
	else
		DrawCurrent(m_picture, &port, &place, &place);
}

void Sprite_Pict::CreateScaled()
{
	XTSize<int, long> size(m_inside.GetWidth(), m_inside.GetHeight());
	m_scaled.LoadEmptyFilmstrip(size);
	m_scaled.SetIndex(0);
	XTRect<int, long> rect;
	DrawPictureTo(m_scaled, rect.Set(0, 0, size.x, size.y));
}

// guessed
inline XTSize<int, long> SizeOf(const XTRect<int, long> &rect) { return XTSize<int, long>(rect.right - rect.left, rect.bottom - rect.top); }
inline bool operator!=(const XTSize<int, long> &a, const XTSize<int, long> &b) { return a.x != b.x || a.y != b.y; }

void Sprite_Pict::Draw(XTRect<int, long> *clip, XTRect<int, long> *place, XDrawPort *port, EStackDraw stack)
{
	if (SizeOf(m_scaled.GetBounds()) != SizeOf(m_inside))
		CreateScaled();
	XTRect<int, long> rect = m_scaled.GetBounds();
	rect.CenterOn(m_inside);
	AlpoSprite::Draw(clip, place, port, stack);
	DrawCurrent(m_scaled, port, &rect, clip);
}

void Sprite_Pict::DrawAwayFrameTo(XDrawPort *port)
{
	XTRect<int, long> rect;
	rect.Set(0, 0, 33, 25);
	ToySprite::DrawAwayFrameTo(port);
	rect.CenterOn(GetDrawRect());
	port->XFillRect(rect, 40);
	m_picture.DrawFilmstripImageScaled(*port, rect, -1, -1);
}
