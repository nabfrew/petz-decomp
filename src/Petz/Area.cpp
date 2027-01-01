// The scenes: what all of them have (`Area`), those out of a library of their own (`DownloadArea`), and the
// short one between two scenes (`TransitionArea`).
#include "PetzCommon.h"
#include "Area.h"
#include "Area_Download.h"
#include "BannerSprite.h"
#include "CDataFile.h"
#include "CursorSprite.h"
#include "DlgGlobals.h"
#include "DownloadInfo.h"
#include "Filmstrip.h"
#include "GoalManager.h"
#include "Ledge.h"
#include "MiceMatch.h"
#include "Oberon.h"
#include "Personality.h"
#include "Affinity.h"
#include "PetzApp.h"
#include "PetzMatch.h"
#include "ShlGlobals.h"
#include "Sprite_Adpt.h"
#include "Sprite_Case.h"
#include "Sprite_Dirt.h"
#include "Sprite_Foot.h"
#include "Sprite_Hart.h"
#include "Sprite_Hole.h"
#include "Sprite_Lair.h"
#include "SurfaceMap.h"
#include "WarnErr.h"
#include "XBrain.h"
#include "XDib.h"
#include "XDrawPort.h"
#include "XStage.h"
#include "MouseSprite.h"
#include "ToySprite.h"
#include <ctype.h>
#include <math.h>

pfvector<XTSmartPtr<AlpoSprite *>, const char *> Area::s_PetzList(4);
pfvector<XTSmartPtr<AlpoSprite *>, const char *> Area::s_IconList(4);
bool Area::s_WMWinPosNoUpdate = false;
AreaLocationData DownloadArea::s_AreaLoc;

static const char c_DownloadArea_AreaRectKey[] = "DownloadArea's AreaRect";

short GetNewSessionID(short id);

// guessed name
inline char *MakeNameForFile(char *name)
{
	for (char *c = name; *c; c++)
		if (!isalnum(*c))
			*c = '_';
	return name;
}

// guessed names, and that there are such: two small calls more are needed in Area::RealExitArea
inline PetSprite *AsPet(AlpoSprite *sprite) { return (PetSprite *)sprite; }
inline MouseSprite *AsMouse(AlpoSprite *sprite) { return (MouseSprite *)sprite; }
inline ToySprite3D *AsToy3D(AlpoSprite *sprite) { return (ToySprite3D *)sprite; }

// guessed name: the scene that a sprite is in, 0 if it lies in something else
inline Area *GetHostArea(const AlpoSprite *sprite) { return sprite->m_host ? dynamic_cast<Area *>((Host *)sprite->m_host) : 0; }

Area::Area()
{
	m_065c.SetSize(31);
	for (int i = 0; i < 31; i++) {
		m_065c.Append(XRegion(0));
		m_065c[i].m_number = i;
	}
	m_066c = 100;
	m_0670 = 500;
	m_0680 = false;
}

Area::~Area()
{
	m_lairs.DeletePointers().SetNull();
}

void Area::RealInitArea()
{
	g_Oberon.AddArea(*this);
	InitHost((EOpen)3, false, 0);
	SetAdjRegion();
	LoadToyz();
}

void Area::RunUpdate()
{
	Host::RunUpdate();
	if (g_BannerSprite) {
		if (GetHostArea(g_BannerSprite) != g_Oberon.m_0004 && g_ShlGlobals->m_wantBannerHelp) {
			g_Oberon.MoveAlpoToHere(*g_BannerSprite, -1);
			g_BannerSprite->SetDirty(true);
		}
		if (GetHostArea(g_BannerSprite) == g_Oberon.m_0004 && !g_ShlGlobals->m_wantBannerHelp)
			g_Oberon.MoveAlpoToCrib(*g_BannerSprite);
	}
	if (m_0680 != g_ShlGlobals->m_coverMouseHole) {
		m_0680 = g_ShlGlobals->m_coverMouseHole;
		for (int i = 0; i < m_lairs.GetSize(); i++)
			m_lairs[i]->FixFrame(m_0680);
	}
}

