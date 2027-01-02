// The king of the sprites: makes the scenes and the things that are always there, moves from scene to scene and runs
// one picture (`Oberon`).
#include "PetzCommon.h"
#include "CDataFile.h"
#include "ShlGlobals.h"
#include "PetzApp.h"
#include "WinMenu.h"
#include "XStage.h"
#include "LoadInfo.h"
#include "DownloadInfo.h"
#include "Area_Download.h"
#include "Area_Fullscreen.h"
#include "Traits.h"
#include "Affinity.h"
#include "Area_Playpen.h"
#include "Area_ScreenSaver.h"
#include "BannerSprite.h"
#include "CursorSprite.h"
#include "MiceMatch.h"
#include "MouseSprite.h"
#include "PetzMatch.h"
#include "Sprite_Adpt.h"
#include "Sprite_Case.h"
#include "Sprite_Hart.h"
#include "Sprite_Util.h"
#include "Personality.h"
#include "Oberon.h"

short GetNewSessionID(short id);
bool ThisPetIsStillHere(short id);

extern Area *g_PlaysceneEditor;

static const char c_Oberon_AreaKey[] = "Oberon's Area";

Oberon g_Oberon;

// A scene that is never shown: everything that is somewhere but not in the scene lies in it.
class Area_Crib : public Area {
public:
	virtual void LoadToyz() {}
	virtual void SaveToyz(bool) {}
	virtual void AdjustNormalOrigin() const {}
	virtual void RealInitArea() { strcpy(m_loadInfo.m_baseName, "Crib"); Area::RealInitArea(); }
	virtual bool GetPetzMenuEnabled() const { return false; }
	virtual void RealGoToArea() {}
	virtual void RealExitArea() {}
};

Oberon::Oberon()
{
	m_0004 = 0;
	m_0014 = 0;
	m_0024 = 0;
	m_0034.SetNull();
	m_sprites.SetNull();
	m_0058.SetNull();
	g_Case = 0;
}

Oberon::~Oberon()
{
}

void Oberon::InitOberon()
{
	char name[0x100] = "Family Room";
	(new Area_Crib)->InitArea();
	g_Case = new Sprite_Case;
	g_Case->InitCase(GetNewSessionID(1000));
	g_Hart = new Sprite_Hart;
	g_Hart->InitHart(GetNewSessionID(1000));
	g_CursorSprite = new CursorSprite;
	g_CursorSprite->InitCursorSprite(GetNewSessionID(1000));
	g_BannerSprite = new BannerSprite;
	g_BannerSprite->InitBannerSprite(GetNewSessionID(1000));
	g_EmptySprite = new Sprite_Util;
	g_EmptySprite->InitUtil(GetNewSessionID(1000), "Empty");
	Area *familyRoom = NewArea("\\Resource\\Area\\Family Room.env");
	NewArea("\\Resource\\Area\\Adoption Center.env");
	NewArea("\\Resource\\Area\\Clothes Closet.env");
	NewArea("\\Resource\\Area\\Toy Closet.env");
	g_PlaysceneEditor = NewArea("\\Resource\\Area\\Editor.env");
	(new Area_ScreenSaver)->InitArea();
	(new Area_Fullscreen)->InitArea();
	(new Area_Playpen)->InitArea();
	LoadArea();
	WinMenu::s_Self->BuildGotoMenu();
	g_DataFile.GetInstCString(c_Oberon_AreaKey, name, sizeof(name), false);
	Area *area = GetArea(name);
	if (area) {
		try {
			m_0004 = area;
			m_0014 = area;
			area->GoToArea();
		} catch (...) {
			XApex::ClearError();
			m_0004 = familyRoom;
			m_0014 = familyRoom;
			familyRoom->GoToArea();
		}
	} else {
		m_0004 = familyRoom;
		m_0014 = familyRoom;
		familyRoom->GoToArea();
	}
}

void Oberon::KillOberon()
{
	if (m_0004) {
		char name[0x100];
		m_0004->ExitArea();
		sprintf(name, m_0004->m_loadInfo.m_baseName);
		if (strcmp(name, "Screen Saver"))
			g_DataFile.SetInstCString(c_Oberon_AreaKey, name);
	}
	m_0034.DeletePointers();
	m_0034.SetNull();
}

