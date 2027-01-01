// The texts that run through the picture (`BannerSprite`).
#include "PetzCommon.h"
#include <stdio.h>
#include <time.h>
#include "XStruct.h"
#include "Sprites.h"
#include "Affinity.h"
#include "Area.h"
#include "BannerSprite.h"
#include "DownloadInfo.h"
#include "DxSound.h"
#include "Filmstrip.h"
#include "LoadInfo.h"
#include "Oberon.h"
#include "Personality.h"
#include "ShlGlobals.h"
#include "XMemory.h"

BannerSprite *g_BannerSprite = 0;
pfvector<Banner, const char *> BannerSprite::s_BCycle;

BannerSprite::BannerSprite()
{
	m_clipable = false;
	m_grabable = false;
	m_photable = false;
	m_physical = false;
	m_saveable = false;
	m_next = 0;
	m_bannerTimer = 0;
	m_fade = 0;
	strcpy(m_banner.m_text, "");
	strcpy(m_banner.m_file, "");
	m_banner.m_kind = -1;
	m_banner.m_night = -1;
	m_banner.m_runMode = -1;
	m_banner.m_shellMode = -1;
	m_banner.m_218[0] = -1;
	m_banner.m_218[1] = -1;
	m_banner.m_218[2] = -1;
	m_banner.m_218[3] = -1;
	m_banner.m_218[4] = -1;
	m_banner.m_218[5] = -1;
	m_banner.m_218[6] = -1;
	m_banner.m_rarity = 0;
	m_banner.m_time = 0;
	m_banner.m_23c = 0;
	s_BEvent = m_banner;
	m_newPointSize = 24;
}

void BannerSprite::InitBannerSprite(short id)
{
	InitAlpoSprite(LoadInfo(id, "Banner"), (EType)4);
	GetBannerDataFromFile("\\Art\\AutoBuild\\BCycle_Global.txt", s_BCycle);
	GetBannerDataFromFile("\\Art\\AutoBuild\\BEvent_Global.txt", m_banners);
	g_Oberon.AddAlpo(*this);
}

bool BannerSprite::LoadGlobalBCycles(const LoadInfo &info, const char *name, XLibraryList *libraries)
{
	if (name && *name) {
		char file[MAX_PATH] = "\0";
		switch (info.m_type) {
		case 0:
			sprintf(file, "\\PtzFiles\\Dog\\%s\\BCycle_Cat_%s.txt", name, name);
			break;
		case 1:
			sprintf(file, "\\PtzFiles\\Dog\\%s\\BCycle_Dog_%s.txt", name, name);
			break;
		case 2:
			sprintf(file, "\\Art\\Sprites\\Toyz\\%s\\BCycle_%s.txt", name + 7, name + 7);
			break;
		}
		XMemory memory(libraries);
		bool isLoaded = false;
		if (memory.XLoadFromFile(file, "rt", 4, false) == 0) {
			memory.XLock(false, false);
			AddBannerDataToBArray((char *)memory.GetPointer(), s_BCycle);
			memory.XUnlock();
			isLoaded = true;
		}
		return isLoaded;
	}
	dprintf("# NOTE: empty class name given to BannerSprite::LoadGlobalBCycles");
	return false;
}

void BannerSprite::AddBannerDataToBArray(char *text, pfvector<Banner, const char *> &banners)
{
	char line[2048];
	Banner banner;
	int i = 0, length = 0;
	while (text[i]) {
		while (text[i] == '\n' || text[i] == '\r')
			if (!text[++i])
				return;
		line[length++] = text[i++];
		if (text[i] == '\n' || text[i] == '\r') {
			line[length] = 0;
			sscanf(line, "%[^\t]\t%[^\t]\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d", banner.m_text, banner.m_file,
				&banner.m_kind, &banner.m_night, &banner.m_runMode, &banner.m_shellMode, &banner.m_218[0], &banner.m_218[1],
				&banner.m_218[2], &banner.m_218[3], &banner.m_218[4], &banner.m_218[5], &banner.m_218[6], &banner.m_rarity,
				&banner.m_time, &banner.m_23c);
			banners.AppendAllocate() = banner;
			length = 0;
		}
	}
}

void BannerSprite::RunAlways()
{
	AlpoSprite::RunAlways();
	if (m_bannerTimer < max(1, m_banner.m_time - 28) && GetCanIShowThis(s_BEvent)) {
		SetBanner(s_BEvent);
		s_BEvent.m_kind = -1;
	}
	if (m_bannerTimer) {
		m_bannerTimer = max(0, m_bannerTimer - 1);
		if (m_fade < 4) {
			m_fade++;
			SetDirty(true);
		}
	} else {
		bool isLooking;
		int tries = 0;
		do {
			if (m_next == 0)
				for (int i = 0; i < s_BCycle.GetSize(); i++) {
					int a = Random() % s_BCycle.GetSize();
					int b = Random() % s_BCycle.GetSize();
					m_banner = s_BCycle[a];
					s_BCycle[a] = s_BCycle[b];
					s_BCycle[b] = m_banner;
				}
			isLooking = true;
			m_next = (m_next + 1) % s_BCycle.GetSize();
			if (GetCanIShowThis(s_BCycle[m_next]) && Random() % s_BCycle[m_next].m_rarity == 0) {
				SetBanner(s_BCycle[m_next]);
				isLooking = false;
			}
			if (tries > s_BCycle.GetSize() * 4) {
				dprintf("BannerSprite::Update() - We've been looking for a banner waaaaay to long!");
				SetBanner(s_BCycle[0]);
				isLooking = false;
			}
			tries++;
		} while (isLooking);
	}
}

