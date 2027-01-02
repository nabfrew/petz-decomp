// The case for the toys and the pets (`Sprite_Case`): nine places for toys, the door, and buttons for two pets,
// the shell, the list of scenes and its size.
#include "PetzCommon.h"
#include <stdio.h>
#include <stdlib.h>
#include "XStruct.h"
#include "Sprites.h"
#include "Affinity.h"
#include "Area.h"
#include "Area_Download.h"
#include "CDataFile.h"
#include "DlgGlobals.h"
#include "DxSound.h"
#include "Filmstrip.h"
#include "LoadInfo.h"
#include "Oberon.h"
#include "PetzApp.h"
#include "PetzIcons.h"
#include "PetzInfo.h"
#include "PetzMatch.h"
#include "ShlGlobals.h"
#include "Sprite_Case.h"
#include "Sprite_Door.h"
#include "ToyzMatch.h"
#include "VeterinaryInfo.h"
#include "WarnErr.h"
#include "XDib.h"

static const double c_Alpo_MinThrowSpeed = 30;

static const char c_Case_CaseSizeKey[] = "Case Size";
static const char c_Case_CaseSpotKey[] = "Case Spot";
// the first two at home, the others on a journey
static const char *c_CaseSizeCmnt[] = { "SizeAA", "SizeBA", "SizeAB", "SizeBB" };
static const char *c_CaseButtCmnt[] = { "ButtA", "ButtB", "ButtC", "ButtD", "ButtE" };
static const char *c_CaseIconCmnt[] = { "IconA", "IconB" };

XTSmartPtr<Sprite_Case *> g_Case;

short GetNewSessionID(short id);
int __stdcall ImportConfirmDlgProc(HWND dialog, unsigned int message, unsigned int wParam, long lParam);

// what ImportConfirmDlgProc is given; guessed names, as in Import.cpp
struct ImportConfirm {
	const char *name;
	bool isDog;
};

// Guessed name, as in Oberon.cpp: a menu is to come up at a place of the screen.
inline void PopUpMenu(const XTPoint<int> &at)
{
	HMENU menu = g_ShlGlobals->m_popupMenu;
	ShellRequest request(9);
	g_ShlGlobals->m_48c = at;
	g_ShlGlobals->m_494 = true;
	request.m_4 = (int)menu;
	g_PetzApp.m_commands.Push(request);
}

// guessed, as in AlpoSprite.cpp and Sprite_Door.cpp
inline XTPoint<int> TopLeft(const XTRect<int, long> &r)
{
	XTPoint<int> p;
	p.y = r.top;
	p.x = r.left;
	return p;
}

Sprite_Case::Sprite_Case()
{
	int i;
	m_photable = false;
	m_saveable = false;
	m_3bb0 = false;
	m_size = (ECaseSize)1;
	for (i = 0; i < 5; i++) {
		m_buttons[i].SetNull();
		m_buttonFrames[i] = 0;
		m_presses[i] = 0;
		m_isOutside[i] = false;
	}
	for (i = 0; i < 2; i++) {
		m_icons[i].SetNull();
		m_pets[i] = 0;
	}
	m_catFemale = 0;
	m_catMale = 0;
	m_dogFemale = 0;
	m_dogMale = 0;
	m_pick = -1;
	m_door = 0;
	m_place.SetNull();
	m_columns = 3;
	m_rows = 3;
	m_count = m_columns * m_rows;
	m_columnWidth = 0;
	m_rowHeight = 0;
	m_spots.SetSize(m_count);
	m_spots.SetFull();
	m_offsets.SetSize(m_count);
	m_offsets.SetFull();
	for (i = 0; i < m_count; i++) {
		m_offsets[i].x = Random() % 6 - 3;
		m_offsets[i].y = -6;
	}
	m_3663 = false;
}

Sprite_Case::~Sprite_Case()
{
	XTPoint<int> center = GetDrawRect().GetCenter();
	g_DataFile.SetInstData(c_Case_CaseSizeKey, &m_size, sizeof(m_size), REG_BINARY);
	g_DataFile.SetInstData(c_Case_CaseSpotKey, &center, sizeof(center), REG_BINARY);
	SafeDelete(m_catFemale);
	SafeDelete(m_catMale);
	SafeDelete(m_dogFemale);
	SafeDelete(m_dogMale);
}