Area &Oberon::AddArea(Area &area)
{
	for (int i = 0; i < m_0034.GetSize(); i++)
		if (m_0034[i] == &area)
			return area;
	m_0034.Append(&area);
	return area;
}

Area &Oberon::RemArea(Area &area)
{
	for (int i = 0; i < m_0034.GetSize(); i++) {
		if (m_0034[i] == &area) {
			m_0034.Remove(i);
			break;
		}
	}
	return area;
}

Area &Oberon::RemArea(const char *name)
{
	return RemArea(*GetArea(name));
}

// Goes to another scene if one was asked for. Whether nothing is to be drawn now.
bool Oberon::RunTransitions()
{
	if (m_0014 && m_0014 != m_0004) {
		m_0004->ExitArea();
		FixShouldIBeDeleted();
		m_0024 = m_0004;
		m_0004 = m_0014;
		m_0004->GoToArea();
		FixShouldIBeDeleted();
		return true;
	}
	return g_ShlGlobals->m_29 ? true : false;
}

void Oberon::SetZOrdinals()
{
	if (m_0004 == 0)
		return;
	pfvector<AlpoSprite *, const char *> sprites;
	GetAlpoList(sprites, 2);
	for (int i = 0; i < sprites.GetSize(); i++)
		sprites[i]->SetZOrdinal(i);
}

// one picture
void Oberon::Run()
{
	SetZOrdinals();
	m_0004->RunClicks();
	m_0004->RunAlways();
	m_0004->RunUpdate();
	m_0004->FixZOrder(false);
	GetAlpoList(m_0058, 0x10);
	g_Stage->DrawSprites(m_0058);
	AlpoSprite::s_UserStop = 0;
	FixShouldIBeDeleted();
	FixUglyAlpoUserGrab();
}

AlpoSprite &Oberon::AddAlpo(AlpoSprite &sprite)
{
	sprite.m_isFullyInitialized = true;
	Area *crib = GetArea("Crib");
	MoveAlpoToHost(sprite, *crib, -1);
	for (int i = 0; i < m_sprites.GetSize(); i++)
		if (m_sprites[i] == &sprite)
			return sprite;
	m_sprites.Append(&sprite);
	return sprite;
}

AlpoSprite &Oberon::RemAlpo(AlpoSprite &sprite)
{
	if (sprite.m_host)
		sprite.m_host->RemAlpo(sprite);
	for (int i = 0; i < m_sprites.GetSize(); i++)
		if (m_sprites[i] == &sprite)
			m_sprites.Remove(i);
	return sprite;
}

AlpoSprite &Oberon::MoveAlpoToHere(AlpoSprite &sprite, int order) const
{
	if (sprite.m_host)
		sprite.m_host->RemAlpo(sprite);
	m_0004->AddAlpo(sprite, order);
	((Oberon *)this)->SetZOrdinals();
	return sprite;
}

AlpoSprite &Oberon::MoveAlpoToHost(AlpoSprite &sprite, Host &host, int order) const
{
	if (sprite.m_host)
		sprite.m_host->RemAlpo(sprite);
	host.AddAlpo(sprite, order);
	((Oberon *)this)->SetZOrdinals();
	return sprite;
}

void Oberon::MoveCase()
{
	MoveAlpoToHere(*g_Case, -1);
	g_Case->AreaMoveCode();
}

// Deletes the sprites that are to go, and with a pet the one that hangs on it.
void Oberon::FixShouldIBeDeleted()
{
	pfvector<XTSmartPtr<AlpoSprite *>, const char *> sprites;
	for (int i = 0; i < m_sprites.GetSize(); i++) {
		if (m_sprites[i]->GetShouldIBeDeleted()) {
			if (m_sprites[i]->GetIsPetz()) {
				PetSprite *pet = (PetSprite *)m_sprites[i];
				if (pet->m_internals.m_dependentID != -1) {
					PetSprite *other = g_Oberon.FindPet(pet->m_internals.m_dependentID);
					if (!other->GetShouldIBeDeleted())
						sprites.Append(other);
				}
			}
			sprites.Append(m_sprites[i]);
		}
	}
	for (i = 0; i < sprites.GetSize(); i++)
		delete (AlpoSprite *)sprites[i];
	if (XLibraryList::s_DLLsToFree.GetSize() > 0)
		XLibraryList::s_FreeDLLs();
}

