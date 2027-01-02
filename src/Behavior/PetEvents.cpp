// What happens to a pet: the events of the scene, kept in a list and dealt with one after the other, most of them by
// giving the pet a goal. The name of the file is guessed.
#include "PetzCommon.h"
#include <stdlib.h>
#include "XStruct.h"
#include "Sprites.h"
#include "Affinity.h"
#include "ShlGlobals.h"
#include "GoalManager.h"
#include "Goal.h"
#include "Oberon.h"
#include "Area.h"
#include "CursorSprite.h"
#include "BannerSprite.h"
#include "VeterinaryInfo.h"
#include "EmotionToken.h"
#include "EmotionManager.h"
#include "Personality.h"
#include "VoiceRec.h"

// The other one is known to be a pet here. How the authors wrote this is not known.
#define Pet(P) ((PetSprite *)(AlpoSprite *)(P))

// guessed name
static inline bool IsDoing(PetSprite *pet, int goal) { return pet->m_goalManager->GetActiveGoalToken()->m_index == goal; }

// guessed name
static inline bool HasGoal(PetSprite *pet, int goal, AlpoSprite *sprite) { return pet->m_goalManager->GetCurrentGoalOf(goal, sprite, 0, 0) != 0; }

EventToken::EventToken()
{
}

EventToken::EventToken(int index, XTSmartPtr<AlpoSprite *> first, XTSmartPtr<AlpoSprite *> second)
	: InteractionToken(index, first, second)
{
}

EventToken::EventToken(const EventToken &other) : InteractionToken(other)
{
}

bool EventToken::IsValid() const
{
	return m_index > -1;
}

EventToken &EventToken::operator=(const EventToken &other)
{
	InteractionToken::operator=(other);
	return *this;
}

bool EventToken::operator==(const EventToken &other) const
{
	return InteractionToken::operator==(other);
}

void EventList::PushEvent(PetSprite &pet, const EventToken &token)
{
	if (token.m_index == 11) {
		m_0c = true;
		pet.HandleSpriteDestroyed(token.m_first, token.m_first->GetID());
		return;
	}
	if (GetHostArea(pet)) {
		int free = -1;
		for (int i = 0; i < m_events.GetSize(); i++) {
			if (m_events[i] == token)
				break;
			if (free < 0 && !m_events[i].IsValid())
				free = i;
		}
		if (i >= m_events.GetSize()) {
			if (free < 0)
				m_events.Append(token);
			else
				m_events[free] = token;
		}
	}
}

void PetSprite::PushEvent(EventName event, AlpoSprite *first, AlpoSprite *second)
{
	if (!first)
		first = g_EmptySprite;
	if (!second)
		second = g_EmptySprite;
	m_events.PushEvent(*this, EventToken(event, first, second));
}