void Area::LoadBackground()
{
	Filmstrip strip(0);
	if (UsesBackground()) {
		char path[MAX_PATH];
		sprintf(path, "\\Resource\\Wallpaper\\%s", g_ShlGlobals->m_wallpaper);
		try {
			strip.LoadBMPFilmstrip(path, 0xfa, true);
		} catch (ErrorType) {
			XApex::ClearError();
			dprintf("Area::LoadBackground() - Couldn't find %s. Loading default wallpaper!", path);
			strip.LoadResourceFilmstrip(0x1fc, 0xfa, true);
			GetPetzString(0x1b5a, g_ShlGlobals->m_wallpaper, sizeof(g_ShlGlobals->m_wallpaper));
		}
		g_Stage->LoadTilePort(strip, true);
	} else
		g_Stage->KillTilePort();
}

void Area::AddLedge(Ledge *ledge)
{
	m_ledges.AppendAllocate() = ledge;
}

void Area::RemoveLedge(Ledge *ledge)
{
	int i = m_ledges.Find(ledge);
	while (i < m_ledges.GetSize() - 1) {
		m_ledges[i] = m_ledges[i + 1];
		i++;
	}
	m_ledges.Pop();
}

void Area::GetLedgeList(pfvector<XTSmartPtr<Ledge *>, const char *> &list, bool, bool all) const
{
	pfvector<AlpoSprite *, const char *> sprites;	// not used
	for (int i = 0; i < m_ledges.GetSize(); i++)
		if (all || m_ledges[i]->m_petsAllowed)
			list.Append(m_ledges[i]);
}

void Area::SeeAdjRegion()
{
	for (int i = 0; i < 31; i++)
		for (int j = 0; j < m_065c[i].GetN(); j++) {
			const XTRect<int, long> &rect = m_065c[i][j];
			XDrawPort::theirScreenDrawPort->XFrameRect(&rect, i);
		}
}

void Area::SeeAllLedges()
{
	for (int i = 0; i < m_ledges.GetSize(); i++)
		XDrawPort::theirScreenDrawPort->XFrameRect(&m_ledges[i]->GetRect(), 0xfb);
}

void Area::GetMinWindowSize(long &width, long &height) const
{
	GetMinWindowSizeAbsolute(width, height);
	width = min(width, (long)g_ShlGlobals->m_place.GetWidth());
	height = min(height, (long)g_ShlGlobals->m_place.GetHeight());
}

void Area::GetMaxWindowSize(long &width, long &height) const
{
	width = min(width, min((long)(2 * GetSystemMetrics(SM_CXFRAME) + 1024), (long)g_ShlGlobals->m_place.GetWidth()));
	height = min(height, min((long)(2 * GetSystemMetrics(SM_CYFRAME) + GetSystemMetrics(SM_CYMENU)
		+ GetSystemMetrics(SM_CYCAPTION) + 768), (long)g_ShlGlobals->m_place.GetHeight()));
}

void Area::AdjustMaximizedOrigin(long &x, long &y, long width, long height) const
{
	if (g_ShlGlobals->m_place.GetWidth() - width > 1)
		x = g_ShlGlobals->m_place.left + (g_ShlGlobals->m_place.GetWidth() - width) / 2;
	if (x + width > g_ShlGlobals->m_place.right) {
		x = g_ShlGlobals->m_place.right - width;
		if (x < g_ShlGlobals->m_place.left)
			x = g_ShlGlobals->m_place.left;
	}
	if (g_ShlGlobals->m_place.GetHeight() - height > 1)
		y = (g_ShlGlobals->m_place.GetHeight() - height) / 2 + g_ShlGlobals->m_place.top;
	if (y + height > g_ShlGlobals->m_place.bottom) {
		y = g_ShlGlobals->m_place.bottom - height;
		if (y < g_ShlGlobals->m_place.top)
			y = g_ShlGlobals->m_place.top;
	}
}

void Area::AdjustNormalOrigin(const AreaLocationData &loc) const
{
	WINDOWPLACEMENT placement;
	memset(&placement, 0, sizeof(placement));
	placement.length = sizeof(placement);
	if (g_ShlGlobals && g_ShlGlobals->m_window) {
		GetWindowPlacement(g_ShlGlobals->m_window, &placement);
		if (placement.showCmd == SW_SHOWNORMAL && !loc.m_iconic && !loc.m_zoomed)
			SetWindowPlacement(g_ShlGlobals->m_window, &placement);
	}
}

