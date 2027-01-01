// The heart that comes when two pets fall in love, with their names on it and a button.
#include "PetzCommon.h"
#include <stdio.h>
#include <string.h>
#include "ShlGlobals.h"
#include "CursorSprite.h"
#include "Filmstrip.h"
#include "LoadInfo.h"
#include "Oberon.h"
#include "Sprite_Hart.h"
#include "XDrawPort.h"
#include "XSystem.h"

Sprite_Hart *g_Hart = 0;

static const char *c_Hart_ButtCmnt[1] = { "ButtA" };

Sprite_Hart::Sprite_Hart()
{
	m_clipable = false;
	m_grabable = false;
	m_photable = false;
	m_physical = false;
	m_saveable = false;
	for (int i = 0; i < 1; i++) {
		m_buttons[i].SetNull();
		m_frames[i] = 0;
		m_pressed[i] = 0;
		m_isOutside[i] = false;
	}
}

void Sprite_Hart::InitHart(short id)
{
	InitAlpoSprite(LoadInfo(id, "Heart"), (EType)4);
	m_3b70 = 30000;
	m_3b7c = true;
	SetAdjValue((EAdj)6, 2);
	SetAdjValue((EAdj)7, 22);
	SetAdjValue((EAdj)8, 100);
	SetAdjValue((EAdj)9, 100);
	SetAdjValue((EAdj)10, 100);
	m_filmstrip = new Filmstrip(m_libraries);
	m_filmstrip->LoadFilmstrip("\\Art\\Sprites\\Hart\\Hart.flm");
	m_filmstrip->SetIndex(0);
	SetDrawRect(m_filmstrip->GetBounds("HartA"));
	g_Oberon.AddAlpo(*this);
	FixRects(false);
}

void Sprite_Hart::RunClicks()
{
	int i;
	AlpoSprite::RunClicks();
	if (!s_UserGrab && (!s_UserStop || s_UserStop == this)) {
		XTPoint<int> mouse = g_ShlGlobals->m_mouse[0];
		if (GetDrawRect().Contains(mouse))
			s_UserStop = this;
		if (m_wait)
			return;
		if (g_ShlGlobals->m_2da[0] && !g_ShlGlobals->m_2da[1]) {
			for (i = 0; i < 1; i++) {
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
			for (i = 0; i < 1; i++) {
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
		for (i = 0; i < 1; i++) {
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
		if (XSystem::NonTestingKeyIsPressed(VK_RETURN))
			m_pressed[0] = 2;
		for (i = 0; i < 1; i++) {
			if (m_pressed[i] == 2) {
				m_pressed[i] = 0;
				switch (i) {
				case 0:
					g_Oberon.MoveAlpoToCrib(*this);
					break;
				}
			}
		}
	} else {
		for (i = 0; i < 1; i++) {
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

void Sprite_Hart::RunUpdate()
{
	AlpoSprite::RunUpdate();
	if (m_wait) {
		m_wait = max(m_wait - 1, 0);
		if (m_wait == 55)
			g_CursorSprite->PlayFoleySound((EFoleySound)17, (EFlavor)-1);
	} else
		SetDirty(m_buttons[0], true);
	UpdateFilmstripAndRect();
}

void Sprite_Hart::FixRects(bool force)
{
	if (!GetMoved() && !force)
		return;
	SetMoved(false);
	XTPoint<int> offset = GetDrawRect().GetTL() - m_filmstrip->GetBounds(m_filmstrip->GetIndex()).GetTL();
	for (int i = 0; i < 1; i++) {
		m_buttons[i] = m_filmstrip->GetBounds(c_Hart_ButtCmnt[i]);
		m_buttons[i] += offset;
	}
}

// guessed: a name that is too long ends with dots
#define SHORTEN(NAME)	{ NAME[12] = '.'; NAME[13] = '.'; NAME[14] = '.'; NAME[15] = 0; }

void Sprite_Hart::Start(const XTPoint<int> &point, const char *first, const char *second, const char *text)
{
	g_Oberon.MoveAlpoToHere(*this, -1);
	m_filmstrip->JumpCut("HartA");
	m_filmstrip->PushGroup("HartA");
	SetDrawRect(m_filmstrip->GetBounds("HartA"));
	SetDrawPoint(point);
	m_3b7c = true;
	m_wait = 70;
	strcpy(m_first, first);
	strcpy(m_second, second);
	strcpy(m_text, text);
	if (strlen(m_first) + strlen(m_second) > 24) {
		if (strlen(m_first) > strlen(m_second)) {
			SHORTEN(m_first);
			if (strlen(m_second) > 12)
				SHORTEN(m_second);
		} else {
			SHORTEN(m_second);
			if (strlen(m_first) > 12)
				SHORTEN(m_first);
		}
	}
}

short Sprite_Hart::GetButtIndex(int button)
{
	return m_filmstrip->GetCommentIndex(c_Hart_ButtCmnt[button]) + m_frames[button];
}

// Three functions in place, names guessed. Center and ShiftY have sisters in Sprite_Adpt.cpp; the small call more
// inside Center, and one behind the second Center, are shown by what Draw calls, and its number of source lines agrees.
static inline void Center(XTRect<int, long> &rect, const XTRect<int, long> &in) { rect.Move(in.GetCenter() - rect.GetCenter()); }
static inline void SetRight(XTRect<int, long> &rect, int right) { rect.right = right; }
static inline void ShiftY(XTRect<int, long> &rect, int y)
{
	rect.top += y;
	rect.bottom += y;
}

void Sprite_Hart::Draw(XTRect<int, long> *place, XTRect<int, long> *clip, XDrawPort *port, EStackDraw stack)
{
	AlpoSprite::Draw(place, clip, port, stack);
	if (m_filmstrip->GetStackDone()) {
		char text[256];
		sprintf(text, "%s and %s", m_first, m_second);
		XTRect<int, long> rect;
		rect = port->GetTextRect(text, 1, 3);
		bool isSmall = false;
		if (Width(rect) > Width(GetDrawRect())) {
			rect = port->GetTextRect(text, 1, 2);
			isSmall = true;
		}
		Center(rect, GetDrawRect());
		SetRight(rect, GetDrawRect().right);
		ShiftY(rect, -60);
		port->XDrawText(text, &rect, 0xf5, -1, 1, isSmall ? 2 : 3, 0);
		sprintf(text, "%s", m_text);
		rect = port->GetTextRect(text, 1, 3);
		isSmall = false;
		if (Width(rect) > Width(GetDrawRect())) {
			rect = port->GetTextRect(text, 1, 2);
			isSmall = true;
		}
		Center(rect, GetDrawRect());
		SetRight(rect, GetDrawRect().right);
		port->XDrawText(text, &rect, 0xf5, -1, 1, isSmall ? 2 : 3, 0);
	}
	if (!m_wait) {
		for (int i = 0; i < 1; i++) {
			switch (i) {
			case 0:
				m_filmstrip->DrawFilmstripImage(GetButtIndex(i), port, &m_buttons[i], &m_buttons[i], 0xfd, false);
				break;
			}
		}
	}
}
