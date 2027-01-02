// What toys can lie in: the case, the shelf, a scene, a pet.
#include "PetzCommon.h"
#include "Area.h"
#include "Oberon.h"
#include "ToyzMatch.h"
#include "ToySprite.h"
#include "CDataFile.h"
#include "ShlGlobals.h"
#include "SSvGlobals.h"
#include "xdownload.h"

// one toy as the registry keeps it; names of the struct and its functions true, of the fields guessed
struct AlpoInfo {
	void CopyAlpoInfo(const AlpoSprite &sprite);
	void FillAlpoInfo(AlpoSprite &sprite) const;

	char m_displayName[MAX_PATH];	// 0x000
	char m_file[MAX_PATH];		// 0x104
	int m_count;			// 0x208
	short m_id;			// 0x20c
	XTRect<int, long> m_rect;	// 0x210
	int m_adj[37];			// 0x220
};

// true names
static const char c_Host_FillOnceKey[] = "Host %s's OnceOnly";
static const char c_Host_ListSizeKey[] = "Host %s's ListSize";
static const char c_Host_AlpoInfoKey[] = "Host %s's AlpoInfo";

int Host::s_HostNest;

// Guessed: that SaveToyz has at least four and LoadToyz two or three more inline calls than their code shows
// is proven by what the compiler puts in place there; what they are is not known.
inline void MakeKey(char *key, const char *format, const char *name)
{
	sprintf(key, format, name);
}

inline ToySprite *NewToy(const char *name, int count) { return dynamic_cast<ToySprite *>(XDownload::DLLNew((ELoadType)2, name, count)); }
inline Area *GetArea(Host *host) { return dynamic_cast<Area *>(host); }

void AlpoInfo::CopyAlpoInfo(const AlpoSprite &sprite)
{
	memset(m_displayName, 0, sizeof(m_displayName));
	memset(m_file, 0, sizeof(m_file));
	strcpy(m_displayName, sprite.m_loadInfo.m_displayName);
	strcpy(m_file, sprite.m_loadInfo.m_file);
	m_count = sprite.m_loadInfo.m_count;
	m_id = sprite.m_loadInfo.m_id;
	m_rect = sprite.GetDrawRect();
	for (int i = 0; i < 37; i++)
		m_adj[i] = sprite.GetAdjValue((EAdj)i);
}

void AlpoInfo::FillAlpoInfo(AlpoSprite &sprite) const
{
	short id = m_id;
	sprite.m_loadInfo.m_id = id;
	sprite.FixSessionID();
	sprite.SetDrawRect(m_rect);
	for (int i = 0; i < 37; i++)
		sprite.SetAdjValue((EAdj)i, m_adj[i]);
}

Host::Host()
{
	strcpy(m_name, "");
	strcpy(m_tabs, "");
	m_0008 = false;
	m_0109 = false;
	m_010a = false;
	m_open = (EOpen)0;
	m_sprites.SetNull();
}

Host::~Host()
{
	if (m_0008) {
		SaveToyz(g_ShlGlobals->m_2d || m_010a);
		if (g_ShlGlobals->m_2d) {
			for (int i = 0; i < m_sprites.GetSize(); i++)
				SafeDelete(m_sprites[i]);
		} else {
			if (!m_010a) {
				char key[256];
				MakeKey(key, c_Host_FillOnceKey, m_name);
				g_DataFile.DelInstData(key);
			}
			for (int i = 0; i < m_sprites.GetSize(); i++)
				if (m_sprites[i])
					m_sprites[i]->SetShouldIBeDeleted(true);
		}
	}
}

void Host::InitHost(EOpen open, bool places, int count)
{
	Area *area = dynamic_cast<Area *>(this);
	AlpoSprite *sprite = dynamic_cast<AlpoSprite *>(this);
	if (area)
		sprintf(m_name, "%s", area->m_loadInfo.m_baseName);
	if (sprite)
		sprintf(m_name, "%s %d", sprite->m_loadInfo.m_file, sprite->m_loadInfo.m_id);
	m_0109 = places;
	m_0008 = true;
	m_open = open;
	if (m_0109)
		m_sprites.SetN(count);
	InitFillOnce();
}

void Host::InitFillOnce()
{
	char key[256];
	int mode = -1;
	MakeKey(key, c_Host_FillOnceKey, m_name);
	g_DataFile.GetInstData(key, &mode, sizeof(mode), REG_BINARY, false);
	switch (mode) {
	case -1:
		RealFillOnce(g_ShlGlobals->m_runMode, false);
		break;
	case 0:
		if (g_ShlGlobals->m_runMode != 0)
			RealFillOnce((ERunMode)1, true);
		break;
	case 1:
		if (g_ShlGlobals->m_runMode != 1)
			RealFillOnce((ERunMode)0, true);
		break;
	}
	mode = g_ShlGlobals->m_runMode;
	g_DataFile.SetInstData(key, &mode, sizeof(mode), REG_BINARY);
}

