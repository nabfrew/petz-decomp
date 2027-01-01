// The hand of the player (`CursorSprite`).
#include "PetzCommon.h"
#include <stdlib.h>
#include "XStruct.h"
#include "Sprites.h"
#include "Affinity.h"
#include "Area.h"
#include "BannerSprite.h"
#include "CursorSprite.h"
#include "DxSound.h"
#include "LoadInfo.h"
#include "MouseSprite.h"
#include "Oberon.h"
#include "PetSprite.h"
#include "PetzMatch.h"
#include "ShlGlobals.h"
#include "Sprite_Util.h"
#include "XBrain.h"
#include "XCursor.h"

CursorSprite *g_CursorSprite = 0;

void PushEventToAllPetz(EventName event, AlpoSprite *, AlpoSprite *, AlpoSprite *);

CursorSprite::CursorSprite()
{
	m_clipable = false;
	m_grabable = false;
	m_photable = false;
	m_physical = false;
	m_saveable = false;
}

void CursorSprite::InitCursorSprite(short id)
{
	InitAlpoSprite(LoadInfo(id, "Cursor"), (EType)4);
	XCursor::theirCursor->ResetStack((ResetCursorType)0);
	XCursor::theirCursor->PushTransitionToNeutral((CursorType)0);
	m_moves = 0;
	m_last.x = 0;
	m_last.y = 0;
	m_3cc4 = 0;
	m_gesture = (GestureType)-1;
	m_ball = 0;
	ClearCursorWigglingHistory();
	XSoundInit("\\Art\\Sprites\\Toyz\\Curs\\Sounds_Cursor.txt");
	g_Oberon.AddAlpo(*this);
}

void CursorSprite::RunUpdate()
{
	if (g_ShlGlobals->m_2ee[0] && !g_ShlGlobals->m_2d0[0]) {
		if (g_ShlGlobals->m_49c == 0) {
			if (g_ShlGlobals->m_runMode == 0)
				PlaySoundIndex(PickFrom2(3, 4), false, 100, 0, 0);
			else
				PlaySoundIndex(PickFrom3(2, 3, 4), false, 100, 0, 0);
			XCursor::theirCursor->ResetStack((ResetCursorType)0);
			XCursor::theirCursor->PushStoredAction((CursorSequence)15, 1);
			XCursor::theirCursor->PushTransitionToNeutral((CursorType)0);
			PushEventToAllPetz((EventName)47, g_EmptySprite, g_CursorSprite, 0);
		}
	} else if (!g_ShlGlobals->m_2da[0] && !g_ShlGlobals->m_2d0[0])
		XCursor::theirCursor->PushTransitionToNeutral((CursorType)0);
	g_ShlGlobals->m_49c = max(0, g_ShlGlobals->m_49c - 1);
	HandleCursorWiggling();
}

const XTRect<int, long> &CursorSprite::SetDrawRect(const XTRect<int, long> &place)
{
	XCursor::theirCursor->SetCursorPosition(place.GetCenter());
	return AlpoSprite::SetDrawRect(place);
}

XTPoint<int> CursorSprite::SetDrawPoint(XTPoint<int> point)
{
	XCursor::theirCursor->SetCursorPosition(point);
	return AlpoSprite::SetDrawPoint(point);
}

XTPoint<int> CursorSprite::SetDrawPointForSpriteOnly(XTPoint<int> point)
{
	return AlpoSprite::SetDrawPoint(point);
}

void CursorSprite::PlayCursorAnimation(CursorSequence sequence)
{
	switch (sequence) {
	case 10:
		PlaySoundIndex(Random() % 4 + 10, false, 100, 0, 0);
		break;
	case 11:
	case 14:
		PlaySoundIndex(Random() % 4 + 14, false, 100, 0, 0);
		break;
	}
	XCursor::theirCursor->PushStoredAction(sequence, 1);
}

// guessed name and form: ticks without a move after which the pets are told, 1 or 5 minutes
inline int GetStillTime()
{
	return (g_ShlGlobals->m_shellMode && g_ShlGlobals->m_30 ? 60 : 300) * 14;
}