void Area::ShowMyWindow() const
{
	ShowWindow(g_ShlGlobals->m_window, SW_SHOW);
	BringWindowToTop(g_ShlGlobals->m_window);
	ShowWindow(g_PetzApp.m_window, SW_HIDE);
}

int Area::YProjectionToGround(int y, int z) const
{
	if (z >= m_0670)
		return 0;
	double angle = atan2((double)(g_ShlGlobals->m_screen.bottom - y), (double)(m_0670 - m_066c));
	return tan(angle) * (m_0670 - z);
}

int Area::ZProjectionToGround(int top, int y) const
{
	if (y <= top)
		return m_0670;
	if (y > g_ShlGlobals->m_screen.bottom - 10)
		return m_066c + 20;
	double angle = atan2((double)(g_ShlGlobals->m_screen.bottom - top), (double)(m_0670 - m_066c));
	int z = (y - top) / tan(angle);
	return m_0670 - z;
}

void Area::GetWorldBoundary(XTRect<int, long> &rect) const
{
	rect = g_ShlGlobals->m_screen;
	rect.left -= 200; rect.right += 200;
	rect.top -= 200; rect.bottom += 200;
}

AreaLocationData &Area::LoadAreaLoc(const char *key, AreaLocationData &loc)
{
	long maxWidth = INT_MAX, maxHeight = INT_MAX;
	GetMaxWindowSize(maxWidth, maxHeight);
	long minWidth = INT_MAX, minHeight = INT_MAX;
	GetMinWindowSize(minWidth, minHeight);
	if (!g_DataFile.GetInstData(key, &loc, sizeof(loc), REG_BINARY, false)) {
		loc.m_rect.CenterOn(g_ShlGlobals->m_place);
		loc.m_iconic = loc.m_zoomed = false;
		return loc;
	}
	if (loc.m_rect.GetWidth() < minWidth)
		loc.m_rect.right = loc.m_rect.left + minWidth;
	else if (loc.m_rect.GetWidth() > maxWidth)
		loc.m_rect.right = loc.m_rect.left + maxWidth;
	if (loc.m_rect.GetHeight() < minHeight)
		loc.m_rect.bottom = loc.m_rect.top + minHeight;
	else if (loc.m_rect.GetHeight() > maxHeight)
		loc.m_rect.bottom = loc.m_rect.top + maxHeight;
	if (!g_ShlGlobals->m_place.Contains(loc.m_rect))
		loc.m_rect += g_ShlGlobals->m_place.GetCenter() - loc.m_rect.GetCenter();
	return loc;
}

HBITMAP Area::LoadAreaIcon(const char *name) const
{
	char text[50];
	char path[MAX_PATH];
	MakeNameForFile(strcpy(text, name));
	sprintf(path, "\\Art\\Sprites\\Area\\Icon_%s.bmp", text);
	XMemory *dib = XOpenDIB(path, 0, true);
	XRemapDibColor(dib, 0xfd, 0xe7);
	HBITMAP icon = XBitmapFromDib(dib, XDrawPort::theirPalette);
	SafeDelete(dib);
	return icon;
}

char *Area::LoadAreaAboutText(const char *, char *, int) const
{
	return 0;
}

bool Area::RealCheckForWindowChanges(AreaLocationData &loc, HWND window, unsigned int message, unsigned int, long lParam)
{
	if (this == (Area *)g_Oberon.m_0004 && window == g_ShlGlobals->m_window && message == WM_WINDOWPOSCHANGED) {
		if (!s_WMWinPosNoUpdate) {
			const WINDOWPOS *pos = (const WINDOWPOS *)lParam;
			WINDOWPLACEMENT placement;
			placement.length = sizeof(placement);
			GetWindowPlacement(window, &placement);
			bool update = placement.showCmd == SW_SHOWNORMAL && !loc.m_iconic && !loc.m_zoomed;
			cprintf(4, "DoUp, Old Min, Max= %s, %s, %s New Cmd= %s Old X,Y= %3d, %3d New X,Y= %3d, %3d",
				update ? "T" : "F", loc.m_iconic ? "T" : "F", loc.m_zoomed ? "T" : "F",
				placement.showCmd == SW_SHOWMINIMIZED ? "MIN" : placement.showCmd == SW_SHOWMAXIMIZED ? "MAX" : "NRM",
				loc.m_rect.left, loc.m_rect.top, pos->x, pos->y);
			loc.m_iconic = placement.showCmd == SW_SHOWMINIMIZED;
			loc.m_zoomed = placement.showCmd == SW_SHOWMAXIMIZED;
			if (update && placement.showCmd == SW_SHOWNORMAL && pos->cx > 0 && pos->cy > 0) {
				long width = pos->cx, height = pos->cy;
				GetMaxWindowSize(width, height);
				loc.m_rect.Set(pos->x, pos->y, pos->x + width, pos->y + height);
			}
		}
		return true;
	}
	return false;
}