ToySprite *Host::InitFillToyz(const char *name, int count, int spot)
{
	if (!m_sprites[spot]) {
		char path[MAX_PATH];
		sprintf(path, "%s%s%s", "\\Resource\\Toyz\\", name, ".toy");
		ToySprite *toy = NewToy(path, count);
		if (toy) {
			toy->InitToy(true, 0);
			g_Oberon.MoveAlpoToHost(*toy, *this, spot);
			return toy;
		}
	}
	return 0;
}

ToySprite *Host::InitFillToyz(const char *name, int count, const XTPoint<int> &point)
{
	if (!m_0109 || GetHostSize(0) < m_sprites.GetSize()) {
		char path[MAX_PATH];
		sprintf(path, "%s%s%s", "\\Resource\\Toyz\\", name, ".toy");
		ToySprite *toy = NewToy(path, count);
		if (toy) {
			toy->InitToy(true, 0);
			toy->SetDrawPoint(point);
			MoveAlpoInside(*toy, 0);
			return toy;
		}
	}
	return 0;
}

void Host::RunClicks()
{
	if (m_0008 && m_open >= 1 && m_sprites.GetSize()) {
		s_HostNest++;
		for (int i = m_sprites.GetSize() - 1; i >= 0; i--)
			if (m_sprites[i]) {
				((Host *)m_sprites[i])->RunClicks();
				if (m_open == 1)
					break;
			}
		s_HostNest--;
	}
}

void Host::RunAlways()
{
	if (m_0008 && m_sprites.GetSize()) {
		s_HostNest++;
		for (int i = m_sprites.GetSize() - 1; i >= 0; i--)
			if (m_sprites[i])
				m_sprites[i]->RunAlways();
		s_HostNest--;
	}
}

void Host::RunUpdate()
{
	if (m_0008 && m_open == 3 && m_sprites.GetSize()) {
		s_HostNest++;
		for (int i = m_sprites.GetSize() - 1; i >= 0; i--)
			if (m_sprites[i])
				m_sprites[i]->RunUpdate();
		s_HostNest--;
	}
}

// 0x10: empty the list first; 1: with the empty places; 2: with everything inside of everything;
// 4: what is open; 8: what is open and drawn
int Host::GetHostList(pfvector<AlpoSprite *, const char *> &list, const Match &match, int flags) const
{
	if (flags & 0x10) {
		flags ^= 0x10;
		list.SetNull();
	}
	int start = list.GetSize();
	if (m_sprites.GetSize()) {
		int size = max(list.GetSize() * 2, list.GetSize() + m_sprites.GetSize());
		if (size > list.m_allocated)
			list.SetSize(size);
		if (flags & 2) {
			for (int i = 0; i < m_sprites.GetSize(); i++)
				if (m_sprites[i]) {
					if (match.ScreenAlpo(m_sprites[i]))
						list.Append(m_sprites[i]);
					if (m_sprites[i]->m_0008)
						m_sprites[i]->GetHostList(list, match, flags);
				}
		} else if (flags & 4) {
			if (m_open == 1) {
				for (int i = m_sprites.GetSize() - 1; i >= 0; i++)	// their mistake: the wrong way
					if (m_sprites[i]) {
						if (match.ScreenAlpo(m_sprites[i]))
							list.Append(m_sprites[i]);
						if (m_sprites[i]->m_0008)
							m_sprites[i]->GetHostList(list, match, flags);
						break;
					}
			} else if (m_open >= 2) {
				for (int i = 0; i < m_sprites.GetSize(); i++)
					if (m_sprites[i]) {
						if (match.ScreenAlpo(m_sprites[i]))
							list.Append(m_sprites[i]);
						if (m_sprites[i]->m_0008)
							m_sprites[i]->GetHostList(list, match, flags);
					}
			}
		} else if (flags & 8) {
			if (m_open == 3) {
				for (int i = 0; i < m_sprites.GetSize(); i++)
					if (m_sprites[i]) {
						if (match.ScreenAlpo(m_sprites[i]))
							list.Append(m_sprites[i]);
						if (m_sprites[i]->m_0008)
							m_sprites[i]->GetHostList(list, match, flags);
					}
			}
		} else if (m_0109 && (flags & 1)) {
			for (int i = 0; i < m_sprites.GetSize(); i++)
				list.Append(match.ScreenAlpo(m_sprites[i]));
		} else {
			for (int i = 0; i < m_sprites.GetSize(); i++)
				if (match.ScreenAlpo(m_sprites[i]))
					list.Append(m_sprites[i]);
		}
	}
	return list.GetSize() - start;
}