void PetSprite::HandleEvents()
{
	bool isChanged = m_events.m_0c;
	for (int i = m_events.m_events.GetSize() - 1; i >= 0; i--) {
		if (m_events.m_events[i].m_index == 12) {
			AlpoSprite *sprite = m_events.m_events[i].m_first;
			HandleSpriteDestroyed(sprite, sprite->GetID());
			for (int j = m_events.m_events.GetSize() - 1; j >= 0; j--)
				if (m_events.m_events[j].IsValid() && (m_events.m_events[j].m_first == sprite || m_events.m_events[j].m_second == sprite))
					m_events.m_events[j].Initialize();
			isChanged = true;
		}
		if (m_events.m_events[i].IsValid() && (!m_events.m_events[i].m_first || !m_events.m_events[i].m_second)) {
			m_events.m_events[i].Initialize();
			isChanged = true;
		}
	}
	for (i = 0; i < m_events.m_events.GetSize(); i++) {
		int event = m_events.m_events[i].m_index;
		if (event <= -1)
			continue;
		AlpoSprite *first = m_events.m_events[i].m_first;
		AlpoSprite *second = m_events.m_events[i].m_second;
		bool isFood = first->GetAdjValue((EAdj)0) == 4 || first->GetAdjValue((EAdj)0) == 5;
		if (event == 20 && (m_goalManager->GetActiveGoalToken()->m_index == 69 || m_goalManager->GetActiveGoalToken()->m_index == 52))
			ResetStack((ResetType)0, 5);
		if (m_internals.m_carriedBy || m_internals.m_isBehindPetDoor)
			continue;
		if ((event == 3 || event == 5) && m_goalManager->GetActiveGoalToken()->m_index == 103
			&& m_goalManager->GetActiveGoalToken()->m_first == first && m_internals.m_0028 != -1) {
			DetachSprites(-1, 666);
			if (GetDistanceToSprite1(first) < m_internals.m_0000 * 2)
				LearnTrick(true);
		}
		if (GetIsNewborn()) {
			if (event == 20) {
				if (first->GetAdjValue((EAdj)2) == 18 && IsSpriteBeingHeldByCursor1(first)) {
					m_goalManager->AddGoal(GoalToken(99, 99, first, second, -1, -1, -1));
					continue;
				}
			} else if (event == 19 && second && second != g_EmptySprite && second != g_CursorSprite && second->GetIsPetz()
				&& !AmIYourChild(dynamic_cast<PetSprite &>(*second))) {
				const Goal *goal = Pet(second)->GetActiveGoal();
				if (percentChance(20) && (!goal || !goal->IsBusy())) {
					m_goalManager->AddGoal(GoalToken(21, 99, first, second, -1, -1, -1));
					continue;
				}
			}
		}
		if (m_internals.m_009d)
			continue;
		int love = first->GetAdjValue((EAdj)17);
		if (love) {
			if (love == -1)
				love = 0;
			if (event == 17 && first->GetLove())
				love = 50;
		}
		if (event == 53) {
			VoiceRecWordIndex word = (VoiceRecWordIndex)VoiceRec::s_Self->m_word;
			m_voicePhrases.PushPhrase(VoicePhraseToken(word, g_ShlGlobals->m_360));
			continue;
		} else if (event == 52)
			m_recentFlags.m_0007 = true;
		else if (event >= 54 && event <= 56)
			m_voicePhrases.PushPhrase(VoicePhraseToken((VoiceRecWordIndex)(event + 946), g_ShlGlobals->m_360));
		if (first->GetAdjValue((EAdj)18) == 100)
			EventDisciplineToy(m_events.m_events[i], 100);
		if (first->GetAdjValue((EAdj)16) == 100)
			EventMedicine(m_events.m_events[i], 100);
		if (love)
			EventAphrodisiac(m_events.m_events[i], 100);
		if (event == 9)
			EventLoudNoise(m_events.m_events[i], 100);
		else if (event == 10)
			EventIngested(m_events.m_events[i], 100);
		else if (event == 23)
			EventOverDisciplined(m_events.m_events[i], 100);
		if (first->GetAdjValue((EAdj)30) >= 90)
			EventPaint(m_events.m_events[i], 100);
		if (event == 15 || event == 16)
			EventClothed(m_events.m_events[i], 100);
		if (first->GetAdjValue((EAdj)2) == 37 || AmICatlike() && first->GetAdjValue((EAdj)2) == 36)
			EventWateringCan(m_events.m_events[i], 100);
		if (event == 63)
			EventLedgesRemoved(m_events.m_events[i], 100);
		else if ((event == 2 || event == 3) && m_events.m_events[i].m_second == this)
			continue;
		if (GetActiveGoal() && GetActiveGoal()->IsBusy())
			continue;
		if (GetIsNewborn())
			continue;
		if (event == 48)
			EventCamera(m_events.m_events[i], 100);
		else if (event == 1) {
			if (!IsThisAPet(first) && (percentChance(MapTraitToRange((BehaviorTrait)2, 75, 50)) || IsSaverOn())) {
				m_goalManager->DeleteAllGoalsWithSprite(first, false);
				MaybeAddPauseGoal(-1);
				m_goalManager->PrintOutGoals();
				continue;
			}
		} else if (event == 6) {
			m_internals.m_00cc += 5;
			if (m_internals.m_00cc < 6 && GetDistanceToSprite1(first) > m_internals.m_0000)
				continue;
			m_internals.m_00cc = 0;
		} else if (event == 13 && m_internals.m_009c && first)
			LookAtSprite1(first);
		if (!IsSaverOn() && g_ShlGlobals->m_30) {
			if (IsThisAPet(second) && !(event >= 24 && event <= 37) && !(event >= 38 && event <= 42) && (!Pet(second)->GetIsNewborn() || percentChance(25))) {
				RelationshipType relationship;
				GetSpriteRelationship(second, relationship, true);
				if (!(relationship.m_4 || second == this) || event == 22) {
					m_goalManager->AddGoal(GoalToken(34, 98, g_EmptySprite, second, 360, -1, -1));
					continue;
				}
			}
			if (first->GetAdjValue((EAdj)0) == 6 || IsThisAMouse(first)) {
				if (IsThisATrainableTreat(first))
					isFood = true;
				else {
					RelationshipType relationship;
					GetSpriteRelationship(first, relationship, true);
					if (!(relationship.m_4 || first == this) || event == 22) {
						EventUnfamiliarSprite(m_events.m_events[i], 100);
						continue;
					}
				}
			}
		}
		if (second == g_CursorSprite)
			EventCursor(m_events.m_events[i], 100);
		if (IsThisAPet(second))
			EventPet(m_events.m_events[i], 100);
		if (IsThisATrainableTreat(first))
			EventTreat(m_events.m_events[i], 100);
		if (event == 59)
			EventBackgroundChange(m_events.m_events[i], 100);
		if (second == g_CursorSprite && event != 19 && event != 8)
			GotPlayedWith();
		m_goalManager->SearchAndAddGoal((GoalSearchContext)0, (EventName)event, first, second, isFood);
	}
	if (isChanged)
		m_goalManager->PrintOutGoals();
	m_events.m_events.SetNull();
	m_events.m_0c = false;
}