void BannerSprite::RunUpdate()
{
	AlpoSprite::RunUpdate();
	m_3b70 = 30000;
	m_3b7c = true;
	XTRect<int, long> place;
	place = g_ShlGlobals->m_screen;
	place.top = place.bottom - 35;
	if (GetDrawRect() != place) {
		SetDrawRect(place);
		GetNewPointSize(m_banner);
		SetDirty(true);
	}
}

Banner &BannerSprite::SetBanner(Banner &banner)
{
	m_banner = banner;
	m_bannerTimer = m_banner.m_time;
	m_fade = 0;
	SafeDelete(m_filmstrip);
	if (m_banner.m_kind == 0)
		GetNewPointSize(m_banner);
	if (m_banner.m_kind == 1)
		GetNewFilmstrip(m_banner);
	SetDirty(true);
	return m_banner;
}

bool BannerSprite::GetCanIShowThis(Banner &banner)
{
	time(0);
	time(0);
	if (banner.m_kind == -1)
		return false;
	switch (banner.m_night) {
	case -1:
		return false;
	case 1:
		if (g_ShlGlobals->m_30 == 0)
			return false;
		break;
	case 2:
		if (g_ShlGlobals->m_30 != 0)
			return false;
		break;
	}
	switch (banner.m_runMode) {
	case -1:
		return false;
	case 1:
		if (g_ShlGlobals->m_runMode == 0)
			return false;
		break;
	case 2:
		if (g_ShlGlobals->m_runMode == 1)
			return false;
		break;
	}
	switch (banner.m_shellMode) {
	case -1:
		return false;
	case 0:
		break;
	case 1:
		if (g_ShlGlobals->m_shellMode != 2)
			return false;
		break;
	case 2:
		if (g_ShlGlobals->m_shellMode != 0)
			return false;
		break;
	case 3:
		if (g_ShlGlobals->m_shellMode != 1)
			return false;
		break;
	}
	time(0);
	return true;
}

int BannerSprite::GetNewPointSize(Banner &banner)
{
	if (banner.m_kind == 0) {
		bool isDone = false;
		XTRect<int, long> text;
		text = XDrawPort::theirScreenDrawPort->GetTextRect(m_banner.m_text, 0, -m_newPointSize);
		XTRect<int, long> room;
		room = GetDrawRect();
		room.top += 3;
		room.Shrink(4, 4);
		if (g_ShlGlobals->m_shellMode == 0 || g_ShlGlobals->m_shellMode == 1)
			room.right -= 36;
		if (Width(text) > Width(room) || Height(text) > Height(room)) {
			while (!isDone) {
				m_newPointSize--;
				if (m_newPointSize < 12) {
					m_newPointSize++;
					isDone = true;
					break;
				}
				text = XDrawPort::theirScreenDrawPort->GetTextRect(m_banner.m_text, 0, -m_newPointSize);
				if (Width(text) < Width(room) && Height(text) < Height(room))
					isDone = true;
			}
		}
		if (Width(text) < Width(room) && Height(text) < Height(room)) {
			while (!isDone) {
				m_newPointSize++;
				if (m_newPointSize > 24) {
					m_newPointSize--;
					isDone = true;
					break;
				}
				text = XDrawPort::theirScreenDrawPort->GetTextRect(m_banner.m_text, 0, -m_newPointSize);
				if (Width(text) > Width(room) || Height(text) > Height(room)) {
					m_newPointSize--;
					isDone = true;
				}
			}
		}
	}
	return m_newPointSize;
}

Filmstrip *BannerSprite::GetNewFilmstrip(Banner &banner)
{
	XLibraryListSmall *libraries = 0;
	SafeDelete(m_filmstrip);
	try {
		banner.m_kind = -1;
		HINSTANCE library = g_ShlGlobals->LoadAndCheckLibrary(banner.m_file, true, -1, -1);
		if (library) {
			libraries = new XLibraryListSmall(library, 0);
			m_filmstrip = new Filmstrip(libraries);
			m_filmstrip->LoadBMPFilmstrip(banner.m_text, 250, true);
			m_filmstrip->SetIndex(0);
			banner.m_kind = 1;
		}
	} catch (ErrorType) {
		SafeDelete(m_filmstrip);
		XApex::ClearError();
	}
	SafeDelete(libraries);
	return m_filmstrip;
}

void BannerSprite::Draw(XTRect<int, long> *, XTRect<int, long> *clip, XDrawPort *port, EStackDraw)
{
	int back = port->GetSysColorIndex((ESysColor)0);
	int front = port->GetSysColorIndex((ESysColor)1);
	int text = port->GetSysColorIndex((ESysColor)8);
	XTRect<int, long> room = *clip;
	room.top += 3;
	XTRect<int, long> place;
	place = *clip;
	port->XFillRect(place, back);
	switch (m_banner.m_kind) {
	case 0:
		port->XFillRect(room, front);
		if (m_fade >= 4 || (m_fade + 1) / 2 % 2) {
			place = port->GetTextRect(m_banner.m_text, 0, -m_newPointSize);
			place.CenterOn(room);
			port->XDrawText(m_banner.m_text, &place, text, front, 0, -m_newPointSize, 0);
		}
		break;
	case 1:
		if (m_fade >= 4 || (m_fade + 1) / 2 % 2) {
			place = m_filmstrip->GetBounds();
			place.CenterOn(room);
			m_filmstrip->DrawFilmstripImage(m_filmstrip->GetIndex(), port, &place, &place, 0xfd, false);
		}
		break;
	}
}