const char *Sprite_Case::GetMainDisplayGroup()
{
	Area *here = GetHostArea(*this);
	if (here) {
		DownloadArea *area = dynamic_cast<DownloadArea *>(here);
		if (area) {
			bool travel = area->GetIsTravelEnv();
			if (travel)
				return c_CaseSizeCmnt[m_size + 2];
		}
	}
	return c_CaseSizeCmnt[m_size];
}

void Sprite_Case::InitCase(short id)
{
	InitAlpoSprite(LoadInfo(id, "Case"), (EType)4);
	SetAdjValue((EAdj)6, 4);
	SetAdjValue((EAdj)7, 8);
	SetAdjValue((EAdj)8, 100);
	SetAdjValue((EAdj)9, 100);
	SetAdjValue((EAdj)10, 70);
	SetAdjValue((EAdj)22, 20);
	g_DataFile.GetInstData(c_Case_CaseSizeKey, &m_size, sizeof(m_size), REG_BINARY, false);
	m_filmstrip = new Filmstrip(m_libraries);
	m_filmstrip->LoadFilmstrip("\\Art\\Sprites\\Case\\Case.flm");
	const char *group = GetMainDisplayGroup();
	m_filmstrip->JumpCut(group);
	XTRect<int, long> rect;
	rect = m_filmstrip->GetBounds(group);
	XTPoint<int> spot;
	spot = rect.GetCenter();
	spot += MakePoint(20, 400);
	g_DataFile.GetInstData(c_Case_CaseSpotKey, &spot, sizeof(spot), REG_BINARY, false);
	rect.Offset(spot.x - rect.GetCenter().x, spot.y - rect.GetCenter().y);
	SetDrawRect(rect);
	rect.bottom = rect.top + 1;
	SetLedge(new Ledge(rect, false, true));
	rect = m_filmstrip->GetBounds("ToyzA");
	m_columnWidth = Width(rect) / m_columns;
	m_rowHeight = Height(rect) / m_rows;
	(m_catFemale = new Filmstrip(m_libraries))->LoadFilmstrip("\\Art\\Sprites\\Case\\CaseIcon_CatF.flm");
	(m_catMale = new Filmstrip(m_libraries))->LoadFilmstrip("\\Art\\Sprites\\Case\\CaseIcon_CatM.flm");
	(m_dogFemale = new Filmstrip(m_libraries))->LoadFilmstrip("\\Art\\Sprites\\Case\\CaseIcon_DogF.flm");
	(m_dogMale = new Filmstrip(m_libraries))->LoadFilmstrip("\\Art\\Sprites\\Case\\CaseIcon_DogM.flm");
	XSoundInit("\\Art\\Sprites\\Case\\Sounds_Case.txt");
	g_Oberon.AddAlpo(*this);
	FixRects(true);
	InitHost((EOpen)2, true, m_count + 1);
	m_door = new Sprite_Door;
	m_door->InitDoor(GetNewSessionID(id), "Case");
	g_Oberon.MoveAlpoToHost(*m_door, *this, m_count);
	SetLedge(new Ledge(rect, false, true));
	SetSize(m_size);
	LoadToyz();
}

void Sprite_Case::RealFillOnce(ERunMode mode, bool again)
{
	if (!again) {
		InitFillToyz("Paint Can", 0, 0);
		InitFillToyz("Music Box", 0, 1);
		InitFillToyz("Water Spray Bottle", 0, 2);
	}
	if (mode == 0) {
		InitFillToyz("Tulip Seeds", 0, 3);
		InitFillToyz("Wood Cat Brush", 0, 4);
		InitFillToyz("Catnip Plant", 0, 5);
		InitFillToyz("Auto-Rolling Ball", 0, 6);
		InitFillToyz("Jingle Ball", 0, 7);
	} else if (mode == 1) {
		InitFillToyz("Daisy Seeds", 0, 3);
		InitFillToyz("Tug Toy", 0, 4);
		InitFillToyz("Wool Chew Doll", 0, 5);
		InitFillToyz("Red Boomerang", 0, 6);
		InitFillToyz("Bone Treat Box", 0, 7);
	} else if (mode == 2) {
		InitFillToyz("Daisy Seeds", 0, 3);
		InitFillToyz("Wood Cat Brush", 0, 4);
		InitFillToyz("Jingle Ball", 0, 5);
		InitFillToyz("Tug Toy", 0, 6);
		InitFillToyz("Wool Chew Doll", 0, 7);
		InitFillToyz("Bone Treat Box", 0, 8);
	}
	FixRects(true);
}