bool PetSprite::IsThisATrainableTreat(AlpoSprite *sprite)
{
	if (!sprite)
		return false;
	return sprite->GetAdjValue((EAdj)11) >= 90 && sprite->GetAdjValue((EAdj)2) != 5 && sprite->GetAdjValue((EAdj)12) == 100;
}

bool PetSprite::HandleOnLedge(EventToken &token)
{
	if (XTimestamp().SecondsSince(m_internals.m_00c8) < 5)
		return true;
	if (GetPetCurrentState1(this) == 48) {
		m_internals.m_event = token;
		m_internals.m_00c8 = XTimestamp();
		return true;
	}
	return false;
}

void PetSprite::EventAphrodisiac(EventToken &token, int)
{
	int strength = token.m_first->GetAdjValue((EAdj)17);
	switch (token.m_index) {
	case 14:
		if (!GetIsAtBreedableAge() || GetDependentID() != -1) {
			DetachSprites(-1, 666);
			if (HandleOnLedge(token))
				return;
			m_goalManager->AddGoal(GoalToken(25, 99, g_EmptySprite, g_EmptySprite, 408, 0, 0));
		} else if (strength > 0) {
			SetPetBiorhythm3(this, (PetBiorhythm)6, Max(GetPetBiorhythm2(this, (PetBiorhythm)6), strength));
			DetachSprites(50, 666);
			if (HandleOnLedge(token))
				return;
			ResetStack((ResetType)2, 5);
			m_goalManager->AddGoal(GoalToken(25, 99, g_EmptySprite, g_EmptySprite, 409, 0, 0));
		} else if (strength < -1) {
			SetPetBiorhythm3(this, (PetBiorhythm)6, 0);
			HandleDisciplined(token.m_first, token.m_second, false);
			if (HandleOnLedge(token))
				return;
			DetachSprites(50, 666);
			m_goalManager->AddGoal(GoalToken(93, 100, token.m_first, token.m_second, 473, 1, -1));
		}
		break;
	case 17:
		if (GetIsAtBreedableAge()) {
			SetPetBiorhythm3(this, (PetBiorhythm)6, Min(GetPetBiorhythm2(this, (PetBiorhythm)6) + 20, 50));
			MapAndPlayPetSound((PetSoundType)1);
		}
		break;
	}
}