int Host::GetHostList(pfvector<XTSmartPtr<AlpoSprite *>, const char *> &list, const Match &match, int flags) const
{
	pfvector<AlpoSprite *, const char *> found;
	if (flags & 0x10) {
		flags ^= 0x10;
		list.SetNull();
	}
	int start = list.GetSize();
	GetHostList(found, match, flags);
	if (found.GetSize()) {
		int size = max(list.GetSize() * 2, list.GetSize() + found.GetSize());
		if (size > list.m_allocated)
			list.SetSize(size);
		for (int i = 0; i < found.GetSize(); i++)
			list.Append(found[i]);
	}
	return list.GetSize() - start;
}

int Host::GetHostSize(const Match &match, int flags) const
{
	int count = 0;
	if (m_sprites.GetSize()) {
		if (flags & 2) {
			count = match.CountMatch(m_sprites);
			for (int i = 0; i < m_sprites.GetSize(); i++)
				if (m_sprites[i] && m_sprites[i]->m_0008)
					count += m_sprites[i]->GetHostSize(match, flags);
		} else if (flags & 4) {
			if (m_open == 1) {
				for (int i = m_sprites.GetSize() - 1; i >= 0; i++)	// the wrong way here too
					if (m_sprites[i]) {
						if (match.ScreenAlpo(m_sprites[i]))
							count = 1;
						if (m_sprites[i] && m_sprites[i]->m_0008)
							count += m_sprites[i]->GetHostSize(match, flags);
						break;
					}
			} else if (m_open >= 2) {
				count = match.CountMatch(m_sprites);
				for (int i = 0; i < m_sprites.GetSize(); i++)
					if (m_sprites[i] && m_sprites[i]->m_0008)
						count += m_sprites[i]->GetHostSize(match, flags);
			}
		} else if (flags & 8) {
			if (m_open == 3) {
				count = match.CountMatch(m_sprites);
				for (int i = 0; i < m_sprites.GetSize(); i++)
					if (m_sprites[i] && m_sprites[i]->m_0008)
						count += m_sprites[i]->GetHostSize(match, flags);
			}
		} else {
			count = match.CountMatch(m_sprites);
		}
	}
	return count;
}

void Host::LoadToyz()
{
	pfvector<AlpoInfo, const char *> infos;
	if (m_0008) {
		char key[256];
		int count = 0;
		MakeKey(key, c_Host_ListSizeKey, m_name);
		g_DataFile.GetInstData(key, &count, sizeof(count), REG_BINARY, false);
		if (count > 0) {
			infos.SetN(count);
			MakeKey(key, c_Host_AlpoInfoKey, m_name);
			if (g_DataFile.GetInstData(key, &infos[0], count * sizeof(AlpoInfo), REG_BINARY, false)) {
				for (int i = 0; i < infos.GetSize(); i++) {
					if (strcmp(infos[i].m_file, "Hole")) {
						ToySprite *toy = NewToy(infos[i].m_displayName, infos[i].m_count);
						if (toy) {
							infos[i].FillAlpoInfo(*toy);
							toy->InitToy(false, this);
							toy->LoadToyz();
							MoveAlpoInside(*toy, 0);
						}
					} else if (dynamic_cast<Area *>(this)) {
						dynamic_cast<Area *>(this)->MakeHoleHere(infos[i].m_rect.GetCenter());
					}
				}
			} else
				cprintf(2, "We didn't load any toys... something's amiss!");
		}
	}
}

// guessed name; that it is an inline function is guessed from the two equal conditions
inline bool ToyzAreSaved()
{
	return g_ShlGlobals && g_ShlGlobals->m_2c && g_ShlGlobals->m_30 && !g_SSvGlobals->m_10;
}

void Host::SaveToyz(bool save)
{
	pfvector<AlpoSprite *, const char *> list;
	pfvector<AlpoInfo, const char *> infos;
	if (m_0008 && ToyzAreSaved()) {
		char key[256];
		if (save) {
			if (GetHostList(list, ToyzMatch(eMatchAll), 0)) {
				for (int i = 0; i < list.GetSize(); i++) {
					AlpoSprite *sprite = list[i];
					if (ToyzAreSaved() && sprite->GetSaveable() && !(sprite->m_loadInfo.m_flags & 0x200)) {
						AlpoInfo info;
						info.CopyAlpoInfo(*list[i]);
						infos.Append(info);
					}
				}
				if (infos.GetSize() > 0) {
					int count = infos.GetSize();
					MakeKey(key, c_Host_ListSizeKey, m_name);
					g_DataFile.SetInstData(key, &count, sizeof(count), REG_BINARY);
					MakeKey(key, c_Host_AlpoInfoKey, m_name);
					g_DataFile.SetInstData(key, &infos[0], count * sizeof(AlpoInfo), REG_BINARY);
				}
			}
		}
		if (!infos.GetSize()) {
			MakeKey(key, c_Host_ListSizeKey, m_name);
			g_DataFile.DelInstData(key);
			MakeKey(key, c_Host_AlpoInfoKey, m_name);
			g_DataFile.DelInstData(key);
		}
	}
}

