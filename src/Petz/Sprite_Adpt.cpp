// The centre where pets are adopted (`Sprite_Adpt`): two pets are taken out of the menu, looked at and adopted.
#include "PetzCommon.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "XStruct.h"
#include "Sprites.h"
#include "Affinity.h"
#include "ShlGlobals.h"
#include "DlgGlobals.h"
#include "SSvGlobals.h"
#include "Area.h"
#include "ClothingInfo.h"
#include "CommentInfo.h"
#include "DirSpyTask.h"
#include "DownloadInfo.h"
#include "DxSound.h"
#include "Filmstrip.h"
#include "LoadInfo.h"
#include "Oberon.h"
#include "Personality.h"
#include "PetzApp.h"
#include "PetzIcons.h"
#include "PetzInfo.h"
#include "PetzMatch.h"
#include "Sprite_Adpt.h"
#include "Sprite_Door.h"
#include "VeterinaryInfo.h"
#include "VoiceRec.h"
#include "WarnErr.h"
#include "XDib.h"
#include "XDrawPort.h"
#include "XLibraryList.h"
#include "XMemory.h"

short GetNewSessionID(short id);
bool DoNameAndAdoptPetDialog(LoadInfo *info, PetzInfo *petzInfo, bool &flag);

XTSmartPtr<Sprite_Adpt *> g_Adpt;

static const char *c_AdptButtCmnt[4] = { "ButtA", "ButtB", "ButtC", "ButtD" };
static const char *c_AdptIconCmnt[2] = { "IconA", "IconB" };

// guessed: the folder that a library names for its pictures
static inline void LoadFolder(HINSTANCE library, char *name, int size)
{
	if (LoadString(library, 1002, name, size) <= 0)
		name[0] = 0;
	else if (name)
		strcat(name, "\\");
}

Sprite_Adpt::Sprite_Adpt()
{
	m_clipable = false;
	m_grabable = false;
	m_photable = false;
	m_physical = false;
	m_saveable = false;
	int i;
	for (i = 0; i < 4; i++) {
		m_buttons[i].SetNull();
		m_frames[i] = 0;
		m_pressed[i] = 0;
		m_isOutside[i] = false;
	}
	for (i = 0; i < 2; i++) {
		m_icons[i].SetNull();
		m_pets[i] = 0;
	}
	m_3d10 = 0;
	m_3d14 = 0;
	m_3d18 = 0;
	m_3d1c = 0;
	m_place = -1;
	m_door = 0;
	m_bitmaps = 0;
}

Sprite_Adpt::~Sprite_Adpt()
{
	KillPetzBMPs();
	SafeDelete(m_3d10);
	SafeDelete(m_3d14);
	SafeDelete(m_3d18);
	SafeDelete(m_3d1c);
}

void Sprite_Adpt::InitAdpt(short id)
{
	InitAlpoSprite(LoadInfo(id, "Adpt"), (EType)4);
	m_3b70 = -40000;
	m_3b7c = true;
	SetAdjValue((EAdj)6, 9);
	SetAdjValue((EAdj)7, 12);
	SetAdjValue((EAdj)8, 100);
	SetAdjValue((EAdj)9, 100);
	SetAdjValue((EAdj)10, 100);
	m_filmstrip = new Filmstrip(m_libraries);
	m_filmstrip->LoadFilmstrip("\\Art\\Sprites\\Adpt\\Adpt.flm");
	switch (g_ShlGlobals->m_runMode) {
	case 2:
		m_filmstrip->SetIndex(2);
		SetDrawRect(m_filmstrip->GetBounds((short)2));
		break;
	case 1:
		m_filmstrip->SetIndex(1);
		SetDrawRect(m_filmstrip->GetBounds((short)1));
		break;
	case 0:
		m_filmstrip->SetIndex(0);
		SetDrawRect(m_filmstrip->GetBounds((short)0));
		break;
	}
	m_3d10 = new Filmstrip(m_libraries);
	m_3d10->LoadFilmstrip("\\Art\\Sprites\\Adpt\\AdptIcon_CatF.flm");
	m_3d14 = new Filmstrip(m_libraries);
	m_3d14->LoadFilmstrip("\\Art\\Sprites\\Adpt\\AdptIcon_CatM.flm");
	m_3d18 = new Filmstrip(m_libraries);
	m_3d18->LoadFilmstrip("\\Art\\Sprites\\Adpt\\AdptIcon_DogF.flm");
	m_3d1c = new Filmstrip(m_libraries);
	m_3d1c->LoadFilmstrip("\\Art\\Sprites\\Adpt\\AdptIcon_DogM.flm");
	XSoundInit("\\Art\\Sprites\\Adpt\\Sounds_Adpt.txt");
	g_Oberon.AddAlpo(*this);
	InitHost((EOpen)2, true, 1);
	m_door = new Sprite_Door;
	m_door->InitDoor(GetNewSessionID(id), "Adpt");
	g_Oberon.MoveAlpoToHost(*m_door, *this, 0);
	FixRects(false);
}