void Sprite_Case::RunClicks()
{
	int i;
	if (m_open == 0)
		m_door->RunClicks();
	AlpoSprite::RunClicks();
	if (!s_UserGrab && (!s_UserStop || s_UserStop == this)) {
		XTPoint<int> mouse = g_ShlGlobals->GetMouse(0);
		if (g_ShlGlobals->m_2da[0] && !g_ShlGlobals->m_2da[1]) {
			for (i = 0; i < 5; i++) {
				if (m_buttons[i].Contains(mouse)) {
					g_ShlGlobals->m_49c = 10;
					m_presses[i]++;
					m_buttonFrames[i]++;
					SetDirty(m_buttons[i], true);
				} else if (m_presses[i] == 1) {
					m_presses[i]--;
					if (m_isOutside[i])
						m_isOutside[i] = false;
					else {
						m_buttonFrames[i]--;
						SetDirty(m_buttons[i], true);
					}
				}
			}
		}
		if (!g_ShlGlobals->m_2da[0] && g_ShlGlobals->m_2da[1]) {
			for (i = 0; i < 5; i++) {
				if (m_presses[i] == 1) {
					if (m_buttons[i].Contains(mouse))
						m_presses[i]++;
					else
						m_presses[i]--;
					if (m_isOutside[i])
						m_isOutside[i] = false;
					else {
						m_buttonFrames[i]--;
						SetDirty(m_buttons[i], true);
					}
				}
			}
		}
		for (i = 0; i < 5; i++) {
			if (m_presses[i] == 1) {
				if (m_buttons[i].Contains(mouse)) {
					if (m_isOutside[i]) {
						m_isOutside[i] = false;
						m_buttonFrames[i]++;
						SetDirty(m_buttons[i], true);
					}
				} else if (!m_isOutside[i]) {
					m_isOutside[i] = true;
					m_buttonFrames[i]--;
					SetDirty(m_buttons[i], true);
				}
			}
		}
		for (i = 0; i < 5; i++) {
			if (m_presses[i] == 2) {
				m_presses[i] = 0;
				switch (i) {
				case 0:
				case 1:
					if (PetzInfo::s_AdoptedPetLoadInfo.GetSize()) {
						if (m_pets[i])
							WarnErr::WarningMessageWithShutoff((ErrorType)0x13, 0x1586, 0x1589, &g_DlgGlobals->m_warnUsedNametag, 0, 0, 0, 0);
						else
							PickPetz(i);
					} else
						g_Oberon.SetHere("Adoption Center");
					PlaySoundIndex(0, false, 100, 0, 0);
					break;
				case 2:
					g_PetzApp.m_commands.Push(ShellRequest(5));
					break;
				case 3:
					g_Oberon.PickArea(MakePoint(m_buttons[3].right, m_buttons[3].top));
					PlaySoundIndex(0, false, 100, 0, 0);
					break;
				case 4:
					SetSize(m_size == 0 ? (ECaseSize)1 : (ECaseSize)0);
					g_Case->PlaySoundIndex((m_size == 1 ? 1 : 3) + Random() % 2, false, 100, 0, 0);
					break;
				}
			}
		}
	} else {
		for (i = 0; i < 5; i++) {
			if (m_presses[i] == 1) {
				m_presses[i] = 0;
				if (m_isOutside[i])
					m_isOutside[i] = false;
				else
					m_buttonFrames[i]--;
				SetDirty(m_buttons[i], true);
			}
		}
	}
}