// Moving the hand fast to and fro calls the pets or, if one is to be taught, shows it the gesture.
void CursorSprite::HandleCursorWiggling()
{
	if (m_gesture != -1 && XCursor::theirCursor->IsCursorStackEmpty()) {
		m_gesture = (GestureType)-1;
		m_ball = 0;
	}
	if (m_moves >= 20) {
		int same = 0, changes = 0;
		m_3cd0 = true;
		for (int i = 0; i < 19; i++) {
			if (m_directions[i] != m_directions[i + 1]) {
				if (same < 4)
					changes++;
				same = 0;
				m_3cd0 = false;
			} else
				same++;
		}
		if (changes >= 10) {
			pfvector<AlpoSprite *, const char *> pets;
			bool isPetting = false;
			GetAlpoList(*g_Oberon.m_0004, pets, PetzMatch(eMatchAll), 0);
			for (int j = 0; j < pets.GetSize(); j++)
				if (((PetSprite *)pets[j])->AmIPetting())
					isPetting = true;
			AlpoSprite *held = AlpoSprite::s_UserGrab;
			PetSprite *pet;
			if (pets.GetSize() && !isPetting && (pet = (PetSprite *)pets[0], m_gesture == -1) && pet->IsThisATrainableTreat(held)) {
				XCursor::theirCursor->ResetStack((ResetCursorType)1);
				m_ball = pet->FindBouncyBallishPropNearSprite(held);
				if (m_ball) {
					m_gesture = (GestureType)0;
					XCursor::theirCursor->PushStoredAction((CursorSequence)19, 1);
					XSoundPlay(5, m_effects, 0);
					s_BEvent = g_BannerSprite->m_banners[10];
				} else {
					m_gesture = pet->GetCurrentGesture();
					switch (m_gesture) {
					case 1:
						XCursor::theirCursor->PushStoredAction((CursorSequence)19, 1);
						XSoundPlay(8, m_effects, 0);
						s_BEvent = g_BannerSprite->m_banners[6];
						break;
					case 2:
						XCursor::theirCursor->PushStoredAction((CursorSequence)17, 1);
						XSoundPlay(9, m_effects, 0);
						s_BEvent = g_BannerSprite->m_banners[7];
						break;
					case 3:
						XCursor::theirCursor->PushStoredAction((CursorSequence)18, 1);
						XSoundPlay(6, m_effects, 0);
						s_BEvent = g_BannerSprite->m_banners[8];
						break;
					case 4:
						XCursor::theirCursor->PushStoredAction((CursorSequence)20, 1);
						XSoundPlay(7, m_effects, 0);
						s_BEvent = g_BannerSprite->m_banners[9];
						break;
					}
				}
			} else if (!isPetting) {
				if (!held)
					held = g_CursorSprite;
				else if (IsThisAMouse(held))
					((MouseSprite *)held)->m_biorhythms[1].SetVal(100);
				PushEventToAllPetz((EventName)4, held, g_CursorSprite, 0);
			}
			m_moves = 0;
			ClearCursorWigglingHistory();
		} else {
			for (int j = 0; j < 15; j++)
				m_directions[j] = m_directions[j + 5];
			m_moves = 15;
			for (j = 15; j < 20; j++)
				m_directions[j] = 0;
		}
	}
	XTPoint<int> now = g_CursorSprite->GetDrawPoint();
	if (now != m_last)
		m_3cc4 = 0;
	else {
		m_3cc4++;
		if (m_3cc4 >= GetStillTime() && m_3cc4 % GetStillTime() == 0)
			PushEventToAllPetz((EventName)49, g_EmptySprite, g_CursorSprite, 0);
	}
	if (now.x < m_last.x) {
		if (now.y < m_last.y)
			m_directions[m_moves] = 1;
		else
			m_directions[m_moves] = 3;
	} else {
		if (now.y < m_last.y)
			m_directions[m_moves] = 2;
		else
			m_directions[m_moves] = 4;
	}
	m_last = now;
	m_moves++;
}

void CursorSprite::ClearCursorWigglingHistory()
{
	for (int i = 0; i < 20; i++)
		m_directions[i] = 0;
}

void CursorSprite::Draw(XTRect<int, long> *, XTRect<int, long> *, XDrawPort *, EStackDraw)
{
}