void PetSprite::EventBackgroundChange(EventToken &token, int)
{
	m_goalManager->DeleteAllGoalsBeyondIndex(-1, false);
	if (HandleOnLedge(token))
		return;
	DetachSprites(20, 666);
	m_goalManager->AddGoal(GoalToken(58, 99, g_EmptySprite, g_EmptySprite, 379, 1, 0));
}

void PetSprite::EventCamera(EventToken &token, int)
{
	bool isVain = GetTraitValue2(this, (BehaviorTrait)9) > 50;
	if ((percentChance(MapTraitToRange((BehaviorTrait)2, 75, 5)) || isVain && percentChance(80))
		&& m_goalManager->GetActiveGoalToken()->m_38 <= 98)
		m_goalManager->AddGoal(GoalToken(25, 98, g_EmptySprite, g_EmptySprite, 514, 0, -1));
}

void PetSprite::EventClothed(EventToken &token, int)
{
	switch (token.m_index) {
	case 16:
		m_goalManager->AddGoal(GoalToken(58, 99, token.m_first, token.m_second, 383, 1, -1));
		break;
	case 15:
		m_goalManager->AddGoal(GoalToken(18, 99, token.m_first, token.m_second, -1, -1, -1));
		break;
	}
}

void PetSprite::EventCursor(EventToken &token, int)
{
	switch (token.m_index) {
	case 47: {
		GotPlayedWith();
		if (m_internals.m_009c)
			LookAtSprite1(token.m_second);
		XTPoint<int> place = GetSpriteLocation1(g_CursorSprite);
		bool isLively = percentChance(MapTraitToRange((BehaviorTrait)2, 0, 50));
		if (AmICatlike() && !isLively && m_internals.m_dependentID == -1 && place.y < g_Oberon.m_0004->GetHorizonAt(place))
			m_goalManager->AddGoal(GoalToken(5, 99, g_EmptySprite, g_EmptySprite, 0, -1, -1));
		else if (!(m_other == token.m_second || m_second == token.m_second)) {
			int priority;
			if (!HasGoal(this, 29, token.m_second) && isLively)
				priority = 75;
			else
				priority = 98;
			m_goalManager->AddGoal(GoalToken(29, priority, g_EmptySprite, token.m_second, m_internals.m_0000, percentChance(AmICatlike() ? 50 : 80) ? 1 : 27, 0));
		}
		break;
	}
	case 49:
		if (m_internals.m_dependentID != -1)
			break;
		if (!(g_ShlGlobals && g_ShlGlobals->m_2b) && (!g_ShlGlobals->m_shellMode || !g_ShlGlobals->m_30) && !g_ShlGlobals->m_dialogs)
			m_goalManager->AddGoal(GoalToken(26, 99, g_EmptySprite, g_EmptySprite, -1, -1, -1));
		else {
			int ticks = MapTraitToRange((BehaviorTrait)2, 2, 15);
			if (ticks <= 0)
				ticks = 1;
			ticks *= 840;
			if (g_CursorSprite->m_3cc4 >= ticks && g_CursorSprite->m_3cc4 % ticks == 0 && !IsSaverOn() && g_ShlGlobals->m_30) {
				XTSmartPtr<CharacterSprite *> other;
				if (!GetOtherSuitablePet(other, (EChrz)-1) || !IsDoing(Pet(other), 51)) {
					if (percentChance(25))
						m_goalManager->AddGoal(GoalToken(26, 99, g_EmptySprite, g_EmptySprite, -1, -1, -1));
					else
						m_goalManager->AddGoal(GoalToken(51, 99, g_EmptySprite, g_EmptySprite, -1, -1, -1));
				}
			}
		}
		break;
	case 50:
		ResetStack((ResetType)0, 5);
		m_goalManager->AddGoal(GoalToken(25, 99, g_EmptySprite, g_EmptySprite, 515, 0, -1));
		break;
	case 51: {
		AlpoSprite *sprite = MyGet1AlpoByAdj(false, 0, 2, 0, 2, -1);
		if (sprite && m_goalManager->GetActiveGoalToken()->m_index != 46) {
			m_goalManager->DeleteAllGoalsBeyondIndex(-1, false);
			m_goalManager->AddGoal(GoalToken(46, 98, sprite, g_EmptySprite, 0, -1, -1));
		}
		break;
	}
	}
}