void Sprite_Case::RunUpdate()
{
	AlpoSprite::RunUpdate();
	m_door->RunUpdate();
	FixRects(false);
}

void Sprite_Case::RunClicksGrabbed(const char *)
{
	PushEventToAllPetz((EventName)2, this, m_grabbing, 0);
}

void Sprite_Case::RunClicksDropped(const char *, const char *)
{
	if (m_speed < c_Alpo_MinThrowSpeed)
		PushEventToAllPetz((EventName)3, this, m_grabbingOld, 0);
	else
		PushEventToAllPetz((EventName)5, this, m_grabbingOld, 0);
}

EDrop Sprite_Case::GetDropTest(const AlpoSprite &sprite) const
{
	if (GetDrawRect().Contains(sprite.GetDrawPoint()) || GetDrawRect().Contains(g_ShlGlobals->GetMouse(0))) {
		if (sprite.GetCaseable() && !sprite.GetContainsPet()
			&& (m_place.Contains(sprite.GetDrawPoint()) || m_place.Contains(g_ShlGlobals->GetMouse(0))))
			return (EDrop)2;
		if (GetHostArea(*this))
			return (EDrop)1;
	}
	return (EDrop)0;
}

// guessed name and form, as in Sprite_Cabn.cpp; so are the next two
inline double GetDistance(const XTPoint<int> &a, const XTPoint<int> &b)
{
	double x = a.x - b.x;
	double y = a.y - b.y;
	double sum = x * x + y * y;
	return sqrt(sum);
}

// of what toys stand in this one, and what stands in such toys as this one
inline int GetPlaceOf(const AlpoSprite &sprite) { return sprite.m_3670; }
inline int GetPlaceFor(const AlpoSprite &sprite) { return sprite.m_3674; }

