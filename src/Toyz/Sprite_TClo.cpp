// The closet for the toys (`Sprite_TClo`).
#include "PetzCommon.h"
#include <stdlib.h>
#include "XStruct.h"
#include "PfVector.h"
#include "XLibraryList.h"
#include "XStateMachine.h"
#include "XDLink.h"
#include "PetSprite.h"
#include "MouseSprite.h"
#include "CursorSprite.h"
#include "ToySprite.h"
#include "Sprite_Util.h"
#include "Sprite_Case.h"
#include "CDataFile.h"
#include "ToyzMatch.h"
#include "DLLName.h"
#include "DownloadInfo.h"
#include "Filmstrip.h"
#include "LoadInfo.h"
#include "Oberon.h"
#include "Area.h"
#include "ShlGlobals.h"
#include "XCursor.h"
#include "DxSound.h"
#include "Sprite_TClo.h"

static const char c_TClo_ListSizeKey[] = "Toy Closet's ListSize";
static const char c_TClo_NameInfoKey[] = "Toy Closet's NameInfo";
// how far above the lower end of its spot a thing hangs, by row
static const int c_TClo_SpotOffs[] = { 7, 8, 10, 10, 10 };
static const char *c_TClo_ButtCmnt[] = { "ButtA", "ButtB" };

Sprite_TClo *g_TClo = 0;

Sprite_TClo::Sprite_TClo()
{
	m_clipable = false;
	m_grabable = false;
	m_photable = false;
	m_physical = false;
	m_saveable = false;
	for (int i = 0; i < 2; i++) {
		m_buttons[i].SetNull();
		m_buttonFrames[i] = 0;
		m_presses[i] = 0;
		m_isOutside[i] = false;
	}
	m_3ca0.SetNull();
	m_toys.SetNull();
	m_isNew.SetNull();
	m_pictures.SetNull();
	m_wantsLoad = true;
	m_first = 0;
	m_place.SetNull();
	m_clip.SetNull();
	m_columns = 8;
	m_rows = 5;
	m_columnWidth = 0;
	m_rowHeight = 0;
	m_spots.SetFull(40);
	m_waits.SetSize(m_columns * m_rows).SetFull();
}

Sprite_TClo::~Sprite_TClo()
{
	KillToyzData();
}

void Sprite_TClo::InitTClo(short id, const XLibraryList *libraries)
{
	m_libraries = libraries ? libraries->Clone() : 0;
	InitAlpoSprite(LoadInfo(id, "Toy Closet"), (EType)4);
	m_3b70 = -50000;
	m_3b7c = true;
	if (m_136 != true) {
		m_isDirty = true;
		m_isMoved = true;
		m_136 = true;
	}
	SetAdjValue((EAdj)6, 9);
	SetAdjValue((EAdj)7, 12);
	SetAdjValue((EAdj)8, 100);
	SetAdjValue((EAdj)9, 100);
	SetAdjValue((EAdj)10, 100);
	m_filmstrip = new Filmstrip(m_libraries);
	m_filmstrip->LoadFilmstrip("\\Art\\Sprites\\Area\\ToyCloset\\TClo.flm");
	m_filmstrip->JumpCut("SizeA");
	SetDrawRect(m_filmstrip->GetBounds("SizeA"));
	XSoundInit("\\Art\\Sprites\\Case\\Sounds_Case.txt");
	g_Oberon.AddAlpo(*this);
	InitHost((EOpen)0, false, 0);
	FixRects(false);
}

// Guessed, name and place: RunAlways has one inline call more than its code shows, behind SetZero, and the same four
// arguments stand in all three places.
inline void Sprite_TClo::PlayClosetSound(int index) { PlaySoundIndex(index, false, 100, 0, 0); }

void Sprite_TClo::RunAlways()
{
	AlpoSprite::RunAlways();
	if (m_wantsLoad) {
		m_wantsLoad = false;
		m_waits.SetZero();
		KillToyzData();
		LoadToyzData();
		SetDirty(true);
	}
	for (int i = 0; i < m_waits.GetSize(); i++) {
		if (m_waits[i] == 1) {
			PlayClosetSound(1);
			SetDirty(true);
		}
		m_waits[i] = max(0, m_waits[i] - 1);
	}
}