void Area::RealGoToArea()
{
	g_ShlGlobals->m_shellMode = GetShlMode();
	s_WMWinPosNoUpdate = true;
	LoadBackground();
	g_Oberon.MoveAlpoToHost(*g_CursorSprite, *this, -1);
	MoveMyWindow(g_ShlGlobals && g_ShlGlobals->m_2c);
	if (GetShowWind())
		ShowMyWindow();
	InitTempAlpo();
	if (GetMoveCase())
		g_Oberon.MoveCase();
	if (GetMovePetz())
		MovePetz();
	MoveMice();
	g_Oberon.FixSpritesOffscreen();
	FixZOrder(true);
	if (g_DlgGlobals->m_24 && IsWindow(g_DlgGlobals->m_24) && g_DlgGlobals->m_28 && g_DlgGlobals->m_30) {
		ShowWindow(g_DlgGlobals->m_24, SW_SHOW);
		SetForegroundWindow(g_DlgGlobals->m_24);
		PostMessage(g_DlgGlobals->m_24, 0x85d, 0x84a50000, 0);
	}
	g_DlgGlobals->m_30 = false;
	s_WMWinPosNoUpdate = false;
	if (GetMinWidth() < GetMinWidthAbsolute() || GetMinHeight() < GetMinHeightAbsolute())
		WarnErr::WarningMessageWithShutoff((ErrorType)0x43, 0x15a3, 0x15b1, &g_DlgGlobals->m_warnWorkspace, 0, 0, 0, 0);
}

void Area::RealExitArea()
{
	pfvector<AlpoSprite *, const char *> sprites;
	KillTempAlpo();
	GetHostList(sprites, 2);
	for (int i = 0; i < sprites.GetSize(); i++) {
		sprites[i]->FixSound();
		if (sprites[i]->GetIsPetz())
			AsPet(sprites[i])->ResetPet();
		if (sprites[i]->GetIsMice())
			AsMouse(sprites[i])->ResetMouse();
		if (sprites[i]->GetIsToyz() && sprites[i]->GetAdjValue((EAdj)5) == 100)
			AsToy3D(sprites[i])->m_tuggingPet = 0;
	}
	if (g_Hart)
		g_Oberon.MoveAlpoToCrib(*g_Hart);
	HidePetz();
}

void Area::HidePetz()
{
	if (GetHostSize(PetzMatch(eMatchAll), 0)) {
		for (int i = 0; i < s_PetzList.GetSize(); i++)
			if (s_PetzList[i])
				s_PetzList[i]->SetShouldIBeDeleted(true);
		GetHostList(s_PetzList, PetzMatch(eMatchAll), 0x10);
		if (g_Adpt && GetHostArea(g_Adpt) == this)
			g_Adpt->GetIconList(s_IconList);
		if (g_Case && GetHostArea(g_Case) == this)
			g_Case->GetIconList(s_IconList);
	}
}

void Area::MovePetz()
{
	for (int i = 0; i < s_PetzList.GetSize(); i++)
		if (s_PetzList[i]) {
			g_Oberon.MoveAlpoToHere(*s_PetzList[i], -1);
			((PetSprite *)(AlpoSprite *)s_PetzList[i])->SwitchToNewEnvironment();
		}
	if (g_Case)
		g_Case->SetIconList(s_IconList);
	s_PetzList.SetNull();
	s_IconList.SetNull();
}