bool Sprite_Case::MoveAlpoInside(AlpoSprite &sprite, AlpoSprite *user)
{
	pfvector<AlpoSprite *, const char *> list;
	int best = -1;
	int i;
	XTPoint<int> place = sprite.GetDrawPoint();
	GetHostList(list, 1);
	double least = 32000;
	if (sprite.m_3670 != -1) {
		for (i = 0; i < m_count; i++) {
			if (list[i] && list[i]->GetAdjValue((EAdj)2) == GetPlaceOf(sprite) && list[i]->GetMoreRoom()) {
				double distance = GetDistance(m_spots[i].GetCenter(), place);
				if (least > distance) {
					least = distance;
					best = i;
				}
			}
		}
		if (best != -1)
			return list[best]->MoveAlpoInside(sprite, 0);
	}
	least = 32000;
	if (sprite.m_3674 != -1 && sprite.GetMoreRoom()) {
		for (i = 0; i < m_count; i++) {
			if (list[i] && list[i]->GetAdjValue((EAdj)2) == GetPlaceFor(sprite)) {
				double distance = GetDistance(m_spots[i].GetCenter(), place);
				if (least > distance) {
					least = distance;
					best = i;
				}
			}
		}
		if (best != -1) {
			sprite.MoveAlpoInside(*list[best], 0);
			goto found;
		}
	}
	least = 32000;
	for (i = 0; i < m_count; i++) {
		if (!list[i]) {
			double distance = GetDistance(m_spots[i].GetCenter(), place);
			if (least > distance) {
				least = distance;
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
found:
		g_Oberon.MoveAlpoToHost(sprite, *this, best);
		if (user)
			PushEventToAllPetz((EventName)1, &sprite, user, 0);
		m_offsets[best].x = Random() % 6 - 3;
		sprite.MoveAwayFrameTo(GetRow(best) - m_rows + 5, m_spots[best], m_offsets[best]);
		sprite.PutStuffInShelf();
		return true;
}

// Guessed, as in Between in AlpoSprite.cpp. The y difference is taken first.
static inline XTPoint<int> Difference(const XTPoint<int> &a, const XTPoint<int> &b)
{
	XTPoint<int> p;
	p.y = a.y - b.y;
	p.x = a.x - b.x;
	return p;
}

// Guessed. The four sides of a spot are stored in Set order.
static inline void SetSpot(XTRect<int, long> &spot, const XTRect<int, long> &bounds)
{
	spot.Set(bounds.left, bounds.top, bounds.right, bounds.bottom);
}

void Sprite_Case::FixRects(bool force)
{
	pfvector<AlpoSprite *, const char *> list;
	int i;
	if (GetMoved() || force) {
		XTRect<int, long> rect;
		SetMoved(false);
		XTPoint<int> offset = Difference(TopLeft(GetDrawRect()), TopLeft(m_filmstrip->GetBounds(m_filmstrip->GetIndex())));
		for (i = 0; i < 5; i++) {
			m_buttons[i] = m_filmstrip->GetBounds(GetButtIndex(i));
			m_buttons[i].Move(offset);
		}
		for (i = 0; i < 2; i++) {
			m_icons[i] = m_filmstrip->GetBounds(GetIconIndex(i));
			m_icons[i].Move(offset);
		}
		if (m_door) {
			rect = m_door->m_filmstrip->GetBounds(m_door->m_filmstrip->GetIndex());
			rect.Move(offset);
			m_door->SetDrawRect(rect);
			m_door->FixRects(false);
		}
		m_place = m_filmstrip->GetBounds("ToyzA");
		m_place.Move(offset);
		for (i = 0; i < m_spots.GetSize(); i++)
			SetSpot(m_spots[i], MakeRect(GetColumn(i) * m_columnWidth + m_place.left, GetRow(i) * m_rowHeight + m_place.top,
				(GetColumn(i) + 1) * m_columnWidth + m_place.left, (GetRow(i) + 1) * m_rowHeight + m_place.top));
		if (m_0008) {
			GetHostList(list, ToyzMatch(eMatchAll), 1);
			for (i = 0; i < m_count; i++)
				if (list[i])
					list[i]->MoveAwayFrameTo(GetRow(i) - m_rows + 5, m_spots[i], m_offsets[i]);
		}
		if (m_ledge) {
			rect = GetDrawRect();
			rect.top += 25;
			rect.bottom = rect.top + 25;
			m_ledge->SetBounds(rect);
		}
	}
	int inset = (Width(GetDrawRect()) - 80) / 2;
	m_grabRect = GetDrawRect();
	m_grabRect.left += inset;
	m_grabRect.right -= inset;
	m_grabRect.bottom = m_grabRect.top + 25;
}

ECaseSize Sprite_Case::SetSize(ECaseSize size)
{
	m_size = size;
	SetOpen(m_size == 0 ? (EOpen)0 : (EOpen)2);
	m_filmstrip->PushGroup(GetMainDisplayGroup());
	UpdateFilmstripAndRect();
	return m_size;
}

// guessed name
inline XTPoint<int> RandomPoint(int n)
{
	XTPoint<int> p;
	p.Set(Random() % (2 * n + 1) - n, Random() % (2 * n + 1) - n);
	return p;
}

void Sprite_Case::SetUsed(AlpoSprite *)
{
	pfvector<AlpoSprite *, const char *> list;
	PlaySoundIndex(Random() % 7 + 5, false, 100, 0, 0);
	if (m_size == 1 && Random() % 10 == 0) {
		if (GetHostList(list, ToyzMatch(eMatchAll), 0)) {
			AlpoSprite *toy = list[Random() % list.GetSize()];
			g_Oberon.MoveAlpoToHere(*toy, -1);
			toy->SetVelocity(RandomPoint(5));
		}
	}
	SetVelocity(RandomPoint(1));
}

void Sprite_Case::CleanUpPlaypen(bool all)
{
	pfvector<AlpoSprite *, const char *> list;
	int i;
	GetAlpoList(list, PetzMatch(eMatchAll), 2);
	for (i = list.GetSize() - 1; i >= 0; i--)
		if ((list[i]->GetHostSprite() || list[i]->m_3300) && !((PetSprite *)list[i])->m_internals.m_isBehindPetDoor)
			((PetSprite *)list[i])->ResetPet();
	GetAlpoList(list, ToyzMatch(eMatchAll), 0x18);
	for (int order = 0; order < 4; order++) {
		for (i = list.GetSize() - 1; i >= 0; i--) {
			if (list[i]->GetCaseable() && list[i]->GetCleanUpOrder() == order && !list[i]->GetIsInside(*this))
				MoveAlpoInside(*list[i], 0);
			if (list[i]->GetAdjValue((EAdj)2) == 16)
				list[i]->SetShouldIBeDeleted(true);
		}
	}
	if (all) {
		for (i = list.GetSize() - 1; i >= 0; i--)
			if (!list[i]->GetSaveable())
				list[i]->SetShouldIBeDeleted(true);
	}
	SetSize(m_size);
}

void Sprite_Case::DestroyAllToys()
{
	pfvector<AlpoSprite *, const char *> list;
	if (g_Oberon.IsHere("Toy Closet")) {
		GetHostList(list, ToyzMatch(eMatchAll), 0);
		for (int i = 0; i < list.GetSize(); i++)
			list[i]->SetShouldIBeDeleted(true);
	}
}

void Sprite_Case::AreaMoveCode()
{
	m_door->SetDone();
	short index = m_filmstrip->GetCommentIndex(GetMainDisplayGroup());
	m_filmstrip->JumpCut(index);
	XTRect<int, long> old = GetDrawRect();
	XTRect<int, long> rect = m_filmstrip->GetBounds(index);
	rect.SetCenter(old.GetCenter());
	SetDrawRect(rect);
	FixRects(true);
}

bool Sprite_Case::PickLoadPetz()
{
	for (int i = 0; i < 2; i++)
		if (!m_pets[i]) {
			m_pick = i;
			return true;
		}
	return false;
}

void Sprite_Case::PickPetz(int which)
{
	pfvector<AlpoSprite *, const char *> list;
	m_pick = which;
	HMENU menu = g_ShlGlobals->NewPopupMenu();
	MENUITEMINFO item;
	memset(&item, 0, sizeof(item));
	char format[50], dependent[50], text[256];
	GetPetzString(0x1b5f, dependent, sizeof(dependent));
	GetPetzString(0x1b59, format, sizeof(format));
	PetzMatch(eMatchAll).ScreenList(g_Oberon.m_sprites, list, false);
	for (int i = 0; i < PetzInfo::s_AdoptedPetLoadInfo.GetSize(); i++) {
		if (!PetzInfo::s_AdoptedPetPetzInfo[i]->GetIsDependent()) {
			bool isOut = false;
			for (int j = 0; j < list.GetSize(); j++)
				if (list[j]->GetID() == PetzInfo::s_AdoptedPetLoadInfo[i].m_id) {
					isOut = true;
					break;
				}
			sprintf(text, format, PetzInfo::s_AdoptedPetLoadInfo[i].m_file, PetzInfo::GetBreedText(i));
			if (PetzInfo::s_AdoptedPetPetzInfo[i]->m_5bbf4)
				strcat(text, dependent);
			item.cbSize = sizeof(item);
			item.fMask = MIIM_STATE | MIIM_ID | MIIM_CHECKMARKS | MIIM_TYPE | MIIM_DATA;
			item.fType = MFT_STRING;
			item.fState = isOut ? MFS_DISABLED : MFS_ENABLED;
			item.wID = PetzInfo::s_AdoptedPetLoadInfo[i].m_id;
			item.hSubMenu = 0;
			XDib *picture = PetzInfo::s_AdoptedPetPetzInfo[i]->m_picture;
			item.hbmpChecked = picture ? picture->GetBitmap() : 0;
			item.hbmpUnchecked = PetzIcons::s_Self.GetIcon(PetzInfo::s_AdoptedPetLoadInfo[i]);
			item.dwTypeData = text;
			item.cch = strlen(text);
			item.dwItemData = (PetzInfo::s_AdoptedPetPetzInfo[i]->GetIsRunaway() ? 1 : 0) + (PetzInfo::s_AdoptedPetPetzInfo[i]->m_5bba0 ? 2 : 0) + 4;
			InsertMenuItem(menu, i, TRUE, &item);
		}
	}
	XTPoint<int> at;
	at.x = m_buttons[m_pick ? 1 : 0].right;
	at.y = m_buttons[m_pick ? 1 : 0].top;
	ClientToScreen(g_ShlGlobals->m_window, (POINT *)&at);
	PopUpMenu(at);
}


bool Sprite_Case::LoadPetz(int id, bool comesIn, bool warn, bool)
{
	ImportConfirm confirm;	// here as in Import.cpp: it shares no place with the error below
	char path[MAX_PATH + 1024];
	int which = m_pick;
	if (g_Oberon.FindPet(id)) {
		m_pick = -1;
		return false;
	}
	g_ShlGlobals->m_368 = (Rand(30) + 15) * 14;
	g_ShlGlobals->m_364 = g_ShlGlobals->m_360;
	m_pick = -1;
	SetDirty(true);
	int i;
	for (i = 0; i < PetzInfo::s_AdoptedPetLoadInfo.GetSize(); i++) {
		if (id == PetzInfo::s_AdoptedPetLoadInfo[i].m_id) {
			if ((PetzInfo::s_AdoptedPetLoadInfo[i].m_type == 1 && g_ShlGlobals->m_runMode == 0)
				|| (PetzInfo::s_AdoptedPetLoadInfo[i].m_type == 0 && g_ShlGlobals->m_runMode == 1)) {
				if (warn)
					WarnErr::WarningMessageString2((ErrorType)0x39, PetzInfo::s_AdoptedPetLoadInfo[i].m_type == 1 ? "Dogz" : "Catz",
						PetzInfo::s_AdoptedPetLoadInfo[i].m_type == 1 ? "Dogz II" : "Catz II", 0x159a, 0x1589, MB_ICONINFORMATION, true);
				return false;
			}
			if (PetzInfo::s_AdoptedPetLoadInfo[i].m_flags & 0xc00) {
				confirm.name = PetzInfo::s_AdoptedPetLoadInfo[i].m_file;
				confirm.isDog = PetzInfo::s_AdoptedPetLoadInfo[i].m_type == 1;
				g_DlgGlobals->m_dialogs++;
				int result = DialogBoxParam(g_ShlGlobals->m_instance, MAKEINTRESOURCE(0xa7), g_ShlGlobals->m_window,
					(DLGPROC)ImportConfirmDlgProc, (LPARAM)&confirm);
				PetzInfo::s_AdoptedPetPetzInfo[i]->m_5bba0 = result == IDNO;
				PetzInfo::s_AdoptedPetLoadInfo[i].m_flags &= ~0xc00;
				PetzInfo::s_AdoptedPetPetzInfo[i]->m_5bba4->SetFemale(PetzInfo::s_AdoptedPetPetzInfo[i]->m_5bba0);
			}
			m_pets[which] = NewPet(PetzInfo::s_AdoptedPetLoadInfo[i].m_displayName, PetzInfo::s_AdoptedPetLoadInfo[i].m_count);
			if (m_pets[which]) {
				try {
					DeleteObject(m_pets[which]->m_petzInfo);
					m_pets[which]->m_petzInfo = XTSmartPtr<PetzInfo *>(PetzInfo::s_AdoptedPetPetzInfo[i]);
					m_pets[which]->InitBreedSprite(PetzInfo::s_AdoptedPetLoadInfo[i], !comesIn);
				} catch (ErrorType error) {
					DeleteObject(m_pets[which]);
					if (error != 6 && error != 0x46)
						throw;
					if (warn) {
						sprintf(path, "%s%s", g_ShlGlobals->m_rootPath, XApex::theirErrorParamString1);
						if (error == 6)
							WarnErr::WarningMessageString2((ErrorType)0x2e, path, PetzInfo::s_AdoptedPetLoadInfo[i].m_file,
								0x159a, 0x159b, WARNERR_DEFAULT_STYLE, true);
						else
							WarnErr::WarningMessageString2((ErrorType)0x46, PetzInfo::s_AdoptedPetLoadInfo[i].m_file, path,
								0x159a, 0x15b3, WARNERR_DEFAULT_STYLE, true);
					}
					return false;
				}
				if (comesIn)
					m_pets[which]->PushLayeredUAction((UAction)0x265, 1, 2);
				return true;
			}
			break;
		}
	}
	if (warn) {
		sprintf(path, "%s%s", g_ShlGlobals->m_rootPath, PetzInfo::s_AdoptedPetLoadInfo[i].m_displayName);
		WarnErr::WarningMessageString2(PetzInfo::s_AdoptedPetLoadInfo[i].m_flags & 1 ? (ErrorType)0x2d : (ErrorType)0x2e, path,
			PetzInfo::s_AdoptedPetLoadInfo[i].m_file, 0x159a, 0x159b, WARNERR_DEFAULT_STYLE, true);
	}
	return false;
}

void Sprite_Case::GetIconList(pfvector<XTSmartPtr<AlpoSprite *>, const char *> &list) const
{
	list.SetNull();
	list.SetN(2);
	for (int i = 0; i < 2; i++)
		list[i] = m_pets[i];
}

void Sprite_Case::SetIconList(const pfvector<XTSmartPtr<AlpoSprite *>, char const *> &list)
{
	if (list.GetSize())
		for (int i = 0; i < 2; i++)
			m_pets[i] = (PetSprite *)(AlpoSprite *)list[i];
}

void Sprite_Case::FixIconList(PetSprite *from, PetSprite *to)
{
	for (int i = 0; i < 2; i++)
		if (m_pets[i] == from) {
			m_pets[i] = to;
			break;
		}
}

void Sprite_Case::AddAlpoExtraCode(AlpoSprite &sprite)
{
	if (sprite.GetCleanUpOrder() == 1)
		sprite.SetCleanUpOrder((ECleanUpOrder)0);
	if (sprite.GetAdjValue((EAdj)14) == 1)
		sprite.SetAdjValue((EAdj)14, 0);
	AlpoSprite::AddAlpoExtraCode(sprite);
}

short Sprite_Case::GetButtIndex(int i)
{
	return m_filmstrip->GetCommentIndex(c_CaseButtCmnt[i]) + m_buttonFrames[i] + (i == 4 && m_size == 1 ? 2 : 0);
}

short Sprite_Case::GetIconIndex(int i)
{
	return m_filmstrip->GetCommentIndex(c_CaseIconCmnt[i]);
}

void Sprite_Case::Draw(XTRect<int, long> *place, XTRect<int, long> *clip, XDrawPort *port, EStackDraw stack)
{
	pfvector<AlpoSprite *, const char *> list;
	int i;
	AlpoSprite::Draw(place, clip, port, stack);
	for (i = 0; i < 5; i++) {
		switch (i) {
		case 0:
		case 1:
			{
				char name[256];
				XTRect<int, long> room;
				m_filmstrip->DrawFilmstripImage(GetButtIndex(i), port, &m_buttons[i], &m_buttons[i], 0xfd, false);
				if (m_pets[i]) {
					m_pets[i]->GetCaseIcon().DrawFilmstripImage(m_buttonFrames[i], port, &m_icons[i], &m_icons[i], 0xfd, false);
					room = m_buttons[i];
					room.Offset(0, m_buttonFrames[i]);
					room.left = m_icons[i].right;
					strcpy(name, m_pets[i]->m_loadInfo.m_file);
				} else {
					room = m_buttons[i];
					room.Offset(m_buttonFrames[i], m_buttonFrames[i]);
					strcpy(name, "Pick A Pet");
				}
				XTRect<int, long> rect;
				rect = port->GetTextRect(name, 1, 1);
				rect.CenterOn(room);
				if (rect.left < room.left)
					rect.Offset(room.left - rect.left, 0);
				port->XDrawText(name, &rect, 0xf5, -1, 1, 1, Width(room));
			}
			break;
		case 2:
		case 3:
		case 4:
			m_filmstrip->DrawFilmstripImage(GetButtIndex(i), port, &m_buttons[i], &m_buttons[i], 0xfd, false);
			break;
		}
	}
	if (m_size == 1) {
		GetHostList(list, ToyzMatch(eMatchAll), 1);
		for (i = 0; i < m_count; i++)
			if (list[i])
				list[i]->DrawAwayFrameTo(port);
	}
	m_door->DrawStacked(port, (EStackDraw)0);
}