// Lets go of a thing that is held although no button is down.
void Oberon::FixUglyAlpoUserGrab()
{
	if (!g_ShlGlobals->m_2da[0] && !g_ShlGlobals->m_2d0[0] && AlpoSprite::s_UserGrab) {
		cprintf(2, "####    ####    ####    ####    ####    ####    ####    ####");
		cprintf(2, "    ####    ####    ####    ####    ####    ####    ####    ");
		cprintf(2, "                                                            ");
		cprintf(2, "    For some reason something thought it was being held!    ");
		cprintf(2, "                                                            ");
		cprintf(2, "    ####    ####    ####    ####    ####    ####    ####    ");
		cprintf(2, "####    ####    ####    ####    ####    ####    ####    ####");
		AlpoSprite::s_UserGrab->SetGrabbing(0, 0);
		AlpoSprite::s_UserGrab = 0;
	}
}

void Oberon::FixSpritesOffscreen()
{
	pfvector_unsafe<AlpoSprite *> sprites(m_0058.GetSize());
	GetAlpoList(sprites, 0x10);
	for (int i = 0; i < sprites.GetSize(); i++)
		sprites[i]->ClipToPlaypen();
}

// Guessed: an inline function more is shown by the call of Set.
inline void SetPlace(CShlGlobals &globals, const RECT &place)
{
	XTRect<int, long> rect;
	rect.Set(place.left, place.top, place.right, place.bottom);
	globals.m_place = rect;
}
// Guessed name: the place without the bar of Windows may have changed.
inline void GetWorkArea(CShlGlobals &globals)
{
	RECT place;
	SystemParametersInfo(SPI_GETWORKAREA, 0, &place, 0);
	SetPlace(globals, place);
}

int Oberon::HandleWindozMessage(HWND window, unsigned int message, unsigned int wParam, long lParam, long &result)
{
	switch (message) {
	case WM_COMMAND: {
		int id = LOWORD(wParam);
		if (id >= 3000 && id <= 3999) {
			if (IsHere("Adoption Center")) {
				g_Adpt->LoadPetz(id, true, true);
				return 1;
			}
			if (ThisPetIsStillHere(id))
				g_Case->LoadPetz(id, true, true, true);
			return 1;
		}
		break;
	}
	case WM_GETMINMAXINFO: {
		cprintf(4, "Handling WM_GETMINMAXINFO in Oberon");
		GetWorkArea(*g_ShlGlobals);
		MINMAXINFO *info = (MINMAXINFO *)lParam;
		if (info->ptMaxPosition.x < 0)
			info->ptMaxPosition.x = 0;
		if (info->ptMaxPosition.y < 0)
			info->ptMaxPosition.y = 0;
		if (m_0004) {
			m_0004->GetMinWindowSize(info->ptMinTrackSize.x, info->ptMinTrackSize.y);
			m_0004->GetMaxWindowSize(info->ptMaxTrackSize.x, info->ptMaxTrackSize.y);
			m_0004->GetMaxWindowSize(info->ptMaxSize.x, info->ptMaxSize.y);
			m_0004->AdjustMaximizedOrigin(info->ptMaxPosition.x, info->ptMaxPosition.y, info->ptMaxSize.x, info->ptMaxSize.y);
		}
		return 1;
	}
	}
	for (int i = 0; i < m_0034.GetSize(); i++)
		if (m_0034[i] && m_0034[i]->HandleWindozMessage(window, message, wParam, lParam, result))
			return 1;
	return 0;
}

HBITMAP__ *Oberon::LoadAreaIcon(const char *name) const
{
	Area *area = GetArea(name);
	if (area)
		return area->LoadAreaIcon(name);
	return GetArea("Crib")->LoadAreaIcon(name);
}