void Sprite_Adpt::RunClicks()
{
	int i;
	AlpoSprite::RunClicks();
	if (!s_UserGrab && (!s_UserStop || s_UserStop == this)) {
		XTPoint<int> mouse = g_ShlGlobals->m_mouse[0];
		if (g_ShlGlobals->m_2da[0] && !g_ShlGlobals->m_2da[1]) {
			for (i = 0; i < 4; i++) {
				if (m_buttons[i].Contains(mouse)) {
					g_ShlGlobals->m_49c = 10;
					m_pressed[i]++;
					m_frames[i]++;
					SetDirty(m_buttons[i], true);
				} else if (m_pressed[i] == 1) {
					m_pressed[i]--;
					if (m_isOutside[i])
						m_isOutside[i] = false;
					else {
						m_frames[i]--;
						SetDirty(m_buttons[i], true);
					}
				}
			}
		}
		if (!g_ShlGlobals->m_2da[0] && g_ShlGlobals->m_2da[1]) {
			for (i = 0; i < 4; i++) {
				if (m_pressed[i] == 1) {
					if (m_buttons[i].Contains(mouse))
						m_pressed[i]++;
					else
						m_pressed[i]--;
					if (m_isOutside[i])
						m_isOutside[i] = false;
					else {
						m_frames[i]--;
						SetDirty(m_buttons[i], true);
					}
				}
			}
		}
		for (i = 0; i < 4; i++) {
			if (m_pressed[i] == 1) {
				if (m_buttons[i].Contains(mouse)) {
					if (m_isOutside[i]) {
						m_isOutside[i] = false;
						m_frames[i]++;
						SetDirty(m_buttons[i], true);
					}
				} else if (!m_isOutside[i]) {
					m_isOutside[i] = true;
					m_frames[i]--;
					SetDirty(m_buttons[i], true);
				}
			}
		}
		if (g_DlgGlobals->m_60) {
			g_DlgGlobals->m_60 = false;
			m_pressed[2] = 2;
		}
		for (i = 0; i < 4; i++) {
			if (m_pressed[i] == 2) {
				m_pressed[i] = 0;
				switch (i) {
				case 0:
				case 1:
					if (m_pets[i])
						WarnErr::WarningMessageWithShutoff((ErrorType)0x13, 0x1586, 0x1589, &g_DlgGlobals->m_warnUsedNametag, 0, 0, 0, 0);
					else
						PickPetz(i);
					PlaySoundIndex(0, false, 100, 0, 0);
					break;
				case 2:
					for (i = 0; i < 2; i++)
						if (m_pets[i] && !m_pets[i]->m_internals.m_isBehindPetDoor)
							break;
					if (i == 2) {
						PlaySoundIndex(0, false, 100, 0, 0);
						WarnErr::WarningMessage((ErrorType)0x14, 0x1587, 0x1589, WARNERR_DEFAULT_STYLE, true);
					} else
						g_PetzApp.m_commands.Push(ShellRequest(4));
					break;
				case 3: {
					XTPoint<int> p;
					p.x = m_buttons[3].right;
					p.y = m_buttons[3].top;
					g_Oberon.PickArea(p);
					PlaySoundIndex(0, false, 100, 0, 0);
					break;
				}
				}
			}
		}
	} else {
		for (i = 0; i < 4; i++) {
			if (m_pressed[i] == 1) {
				m_pressed[i] = 0;
				if (m_isOutside[i])
					m_isOutside[i] = false;
				else
					m_frames[i]--;
				SetDirty(m_buttons[i], true);
			}
		}
	}
}

void Sprite_Adpt::RunUpdate()
{
	AlpoSprite::RunUpdate();
	m_door->RunUpdate();
	FixRects(false);
}