void Area::RemAlpoExtraCode(AlpoSprite &sprite)
{
	if (g_Oberon.m_0004 && this == (Area *)g_Oberon.m_0004)
		sprite.FixStage();
}

void Area::MoveMice()
{
	if (m_lairs.GetSize()) {
		pfvector<AlpoSprite *, const char *> mice;
		MiceMatch(eMatchAll).ScreenList(g_Oberon.m_sprites, mice, false);
		for (int i = 0; i < mice.GetSize(); i++) {
			int n = Random() % m_lairs.GetSize();
			if (m_lairs[n])
				m_lairs[n]->MoveAlpoInside(*mice[i], 0);
		}
	}
}

// guessed: what a part of the ground is for the sounds and the steps, by what SurfaceMap says is there
#define SURFACE(i, kind) m_surfaceKinds[i] = kind

DownloadArea::DownloadArea()
{
	m_background[0] = 0; m_surfaces = 0; SURFACE(0, 0); SURFACE(1, 1); SURFACE(2, 2); SURFACE(3, 0); SURFACE(4, 0); SURFACE(5, 0); SURFACE(6, 5); SURFACE(7, 0); SURFACE(8, 0); SURFACE(9, 0); SURFACE(10, 0); SURFACE(11, 1); SURFACE(12, 3); SURFACE(13, 0); SURFACE(14, 0); SURFACE(15, 0); m_ledges.SetNull(); m_loveMood = 0;
}

DownloadArea::~DownloadArea()
{
	m_ledges.DeletePointers();
	SafeDelete(m_surfaces);
	if (s_AreaLoc.HasPlace()) {
		bool iconic = s_AreaLoc.m_iconic;
		s_AreaLoc.m_iconic = false;
		g_DataFile.SetInstData(c_DownloadArea_AreaRectKey, &s_AreaLoc, sizeof(s_AreaLoc), REG_BINARY);
		s_AreaLoc.m_iconic = iconic;
		s_AreaLoc.m_rect.SetNull();
	}
}

void DownloadArea::SeeAllSurfaces() { m_surfaces->SeeAllSurfaces(); }

void DownloadArea::RealInitArea()
{
	char tag[256] = "";
	char path[MAX_PATH] = "";
	GetResourceTag(tag, sizeof(tag));
	sprintf(path, "%s%s\\Sounds_Area_%s%s", "\\Art\\Sprites\\Area\\", tag, tag, ".txt");
	XSoundInit(path);
	sprintf(path, "%s%s\\BEvent_%s%s", "\\Art\\Sprites\\Area\\", tag, tag, ".txt");
	GetBannerDataFromFile(path, m_banners);
	sprintf(path, "%s%s\\%s%s", "\\Art\\Sprites\\Area\\", tag, tag, ".srf");
	m_surfaces = new SurfaceMap(path, GetLibraryList());
	if (!(s_AreaLoc.m_rect.left < s_AreaLoc.m_rect.right && s_AreaLoc.m_rect.top < s_AreaLoc.m_rect.bottom)) {
		long width = INT_MAX, height = INT_MAX;
		GetMaxWindowSize(width, height);
		s_AreaLoc.m_rect.Set(0, 0, width, height);
		LoadAreaLoc(c_DownloadArea_AreaRectKey, s_AreaLoc);
	}
	g_Oberon.AddArea(*this);
	InitHost((EOpen)3, false, 0);
	SetAdjRegion();
	LoadToyz();
}

void DownloadArea::DoInitDownload(const LoadInfo &info, XLibraryList *libraries)
{
	char tag[50];
	XDownload::DoInitDownload(info, libraries);
	m_loadInfo = info;
	GetResourceTag(tag, sizeof(tag));
	sprintf(m_background, "%s%s\\%s%s", "\\Art\\Sprites\\Area\\", tag, tag, ".bmp");
	RealInitArea();
}

void DownloadArea::LoadBackground()
{
	Filmstrip strip(GetLibraryList());
	strip.LoadBMPFilmstrip(m_background, 0xfa, true);
	g_Stage->LoadTilePort(strip, false);
}

