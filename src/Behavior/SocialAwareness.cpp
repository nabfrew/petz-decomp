// What a pet notices of the sprites around it, and how it makes others ill. The name of the file is guessed, from
// the class.
#include "PetzCommon.h"
#include <stdlib.h>
#include "XStruct.h"
#include "Sprites.h"
#include "Affinity.h"
#include "ShlGlobals.h"
#include "Oberon.h"
#include "CursorSprite.h"
#include "MouseSprite.h"
#include "PetzMatch.h"
#include "MiceMatch.h"
#include "XBrain.h"

SocialAwareness &SocialAwareness::Init()
{
	m_0000 = 300;
	m_0004 = 150;
	m_0008 = 70;
	m_000c = m_0008;
	m_0010 = 0;
	m_noticed.SetNull();
	m_0974 = 0;
	m_0978 = 0;
	m_0988 = 0;
	m_0998 = 0;
	return *this;
}

void PetSprite::HandleSocialAwareness()
{
	XTRect<int, long> rect = GetSpriteDrawRect1(this);
	XTRect<int, long> nearRect = GetSpriteDrawRect1(this);
	rect.Size(m_internals.m_0134.m_0000, m_internals.m_0134.m_0000);
	nearRect.Size(m_internals.m_0134.m_0004, m_internals.m_0134.m_0004);
	XTRect<int, long> farRect = rect;
	int more = AmICatlike() ? 500 : 200;
	farRect.Size(more, more);
	if (m_internals.m_0134.m_0988) {
		if (m_3378 && m_3378 != m_internals.m_0134.m_0988)
			m_internals.m_0134.m_0988 = 0;
		else if (g_ShlGlobals->m_360 - GetFrameLastNoticed(m_internals.m_0134.m_0988->GetID()) > m_internals.m_0134.m_0010) {
			m_internals.m_0134.m_0988 = 0;
			SetHeadTracking(true, m_internals.m_0134.m_0998, (HeadTrackMode)0, 2500, false);
		}
	}
	pfvector<PetSprite *, const char *> pets;
	GetAlpoList(pets, PetzMatch((EMatch)0), 0);
	int i;
	for (i = 0; i < pets.GetSize(); i++) {
		if (pets[i] == this)
			continue;
		XTRect<int, long> other = GetSpriteDrawRect1(pets[i]);
		if (rect.DoesIsect(other) && m_state != 14 && pets[i]->m_state != 14 && pets[i]->m_state != 16
			&& g_ShlGlobals->m_360 - GetFrameLastNoticed(pets[i]->GetID()) > m_internals.m_0134.m_000c) {
			PushEvent((EventName)19, g_EmptySprite, pets[i]);
			SetFrameLastNoticed(pets[i]->GetID(), g_ShlGlobals->m_360);
			if (m_internals.m_009c && nearRect.DoesIsect(other) && !m_internals.m_0134.m_0988) {
				m_internals.m_0134.m_0988 = pets[i];
				m_internals.m_0134.m_0010 = rand2(10, 30);
				m_internals.m_0134.m_0998 = (AlpoSprite *)(XSprite *)m_3378;
				SetHeadTracking(true, pets[i], (HeadTrackMode)0, 2500, false);
				m_internals.m_0134.m_000c = m_internals.m_0134.m_0008 + rand2(-1, 4);
			}
		}
	}
	pfvector<XTSmartPtr<AlpoSprite *>, const char *> toys;
	int event = -1;
	if (!m_recentFlags.m_0009 && m_internals.m_0018 % 42) {
		if (m_internals.m_0018 % 5 == 0) {
			event = 20;
			AlpoSprite *grabbed = s_UserGrab;
			if (grabbed && !grabbed->GetIsPetz())
				toys.Append(grabbed);
			pfvector<XTSmartPtr<AlpoSprite *>, const char *> mice(5);
			int count = GetAlpoList(mice, MiceMatch((EMatch)0), 0);
			for (i = 0; i < count; i++) {
				if (((MouseSprite *)(AlpoSprite *)mice[i])->m_state != 1 && mice[i]->GetDrawRect().DoesIsect(g_ShlGlobals->m_screen))
					toys.Append(mice[i]);
			}
		}
	} else {
		GetAllToys(false, 0, toys, false, false);
		event = m_state == 10 ? 21 : 19;
	}
	for (i = 0; i < toys.GetSize(); i++) {
		if (!toys[i] || IsSpriteInShelf1(toys[i]) || (IsSpriteInStrongContainer1(toys[i]) && !toys[i]->GetRooted()))
			continue;
		XTPoint<int> point = GetSpriteLocation1(toys[i]);
		if ((IsThisAMouse(toys[i]) || toys[i]->GetAdjValue((EAdj)36) > 50) ? farRect.Contains(point) : nearRect.Contains(point)) {
			if (g_ShlGlobals->m_360 - GetFrameLastNoticed(toys[i]->GetID()) > m_internals.m_0134.m_000c || event == 20 || event == 21) {
				AlpoSprite *grabbed = s_UserGrab;
				if (toys[i] != grabbed || m_internals.m_0134.m_0978 != grabbed || g_ShlGlobals->m_360 - m_internals.m_0134.m_0974 >= 70) {
					PushEvent((EventName)event, toys[i], g_CursorSprite);
					if (toys[i] == grabbed) {
						m_internals.m_0134.m_0974 = g_ShlGlobals->m_360;
						m_internals.m_0134.m_0978 = grabbed;
					}
				}
				SetFrameLastNoticed(toys[i]->GetID(), g_ShlGlobals->m_360);
				if (m_internals.m_009c && !m_internals.m_0134.m_0988) {
					m_internals.m_0134.m_0988 = (AlpoSprite *)toys[i];
					m_internals.m_0134.m_0010 = rand2(10, 30);
					m_internals.m_0134.m_0998 = (AlpoSprite *)(XSprite *)m_3378;
					SetHeadTracking(true, (AlpoSprite *)toys[i], (HeadTrackMode)0, 2500, false);
					m_internals.m_0134.m_000c = m_internals.m_0134.m_0008 + rand2(-1, 4);
				}
			}
		}
	}
}