void Sprite_Adpt::FixRects(bool force)
{
	int i;
	if (!GetMoved() && !force)
		return;
	SetMoved(false);
	XTPoint<int> offset = GetDrawRect().GetTL() - m_filmstrip->GetBounds(m_filmstrip->GetIndex()).GetTL();
	for (i = 0; i < 4; i++) {
		m_buttons[i] = m_filmstrip->GetBounds(GetButtIndex(i));
		m_buttons[i] += offset;
	}
	for (i = 0; i < 2; i++) {
		m_icons[i] = m_filmstrip->GetBounds(GetIconIndex(i));
		m_icons[i] += offset;
	}
	XTRect<int, long> rect;
	rect = m_door->m_filmstrip->GetBounds(m_door->m_filmstrip->GetIndex());
	rect += offset;
	m_door->SetDrawRect(rect);
	m_door->FixRects(false);
}

void Sprite_Adpt::AreaGoToCode()
{
	m_door->SetDone();
	FixRects(true);
}

bool Sprite_Adpt::PickLoadPetz()
{
	for (int i = 0; i < 2; i++) {
		if (!m_pets[i]) {
			m_place = i;
			return true;
		}
	}
	return false;
}

void Sprite_Adpt::PickPetz(int place)
{
	m_place = place;
	HMENU menu = g_ShlGlobals->NewPopupMenu();
	MENUITEMINFO item;
	memset(&item, 0, sizeof(item));
	if (DirSpyTask::g_MonitorDogDir)
		DirSpyTask::g_MonitorDogDir->Lock();
	if (DirSpyTask::g_MonitorCatDir)
		DirSpyTask::g_MonitorCatDir->Lock();
	for (int i = 0; i < DownloadInfo::s_DownloadedPetz.GetSize(); i++) {
		item.cbSize = sizeof(item);
		item.fMask = MIIM_STATE | MIIM_ID | MIIM_CHECKMARKS | MIIM_TYPE;
		item.fType = MFT_STRING;
		item.fState = MFS_ENABLED;
		item.wID = 3000 + i;
		item.hSubMenu = 0;
		item.hbmpChecked = m_bitmaps[i];
		item.hbmpUnchecked = PetzIcons::s_Self.GetIcon(DownloadInfo::s_DownloadedPetz[i]);
		item.dwItemData = 0;
		item.dwTypeData = DownloadInfo::s_DownloadedPetz[i].m_name;
		item.cch = strlen(item.dwTypeData);
		InsertMenuItem(menu, i, TRUE, &item);
	}
	XTPoint<int> at;
	int button = m_place ? 1 : 0;
	at.x = m_buttons[button].right;
	at.y = m_buttons[button].top;
	ClientToScreen(g_ShlGlobals->m_window, (POINT *)&at);
	HMENU popup = g_ShlGlobals->m_popupMenu;
	ShellRequest request(9);
	g_ShlGlobals->m_48c = at;
	g_ShlGlobals->m_494 = true;
	request.m_4 = (int)popup;
	g_PetzApp.m_commands.Push(request);
}

bool Sprite_Adpt::LoadPetz(int id, bool isNew, bool tell)
{
	LoadInfo info;
	SetDirty(true);
	g_ShlGlobals->m_368 = (Rand(30) + 15) * 14;
	g_ShlGlobals->m_364 = g_ShlGlobals->m_360;
	if (DirSpyTask::g_MonitorDogDir)
		DirSpyTask::g_MonitorDogDir->Lock();
	if (DirSpyTask::g_MonitorCatDir)
		DirSpyTask::g_MonitorCatDir->Lock();
	info = DownloadInfo::s_DownloadedPetz[id - 3000];
	info.m_id = GetNewSessionID(3000);
	info.m_guid.MakeGUID();
	if (DirSpyTask::g_MonitorDogDir)
		DirSpyTask::g_MonitorDogDir->Unlock(false);
	if (DirSpyTask::g_MonitorCatDir)
		DirSpyTask::g_MonitorCatDir->Unlock(false);
	m_pets[m_place] = dynamic_cast<PetSprite *>(XDownload::DLLNew((ELoadType)0, info.m_displayName, info.m_count));
	if (m_pets[m_place]) {
		m_pets[m_place]->InitBreedSprite(info, !isNew);
		m_pets[m_place]->m_loadInfo.m_flags |= 0x200;
		if (isNew)
			m_pets[m_place]->PushLayeredUAction((UAction)0x265, 1, 2);
		m_place = -1;
		return true;
	}
	if (isNew && tell) {
		char path[256];
		sprintf(path, "%s%s or %sX%s", g_ShlGlobals->m_rootPath, info.m_displayName, info.m_baseName, info.m_type == 1 ? ".dog" : ".cat");
		WarnErr::WarningMessageString2((ErrorType)(info.m_flags & 1 ? 0x2d : 0x2e), path, info.m_file, 0x159a, 0x159b, WARNERR_DEFAULT_STYLE, true);
	}
	m_place = -1;
	return false;
}