ESurfaceAdj DownloadArea::GetSurfaceAdjAt(const XTPoint<int> &place) const
{
	int kind = m_surfaceKinds[GetSurfaceAt(place)];
	if (kind == 3)
		return (ESurfaceAdj)0;
	if (kind == 1 || kind == 2 || kind == 4)
		return (ESurfaceAdj)1;
	if (kind == 5)
		return (ESurfaceAdj)2;
	return (ESurfaceAdj)3;
}

void DownloadArea::PlayFootstep(const XTPoint<int> &place, bool heavy, EFoot foot, bool noPrint) const
{
	char kind[50];
	int surface = GetSurfaceAt(place);
	int index = Rand(10) + 10 * (m_surfaceKinds[surface] + 4 * (heavy * 3 + foot));
	PlaySoundIndex(index, false, 100, 0, 0);
	if (foot != 2 && !noPrint) {
		switch (surface) {
		case 1: strcpy(kind, "D1"); break;
		case 2: strcpy(kind, "G1"); break;
		case 5: strcpy(kind, "C1"); break;
		case 11: strcpy(kind, "S1"); break;
		case 12: strcpy(kind, "W1"); break;
		default: return;
		}
		Sprite_Foot *print = new Sprite_Foot;
		if (print) {
			print->InitFoot(GetNewSessionID(4000), place, kind);
			g_Oberon.MoveAlpoToHost(*print, *(Host *)this, -1);
		}
	}
}

bool DownloadArea::GetHoleTypeName(const XTPoint<int> &place, char *name) const
{
	bool found = false;
	switch (GetSurfaceAt(place)) {
	case 1: found = true; strcpy(name, "D1"); break;
	case 2: found = true; strcpy(name, "G1"); break;
	case 11: found = true; strcpy(name, "S1"); break;
	}
	return found;
}

Sprite_Hole *DownloadArea::MakeHoleHere(const XTPoint<int> &place) const
{
	char kind[50];
	if (GetHoleTypeName(place, kind)) {
		Sprite_Hole *hole = new Sprite_Hole;
		if (hole) {
			hole->InitHole(GetNewSessionID(2000), place, kind);
			g_Oberon.MoveAlpoToHost(*hole, *(Host *)this, -1);
			return hole;
		}
	}
	return 0;
}

Sprite_Dirt *DownloadArea::MakeDirtHere(const XTPoint<int> &place) const
{
	char kind[50];
	switch (GetSurfaceAt(place)) {
	case 2: strcpy(kind, "Grass"); break;
	case 11: strcpy(kind, "Sand"); break;
	default: strcpy(kind, "Dirt"); break;
	}
	Sprite_Dirt *dirt = new Sprite_Dirt;
	if (dirt) {
		dirt->InitDirt(GetNewSessionID(2000), place, kind);
		g_Oberon.MoveAlpoToHost(*dirt, *(Host *)this, -1);
		return dirt;
	}
	return 0;
}

HBITMAP DownloadArea::LoadAreaIcon(const char *) const
{
	char tag[50];
	char path[MAX_PATH];
	GetResourceTag(tag, sizeof(tag));
	sprintf(path, "\\Art\\Sprites\\Area\\%s\\Icon_%s.bmp", tag, tag);
	XMemory *dib = XOpenDIB(path, GetLibraryList(), true);
	XRemapDibColor(dib, 0xfd, 0xe7);
	HBITMAP icon = XBitmapFromDib(dib, XDrawPort::theirPalette);
	SafeDelete(dib);
	return icon;
}

char *DownloadArea::LoadAreaAboutText(const char *, char *text, int size) const
{
	int left = size;
	char *to = text;
	XMemory file(GetLibraryList());
	char tag[50];
	char path[MAX_PATH];
	GetResourceTag(tag, sizeof(tag));
	sprintf(path, "\\Art\\Sprites\\Area\\%s\\About_%s.txt", tag, tag);
	file.XLoadFromFile(path, "rt", 0, true);
	file.XLock(false, false);
	char *line = file.fgets(text, size);
	while (line) {
		left -= strlen(to) + 1;
		to += strlen(to) - 1;
		*to++ = '\r';
		*to++ = '\n';
		line = file.fgets(to, left);
	}
	to -= 2;
	*to = 0;
	file.rewind();
	file.XUnlock();
	return text;
}