bool Host::MoveAlpoInside(AlpoSprite &sprite, AlpoSprite *)
{
	g_Oberon.MoveAlpoToHost(sprite, *this, -1);
	return true;
}

const char *Host::GetHostTabs()
{
	memset(m_tabs, 0, sizeof(m_tabs));
	memset(m_tabs, '\t', s_HostNest);
	return m_tabs;
}

bool Host::GetSpotOkay(int spot) const
{
	return m_sprites[spot] == 0;
}

void Host::FixZOrder(bool all)
{
	pfvector_unsafe<AlpoSprite *> list;
	if (!m_0008 || m_0109)
		return;
	{
		GetHostList(list, 0);
		int i;
		for (i = 0; i < list.GetSize(); i++)
			for (int j = 1; j < list.GetSize(); j++) {
				AlpoSprite *a = list[j - 1];
				AlpoSprite *b = list[j];
				if (all || a->m_3b7c || b->m_3b7c || !a->GetDrawRect().DoesIsect(b->GetDrawRect())) {
					int x = a->m_3b70, y = b->m_3b70;
					int below = b->GetDrawRect().bottom + b->GetAddH() + y;
					if (a->GetDrawRect().bottom + a->GetAddH() + x > below) {
						list[j - 1] = b;
						list[j] = a;
					}
				}
			}
		int fixes;
		for (i = 0, fixes = 0; i < list.GetSize(); i++)
			if (list[i]->m_3b80 && list[i]->m_3b80->m_host == this) {
				list[i]->m_3b94 = true;
				fixes++;
			}
		int done;
		for (i = 0, done = 0; i < list.GetSize() && done <= fixes; i++)
			if (list[i]->m_3b94) {
				list[i]->m_3b94 = false;
				FixZFixes(i, list);
				i = 0;
				done++;
			}
		for (i = 0; i < list.GetSize(); i++) {
			m_sprites[i] = list[i];
			m_sprites[i]->FixZOrder(false);
			AlpoSprite *sprite = m_sprites[i];
			sprite->m_3b78 = i;
			AlpoSprite *same = m_sprites[i];
			same->m_3b7c = false;
		}
		m_sprites.SetN(i);
	}
}

AlpoSprite &Host::AddAlpo(AlpoSprite &sprite, int spot)
{
	if ((Host *)sprite.m_host != this) {
		if (m_0109) {
			sprite.m_3b78 = spot;
			m_sprites[spot] = XTSmartPtr<AlpoSprite *>(&sprite);
		} else {
			sprite.m_3b78 = m_sprites.GetSize();
			m_sprites.Append(XTSmartPtr<AlpoSprite *>(&sprite));
		}
		AddAlpoExtraCode(sprite);
		sprite.m_host = this;
		sprite.AddInHostExtraCode(*this);
	}
	return sprite;
}

AlpoSprite &Host::RemAlpo(AlpoSprite &sprite)
{
	XTSmartPtr<AlpoSprite *> pointer(&sprite);
	for (int i = 0; i < m_sprites.GetSize(); i++)
		if (m_sprites[i] == pointer) {
			m_sprites[i] = 0;
			break;
		}
	RemAlpoExtraCode(sprite);
	sprite.m_host = 0;
	sprite.RemInHostExtraCode(*this, 0, 0);
	return sprite;
}

void Host::FixZFixes(int from, pfvector_unsafe<AlpoSprite *> &list)
{
	AlpoSprite *sprite = list[from];
	AlpoSprite *other = sprite->m_3b80;
	int to = list.Find(other);
	if (to != from && to != -1)
		switch (sprite->m_3b90) {
		case 2:
			if (from < to)
				list.ShiftIndexTo(from, to);
			else
				list.ShiftIndexTo(from, to + 1);
			return;
		case 3:
			if (from < to)
				list.ShiftIndexTo(from, to);
			return;
		case 1:
			if (from > to)
				list.ShiftIndexTo(from, to);
			else
				list.ShiftIndexTo(from, to - 1);
			return;
		case 0:
			if (from > to)
				list.ShiftIndexTo(from, to);
			return;
		}
}