void Sprite_Adpt::KillPetz()
{
	for (int i = 0; i < 2; i++) {
		if (m_pets[i]) {
			m_pets[i]->SetShouldIBeDeleted(true);
			m_pets[i] = 0;
		}
	}
}

void Sprite_Adpt::GetIconList(pfvector<XTSmartPtr<AlpoSprite *>, const char *> &list) const
{
	pfvector<AlpoSprite *, const char *> pets(0);
	list.SetNull();
	list.SetN(2);
	GetAlpoList(pets, PetzMatch((EMatch)0), 2);
	for (int i = 0; i < pets.GetSize(); i++)
		list[i] = pets[i]->GetShouldIBeDeleted() ? 0 : pets[i];
}

void Sprite_Adpt::LoadPetzBMPs()
{
	char path[256] = "";
	char folder[256] = "";
	KillPetzBMPs();
	int count = DownloadInfo::s_DownloadedPetz.GetSize();
	m_bitmaps = new HBITMAP[count];
	memset(m_bitmaps, 0, count * sizeof(HBITMAP));
	for (int i = 0; i < count; i++) {
		HINSTANCE library = g_ShlGlobals->LoadAndCheckLibrary(DownloadInfo::s_DownloadedPetz[i].m_displayName, true, -1, -1);
		if (library) {
			XLibraryList *libraries = new XLibraryListSmall(library, 0);
			const char *kind = DownloadInfo::s_DownloadedPetz[i].m_type == 1 ? "\\PtzFiles\\Dog\\" : "\\PtzFiles\\Cat\\";
			LoadFolder(library, folder, 255);
			sprintf(path, "%s%s%s.bmp", kind, folder, DownloadInfo::s_DownloadedPetz[i].m_file);
			XMemory *dib = XOpenDIB(path, libraries, true);
			XRemapDibColor(dib, 0xfd, 0xf3);
			m_bitmaps[i] = XBitmapFromDib(dib, XDrawPort::theirPalette);
			SafeDelete(dib);
			SafeDelete(libraries);
		}
	}
}

void Sprite_Adpt::KillPetzBMPs()
{
	if (m_bitmaps) {
		for (int i = 0; i < DownloadInfo::s_DownloadedPetz.GetSize(); i++)
			if (m_bitmaps[i])
				DeleteObject(m_bitmaps[i]);
		SafeDeleteVector(m_bitmaps);
	}
}

// Guessed names; that there are two such functions is shown by RunAdoptCertificate, which matches only with both.
static inline bool HasFlag8(const LoadInfo &info) { return (info.m_flags & 8) != 0; }
static inline PetzInfo *GetPetzInfo(PetSprite *pet) { return pet->m_petzInfo; }