int DownloadArea::HandleWindozMessage(HWND window, unsigned int message, unsigned int wParam, long lParam, long &)
{
	if (message == WM_WINDOWPOSCHANGED && this == g_Oberon.m_0004 && window == g_ShlGlobals->m_window)
		RealCheckForWindowChanges(s_AreaLoc, window, message, wParam, lParam);
	return 0;
}

void DownloadArea::MoveMyWindow(bool show)
{
	WINDOWPLACEMENT placement;
	RECT rect;
	placement.length = sizeof(placement);
	GetWindowPlacement(g_ShlGlobals->m_window, &placement);
	if (placement.showCmd != SW_SHOWMINIMIZED) {
		GetWindowRect(g_ShlGlobals->m_window, &rect);
		int x, y;
		if (placement.showCmd == SW_SHOWMAXIMIZED) {
			x = placement.ptMaxPosition.x - rect.left;
			y = placement.ptMaxPosition.y - rect.top;
		} else {
			x = placement.rcNormalPosition.left - rect.left;
			y = placement.rcNormalPosition.top - rect.top;
		}
		placement.rcNormalPosition.left = s_AreaLoc.m_rect.left + x;
		placement.rcNormalPosition.right = s_AreaLoc.m_rect.right + x;
		placement.rcNormalPosition.top = s_AreaLoc.m_rect.top + y;
		placement.rcNormalPosition.bottom = s_AreaLoc.m_rect.bottom + y;
		if (!show)
			placement.showCmd = SW_HIDE;
		SetWindowPlacement(g_ShlGlobals->m_window, &placement);
	}
}

void DownloadArea::ShowMyWindow() const
{
	ShowWindow(g_ShlGlobals->m_window, s_AreaLoc.m_zoomed ? SW_SHOWMAXIMIZED : s_AreaLoc.m_iconic ? SW_SHOWMINIMIZED : SW_SHOWNORMAL);
	BringWindowToTop(g_ShlGlobals->m_window);
	ShowWindow(g_PetzApp.m_window, SW_HIDE);
}

void DownloadArea::AdjustNormalOrigin() const
{
	Area::AdjustNormalOrigin(s_AreaLoc);
}

void DownloadArea::RealExitArea()
{
	XSoundStopAll();
	Area::RealExitArea();
}

DxSHandle DownloadArea::PlaySoundIndex(int index, bool loop, int volume, int pan, int pitch) const
{
	XSoundFX effects;
	effects.m_loop = loop;
	effects.m_volume = volume;
	effects.m_pan = pan;
	effects.m_pitch = pitch;
	return ((DownloadArea *)this)->XSoundPlay(index, effects, 0);
}

DxSHandle DownloadArea::PlaySoundIndexMaybe(int index, bool loop, int volume, int pan, int pitch) const
{
	if (g_ShlGlobals->m_381)
		return PlaySoundIndex(index, loop, volume, pan, pitch);
	return DxSHandle();
}

