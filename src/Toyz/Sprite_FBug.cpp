// Bugs that fly through: a base, the kinds are in .toy files. It turns, lands, and comes back when it has left the screen.
#include "PetzCommon.h"
#include <stdlib.h>
#include "XStruct.h"
#include "Area.h"
#include "Filmstrip.h"
#include "Oberon.h"
#include "ShlGlobals.h"
#include "Sprite_FBug.h"

Sprite_FBug::Sprite_FBug() : m_state(eNew), m_period(0), m_count(0), m_speed(MakePoint(0, 0)), m_frames(0), m_frame(0), m_isTouched(false)
{
	m_physical = false;
	m_caseable = false;
	m_baskable = false;
	m_holeable = false;
	m_presable = false;
	m_saveable = false;
	m_grabable = false;
}

Sprite_FBug::~Sprite_FBug()
{
}

#define TOY_DIR "\\Art\\Sprites\\Toyz\\"

void Sprite_FBug::InitToyResources()
{
	char tag[256];
	char file[256];
	LoadString(*(m_libraries ? m_libraries->GetInstanceList() : &s_NullLibInstance), 1002, tag, sizeof(tag));
	sprintf(file, "%s%s\\%s.flm", TOY_DIR, tag, tag);
	m_filmstrip = new Filmstrip(m_libraries);
	m_filmstrip->LoadFilmstrip(file);
	m_filmstrip->SetIndex(0);
	sprintf(file, "%s%s\\Sounds_%s.txt", TOY_DIR, tag, tag);
	XSoundInit(file);
	sprintf(file, "%s%s\\BEvent_%s.txt", TOY_DIR, tag, tag);
	GetBannerDataFromFile(file, m_banners);
}

int StandardJiggle()
{
	return Random() % 5 - 2;
}

void Sprite_FBug::DoJiggle()
{
	int y = 0, x = 0;
	switch (m_state) {
	case eFlyLeft:
		y = m_speed.y + StandardJiggle();
		x = Random() % 3 - m_speed.x - 1;
		break;
	case eFlyRight:
		x = Random() % 3 + m_speed.x - 1;
		y = m_speed.y + StandardJiggle();
		break;
	case eRightToFront:
		x = (m_frames - m_frame) * m_speed.x / m_frames + Random() % 3 - 1;
		y = m_speed.y + StandardJiggle();
		break;
	case eLeftToFront:
		x = 1 - (m_frames - m_frame) * m_speed.x / m_frames - Random() % 3;
		y = m_speed.y + StandardJiggle();
		break;
	case eFrontToRight:
		x = m_frame * m_speed.x / m_frames + Random() % 3 - 1;
		y = m_speed.y + StandardJiggle();
		break;
	case eFrontToLeft:
		x = 1 - m_frame * m_speed.x / m_frames - Random() % 3;
		y = m_speed.y + StandardJiggle();
		break;
	case eFlyFront:
		x = StandardJiggle();
		y = m_speed.y + StandardJiggle();
		break;
	case eLand:
		y = Random() % 3;
		x = StandardJiggle();
		break;
	case eSit:
		break;
	case eTakeoff:
		x = StandardJiggle();
		y = -(Random() % 3);
		break;
	}
	m_count++;
	m_frame++;
	if (m_count >= m_period)
		ComputeNewSpeed();
	XTRect<int, long> rect = GetDrawRect();
	rect.Offset(x, y);
	SetDrawRect(rect);
}

void Sprite_FBug::ComputeNewSpeed()
{
	m_period = Random() % 30 + 5;
	m_speed.x = Random() % 8 + 3;
	m_speed.y = Random() % 7 - 3;
	m_count = 0;
}

void Sprite_FBug::DoInitialSetup()
{
	XTRect<int, long> screen = g_ShlGlobals->m_screen;
	XTRect<int, long> rect = GetDrawRect();
	if (rect.right < (screen.left + screen.right) / 2) {
		m_state = eFlyRight;
		m_filmstrip->PushGroup("FlyRight");
	} else {
		m_state = eFlyLeft;
		m_filmstrip->PushGroup("FlyLeft");
	}
	m_isOnScreen = screen.DoesIsect(rect);
	PlayBugSound(eSoundStart);
	ComputeNewSpeed();
}

void Sprite_FBug::SetStripAndState(const char *group, BugState state)
{
	m_frames = m_filmstrip->GetCommentCount(group);
	m_frame = 0;
	m_filmstrip->PushGroup(group);
	m_state = state;
}

void Sprite_FBug::RandomizeDirection()
{
	int dice = Random() % 100;
	switch (m_state) {
	case eFlyLeft:
	case eFrontToLeft:
		if (dice < 70)
			SetStripAndState("FlyLeft", eFlyLeft);
		else
			SetStripAndState("LeftToFront", eLeftToFront);
		break;
	case eFlyRight:
	case eFrontToRight:
		if (dice < 70)
			SetStripAndState("FlyRight", eFlyRight);
		else
			SetStripAndState("RightToFront", eRightToFront);
		break;
	case eRightToFront:
	case eLeftToFront:
	case eFlyFront:
	case eTakeoff:
		if (dice < 20) {
			if (dice < 10)
				PlayBugSound(eSoundTurn);
			SetStripAndState("FrontToRight", eFrontToRight);
		} else if (dice < 40) {
			if (dice < 35)
				PlayBugSound(eSoundTurn);
			SetStripAndState("FrontToLeft", eFrontToLeft);
		} else {
			XTRect<int, long> rect = GetDrawRect();
			if (rect.top > g_Oberon.m_0004->GetHorizonAt(rect.GetCenter()) && dice < 70)
				SetStripAndState("Land", eLand);
			else
				SetStripAndState("FlyFront", eFlyFront);
		}
		break;
	case eLand:
	case eSit:
		if (!m_isTouched && dice >= 3)
			m_state = eSit;
		else {
			PlayBugSound(eSoundStart);
			SetStripAndState("Takeoff", eTakeoff);
		}
		break;
	}
	m_isTouched = false;
}

void Sprite_FBug::DoStateChange()
{
	XTRect<int, long> screen = g_ShlGlobals->m_screen;
	XTRect<int, long> rect = GetDrawRect();
	bool isOn = screen.DoesIsect(rect);
	bool hasLeft = m_isOnScreen && !isOn;
	m_isOnScreen = isOn;
	if (hasLeft) {
		if (rect.bottom >= screen.top && rect.top <= screen.bottom && Random() % 100 >= 3) {
			if (m_state == eFlyLeft || m_state == eFrontToLeft || m_state == eLeftToFront) {
				m_state = eFlyRight;
				m_filmstrip->PushGroup("FlyRight");
			} else if (m_state == eFlyRight || m_state == eFrontToRight || m_state == eRightToFront) {
				m_state = eFlyLeft;
				m_filmstrip->PushGroup("FlyLeft");
			}
			PlayBugSound(eSoundBack);
		} else
			SetShouldIBeDeleted(true);
	} else
		RandomizeDirection();
}

void Sprite_FBug::RunUpdate()
{
	AlpoSprite::RunUpdate();
	if (m_state == eNew)
		DoInitialSetup();
	else if (m_filmstrip->GetStackDone())
		DoStateChange();
	DoJiggle();
	UpdateFilmstripAndRect();
}

void Sprite_FBug::SetUsed(AlpoSprite *)
{
	m_isTouched = true;
}