void PetSprite::EventDisciplineToy(EventToken &token, int)
{
	if (token.m_index == 14) {
		DetachSprites(50, 666);
		HandleDisciplined(token.m_first, token.m_second, false);
		if (HandleOnLedge(token))
			return;
		m_goalManager->AddGoal(GoalToken(93, 100, token.m_first, token.m_second, 473, 1, -1));
		BannerAble::s_BEvent = g_BannerSprite->m_banners[15];
	}
}

void PetSprite::EventIngested(EventToken &token, int)
{
	DetachSprites(-1, 666);
	token.m_first->SetShouldIBeDeleted(true);
}

void PetSprite::EventLedgesRemoved(EventToken &token, int)
{
	if (m_activities.m_onLedge) {
		m_goalManager->DeleteAllGoalsBeyondIndex(-1, false);
		ResetStack((ResetType)2, 5);
		m_goalManager->SetGoalProcessing(false);
		DetachSprites(20, 666);
		SupressNextAutoTransition();
		NewState((PetState)10);
	} else {
		for (int i = 0; i < 10; i++)
			if (m_goalManager->GetGoal(i).m_index == 5)
				m_goalManager->DeleteGoal(i, true);
	}
}

void PetSprite::EventLoudNoise(EventToken &token, int)
{
	if (percentChance(GetTraitValue2(this, (BehaviorTrait)13)) && GetDependentID() == -1)
		m_goalManager->AddGoal(GoalToken(47, 99, g_EmptySprite, g_EmptySprite, -1, -1, -1));
	else if (GetDistanceToSprite1(token.m_first) < m_internals.m_0000 * 2)
		m_goalManager->AddGoal(GoalToken(93, 100, token.m_first, token.m_second, 510, 0, -1));
	else if (AmIDoglike() && percentChance(20) && GetDependentID() == -1)
		m_goalManager->AddGoal(GoalToken(25, 98, g_EmptySprite, g_EmptySprite, 502, 0, 0));
	else if (AmICatlike() && GetDependentID() == -1)
		m_goalManager->AddGoal(GoalToken(82, 98, token.m_first, g_EmptySprite, 0, -1, -1));
}

void PetSprite::EventMedicine(EventToken &token, int)
{
	if (token.m_index == 14) {
		if (token.m_first->GetAdjValue((EAdj)7) == 26) {
			m_petzInfo->m_5bb78->Record('MFLE', GetPetBiorhythm2(this, (PetBiorhythm)5), 60);
			SetPetBiorhythm3(this, (PetBiorhythm)5, 0);
			m_petzInfo->m_biorhythms[3].Increment(20);
			if (GetPetBiorhythm2(this, (PetBiorhythm)3) > 80)
				m_goalManager->AddGoal(GoalToken(93, 100, token.m_first, token.m_second, 473, 1, -1));
			DetachSprites(-1, 666);
			m_goalManager->AddGoal(GoalToken(25, 99, g_EmptySprite, g_EmptySprite, 408, 0, 0));
		} else if (token.m_first->GetAdjValue((EAdj)7) == 25) {
			m_petzInfo->m_5bb78->Record('MSCK', GetPetBiorhythm2(this, (PetBiorhythm)3), 60);
			SetPetBiorhythm3(this, (PetBiorhythm)3, 0);
		}
	}
}