void Sprite_TClo::RunClicks()
{
	int i;
	AlpoSprite::RunClicks();
	if (!s_UserGrab && (!s_UserStop || s_UserStop == this)) {
		XTPoint<int> mouse = g_ShlGlobals->GetMouse(0);
		if (g_ShlGlobals->m_2da[0] && !g_ShlGlobals->m_2da[1]) {
			if (m_place.Contains(mouse)) {
				for (i = 0; i < m_spots.GetSize(); i++) {
					if (IsOnFullSpot(i, mouse)) {
						int piece = m_first * m_rows + i;
						if (piece >= 0 && piece < m_toys.GetSize()) {
							ToySprite *toy = dynamic_cast<ToySprite *>(XDownload::DLLNew((ELoadType)2,
								m_toys[piece].m_displayName, m_toys[piece].m_count));
							if (toy) {
								toy->InitToy(true, 0);
								BannerAble::s_BEvent = toy->m_banners[0];
								toy->SetGrabbing(g_CursorSprite, 0);
								toy->PlayFoleySound((EFoleySound)0, (EFlavor)-1);
								XCursor::theirCursor->JumpCutToCursor((CursorType)0, false);
								XCursor::theirCursor->PushTransitionToNeutral(toy->GetGrabCurs());
								g_Oberon.MoveAlpoToHost(*toy, *this, -1);
								g_Oberon.MoveAlpoToHere(*toy, -1);
								g_ShlGlobals->m_49c = 10;
								m_waits[i] = 14;
								m_isNew[piece] = false;
								SetDirty(true);
								break;
							}
						}
					}
				}
			}
			for (i = 0; i < 2; i++) {
				if (m_buttons[i].Contains(mouse)) {
					g_ShlGlobals->m_49c = 10;
					m_presses[i]++;
					m_buttonFrames[i]++;
					m_holdTime = 0;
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
			for (i = 0; i < 2; i++) {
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
		for (i = 0; i < 2; i++) {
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
		if (m_presses[0] == 1) {
			if (m_holdTime % 4 == 0) {
				int first = m_first;
				m_first--;
				if (m_first < 2 - m_columns)
					m_first = 2 - m_columns;
				if (first != m_first) {
					PlayClosetSound(0);
					SetDirty(m_clip, true);
					m_waits.SetZero();
				}
			}
			m_holdTime++;
		}
		if (m_presses[0] == 2)
			m_presses[0] = 0;
		if (m_presses[1] == 1) {
			if (m_holdTime % 4 == 0) {
				int first = m_first;
				m_first++;
				if (m_first > m_toys.GetSize() / m_rows - 1)
					m_first = m_toys.GetSize() / m_rows - 1;
				if (first != m_first) {
					PlayClosetSound(0);
					SetDirty(m_clip, true);
					m_waits.SetZero();
				}
			}
			m_holdTime++;
		}
		if (m_presses[1] == 2)
			m_presses[1] = 0;
	} else {
		for (i = 0; i < 2; i++) {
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

void Sprite_TClo::RunUpdate()
{
	AlpoSprite::RunUpdate();
	FixRects(false);
}

void Sprite_TClo::FixRects(bool force)
{
	if (GetMoved() || force) {
		SetMoved(false);
		XTPoint<int> offset = GetDrawRect().GetTL() - m_filmstrip->GetBounds(m_filmstrip->GetIndex()).GetTL();
		m_place = m_filmstrip->GetBounds("ToysA");
		m_place.Move(offset);
		m_clip = m_place;
		m_clip.bottom += 20;
		m_columnWidth = Width(m_place) / (m_columns - 1) + 1;
		m_rowHeight = Height(m_place) / m_rows + 1;
		int i;
		for (i = 0; i < m_spots.GetSize(); i++)
			m_spots[i].Set(GetColumn(i) * m_columnWidth - m_columnWidth / 2 + m_place.left - 2,
				GetRow(i) * m_rowHeight + m_place.top,
				(GetColumn(i) + 1) * m_columnWidth - m_columnWidth / 2 + m_place.left - 2,
				(GetRow(i) + 1) * m_rowHeight + m_place.top);
		for (i = 0; i < 2; i++) {
			m_buttons[i] = m_filmstrip->GetBounds(c_TClo_ButtCmnt[i]);
			m_buttons[i] += offset;
		}
	}
}

EDrop Sprite_TClo::GetDropTest(const AlpoSprite &sprite) const
{
	if (m_place.Contains(sprite.GetDrawPoint()) || m_place.Contains(g_ShlGlobals->GetMouse(0))) {
		if ((sprite.GetCaseable() || !sprite.GetSaveable()) && !sprite.GetContainsPet())
			return (EDrop)2;
		if (GetHostArea(*this))
			return (EDrop)1;
	}
	return (EDrop)0;
}

bool Sprite_TClo::MoveAlpoInside(AlpoSprite &sprite, AlpoSprite *user)
{
	if (sprite.GetIsToyz()) {
		int i;
		for (i = 0; i < m_putBack.GetSize(); i++)
			if (m_putBack[i] == sprite.m_loadInfo.m_id)
				break;
		if (i == m_putBack.GetSize()) {
			short id = sprite.m_loadInfo.m_id;
			m_putBack.AppendAllocate() = id;
		}
		sprite.SetShouldIBeDeleted(true);
		if (user)
			sprite.PlayFoleySound((EFoleySound)1, (EFlavor)-1);
		return true;
	}
	return false;
}

// Guessed name; that there is such a function as NewToy in Host.cpp: only so are all calls of LoadToyzData those of the exe.
static inline Filmstrip *NewPicture(const char *name, int count)
{
	return dynamic_cast<Filmstrip *>(XDownload::DLLNew((ELoadType)3, name, count));
}

void Sprite_TClo::LoadToyzData()
{
	int size = 0;
	pfvector<DLLName, const char *> names;
	pfvector<LoadInfo, const char *> added;
	pfvector<LoadInfo, const char *> known;
	XCursor::theirCursor->JumpCutToCursor((CursorType)-99, false);
	g_DataFile.GetInstData(c_TClo_ListSizeKey, &size, sizeof(size), REG_BINARY, false);
	if (size > 0) {
		names.SetN(size);
		g_DataFile.GetInstData(c_TClo_NameInfoKey, names.m_data, size * sizeof(DLLName), REG_BINARY, false);
	}
	int i;
	for (i = 0; i < DownloadInfo::s_DownloadedToyz.GetSize(); i++) {
		LoadInfo &info = DownloadInfo::s_DownloadedToyz[i];
		if ((info.m_flags & 2) && !info.IsClothingSpec()) {
			int j;
			for (j = 0; j < names.GetSize(); j++)
				if (strcmp(info.m_displayName, names[j].m_name) == 0)
					break;
			if (j == names.GetSize())
				added.Append(info);
			else
				known.Append(info);
		}
	}
	// the new ones in the middle
	for (i = 0; i < (known.GetSize() + 1) / 2; i++) {
		m_toys.Append(known[i]);
		m_isNew.Append(pffalse);
	}
	for (int k = 0; k < added.GetSize(); k++) {
		DLLName name;
		strcpy(name.m_name, added[k].m_displayName);
		names.Append(name);
		m_toys.Append(added[k]);
		m_isNew.Append(!(added[k].m_flags & 1));
	}
	for (; i < known.GetSize(); i++) {
		m_toys.Append(known[i]);
		m_isNew.Append(pffalse);
	}
	size = names.GetSize();
	if (size > 0) {
		g_DataFile.SetInstData(c_TClo_ListSizeKey, &size, sizeof(size), REG_BINARY);
		g_DataFile.SetInstData(c_TClo_NameInfoKey, names.m_data, names.GetSize() * sizeof(DLLName), REG_BINARY);
	} else {
		g_DataFile.DelInstData(c_TClo_ListSizeKey);
		g_DataFile.DelInstData(c_TClo_NameInfoKey);
	}
	for (i = 0; i < m_toys.GetSize(); i++)
		m_pictures.Append(NewPicture(m_toys[i].m_displayName, m_toys[i].m_count));
	m_first = m_toys.GetSize() / m_rows / 2 - m_columns / 2;
	g_ShlGlobals->m_2c4 = true;
}

void Sprite_TClo::KillToyzData()
{
	m_toys.SetNull();
	m_isNew.SetNull();
	m_pictures.DeletePointers().SetNull();
}

void Sprite_TClo::NukeToyz()
{
	pfvector<XTSmartPtr<AlpoSprite *>, const char *> sprites;
	GetAlpoList(*(Area *)g_Oberon.m_0004, sprites, ToyzMatch(eMatchAll), 8);
	for (int i = 0; i < sprites.GetSize(); i++)
		if (sprites[i] && sprites[i]->GetAdjValue((EAdj)4) == -1 && !sprites[i]->GetContainsPet())
			MoveAlpoInside(*sprites[i], 0);
}

void Sprite_TClo::Draw(XTRect<int, long> *clip, XTRect<int, long> *, XDrawPort *port, EStackDraw)
{
	for (int i = 0; i < m_spots.GetSize(); i++) {
		int piece = m_first * m_rows + i;
		if (piece >= 0 && piece < m_toys.GetSize() && m_pictures[piece] && m_pictures[piece]->GetFilmstripLoaded()
			&& m_waits[i] == 0) {
			short frame = m_pictures[piece]->GetCommentIndex("AwayA") + i % m_rows;
			XTRect<int, long> place;
			place = m_pictures[piece]->GetBounds(frame);
			place.CenterOn(m_spots[i]);
			place.Offset(0, m_spots[i].bottom - c_TClo_SpotOffs[i % m_rows] - place.bottom);
			if (place.DoesIsect(*clip))
				m_pictures[piece]->DrawFilmstripImage(frame, port, &place, &m_clip, 0xfd, false);
		}
	}
	for (int j = 0; j < m_spots.GetSize(); j++) {
		if (j < m_rows || j >= m_spots.GetSize() - m_rows)
			continue;
		int piece = m_first * m_rows + j;
		if (piece >= 0 && piece < m_toys.GetSize() && m_isNew[piece]) {
			short frame = m_filmstrip->GetCommentIndex("NewsA") + j % m_rows;
			XTRect<int, long> place;
			place = m_filmstrip->GetBounds(frame);
			place.CenterOn(m_spots[j]);
			place.Offset(0, m_spots[j].bottom - c_TClo_SpotOffs[j % m_rows] - place.bottom);
			if (place.DoesIsect(*clip))
				m_filmstrip->DrawFilmstripImage(frame, port, &place, &m_clip, 0xfd, false);
		}
	}
	for (int k = 0; k < 2; k++)
		if (m_buttons[k].DoesIsect(*clip)) {
			short frame = m_filmstrip->GetCommentIndex(c_TClo_ButtCmnt[k]) + m_buttonFrames[k];
			m_filmstrip->DrawFilmstripImage(frame, port, &m_buttons[k], &m_buttons[k], 0xfd, false);
		}
}