// the scenes that came later: out of files of their own and made by the player
// guessed name; that it is a function of its own is shown by LoadArea and NewArea
inline DownloadArea *NewDownloadArea(const char *file)
{
	return dynamic_cast<DownloadArea *>(XDownload::DLLNew((ELoadType)4, file, 0));
}

void Oberon::LoadArea()
{
	for (int i = 0; i < DownloadInfo::s_DownloadedArea.GetSize(); i++) {
		const LoadInfo &info = DownloadInfo::s_DownloadedArea[i];
		if (!GetArea(info.m_baseName))
			NewDownloadArea(info.m_displayName);
	}
	for (i = 0; i < DownloadInfo::s_DownloadedUserArea.m_files.GetSize(); i++) {
		mystring name = DownloadInfo::s_DownloadedUserArea.GetUserAreaName(i);
		if (!g_Oberon.GetArea(name))
			g_PlaysceneEditor->CreateSiblingArea(name);
	}
}

Area *Oberon::SetHere(const char *name)
{
	m_0014 = GetArea(name);
	return m_0014;
}

void Oberon::PickArea(XTPoint<int> at)
{
	XTPoint<int> point = at;
	WinMenu::s_Self->SetGotoMenuEnableState();
	ClientToScreen(g_ShlGlobals->m_window, (POINT *)&point);
	HMENU popup = WinMenu::s_Self->m_gotoMenu;
	ShellRequest request(9);
	g_ShlGlobals->m_48c = point;
	g_ShlGlobals->m_494 = false;
	request.m_4 = (int)popup;
	g_PetzApp.m_commands.Push(request);
}

Area *Oberon::NewArea(const char *file)
{
	DownloadArea *area = dynamic_cast<DownloadArea *>(XDownload::DLLNew((ELoadType)4, file, 0));
	if (!area) {
#line 720
		SafeStringCopy(XApex::theirErrorParamString1, file, 0x3ff); PETZ_THROW(6);
	}
	return area;
}

Area *Oberon::GetArea(const char *name) const
{
	for (int i = 0; i < m_0034.GetSize(); i++)
		if (m_0034[i] && !strcmp(name, m_0034[i]->m_loadInfo.m_baseName))
			return m_0034[i];
	return 0;
}

// writes down what is in a host and in the hosts in it
Host &Oberon::SeeHost(Host &host) const
{
	pfvector<XTSmartPtr<AlpoSprite *>, const char *> sprites;
	cprintf(2, "\n%sHost %s:", host.GetHostTabs(), host.GetHostName());
	host.GetHostList(sprites, 0);
	for (int i = 0; i < sprites.GetSize(); i++) {
		cprintf(2, "%sHost %s contains %s", host.GetHostTabs(), host.GetHostName(), sprites[i]->m_loadInfo.m_file);
		if (sprites[i]->IsHost()) {
			Host::s_HostNest++;
			SeeHost(*sprites[i]);
			Host::s_HostNest--;
		}
	}
	cprintf(2, "%sHost %s complete!\n", host.GetHostTabs(), host.GetHostName());
	return host;
}

// guessed: that it is a function of its own is shown by the calls in place
inline int GetMiceList(pfvector<AlpoSprite *, const char *> &list)
{
	return MiceMatch(eMatchAll).ScreenList(g_Oberon.m_sprites, list, false);
}

void PushEventToAllPetz(EventName event, AlpoSprite *first, AlpoSprite *second, AlpoSprite *except)
{
	pfvector<AlpoSprite *, const char *> sprites;
	if (event == 11) {
		GetMiceList(sprites);
		for (int i = 0; i < sprites.GetSize(); i++)
			if (sprites[i] != except)
				((MouseSprite *)sprites[i])->HandleSpriteDestroyed(first);
		sprites.SetNull();
	}
	PetzMatch(eMatchAll).ScreenList(g_Oberon.m_sprites, sprites, false);
	for (int i = 0; i < sprites.GetSize(); i++)
		if (sprites[i] != except)
			((PetSprite *)sprites[i])->PushEvent(event, first, second);
}