void PetSprite::StopAnySocialDiversion()
{
	m_internals.m_009c = false;
	if (m_internals.m_0134.m_0988) {
		m_internals.m_0134.m_0988 = 0;
		if (!m_3378 || m_3378 == m_internals.m_0134.m_0988) {
			if (!m_internals.m_0134.m_0998)
				LookForward();
			else
				SetHeadTracking(true, m_internals.m_0134.m_0998, (HeadTrackMode)0, 2500, false);
		}
	}
}

long PetSprite::GetFrameLastNoticed(short id)
{
	for (int i = 0; i < 300; i++) {
		if (!m_internals.m_0134.m_noticed[i].m_id)
			break;
		if (id == m_internals.m_0134.m_noticed[i].m_id)
			return m_internals.m_0134.m_noticed[i].m_frame;
	}
	return -1000;
}

void PetSprite::SetFrameLastNoticed(short id, long frame)
{
	int i;
	for (i = 0; i < 300; i++) {
		if (!m_internals.m_0134.m_noticed[i].m_id)
			break;
		if (id == m_internals.m_0134.m_noticed[i].m_id) {
			m_internals.m_0134.m_noticed[i].m_frame = frame;
			return;
		}
	}
	if (i < 300) {
		m_internals.m_0134.m_noticed[i].m_frame = frame;
		m_internals.m_0134.m_noticed[i].m_id = id;
	}
}

void PetSprite::InfectOthers(bool often)
{
	XTSmartPtr<CharacterSprite *> other;
	if (GetOtherSuitablePet(other, (EChrz)-1)) {
		CharacterSprite *sprite = other;
		if (!sprite)
			return;
		PetSprite *pet = (PetSprite *)sprite;
		XTRect<int, long> rect = GetSpriteDrawRect1(this);
		XTRect<int, long> petRect = GetSpriteDrawRect1(sprite);
		if (rect.DoesIsect(petRect)) {
			if (often && percentChance(20) || percentChance(1))
				pet->m_petzInfo->m_biorhythms[3].Increment(often ? 5 : 1);
			if (often && percentChance(20) || percentChance(1))
				pet->m_petzInfo->m_biorhythms[5].Increment(often ? 5 : 1);
		}
	}
}