void Sprite_Adpt::RunAdoptCertificate()
{
	LoadInfo info;
	bool isAdopted = false;
	bool flag = false;
	bool isLeft[2];
	int i;
	for (i = 0; i < 2; i++) {
		isLeft[i] = true;
		if (m_pets[i] && !m_pets[i]->m_internals.m_isBehindPetDoor) {
			info = m_pets[i]->m_loadInfo;
			if (DoNameAndAdoptPetDialog(&info, m_pets[i]->m_petzInfo, flag)) {
				isLeft[i] = false;
				isAdopted = true;
				strcpy(m_pets[i]->m_loadInfo.m_file, info.m_file);
				m_pets[i]->CreateHeadShot((ColorTypes)0xf3);
				m_pets[i]->m_petzInfo->m_isDependent = false;
				LARGE_INTEGER counter;
				QueryPerformanceCounter(&counter);
				m_pets[i]->m_petzInfo->m_9bc = counter.LowPart;
				m_pets[i]->m_petzInfo->m_5bba4->SetAdopted(XTimestamp());
				m_pets[i]->m_petzInfo->m_5bba8->AdoptText(g_ShlGlobals->m_userName, -1);
				m_pets[i]->m_petzInfo->m_biorhythms[8].SetVal(PetzInfo::GetJuvenileAge());
				if (HasFlag8(info))
					m_pets[i]->m_petzInfo->m_5bba1 = true;
				int flags = m_pets[i]->m_loadInfo.m_flags;
				if (flags & 0x200)
					m_pets[i]->m_loadInfo.m_flags = flags ^ 0x200;
				PetzInfo::s_AdoptedPetLoadInfo.Append(m_pets[i]->m_loadInfo);
				PetzInfo::s_AdoptedPetPetzInfo.Append(XTSmartPtr<PetzInfo *>(GetPetzInfo(m_pets[i])));
				if (DirSpyTask::g_MonitorPetDir)
					DirSpyTask::g_MonitorPetDir->Lock();
				PetzInfo::SaveAnAdoptedPet(PetzInfo::s_AdoptedPetLoadInfo[PetzInfo::s_AdoptedPetLoadInfo.GetSize() - 1],
					*PetzInfo::s_AdoptedPetPetzInfo[PetzInfo::s_AdoptedPetPetzInfo.GetSize() - 1], true);
				if (DirSpyTask::g_MonitorPetDir)
					DirSpyTask::g_MonitorPetDir->Unlock(true);
			}
		}
	}
	if (isAdopted) {
		for (i = 0; i < 2; i++) {
			if (m_pets[i] && isLeft[i])
				m_pets[i]->SetShouldIBeDeleted(true);
			m_pets[i] = 0;
		}
		g_Oberon.SetHere("Family Room");
		g_SSvGlobals->SetNumAdoptedPetz();
		VoiceRec::s_Self->DefinePetNameVocabulary();
	}
}

short Sprite_Adpt::GetButtIndex(int button)
{
	return m_filmstrip->GetCommentIndex(c_AdptButtCmnt[button]) + m_frames[button];
}

short Sprite_Adpt::GetIconIndex(int icon)
{
	return m_filmstrip->GetCommentIndex(c_AdptIconCmnt[icon]);
}

// Both guessed; that functions in place stand here is supported by the calls of - and += that Draw keeps, and by its
// number of source lines, which agrees with them.
static inline void ShiftX(XTRect<int, long> &rect, int x)
{
	rect.left += x;
	rect.right += x;
}

void Sprite_Adpt::Draw(XTRect<int, long> *place, XTRect<int, long> *clip, XDrawPort *port, EStackDraw stack)
{
	AlpoSprite::Draw(place, clip, port, stack);
	for (int i = 0; i < 4; i++) {
		switch (i) {
		case 0:
		case 1: {
			XTRect<int, long> rect;
			XTRect<int, long> textRect;
			char text[256];
			m_filmstrip->DrawFilmstripImage(GetButtIndex(i), port, &m_buttons[i], &m_buttons[i], 0xfd, false);
			if (m_pets[i]) {
				m_pets[i]->GetAdptIcon().DrawFilmstripImage(m_frames[i], port, &m_icons[i], &m_icons[i], 0xfd, false);
				rect = m_buttons[i];
				rect.left = m_icons[i].right;
				rect.bottom += m_frames[i];
				rect.top += m_frames[i];
				strcpy(text, m_pets[i]->m_loadInfo.m_name);
			} else {
				rect = m_buttons[i];
				XTPoint<int> move;
				rect += move.Set(m_frames[i], m_frames[i]);
				strcpy(text, "Pick A Pet");
			}
			textRect = port->GetTextRect(text, 1, 1);
			Center(textRect, rect);
			if (textRect.left < rect.left)
				ShiftX(textRect, rect.left - textRect.left);
			port->XDrawText(text, &textRect, 0xf5, -1, 1, 1, Width(rect));
			break;
		}
		case 2:
		case 3:
			m_filmstrip->DrawFilmstripImage(GetButtIndex(i), port, &m_buttons[i], &m_buttons[i], 0xfd, false);
			break;
		}
	}
	m_door->DrawStacked(port, (EStackDraw)0);
}