void PetSprite::EventOverDisciplined(EventToken &token, int)
{
	if (HandleOnLedge(token))
		return;
	m_goalManager->DeleteAllGoalsBeyondIndex(-1, false);
	m_goalManager->AddGoal(GoalToken(25, 99, g_EmptySprite, g_EmptySprite, 503, 0, 0));
}

void PetSprite::EventPaint(EventToken &token, int)
{
	if (token.m_second == this)
		return;
	switch (token.m_index) {
	case 14:
		m_recentFlags.m_0006 = true;
	case 20:
		m_goalManager->AddGoal(GoalToken(68, 99, token.m_first, token.m_second, -1, -1, -1));
	}
}

// Of a pet that is not in the scene there is none.
inline AlpoSprite *GetAlpoBySessionID(short id)
{
	for (int i = 0; i < g_Oberon.m_sprites.GetSize(); i++)
		if (g_Oberon.m_sprites[i]->GetID() == id)
			return g_Oberon.m_sprites[i];
	return 0;
}

void PetSprite::EventPet(EventToken &token, int)
{
	RelationshipType relationship;
	GetSpriteRelationship(token.m_second, relationship, false);
	if (token.m_second == this && token.m_index != 0 && token.m_index != 4)
		return;
	switch (token.m_index) {
	case 0:
		if (token.m_second == this) {
			if (m_internals.m_dependentID != -1)
				m_goalManager->AddGoal(GoalToken(10, 99, g_EmptySprite, GetAlpoBySessionID(GetDependentID()), 1, -1, -1));
			else
				m_goalManager->AddGoal(GoalToken(37, 98, g_EmptySprite, g_EmptySprite, -1, -1, -1));
		} else
			m_goalManager->AddGoal(GoalToken(34, 98, g_EmptySprite, token.m_second, -1, -1, -1));
		break;
	case 46:
		m_goalManager->AddGoal(GoalToken(1, 98, token.m_first, token.m_second, -1, -1, -1));
		break;
	case 38:
		if (m_goalManager->GetActiveGoalToken()->m_38 != 100)
			m_goalManager->AddGoal(GoalToken(66, 100, g_EmptySprite, token.m_second, -1, -1, -1));
		break;
	case 39:
		if (m_internals.m_dependentID == -1)
			m_goalManager->AddGoal(GoalToken(108, 100, g_EmptySprite, token.m_second, 0, 0, -1));
		break;
	case 40:
		if (GetDependentID() == -1)
			m_goalManager->AddGoal(GoalToken(108, 100, g_EmptySprite, token.m_second, 0, 1, -1));
		break;
	case 41:
		if (GetDependentID() == -1)
			m_goalManager->AddGoal(GoalToken(11, 100, g_EmptySprite, token.m_second, 0, 1, -1));
		break;
	case 4:
		m_recentFlags.m_0005 = token.m_second == this;
		break;
	case 1:
		if (relationship.m_8 <= 0 && m_goalManager->GetActiveGoalToken()->m_38 <= 98)
			m_goalManager->AddGoal(GoalToken(25, 98, g_EmptySprite, g_EmptySprite, 509, 1, 0));
		if (relationship.m_8 >= 2 && m_goalManager->GetActiveGoalToken()->m_38 <= 98)
			m_goalManager->AddGoal(GoalToken(25, 98, g_EmptySprite, g_EmptySprite, 501, 0, 0));
		if (!g_ShlGlobals->m_shellMode)
			m_personality->ForgetAboutSprite(token.m_second);
		break;
	case 43:
		if (relationship.m_8 <= 0 || percentChance(MapTraitToRange((BehaviorTrait)2, 25, 0)))
			m_emotionManager->AddEmotion(EmotionToken(8, 100, token.m_second, token.m_second));
		break;
	case 44:
		if (relationship.m_8 <= 0)
			m_goalManager->AddGoal(GoalToken(25, 98, g_EmptySprite, g_EmptySprite, 508, 1, 0));
		break;
	}
}