PetSprite *DownloadArea::CreateHostCharacter(char *name, short breed, char *lnz, char *banner, char *, bool flag, short breed2,
	char *lnz2, char *banner2, char *, bool flag2)
{
	LoadInfo info;
	char file[0x100];
	char bannerFile[0x100];
	strcpy(file, name);
	strcpy(bannerFile, name);
	pfvector<AlpoSprite *, const char *> pets;
	if (g_ShlGlobals->m_noHosts)
		return 0;
	GetAlpoList(pets, PetzMatch(eMatchAll), 0);
	if (pets.GetSize() > 0 && pets.GetSize() > 2)
		return 0;
	if (Rand(100) < 85 || Rand(100) < 85)
		return 0;
	bool isFemale;
	if (g_ShlGlobals->m_runMode == 1 || g_ShlGlobals->m_runMode == 2 && Rand(100) < 50) {
		info = DownloadInfo::GetBreedClassLoadInfo(breed);
		strcat(file, lnz);
		strcat(bannerFile, banner);
		isFemale = flag;
	} else {
		info = DownloadInfo::GetBreedClassLoadInfo(breed2);
		strcat(file, lnz2);
		strcat(bannerFile, banner2);
		isFemale = flag2;
	}
	info.m_id = GetNewSessionID(3000);
	info.m_guid.MakeGUID();
	PetSprite *pet;
	try {
		pet = dynamic_cast<PetSprite *>(XDownload::DLLNew((ELoadType)0, info.m_displayName, 0));
		if (pet) {
			pet->m_petzInfo->m_biorhythms[8].SetVal(100);
			pet->m_internals.m_000c = 0;
			pet->m_internals.m_isHostChar = true;
			pet->InitBreedSprite(info, file, true, isFemale);
			GetBannerDataFromFile(bannerFile, pet->m_banners);
			pet->m_goalManager->SetGoalProcessing(false);
			pet->m_internals.m_isBehindPetDoor = false;
			pet->m_loadInfo.m_flags |= 0x200;
			pet->m_nextBallState.m_isClipped = false;
			pet->m_recentFlags.m_03 = true;
			pet->m_fudgers[17].SetIsAimOff(true);
			pet->m_fudgers[17].SetFudgerNow(0);
			pet->m_fudgers[18].SetIsAimOff(true);
			pet->m_fudgers[18].SetFudgerNow(0);
			pet->m_petzInfo->m_biorhythms[8].SetVal(100);
			g_Oberon.MoveAlpoToHere(*pet, -1);
			pet->SwitchToNewEnvironment();
			pet->m_goalManager->StartProcessing();
			s_BEvent = pet->m_banners[Rand(pet->m_banners.GetSize())];
			if (g_DlgGlobals->m_24)
				PostMessage(g_DlgGlobals->m_24, 0x85d, 0x84a50000, 0);
		}
	} catch (ErrorType) {
		throw;
	}
	return pet;
}

TransitionArea::TransitionArea()
{
	m_isFirst = true;
}

TransitionArea::~TransitionArea()
{
}

void TransitionArea::RealInitArea()
{
	char tag[256] = "";
	char path[MAX_PATH] = "";
	GetResourceTag(tag, sizeof(tag));
	sprintf(path, "%s%s\\Sounds_Area_%s%s", "\\Art\\Sprites\\Area\\", tag, tag, ".txt");
	XSoundInit(path);
	if (!(s_AreaLoc.m_rect.left < s_AreaLoc.m_rect.right && s_AreaLoc.m_rect.top < s_AreaLoc.m_rect.bottom)) {
		long width = INT_MAX, height = INT_MAX;
		GetMaxWindowSize(width, height);
		s_AreaLoc.m_rect.Set(0, 0, width, height);
		LoadAreaLoc(c_DownloadArea_AreaRectKey, s_AreaLoc);
	}
	g_Oberon.AddArea(*this);
	InitHost((EOpen)3, false, 0);
	SetAdjRegion();
}

void TransitionArea::RunUpdate()
{
	Host::RunUpdate();
	if (++m_rounds > m_end) {
		char name[0x100];
		strcpy(name, g_Oberon.m_0004->m_loadInfo.m_baseName);
		name[strlen(name) - strlen("Trn")] = 0;
		g_Oberon.SetHere(name);
	}
}

void TransitionArea::RealGoToArea()
{
	g_ShlGlobals->m_shellMode = GetShlMode();
	m_rounds = 0;
	if (m_isFirst) {
		m_isFirst = false;
		m_end = m_firstTime;
	} else
		m_end = m_time;
	s_WMWinPosNoUpdate = true;
	g_DlgGlobals->m_30 = true;
	if (g_DlgGlobals && g_DlgGlobals->m_24 && IsWindow(g_DlgGlobals->m_24) && g_DlgGlobals->m_28)
		ShowWindow(g_DlgGlobals->m_24, SW_HIDE);
	LoadBackground();
	g_Oberon.MoveAlpoToHost(*g_CursorSprite, *this, -1);
	MoveMyWindow(g_ShlGlobals && g_ShlGlobals->m_2c);
	if (GetShowWind())
		ShowMyWindow();
	InitTempAlpo();
	g_Oberon.FixSpritesOffscreen();
	FixZOrder(true);
	s_WMWinPosNoUpdate = false;
}

void TransitionArea::RealExitArea()
{
	pfvector<AlpoSprite *, const char *> sprites;	// not used
	KillTempAlpo();
	if (g_Hart)
		g_Oberon.MoveAlpoToCrib(*g_Hart);
}
