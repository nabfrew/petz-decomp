// The pictures and texts that stand for the pets and toys in menus: those of the game, and those that a
// breed from outside brings with it.
#include "PetzCommon.h"
#include <stdio.h>
#include "XMemory.h"
#include "XStruct.h"
#include "XSystem.h"
#include "ShlGlobals.h"
#include "AlpoSprite.h"
#include "Area.h"
#include "DownloadInfo.h"
#include "PetzIcons.h"

// guessed names; the texts and what is done are true
#define THROW(ERROR, NUMBER)	{ sprintf(XApex::theirErrorParamString1, "%ld", (NUMBER)); PETZ_THROW(ERROR) }
#define DELETE_ICON(ICON)	if (ICON) { DeleteObject(ICON); ICON = 0; }

PetzIcons PetzIcons::s_Self;
PetzText PetzText::s_Self;

inline bool IsFlag8(const LoadInfo &info) { return (info.m_flags & 8) != 0; }
inline bool HasExtra(const LoadInfo &info) { return IsFlag8(info) || !(info.m_flags & 1) || (info.m_flags & 0x10); }
inline const LoadInfo &GetBreed(const LoadInfo &info) { return DownloadInfo::GetClassLoadInfo((ELoadType)info.m_type, info.m_baseName); }

// Names of the two classes, of Find and s_Self true, the others guessed.
class PetzExtraDownloadInfo {
public:
	struct ExtraInfo {
		ExtraInfo(short id = -1) : m_id(id), m_icon(0) {}
		~ExtraInfo() {}

		short m_id;			// 0x0
		HBITMAP m_icon;			// 0x4
		pfarray<mystring, 2> m_texts;	// 0x8  by EPetzTextType
	};

	PetzExtraDownloadInfo() {}
	~PetzExtraDownloadInfo()
	{
		Clear();
	}
	void Clear()
	{
		for (int i = m_infos.GetSize() - 1; i >= 0; i--) {
			ExtraInfo &extra = m_infos[i];
			DELETE_ICON(extra.m_icon);
		}
		m_infos.SetNull();
	}
	const ExtraInfo &Find(const LoadInfo &info);
	// What the breed brings, or else what is given.
	static HBITMAP GetIcon(const LoadInfo &info, HBITMAP icon)
	{
		if (HasExtra(info)) {
			HBITMAP extra = s_Self.Find(info).m_icon;
			if (extra)
				return extra;
		}
		return icon;
	}
	static const char *GetText(EPetzTextType type, const LoadInfo &info, const char *text)
	{
		if (HasExtra(info)) {
			const mystring &extra = s_Self.Find(info).m_texts[type];
			if (*extra)
				return extra;
		}
		return text;
	}

	static PetzExtraDownloadInfo s_Self;

private:
	pfvector<ExtraInfo, const char *> m_infos;
};

PetzExtraDownloadInfo PetzExtraDownloadInfo::s_Self;

const PetzExtraDownloadInfo::ExtraInfo &PetzExtraDownloadInfo::Find(const LoadInfo &info)
{
	const LoadInfo &breed = GetBreed(info);
	for (int i = 0; i < m_infos.GetSize(); i++)
		if (m_infos[i].m_id == breed.m_id)
			return m_infos[i];
	ExtraInfo &extra = m_infos.Append(ExtraInfo(breed.m_id));
	HINSTANCE library = g_ShlGlobals->LoadAndCheckLibrary(breed.m_displayName, false, -1, -1);
	if (library) {
		extra.m_icon = PetzIcons::LoadAnIcon(library, 1050, !IsFlag8(breed));
		for (int i = 0; i < 2; i++) {
			char text[0x100];
			if (LoadString(library, 1100 + i, text, sizeof(text)) > 0)
				extra.m_texts[i] = text;
			else if (i == 1)
				extra.m_texts[1] = extra.m_texts[0];
			else
				dprintf("#### WARNING: c_DownloadedResourcePetzTextType_Base + %d not found for %s", i, breed.m_displayName);
		}
		FreeLibrary(library);
	}
	return extra;
}

PetzIcons::PetzIcons() : m_0(0), m_4(0), m_8(0)
{
}

PetzIcons &PetzIcons::Clear()
{
	DELETE_ICON(m_0);
	DELETE_ICON(m_4);
	DELETE_ICON(m_8);
	return *this;
}

// the numbers of the lines are in the exe
#line 224
HBITMAP PetzIcons::LoadAnIcon(HINSTANCE instance, int id, bool)
{
	int width = GetSystemMetrics(SM_CXMENUCHECK);
	int height = GetSystemMetrics(SM_CYMENUCHECK);
	HDC from = 0, to = 0;
	HBITMAP icon = 0, result = 0;
	HDC screen;
	try {
		screen = GetDC(0);
		if (!screen) THROW(11, GetLastError());
		from = CreateCompatibleDC(screen);
		if (!from) THROW(11, GetLastError());
		to = CreateCompatibleDC(screen);
		if (!to) THROW(11, GetLastError());
		HBITMAP loaded = LoadBitmap(instance, MAKEINTRESOURCE(id));
		icon = loaded;
		if (!icon) THROW(5, id);
		BITMAP bitmap;


		if (!GetObject(icon, sizeof(bitmap), &bitmap)) THROW(11, GetLastError());
		result = CreateBitmap(width, height, bitmap.bmPlanes, bitmap.bmBitsPixel, 0);

		if (!result) THROW(5, id);
		HGDIOBJ oldFrom = SelectObject(from, icon);
		HGDIOBJ oldTo = SelectObject(to, result);
		StretchBlt(to, 0, 0, width, height, from, 0, 0, bitmap.bmWidth, bitmap.bmHeight, SRCCOPY);
		SelectObject(to, oldTo);
		SelectObject(from, oldFrom);
	} catch (ErrorType) {
		XApex::ClearError();
	}
	if (icon) DeleteObject(icon);
	if (to) DeleteDC(to);
	if (from) DeleteDC(from);
	if (screen) ReleaseDC(0, screen);
	return result;
}

PetzIcons &PetzIcons::Init()
{
	Clear();
	m_0 = LoadAnIcon(g_ShlGlobals->m_instance, 504, false);
	m_4 = LoadAnIcon(g_ShlGlobals->m_instance, 505, false);
	m_8 = LoadAnIcon(g_ShlGlobals->m_instance, 506, false);
	return *this;
}

void PetzIcons::Kill()
{
	Clear();
	PetzExtraDownloadInfo::s_Self.Clear();
}

HBITMAP const PetzIcons::GetIcon(const LoadInfo &info) const
{
	return PetzExtraDownloadInfo::GetIcon(info, info.m_type == 0 ? m_4 : m_0);
}

PetzText &PetzText::Init()
{
	char text[0x100];
	GetPetzString(0x1bf5, text, sizeof(text));
	m_dogs[0] = text;
	m_dogs[1] = text;
	GetPetzString(0x1bf6, text, sizeof(text));
	m_cats[0] = text;
	m_cats[1] = text;
	return *this;
}

void PetzText::Kill()
{
}

const char *PetzText::GetText(EPetzTextType type, const LoadInfo &info) const
{
	return PetzExtraDownloadInfo::GetText(type, info, (info.m_type == 0 ? m_cats : m_dogs)[type]);
}