void PetSprite::EventTreat(EventToken &token, int)
{
	if (token.m_second == g_CursorSprite && token.m_index != 19 && token.m_index != 8)
		GotPlayedWith();
	if (GetTraitValue2(this, (BehaviorTrait)16) == 100) {
		switch (token.m_index) {
		case 0:
		case 2:
		case 4:
		case 20:
			for (int i = 0; i < 10; i++) {
				AlpoSprite *first = m_goalManager->GetGoal(i).m_first;
				if (m_goalManager->GetGoal(i).m_index == 24 && IsThisATrainableTreat(first) && !IsSpriteInStrongContainer1(first) && !IsSpriteBeingHeldByCursor1(first))
					return;
			}
			if (token.m_second != this)
				m_goalManager->AddGoal(GoalToken(103, 99, token.m_first, token.m_second, -1, -1, -1));
		}
	}
}

void PetSprite::EventUnfamiliarSprite(EventToken &token, int)
{
	if (!g_ShlGlobals->m_30)
		return;
	if (GetTraitValue2(this, (BehaviorTrait)3) < 30 && percentChance(MapTraitToRange((BehaviorTrait)3, 20, 0)) && GetDependentID() == -1) {
		m_goalManager->AddGoal(GoalToken(82, token.m_second == g_CursorSprite ? 98 : 75, token.m_first, g_EmptySprite, 0, -1, -1));
		return;
	}
	int priority;
	if (token.m_first->GetAdjValue((EAdj)1) == 2)
		priority = 99;
	else if (token.m_second == g_CursorSprite)
		priority = 98;
	else
		priority = 75;
	GoalToken *goal = m_goalManager->GetCurrentGoalOf(48, 0, 0, priority);
	bool isOldLively = goal && goal->m_first && (goal->m_first->GetAdjValue((EAdj)36) > 50 || goal->m_first->GetAdjValue((EAdj)2) == 3);
	bool isNewLively = token.m_first && (token.m_first->GetAdjValue((EAdj)36) > 50 || token.m_first->GetAdjValue((EAdj)2) == 3);
	if (!goal || token.m_index == 20 || isNewLively && !isOldLively)
		m_goalManager->AddGoal(GoalToken(48, priority, token.m_first, g_EmptySprite, -1, -1, -1));
}

void PetSprite::EventVoiceCommand(EventToken &, int)
{
}

void PetSprite::EventWateringCan(EventToken &token, int)
{
	bool isAfraid = GetTraitValue2(this, (BehaviorTrait)3) < 50 && percentChance(MapTraitToRange((BehaviorTrait)3, 20, 0));
	GoalToken *active = m_goalManager->GetActiveGoalToken();
	if (token.m_index != 14)
		return;
	if (AmICatlike() || isAfraid) {
		if (active->m_index == 93)
			return;
		HandleDisciplined(token.m_first, token.m_second, false);
		SetPetBiorhythm3(this, (PetBiorhythm)6, 0);
		DetachSprites(50, 666);
		if (HandleOnLedge(token))
			return;
		m_goalManager->AddGoal(GoalToken(93, 100, token.m_first, token.m_second, 473, 1, -1));
	} else {
		if (HandleOnLedge(token))
			return;
		if (AreWeAsleep()) {
			EyesWideOpen();
			MakeVocalSound(0);
			m_goalManager->DeleteGoal(0, true);
		}
		if (active->m_index == 25 && active->m_38 == 99 || active->m_38 >= 100)
			return;
		if (AmIDoglike() && percentChance(50))
			MapAndPlayPetSound((PetSoundType)PickFrom5(52, 29, 45, 52, 15));
		int action;
		if (percentChance(50))
			action = PickFrom5(180, 175, 176, 178, 179);
		else if (percentChance(50))
			action = PickFrom5(188, 181, 182, 183, 184);
		else
			action = PickFrom5(187, 172, 194, 197, 200);
		ResetStack((ResetType)0, 5);
		m_goalManager->AddGoal(GoalToken(25, 99, g_EmptySprite, g_EmptySprite, action, 0, 0));
	}
}
