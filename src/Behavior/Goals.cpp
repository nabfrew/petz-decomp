// The goals. The name of the file is guessed.
#include "PetzCommon.h"
#include <stdlib.h>
#include <string.h>
#include "XStruct.h"
#include "Sprites.h"
#include "Sprite_Danc.h"
#include "Sprite_Case.h"
#include "Affinity.h"
#include "NullString.h"
#include "Goals.h"
#include "Personality.h"
#include "ShlGlobals.h"
#include "Area.h"
#include "Oberon.h"
#include "BannerSprite.h"
#include "GoalManager.h"
#include "SBehaviorRegistry.h"

// Every Filter that works out a value of its own begins with the same variables and ends with the same formula,
// also where nothing is ever added to some of them: what the compiler knows to be 0 leaves no code, but it counts
// for the inliner. RunAwayFromSprite, TugOnSprite and Hairball show the divisions by the counts. Names guessed.
// MCIFilter, which 18 goals share, matches only with them too. ChewOnSprite, Eat and SnubSprite match only with no
// more than what they use; why is open.

const char *GoalActNeglected::c_goalName = "actNeglected";

GoalActNeglected::GoalActNeglected() : Goal(20001, c_goalName, true, 'DEF ')
{
}

GoalActNeglected::GoalActNeglected(const GoalActNeglected &other) : Goal(other)
{
}

int GoalActNeglected::Filter(CharacterSprite &, GoalSearchContext, EventName, int &, XTSmartPtr<AlpoSprite *> &,
	XTSmartPtr<AlpoSprite *> &, int &, int &, int &)
{
	return 0;
}

void GoalActNeglected::Execute(CharacterSprite &, GoalToken &token)
{
	token.m_139 = false;
	switch (token.m_34) {
	case 0:
		token.m_138 = true;
		token.m_plan.m_index = 0;
		token.m_plan.m_first = token.m_plan.m_second = g_CursorSprite;
		break;
	case 3:
	case 4:
		token.m_34 = 5;
		break;
	}
}

const char *GoalAdoptionKitFaceoff::c_goalName = "adoptionKitFaceoff";

GoalAdoptionKitFaceoff::GoalAdoptionKitFaceoff() : Goal(20002, c_goalName, true, 'DEF ')
{
	m_16 = false;
}

GoalAdoptionKitFaceoff::GoalAdoptionKitFaceoff(const GoalAdoptionKitFaceoff &other) : Goal(other)
{
}

int GoalAdoptionKitFaceoff::Filter(CharacterSprite &, GoalSearchContext, EventName, int &, XTSmartPtr<AlpoSprite *> &,
	XTSmartPtr<AlpoSprite *> &, int &, int &, int &)
{
	return 0;
}

void GoalAdoptionKitFaceoff::Execute(CharacterSprite &, GoalToken &token)
{
	token.m_139 = false;
	switch (token.m_34) {
	case 0:
		token.m_plan.m_index = 1;
		break;
	case 3:
	case 4:
		token.m_34 = 5;
		break;
	}
}

const char *GoalAdultAndChildTogether::c_goalName = "adultAndChildTogether";

GoalAdultAndChildTogether::GoalAdultAndChildTogether() : Goal(20003, c_goalName, true, 'DEF ')
{
	m_14 = true;
	m_15 = true;
}

GoalAdultAndChildTogether::GoalAdultAndChildTogether(const GoalAdultAndChildTogether &other) : Goal(other)
{
}

int GoalAdultAndChildTogether::Filter(CharacterSprite &sprite, GoalSearchContext context, EventName event, int &a,
	XTSmartPtr<AlpoSprite *> &first, XTSmartPtr<AlpoSprite *> &second, int &b, int &c, int &d)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	if (!pet.IsAgeRight(m_19, m_forNewborn, m_forInfant))
		return 0;
	return pet.FilterByRelationship(m_registryIndex, sprite, context, event, a, first, second, b, c, d, RelationshipRange(1, 0, 0, 2), (EventName)-1);
}

void GoalAdultAndChildTogether::Execute(CharacterSprite &sprite, GoalToken &token)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	token.m_139 = true;
	AlpoSprite *other = token.m_second;
	int which = rand2(1, 5);
	if ((which == 3 || which == 4) && other && (!pet.GetAdjValue((EAdj)1) || !other->GetAdjValue((EAdj)1)))
		which = PickFrom3(1, 2, 5);
	UAction adult = (UAction)0x145;
	UAction child = (UAction)0x146;
	switch (which) {
	case 1:
		adult = (UAction)0x145;
		child = (UAction)0x146;
		break;
	case 2:
		adult = (UAction)0x147;
		child = (UAction)0x148;
		break;
	case 3:
		adult = (UAction)0x157;
		child = (UAction)0x158;
		break;
	case 4:
		adult = (UAction)0x159;
		child = (UAction)0x15a;
		break;
	case 5:
		adult = (UAction)0x15b;
		child = (UAction)0x15c;
		break;
	}
	if (pet.AmIAnAdultToYou(other))
		pet.StandardFaceToFaceGoalLogic(token, adult, child, 0x4b);
	else
		pet.StandardFaceToFaceGoalLogic(token, child, adult, 0x4b);
}

const char *GoalAffectionToCursor::c_goalName = "affectionToCursor";

GoalAffectionToCursor::GoalAffectionToCursor() : Goal(20004, c_goalName, true, 'DEF ')
{
	m_19 = true;
}

GoalAffectionToCursor::GoalAffectionToCursor(const GoalAffectionToCursor &other) : Goal(other)
{
}

int GoalAffectionToCursor::Filter(CharacterSprite &sprite, GoalSearchContext context, EventName event, int &a,
	XTSmartPtr<AlpoSprite *> &first, XTSmartPtr<AlpoSprite *> &second, int &b, int &c, int &d)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	int mood = 0, count = 0, attitude = 0, liking = 0, other = 0, otherCount = 0, bonus = 0;
	double factor = 1.0;
	int score = 0;
	if (!pet.IsAgeRight(m_19, m_forNewborn, m_forInfant))
		return 0;
	if (context != 0 && context != 2 && context != 3)
		return 0;
	if (IsSaverOn())
		return 0;
	if (!g_ShlGlobals->m_30 || !pet.AmIOKToDoStuff())
		return 0;
	if (first != 0 && (first->GetAdjValue((EAdj)0) == 4 || first->GetAdjValue((EAdj)0) == 5))
		return 0;
	if (first && first != g_EmptySprite)
		return 0;
	first = XTSmartPtr<AlpoSprite *>(g_EmptySprite);
	if (second == 0 || second == g_EmptySprite)
		second = XTSmartPtr<AlpoSprite *>(g_CursorSprite);
	else if (second != XTSmartPtr<AlpoSprite *>(g_CursorSprite))
		return 0;
	if (!pet.IFeelOKAbout(second) || pet.IFeelFinickyAbout(second))
		return 0;
	// the original's: this is always 0, as `first` was just set to the empty sprite
	attitude = first == XTSmartPtr<AlpoSprite *>(g_EmptySprite) ? 0
		: pet.GetPersonality()->MatchAttitude(DataValue(100, 100), XTSmartPtr<AlpoSprite *>(first));
	a = 75;
	mood += pet.GetPersonality()->MatchAttitude(DataValue(0, 150), 2);
	count++;
	mood += pet.GetPersonality()->MatchAttitude(DataValue(100, 75), 7);
	count++;
	other += pet.GetPersonality()->MatchAttitude(DataValue(100, 50), 3);
	otherCount++;
	other += pet.GetPersonality()->MatchAttitude(DataValue(100, 50), 9);
	otherCount++;
	score = (count == 0 ? 0 : mood / count) + attitude / 3 + liking / 3 + (otherCount == 0 ? 0 : other / (otherCount * 3));
	score += bonus;
	return (int)(score * factor);
}

void GoalAffectionToCursor::Execute(CharacterSprite &sprite, GoalToken &token)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	token.m_139 = true;
	switch (token.m_34) {
	case 0:
		token.m_138 = true;
		if (PercentChance(pet.MapTraitToRange((BehaviorTrait)0, 0, 25)) && PercentChance(pet.MapTraitToRange((BehaviorTrait)1, 0, 25))) {
			token.m_plan.m_index = 0x54;
			token.m_plan.m_28 = 0;
			token.m_plan.m_2c = 0;
			token.m_first = token.m_plan.m_first = g_CursorSprite;
		} else if (pet.AmIDoglike() && PercentChance(pet.MapTraitToRange((BehaviorTrait)9, 0, 50)))
			token.m_plan.m_index = 0x6c;
		else
			token.m_plan.m_index = 2;
		break;
	case 3:
	case 4:
		token.m_34 = 5;
		break;
	}
}

const char *GoalBattEyes::c_goalName = "battEyes";

GoalBattEyes::GoalBattEyes() : Goal(20005, c_goalName, true, 'DEF ')
{
	m_14 = true;
	m_15 = true;
	m_19 = true;
}

GoalBattEyes::GoalBattEyes(const GoalBattEyes &other) : Goal(other)
{
}

int GoalBattEyes::Filter(CharacterSprite &sprite, GoalSearchContext context, EventName event, int &a,
	XTSmartPtr<AlpoSprite *> &first, XTSmartPtr<AlpoSprite *> &second, int &b, int &c, int &d)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	if (!pet.IsAgeRight(m_19, m_forNewborn, m_forInfant))
		return 0;
	return pet.FilterByRelationship(m_registryIndex, sprite, context, event, a, first, second, b, c, d, RelationshipRange(2, 1, 3, 0), (EventName)-1);
}

void GoalBattEyes::Execute(CharacterSprite &sprite, GoalToken &token)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	token.m_139 = true;
	switch (token.m_34) {
	case 0: {
		token.m_plan.m_index = 4;
		GoalToken *active = ((PetSprite *)(AlpoSprite *)token.m_second)->m_goalManager->GetActiveGoalToken();
		if (active->m_index == 4 && active->m_2c == token.m_2c)
			token.m_2c = active->m_2c == 0 ? true : false;
		token.m_plan.m_28 = token.m_28;
		token.m_plan.m_2c = token.m_2c;
		token.m_plan.m_30 = token.m_30;
		break;
	}
	case 3:
	case 4:
		token.m_34 = 5;
		break;
	}
}

const char *GoalBeOnLedge::c_goalName = "beOnLedge";

GoalBeOnLedge::GoalBeOnLedge() : Goal(20006, c_goalName, true, 'DEF ')
{
	m_17 = true;
	m_08 = 0;
}

GoalBeOnLedge::GoalBeOnLedge(const GoalBeOnLedge &other) : Goal(other)
{
}

int GoalBeOnLedge::Filter(CharacterSprite &sprite, GoalSearchContext context, EventName event, int &a,
	XTSmartPtr<AlpoSprite *> &first, XTSmartPtr<AlpoSprite *> &second, int &b, int &c, int &d)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	int mood = 0, count = 0, attitude = 0, liking = 0, other = 0, otherCount = 0, bonus = 0;
	double factor = 1.0;
	int score = 0;
	if (!pet.IsAgeRight(m_19, m_forNewborn, m_forInfant))
		return 0;
	if (context != 0 && context != 2 && context != 3)
		return 0;
	if (!g_ShlGlobals->m_30 || !pet.AmIOKToDoStuff())
		return 0;
	if (pet.m_internals.m_dependentID != -1)
		return 0;
	if (first != 0 && (first->GetAdjValue((EAdj)0) == 4 || first->GetAdjValue((EAdj)0) == 5))
		return 0;
	if (context == 0 && event != 0x3e)
		return 0;
	if (!first || first == g_EmptySprite)
		first = XTSmartPtr<AlpoSprite *>(g_EmptySprite);
	else if (pet.AmIDoglike() || first->GetAdjValue((EAdj)2) != 23)
		return 0;
	if (second == 0 || second == g_EmptySprite)
		second = XTSmartPtr<AlpoSprite *>(g_EmptySprite);
	else {
		if (second != g_CursorSprite)
			return 0;
		second = XTSmartPtr<AlpoSprite *>(g_EmptySprite);
		factor = 0.5;
	}
	if (event == 0x3e) {
		a = PercentChance(50) ? 99 : 100;
		factor *= 1.5;
	} else
		a = 75;
	b = 0;
	if (pet.AmICatlike()) {
		mood += pet.GetPersonality()->MatchAttitude(DataValue(100, 70), 0);
		count++;
		mood += pet.GetPersonality()->MatchAttitude(DataValue(100, 100), 5);
		count++;
		other += pet.GetPersonality()->MatchAttitude(DataValue(100, 50), 2);
		otherCount++;
	} else {
		if (pet.GetTraitValue2(&pet, (BehaviorTrait)3) <= 75 || pet.GetTraitValue2(&pet, (BehaviorTrait)5) <= 75)
			return 0;
		mood += pet.GetPersonality()->MatchAttitude(DataValue(100, 70), 0);
		count++;
		mood += pet.GetPersonality()->MatchAttitude(DataValue(100, 25), 3);
		count++;
		mood += pet.GetPersonality()->MatchAttitude(DataValue(100, 25), 5);
		count++;
	}
	score = (count == 0 ? 0 : mood / count) + attitude / 3 + liking / 3 + (otherCount == 0 ? 0 : other / (otherCount * 3));
	score += bonus;
	return (int)(score * factor);
}

void GoalBeOnLedge::Execute(CharacterSprite &sprite, GoalToken &token)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	token.m_139 = false;
	switch (token.m_34) {
	case 0:
		token.m_138 = true;
		token.m_plan.m_index = 5;
		token.m_plan.m_second = token.m_first;
		token.m_plan.m_28 = token.m_28;
		token.m_plan.m_2c = 1;
		break;
	case 4:
		if (pet.m_goalManager->GetActiveGoalToken()->m_plan.m_step != 3 && ++token.m_134 <= 3) {
			pet.m_goalManager->GetActiveGoalToken()->m_34 = 0;
			pet.m_goalManager->UpdateGoals();
			break;
		}
	case 3:
		token.m_34 = 5;
		break;
	}
}

const char *GoalBondWithBuddy::c_goalName = "bondWithBuddy";

GoalBondWithBuddy::GoalBondWithBuddy() : Goal(20007, c_goalName, true, 'DEF ')
{
	m_14 = true;
	m_15 = true;
	m_19 = true;
}

GoalBondWithBuddy::GoalBondWithBuddy(const GoalBondWithBuddy &other) : Goal(other)
{
}

int GoalBondWithBuddy::Filter(CharacterSprite &sprite, GoalSearchContext context, EventName event, int &a,
	XTSmartPtr<AlpoSprite *> &first, XTSmartPtr<AlpoSprite *> &second, int &b, int &c, int &d)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	if (!pet.IsAgeRight(m_19, m_forNewborn, m_forInfant))
		return 0;
	return pet.FilterByRelationship(m_registryIndex, sprite, context, event, a, first, second, b, c, d, RelationshipRange(2, 0, 0, 1), (EventName)-1);
}

void GoalBondWithBuddy::Execute(CharacterSprite &sprite, GoalToken &token)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	token.m_139 = true;
	pet.StandardFaceToFaceGoalLogic(token, (UAction)0x16a, (UAction)0x16b, 20);
}

const char *GoalBringSpriteToSprite::c_goalName = "bringSpriteToSprite";

GoalBringSpriteToSprite::GoalBringSpriteToSprite() : Goal(20008, c_goalName, true, 'DEF ')
{
	m_14 = true;
}

GoalBringSpriteToSprite::GoalBringSpriteToSprite(const GoalBringSpriteToSprite &other) : Goal(other)
{
}

int GoalBringSpriteToSprite::Filter(CharacterSprite &, GoalSearchContext, EventName, int &, XTSmartPtr<AlpoSprite *> &,
	XTSmartPtr<AlpoSprite *> &, int &, int &, int &)
{
	return 0;
}

void GoalBringSpriteToSprite::Execute(CharacterSprite &sprite, GoalToken &token)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	token.m_139 = true;
	switch (token.m_34) {
	case 0:
		if (pet.IsSpriteInStrongContainer1(token.m_first)) {
			token.m_34 = 5;
			break;
		}
		if (pet.IsSpriteInContainer1(token.m_first))
			token.m_3c = 0;
		else if (pet.m_3300 != token.m_first)
			token.m_3c = 1;
		else
			token.m_3c = 2;
		switch (token.m_3c) {
		case 0:
			token.m_plan.m_index = 0x61;
			break;
		case 1:
			token.m_plan.m_index = pet.CanISnagHang() && pet.IsSpriteBeingHeldByCursor1(token.m_first) && g_ShlGlobals->m_30 ? 0x54 : 0x41;
			token.m_plan.m_28 = 0;
			token.m_plan.m_2c = 0;
			break;
		case 2:
			token.m_plan.m_index = 6;
			break;
		}
		break;
	case 3:
		if (token.m_3c < 2) {
			pet.m_goalManager->GetActiveGoalToken()->m_34 = 0;
			pet.m_goalManager->UpdateGoals();
		} else
			token.m_34 = 5;
		break;
	case 4:
		token.m_34 = 5;
		break;
	}
}

const char *GoalBringToyInShame::c_goalName = "bringToyInShame";

GoalBringToyInShame::GoalBringToyInShame() : Goal(20009, c_goalName, true, 'DEF ')
{
	m_16 = false;
}

GoalBringToyInShame::GoalBringToyInShame(const GoalBringToyInShame &other) : Goal(other)
{
}

int GoalBringToyInShame::Filter(CharacterSprite &, GoalSearchContext, EventName, int &, XTSmartPtr<AlpoSprite *> &,
	XTSmartPtr<AlpoSprite *> &, int &, int &, int &)
{
	return 0;
}

void GoalBringToyInShame::Execute(CharacterSprite &sprite, GoalToken &token)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	token.m_139 = false;
	switch (token.m_34) {
	case 0:
		token.m_138 = true;
		if (pet.IsSpriteInContainer1(token.m_first) || pet.IsSpriteBeingHeldByCursor1(token.m_first)) {
			token.m_34 = 5;
			return;
		}
		if (pet.m_3300 != token.m_first)
			token.m_3c = 0;
		else
			token.m_3c = 1;
		switch (token.m_3c) {
		case 0:
			token.m_plan.m_index = 0x41;
			token.m_plan.m_28 = 0;
			token.m_plan.m_2c = 0;
			break;
		case 1:
			token.m_plan.m_index = 7;
			break;
		}
		break;
	case 3:
		if (token.m_3c == 0) {
			pet.m_goalManager->GetActiveGoalToken()->m_34 = 0;
			pet.m_goalManager->UpdateGoals();
		} else
			token.m_34 = 5;
		break;
	case 4:
		token.m_34 = 5;
		break;
	}
}

const char *GoalBurySprite::c_goalName = "burySprite";

GoalBurySprite::GoalBurySprite() : Goal(20010, c_goalName, true, 'DEF ')
{
}

GoalBurySprite::GoalBurySprite(const GoalBurySprite &other) : Goal(other)
{
}

// Whether the tests at the start stand in one if or in several was chosen by the match, here and in DigUpSprite,
// GiveGiftSolo, Nesting, RollOnGround and StealToy.
int GoalBurySprite::Filter(CharacterSprite &sprite, GoalSearchContext context, EventName event, int &a,
	XTSmartPtr<AlpoSprite *> &first, XTSmartPtr<AlpoSprite *> &second, int &b, int &c, int &d)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	int mood = 0, count = 0, attitude = 0, liking = 0, other = 0, otherCount = 0, bonus = 0;
	double factor = 1.0;
	int score = 0;
	if (!pet.IsAgeRight(m_19, m_forNewborn, m_forInfant) || (context != 0 && context != 2 && context != 3) || !pet.AmIDoglike()
		|| !g_ShlGlobals->m_30 || !pet.AmIOKToDoStuff()
		|| (first != 0 && (first->GetAdjValue((EAdj)0) == 4 || first->GetAdjValue((EAdj)0) == 5))
		|| !g_Oberon.m_0004->GetAdjRegion((EAreaAdj)0).GetN())
		return 0;
	if (first && first != g_EmptySprite) {
		if (pet.IsSpriteInStrongContainer1(first) || first->GetIsMice() || first == g_CursorSprite || first->GetAdjValue((EAdj)8) == 100)
			return 0;
	} else {
		first = pet.FindBuryToy();
		if (first == 0)
			return 0;
	}
	if (!pet.IFeelOKAbout(first) || pet.IFeelFinickyAbout(first))
		return 0;
	attitude = first == XTSmartPtr<AlpoSprite *>(g_EmptySprite) ? 0
		: pet.GetPersonality()->MatchAttitude(DataValue(100, 100), XTSmartPtr<AlpoSprite *>(first));
	if (second == 0 || second == g_EmptySprite)
		second = XTSmartPtr<AlpoSprite *>(g_EmptySprite);
	else if (second == g_CursorSprite) {
		second = XTSmartPtr<AlpoSprite *>(g_EmptySprite);
		factor = 0.25;
	} else if (event != 0x3c)
		return 0;
	if (event == 0x3c) {
		bonus = 3000;
		a = 99;
	} else
		a = context == 0 && event != 20 && event != 5 && event != 6 && event != 21 && event != 4 ? 25 : 75;
	mood += pet.GetPersonality()->MatchAttitude(DataValue(100, 50), 1);
	count++;
	mood += pet.GetPersonality()->MatchAttitude(DataValue(100, 50), 0);
	count++;
	other += pet.GetPersonality()->MatchAttitude(DataValue(0, 50), 4);
	otherCount++;
	score = (count == 0 ? 0 : mood / count) + attitude / 3 + liking / 3 + (otherCount == 0 ? 0 : other / (otherCount * 3));
	score += bonus;
	return (int)(score * factor);
}

void GoalBurySprite::Execute(CharacterSprite &sprite, GoalToken &token)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	token.m_139 = true;
	switch (token.m_34) {
	case 0: {
		bool contained = pet.IsSpriteInContainer1(token.m_first);
		AlpoSprite *host = token.m_first->GetHostSprite();
		bool buried = host && host->GetAdjValue((EAdj)2) == 16;
		if (contained && !buried)
			token.m_3c = 0;
		else if (pet.m_3300 != token.m_first && !buried)
			token.m_3c = 1;
		else
			token.m_3c = 2;
		switch (token.m_3c) {
		case 0:
			token.m_plan.m_index = 0x61;
			break;
		case 1:
			token.m_plan.m_index = pet.CanISnagHang() && pet.IsSpriteBeingHeldByCursor1(token.m_first) && g_ShlGlobals->m_30 ? 0x54 : 0x41;
			token.m_plan.m_28 = 0;
			token.m_plan.m_2c = 0;
			break;
		case 2:
			token.m_plan.m_index = 0x16;
			token.m_plan.m_second = 0;
			token.m_plan.m_28 = 1;
			break;
		}
		break;
	}
	case 3:
		if (token.m_3c < 2) {
			pet.m_goalManager->GetActiveGoalToken()->m_34 = 0;
			pet.m_goalManager->UpdateGoals();
		} else
			token.m_34 = 5;
		break;
	case 4:
		token.m_34 = 5;
		break;
	}
}

const char *GoalCarryPet::c_goalName = "carryPet";

GoalCarryPet::GoalCarryPet() : Goal(20011, c_goalName, true, 'DEF ')
{
	m_14 = true;
	m_17 = true;
	m_19 = true;
}

GoalCarryPet::GoalCarryPet(const GoalCarryPet &other) : Goal(other)
{
}

int GoalCarryPet::Filter(CharacterSprite &, GoalSearchContext, EventName, int &, XTSmartPtr<AlpoSprite *> &,
	XTSmartPtr<AlpoSprite *> &, int &, int &, int &)
{
	return 0;
}

void GoalCarryPet::Execute(CharacterSprite &, GoalToken &token)
{
	token.m_139 = false;
	switch (token.m_34) {
	case 0:
		token.m_plan.m_index = 10;
		token.m_plan.m_28 = token.m_28;
		token.m_plan.m_2c = token.m_2c;
		token.m_plan.m_30 = 0;
		break;
	case 3:
	case 4:
		token.m_34 = 5;
		break;
	}
}

const char *GoalCatFight::c_goalName = "catFight";

GoalCatFight::GoalCatFight() : Goal(20012, c_goalName, true, 'DEF ')
{
	m_14 = true;
	m_08 = 1;
}

GoalCatFight::GoalCatFight(const GoalCatFight &other) : Goal(other)
{
}

int GoalCatFight::Filter(CharacterSprite &sprite, GoalSearchContext context, EventName event, int &a,
	XTSmartPtr<AlpoSprite *> &first, XTSmartPtr<AlpoSprite *> &second, int &b, int &c, int &d)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	if (!pet.IsAgeRight(m_19, m_forNewborn, m_forInfant))
		return 0;
	if (!pet.GetIsCatz() || !second || !second->GetIsCatz())
		return 0;
	if (event >= 0x18 && event <= 0x25)
		return 0;
	b = 1;
	return pet.FilterByRelationship(m_registryIndex, sprite, context, event, a, first, second, b, c, d, RelationshipRange(0, 0, 0, 0), (EventName)-1);
}

void GoalCatFight::Execute(CharacterSprite &sprite, GoalToken &token)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	token.m_139 = false;
	switch (token.m_34) {
	case 0:
		token.m_138 = true;
		if (token.m_28 == 0 && token.m_2c && token.m_3c == 0)
			token.m_3c = 1;
		switch (token.m_3c) {
		case 0: {
			token.m_plan.m_index = 3;
			if (!pet.IsThisAPet(token.m_second) || token.m_second == g_EmptySprite) {
				token.m_34 = 5;
				return;
			}
			GoalToken *active = ((PetSprite *)(AlpoSprite *)token.m_second)->m_goalManager->GetActiveGoalToken();
			if (active->m_index == 11 && active->m_28 == token.m_28) {
				token.m_34 = 5;
				return;
			}
			token.m_plan.m_28 = token.m_28;
			token.m_plan.m_2c = token.m_2c;
			break;
		}
		case 1:
			token.m_38 = 100;
			token.m_plan.m_index = 11;
			token.m_plan.m_28 = token.m_28;
			break;
		case 2:
			pet.m_goalManager->DeleteAllGoalsBeyondIndex(0, false);
			token.m_38 = 98;
			token.m_plan.m_index = 0x36;
			token.m_plan.m_28 = 0x194;
			token.m_plan.m_2c = 0;
			token.m_plan.m_30 = 0;
			break;
		}
		break;
	case 3:
		if ((token.m_3c == 0 && token.m_plan.m_2c) || token.m_3c == 1) {
			token.m_3c++;
			pet.m_goalManager->GetActiveGoalToken()->m_34 = 0;
			pet.m_goalManager->UpdateGoals();
		} else
			token.m_34 = 5;
		break;
	case 4:
		token.m_34 = 5;
		break;
	}
}

const char *GoalCatNap::c_goalName = "catNap";

GoalCatNap::GoalCatNap() : Goal(20013, c_goalName, true, 'DEF ')
{
}

GoalCatNap::GoalCatNap(const GoalCatNap &other) : Goal(other)
{
}

int GoalCatNap::Filter(CharacterSprite &sprite, GoalSearchContext context, EventName event, int &a,
	XTSmartPtr<AlpoSprite *> &first, XTSmartPtr<AlpoSprite *> &second, int &b, int &c, int &d)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	int mood = 0, count = 0, attitude = 0, liking = 0, other = 0, otherCount = 0, bonus = 0;
	double factor = 1.0;
	int score = 0;
	if (!pet.IsAgeRight(m_19, m_forNewborn, m_forInfant))
		return 0;
	if (context != 2 && context != 3)
		return 0;
	if (!g_ShlGlobals->m_30 || pet.AmIDoglike())
		return 0;
	if (first == 0 || first == g_EmptySprite)
		first = XTSmartPtr<AlpoSprite *>(g_EmptySprite);
	else
		return 0;
	if (second == 0 || second == g_EmptySprite)
		second = XTSmartPtr<AlpoSprite *>(g_EmptySprite);
	else
		return 0;
	if (pet.GetPetBiorhythm2(&pet, (PetBiorhythm)0) > 80)
		return 0;
	a = 75;
	mood += pet.GetPersonality()->MatchAttitude(DataValue(0, 50), 0);
	count++;
	mood += pet.GetPersonality()->MatchAttitude(DataValue(100, 50), 7);
	count++;
	other += pet.GetPersonality()->MatchAttitude(DataValue(0, 50), 2);
	otherCount++;
	score = (count == 0 ? 0 : mood / count) + attitude / 3 + liking / 3 + (otherCount == 0 ? 0 : other / (otherCount * 3));
	score += bonus;
	return (int)(score * factor);
}

void GoalCatNap::Execute(CharacterSprite &sprite, GoalToken &token)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	token.m_139 = false;
	switch (token.m_34) {
	case 0: {
		pfvector<AlpoSprite *, const char *> toys;
		token.m_138 = true;
		token.m_plan.m_index = -1;
		AlpoSprite *toy = 0;
		if (pet.IsThisAMouse(pet.GetWhatThisSpriteIsHolding1(&pet)))
			pet.DetachSprites(-1, 0x29a);
		if (token.m_3c == 1) {
			if (pet.m_petzInfo->m_biorhythms[8].GetVal() <= PetzInfo::GetAdultAge()) {
				toys.SetNull();
				GetAlpoList(*g_Oberon.m_0004, toys, AdjMatch((EAdj)2, eTestEqual, 2), 0);
				toy = pet.FindSleepToy(toys);
				if (toy && PercentChance(90) && pet.m_internals.m_dependentID == -1) {
					if (!pet.GetOtherPetInBasket(toy))
						token.m_3c = 7;
				} else if (pet.IsShelfHere0()) {
					toys.SetNull();
					g_Case->GetHostList(toys, AdjMatch((EAdj)2, eTestEqual, 2), 0);
					toy = pet.FindSleepToy(toys);
					if (toy && PercentChance(45) && !pet.GetOtherPetInBasket(toy))
						token.m_3c = 8;
				}
			}
			if (token.m_3c == 1) {
				toys.SetNull();
				GetAlpoList(*g_Oberon.m_0004, toys, AdjMatch((EAdj)2, eTestEqual, 7), 0);
				toy = pet.FindSleepToy(toys);
				if (!toy || PercentChance(10)) {
					toys.SetNull();
					GetAlpoList(*g_Oberon.m_0004, toys, AdjMatch((EAdj)2, eTestEqual, 18), 0);
					toy = pet.FindSleepToy(toys);
				}
				if (toy) {
					if (!pet.GetSpriteHoldingSprite1(toy)) {
						token.m_first = token.m_plan.m_first = toy;
						token.m_plan.m_index = 0x41;
						token.m_plan.m_2c = 0;
					}
				} else
					token.m_3c = 2;
			}
		}
		if (token.m_3c == 2) {
			toys.SetNull();
			pet.IsShelfHere0() ? g_Case->GetHostList(toys, AdjMatch((EAdj)2, eTestEqual, 7), 0) : 0;
			toy = pet.FindSleepToy(toys);
			if (!toy || PercentChance(10)) {
				toys.SetNull();
				g_Case->GetHostList(toys, AdjMatch((EAdj)2, eTestEqual, 18), 0);
				toy = pet.FindSleepToy(toys);
			}
			if (toy) {
				token.m_first = token.m_plan.m_first = toy;
				token.m_plan.m_index = 0x61;
			} else
				token.m_3c = 3;
		}
		if (token.m_3c == 3) {
			if (!toy) {
				AdjMatch match(eMatchAll);
				match.Append((EAdj)0, eTestEqual, 6);
				match.Append((EAdj)23, eTestAtLeast, 75);
				match.Append((EAdj)8, eTestAtLeast, 75);
				GetAlpoList(*g_Oberon.m_0004, toys, match, 0);
				toy = pet.FindSleepToy(toys);
			}
			if (toy) {
				token.m_first = token.m_plan.m_first = toy;
				token.m_plan.m_index = 13;
			} else {
				toy = 0;
				token.m_3c = 4;
			}
		}
		if (token.m_3c == 4) {
			AdjMatch match(eMatchAll);
			match.Append((EAdj)0, eTestEqual, 6);
			match.Append((EAdj)23, eTestAtLeast, 75);
			match.Append((EAdj)8, eTestAtLeast, 75);
			if (pet.IsShelfHere0())
				g_Case->GetHostList(toys, match, 0);
			toy = pet.FindSleepToy(toys);
			if (toy) {
				token.m_first = token.m_plan.m_first = toy;
				token.m_plan.m_index = 0x61;
			} else
				token.m_3c = 5;
		}
		if (token.m_3c == 7) {
			token.m_first = token.m_plan.m_first = toy;
			token.m_plan.m_index = 0x29;
			token.m_plan.m_28 = 0;
			token.m_plan.m_vars.m_6c = false;
		}
		if (token.m_3c == 8) {
			token.m_first = token.m_plan.m_first = toy;
			token.m_plan.m_index = 0x61;
		}
		token.m_plan.m_2c = 0;
		token.m_plan.m_30 = 0;
		switch (token.m_3c) {
		case 0:
			pet.DetachSprites(-1, 0x29a);
			token.m_first = 0;
			token.m_plan.m_index = 13;
			token.m_plan.m_28 = 36;
			token.m_plan.m_2c = 0x1bb;
			return;
		case 1:
			token.m_plan.m_28 = 0;
			token.m_plan.m_2c = 0;
			break;
		case 2:
			token.m_plan.m_28 = 0;
			token.m_plan.m_2c = 0;
		case 3:
			token.m_plan.m_28 = 0;
			return;
		case 4:
			return;
		case 5:
			token.m_plan.m_28 = 8;
			token.m_plan.m_30 = 1;
			token.m_plan.m_index = 13;
			token.m_plan.m_first = token.m_first;
			return;
		case 6:
			token.m_plan.m_index = 0x36;
			token.m_plan.m_28 = 0x1c7;
			token.m_plan.m_2c = 0;
			token.m_plan.m_30 = 0;
			break;
		case 7:
			return;
		case 8:
			return;
		}
		break;
	}
	case 3:
		switch (token.m_3c) {
		case 1:
		case 4:
			token.m_3c = 3;
			break;
		case 6:
			pet.m_goalManager->GetActiveGoalToken()->m_34 = 5;
			return;
		case 3:
		case 7:
			token.m_3c = 6;
			break;
		case 2:
		case 8:
			token.m_3c = 1;
			break;
		default:
			token.m_3c++;
			break;
		}
		pet.m_goalManager->GetActiveGoalToken()->m_34 = 0;
		pet.m_goalManager->UpdateGoals();
		break;
	case 4:
		pet.m_goalManager->GetActiveGoalToken()->m_34 = 5;
		break;
	}
}

const char *GoalChaseFlirt::c_goalName = "chaseFlirt";

GoalChaseFlirt::GoalChaseFlirt() : Goal(20014, c_goalName, true, 'DEF ')
{
	m_14 = true;
}

GoalChaseFlirt::GoalChaseFlirt(const GoalChaseFlirt &other) : Goal(other)
{
}

int GoalChaseFlirt::Filter(CharacterSprite &sprite, GoalSearchContext context, EventName event, int &a,
	XTSmartPtr<AlpoSprite *> &first, XTSmartPtr<AlpoSprite *> &second, int &b, int &c, int &d)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	if (!pet.IsAgeRight(m_19, m_forNewborn, m_forInfant))
		return 0;
	return pet.FilterByRelationship(m_registryIndex, sprite, context, event, a, first, second, b, c, d, RelationshipRange(2, 1, 2, 0), (EventName)-1);
}

void GoalChaseFlirt::Execute(CharacterSprite &sprite, GoalToken &token)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	token.m_139 = true;
	switch (token.m_34) {
	case 0: {
		token.m_138 = false;
		token.m_plan.m_index = 14;
		GoalToken *active = ((PetSprite *)(AlpoSprite *)token.m_second)->m_goalManager->GetActiveGoalToken();
		if (active->m_index == 13 && active->m_28 == token.m_28)
			token.m_28 = active->m_28 == 0 ? true : false;
		token.m_plan.m_28 = token.m_28;
		break;
	}
	case 3:
		token.m_34 = 5;
		break;
	case 4:
		token.m_34 = 5;
		break;
	}
}

const char *GoalChaseSprite::c_goalName = "chaseSprite";

GoalChaseSprite::GoalChaseSprite() : Goal(20015, c_goalName, true, 'DEF ')
{
	m_14 = true;
}

GoalChaseSprite::GoalChaseSprite(const GoalChaseSprite &other) : Goal(other)
{
}

int GoalChaseSprite::Filter(CharacterSprite &sprite, GoalSearchContext context, EventName event, int &a,
	XTSmartPtr<AlpoSprite *> &first, XTSmartPtr<AlpoSprite *> &second, int &b, int &c, int &d)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	int mood = 0, count = 0, attitude = 0, liking = 0, other = 0, otherCount = 0, bonus = 0;
	double factor = 1.0;
	int score = 0;
	if (!pet.IsAgeRight(m_19, m_forNewborn, m_forInfant))
		return 0;
	if (context != 0)
		return 0;
	if (!g_ShlGlobals->m_30 || !pet.AmIOKToDoStuff())
		return 0;
	if (first != 0 && (first->GetAdjValue((EAdj)0) == 4 || first->GetAdjValue((EAdj)0) == 5))
		return 0;
	if (!pet.IsThisAPet(second) || pet.AlreadyInvolvedWith(second, event, false))
		return 0;
	RelationshipRange range(0, 0, 0, 0);
	PetSprite *partner = (PetSprite *)(AlpoSprite *)second;
	bool adult = pet.AmIAnAdultToYou(partner) || partner->AmIAnAdultToYou(&pet);
	if (!pet.MatchRelationshipRangeCheck(range, adult))
		return 0;
	if (event != 0x23 && event != 0x13)
		return 0;
	if (first && first != g_EmptySprite)
		return 0;
	first = XTSmartPtr<AlpoSprite *>(g_EmptySprite);
	if (!adult && !pet.MatchRelationships(second, range, event != 0x23))
		return 0;
	attitude = second == XTSmartPtr<AlpoSprite *>(g_EmptySprite) ? 0 : pet.GetPersonality()->MatchAttitude(DataValue(0, 100), XTSmartPtr<AlpoSprite *>(second));
	if (pet.AmIDoglike() && event == 0x23)
		b = 0;
	else if (event == 0x13 && PercentChance(pet.ChanceOfInteractingWithNearbyPet()))
		b = 1;
	else
		return 0;
	a = 98;
	factor = 10.0;
	mood += pet.GetPersonality()->MatchAttitude(DataValue(100, 100), 2);
	count++;
	score = (count == 0 ? 0 : mood / count) + attitude / 3 + liking / 3 + (otherCount == 0 ? 0 : other / (otherCount * 3));
	score += bonus;
	return (int)(score * factor);
}

void GoalChaseSprite::Execute(CharacterSprite &sprite, GoalToken &token)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	token.m_139 = true;
	switch (token.m_34) {
	case 0:
		token.m_plan.m_index = 15;
		if (token.m_second != g_EmptySprite)
			token.m_first = token.m_plan.m_first = token.m_second;
		token.m_plan.m_28 = pet.IsThisAPet(token.m_first);
		break;
	case 4:
		if (!pet.IsSpriteInContainer1(token.m_first) && !pet.IsSpriteAboveHorizon1(token.m_first) && ++token.m_134 <= 3) {
			pet.m_goalManager->GetActiveGoalToken()->m_34 = 0;
			token.m_3c = 0;
			pet.m_goalManager->UpdateGoals();
			break;
		}
	case 3:
		token.m_34 = 5;
		break;
	}
}

const char *GoalChewOnSprite::c_goalName = "chewOnSprite";

GoalChewOnSprite::GoalChewOnSprite() : Goal(20016, c_goalName, true, 'DEF ')
{
}

GoalChewOnSprite::GoalChewOnSprite(const GoalChewOnSprite &other) : Goal(other)
{
}

int GoalChewOnSprite::Filter(CharacterSprite &sprite, GoalSearchContext context, EventName event, int &a,
	XTSmartPtr<AlpoSprite *> &first, XTSmartPtr<AlpoSprite *> &second, int &b, int &c, int &d)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	double factor = 1.0;
	if (!pet.IsAgeRight(m_19, m_forNewborn, m_forInfant))
		return 0;
	if (context != 0 && context != 2 && context != 3)
		return 0;
	if (!pet.AmIOKToDoStuff())
		return 0;
	if (first != 0 && (first->GetAdjValue((EAdj)0) == 4 || first->GetAdjValue((EAdj)0) == 5))
		return 0;
	if (first && first != g_EmptySprite) {
		if (pet.IsSpriteInStrongContainer1(first) || first->GetAdjValue((EAdj)8) == 100 || first == g_CursorSprite)
			return 0;
		if (first->GetAdjValue((EAdj)19) >= 50)
			factor = 2.0;
	} else {
		first = pet.FindChewToy();
		if (!first)
			return 0;
	}
	if (first == 0)
		return 0;
	if (!pet.IFeelOKAbout(first) || pet.IFeelFinickyAbout(first))
		return 0;
	int attitude = first == XTSmartPtr<AlpoSprite *>(g_EmptySprite) ? 0 : pet.GetPersonality()->MatchAttitude(DataValue(100, 100), XTSmartPtr<AlpoSprite *>(first));
	if (second == 0 || second == g_EmptySprite)
		second = XTSmartPtr<AlpoSprite *>(g_EmptySprite);
	else if (second == g_CursorSprite) {
		second = XTSmartPtr<AlpoSprite *>(g_EmptySprite);
		factor *= 0.5;
	} else
		return 0;
	a = (context == 0 && event != 20 && event != 5 && event != 6 && event != 21 && event != 4) ? 25 : second == g_CursorSprite ? 98 : 75;
	int mood = pet.GetPersonality()->MatchAttitude(DataValue(30, 50), 0);
	if (pet.GetAdjValue((EAdj)1) == 1 && pet.m_petzInfo->m_biorhythms[8].GetVal() == 100 && pet.GetTraitValue2(&pet, (BehaviorTrait)0) < 20)
		factor *= 3.0;
	return (int)((attitude / 3 + mood) * factor);
}

void GoalChewOnSprite::Execute(CharacterSprite &sprite, GoalToken &token)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	token.m_139 = true;
	switch (token.m_34) {
	case 0:
		if (pet.IsSpriteInStrongContainer1(token.m_first)) {
			token.m_34 = 5;
			break;
		}
		if (pet.IsSpriteInContainer1(token.m_first))
			token.m_3c = 0;
		else if (pet.m_3300 != token.m_first)
			token.m_3c = 1;
		else
			token.m_3c = 2;
		switch (token.m_3c) {
		case 0:
			token.m_plan.m_index = 0x61;
			break;
		case 1:
			token.m_plan.m_index = pet.CanISnagHang() && pet.IsSpriteBeingHeldByCursor1(token.m_first) && g_ShlGlobals->m_30 ? 0x54 : 0x41;
			token.m_plan.m_28 = 0;
			token.m_plan.m_2c = 0;
			break;
		case 2:
			token.m_plan.m_index = 0x10;
			break;
		}
		break;
	case 3:
		if (token.m_3c < 2) {
			pet.m_goalManager->GetActiveGoalToken()->m_34 = 0;
			pet.m_goalManager->UpdateGoals();
		} else {
			pet.DetachSprites(10, 0x29a);
			token.m_34 = 5;
		}
		break;
	case 4:
		if (!pet.IsSpriteInContainer1(token.m_first) && !pet.IsSpriteAboveHorizon1(token.m_first) && ++token.m_134 <= 3) {
			pet.m_goalManager->GetActiveGoalToken()->m_34 = 0;
			pet.m_goalManager->UpdateGoals();
		} else
			token.m_34 = 5;
		break;
	}
}

const char *GoalCircleTogether::c_goalName = "circleTogether";

GoalCircleTogether::GoalCircleTogether() : Goal(20017, c_goalName, true, 'DEF ')
{
	m_14 = true;
}

GoalCircleTogether::GoalCircleTogether(const GoalCircleTogether &other) : Goal(other)
{
}

int GoalCircleTogether::Filter(CharacterSprite &sprite, GoalSearchContext context, EventName event, int &a,
	XTSmartPtr<AlpoSprite *> &first, XTSmartPtr<AlpoSprite *> &second, int &b, int &c, int &d)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	if (!pet.IsAgeRight(m_19, m_forNewborn, m_forInfant))
		return 0;
	return pet.FilterByRelationship(m_registryIndex, sprite, context, event, a, first, second, b, c, d, RelationshipRange(2, 1, 2, 0), (EventName)-1);
}

void GoalCircleTogether::Execute(CharacterSprite &sprite, GoalToken &token)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	token.m_139 = true;
	switch (token.m_34) {
	case 0:
		pet.EyesPleased();
		token.m_138 = false;
		token.m_plan.m_index = 0x11;
		token.m_plan.m_28 = token.m_28;
		token.m_plan.m_2c = token.m_2c == -1 ? rand2(8, 12) : token.m_2c;
		token.m_plan.m_30 = token.m_30;
		token.m_plan.m_vars.m_tries = 0;
		break;
	case 3:
	case 4:
		token.m_34 = 5;
		break;
	}
}

const char *GoalClimbWall::c_goalName = "climbWall";

GoalClimbWall::GoalClimbWall() : Goal(20018, c_goalName, true, 'DEF ')
{
	m_08 = 0;
}

GoalClimbWall::GoalClimbWall(const GoalClimbWall &other) : Goal(other)
{
}

int GoalClimbWall::Filter(CharacterSprite &sprite, GoalSearchContext context, EventName event, int &a,
	XTSmartPtr<AlpoSprite *> &first, XTSmartPtr<AlpoSprite *> &second, int &b, int &c, int &d)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	int mood = 0, count = 0, attitude = 0, liking = 0, other = 0, otherCount = 0, bonus = 0;
	double factor = 1.0;
	int score = 0;
	if (!pet.IsAgeRight(m_19, m_forNewborn, m_forInfant))
		return 0;
	if (context != 2 && context != 3)
		return 0;
	if (!pet.AmICatlike())
		return 0;
	if (!g_Oberon.m_0004->GetHasClimbableWalls())
		return 0;
	if (!g_ShlGlobals->m_30 || !pet.AmIOKToDoStuff())
		return 0;
	if (!pet.GetIsCatz() && !pet.GetIsDogz())
		return 0;
	if (first && first != g_EmptySprite)
		return 0;
	first = XTSmartPtr<AlpoSprite *>(g_EmptySprite);
	if (second && second != g_EmptySprite)
		return 0;
	second = XTSmartPtr<AlpoSprite *>(g_EmptySprite);
	a = 75;
	b = 0;
	mood += pet.GetPersonality()->MatchAttitude(DataValue(100, 75), 5);
	count++;
	mood += pet.GetPersonality()->MatchAttitude(DataValue(100, 75), 0);
	count++;
	score = (count == 0 ? 0 : mood / count) + attitude / 3 + liking / 3 + (otherCount == 0 ? 0 : other / (otherCount * 3));
	score += bonus;
	return (int)(score * factor);
}

void GoalClimbWall::Execute(CharacterSprite &sprite, GoalToken &token)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	token.m_139 = false;
	switch (token.m_34) {
	case 0:
		token.m_plan.m_index = 0x12;
		token.m_plan.m_28 = token.m_28;
		break;
	case 4:
		if (token.m_28 == 0 && ++token.m_134 <= 3) {
			pet.m_goalManager->GetActiveGoalToken()->m_34 = 0;
			pet.m_goalManager->UpdateGoals();
			break;
		}
	case 3:
		token.m_34 = 5;
		break;
	}
}

const char *GoalClothed::c_goalName = "clothed";

GoalClothed::GoalClothed() : Goal(20019, c_goalName, true, 'DEF ')
{
	m_16 = false;
}

GoalClothed::GoalClothed(const GoalClothed &other) : Goal(other)
{
}

int GoalClothed::Filter(CharacterSprite &, GoalSearchContext, EventName, int &, XTSmartPtr<AlpoSprite *> &,
	XTSmartPtr<AlpoSprite *> &, int &, int &, int &)
{
	return 0;
}

void GoalClothed::Execute(CharacterSprite &sprite, GoalToken &token)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	token.m_139 = true;
	switch (token.m_34) {
	case 0: {
		if (pet.GetIsNewborn()) {
			token.m_34 = 5;
			break;
		}
		token.m_138 = true;
		token.m_plan.m_index = 0x36;
		int trait9 = pet.GetTraitValue2(&pet, (BehaviorTrait)9);
		int trait6 = pet.GetTraitValue2(&pet, (BehaviorTrait)6);
		if (pet.IFeelOKAbout(token.m_first) && !pet.IFeelFinickyAbout(token.m_first) && trait9 <= 75 && (trait6 >= 10 || !PercentChance(25)))
			token.m_plan.m_28 = 0x17c;
		else if (pet.GetTraitValue2(&pet, (BehaviorTrait)7) < 50)
			token.m_plan.m_28 = 0x17d;
		else
			token.m_plan.m_28 = 0x17e;
		token.m_plan.m_2c = 0;
		token.m_plan.m_30 = 0;
		token.m_first = XTSmartPtr<AlpoSprite *>(g_EmptySprite);
		token.m_plan.m_first = XTSmartPtr<AlpoSprite *>(g_EmptySprite);
		break;
	}
	case 3:
	case 4:
		token.m_34 = 5;
		break;
	}
}

const char *GoalComfortPet::c_goalName = "comfortPet";

GoalComfortPet::GoalComfortPet() : Goal(20020, c_goalName, true, 'DEF ')
{
	m_14 = true;
}

GoalComfortPet::GoalComfortPet(const GoalComfortPet &other) : Goal(other)
{
	m_19 = true;
	m_forInfant = true;
}

int GoalComfortPet::Filter(CharacterSprite &sprite, GoalSearchContext context, EventName event, int &a,
	XTSmartPtr<AlpoSprite *> &first, XTSmartPtr<AlpoSprite *> &second, int &b, int &c, int &d)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	if (!pet.IsAgeRight(m_19, m_forNewborn, m_forInfant))
		return 0;
	return pet.FilterByRelationship(m_registryIndex, sprite, context, event, a, first, second, b, c, d, RelationshipRange(1, 0, 0, 2), (EventName)-1);
}

void GoalComfortPet::Execute(CharacterSprite &sprite, GoalToken &token)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	token.m_139 = true;
	switch (token.m_34) {
	case 0: {
		token.m_138 = true;
		token.m_plan.m_index = 0x13;
		PetSprite *other = ((PetSprite *)(AlpoSprite *)token.m_second);
		bool mine = pet.AmIAnAdultToYou(other);
		bool theirs = other->AmIAnAdultToYou(&pet);
		if ((!mine && !theirs) || (mine && theirs))
			token.m_34 = 5;
		else
			token.m_plan.m_28 = mine;
		break;
	}
	case 3:
	case 4:
		token.m_34 = 5;
		break;
	}
}

const char *GoalDealWithEnemy::c_goalName = "dealWithEnemy";

GoalDealWithEnemy::GoalDealWithEnemy() : Goal(20021, c_goalName, true, 'DEF ')
{
	m_14 = true;
	m_15 = true;
	m_19 = true;
}

GoalDealWithEnemy::GoalDealWithEnemy(const GoalDealWithEnemy &other) : Goal(other)
{
}

int GoalDealWithEnemy::Filter(CharacterSprite &sprite, GoalSearchContext context, EventName event, int &a,
	XTSmartPtr<AlpoSprite *> &first, XTSmartPtr<AlpoSprite *> &second, int &b, int &c, int &d)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	if (!pet.IsAgeRight(m_19, m_forNewborn, m_forInfant))
		return 0;
	return pet.FilterByRelationship(m_registryIndex, sprite, context, event, a, first, second, b, c, d, RelationshipRange(0, 0, 0, 0), (EventName)-1);
}

void GoalDealWithEnemy::Execute(CharacterSprite &sprite, GoalToken &token)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	token.m_139 = true;
	int mine = 0x13f;
	int theirs = 0x140;
	switch (rand2(1, 3)) {
	case 1:
		mine = 0x13f;
		theirs = 0x140;
		break;
	case 2:
		mine = 0x13b;
		theirs = 0x13c;
		break;
	case 3:
		mine = 0x13d;
		theirs = 0x13e;
		break;
	}
	pet.StandardFaceToFaceGoalLogic(token, (UAction)mine, (UAction)theirs, 50);
}

const char *GoalDefendMe::c_goalName = "GoalDefendMe";

GoalDefendMe::GoalDefendMe() : Goal(20022, c_goalName, true, 'DEF ')
{
	m_forNewborn = true;
}

GoalDefendMe::GoalDefendMe(const GoalDefendMe &other) : Goal(other)
{
}

int GoalDefendMe::Filter(CharacterSprite &, GoalSearchContext, EventName, int &, XTSmartPtr<AlpoSprite *> &,
	XTSmartPtr<AlpoSprite *> &, int &, int &, int &)
{
	return 0;
}

void GoalDefendMe::Execute(CharacterSprite &, GoalToken &token)
{
	token.m_139 = false;
	switch (token.m_34) {
	case 0:
		token.m_138 = true;
		token.m_plan.m_index = 0x14;
		token.m_plan.m_second = token.m_second;
		break;
	case 3:
	case 4:
		token.m_34 = 5;
		break;
	}
}

const char *GoalDefendToy::c_goalName = "defendToy";

GoalDefendToy::GoalDefendToy() : Goal(20023, c_goalName, true, 'DEF ')
{
	m_14 = true;
}

GoalDefendToy::GoalDefendToy(const GoalDefendToy &other) : Goal(other)
{
}

int GoalDefendToy::Filter(CharacterSprite &sprite, GoalSearchContext context, EventName event, int &a,
	XTSmartPtr<AlpoSprite *> &first, XTSmartPtr<AlpoSprite *> &second, int &b, int &c, int &d)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	int mood = 0, count = 0, attitude = 0, liking = 0, other = 0, otherCount = 0, bonus = 0;
	double factor = 1.0;
	int score = 0;
	if (!pet.IsAgeRight(m_19, m_forNewborn, m_forInfant))
		return 0;
	if (context != 0 || event != 0x2a)
		return 0;
	if (!pet.AmIDoglike())
		return 0;
	if (!g_ShlGlobals->m_30)
		return 0;
	if (first != 0 && (first->GetAdjValue((EAdj)0) == 4 || first->GetAdjValue((EAdj)0) == 5))
		return 0;
	if (!pet.IsThisAPet(second))
		return 0;
	RelationshipRange range(0, 0, 1, 0, 0);
	PetSprite *partner = (PetSprite *)(AlpoSprite *)second;
	bool adult = pet.AmIAnAdultToYou(partner) || partner->AmIAnAdultToYou(&pet);
	if (!pet.MatchRelationshipRangeCheck(range, adult))
		return 0;
	if (!first || first == g_EmptySprite)
		return 0;
	if (!adult && !pet.MatchRelationships(second, range, false))
		return 0;
	a = 99;
	bonus = 10000;
	score = (count == 0 ? 0 : mood / count) + attitude / 3 + liking / 3 + (otherCount == 0 ? 0 : other / (otherCount * 3));
	score += bonus;
	return (int)(score * factor);
}

void GoalDefendToy::Execute(CharacterSprite &, GoalToken &token)
{
	token.m_139 = true;
	switch (token.m_34) {
	case 0:
		token.m_138 = true;
		token.m_plan.m_index = 0x15;
		break;
	case 3:
	case 4:
		token.m_34 = 5;
		break;
	}
}

const char *GoalDigUpSprite::c_goalName = "digUpSprite";

GoalDigUpSprite::GoalDigUpSprite() : Goal(20024, c_goalName, true, 'DEF ')
{
}

GoalDigUpSprite::GoalDigUpSprite(const GoalDigUpSprite &other) : Goal(other)
{
}

int GoalDigUpSprite::Filter(CharacterSprite &sprite, GoalSearchContext context, EventName event, int &a,
	XTSmartPtr<AlpoSprite *> &first, XTSmartPtr<AlpoSprite *> &second, int &b, int &c, int &d)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	int mood = 0, count = 0, attitude = 0, liking = 0, other = 0, otherCount = 0, bonus = 0;
	double factor = 1.0;
	int score = 0;
	if (!pet.IsAgeRight(m_19, m_forNewborn, m_forInfant) || (context != 0 && context != 2 && context != 3) || !pet.AmIDoglike()
		|| !pet.AmIOKToDoStuff() || !g_ShlGlobals->m_30
		|| (first != 0 && (first->GetAdjValue((EAdj)0) == 4 || first->GetAdjValue((EAdj)0) == 5)))
		return 0;
	if (first == 0 || first == g_EmptySprite)
		first = XTSmartPtr<AlpoSprite *>(g_EmptySprite);
	else if (first && first->GetAdjValue((EAdj)2) == 16) {
		second = first;
		first = XTSmartPtr<AlpoSprite *>(g_EmptySprite);
	} else
		return 0;
	if (second == 0 || second == g_EmptySprite) {
		AlpoSprite *hole = pet.GetHoleToDigUp();
		if (!hole)
			return 0;
		second = XTSmartPtr<AlpoSprite *>(hole);
	} else if (second->GetAdjValue((EAdj)2) != 16)
		return 0;
	a = (context == 0 && event != 20 && event != 5 && event != 6 && event != 21 && event != 4) ? 25 : 75;
	mood += pet.GetPersonality()->MatchAttitude(DataValue(100, 50), 1);
	count++;
	mood += pet.GetPersonality()->MatchAttitude(DataValue(75, 50), 0);
	count++;
	other += pet.GetPersonality()->MatchAttitude(DataValue(100, 50), 4);
	otherCount++;
	other += pet.GetPersonality()->MatchAttitude(DataValue(100, 50), 10);
	otherCount++;
	score = (count == 0 ? 0 : mood / count) + attitude / 3 + liking / 3 + (otherCount == 0 ? 0 : other / (otherCount * 3));
	score += bonus;
	return (int)(score * factor);
}

void GoalDigUpSprite::Execute(CharacterSprite &, GoalToken &token)
{
	token.m_139 = true;
	switch (token.m_34) {
	case 0:
		token.m_plan.m_index = 0x16;
		token.m_plan.m_28 = 0;
		break;
	case 3:
		token.m_34 = 5;
		break;
	case 4:
		token.m_34 = 5;
		break;
	}
}

const char *GoalEat::c_goalName = "eat";

GoalEat::GoalEat() : Goal(20025, c_goalName, true, 'DEF ')
{
	m_19 = true;
	m_forInfant = true;
}

GoalEat::GoalEat(const GoalEat &other) : Goal(other)
{
}

int GoalEat::Filter(CharacterSprite &sprite, GoalSearchContext context, EventName event, int &a,
	XTSmartPtr<AlpoSprite *> &first, XTSmartPtr<AlpoSprite *> &second, int &b, int &c, int &d)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	int attitude = 0;
	double factor = 1.0;
	if (!pet.IsAgeRight(m_19, m_forNewborn, m_forInfant))
		return 0;
	if (context != 0 && context != 1 && context != 3)
		return 0;
	if (!g_ShlGlobals->m_30)
		return 0;
	if (first != 0 && (first->GetAdjValue((EAdj)0) == 4 || first->GetAdjValue((EAdj)0) == 5))
		return 0;
	int hunger = pet.GetPetBiorhythm2(&pet, (PetBiorhythm)1);
	if (first && first != g_EmptySprite) {
		if (pet.IsSpriteInStrongContainer1(first) && !first->GetRooted())
			return 0;
		if (first == g_CursorSprite || first->GetAdjValue((EAdj)12) <= 50 || !pet.IFeelOKAbout(first))
			return 0;
		if (hunger > 10 && pet.GetSpriteHoldingSprite1(first) != g_CursorSprite && pet.IFeelFinickyAbout(first))
			return 0;
		attitude = first == XTSmartPtr<AlpoSprite *>(g_EmptySprite) ? 0 : pet.GetPersonality()->MatchAttitude(DataValue(100, 100), XTSmartPtr<AlpoSprite *>(first));
	} else {
		first = pet.FindSomethingToEat();
		if (!first)
			return 0;
	}
	if (second && second != g_EmptySprite) {
		if (first == g_EmptySprite)
			return 0;
	} else
		second = XTSmartPtr<AlpoSprite *>(g_EmptySprite);
	int energy = pet.GetPetBiorhythm2(&pet, (PetBiorhythm)0);
	bool treat = first && first->GetAdjValue((EAdj)7) == 14;
	if (hunger < 10 && energy > 10 && !treat) {
		factor = 10.0;
		a = 99;
	} else if (hunger < 95 && pet.GetSpriteHoldingSprite1(first) == g_CursorSprite && !treat) {
		factor = 10.0;
		a = 98;
	} else if (pet.IsThisATrainableTreat(first)) {
		switch (event) {
		case 3:
		case 5:
		case 6:
		case 19:
		case 21:
			if (pet.MeetFoodFinickinessRequirement(first) && (pet.m_goalManager->GetActiveGoalToken()->m_index != 7 || pet.m_goalManager->GetActiveGoalToken()->m_first != first)) {
				factor = 10.0;
				a = 99;
			} else
				a = 75;
			break;
		default:
			return 0;
		}
	} else if (hunger < 20)
		a = 75;
	else
		return 0;
	return (int)((attitude / 3 + 50) * factor);
}

void GoalEat::Execute(CharacterSprite &sprite, GoalToken &token)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	token.m_139 = true;
	switch (token.m_34) {
	case 0:
		if (++token.m_134 > 3) {
			token.m_138 = true;
			token.m_plan.m_index = 0x36;
			token.m_plan.m_28 = 0x1f3;
			token.m_plan.m_2c = 1;
			token.m_plan.m_30 = 0;
			break;
		}
		if (!token.m_first || token.m_first == g_EmptySprite || (pet.IsSpriteInStrongContainer1(token.m_first) && !token.m_first->GetRooted())) {
			token.m_34 = 5;
			break;
		}
		if (pet.IsSpriteInContainer1(token.m_first) && !token.m_first->GetRooted())
			token.m_3c = 0;
		else if (!pet.MeetFoodFinickinessRequirement(token.m_first))
			token.m_3c = 4;
		else if (pet.GetIsEatableSizeObject(token.m_first))
			token.m_3c = 3;
		else if (pet.m_3300 == token.m_first)
			token.m_3c = 2;
		else
			token.m_3c = 1;
		switch (token.m_3c) {
		case 0:
			token.m_plan.m_index = 0x61;
			break;
		case 1:
			pet.ResetStack((ResetType)1, 5);
			token.m_plan.m_index = pet.CanISnagHang() && pet.IsSpriteBeingHeldByCursor1(token.m_first) && g_ShlGlobals->m_30 ? 0x54 : pet.GetAdjValue((EAdj)1) ? 0x41 : 0x5d;
			token.m_plan.m_28 = 0;
			token.m_plan.m_2c = 1;
			break;
		case 2:
			token.m_plan.m_index = 0x18;
			break;
		case 3:
			token.m_plan.m_index = 0x19;
			break;
		case 4:
			token.m_138 = true;
			if (XTimestamp().SecondsSince(pet.m_recentFlags.m_10) < 30)
				token.m_plan.m_index = 0x61;
			else
				token.m_plan.m_index = 0x57;
			break;
		}
		break;
	case 3:
		if (token.m_plan.m_index != 0x41 && token.m_3c < 2 && (token.m_134 <= 3 || !PercentChance(50))) {
			token.m_134 = 0;
			pet.m_goalManager->GetActiveGoalToken()->m_34 = 0;
			pet.m_goalManager->UpdateGoals();
		} else
			token.m_34 = 5;
		break;
	case 4:
		if (pet.IsSpriteBeingHeldByCursor1(token.m_first) && pet.m_goalManager->GetCurrentGoalOf(0x67, token.m_first, 0, 0))
			token.m_34 = 5;
		else {
			pet.m_goalManager->GetActiveGoalToken()->m_34 = 0;
			pet.m_goalManager->UpdateGoals();
		}
		break;
	}
}

const char *GoalEmotional::c_goalName = "emotional";

// guessed; always in place
inline bool IsPetFree(PetSprite &pet, PetSprite *other)
{
	return !pet.IsPetInAnAlignmentGoal(other);
}

GoalEmotional::GoalEmotional() : Goal(20026, c_goalName, true, 'DEF ')
{
	m_16 = false;
}

GoalEmotional::GoalEmotional(const GoalEmotional &other) : Goal(other)
{
}

int GoalEmotional::Filter(CharacterSprite &, GoalSearchContext, EventName, int &, XTSmartPtr<AlpoSprite *> &,
	XTSmartPtr<AlpoSprite *> &, int &, int &, int &)
{
	return 0;
}

void GoalEmotional::Execute(CharacterSprite &sprite, GoalToken &token)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	token.m_139 = true;
	switch (token.m_34) {
	case 0:
		token.m_138 = true;
		token.m_plan.m_index = 0x1a;
		if (token.m_second != g_EmptySprite) {
			token.m_first = token.m_plan.m_first = token.m_second;
		}
		token.m_plan.m_28 = token.m_28;
		token.m_plan.m_2c = token.m_2c;
		token.m_plan.m_30 = token.m_30;
		token.m_28 = -1;
		token.m_2c = -1;
		token.m_30 = -1;
		break;
	case 3:
		token.m_34 = 5;
		if (token.m_28 != -1 && (!pet.IsThisAPet(token.m_plan.m_first) || IsPetFree(pet, ((PetSprite *)(AlpoSprite *)token.m_second))))
			pet.m_goalManager->AddGoal(GoalToken(token.m_28, token.m_38, token.m_first, g_EmptySprite, token.m_2c, token.m_30, -1));
		break;
	case 4:
		token.m_34 = 5;
		break;
	}
}

const char *GoalEnterPetDoor::c_goalName = "enterPetDoor";

GoalEnterPetDoor::GoalEnterPetDoor() : Goal(20027, c_goalName, true, 'DEF ')
{
	m_17 = true;
}

GoalEnterPetDoor::GoalEnterPetDoor(const GoalEnterPetDoor &other) : Goal(other)
{
}

int GoalEnterPetDoor::Filter(CharacterSprite &, GoalSearchContext, EventName, int &, XTSmartPtr<AlpoSprite *> &,
	XTSmartPtr<AlpoSprite *> &, int &, int &, int &)
{
	return 0;
}

void GoalEnterPetDoor::Execute(CharacterSprite &sprite, GoalToken &token)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	token.m_139 = false;
	if (pet.AmIHostChar())
		token.m_34 = 4;
	switch (token.m_34) {
	case 0:
		token.m_138 = true;
		token.m_plan.m_index = 0x1b;
		break;
	case 3:
	case 4:
		token.m_34 = 5;
		break;
	}
}

const char *GoalExploreOceanWaves::c_goalName = "exploreOceanWaves";

GoalExploreOceanWaves::GoalExploreOceanWaves() : Goal(20028, c_goalName, true, 'DEF ')
{
}

GoalExploreOceanWaves::GoalExploreOceanWaves(const GoalExploreOceanWaves &other) : Goal(other)
{
}

int GoalExploreOceanWaves::Filter(CharacterSprite &, GoalSearchContext, EventName, int &, XTSmartPtr<AlpoSprite *> &,
	XTSmartPtr<AlpoSprite *> &, int &, int &, int &)
{
	return 0;
}

void GoalExploreOceanWaves::Execute(CharacterSprite &, GoalToken &token)
{
}

const char *GoalFierceInfant::c_goalName = "fierceInfant";

GoalFierceInfant::GoalFierceInfant() : Goal(20029, c_goalName, true, 'DEF ')
{
	m_forInfant = true;
}

GoalFierceInfant::GoalFierceInfant(const GoalFierceInfant &other) : Goal(other)
{
}

int GoalFierceInfant::Filter(CharacterSprite &sprite, GoalSearchContext context, EventName event, int &a,
	XTSmartPtr<AlpoSprite *> &first, XTSmartPtr<AlpoSprite *> &second, int &b, int &c, int &d)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	int mood = 0, count = 0, attitude = 0, liking = 0, other = 0, otherCount = 0, bonus = 0;
	double factor = 1.0;
	int score = 0;
	if (!pet.IsAgeRight(m_19, m_forNewborn, m_forInfant))
		return 0;
	if (context != 3)
		return 0;
	if (!g_ShlGlobals->m_30 || !pet.AmIOKToDoStuff())
		return 0;
	if (pet.m_internals.m_dependentID == -1)
		return 0;
	if (first && first != g_EmptySprite)
		return 0;
	first = XTSmartPtr<AlpoSprite *>(pet.GetCloseToy(0));
	if (!first || first == g_EmptySprite)
		return 0;
	if (second && second != g_EmptySprite)
		return 0;
	second = XTSmartPtr<AlpoSprite *>(g_EmptySprite);
	a = 98;
	bonus = 100;
	score = (count == 0 ? 0 : mood / count) + attitude / 3 + liking / 3 + (otherCount == 0 ? 0 : other / (otherCount * 3));
	score += bonus;
	return (int)(score * factor);
}

void GoalFierceInfant::Execute(CharacterSprite &, GoalToken &token)
{
	token.m_139 = false;
	switch (token.m_34) {
	case 0:
		token.m_138 = true;
		token.m_plan.m_index = 0x1d;
		token.m_plan.m_28 = token.m_28;
		token.m_plan.m_2c = token.m_28;
		token.m_plan.m_30 = token.m_28;
		break;
	case 3:
	case 4:
		token.m_34 = 5;
		break;
	}
}

const char *GoalFollowSprite::c_goalName = "followSprite";

GoalFollowSprite::GoalFollowSprite() : Goal(20030, c_goalName, true, 'DEF ')
{
	m_forInfant = true;
	m_08 = 100;
	m_0c = 1;
	m_10 = 0;
}

GoalFollowSprite::GoalFollowSprite(const GoalFollowSprite &other) : Goal(other)
{
}

int GoalFollowSprite::Filter(CharacterSprite &sprite, GoalSearchContext context, EventName event, int &a,
	XTSmartPtr<AlpoSprite *> &first, XTSmartPtr<AlpoSprite *> &second, int &b, int &c, int &d)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	int mood = 0, count = 0, attitude = 0, liking = 0, other = 0, otherCount = 0, bonus = 0;
	double factor = 1.0;
	int score = 0;
	if (!pet.IsAgeRight(m_19, m_forNewborn, m_forInfant))
		return 0;
	if (context != 0 && context != 3)
		return 0;
	if (!pet.AmIOKToDoStuff())
		return 0;
	if (first != 0 && (first->GetAdjValue((EAdj)0) == 4 || first->GetAdjValue((EAdj)0) == 5))
		return 0;
	if (first && first != g_EmptySprite) {
		if (pet.IsSpriteInStrongContainer1(first) && !first->GetRooted())
			return 0;
	} else if (second && second != g_EmptySprite)
		first = second;
	else
		first = XTSmartPtr<AlpoSprite *>(g_CursorSprite);
	int speed = pet.GetSpriteSpeed1(first);
	bool isPrey = first && first->GetAdjValue((EAdj)34) >= 50 && speed > 0;
	DataValue adjective;
	pet.GetPersonality()->GetSpriteAttitude(28, adjective);
	bool isLiked = first && first->GetAdjValue((EAdj)34) > 0 && first->GetAdjValue((EAdj)28) > 0 && adjective.GetValue() >= 50;
	RelationshipRange range(1, 0, 2, 1, 1);
	if (!pet.IFeelOKAbout(first) || pet.IFeelFinickyAbout(first))
		return 0;
	if (pet.IsThisAPet(first) && !pet.MatchRelationships(first, range, true))
		return 0;
	if ((isPrey && pet.AmICatlike()) || isLiked) {
		factor *= 3.0;
		second = XTSmartPtr<AlpoSprite *>(g_EmptySprite);
	} else
		factor *= speed > 0 ? 0.5 : 0.1;
	if (first->GetRooted() && pet.m_goalManager->DidGoalMinutes(m_registryIndex, isLiked ? 1 : 3) && PercentChance(95))
		return 0;
	attitude = first == XTSmartPtr<AlpoSprite *>(g_EmptySprite) ? 0 : pet.GetPersonality()->MatchAttitude(DataValue(100, 100), XTSmartPtr<AlpoSprite *>(first));
	second = XTSmartPtr<AlpoSprite *>(g_EmptySprite);
	a = (context == 0 && event != 20 && event != 5 && event != 6 && event != 21 && event != 4) ? 25 : 75;
	b = !isPrey && !isLiked ? pet.m_internals.m_0000 : pet.m_internals.m_0000 * 2;
	c = PercentChance(pet.AmICatlike() ? 50 : 80) ? 1 : 27;
	d = 0;
	mood += pet.GetPersonality()->MatchAttitude(DataValue(100, 100), 3);
	count++;
	mood += pet.GetPersonality()->MatchAttitude(DataValue(100, 50), 1);
	count++;
	mood += pet.GetPersonality()->MatchAttitude(DataValue(50, 50), 2);
	count++;
	other += pet.GetPersonality()->MatchAttitude(DataValue(100, 50), 10);
	otherCount++;
	score = (count == 0 ? 0 : mood / count) + attitude / 3 + liking / 3 + (otherCount == 0 ? 0 : other / (otherCount * 3));
	score += bonus;
	return (int)(score * factor);
}

void GoalFollowSprite::Execute(CharacterSprite &, GoalToken &token)
{
	token.m_139 = true;
	switch (token.m_34) {
	case 0: {
		token.m_plan.m_index = 0x1e;
		if (token.m_second != g_EmptySprite)
			token.m_first = token.m_plan.m_first = token.m_second;
		token.m_plan.m_28 = token.m_28;
		token.m_plan.m_2c = token.m_2c;
		token.m_plan.m_30 = token.m_30;
		break;
	}
	case 3:
	case 4:
		token.m_34 = 5;
		break;
	}
}

const char *GoalGiveGiftSolo::c_goalName = "giveGiftSolo";

GoalGiveGiftSolo::GoalGiveGiftSolo() : Goal(20031, c_goalName, true, 'DEF ')
{
	m_19 = true;
}

GoalGiveGiftSolo::GoalGiveGiftSolo(const GoalGiveGiftSolo &other) : Goal(other)
{
}

int GoalGiveGiftSolo::Filter(CharacterSprite &sprite, GoalSearchContext context, EventName event, int &a,
	XTSmartPtr<AlpoSprite *> &first, XTSmartPtr<AlpoSprite *> &second, int &b, int &c, int &d)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	int mood = 0, count = 0, attitude = 0, liking = 0, other = 0, otherCount = 0, bonus = 0;
	double factor = 1.0;
	int score = 0;
	if (!pet.IsAgeRight(m_19, m_forNewborn, m_forInfant) || (context != 0 && context != 3) || !pet.AmIOKToDoStuff() || (first != 0 && (first->GetAdjValue((EAdj)0) == 4 || first->GetAdjValue((EAdj)0) == 5)))
		return 0;
	RelationshipRange range(2, 0, 2, 1);
	if (second && second != g_EmptySprite) {
		if (!pet.IFeelOKAbout(second) || pet.IFeelFinickyAbout(second))
			return 0;
		if (pet.IsThisAPet(second) && !pet.MatchRelationships(second, range, true))
			return 0;
	} else {
		second = pet.FindFetchPartner();
		if (!second)
			return 0;
	}
	attitude = second == XTSmartPtr<AlpoSprite *>(g_EmptySprite) ? 0 : pet.GetPersonality()->MatchAttitude(DataValue(100, 100), XTSmartPtr<AlpoSprite *>(second));
	a = 75;
	if (first && first != g_EmptySprite)
		return 0;
	bool isPet = pet.IsThisAPet(second);
	{
	RelationshipType relation;
	pet.GetSpriteRelationship(second, relation, false);
	if (isPet && pet.AmIAnAdultToYou((PetSprite *)(AlpoSprite *)second)) {
		first = pet.FindChildToy();
		factor = 10.0;
		a = 98;
	} else if (isPet && relation.m_8 == 2 && relation.m_c >= 1) {
		first = pet.FindRomanticToy();
		factor = 5.0;
	} else if (pet.GetTraitValue2(&pet, (BehaviorTrait)1) == 100 && pet.GetTraitValue2(&pet, (BehaviorTrait)2) < 30) {
		first = pet.FindPlayToy();
		factor = 3.0;
	} else if (pet.GetTraitValue2(&pet, (BehaviorTrait)9) > 75) {
		first = pet.FindGroomVanityToy();
		factor = 3.0;
	} else if (pet.GetTraitValue2(&pet, (BehaviorTrait)7) > 75 && PercentChance(75)) {
		first = pet.FindSweetKindToy();
		factor = 1.5;
	} else
		first = pet.FindPlayToy();
	}
	if (!first || pet.IsSpriteInStrongContainer1(first))
		return 0;
	mood += pet.GetPersonality()->MatchAttitude(DataValue(0, 75), 2);
	count++;
	mood += pet.GetPersonality()->MatchAttitude(DataValue(100, 75), 7);
	count++;
	other += pet.GetPersonality()->MatchAttitude(DataValue(100, 50), 3);
	otherCount++;
	score = (count == 0 ? 0 : mood / count) + attitude / 3 + liking / 3 + (otherCount == 0 ? 0 : other / (otherCount * 3));
	score += bonus;
	return (int)(score * factor);
}

void GoalGiveGiftSolo::Execute(CharacterSprite &sprite, GoalToken &token)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	token.m_139 = true;
	switch (token.m_34) {
	case 0:
		if (pet.IsSpriteInStrongContainer1(token.m_first)) {
			token.m_34 = 5;
			break;
		}
		if (token.m_3c != 3) {
			if (pet.IsSpriteInContainer1(token.m_first))
				token.m_3c = 0;
			else
				token.m_3c = pet.m_3300 == token.m_first ? 2 : 1;
		}
		switch (token.m_3c) {
		case 0:
			token.m_plan.m_index = 0x61;
			break;
		case 1:
			token.m_plan.m_index = pet.CanISnagHang() && pet.IsSpriteBeingHeldByCursor1(token.m_first) && g_ShlGlobals->m_30 ? 0x54 : 0x41;
			token.m_plan.m_28 = 0;
			token.m_plan.m_2c = 0;
			break;
		case 2:
			token.m_plan.m_index = 6;
			token.m_plan.m_28 = token.m_28;
			break;
		case 3:
			if (pet.IsSpriteInStrongContainer1(token.m_first)) {
				token.m_34 = 5;
				break;
			}
			token.m_plan.m_index = 0x46;
			token.m_plan.m_first = token.m_first;
			token.m_plan.m_second = token.m_second;
			token.m_plan.m_vars.m_tries = 0;
			break;
		}
		break;
	case 3:
		if (token.m_3c < 2) {
			pet.m_goalManager->GetActiveGoalToken()->m_34 = 0;
			pet.m_goalManager->UpdateGoals();
		} else if (token.m_3c == 2 && PercentChance(50)) {
			token.m_3c = 3;
			pet.m_goalManager->GetActiveGoalToken()->m_34 = 0;
			pet.m_goalManager->UpdateGoals();
		} else
			token.m_34 = 5;
		break;
	case 4:
		token.m_34 = 5;
		break;
	}
}

const char *GoalGivingGiftsTogether::c_goalName = "givingGiftsTogether";

GoalGivingGiftsTogether::GoalGivingGiftsTogether() : Goal(20032, c_goalName, true, 'DEF ')
{
	m_14 = true;
	m_15 = true;
}

GoalGivingGiftsTogether::GoalGivingGiftsTogether(const GoalGivingGiftsTogether &other) : Goal(other)
{
}

int GoalGivingGiftsTogether::Filter(CharacterSprite &sprite, GoalSearchContext context, EventName event, int &a,
	XTSmartPtr<AlpoSprite *> &first, XTSmartPtr<AlpoSprite *> &second, int &b, int &c, int &d)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	if (!pet.IsAgeRight(m_19, m_forNewborn, m_forInfant))
		return 0;
	return pet.FilterByRelationship(m_registryIndex, sprite, context, event, a, first, second, b, c, d, RelationshipRange(2, 1, 2, 1), (EventName)-1);
}

void GoalGivingGiftsTogether::Execute(CharacterSprite &sprite, GoalToken &token)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	token.m_139 = true;
	switch (token.m_34) {
	case 0:
		switch (token.m_3c) {
		case 0:
			pet.DetachSprites(-1, 0x29a);
			pet.SetupFaceToFaceMaltoscript(token, 0x14, (EventName)0x1c, 0x20);
			break;
		case 1:
			token.m_plan.m_index = 0x20;
			token.m_plan.m_28 = token.m_28;
			break;
		}
		break;
	case 3:
		if (token.m_3c == 0) {
			pet.m_goalManager->GetActiveGoalToken()->m_34 = 0;
			token.m_3c = 1;
			pet.m_goalManager->UpdateGoals();
		} else
			token.m_34 = 5;
		break;
	case 4:
		token.m_34 = 5;
		break;
	}
}

const char *GoalGoToOpenFullscreenArea::c_goalName = "goToOpenFullscreenArea";

GoalGoToOpenFullscreenArea::GoalGoToOpenFullscreenArea() : Goal(20033, c_goalName, true, 'DEF ')
{
	m_16 = false;
}

GoalGoToOpenFullscreenArea::GoalGoToOpenFullscreenArea(const GoalGoToOpenFullscreenArea &other) : Goal(other)
{
}

int GoalGoToOpenFullscreenArea::Filter(CharacterSprite &, GoalSearchContext, EventName, int &, XTSmartPtr<AlpoSprite *> &,
	XTSmartPtr<AlpoSprite *> &, int &, int &, int &)
{
	return 0;
}

void GoalGoToOpenFullscreenArea::Execute(CharacterSprite &, GoalToken &token)
{
	token.m_139 = true;
	switch (token.m_34) {
	case 0:
		token.m_plan.m_index = 0x22;
		token.m_plan.m_28 = token.m_28;
		token.m_plan.m_2c = token.m_2c;
		break;
	case 3:
	case 4:
		token.m_34 = 5;
		break;
	}
}

const char *GoalGoToSprite::c_goalName = "goToSprite";

GoalGoToSprite::GoalGoToSprite() : Goal(20036, c_goalName, true, 'DEF ')
{
}

GoalGoToSprite::GoalGoToSprite(const GoalGoToSprite &other) : Goal(other)
{
}

int GoalGoToSprite::Filter(CharacterSprite &, GoalSearchContext, EventName, int &, XTSmartPtr<AlpoSprite *> &,
	XTSmartPtr<AlpoSprite *> &, int &, int &, int &)
{
	return 0;
}

void GoalGoToSprite::Execute(CharacterSprite &sprite, GoalToken &token)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	token.m_139 = true;
	switch (token.m_34) {
	case 0:
		token.m_plan.m_index = 0x23;
		token.m_plan.m_first = token.m_first;
		token.m_plan.m_second = token.m_second;
		token.m_plan.m_28 = 1;
		token.m_plan.m_2c = token.m_28 == 0 || token.m_28 == -1 ? pet.m_internals.m_0000 / 2 : token.m_28;
		token.m_plan.m_30 = 1;
		break;
	case 3:
	case 4:
		pet.m_goalManager->GetActiveGoalToken()->m_34 = 5;
		break;
	}
}

const char *GoalGravityGame::c_goalName = "gravityGame";

GoalGravityGame::GoalGravityGame() : Goal(20034, c_goalName, true, 'DEF ')
{
}

GoalGravityGame::GoalGravityGame(const GoalGravityGame &other) : Goal(other)
{
}

int GoalGravityGame::Filter(CharacterSprite &sprite, GoalSearchContext context, EventName event, int &a,
	XTSmartPtr<AlpoSprite *> &first, XTSmartPtr<AlpoSprite *> &second, int &b, int &c, int &d)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	int mood = 0, count = 0, attitude = 0, liking = 0, other = 0, otherCount = 0, bonus = 0;
	double factor = 1.0;
	int score = 0;
	if (!pet.IsAgeRight(m_19, m_forNewborn, m_forInfant))
		return 0;
	if (context != 0 && context != 2 && context != 3)
		return 0;
	if (!pet.AmICatlike())
		return 0;
	if (!g_ShlGlobals->m_30 || !pet.AmIOKToDoStuff())
		return 0;
	if (first != 0 && (first->GetAdjValue((EAdj)0) == 4 || first->GetAdjValue((EAdj)0) == 5))
		return 0;
	if (!pet.GetIsCatz() && !pet.GetIsDogz())
		return 0;
	if (first && first != g_EmptySprite) {
		if (pet.IsSpriteInStrongContainer1(first) || first == g_CursorSprite || first->GetAdjValue((EAdj)8) == 100 || pet.IsThisAPet(first))
			return 0;
	} else {
		first = pet.FindPlayToy();
		if (!first)
			return 0;
	}
	if (!pet.IFeelOKAbout(first) || pet.IFeelFinickyAbout(first))
		return 0;
	attitude = first == XTSmartPtr<AlpoSprite *>(g_EmptySprite) ? 0 : pet.GetPersonality()->MatchAttitude(DataValue(100, 100), XTSmartPtr<AlpoSprite *>(first));
	if (second == 0 || second == g_EmptySprite)
		second = XTSmartPtr<AlpoSprite *>(g_EmptySprite);
	else if (second == g_CursorSprite) {
		second = XTSmartPtr<AlpoSprite *>(g_EmptySprite);
		factor = 0.5;
	} else
		return 0;
	a = 75;
	b = 0;
	mood += pet.GetPersonality()->MatchAttitude(DataValue(100, 100), 1);
	count++;
	mood += pet.GetPersonality()->MatchAttitude(DataValue(100, 100), 5);
	count++;
	score = (count == 0 ? 0 : mood / count) + attitude / 3 + liking / 3 + (otherCount == 0 ? 0 : other / (otherCount * 3));
	score += bonus;
	return (int)(score * factor);
}

void GoalGravityGame::Execute(CharacterSprite &sprite, GoalToken &token)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	token.m_139 = true;
	switch (token.m_34) {
	case 0:
		if (pet.IsSpriteInStrongContainer1(token.m_first)) {
			token.m_34 = 5;
			break;
		}
		if (pet.IsSpriteInContainer1(token.m_first))
			token.m_3c = 0;
		else if (pet.m_3300 != token.m_first)
			token.m_3c = 1;
		else
			token.m_3c = 2;
		switch (token.m_3c) {
		case 0:
			token.m_138 = false;
			token.m_plan.m_index = 0x61;
			break;
		case 1:
			token.m_plan.m_index = pet.CanISnagHang() && pet.IsSpriteBeingHeldByCursor1(token.m_first) && g_ShlGlobals->m_30 ? 0x54 : 0x41;
			token.m_plan.m_28 = 0;
			token.m_plan.m_2c = 0;
			break;
		case 2:
			token.m_138 = true;
			token.m_plan.m_index = 5;
			token.m_plan.m_28 = 0;
			token.m_plan.m_first = g_EmptySprite;
			break;
		}
		break;
	case 3:
		if (token.m_3c >= 2 && !PercentChance(80))
			token.m_34 = 5;
		else {
			pet.m_goalManager->GetActiveGoalToken()->m_34 = 0;
			pet.m_goalManager->UpdateGoals();
		}
		break;
	case 4:
		token.m_34 = 5;
		break;
	}
}

const char *GoalGreetPet::c_goalName = "greetPet";

GoalGreetPet::GoalGreetPet() : Goal(20035, c_goalName, true, 'DEF ')
{
	m_14 = true;
	m_15 = true;
	m_19 = true;
	m_forInfant = true;
	m_17 = true;
}

GoalGreetPet::GoalGreetPet(const GoalGreetPet &other) : Goal(other)
{
}

int GoalGreetPet::Filter(CharacterSprite &sprite, GoalSearchContext context, EventName event, int &a,
	XTSmartPtr<AlpoSprite *> &first, XTSmartPtr<AlpoSprite *> &second, int &b, int &c, int &d)
{
	if (event < 0x18 || event > 0x25)
		return 0;
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	if (!pet.IsAgeRight(m_19, m_forNewborn, m_forInfant))
		return 0;
	return pet.FilterByRelationship(m_registryIndex, sprite, context, event, a, first, second, b, c, d, RelationshipRange(-1, 0, 0, 1), (EventName)-1);
}

void GoalGreetPet::Execute(CharacterSprite &sprite, GoalToken &token)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	bool isKind0 = false;
	AlpoSprite *other = token.m_second;
	token.m_139 = true;
	RelationshipType relation;
	pet.GetSpriteRelationship(other, relation, false);
	if (relation.m_8 == 0)
		isKind0 = true;
	if (pet.AmIAnAdultToYou(other))
		pet.StandardFaceToFaceGoalLogic(token, (UAction)0x15d, (UAction)0x15e, 50);
	else if (pet.AmIAChildToYou(other))
		pet.StandardFaceToFaceGoalLogic(token, (UAction)0x15e, (UAction)0x15d, 50);
	else if (isKind0) {
		if (PercentChance(50))
			pet.StandardFaceToFaceGoalLogic(token, (UAction)0x13b, (UAction)0x13c, 50);
		else
			pet.StandardFaceToFaceGoalLogic(token, (UAction)0x13d, (UAction)0x13e, 50);
	} else
		pet.StandardFaceToFaceGoalLogic(token, (UAction)0x133, (UAction)0x134, 50);
}

const char *GoalGreetNewSpecies::c_goalName = "greetNewSpecies";

GoalGreetNewSpecies::GoalGreetNewSpecies() : Goal(20037, c_goalName, true, 'DEF ')
{
	m_19 = true;
	m_forInfant = true;
	m_17 = true;
}

GoalGreetNewSpecies::GoalGreetNewSpecies(const GoalGreetNewSpecies &other) : Goal(other)
{
}

int GoalGreetNewSpecies::Filter(CharacterSprite &, GoalSearchContext, EventName, int &, XTSmartPtr<AlpoSprite *> &,
	XTSmartPtr<AlpoSprite *> &, int &, int &, int &)
{
	return 0;
}

void GoalGreetNewSpecies::Execute(CharacterSprite &sprite, GoalToken &token)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	token.m_139 = true;
	switch (token.m_34) {
	case 0:
		pet.DetachSprites(-1, 0x29a);
		token.m_138 = true;
		token.m_plan.m_index = 0x36;
		token.m_plan.m_28 = 0x18f;
		token.m_plan.m_2c = 1;
		token.m_plan.m_30 = 0;
		break;
	case 3:
	case 4:
		token.m_34 = 5;
		break;
	}
}

const char *GoalGreetUser::c_goalName = "greetUser";

GoalGreetUser::GoalGreetUser() : Goal(20038, c_goalName, true, 'DEF ')
{
	m_17 = true;
}

GoalGreetUser::GoalGreetUser(const GoalGreetUser &other) : Goal(other)
{
}

int GoalGreetUser::Filter(CharacterSprite &, GoalSearchContext, EventName, int &, XTSmartPtr<AlpoSprite *> &,
	XTSmartPtr<AlpoSprite *> &, int &, int &, int &)
{
	return 0;
}

void GoalGreetUser::Execute(CharacterSprite &sprite, GoalToken &token)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	token.m_139 = true;
	switch (token.m_34) {
	case 0:
		token.m_138 = true;
		switch (token.m_3c) {
		case 0:
			token.m_plan.m_index = 0x23;
			token.m_plan.m_first = g_CursorSprite;
			token.m_plan.m_28 = 0;
			token.m_plan.m_2c = pet.m_internals.m_0000;
			token.m_plan.m_30 = 1;
			break;
		case 1:
			token.m_plan.m_index = 0x36;
			token.m_plan.m_28 = g_ShlGlobals->m_30 ? 0x18e : 0x258;
			token.m_plan.m_2c = 1;
			token.m_plan.m_30 = 1;
			break;
		}
		break;
	case 3:
	case 4:
		if (token.m_3c < 1) {
			token.m_3c++;
			pet.m_goalManager->GetActiveGoalToken()->m_34 = 0;
			pet.m_goalManager->UpdateGoals();
		} else
			token.m_34 = 5;
		break;
	}
}

const char *GoalGroom::c_goalName = "groom";

GoalGroom::GoalGroom() : Goal(20039, c_goalName, true, 'DEF ')
{
	m_19 = true;
}

GoalGroom::GoalGroom(const GoalGroom &other) : Goal(other)
{
}

int GoalGroom::Filter(CharacterSprite &sprite, GoalSearchContext context, EventName event, int &a,
	XTSmartPtr<AlpoSprite *> &first, XTSmartPtr<AlpoSprite *> &second, int &b, int &c, int &d)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	int mood = 0, count = 0, attitude = 0, liking = 0, other = 0, otherCount = 0, bonus = 0;
	double factor = 1.0;
	int score = 0;
	if (!pet.IsAgeRight(m_19, m_forNewborn, m_forInfant))
		return 0;
	if (context != 1 && context != 3)
		return 0;
	if (!g_ShlGlobals->m_30)
		return 0;
	if (first == 0 || first == g_EmptySprite)
		first = XTSmartPtr<AlpoSprite *>(g_EmptySprite);
	else
		return 0;
	if (second == 0 || second == g_EmptySprite)
		second = XTSmartPtr<AlpoSprite *>(g_EmptySprite);
	else
		return 0;
	int need = pet.GetPetBiorhythm2(&pet, (PetBiorhythm)5);
	if (IsSaverOn())
		need = 0;
	a = need > 90 ? 98 : 75;
	if (need > 70)
		bonus = 100;
	else {
		if (context == 1 && PercentChance(90))
			return 0;
		if (pet.AmICatlike())
			bonus = 50;
		else
			bonus = 25;
	}
	mood += pet.GetPersonality()->MatchAttitude(DataValue(100, 75), 9);
	count++;
	score = (count == 0 ? 0 : mood / count) + attitude / 3 + liking / 3 + (otherCount == 0 ? 0 : other / (otherCount * 3));
	score += bonus;
	return (int)(score * factor);
}

void GoalGroom::Execute(CharacterSprite &sprite, GoalToken &token)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	token.m_139 = true;
	switch (token.m_34) {
	case 0:
		pet.DetachSprites(-1, 0x29a);
		token.m_138 = true;
		token.m_plan.m_index = 0x36;
		token.m_plan.m_28 = 0x194;
		token.m_plan.m_2c = 0;
		token.m_plan.m_30 = 0;
		break;
	case 3:
	case 4:
		token.m_34 = 5;
		break;
	}
}

const char *GoalGroomCapturedSprite::c_goalName = "groomCapturedSprite";

GoalGroomCapturedSprite::GoalGroomCapturedSprite() : Goal(20040, c_goalName, true, 'DEF ')
{
	m_19 = true;
}

GoalGroomCapturedSprite::GoalGroomCapturedSprite(const GoalGroomCapturedSprite &other) : Goal(other)
{
}

int GoalGroomCapturedSprite::Filter(CharacterSprite &sprite, GoalSearchContext context, EventName event, int &a,
	XTSmartPtr<AlpoSprite *> &first, XTSmartPtr<AlpoSprite *> &second, int &b, int &c, int &d)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	int mood = 0, count = 0, attitude = 0, liking = 0, other = 0, otherCount = 0, bonus = 0;
	double factor = 1.0;
	int score = 0;
	if (!pet.IsAgeRight(m_19, m_forNewborn, m_forInfant)
		|| (context != 3)
		|| !g_ShlGlobals->m_30
		|| (pet.m_internals.m_dependentID == -1)
		|| (first && first != g_EmptySprite))
		return 0;
	first = XTSmartPtr<AlpoSprite *>(g_EmptySprite);
	XTSmartPtr<AlpoSprite *> infant(g_Oberon.FindPet(pet.GetDependentID()));
	if (!((PetSprite *)(AlpoSprite *)infant)->GetIsNewborn())
		return 0;
	if (second == 0 || second == g_EmptySprite)
		second = infant;
	else if (second != infant)
		return 0;
	a = 98;
	bonus = 100;
	score = (count == 0 ? 0 : mood / count) + attitude / 3 + liking / 3 + (otherCount == 0 ? 0 : other / (otherCount * 3));
	score += bonus;
	return (int)(score * factor);
}

void GoalGroomCapturedSprite::Execute(CharacterSprite &sprite, GoalToken &token)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	token.m_139 = true;
	switch (token.m_34) {
	case 0:
		token.m_138 = true;
		switch (token.m_3c) {
		case 0:
			pet.DetachSprites(-1, 0x29a);
			token.m_plan.m_index = 0xa;
			token.m_plan.m_second = token.m_second;
			token.m_plan.m_28 = 0;
			token.m_plan.m_2c = 1;
			token.m_plan.m_30 = 1;
			break;
		case 1:
			pet.LookAtSprite1(token.m_second);
			token.m_plan.m_index = 0x24;
			token.m_plan.m_second = token.m_second;
			token.m_plan.m_28 = 0x195;
			token.m_plan.m_2c = 1;
			token.m_plan.m_30 = 0;
			break;
		case 2:
			token.m_plan.m_index = 0xa;
			token.m_plan.m_second = token.m_second;
			token.m_plan.m_28 = 1;
			token.m_plan.m_2c = 0;
			token.m_plan.m_30 = 0;
			break;
		}
		break;
	case 3:
		if (token.m_3c < 2) {
			token.m_3c++;
			pet.m_goalManager->GetActiveGoalToken()->m_34 = 0;
			pet.m_goalManager->UpdateGoals();
		} else {
			pet.DetachSprites(-1, 0x29a);
			token.m_34 = 5;
		}
		break;
	case 4:
		pet.DetachSprites(-1, 0x29a);
		token.m_34 = 5;
		break;
	}
}

const char *GoalGroomOther::c_goalName = "groomOther";

GoalGroomOther::GoalGroomOther() : Goal(20041, c_goalName, true, 'DEF ')
{
	m_14 = true;
	m_15 = true;
	m_19 = true;
}

GoalGroomOther::GoalGroomOther(const GoalGroomOther &other) : Goal(other)
{
}

int GoalGroomOther::Filter(CharacterSprite &sprite, GoalSearchContext context, EventName event, int &a,
	XTSmartPtr<AlpoSprite *> &first, XTSmartPtr<AlpoSprite *> &second, int &b, int &c, int &d)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	if (!pet.IsAgeRight(m_19, m_forNewborn, m_forInfant))
		return 0;
	return pet.FilterByRelationship(m_registryIndex, sprite, context, event, a, first, second, b, c, d, RelationshipRange(2, 2, 3, 1), (EventName)-1);
}

void GoalGroomOther::Execute(CharacterSprite &sprite, GoalToken &token)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	token.m_139 = true;
	pet.StandardFaceToFaceGoalLogic(token, (UAction)0x155, (UAction)0x156, -2);
}

const char *GoalHairball::c_goalName = "hairball";

GoalHairball::GoalHairball() : Goal(20042, c_goalName, true, 'DEF ')
{
	m_16 = false;
}

GoalHairball::GoalHairball(const GoalHairball &other) : Goal(other)
{
}

int GoalHairball::Filter(CharacterSprite &sprite, GoalSearchContext context, EventName event, int &a,
	XTSmartPtr<AlpoSprite *> &first, XTSmartPtr<AlpoSprite *> &second, int &b, int &c, int &d)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	int mood = 0, count = 0, attitude = 0, liking = 0, other = 0, otherCount = 0, bonus = 0;
	double factor = 1.0;
	int score = 0;
	if ((!pet.IsAgeRight(m_19, m_forNewborn, m_forInfant))
		|| (context != 1 && context != 3)
		|| (!pet.AmICatlike())
		|| (!g_ShlGlobals->m_30)
		|| (!pet.GetIsDogz() && !pet.GetIsCatz())
		|| (!pet.m_internals.m_00d1)
		|| (!PercentChance(5) && (pet.m_internals.m_0018 >= 420 || !PercentChance(25))))
		return 0;
	if (first && first != g_EmptySprite)
		return 0;
	first = XTSmartPtr<AlpoSprite *>(g_EmptySprite);
	if (second && second != g_EmptySprite)
		return 0;
	second = XTSmartPtr<AlpoSprite *>(g_EmptySprite);
	a = 99;
	if (pet.GetTraitValue2(&pet, (BehaviorTrait)11) > 0) {
		mood += pet.GetPersonality()->MatchAttitude(DataValue(100, 75), 11);
		count++;
	} else
		bonus = 200;
	if (pet.m_petzInfo->m_biorhythms[3].GetVal() > 10)
		factor = 3.0;
	score = (count == 0 ? 0 : mood / count) + attitude / 3 + liking / 3 + (otherCount == 0 ? 0 : other / (otherCount * 3));
	score += bonus;
	return (int)(score * factor);
}

void GoalHairball::Execute(CharacterSprite &sprite, GoalToken &token)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	token.m_139 = false;
	switch (token.m_34) {
	case 0:
		pet.DetachSprites(-1, 0x29a);
		token.m_plan.m_index = 0x26;
		break;
	case 3:
	case 4:
		token.m_34 = 5;
		break;
	}
}

const char *GoalHoardSprites::c_goalName = "hoardSprites";

GoalHoardSprites::GoalHoardSprites() : Goal(20043, c_goalName, true, 'DEF ')
{
}

GoalHoardSprites::GoalHoardSprites(const GoalHoardSprites &other) : Goal(other)
{
}

int GoalHoardSprites::Filter(CharacterSprite &sprite, GoalSearchContext context, EventName event, int &a,
	XTSmartPtr<AlpoSprite *> &first, XTSmartPtr<AlpoSprite *> &second, int &b, int &c, int &d)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	int mood = 0, count = 0, attitude = 0, liking = 0, other = 0, otherCount = 0, bonus = 0;
	double factor = 1.0;
	int score = 0;
	if (!pet.IsAgeRight(m_19, m_forNewborn, m_forInfant))
		return 0;
	if (context != 2)
		return 0;
	if (IsSaverOn())
		return 0;
	if (!g_ShlGlobals->m_30 || !pet.AmIOKToDoStuff())
		return 0;
	if (first && first != g_EmptySprite)
		return 0;
	first = XTSmartPtr<AlpoSprite *>(g_EmptySprite);
	if (second && second != g_EmptySprite)
		return 0;
	second = XTSmartPtr<AlpoSprite *>(g_EmptySprite);
	a = 98;
	mood += pet.GetPersonality()->MatchAttitude(DataValue(100, 50), 12);
	count++;
	score = (count == 0 ? 0 : mood / count) + attitude / 3 + liking / 3 + (otherCount == 0 ? 0 : other / (otherCount * 3));
	score += bonus;
	return (int)(score * factor);
}

void GoalHoardSprites::Execute(CharacterSprite &sprite, GoalToken &token)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	token.m_139 = true;
	switch (token.m_34) {
	case 0:
		if (token.m_first != g_EmptySprite && pet.IsSpriteInStrongContainer1(token.m_first)) {
			token.m_34 = 5;
			break;
		}
		if (token.m_3c == 0) {
			token.m_first = token.m_plan.m_first = pet.GetHoardingSprite();
			if (token.m_first == 0) {
				token.m_34 = 5;
				break;
			}
		}
		if (token.m_3c != 4) {
			if (pet.IsSpriteInContainer1(token.m_first))
				token.m_3c = 1;
			else if (pet.m_3300 == token.m_first)
				token.m_3c = 3;
			else
				token.m_3c = 2;
		}
		switch (token.m_3c) {
		case 1:
			token.m_plan.m_index = 0x61;
			break;
		case 2:
			token.m_plan.m_index = pet.IsSpriteBeingHeldByCursor1(token.m_first) && g_ShlGlobals->m_30 ? 0x54 : 0x41;
			token.m_plan.m_28 = 0;
			token.m_plan.m_2c = 0;
			break;
		case 3:
			token.m_plan.m_index = 0x28;
			break;
		case 4:
			token.m_plan.m_index = 0x25;
			break;
		}
		break;
	case 3:
		if (token.m_3c >= 4 && !PercentChance(90)) {
			token.m_34 = 5;
			break;
		}
		if (token.m_3c == 3)
			token.m_3c = pet.AmICatlike() && PercentChance(25) ? 4 : 0;
		pet.m_goalManager->GetActiveGoalToken()->m_34 = 0;
		pet.m_goalManager->UpdateGoals();
		break;
	case 4:
		token.m_34 = 5;
		break;
	}
}

const char *GoalHostPassThrough::c_goalName = "hostPassThrough";

GoalHostPassThrough::GoalHostPassThrough() : Goal(20044, c_goalName, true, 'DEF ')
{
}

GoalHostPassThrough::GoalHostPassThrough(const GoalHostPassThrough &other) : Goal(other)
{
}

int GoalHostPassThrough::Filter(CharacterSprite &, GoalSearchContext, EventName, int &, XTSmartPtr<AlpoSprite *> &,
	XTSmartPtr<AlpoSprite *> &, int &, int &, int &)
{
	return 0;
}

void GoalHostPassThrough::Execute(CharacterSprite &sprite, GoalToken &token)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	token.m_139 = true;
	switch (token.m_34) {
	case 0:
		switch (token.m_3c) {
		case 0:
			token.m_plan.m_index = 0x21;
			break;
		case 1:
			token.m_plan.m_index = 0x17;
			token.m_plan.m_first = token.m_first;
			token.m_plan.m_28 = 1;
			break;
		case 2:
			token.m_plan.m_index = 0x36;
			token.m_plan.m_first = token.m_second;
			token.m_plan.m_28 = 0x18e;
			token.m_plan.m_2c = 1;
			token.m_plan.m_30 = 0;
			break;
		case 3:
			pet.GetAnyOffEdgePoint(sprite, pet.m_4b80);
			pet.m_4ae4->SetDrawPoint(pet.m_4b80);
			token.m_plan.m_first = pet.m_4ae4;
			pet.m_4b9a = true;
			token.m_plan.m_index = 0x23;
			token.m_plan.m_28 = pet.m_internals.m_0000;
			break;
		}
		break;
	case 3:
		if (token.m_3c < 3) {
			if (token.m_3c == 0 && PercentChance(50))
				token.m_3c = 3;
			else
				token.m_3c++;
			token.m_34 = 0;
			pet.m_goalManager->UpdateGoals();
		} else
			token.m_34 = 5;
		break;
	case 4:
		token.m_34 = 5;
		break;
	}
}

const char *GoalIdle::c_goalName = "idle";

GoalIdle::GoalIdle() : Goal(20045, c_goalName, true, 'DEF ')
{
	m_16 = false;
	m_19 = true;
	m_forInfant = true;
}

GoalIdle::GoalIdle(const GoalIdle &other) : Goal(other)
{
}

int GoalIdle::Filter(CharacterSprite &sprite, GoalSearchContext context, EventName event, int &a,
	XTSmartPtr<AlpoSprite *> &first, XTSmartPtr<AlpoSprite *> &second, int &b, int &c, int &d)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	int mood = 0, count = 0, attitude = 0, liking = 0, other = 0, otherCount = 0, bonus = 0;
	double factor = 1.0;
	int score = 0;
	if (!pet.IsAgeRight(m_19, m_forNewborn, m_forInfant))
		return 0;
	if (context != 3)
		return 0;
	if (first && first != g_EmptySprite)
		return 0;
	first = XTSmartPtr<AlpoSprite *>(g_EmptySprite);
	if (second && second != g_EmptySprite)
		return 0;
	second = XTSmartPtr<AlpoSprite *>(g_EmptySprite);
	a = 75;
	bonus = 50;
	score = (count == 0 ? 0 : mood / count) + attitude / 3 + liking / 3 + (otherCount == 0 ? 0 : other / (otherCount * 3));
	score += bonus;
	return (int)(score * factor);
}

void GoalIdle::Execute(CharacterSprite &sprite, GoalToken &token)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	token.m_139 = true;
	switch (token.m_34) {
	case 0:
		token.m_138 = true;
		token.m_plan.m_index = -1;
		if (pet.AmICatlike() && PercentChance(50))
			token.m_plan.m_index = 0xc;
		if (token.m_plan.m_index == -1) {
			token.m_plan.m_index = 0x36;
			if (!g_ShlGlobals->m_30)
				token.m_plan.m_28 = 0x259;
			else if (token.m_28)
				token.m_plan.m_28 = 0x186;
			else
				token.m_plan.m_28 = 0x185;
			token.m_plan.m_2c = token.m_28 == 0;
			token.m_plan.m_30 = 0;
		}
		break;
	case 3:
		if (token.m_28 && token.m_134 < token.m_28) {
			token.m_34 = 0;
			token.m_134++;
			pet.m_goalManager->UpdateGoals();
		} else
			token.m_34 = 5;
		// the original has no break here
	case 4:
		token.m_34 = 5;
		break;
	}
}

const char *GoalIdleWithPet::c_goalName = "idleWithPet";

GoalIdleWithPet::GoalIdleWithPet() : Goal(20046, c_goalName, true, 'DEF ')
{
	m_14 = true;
	m_15 = true;
	m_19 = true;
	m_forInfant = true;
}

GoalIdleWithPet::GoalIdleWithPet(const GoalIdleWithPet &other) : Goal(other)
{
}

int GoalIdleWithPet::Filter(CharacterSprite &sprite, GoalSearchContext context, EventName event, int &a,
	XTSmartPtr<AlpoSprite *> &first, XTSmartPtr<AlpoSprite *> &second, int &b, int &c, int &d)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	if (!pet.IsAgeRight(m_19, m_forNewborn, m_forInfant))
		return 0;
	return pet.FilterByRelationship(m_registryIndex, sprite, context, event, a, first, second, b, c, d, RelationshipRange(1, 0, 0, 1), (EventName)-1);
}

void GoalIdleWithPet::Execute(CharacterSprite &sprite, GoalToken &token)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	token.m_139 = true;
	int mine = 0x137, other = 0x138;
	switch (rand2(1, 5)) {
	case 1:
		mine = 0x137;
		other = 0x138;
		break;
	case 2:
		mine = 0x139;
		other = 0x13a;
		break;
	case 3:
		mine = 0x141;
		other = 0x142;
		break;
	case 4:
		mine = 0x143;
		other = 0x144;
		break;
	case 5:
		mine = 0x153;
		other = 0x154;
		break;
	}
	pet.StandardFaceToFaceGoalLogic(token, (UAction)mine, (UAction)other, 20);
}

const char *GoalInBasket::c_goalName = "inBasket";

GoalInBasket::GoalInBasket() : Goal(20047, c_goalName, true, 'DEF ')
{
}

GoalInBasket::GoalInBasket(const GoalInBasket &other) : Goal(other)
{
}

int GoalInBasket::Filter(CharacterSprite &sprite, GoalSearchContext context, EventName event, int &a,
	XTSmartPtr<AlpoSprite *> &first, XTSmartPtr<AlpoSprite *> &second, int &b, int &c, int &d)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	int mood = 0, count = 0, attitude = 0, liking = 0, other = 0, otherCount = 0, bonus = 0;
	double factor = 1.0;
	int score = 0;
	if (!pet.IsAgeRight(m_19, m_forNewborn, m_forInfant))
		return 0;
	if (context != 0)
		return 0;
	if (!pet.AmIOKToDoStuff() && pet.m_internals.m_dependentID == -1)
		return 0;
	if (first != 0 && (first->GetAdjValue((EAdj)0) == 4 || first->GetAdjValue((EAdj)0) == 5))
		return 0;
	if (!first || first == g_EmptySprite)
		return 0;
	if (pet.IsSpriteInStrongContainer1(first))
		return 0;
	if (!first->IsBasketLike())
		return 0;
	if (!pet.IFeelOKAbout(first) || pet.IFeelFinickyAbout(first))
		return 0;
	attitude = first == XTSmartPtr<AlpoSprite *>(g_EmptySprite) ? 0 : pet.GetPersonality()->MatchAttitude(DataValue(100, 100), XTSmartPtr<AlpoSprite *>(first));
	if (second && second != g_EmptySprite)
		return 0;
	second = XTSmartPtr<AlpoSprite *>(g_EmptySprite);
	a = 98;
	mood += pet.GetPersonality()->MatchAttitude(DataValue(100, 75), 7);
	count++;
	other += pet.GetPersonality()->MatchAttitude(DataValue(0, 50), 3);
	otherCount++;
	score = (count == 0 ? 0 : mood / count) + attitude / 3 + liking / 3 + (otherCount == 0 ? 0 : other / (otherCount * 3));
	score += bonus;
	return (int)(score * factor);
}

void GoalInBasket::Execute(CharacterSprite &sprite, GoalToken &token)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	token.m_139 = false;
	switch (token.m_34) {
	case 0:
		token.m_138 = true;
		token.m_38 = 0x62;
		pet.m_goalManager->PrintOutGoals();
		if (pet.IsSpriteInStrongContainer1(token.m_first)) {
			token.m_34 = 5;
			break;
		}
		if (pet.IsSpriteInContainer1(token.m_first))
			token.m_3c = 0;
		else
			token.m_3c = 1;
		switch (token.m_3c) {
		case 0:
			token.m_plan.m_index = 0x61;
			break;
		case 1:
			token.m_plan.m_index = 0x29;
			token.m_plan.m_28 = token.m_28;
			break;
		}
		break;
	case 3:
		if (token.m_3c == 0) {
			pet.m_goalManager->GetActiveGoalToken()->m_34 = 0;
			pet.m_goalManager->UpdateGoals();
		} else
			token.m_34 = 5;
		break;
	case 4:
		token.m_34 = 5;
		break;
	}
}

const char *GoalInsanity::c_goalName = "insanity";

GoalInsanity::GoalInsanity() : Goal(20048, c_goalName, true, 'DEF ')
{
}

GoalInsanity::GoalInsanity(const GoalInsanity &other) : Goal(other)
{
}

int GoalInsanity::Filter(CharacterSprite &, GoalSearchContext, EventName, int &, XTSmartPtr<AlpoSprite *> &,
	XTSmartPtr<AlpoSprite *> &, int &, int &, int &)
{
	return 0;
}

void GoalInsanity::Execute(CharacterSprite &sprite, GoalToken &token)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	token.m_139 = false;
	switch (token.m_34) {
	case 0:
		token.m_138 = true;
		switch (token.m_3c) {
		case 0:
			if (PercentChance(5) && !pet.AmIHostChar())
				token.m_plan.m_index = 0x1b;
			else if (g_ShlGlobals->m_shellMode && (!pet.AmICatlike() || PercentChance(20)))
				token.m_plan.m_index = 8;
			else if (PercentChance(35))
				token.m_plan.m_index = 0x45;
			else {
				token.m_plan.m_index = 0x2a;
				token.m_plan.m_28 = token.m_28;
				token.m_plan.m_2c = token.m_2c;
				token.m_plan.m_30 = 0;
			}
			token.m_28 = -1;
			token.m_2c = -1;
			token.m_30 = -1;
			return;
		case 1:
			token.m_plan.m_index = 0x2a;
			token.m_plan.m_28 = token.m_28;
			token.m_plan.m_2c = token.m_2c;
			token.m_plan.m_30 = 1;
			token.m_28 = -1;
			token.m_2c = -1;
			token.m_30 = -1;
			return;
		}
		// the original has no break here
	case 3:
		if (token.m_3c < 1) {
			token.m_3c = token.m_3c + 1;
			pet.m_goalManager->GetActiveGoalToken()->m_34 = 0;
			pet.m_goalManager->UpdateGoals();
		} else {
			pet.m_goalManager->GetActiveGoalToken()->m_34 = 5;
			pet.m_goalManager->AddGoal(GoalToken(0x45, token.m_38, XTSmartPtr<AlpoSprite *>(g_EmptySprite), XTSmartPtr<AlpoSprite *>(g_EmptySprite), -1, -1, -1));
			pet.m_goalManager->UpdateGoals();
		}
		break;
	case 4:
		pet.m_goalManager->GetActiveGoalToken()->m_34 = 5;
		pet.m_goalManager->AddGoal(GoalToken(0x45, token.m_38, XTSmartPtr<AlpoSprite *>(g_EmptySprite), XTSmartPtr<AlpoSprite *>(g_EmptySprite), -1, -1, -1));
		pet.m_goalManager->UpdateGoals();
		break;
	}
}

const char *GoalInvestigateSprite::c_goalName = "investigateSprite";

GoalInvestigateSprite::GoalInvestigateSprite() : Goal(20049, c_goalName, true, 'DEF ')
{
	m_16 = false;
}

GoalInvestigateSprite::GoalInvestigateSprite(const GoalInvestigateSprite &other) : Goal(other)
{
}

int GoalInvestigateSprite::Filter(CharacterSprite &, GoalSearchContext, EventName, int &, XTSmartPtr<AlpoSprite *> &,
	XTSmartPtr<AlpoSprite *> &, int &, int &, int &)
{
	return 0;
}

void GoalInvestigateSprite::Execute(CharacterSprite &sprite, GoalToken &token)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	token.m_139 = true;
	switch (token.m_34) {
	case 0:
		if (pet.IsSpriteInStrongContainer1(token.m_first) && !token.m_first->GetRooted()) {
			token.m_34 = 5;
			break;
		}
		if (pet.IsSpriteInContainer1(token.m_first) && !token.m_first->GetRooted())
			token.m_3c = 0;
		else
			token.m_3c = 1;
		switch (token.m_3c) {
		case 0:
			token.m_plan.m_index = 0x61;
			break;
		case 1:
			token.m_plan.m_index = 0x2b;
			break;
		}
		break;
	case 3:
		if (token.m_3c < 1) {
			pet.m_goalManager->GetActiveGoalToken()->m_34 = 0;
			pet.m_goalManager->UpdateGoals();
		} else
			token.m_34 = 5;
		break;
	case 4:
		token.m_34 = 5;
		break;
	}
}

const char *GoalJumpThroughHoop::c_goalName = "jumpThroughHoop";

GoalJumpThroughHoop::GoalJumpThroughHoop() : Goal(20050, c_goalName, true, 'DEF ')
{
}

GoalJumpThroughHoop::GoalJumpThroughHoop(const GoalJumpThroughHoop &other) : Goal(other)
{
}

int GoalJumpThroughHoop::Filter(CharacterSprite &sprite, GoalSearchContext context, EventName event, int &a,
	XTSmartPtr<AlpoSprite *> &first, XTSmartPtr<AlpoSprite *> &second, int &b, int &c, int &d)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	int mood = 0, count = 0, attitude = 0, liking = 0, other = 0, otherCount = 0, bonus = 0;
	double factor = 1.0;
	int score = 0;
	if (!pet.IsAgeRight(m_19, m_forNewborn, m_forInfant))
		return 0;
	if (context != 0)
		return 0;
	if (!pet.AmIOKToDoStuff() && pet.m_internals.m_dependentID == -1)
		return 0;
	if (first != 0 && (first->GetAdjValue((EAdj)0) == 4 || first->GetAdjValue((EAdj)0) == 5))
		return 0;
	if (!pet.GetIsCatz() && !pet.GetIsDogz())
		return 0;
	if (!first || first == g_EmptySprite)
		return 0;
	if (pet.IsSpriteInStrongContainer1(first))
		return 0;
	if (first->GetAdjValue((EAdj)2) != 40)
		return 0;
	if (!pet.IsSpriteBeingHeldByCursor1(first))
		return 0;
	if (!pet.IFeelOKAbout(first) || pet.IFeelFinickyAbout(first))
		return 0;
	attitude = first == XTSmartPtr<AlpoSprite *>(g_EmptySprite) ? 0 : pet.GetPersonality()->MatchAttitude(DataValue(100, 50), XTSmartPtr<AlpoSprite *>(first));
	if (second == 0 || second == g_EmptySprite)
		second = g_CursorSprite;
	else if (second != g_CursorSprite)
		return 0;
	a = 99;
	mood += pet.GetPersonality()->MatchAttitude(DataValue(100, 50), 5);
	count++;
	other += pet.GetPersonality()->MatchAttitude(DataValue(100, 50), 10);
	otherCount++;
	if (g_Oberon.m_0004->GetAdjRegion((EAreaAdj)10).GetN() > 0)
		factor = 3.0;
	score = (count == 0 ? 0 : mood / count) + attitude / 3 + liking / 3 + (otherCount == 0 ? 0 : other / (otherCount * 3));
	score += bonus;
	return (int)(score * factor);
}

void GoalJumpThroughHoop::Execute(CharacterSprite &sprite, GoalToken &token)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	token.m_139 = false;
	switch (token.m_34) {
	case 0:
		if (!pet.IsSpriteBeingHeldByCursor1(token.m_first)) {
			token.m_34 = 5;
			return;
		}
		switch (token.m_3c) {
		case 0:
			token.m_plan.m_index = 0x2c;
			token.m_plan.m_first = token.m_first;
			break;
		}
		break;
	case 3:
		token.m_34 = 5;
		break;
	case 4:
		token.m_34 = 5;
		break;
	}
}

const char *GoalLickNoses::c_goalName = "lickNoses";

GoalLickNoses::GoalLickNoses() : Goal(20051, c_goalName, true, 'DEF ')
{
	m_14 = true;
	m_15 = true;
	m_19 = true;
}

GoalLickNoses::GoalLickNoses(const GoalLickNoses &other) : Goal(other)
{
}

int GoalLickNoses::Filter(CharacterSprite &sprite, GoalSearchContext context, EventName event, int &a,
	XTSmartPtr<AlpoSprite *> &first, XTSmartPtr<AlpoSprite *> &second, int &b, int &c, int &d)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	if (!pet.IsAgeRight(m_19, m_forNewborn, m_forInfant))
		return 0;
	return pet.FilterByRelationship(m_registryIndex, sprite, context, event, a, first, second, b, c, d, RelationshipRange(2, 2, 3, 0), (EventName)-1);
}

void GoalLickNoses::Execute(CharacterSprite &sprite, GoalToken &token)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	token.m_139 = true;
	pet.StandardFaceToFaceGoalLogic(token, (UAction)0x135, (UAction)0x136, 0);
}

const char *GoalLonely::c_goalName = "lonely";

GoalLonely::GoalLonely() : Goal(20052, c_goalName, true, 'DEF ')
{
}

GoalLonely::GoalLonely(const GoalLonely &other) : Goal(other)
{
}

int GoalLonely::Filter(CharacterSprite &, GoalSearchContext, EventName, int &, XTSmartPtr<AlpoSprite *> &,
	XTSmartPtr<AlpoSprite *> &, int &, int &, int &)
{
	return 0;
}

void GoalLonely::Execute(CharacterSprite &sprite, GoalToken &token)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	token.m_139 = true;
	switch (token.m_34) {
	case 0:
		token.m_138 = true;
		switch (token.m_3c) {
		case 0:
			token.m_plan.m_index = 0x2f;
			break;
		case 1:
			token.m_plan.m_index = 0x1e;
			token.m_plan.m_28 = pet.m_internals.m_0000;
			token.m_plan.m_2c = 0x1f9;
			token.m_plan.m_30 = 0;
			break;
		}
		break;
	case 3:
		if (token.m_3c < 1) {
			token.m_3c++;
			pet.m_goalManager->GetActiveGoalToken()->m_34 = 0;
			pet.m_goalManager->UpdateGoals();
		} else
			token.m_34 = 5;
		break;
	case 4:
		token.m_34 = 5;
		break;
	}
}

const char *GoalLookAroundAtToys::c_goalName = "lookAroundAtToys";

GoalLookAroundAtToys::GoalLookAroundAtToys() : Goal(20053, c_goalName, true, 'DEF ')
{
	m_16 = false;
}

GoalLookAroundAtToys::GoalLookAroundAtToys(const GoalLookAroundAtToys &other) : Goal(other)
{
}

int GoalLookAroundAtToys::Filter(CharacterSprite &, GoalSearchContext, EventName, int &, XTSmartPtr<AlpoSprite *> &,
	XTSmartPtr<AlpoSprite *> &, int &, int &, int &)
{
	return 0;
}

void GoalLookAroundAtToys::Execute(CharacterSprite &, GoalToken &token)
{
	token.m_139 = true;
	switch (token.m_34) {
	case 0:
		token.m_138 = true;
		token.m_plan.m_index = 0x30;
		break;
	case 3:
	case 4:
		token.m_34 = 5;
		break;
	}
}

const char *GoalLookAtLover::c_goalName = "lookAtLover";

GoalLookAtLover::GoalLookAtLover() : Goal(20054, c_goalName, true, 'DEF ')
{
	m_19 = true;
}

GoalLookAtLover::GoalLookAtLover(const GoalLookAtLover &other) : Goal(other)
{
}

int GoalLookAtLover::Filter(CharacterSprite &sprite, GoalSearchContext context, EventName event, int &a,
	XTSmartPtr<AlpoSprite *> &first, XTSmartPtr<AlpoSprite *> &second, int &b, int &c, int &d)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	if (!pet.IsAgeRight(m_19, m_forNewborn, m_forInfant))
		return 0;
	return pet.FilterByRelationship(m_registryIndex, sprite, context, event, a, first, second, b, c, d, RelationshipRange(2, 1, 3, 0), (EventName)-1);
}

void GoalLookAtLover::Execute(CharacterSprite &sprite, GoalToken &token)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	token.m_139 = true;
	GoalToken *active = ((PetSprite *)(AlpoSprite *)token.m_second)->m_goalManager->GetActiveGoalToken();
	if (active->m_index == 0x35 && active->m_28 == token.m_28)
		token.m_28 = active->m_28 == 0 ? true : false;
	token.m_plan.m_28 = token.m_28;
	switch (token.m_34) {
	case 0:
		token.m_138 = true;
		token.m_plan.m_index = 0x31;
		break;
	case 3:
	case 4:
		token.m_34 = 5;
		break;
	}
}

const char *GoalLoveEyes::c_goalName = "loveEyes";

GoalLoveEyes::GoalLoveEyes() : Goal(20055, c_goalName, true, 'DEF ')
{
	m_14 = true;
	m_15 = true;
	m_19 = true;
}

GoalLoveEyes::GoalLoveEyes(const GoalLoveEyes &other) : Goal(other)
{
}

int GoalLoveEyes::Filter(CharacterSprite &sprite, GoalSearchContext context, EventName event, int &a,
	XTSmartPtr<AlpoSprite *> &first, XTSmartPtr<AlpoSprite *> &second, int &b, int &c, int &d)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	if (!pet.IsAgeRight(m_19, m_forNewborn, m_forInfant))
		return 0;
	return pet.FilterByRelationship(m_registryIndex, sprite, context, event, a, first, second, b, c, d, RelationshipRange(2, 2, 3, 0), (EventName)-1);
}

void GoalLoveEyes::Execute(CharacterSprite &sprite, GoalToken &token)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	token.m_139 = true;
	pet.StandardFaceToFaceGoalLogic(token, (UAction)0x149, (UAction)0x14a, 20);
}

const char *GoalLureMouse::c_goalName = "lureMouse";

GoalLureMouse::GoalLureMouse() : Goal(20056, c_goalName, true, 'DEF ')
{
	m_17 = true;
}

GoalLureMouse::GoalLureMouse(const GoalLureMouse &other) : Goal(other)
{
}

int GoalLureMouse::Filter(CharacterSprite &sprite, GoalSearchContext context, EventName event, int &a,
	XTSmartPtr<AlpoSprite *> &first, XTSmartPtr<AlpoSprite *> &second, int &b, int &c, int &d)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	int mood = 0, count = 0, attitude = 0, liking = 0, other = 0, otherCount = 0, bonus = 0;
	double factor = 1.0;
	int score = 0;
	if (!pet.IsAgeRight(m_19, m_forNewborn, m_forInfant))
		return 0;
	if (context != 0 && context != 2)
		return 0;
	if (!pet.AmICatlike())
		return 0;
	if (IsSaverOn() || !g_ShlGlobals->m_30 || !pet.AmIOKToDoStuff())
		return 0;
	if (first != 0 && (first->GetAdjValue((EAdj)0) == 4 || first->GetAdjValue((EAdj)0) == 5))
		return 0;
	if (!pet.GetIsCatz() && !pet.GetIsDogz())
		return 0;
	if (pet.GetTraitValue2(&pet, (BehaviorTrait)10) <= 98)
		return 0;
	if (context == 0 && event != 0x13)
		return 0;
	if (!first || first == g_EmptySprite) {
		pfvector<AlpoSprite *, const char *> mice;
		AdjMatch match(eMatchAll);
		match.Append((EAdj)7, eTestEqual, 7);
		int n = GetAlpoList(*g_Oberon.m_0004, mice, match, 2);
		if (!n)
			return 0;
		first = mice[(rand() >> 2) % n];
	}
	if (pet.IsSpriteInStrongContainer1(first) || first->GetAdjValue((EAdj)7) != 7 || first->GetAdjValue((EAdj)8) == 100)
		return 0;
	if (second && second != g_EmptySprite)
		return 0;
	second = XTSmartPtr<AlpoSprite *>(g_EmptySprite);
	a = 98;
	mood += pet.GetPersonality()->MatchAttitude(DataValue(100, 100), 10);
	count++;
	score = (count == 0 ? 0 : mood / count) + attitude / 3 + liking / 3 + (otherCount == 0 ? 0 : other / (otherCount * 3));
	score += bonus;
	return (int)(score * factor);
}

void GoalLureMouse::Execute(CharacterSprite &sprite, GoalToken &token)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	token.m_139 = true;
	switch (token.m_34) {
	case 0:
		if (pet.IsSpriteInStrongContainer1(token.m_first)) {
			token.m_34 = 5;
			break;
		}
		if (token.m_3c >= 1) {
			if (pet.IsSpriteInContainer1(token.m_first))
				token.m_3c = 1;
			else
				token.m_3c = pet.m_3300 != token.m_first ? 2 : 3;
		}
		switch (token.m_3c) {
		case 0:
			token.m_plan.m_index = 0x32;
			token.m_plan.m_28 = 0;
			break;
		case 1:
			token.m_plan.m_index = 0x61;
			break;
		case 2:
			token.m_plan.m_index = pet.CanISnagHang() && pet.IsSpriteBeingHeldByCursor1(token.m_first) && g_ShlGlobals->m_30 ? 0x54 : 0x41;
			token.m_plan.m_28 = 0;
			token.m_plan.m_2c = 0;
			break;
		case 3:
			token.m_plan.m_index = 0x32;
			token.m_plan.m_28 = 1;
			break;
		}
		break;
	case 3:
		if (token.m_3c < 3) {
			if (token.m_3c == 0)
				token.m_3c = 1;
			token.m_34 = 0;
			pet.m_goalManager->UpdateGoals();
		} else
			token.m_34 = 5;
		break;
	case 4:
		token.m_34 = 5;
		break;
	}
}

const char *GoalMarkTerritory::c_goalName = "markTerritory";

GoalMarkTerritory::GoalMarkTerritory() : Goal(20057, c_goalName, true, 'DEF ')
{
}

GoalMarkTerritory::GoalMarkTerritory(const GoalMarkTerritory &other) : Goal(other)
{
}

int GoalMarkTerritory::Filter(CharacterSprite &sprite, GoalSearchContext context, EventName event, int &a,
	XTSmartPtr<AlpoSprite *> &first, XTSmartPtr<AlpoSprite *> &second, int &b, int &c, int &d)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	int mood = 0, count = 0, attitude = 0, liking = 0, other = 0, otherCount = 0, bonus = 0;
	double factor = 1.0;
	int score = 0;
	if (!pet.IsAgeRight(m_19, m_forNewborn, m_forInfant))
		return 0;
	if (context != 3)
		return 0;
	if (!g_ShlGlobals->m_30 || !pet.AmIOKToDoStuff())
		return 0;
	if (first && first != g_EmptySprite)
		return 0;
	first = XTSmartPtr<AlpoSprite *>(g_EmptySprite);
	if (second && second != g_EmptySprite)
		return 0;
	second = XTSmartPtr<AlpoSprite *>(g_EmptySprite);
	a = 25;
	mood += pet.GetPersonality()->MatchAttitude(DataValue(50, 50), 2);
	count++;
	mood += pet.GetPersonality()->MatchAttitude(DataValue(50, 50), 7);
	count++;
	score = (count == 0 ? 0 : mood / count) + attitude / 3 + liking / 3 + (otherCount == 0 ? 0 : other / (otherCount * 3));
	score += bonus;
	return (int)(score * factor);
}

void GoalMarkTerritory::Execute(CharacterSprite &, GoalToken &token)
{
	token.m_139 = true;
	switch (token.m_34) {
	case 0:
		token.m_plan.m_index = 0x34;
		break;
	case 3:
	case 4:
		token.m_34 = 5;
		break;
	}
}

const char *GoalMate::c_goalName = "mate";

GoalMate::GoalMate() : Goal(20058, c_goalName, true, 'DEF ')
{
	m_14 = true;
	m_15 = true;
	m_17 = true;
	m_08 = 1;
}

GoalMate::GoalMate(const GoalMate &other) : Goal(other)
{
}

int GoalMate::Filter(CharacterSprite &sprite, GoalSearchContext context, EventName event, int &a,
	XTSmartPtr<AlpoSprite *> &first, XTSmartPtr<AlpoSprite *> &second, int &b, int &c, int &d)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	if (!pet.IsAgeRight(m_19, m_forNewborn, m_forInfant)
		|| (g_CursorSprite->m_3cc4 > 8400)
		|| pet.m_petzInfo->m_5bb8c
		|| (pet.m_internals.m_dependentID != -1)
		|| pet.AmIHostChar()
		|| (!pet.GetIsCatz() && !pet.GetIsDogz()))
		return 0;
	return pet.FilterByRelationship(m_registryIndex, sprite, context, event, a, first, second, b, c, d, RelationshipRange(2, 4, 4, 0), (EventName)-1) * 20;
}

void GoalMate::Execute(CharacterSprite &, GoalToken &token)
{
	token.m_139 = false;
	switch (token.m_34) {
	case 0: {
		token.m_138 = false;
		token.m_plan.m_index = 0x35;
		GoalToken *active = ((PetSprite *)(AlpoSprite *)token.m_second)->m_goalManager->GetActiveGoalToken();
		if (active->m_index == 0x39 && active->m_28 == token.m_28)
			token.m_28 = active->m_28 == 0 ? true : false;
		token.m_plan.m_28 = token.m_28;
		break;
	}
	case 3:
	case 4:
		token.m_34 = 5;
		break;
	}
}

const char *GoalMetascript::c_goalName = "metascript";

GoalMetascript::GoalMetascript() : Goal(20059, c_goalName, true, 'DEF ')
{
}

GoalMetascript::GoalMetascript(const GoalMetascript &other) : Goal(other)
{
}

int GoalMetascript::Filter(CharacterSprite &, GoalSearchContext, EventName, int &, XTSmartPtr<AlpoSprite *> &,
	XTSmartPtr<AlpoSprite *> &, int &, int &, int &)
{
	return 0;
}

void GoalMetascript::Execute(CharacterSprite &sprite, GoalToken &token)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	token.m_139 = true;
	switch (token.m_34) {
	case 0:
		token.m_plan.m_index = 0x36;
		token.m_plan.m_28 = token.m_28;
		token.m_plan.m_2c = token.m_2c;
		token.m_plan.m_30 = token.m_30;
		break;
	case 3:
	case 4:
		pet.m_goalManager->GetActiveGoalToken()->m_34 = 5;
		break;
	}
}

const char *GoalMothering::c_goalName = "mothering";

GoalMothering::GoalMothering() : Goal(20060, c_goalName, true, 'DEF ')
{
	m_14 = true;
	m_19 = true;
}

GoalMothering::GoalMothering(const GoalMothering &other) : Goal(other)
{
}

int GoalMothering::Filter(CharacterSprite &sprite, GoalSearchContext context, EventName event, int &a,
	XTSmartPtr<AlpoSprite *> &first, XTSmartPtr<AlpoSprite *> &second, int &b, int &c, int &d)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	int mood = 0, count = 0, attitude = 0, liking = 0, other = 0, otherCount = 0, bonus = 0;
	double factor = 1.0;
	int score = 0;
	if (!pet.IsAgeRight(m_19, m_forNewborn, m_forInfant)
		|| (context != 3)
		|| !g_ShlGlobals->m_30
		|| pet.m_internals.m_dependentID == -1
		|| (first != 0 && (first->GetAdjValue((EAdj)0) == 4 || first->GetAdjValue((EAdj)0) == 5))
		|| (first && first != g_EmptySprite))
		return 0;
	first = XTSmartPtr<AlpoSprite *>(g_EmptySprite);
	XTSmartPtr<AlpoSprite *> infant(g_Oberon.FindPet(pet.GetDependentID()));
	if (second == 0 || second == g_EmptySprite)
		second = infant;
	else if (second != infant)
		return 0;
	a = 98;
	bonus = 100;
	score = (count == 0 ? 0 : mood / count) + attitude / 3 + liking / 3 + (otherCount == 0 ? 0 : other / (otherCount * 3));
	score += bonus;
	return (int)(score * factor);
}

void GoalMothering::Execute(CharacterSprite &, GoalToken &token)
{
	token.m_139 = false;
	switch (token.m_34) {
	case 0:
		token.m_138 = true;
		token.m_plan.m_index = 0x37;
		token.m_plan.m_second = token.m_second;
		token.m_plan.m_28 = PercentChance(50) ? 0 : -2;
		token.m_plan.m_2c = 0x1b0;
		break;
	case 3:
	case 4:
		token.m_34 = 5;
		break;
	}
}

const char *GoalMotheringGroom::c_goalName = "motheringGroom";

GoalMotheringGroom::GoalMotheringGroom() : Goal(20061, c_goalName, true, 'DEF ')
{
	m_14 = true;
	m_19 = true;
}

GoalMotheringGroom::GoalMotheringGroom(const GoalMotheringGroom &other) : Goal(other)
{
}

int GoalMotheringGroom::Filter(CharacterSprite &sprite, GoalSearchContext context, EventName event, int &a,
	XTSmartPtr<AlpoSprite *> &first, XTSmartPtr<AlpoSprite *> &second, int &b, int &c, int &d)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	int mood = 0, count = 0, attitude = 0, liking = 0, other = 0, otherCount = 0, bonus = 0;
	double factor = 1.0;
	int score = 0;
	if (!pet.IsAgeRight(m_19, m_forNewborn, m_forInfant)
		|| (context != 3)
		|| !g_ShlGlobals->m_30
		|| pet.m_internals.m_dependentID == -1
		|| (first != 0 && (first->GetAdjValue((EAdj)0) == 4 || first->GetAdjValue((EAdj)0) == 5))
		|| (first && first != g_EmptySprite))
		return 0;
	first = XTSmartPtr<AlpoSprite *>(g_EmptySprite);
	XTSmartPtr<AlpoSprite *> infant(g_Oberon.FindPet(pet.GetDependentID()));
	if (second == 0 || second == g_EmptySprite)
		second = infant;
	else if (second != infant)
		return 0;
	a = 98;
	bonus = 100;
	score = (count == 0 ? 0 : mood / count) + attitude / 3 + liking / 3 + (otherCount == 0 ? 0 : other / (otherCount * 3));
	score += bonus;
	return (int)(score * factor);
}

void GoalMotheringGroom::Execute(CharacterSprite &, GoalToken &token)
{
	token.m_139 = false;
	switch (token.m_34) {
	case 0:
		token.m_138 = true;
		token.m_plan.m_index = 0x37;
		token.m_plan.m_second = token.m_second;
		token.m_plan.m_28 = -2;
		token.m_plan.m_2c = 0x1b1;
		break;
	case 3:
	case 4:
		token.m_34 = 5;
		break;
	}
}

const char *GoalMountSprite::c_goalName = "mountSprite";

GoalMountSprite::GoalMountSprite() : Goal(20062, c_goalName, true, 'DEF ')
{
	m_14 = true;
}

GoalMountSprite::GoalMountSprite(const GoalMountSprite &other) : Goal(other)
{
}

int GoalMountSprite::Filter(CharacterSprite &, GoalSearchContext, EventName, int &, XTSmartPtr<AlpoSprite *> &,
	XTSmartPtr<AlpoSprite *> &, int &, int &, int &)
{
	return 0;
}

void GoalMountSprite::Execute(CharacterSprite &sprite, GoalToken &token)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	token.m_139 = true;
	switch (token.m_34) {
	case 0: {
		token.m_138 = true;
		token.m_plan.m_index = 0x38;
		if (token.m_second != g_EmptySprite)
			token.m_first = token.m_plan.m_first = token.m_second;
		if (pet.IsThisAPet(token.m_plan.m_first)) {
			GoalToken *active = ((PetSprite *)(AlpoSprite *)token.m_first)->m_goalManager->GetActiveGoalToken();
			if (active->m_index == 0x3d && active->m_28 == token.m_28)
				token.m_28 = active->m_28 == 0 ? true : false;
		}
		token.m_plan.m_28 = token.m_28;
		break;
	}
	case 3:
	case 4:
		token.m_34 = 5;
		break;
	}
}

const char *GoalNaughty::c_goalName = "naughty";

GoalNaughty::GoalNaughty() : Goal(20063, c_goalName, true, 'DEF ')
{
}

GoalNaughty::GoalNaughty(const GoalNaughty &other) : Goal(other)
{
}

int GoalNaughty::Filter(CharacterSprite &sprite, GoalSearchContext context, EventName event, int &a,
	XTSmartPtr<AlpoSprite *> &first, XTSmartPtr<AlpoSprite *> &second, int &b, int &c, int &d)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	int mood = 0, count = 0, attitude = 0, liking = 0, other = 0, otherCount = 0, bonus = 0;
	double factor = 1.0;
	int score = 0;
	if (!pet.IsAgeRight(m_19, m_forNewborn, m_forInfant))
		return 0;
	if (context != 2 && context != 3)
		return 0;
	if (!g_ShlGlobals->m_30 || !pet.AmIOKToDoStuff())
		return 0;
	if (first && first != g_EmptySprite)
		return 0;
	first = XTSmartPtr<AlpoSprite *>(g_EmptySprite);
	if (second && second != g_EmptySprite)
		return 0;
	second = XTSmartPtr<AlpoSprite *>(g_EmptySprite);
	a = 98;
	mood += pet.GetPersonality()->MatchAttitude(DataValue(100, 50), 4);
	count++;
	score = (count == 0 ? 0 : mood / count) + attitude / 3 + liking / 3 + (otherCount == 0 ? 0 : other / (otherCount * 3));
	score += bonus;
	return (int)(score * factor);
}

void GoalNaughty::Execute(CharacterSprite &, GoalToken &token)
{
	token.m_139 = true;
	switch (token.m_34) {
	case 0:
		token.m_138 = true;
		if (PercentChance(80)) {
			token.m_plan.m_index = 0x3a;
			token.m_plan.m_28 = PickFrom4(0x23f, 0x240, 0x241, 0x242);
		} else
			token.m_plan.m_index = 0x3b;
		break;
	case 3:
	case 4:
		token.m_34 = 5;
		break;
	}
}

const char *GoalNesting::c_goalName = "nesting";

GoalNesting::GoalNesting() : Goal(20064, c_goalName, true, 'DEF ')
{
	m_19 = true;
}

GoalNesting::GoalNesting(const GoalNesting &other) : Goal(other)
{
}

int GoalNesting::Filter(CharacterSprite &sprite, GoalSearchContext context, EventName event, int &a,
	XTSmartPtr<AlpoSprite *> &first, XTSmartPtr<AlpoSprite *> &second, int &b, int &c, int &d)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	int mood = 0, count = 0, attitude = 0, liking = 0, other = 0, otherCount = 0, bonus = 0;
	double factor = 1.0;
	int score = 0;
	if (!pet.IsAgeRight(m_19, m_forNewborn, m_forInfant))
		return 0;
	if (context != 3 || !g_ShlGlobals->m_30 || pet.m_internals.m_dependentID == -1)
		return 0;
	if (first && first != g_EmptySprite) {
		if (first->GetAdjValue((EAdj)8) < 75 || first->GetAdjValue((EAdj)23) < 75)
			return 0;
	} else {
		AdjMatch match(eMatchAll);
		pfvector<AlpoSprite *, const char *> toys;
		match.Append((EAdj)0, eTestEqual, 6);
		match.Append((EAdj)23, eTestAtLeast, 75);
		match.Append((EAdj)8, eTestAtLeast, 75);
		// the original's: the list is empty, nothing looks for the toys that the match describes
		first = XTSmartPtr<AlpoSprite *>(pet.FindSleepToy(toys));
		if (first == 0)
			return 0;
	}
	XTSmartPtr<AlpoSprite *> infant(g_Oberon.FindPet(pet.GetDependentID()));
	if (second == 0 || second == g_EmptySprite)
		second = infant;
	else if (second != infant)
		return 0;
	a = 98;
	if (pet.GetPetBiorhythm2(&pet, (PetBiorhythm)0) > 80)
		return 0;
	bonus = 80;
	score = (count == 0 ? 0 : mood / count) + attitude / 3 + liking / 3 + (otherCount == 0 ? 0 : other / (otherCount * 3));
	score += bonus;
	return (int)(score * factor);
}

void GoalNesting::Execute(CharacterSprite &sprite, GoalToken &token)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	token.m_139 = true;
	switch (token.m_34) {
	case 0:
		token.m_138 = true;
		if (pet.IsSpriteInStrongContainer1(token.m_first)) {
			token.m_34 = 5;
			return;
		}
		if (pet.IsSpriteInContainer1(token.m_first))
			token.m_3c = 0;
		else if (token.m_3c < 2)
			token.m_3c = 1;
		switch (token.m_3c) {
		case 0:
			token.m_plan.m_index = 0x61;
			token.m_plan.m_first = token.m_first;
			break;
		case 1:
			token.m_plan.m_index = 0x51;
			token.m_plan.m_first = token.m_first;
			token.m_plan.m_28 = 0;
			token.m_plan.m_2c = 1;
			token.m_plan.m_30 = 0;
			break;
		case 2:
			token.m_plan.m_index = 0x52;
			token.m_plan.m_28 = 1;
			token.m_plan.m_2c = PercentChance(70);
			token.m_plan.m_30 = 1;
			break;
		}
		break;
	case 3:
		if (token.m_3c < 2) {
			token.m_3c++;
			pet.m_goalManager->GetActiveGoalToken()->m_34 = 0;
			pet.m_goalManager->UpdateGoals();
		} else
			token.m_34 = 5;
		break;
	case 4:
		token.m_34 = 5;
		break;
	}
}

const char *GoalNewbornWriggle::c_goalName = "newbornWriggle";

GoalNewbornWriggle::GoalNewbornWriggle() : Goal(20065, c_goalName, true, 'DEF ')
{
	m_14 = true;
	m_forNewborn = true;
}

GoalNewbornWriggle::GoalNewbornWriggle(const GoalNewbornWriggle &other) : Goal(other)
{
}

int GoalNewbornWriggle::Filter(CharacterSprite &sprite, GoalSearchContext context, EventName event, int &a,
	XTSmartPtr<AlpoSprite *> &first, XTSmartPtr<AlpoSprite *> &second, int &b, int &c, int &d)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	int mood = 0, count = 0, attitude = 0, liking = 0, other = 0, otherCount = 0, bonus = 0;
	double factor = 1.0;
	int score = 0;
	if (!pet.IsAgeRight(m_19, m_forNewborn, m_forInfant))
		return 0;
	if (context != 2 && context != 3)
		return 0;
	if (!pet.GetIsNewborn())
		return 0;
	if (first == 0)
		first = XTSmartPtr<AlpoSprite *>(g_EmptySprite);
	else if (first != XTSmartPtr<AlpoSprite *>(g_EmptySprite))
		return 0;
	if (second == 0)
		second = XTSmartPtr<AlpoSprite *>(g_EmptySprite);
	else if (second != XTSmartPtr<AlpoSprite *>(g_EmptySprite))
		return 0;
	a = 99;
	bonus = 100;
	score = (count == 0 ? 0 : mood / count) + attitude / 3 + liking / 3 + (otherCount == 0 ? 0 : other / (otherCount * 3));
	score += bonus;
	return (int)(score * factor);
}

void GoalNewbornWriggle::Execute(CharacterSprite &sprite, GoalToken &token)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	token.m_139 = false;
	switch (token.m_34) {
	case 0: {
		token.m_138 = true;
		pet.EyesClosed();
		token.m_plan.m_index = 0x36;
		int age = pet.m_petzInfo->m_biorhythms[8].GetVal();
		if (age > PetzInfo::GetNewbornAge() && PercentChance(age * 2)) {
			if (PercentChance(25)) {
				token.m_plan.m_index = 0x3c;
			} else {
				token.m_plan.m_28 = 0x2a;
			}
		} else {
			token.m_plan.m_28 = 0x1ad;
		}
		token.m_plan.m_2c = 0;
		token.m_plan.m_30 = 0;
		break;
	}
	case 3:
	case 4:
		token.m_34 = 5;
		break;
	}
}

const char *GoalNipAtPet::c_goalName = "nipAtPet";

GoalNipAtPet::GoalNipAtPet() : Goal(20066, c_goalName, true, 'DEF ')
{
	m_14 = true;
	m_15 = true;
}

GoalNipAtPet::GoalNipAtPet(const GoalNipAtPet &other) : Goal(other)
{
}

int GoalNipAtPet::Filter(CharacterSprite &sprite, GoalSearchContext context, EventName event, int &a,
	XTSmartPtr<AlpoSprite *> &first, XTSmartPtr<AlpoSprite *> &second, int &b, int &c, int &d)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	if (!pet.IsAgeRight(m_19, m_forNewborn, m_forInfant))
		return 0;
	if (!pet.AmIDoglike())
		return 0;
	return pet.FilterByRelationship(m_registryIndex, sprite, context, event, a, first, second, b, c, d, RelationshipRange(1, 0, 2, 0, 0), (EventName)-1);
}

void GoalNipAtPet::Execute(CharacterSprite &sprite, GoalToken &token)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	token.m_139 = true;
	switch (token.m_34) {
	case 0:
		switch (token.m_3c) {
		case 0:
			pet.DetachSprites(-1, 0x29a);
			pet.SetupFaceToFaceMaltoscript(token, 0x14, (EventName)0x1b, 0x3d);
			break;
		case 1:
			token.m_plan.m_index = 0x3d;
			token.m_plan.m_28 = token.m_28;
			break;
		}
		break;
	case 3:
		if (token.m_3c == 0) {
			pet.m_goalManager->GetActiveGoalToken()->m_34 = 0;
			token.m_3c = 1;
			pet.m_goalManager->UpdateGoals();
		} else
			token.m_34 = 5;
		break;
	case 4:
		token.m_34 = 5;
		break;
	}
}

const char *GoalNudged::c_goalName = "nudged";

GoalNudged::GoalNudged() : Goal(20067, c_goalName, true, 'DEF ')
{
	m_16 = false;
}

GoalNudged::GoalNudged(const GoalNudged &other) : Goal(other)
{
}

int GoalNudged::Filter(CharacterSprite &, GoalSearchContext, EventName, int &, XTSmartPtr<AlpoSprite *> &,
	XTSmartPtr<AlpoSprite *> &, int &, int &, int &)
{
	return 0;
}

void GoalNudged::Execute(CharacterSprite &, GoalToken &token)
{
	token.m_139 = true;
	switch (token.m_34) {
	case 0:
		token.m_138 = true;
		token.m_plan.m_index = 0x3e;
		break;
	case 3:
	case 4:
		token.m_34 = 5;
		break;
	}
}

const char *GoalNurse::c_goalName = "nurse";

GoalNurse::GoalNurse() : Goal(20068, c_goalName, true, 'DEF ')
{
	m_14 = true;
	m_16 = false;
	m_19 = true;
	m_08 = 1;
}

GoalNurse::GoalNurse(const GoalNurse &other) : Goal(other)
{
}

int GoalNurse::Filter(CharacterSprite &sprite, GoalSearchContext context, EventName event, int &a,
	XTSmartPtr<AlpoSprite *> &first, XTSmartPtr<AlpoSprite *> &second, int &b, int &c, int &d)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	int mood = 0, count = 0, attitude = 0, liking = 0, other = 0, otherCount = 0, bonus = 0;
	double factor = 1.0;
	int score = 0;
	if (!pet.IsAgeRight(m_19, m_forNewborn, m_forInfant)
		|| (context != 3)
		|| !g_ShlGlobals->m_30
		|| pet.m_internals.m_dependentID == -1
		|| (first != 0 && (first->GetAdjValue((EAdj)0) == 4 || first->GetAdjValue((EAdj)0) == 5))
		|| (first && first != g_EmptySprite))
		return 0;
	first = XTSmartPtr<AlpoSprite *>(g_EmptySprite);
	XTSmartPtr<AlpoSprite *> infant(g_Oberon.FindPet(pet.GetDependentID()));
	if (!((PetSprite *)(AlpoSprite *)infant)->GetIsNewborn())
		return 0;
	if (second == 0 || second == g_EmptySprite)
		second = infant;
	else if (second != infant)
		return 0;
	a = 98;
	b = 1;
	bonus = 100;
	score = (count == 0 ? 0 : mood / count) + attitude / 3 + liking / 3 + (otherCount == 0 ? 0 : other / (otherCount * 3));
	score += bonus;
	return (int)(score * factor);
}

void GoalNurse::Execute(CharacterSprite &sprite, GoalToken &token)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	token.m_139 = false;
	switch (token.m_34) {
	case 0: {
		GoalToken *active = pet.m_goalManager->GetActiveGoalToken();
		if (active->m_38 < 100)
			active->m_38 = 100;
		token.m_138 = false;
		token.m_plan.m_index = 0x3f;
		token.m_plan.m_28 = pet.GetIsNewborn() == false ? true : false;
		break;
	}
	case 3:
	case 4:
		token.m_34 = 5;
		break;
	}
}

const char *GoalPainted::c_goalName = "painted";

GoalPainted::GoalPainted() : Goal(20069, c_goalName, true, 'DEF ')
{
	m_16 = false;
}

GoalPainted::GoalPainted(const GoalPainted &other) : Goal(other)
{
}

int GoalPainted::Filter(CharacterSprite &, GoalSearchContext, EventName, int &, XTSmartPtr<AlpoSprite *> &,
	XTSmartPtr<AlpoSprite *> &, int &, int &, int &)
{
	return 0;
}

void GoalPainted::Execute(CharacterSprite &sprite, GoalToken &token)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	token.m_139 = false;
	switch (token.m_34) {
	case 0:
		if (pet.GetIsNewborn()) {
			token.m_34 = 5;
			break;
		}
		token.m_138 = true;
		token.m_plan.m_index = 0x40;
		break;
	case 3:
	case 4:
		token.m_34 = 5;
		break;
	}
}

const char *GoalPause::c_goalName = "pause";

GoalPause::GoalPause() : Goal(20070, c_goalName, true, 'DEF ')
{
	m_16 = false;
}

GoalPause::GoalPause(const GoalPause &other) : Goal(other)
{
}

int GoalPause::Filter(CharacterSprite &, GoalSearchContext, EventName, int &, XTSmartPtr<AlpoSprite *> &,
	XTSmartPtr<AlpoSprite *> &, int &, int &, int &)
{
	return 0;
}

void GoalPause::Execute(CharacterSprite &sprite, GoalToken &token)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	token.m_139 = true;
	switch (token.m_34) {
	case 0:
		token.m_138 = true;
		pet.ResetStack((ResetType)1, 5);
		token.m_plan.m_index = 0x36;
		if (pet.GetOverallEmotionValue(6) > 50 || pet.GetOverallEmotionValue(2) > 50 || pet.GetOverallEmotionValue(10) > 50)
			token.m_plan.m_28 = 0x1ea;
		else if (pet.GetOverallEmotionValue(4) > 50 || pet.GetOverallEmotionValue(8) > 50)
			token.m_plan.m_28 = 0x1eb;
		else
			token.m_plan.m_28 = 0x1e9;
		token.m_plan.m_2c = 1;
		token.m_plan.m_30 = 0;
		break;
	case 3:
		if (token.m_28 && token.m_134 < token.m_28) {
			token.m_34 = 0;
			token.m_134++;
			pet.m_goalManager->UpdateGoals();
		} else
			token.m_34 = 5;
		break;
	case 4:
		token.m_34 = 5;
		break;
	}
}

const char *GoalPlayFetch::c_goalName = "playFetch";

GoalPlayFetch::GoalPlayFetch() : Goal(20071, c_goalName, true, 'DEF ')
{
	m_14 = true;
}

GoalPlayFetch::GoalPlayFetch(const GoalPlayFetch &other) : Goal(other)
{
}

int GoalPlayFetch::Filter(CharacterSprite &sprite, GoalSearchContext context, EventName event, int &a,
	XTSmartPtr<AlpoSprite *> &first, XTSmartPtr<AlpoSprite *> &second, int &b, int &c, int &d)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	int mood = 0, count = 0, attitude = 0, liking = 0, other = 0, otherCount = 0, bonus = 0;
	double factor = 1.0;
	int score = 0;
	if (!pet.IsAgeRight(m_19, m_forNewborn, m_forInfant))
		return 0;
	if ((context != 0 && context != 3) || !pet.AmIOKToDoStuff())
		return 0;
	if (first != 0 && (first->GetAdjValue((EAdj)0) == 4 || first->GetAdjValue((EAdj)0) == 5))
		return 0;
	if (pet.GetTraitValue2(&pet, (BehaviorTrait)0x10) < 50)
		return 0;
	if (first && first != g_EmptySprite) {
		if (pet.IsSpriteInStrongContainer1(first) || first == g_CursorSprite || first->GetAdjValue((EAdj)8) == 100 || pet.IsThisAPet(first))
			return 0;
	} else {
		first = pet.FindFetchToy();
		if (first == 0)
			return 0;
	}
	if (!pet.IFeelOKAbout(first) || pet.IFeelFinickyAbout(first))
		return 0;
	attitude = first == XTSmartPtr<AlpoSprite *>(g_EmptySprite) ? 0
		: pet.GetPersonality()->MatchAttitude(DataValue(100, 100), XTSmartPtr<AlpoSprite *>(first));
	if (!(second && second != g_EmptySprite)) {
		second = pet.FindFetchPartner();
		if (second == 0)
			return 0;
	}
	if (!pet.IFeelOKAbout(second) || pet.IFeelFinickyAbout(second))
		return 0;
	liking = second == XTSmartPtr<AlpoSprite *>(g_EmptySprite) ? 0
		: pet.GetPersonality()->MatchAttitude(DataValue(100, 100), XTSmartPtr<AlpoSprite *>(second));
	if (pet.GetTraitValue2(&pet, (BehaviorTrait)0x10) > 75)
		factor = factor * (event == 5 ? 3.0 : 1.5);
	a = context == 0 && event != 20 && event != 5 && event != 6 && event != 21 && event != 4 ? 25 : second == g_CursorSprite ? 98 : 75;
	mood += pet.GetPersonality()->MatchAttitude(DataValue(100, 75), 1);
	count++;
	mood += pet.GetPersonality()->MatchAttitude(DataValue(100, 75), 0);
	count++;
	other += pet.GetPersonality()->MatchAttitude(DataValue(0, 50), 2);
	otherCount++;
	score = (count == 0 ? 0 : mood / count) + attitude / 3 + liking / 3 + (otherCount == 0 ? 0 : other / (otherCount * 3));
	score += bonus;
	return (int)(score * factor);
}

void GoalPlayFetch::Execute(CharacterSprite &sprite, GoalToken &token)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	token.m_139 = true;
	switch (token.m_34) {
	case 0:
		if (pet.IsSpriteInStrongContainer1(token.m_first)) {
			token.m_34 = 5;
			break;
		}
		if (pet.IsSpriteInContainer1(token.m_first))
			token.m_3c = 0;
		else
			token.m_3c = 1;
		switch (token.m_3c) {
		case 0:
			token.m_plan.m_index = 0x61;
			break;
		case 1:
			token.m_plan.m_index = 0x42;
			break;
		}
		break;
	case 3:
		if (token.m_3c < 1) {
			pet.m_goalManager->GetActiveGoalToken()->m_34 = 0;
			pet.m_goalManager->UpdateGoals();
		} else
			token.m_34 = 5;
		break;
	case 4:
		token.m_34 = 5;
		break;
	}
}

const char *GoalPlayWithSprite::c_goalName = "playWithSprite";

GoalPlayWithSprite::GoalPlayWithSprite() : Goal(20072, c_goalName, true, 'DEF ')
{
	m_forInfant = true;
}

GoalPlayWithSprite::GoalPlayWithSprite(const GoalPlayWithSprite &other) : Goal(other)
{
}

int GoalPlayWithSprite::Filter(CharacterSprite &sprite, GoalSearchContext context, EventName event, int &a,
	XTSmartPtr<AlpoSprite *> &first, XTSmartPtr<AlpoSprite *> &second, int &b, int &c, int &d)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	int mood = 0, count = 0, attitude = 0, liking = 0, other = 0, otherCount = 0, bonus = 0;
	double factor = 1.0;
	int score = 0;
	if (!pet.IsAgeRight(m_19, m_forNewborn, m_forInfant))
		return 0;
	if (context != 0 && context != 3)
		return 0;
	if (!pet.AmIOKToDoStuff())
		return 0;
	if (first != 0) {
		if (first->GetAdjValue((EAdj)0) == 4 || first->GetAdjValue((EAdj)0) == 5)
			return 0;
	}
	if (first != 0 && first->GetAdjValue((EAdj)2) == 11) {
		XTSmartPtr<AlpoSprite *> pompom(((Sprite_Danc *)(AlpoSprite *)first)->GetPPom());
		if (pompom != 0)
			first = pompom;
	}
	if (first && first != g_EmptySprite) {
		if (pet.IsSpriteInStrongContainer1(first))
			return 0;
		if (first->GetAdjValue((EAdj)27) >= 50) {
			factor *= pet.AmICatlike() ? 2.5 : 1.5;
		} else if (first->GetAdjValue((EAdj)36) > 50)
			factor = 10.0;
		else if (first->GetAdjValue((EAdj)11) > 40 && first->GetAdjValue((EAdj)12) < 100)
			factor = 1.5;
	} else {
		first = pet.FindPlayToy();
		if (!first)
			return 0;
	}
	if (!pet.IFeelOKAbout(first) || pet.IFeelFinickyAbout(first))
		return 0;
	attitude = first == XTSmartPtr<AlpoSprite *>(g_EmptySprite) ? 0 : pet.GetPersonality()->MatchAttitude(DataValue(100, 100), XTSmartPtr<AlpoSprite *>(first));
	if (second == 0 || second == g_EmptySprite)
		second = XTSmartPtr<AlpoSprite *>(g_EmptySprite);
	else if (second == g_CursorSprite) {
		second = XTSmartPtr<AlpoSprite *>(g_EmptySprite);
		factor *= 0.5;
	} else
		return 0;
	if (first->GetAdjValue((EAdj)36) > 50 && !IsSaverOn())
		a = 99;
	else
		a = context == 0 && event != 20 && event != 5 && event != 6 && event != 21 && event != 4 ? 25 : second == g_CursorSprite ? 98 : 75;
	mood += pet.GetPersonality()->MatchAttitude(DataValue(100, 75), 1);
	count++;
	mood += pet.GetPersonality()->MatchAttitude(DataValue(100, 75), 0);
	count++;
	other += pet.GetPersonality()->MatchAttitude(DataValue(0, 50), 2);
	otherCount++;
	score = (count == 0 ? 0 : mood / count) + attitude / 3 + liking / 3 + (otherCount == 0 ? 0 : other / (otherCount * 3));
	score += bonus;
	return (int)(score * factor);
}

void GoalPlayWithSprite::Execute(CharacterSprite &sprite, GoalToken &token)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	token.m_139 = true;
	switch (token.m_34) {
	case 0:
		if (pet.IsSpriteInStrongContainer1(token.m_first) && !token.m_first->GetRooted()) {
			token.m_34 = 5;
			break;
		}
		if (pet.IsSpriteInContainer1(token.m_first) || token.m_first->GetRooted())
			token.m_3c = 0;
		else if (pet.m_3300 != token.m_first)
			token.m_3c = 1;
		else
			token.m_3c = PercentChance(50) ? 2 : 3;
		switch (token.m_3c) {
		case 0:
			token.m_plan.m_index = 0x61;
			break;
		case 1: {
			bool heavy = token.m_first->GetAdjValue((EAdj)8) == 100;
			bool pompom = token.m_first->GetAdjValue((EAdj)2) == 12;
			bool onLedge = token.m_first->m_otherLedge != 0;
			if (heavy || !g_ShlGlobals->m_30 || (pompom && PercentChance(90)))
				token.m_plan.m_index = 0x61;
			else if (pet.CanISnagHang() && pet.IsSpriteBeingHeldByCursor1(token.m_first)) {
				token.m_plan.m_index = pet.GetAdjValue((EAdj)1) == 0 ? PercentChance(75) ? 0x61 : 0x54 : 0x54;
			} else if (pet.GetAdjValue((EAdj)1) == 0)
				token.m_plan.m_index = PercentChance(75) ? 0x61 : 0x5d;
			else
				token.m_plan.m_index = (!PercentChance(25) && pet.CanIPounce()) || onLedge ? 9 : 0x61;
			break;
		}
		case 2:
			token.m_plan.m_index = 0x43;
			if (pet.GetAdjValue((EAdj)1) == 0) {
				if (!pet.IsThisAMouse(token.m_plan.m_first) && token.m_plan.m_first->GetAdjValue((EAdj)36) < 50)
					token.m_plan.m_28 = PickFrom4(0x9a, 0x9c, 0x9d, 0x9e);
				else
					token.m_plan.m_28 = PercentChance(75) ? 0x99 : 0x9e;
			} else if (pet.GetAdjValue((EAdj)1) == 1)
				token.m_plan.m_28 = PercentChance(50) ? 0x9a : 0x9b;
			else
				token.m_plan.m_28 = PercentChance(20) ? 0x9a : 0x9f;
			break;
		case 3:
			token.m_plan.m_index = 6;
			token.m_second = token.m_plan.m_second = g_CursorSprite;
			break;
		}
		break;
	case 3:
		if (token.m_3c == 0 || token.m_plan.m_index == 0x61 || token.m_3c < 2 || (token.m_3c == 1 && PercentChance(25))) {
			pet.m_goalManager->GetActiveGoalToken()->m_34 = 0;
			pet.m_goalManager->UpdateGoals();
		} else {
			pet.DetachSprites(10, 0x29a);
			token.m_34 = 5;
		}
		break;
	case 4:
		if (!pet.IsSpriteInContainer1(token.m_first) && !pet.IsSpriteAboveHorizon1(token.m_first) && ++token.m_134 <= 3) {
			pet.m_goalManager->GetActiveGoalToken()->m_34 = 0;
			pet.m_goalManager->UpdateGoals();
		} else
			token.m_34 = 5;
		break;
	}
}

const char *GoalPostMating::c_goalName = "postMating";

GoalPostMating::GoalPostMating() : Goal(20073, c_goalName, true, 'DEF ')
{
	m_14 = true;
	m_15 = true;
	m_17 = true;
}

GoalPostMating::GoalPostMating(const GoalPostMating &other) : Goal(other)
{
}

int GoalPostMating::Filter(CharacterSprite &, GoalSearchContext, EventName, int &, XTSmartPtr<AlpoSprite *> &,
	XTSmartPtr<AlpoSprite *> &, int &, int &, int &)
{
	return 0;
}

void GoalPostMating::Execute(CharacterSprite &, GoalToken &)
{
}

const char *GoalPropUsed::c_goalName = "propUsed";

GoalPropUsed::GoalPropUsed() : Goal(20074, c_goalName, true, 'DEF ')
{
	m_19 = true;
}

GoalPropUsed::GoalPropUsed(const GoalPropUsed &other) : Goal(other)
{
}

int GoalPropUsed::Filter(CharacterSprite &sprite, GoalSearchContext context, EventName event, int &a,
	XTSmartPtr<AlpoSprite *> &first, XTSmartPtr<AlpoSprite *> &second, int &b, int &c, int &d)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	int mood = 0, count = 0, attitude = 0, liking = 0, other = 0, otherCount = 0, bonus = 0;
	double factor = 1.0;
	int score = 0;
	if ((pet.m_internals.m_dependentID != -1 && !m_19) || (pet.GetIsNewborn() && !m_forNewborn)
		|| (pet.GetIsInfant() && !m_forInfant) || context != 0 || IsSaverOn()
		|| !g_ShlGlobals->m_30 || !pet.AmIOKToDoStuff() || (event != 0x11 && event != 0x12))
		return 0;
	if (first == 0)
		return 0;
	if (first == g_EmptySprite)
		return 0;
	if (!pet.IFeelOKAbout(first))
		return 0;
	if (pet.IFeelFinickyAbout(first))
		return 0;
	attitude = first == XTSmartPtr<AlpoSprite *>(g_EmptySprite) ? 0 : pet.GetPersonality()->MatchAttitude(DataValue(100, 100), XTSmartPtr<AlpoSprite *>(first));
	if (second == 0)
		second = XTSmartPtr<AlpoSprite *>(g_EmptySprite);
	a = PercentChance(60) ? 98 : 99;
	mood += pet.GetPersonality()->MatchAttitude(DataValue(100, 75), 10);
	count++;
	other += pet.GetPersonality()->MatchAttitude(DataValue(0, 100), 2);
	otherCount++;
	score = (count == 0 ? 0 : mood / count) + attitude / 3 + liking / 3 + (otherCount == 0 ? 0 : other / (otherCount * 3));
	score += bonus;
	return (int)(score * factor);
}

void GoalPropUsed::Execute(CharacterSprite &sprite, GoalToken &token)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	token.m_139 = true;
	switch (token.m_34) {
	case 0:
		token.m_plan.m_index = 0x23;
		token.m_plan.m_first = token.m_first;
		token.m_plan.m_second = token.m_second;
		token.m_plan.m_28 = 1;
		token.m_plan.m_2c = pet.m_internals.m_0000 / 2;
		break;
	case 3:
	case 4:
		pet.m_goalManager->GetActiveGoalToken()->m_34 = 5;
		break;
	}
}

const char *GoalPushWithNose::c_goalName = "pushWithNose";

GoalPushWithNose::GoalPushWithNose() : Goal(20075, c_goalName, true, 'DEF ')
{
	m_forInfant = true;
}

GoalPushWithNose::GoalPushWithNose(const GoalPushWithNose &other) : Goal(other)
{
}

int GoalPushWithNose::Filter(CharacterSprite &sprite, GoalSearchContext context, EventName event, int &a,
	XTSmartPtr<AlpoSprite *> &first, XTSmartPtr<AlpoSprite *> &second, int &b, int &c, int &d)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	int mood = 0, count = 0, attitude = 0, liking = 0, other = 0, otherCount = 0, bonus = 0;
	double factor = 1.0;
	int score = 0;
	if (!pet.IsAgeRight(m_19, m_forNewborn, m_forInfant) || (context != 3 && context != 2) || IsSaverOn()
		|| !g_ShlGlobals->m_30 || !pet.AmIOKToDoStuff()
		|| (first != 0 && (first->GetAdjValue((EAdj)0) == 4 || first->GetAdjValue((EAdj)0) == 5)) || pet.GetIsAdult())
		return 0;
	if (first && first != g_EmptySprite) {
		if (pet.IsSpriteInContainer1(first) || first->GetAdjValue((EAdj)8) > 80 || first == g_CursorSprite)
			return 0;
	} else {
		first = pet.FindSmallDesktopToy();
		if (!first)
			return 0;
	}
	if (!pet.IFeelOKAbout(first) || pet.IFeelFinickyAbout(first))
		return 0;
	attitude = first == XTSmartPtr<AlpoSprite *>(g_EmptySprite) ? 0 : pet.GetPersonality()->MatchAttitude(DataValue(100, 100), XTSmartPtr<AlpoSprite *>(first));
	if (second && second != g_EmptySprite)
		return 0;
	second = XTSmartPtr<AlpoSprite *>(g_EmptySprite);
	a = 98;
	if (!pet.GetIsInfant()) {
		bonus = 25;
		other += pet.GetPersonality()->MatchAttitude(DataValue(0, 50), 10);
	} else
		other += pet.GetPersonality()->MatchAttitude(DataValue(100, 50), 10);
	otherCount++;
	mood += pet.GetPersonality()->MatchAttitude(DataValue(100, 75), 1);
	count++;
	score = (count == 0 ? 0 : mood / count) + attitude / 3 + liking / 3 + (otherCount == 0 ? 0 : other / (otherCount * 3));
	score += bonus;
	return (int)(score * factor);
}

void GoalPushWithNose::Execute(CharacterSprite &sprite, GoalToken &token)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	token.m_139 = true;
	switch (token.m_34) {
	case 0:
		if (pet.IsSpriteInStrongContainer1(token.m_first)) {
			token.m_34 = 5;
			break;
		}
		token.m_plan.m_index = 0x46;
		if (token.m_second && token.m_second != XTSmartPtr<AlpoSprite *>(g_EmptySprite))
			token.m_plan.m_first = token.m_second;
		else
			token.m_plan.m_first = token.m_first;
		token.m_plan.m_second = token.m_second;
		token.m_plan.m_vars.m_tries = 0;
		break;
	case 3:
		pet.EyesNormal();
		token.m_34 = 5;
		break;
	case 4:
		token.m_34 = 5;
		break;
	}
}

const char *GoalPutToBed::c_goalName = "putToBed";

GoalPutToBed::GoalPutToBed() : Goal(20076, c_goalName, true, 'DEF ')
{
	m_14 = true;
	m_19 = true;
}

GoalPutToBed::GoalPutToBed(const GoalPutToBed &other) : Goal(other)
{
}

int GoalPutToBed::Filter(CharacterSprite &sprite, GoalSearchContext context, EventName event, int &a,
	XTSmartPtr<AlpoSprite *> &first, XTSmartPtr<AlpoSprite *> &second, int &b, int &c, int &d)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	int mood = 0, count = 0, attitude = 0, liking = 0, other = 0, otherCount = 0, bonus = 0;
	double factor = 1.0;
	int score = 0;
	if (!pet.IsAgeRight(m_19, m_forNewborn, m_forInfant) || context != 3 || !g_ShlGlobals->m_30 || pet.m_internals.m_dependentID == -1
		|| (first != 0 && (first->GetAdjValue((EAdj)0) == 4 || first->GetAdjValue((EAdj)0) == 5)))
		return 0;
	if (first && first != g_EmptySprite) {
		if (first->GetAdjValue((EAdj)8) < 75 || first->GetAdjValue((EAdj)23) < 75)
			return 0;
	} else {
		AdjMatch match(eMatchAll);
		pfvector<AlpoSprite *, const char *> toys;
		match.Append((EAdj)0, eTestEqual, 6);
		match.Append((EAdj)23, eTestAtLeast, 75);
		match.Append((EAdj)8, eTestAtLeast, 75);
		// as in GoalNesting: the list is empty
		first = XTSmartPtr<AlpoSprite *>(pet.FindSleepToy(toys));
		if (first == 0)
			return 0;
	}
	XTSmartPtr<AlpoSprite *> infant(g_Oberon.FindPet(pet.GetDependentID()));
	if (!((PetSprite *)(AlpoSprite *)infant)->GetIsNewborn())
		return 0;
	if (second == 0 || second == g_EmptySprite)
		second = infant;
	else if (second != infant)
		return 0;
	a = 98;
	bonus = 100;
	score = (count == 0 ? 0 : mood / count) + attitude / 3 + liking / 3 + (otherCount == 0 ? 0 : other / (otherCount * 3));
	score += bonus;
	return (int)(score * factor);
}

void GoalPutToBed::Execute(CharacterSprite &sprite, GoalToken &token)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	token.m_139 = true;
	switch (token.m_34) {
	case 0:
		token.m_138 = true;
		if (pet.IsSpriteInStrongContainer1(token.m_first)) {
			token.m_34 = 5;
			break;
		}
		if (token.m_28 == 0)
			token.m_3c = 2;
		else if (pet.IsSpriteInContainer1(token.m_first))
			token.m_3c = 0;
		else if (pet.GetPetIAmCarrying() == token.m_second)
			token.m_3c = 2;
		else
			token.m_3c = 1;
		switch (token.m_3c) {
		case 0:
			pet.DetachSprites(-1, 0x29a);
			token.m_plan.m_index = 0x61;
			token.m_plan.m_first = token.m_first;
			break;
		case 1:
			pet.DetachSprites(-1, 0x29a);
			token.m_plan.m_index = 10;
			token.m_plan.m_second = token.m_second;
			token.m_plan.m_28 = 0;
			token.m_plan.m_2c = 1;
			token.m_plan.m_30 = 0;
			break;
		case 2:
			token.m_plan.m_index = 0x47;
			token.m_plan.m_second = token.m_second;
			token.m_plan.m_first = token.m_first;
			token.m_plan.m_28 = token.m_28;
			token.m_plan.m_2c = token.m_2c;
			token.m_plan.m_30 = token.m_30;
			break;
		}
		break;
	case 3:
		if (token.m_3c < 2) {
			pet.m_goalManager->GetActiveGoalToken()->m_34 = 0;
			pet.m_goalManager->UpdateGoals();
		} else {
			pet.EyesNormal();
			token.m_34 = 5;
		}
		break;
	case 4:
		pet.DetachSprites(-1, 0x29a);
		pet.EyesNormal();
		token.m_34 = 5;
		break;
	}
}

const char *GoalReactToSound::c_goalName = "reactToSound";

GoalReactToSound::GoalReactToSound() : Goal(20077, c_goalName, true, 'DEF ')
{
}

GoalReactToSound::GoalReactToSound(const GoalReactToSound &other) : Goal(other)
{
}

int GoalReactToSound::Filter(CharacterSprite &, GoalSearchContext, EventName, int &, XTSmartPtr<AlpoSprite *> &,
	XTSmartPtr<AlpoSprite *> &, int &, int &, int &)
{
	return 0;
}

void GoalReactToSound::Execute(CharacterSprite &sprite, GoalToken &token)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	token.m_139 = false;
	switch (token.m_34) {
	case 0:
		if (token.m_3c == 0) {
			pet.DetachSprites(rand2(5, 10), 0x29a);
			if (PercentChance(pet.MapTraitToRange((BehaviorTrait)10, 10, 50)) && token.m_first != g_EmptySprite)
				token.m_3c++;
		}
		switch (token.m_3c) {
		case 0:
			pet.DetachSprites(rand2(5, 10), 0x29a);
			token.m_plan.m_index = 0x48;
			token.m_plan.m_28 = token.m_2c ? 0x191 : token.m_28;
			return;
		case 1:
			pet.LookAtSprite1(token.m_first);
			token.m_plan.m_index = token.m_28;
			token.m_plan.m_28 = token.m_2c;
			token.m_plan.m_2c = token.m_30;
			return;
		}
	case 3:
		if (token.m_2c && token.m_3c < 1 && token.m_first != g_EmptySprite) {
			token.m_3c++;
			pet.m_goalManager->GetActiveGoalToken()->m_34 = 0;
			pet.m_goalManager->UpdateGoals();
		} else
			token.m_34 = 5;
		break;
	case 4:
		pet.m_goalManager->GetActiveGoalToken()->m_34 = 5;
		break;
	}
}

const char *GoalReactToYesNo::c_goalName = "reactToYesNo";

GoalReactToYesNo::GoalReactToYesNo() : Goal(20078, c_goalName, true, 'DEF ')
{
}

GoalReactToYesNo::GoalReactToYesNo(const GoalReactToYesNo &other) : Goal(other)
{
}

int GoalReactToYesNo::Filter(CharacterSprite &, GoalSearchContext, EventName, int &, XTSmartPtr<AlpoSprite *> &,
	XTSmartPtr<AlpoSprite *> &, int &, int &, int &)
{
	return 0;
}

void GoalReactToYesNo::Execute(CharacterSprite &sprite, GoalToken &token)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	token.m_139 = false;
	switch (token.m_34) {
	case 0:
		switch (token.m_3c) {
		case 0:
			if (token.m_28) {
				token.m_plan.m_index = 0x36;
				token.m_plan.m_28 = 0x193;
			} else {
				pet.DetachSprites(rand2(10, 20), 0x29a);
				token.m_plan.m_index = 0x59;
				token.m_plan.m_28 = 0x1fe;
				token.m_plan.m_2c = 0;
			}
			return;
		case 1:
			token.m_plan.m_index = 0x1a;
			token.m_plan.m_28 = 1;
			token.m_plan.m_2c = 0;
			return;
		}
	case 3:
		if (token.m_28 && token.m_3c == 0) {
			token.m_3c = 1;
			pet.m_goalManager->GetActiveGoalToken()->m_34 = 0;
			pet.m_goalManager->UpdateGoals();
		} else
			token.m_34 = 5;
		break;
	case 4:
		pet.m_goalManager->GetActiveGoalToken()->m_34 = 5;
		break;
	}
}

const char *GoalRideOnSprite::c_goalName = "rideOnSprite";

GoalRideOnSprite::GoalRideOnSprite() : Goal(20080, c_goalName, true, 'DEF ')
{
}

GoalRideOnSprite::GoalRideOnSprite(const GoalRideOnSprite &other) : Goal(other)
{
}

int GoalRideOnSprite::Filter(CharacterSprite &sprite, GoalSearchContext context, EventName event, int &a,
	XTSmartPtr<AlpoSprite *> &first, XTSmartPtr<AlpoSprite *> &second, int &b, int &c, int &d)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	int mood = 0, count = 0, attitude = 0, liking = 0, other = 0, otherCount = 0, bonus = 0;
	double factor = 1.0;
	int score = 0;
	if (!pet.IsAgeRight(m_19, m_forNewborn, m_forInfant) || context != 0 || !g_ShlGlobals->m_30 || !pet.AmIOKToDoStuff()
		|| (first != 0 && (first->GetAdjValue((EAdj)0) == 4 || first->GetAdjValue((EAdj)0) == 5)))
		return 0;
	if (first && first != g_EmptySprite) {
		if (pet.IsSpriteInStrongContainer1(first) || first->GetAdjValue((EAdj)8) == 100 || first == g_CursorSprite
			|| first->GetAdjValue((EAdj)35) != 100)
			return 0;
		if (pet.GetSpriteSpeed1(first) > 0)
			factor = 2.0;
	} else {
		first = pet.FindRideableToy();
		if (!first || pet.IsSpriteInContainer1(first))
			return 0;
	}
	if (first->GetAdjValue((EAdj)35) == 100)
		factor *= 2.0;
	if (!pet.IFeelOKAbout(first) || pet.IFeelFinickyAbout(first))
		return 0;
	attitude = first == XTSmartPtr<AlpoSprite *>(g_EmptySprite) ? 0 : pet.GetPersonality()->MatchAttitude(DataValue(100, 100), XTSmartPtr<AlpoSprite *>(first));
	if (second == 0 || second == g_EmptySprite)
		second = XTSmartPtr<AlpoSprite *>(g_EmptySprite);
	else if (second == g_CursorSprite) {
		second = XTSmartPtr<AlpoSprite *>(g_EmptySprite);
		factor *= 0.5;
	} else
		return 0;
	a = event != 20 && event != 5 && event != 6 && event != 21 && event != 4 ? 25 : second == g_CursorSprite ? 98 : 75;
	mood += pet.GetPersonality()->MatchAttitude(DataValue(100, 100), 5);
	count++;
	mood += pet.GetPersonality()->MatchAttitude(DataValue(100, 100), 0);
	count++;
	score = (count == 0 ? 0 : mood / count) + attitude / 3 + liking / 3 + (otherCount == 0 ? 0 : other / (otherCount * 3));
	score += bonus;
	return (int)(score * factor);
}

void GoalRideOnSprite::Execute(CharacterSprite &sprite, GoalToken &token)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	token.m_139 = false;
	switch (token.m_34) {
	case 0:
		token.m_plan.m_index = token.m_134 ? 0x61 : 0x49;
		break;
	case 3:
		token.m_34 = 5;
		break;
	case 4:
		if (token.m_134 == 0 && pet.GetSpriteHoldingSprite1(token.m_first) == 0) {
			if (PercentChance(50))
				token.m_134 = 1;
			pet.m_goalManager->GetActiveGoalToken()->m_34 = 0;
			pet.m_goalManager->UpdateGoals();
		} else
			token.m_34 = 5;
		break;
	}
}

const char *GoalRollOnGround::c_goalName = "rollOnGround";

GoalRollOnGround::GoalRollOnGround() : Goal(20081, c_goalName, true, 'DEF ')
{
}

GoalRollOnGround::GoalRollOnGround(const GoalRollOnGround &other) : Goal(other)
{
}

int GoalRollOnGround::Filter(CharacterSprite &sprite, GoalSearchContext context, EventName event, int &a,
	XTSmartPtr<AlpoSprite *> &first, XTSmartPtr<AlpoSprite *> &second, int &b, int &c, int &d)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	int mood = 0, count = 0, attitude = 0, liking = 0, other = 0, otherCount = 0, bonus = 0;
	double factor = 1.0;
	int score = 0;
	if (!pet.IsAgeRight(m_19, m_forNewborn, m_forInfant) || (context != 0 && context != 3 && context != 2))
		return 0;
	if (!pet.AmIOKToDoStuff())
		return 0;
	if (first != 0 && (first->GetAdjValue((EAdj)0) == 4 || first->GetAdjValue((EAdj)0) == 5))
		return 0;
	if (context == 0 && event != 0x3d)
		return 0;
	if (first && first != g_EmptySprite)
		return 0;
	if (g_Oberon.m_0004->GetAdjRegion((EAreaAdj)8).GetN() == 0)
		return 0;
	first = XTSmartPtr<AlpoSprite *>(g_EmptySprite);
	if (second == 0 || second == g_EmptySprite)
		second = XTSmartPtr<AlpoSprite *>(g_EmptySprite);
	else if (event != 0x3d)
		return 0;
	if (context == 0 && event == 0x3d) {
		bonus = 3000;
		a = 99;
	} else
		a = 75;
	mood += pet.GetPersonality()->MatchAttitude(DataValue(100, 100), 0);
	count++;
	if (context == 3)
		factor = 2.0;
	score = (count == 0 ? 0 : mood / count) + attitude / 3 + liking / 3 + (otherCount == 0 ? 0 : other / (otherCount * 3));
	score += bonus;
	return (int)(score * factor);
}

void GoalRollOnGround::Execute(CharacterSprite &, GoalToken &token)
{
	token.m_139 = true;
	switch (token.m_34) {
	case 0:
		token.m_138 = true;
		token.m_plan.m_index = 0x4a;
		break;
	case 3:
	case 4:
		token.m_34 = 5;
		break;
	}
}

const char *GoalRunAround::c_goalName = "runAround";

GoalRunAround::GoalRunAround() : Goal(20082, c_goalName, true, 'DEF ')
{
}

GoalRunAround::GoalRunAround(const GoalRunAround &other) : Goal(other)
{
}

int GoalRunAround::Filter(CharacterSprite &sprite, GoalSearchContext context, EventName event, int &a,
	XTSmartPtr<AlpoSprite *> &first, XTSmartPtr<AlpoSprite *> &second, int &b, int &c, int &d)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	int mood = 0, count = 0, attitude = 0, liking = 0, other = 0, otherCount = 0, bonus = 0;
	double factor = 1.0;
	int score = 0;
	if (!pet.IsAgeRight(m_19, m_forNewborn, m_forInfant))
		return 0;
	bool vacuum = first != 0 && first->GetAdjValue((EAdj)2) == 36;
	if ((context != 3 && context != 2 && (context != 0 || !vacuum)) || !pet.AmIOKToDoStuff()
		|| (first != 0 && (first->GetAdjValue((EAdj)0) == 4 || first->GetAdjValue((EAdj)0) == 5) && !vacuum))
		return 0;
	if (vacuum) {
		if (pet.GetTraitValue2(&pet, (BehaviorTrait)3) < 50)
			return 0;
		first = XTSmartPtr<AlpoSprite *>(g_EmptySprite);
		b = 0x24;
		a = 99;
		mood += pet.GetPersonality()->MatchAttitude(DataValue(100, 100), 3);
		count++;
	} else {
		if (pet.m_goalManager->DidGoalMinutes(m_registryIndex, 3) && PercentChance(95))
			return 0;
		if (first && first != g_EmptySprite)
			return 0;
		if (!g_Oberon.m_0004->GetAdjRegion((EAreaAdj)4).GetN())
			return 0;
		first = XTSmartPtr<AlpoSprite *>(g_EmptySprite);
		a = 75;
	}
	if (second && second != g_EmptySprite)
		return 0;
	second = XTSmartPtr<AlpoSprite *>(g_EmptySprite);
	mood += pet.GetPersonality()->MatchAttitude(DataValue(100, 100), 0);
	count++;
	if (context == 3)
		factor = 2.0;
	score = (count == 0 ? 0 : mood / count) + attitude / 3 + liking / 3 + (otherCount == 0 ? 0 : other / (otherCount * 3));
	score += bonus;
	return (int)(score * factor);
}

void GoalRunAround::Execute(CharacterSprite &, GoalToken &token)
{
	token.m_139 = true;
	switch (token.m_34) {
	case 0:
		token.m_138 = true;
		token.m_plan.m_index = 0x4b;
		break;
	case 3:
	case 4:
		token.m_34 = 5;
		break;
	}
}

const char *GoalRunAwayFlirt::c_goalName = "runawayFlirt";

GoalRunAwayFlirt::GoalRunAwayFlirt() : Goal(20083, c_goalName, true, 'DEF ')
{
	m_14 = true;
	m_08 = 0;
}

GoalRunAwayFlirt::GoalRunAwayFlirt(const GoalRunAwayFlirt &other) : Goal(other)
{
}

int GoalRunAwayFlirt::Filter(CharacterSprite &sprite, GoalSearchContext context, EventName event, int &a,
	XTSmartPtr<AlpoSprite *> &first, XTSmartPtr<AlpoSprite *> &second, int &b, int &c, int &d)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	if (!pet.IsAgeRight(m_19, m_forNewborn, m_forInfant))
		return 0;
	return pet.FilterByRelationship(m_registryIndex, sprite, context, event, a, first, second, b, c, d, RelationshipRange(2, 1, 2, 0), (EventName)-1);
}

void GoalRunAwayFlirt::Execute(CharacterSprite &sprite, GoalToken &token)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	token.m_139 = true;
	switch (token.m_34) {
	case 0: {
		token.m_138 = true;
		token.m_plan.m_index = 0x4c;
		GoalToken *active = ((PetSprite *)(AlpoSprite *)token.m_second)->m_goalManager->GetActiveGoalToken();
		if (active->m_index == 0x51 && active->m_28 == token.m_28)
			token.m_28 = active->m_28 == 0 ? true : false;
		token.m_plan.m_28 = token.m_28;
		break;
	}
	case 3:
		token.m_34 = 5;
		break;
	case 4:
		token.m_34 = 5;
		break;
	}
}

const char *GoalRunAwayFromSprite::c_goalName = "runawayFromSprite";

GoalRunAwayFromSprite::GoalRunAwayFromSprite() : Goal(20084, c_goalName, true, 'DEF ')
{
}

GoalRunAwayFromSprite::GoalRunAwayFromSprite(const GoalRunAwayFromSprite &other) : Goal(other)
{
}

int GoalRunAwayFromSprite::Filter(CharacterSprite &sprite, GoalSearchContext context, EventName event, int &a,
	XTSmartPtr<AlpoSprite *> &first, XTSmartPtr<AlpoSprite *> &second, int &b, int &c, int &d)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	int mood = 0, count = 0, attitude = 0, liking = 0, other = 0, otherCount = 0, bonus = 0;
	double factor = 1.0;
	int score = 0;
	if (!pet.IsAgeRight(m_19, m_forNewborn, m_forInfant))
		return 0;
	bool attacked = event == 0x22;
	bool vacuum = first != 0 && first->GetAdjValue((EAdj)2) == 36;
	if (context != 0 || (!attacked && !vacuum))
		return 0;
	if (first != 0 && (first->GetAdjValue((EAdj)0) == 4 || first->GetAdjValue((EAdj)0) == 5) && !vacuum)
		return 0;
	bool big = first != 0 && first->GetAdjValue((EAdj)36) > 50;
	bool timid = pet.GetTraitValue2(&pet, (BehaviorTrait)3) < 25;
	if (vacuum)
		timid = timid || pet.AmICatlike()
			|| (pet.GetTraitValue2(&pet, (BehaviorTrait)3) < 50 && PercentChance(pet.MapTraitToRange((BehaviorTrait)3, 50, 0)));
	if (first == 0 || first == g_EmptySprite) {
		if (second == 0 || second == g_EmptySprite)
			return 0;
		first = second;
	}
	if (!vacuum) {
		if (pet.IFeelOKAbout(first) && !big && !timid && !attacked)
			return 0;
		attitude = first == XTSmartPtr<AlpoSprite *>(g_EmptySprite) ? 0 : pet.GetPersonality()->MatchAttitude(DataValue(0, 100), XTSmartPtr<AlpoSprite *>(first));
		if (!pet.IFeelOKAbout(first))
			factor = 2.0;
		a = event == 20 || event == 5 || event == 6 || event == 21 || event == 4 ? 99 : 98;
		mood += pet.GetPersonality()->MatchAttitude(DataValue(0, 50), 3);
		count++;
	} else {
		XTRect<int, long> &screen = g_ShlGlobals->m_screen;
		int height = pet.GetDrawRect().bottom - screen.top;
		bool look = (height > 300 || PercentChance(30)) && pet.m_internals.m_009c;
		pet.m_4ae4->SetDrawPoint(first->GetDrawPoint());
		first = pet.m_4ae4;
		if (!timid) {
			if (look)
				pet.LookAtSprite1(first);
			return 0;
		}
		a = 99;
		b = 1;
		if (event == 14) {
			bonus = 10000;
			if (pet.AmICatlike())
				pet.PushCatLayeredAction(PickFrom2(0x5b1, 0x412), 1, 0);
			else
				pet.MapAndPlayPetSound((PetSoundType)0x18);
		} else if (event == 13) {
			if (height < 450) {
				if (look)
					pet.LookAtSprite1(first);
				return 0;
			}
			if (pet.AmICatlike()) {
				bonus = 10000;
				if (PercentChance(50)) {
					if (pet.AmICatlike())
						pet.PushCatLayeredAction(PickFrom2(0x5b1, 0x412), 1, 0);
					else
						pet.MapAndPlayPetSound((PetSoundType)0x18);
				}
			} else {
				mood += pet.GetPersonality()->MatchAttitude(DataValue(0, 50), 3);
				count++;
			}
		} else
			return 0;
	}
	second = XTSmartPtr<AlpoSprite *>(g_EmptySprite);
	score = (count == 0 ? 0 : mood / count) + attitude / 3 + liking / 3 + (otherCount == 0 ? 0 : other / (otherCount * 3));
	score += bonus;
	return (int)(score * factor);
}

void GoalRunAwayFromSprite::Execute(CharacterSprite &sprite, GoalToken &token)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	token.m_139 = true;
	switch (token.m_34) {
	case 0: {
		if (token.m_first == &pet) {
			token.m_34 = 5;
			break;
		}
		if (token.m_second != g_EmptySprite)
			token.m_first = token.m_plan.m_first = token.m_second;
		if (pet.GetAdjValue((EAdj)1) == 0 && g_Oberon.m_0004->GetHasClimbableWalls() && pet.m_state != 50 && PercentChance(25))
			token.m_plan.m_index = 0x2d;
		else {
			token.m_plan.m_28 = token.m_28;
			if (pet.IsShelfHere0() && !pet.AmIOverlappingWithSprite1(g_Case) && PercentChance(25))
				token.m_plan.m_index = 0x27;
			else
				token.m_plan.m_index = 0x4d;
		}
		break;
	}
	case 3:
		token.m_34 = 5;
		break;
	case 4:
		if (!pet.IsSpriteInContainer1(token.m_first) && ++token.m_134 <= 3) {
			pet.m_goalManager->GetActiveGoalToken()->m_34 = 0;
			pet.m_goalManager->UpdateGoals();
		} else
			token.m_34 = 5;
		break;
	}
}

const char *GoalScarePet::c_goalName = "scarePet";

GoalScarePet::GoalScarePet() : Goal(20085, c_goalName, true, 'DEF ')
{
	m_14 = true;
}

GoalScarePet::GoalScarePet(const GoalScarePet &other) : Goal(other)
{
}

int GoalScarePet::Filter(CharacterSprite &sprite, GoalSearchContext context, EventName event, int &a,
	XTSmartPtr<AlpoSprite *> &first, XTSmartPtr<AlpoSprite *> &second, int &b, int &c, int &d)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	if (!pet.IsAgeRight(m_19, m_forNewborn, m_forInfant))
		return 0;
	return pet.FilterByRelationship(m_registryIndex, sprite, context, event, a, first, second, b, c, d, RelationshipRange(0, 0, 0, 0), (EventName)-1);
}

void GoalScarePet::Execute(CharacterSprite &, GoalToken &token)
{
	token.m_139 = true;
	switch (token.m_34) {
	case 0:
		token.m_138 = true;
		token.m_plan.m_index = 0x4e;
		token.m_plan.m_28 = token.m_28;
		break;
	case 3:
	case 4:
		token.m_34 = 5;
		break;
	}
}

const char *GoalSharpenClawsOnSprite::c_goalName = "sharpenClawsOnSprite";

GoalSharpenClawsOnSprite::GoalSharpenClawsOnSprite() : Goal(20086, c_goalName, true, 'DEF ')
{
}

GoalSharpenClawsOnSprite::GoalSharpenClawsOnSprite(const GoalSharpenClawsOnSprite &other) : Goal(other)
{
}

int GoalSharpenClawsOnSprite::Filter(CharacterSprite &sprite, GoalSearchContext context, EventName event, int &a,
	XTSmartPtr<AlpoSprite *> &first, XTSmartPtr<AlpoSprite *> &second, int &b, int &c, int &d)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	int mood = 0, count = 0, attitude = 0, liking = 0, other = 0, otherCount = 0, bonus = 0;
	double factor = 1.0;
	int score = 0;
	if (!pet.IsAgeRight(m_19, m_forNewborn, m_forInfant) || (context != 0 && context != 3) || !pet.AmICatlike()
		|| !g_ShlGlobals->m_30 || !pet.AmIOKToDoStuff()
		|| (first != 0 && (first->GetAdjValue((EAdj)0) == 4 || first->GetAdjValue((EAdj)0) == 5))
		|| (!pet.GetIsCatz() && !pet.GetIsDogz()))
		return 0;
	if (first && first != g_EmptySprite) {
		if (pet.IsSpriteInStrongContainer1(first) || first->GetAdjValue((EAdj)8) < 100)
			return 0;
	} else {
		AlpoSprite *toy = pet.FindSharpenableToy();
		const XRegion &region = g_Oberon.m_0004->GetAdjRegion((EAreaAdj)9);
		if (region.GetN() > 0 && (toy == 0 || PercentChance(40))) {
			int i = Random() % region.GetN();
			XTPoint<int> point;
			point.x = region[i].left;
			point.y = region[i].top;
			pet.m_4ae4->SetDrawPoint(point);
			first = pet.m_4ae4;
		} else {
			if (!toy)
				return 0;
			first = toy;
		}
	}
	if (first != pet.m_4ae4) {
		if (!pet.IFeelOKAbout(first) || pet.IFeelFinickyAbout(first))
			return 0;
		attitude = first == XTSmartPtr<AlpoSprite *>(g_EmptySprite) ? 0 : pet.GetPersonality()->MatchAttitude(DataValue(100, 100), XTSmartPtr<AlpoSprite *>(first));
	}
	if (second == 0 || second == g_EmptySprite)
		second = XTSmartPtr<AlpoSprite *>(g_EmptySprite);
	else if (second == g_CursorSprite) {
		second = XTSmartPtr<AlpoSprite *>(g_EmptySprite);
		factor = 0.5;
	} else
		return 0;
	a = context == 0 && event != 20 && event != 5 && event != 6 && event != 21 && event != 4 && first != pet.m_4ae4 ? 25
		: second == g_CursorSprite ? 98 : 75;
	other += pet.GetPersonality()->MatchAttitude(DataValue(100, 100), 9);
	otherCount++;
	bonus = 50;
	score = (count == 0 ? 0 : mood / count) + attitude / 3 + liking / 3 + (otherCount == 0 ? 0 : other / (otherCount * 3));
	score += bonus;
	return (int)(score * factor);
}

void GoalSharpenClawsOnSprite::Execute(CharacterSprite &, GoalToken &token)
{
	token.m_139 = true;
	switch (token.m_34) {
	case 0:
		token.m_138 = true;
		token.m_plan.m_index = 0x4f;
		break;
	case 3:
	case 4:
		token.m_34 = 5;
		break;
	}
}

const char *GoalShowOff::c_goalName = "showoff";

GoalShowOff::GoalShowOff() : Goal(20087, c_goalName, true, 'DEF ')
{
	m_14 = true;
	m_15 = true;
}

GoalShowOff::GoalShowOff(const GoalShowOff &other) : Goal(other)
{
}

int GoalShowOff::Filter(CharacterSprite &sprite, GoalSearchContext context, EventName event, int &a,
	XTSmartPtr<AlpoSprite *> &first, XTSmartPtr<AlpoSprite *> &second, int &b, int &c, int &d)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	if (!pet.IsAgeRight(m_19, m_forNewborn, m_forInfant))
		return 0;
	return pet.FilterByRelationship(m_registryIndex, sprite, context, event, a, first, second, b, c, d, RelationshipRange(2, 2, 2, 0), (EventName)-1);
}

void GoalShowOff::Execute(CharacterSprite &sprite, GoalToken &token)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	pet.StandardFaceToFaceGoalLogic(token, (UAction)0x14d, (UAction)0x14e, 20);
}

const char *GoalSinkDrink::c_goalName = "sinkDrink";

GoalSinkDrink::GoalSinkDrink() : Goal(20088, c_goalName, true, 'DEF ')
{
	m_17 = true;
}

GoalSinkDrink::GoalSinkDrink(const GoalSinkDrink &other) : Goal(other)
{
}

int GoalSinkDrink::Filter(CharacterSprite &sprite, GoalSearchContext context, EventName event, int &a,
	XTSmartPtr<AlpoSprite *> &first, XTSmartPtr<AlpoSprite *> &second, int &b, int &c, int &d)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	int mood = 0, count = 0, attitude = 0, liking = 0, other = 0, otherCount = 0, bonus = 0;
	double factor = 1.0;
	int score = 0;
	if ((pet.m_internals.m_dependentID != -1 && !m_19) || (pet.GetIsNewborn() && !m_forNewborn)
		|| (pet.GetIsInfant() && !m_forInfant) || (context != 3 && context != 0) || IsSaverOn()
		|| !g_ShlGlobals->m_30 || !pet.AmIOKToDoStuff() || !pet.GetIsCatz() || event != 0x11
		|| strcmp(first->m_loadInfo.m_file, "Sink") != 0)
		return 0;
	// the original's: the test for no sprite comes too late, and the name is compared again
	if (first == 0 || first == g_EmptySprite || strcmp(first->m_loadInfo.m_file, "Sink") != 0
		|| !pet.IFeelOKAbout(first) || pet.IFeelFinickyAbout(first))
		return 0;
	if (context == 3 && !first->GetActive())
		return 0;
	attitude = first == XTSmartPtr<AlpoSprite *>(g_EmptySprite) ? 0 : pet.GetPersonality()->MatchAttitude(DataValue(100, 100), XTSmartPtr<AlpoSprite *>(first));
	if (second == 0)
		second = XTSmartPtr<AlpoSprite *>(g_EmptySprite);
	else if (second != XTSmartPtr<AlpoSprite *>(g_EmptySprite))
		return 0;
	a = PercentChance(20) ? 98 : 99;
	b = 0;
	mood += pet.GetPersonality()->MatchAttitude(DataValue(100, 75), 15);
	count++;
	other += pet.GetPersonality()->MatchAttitude(DataValue(100, 50), 5);
	otherCount++;
	score = (count == 0 ? 0 : mood / count) + attitude / 3 + liking / 3 + (otherCount == 0 ? 0 : other / (otherCount * 3));
	score += bonus;
	return (int)(score * factor);
}

void GoalSinkDrink::Execute(CharacterSprite &sprite, GoalToken &token)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	token.m_139 = false;
	switch (token.m_34) {
	case 0:
		token.m_138 = true;
		pet.DetachSprites(-1, 0x29a);
		token.m_plan.m_index = 5;
		token.m_plan.m_first = g_EmptySprite;
		token.m_plan.m_28 = 0;
		break;
	case 3:
	case 4:
		token.m_34 = 5;
		break;
	}
}

const char *GoalSleep::c_goalName = "sleep";

GoalSleep::GoalSleep() : Goal(20089, c_goalName, true, 'DEF ')
{
	m_19 = true;
	m_forInfant = true;
	m_08 = 1;
	m_0c = 0;
}

GoalSleep::GoalSleep(const GoalSleep &other) : Goal(other)
{
}

int GoalSleep::Filter(CharacterSprite &sprite, GoalSearchContext context, EventName event, int &a,
	XTSmartPtr<AlpoSprite *> &first, XTSmartPtr<AlpoSprite *> &second, int &b, int &c, int &d)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	int mood = 0, count = 0, attitude = 0, liking = 0, other = 0, otherCount = 0, bonus = 0;
	double factor = 1.0;
	int score = 0;
	if (!pet.IsAgeRight(m_19, m_forNewborn, m_forInfant))
		return 0;
	if (context != 0 && context != 1)
		return 0;
	if (!g_ShlGlobals->m_30)
		return 0;
	if (first != 0) {
		if (first->GetAdjValue((EAdj)0) == 4 || first->GetAdjValue((EAdj)0) == 5)
			return 0;
	}
	if (pet.GetDependentID() != -1)
		first = XTSmartPtr<AlpoSprite *>(g_Oberon.FindPet(pet.GetDependentID()));
	else if (first == 0 || first == g_EmptySprite)
		first = XTSmartPtr<AlpoSprite *>(g_EmptySprite);
	else {
		if (pet.IsSpriteInStrongContainer1(first) || !pet.IFeelOKAbout(first) || pet.IFeelFinickyAbout(first))
			return 0;
		attitude = first == XTSmartPtr<AlpoSprite *>(g_EmptySprite) ? 0 : pet.GetPersonality()->MatchAttitude(DataValue(100, 100), XTSmartPtr<AlpoSprite *>(first));
	}
	if (second && second != g_EmptySprite)
		return 0;
	second = XTSmartPtr<AlpoSprite *>(g_EmptySprite);
	int sleepiness = pet.GetPetBiorhythm2(&pet, (PetBiorhythm)0);
	if (sleepiness < 10) {
		bonus = 25;
		a = 99;
		b = 1;
		factor = 10.0;
	} else if (sleepiness < 30) {
		bonus = 25;
		a = 75;
		b = 0;
	} else {
		if (first == g_EmptySprite || first->GetAdjValue((EAdj)8) < 75 || first->GetAdjValue((EAdj)23) < 75)
			return 0;
		if (sleepiness >= 75)
			return 0;
		if (!PercentChance(pet.MapTraitToRange((BehaviorTrait)0, 100, 25)))
			return 0;
		mood += pet.GetPersonality()->MatchAttitude(DataValue(0, 100), 0);
		count++;
		a = context == 0 && event != 20 && event != 5 && event != 6 && event != 21 && event != 4 ? 25 : 75;
		b = sleepiness < 40;
	}
	score = (count == 0 ? 0 : mood / count) + attitude / 3 + liking / 3 + (otherCount == 0 ? 0 : other / (otherCount * 3));
	score += bonus;
	return (int)(score * factor);
}

void GoalSleep::Execute(CharacterSprite &sprite, GoalToken &token)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	token.m_139 = false;
	switch (token.m_34) {
	case 0: {
		token.m_138 = true;
		if (pet.IsThisAMouse(pet.GetWhatThisSpriteIsHolding1(&pet)))
			pet.DetachSprites(-1, 0x29a);
		bool onArea = false;
		if (token.m_first != XTSmartPtr<AlpoSprite *>(g_EmptySprite) && GetHostArea(*token.m_first) && token.m_3c < 3) {
			token.m_plan.m_index = 0x51;
			onArea = true;
			token.m_3c = 2;
		} else {
			token.m_plan.m_index = 0x36;
			token.m_plan.m_2c = 0;
			token.m_plan.m_30 = 0;
			if (token.m_2c == 1 && token.m_3c == 1)
				token.m_3c = 2;
			if (pet.m_internals.m_dependentID == -1 && !pet.GetIsDependent() && token.m_3c < 1)
				token.m_3c = 1;
		}
		switch (token.m_3c) {
		case 0:
			token.m_plan.m_index = 0x23;
			token.m_plan.m_first = token.m_first;
			token.m_plan.m_second = pet.GetDependentID() != -1 ? XTSmartPtr<AlpoSprite *>(g_Oberon.FindPet(pet.GetDependentID()))
				: XTSmartPtr<AlpoSprite *>(g_Oberon.FindPet(pet.GetMotherID()));
			token.m_plan.m_28 = 1;
			token.m_plan.m_2c = pet.m_internals.m_0000 / 2;
			token.m_plan.m_30 = 1;
			break;
		case 1:
			token.m_plan.m_28 = 0x1ba;
			break;
		case 2:
			if (onArea) {
				token.m_plan.m_30 = token.m_30;
				token.m_plan.m_28 = token.m_28 == 1 ? 0x1c1 : 0x1be;
			} else {
				token.m_plan.m_30 = token.m_30;
				token.m_plan.m_28 = token.m_28 == 1 ? 0x1c0 : 0x1bd;
			}
			break;
		case 3:
			token.m_plan.m_28 = 0x1c7;
			break;
		}
		break;
	}
	case 3:
		if (token.m_3c == 0)
			token.m_3c = 1;
		else if (token.m_3c == 1) {
			if (PercentChance(pet.AmIDoglike() ? 60 : 90))
				token.m_3c = 2;
		} else if (token.m_3c == 3) {
			token.m_34 = 5;
			break;
		} else {
			if (pet.GetTraitValue2(&pet, (BehaviorTrait)1) >= 70 && PercentChance(30) && pet.AmIDoglike()) {
				pet.m_goalManager->AddGoal(GoalToken(0x59, token.m_38, g_EmptySprite, g_EmptySprite, -1, -1, -1));
				break;
			}
			int sleepiness = pet.GetPetBiorhythm2(&pet, (PetBiorhythm)0);
			if (token.m_28 == 1) {
				if ((sleepiness < pet.MapTraitToRange((BehaviorTrait)0, 90, 50) && PercentChance(50)) || sleepiness > 90)
					token.m_3c = 3;
			} else {
				if ((sleepiness < pet.MapTraitToRange((BehaviorTrait)0, 75, 40) && PercentChance(50)) || sleepiness > 90)
					token.m_3c = 3;
			}
		}
		pet.m_goalManager->GetActiveGoalToken()->m_34 = 0;
		pet.m_goalManager->UpdateGoals();
		break;
	case 4:
		token.m_34 = 5;
		break;
	}
}

const char *GoalSleepTogether::c_goalName = "sleepTogether";

GoalSleepTogether::GoalSleepTogether() : Goal(20090, c_goalName, true, 'DEF ')
{
}

GoalSleepTogether::GoalSleepTogether(const GoalSleepTogether &other) : Goal(other)
{
}

int GoalSleepTogether::Filter(CharacterSprite &sprite, GoalSearchContext context, EventName event, int &a,
	XTSmartPtr<AlpoSprite *> &first, XTSmartPtr<AlpoSprite *> &second, int &b, int &c, int &d)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	if (!pet.IsAgeRight(m_19, m_forNewborn, m_forInfant))
		return 0;
	return pet.FilterByRelationship(m_registryIndex, sprite, context, event, a, first, second, b, c, d, RelationshipRange(2, 2, 3, 1), (EventName)-1);
}

void GoalSleepTogether::Execute(CharacterSprite &, GoalToken &token)
{
	token.m_139 = false;
	switch (token.m_34) {
	case 0:
		token.m_138 = true;
		token.m_plan.m_index = 0x52;
		token.m_plan.m_28 = token.m_28;
		token.m_plan.m_2c = token.m_2c;
		break;
	case 3:
	case 4:
		token.m_34 = 5;
		break;
	}
}

const char *GoalSleepWalk::c_goalName = "sleepwalk";

GoalSleepWalk::GoalSleepWalk() : Goal(20091, c_goalName, true, 'DEF ')
{
	m_17 = true;
}

GoalSleepWalk::GoalSleepWalk(const GoalSleepWalk &other) : Goal(other)
{
}

int GoalSleepWalk::Filter(CharacterSprite &, GoalSearchContext, EventName, int &, XTSmartPtr<AlpoSprite *> &,
	XTSmartPtr<AlpoSprite *> &, int &, int &, int &)
{
	return 0;
}

void GoalSleepWalk::Execute(CharacterSprite &sprite, GoalToken &token)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	AlpoSprite *toy;
	token.m_139 = false;
	switch (token.m_34) {
	case 0:
		toy = 0;
		if (pet.GetAdjValue((EAdj)1) != 1) {
			token.m_34 = 5;
			break;
		}
		pet.EyesClosed();
		pet.LookForward();
		token.m_138 = true;
		token.m_plan.m_28 = 0;
		token.m_plan.m_2c = 0;
		token.m_plan.m_30 = 0;
		token.m_plan.m_index = -1;
		switch (token.m_3c) {
		case 0:
			token.m_plan.m_index = 0x36;
			token.m_plan.m_28 = 0x1c3;
			break;
		case 1: {
			while (toy == 0 && ++token.m_134 < 10)
				toy = pet.GetCloseToy(0);
			if (toy && !PercentChance(60)) {
				pet.m_4bb0 = toy;
				pet.m_4b80.x = Width(g_ShlGlobals->m_screen) / 2 + rand2(-30, 30) + g_ShlGlobals->m_screen.left;
				pet.m_4b80.y = Height(g_ShlGlobals->m_screen) / 2 + rand2(-30, 30) + g_ShlGlobals->m_screen.top;
				token.m_plan.m_first = toy;
				token.m_first = toy;
				token.m_plan.m_index = 0x41;
				token.m_plan.m_2c = 0;
				break;
			}
			token.m_plan.m_index = 0x36;
			token.m_plan.m_28 = 0x1c2;
			token.m_28 = 1;
			break;
		}
		case 2:
			token.m_first = token.m_plan.m_first = pet.m_4bb0;
			token.m_plan.m_28 = 0;
			token.m_plan.m_index = 0x17;
			break;
		case 3:
			token.m_plan.m_index = 0x36;
			token.m_plan.m_28 = 0x1c2;
			token.m_28 = 1;
			break;
		case 4:
			token.m_plan.m_index = 0x36;
			token.m_plan.m_28 = 0x1c4;
			break;
		}
		break;
	case 3:
		if (token.m_28 == 1) {
			token.m_28 = 0;
			token.m_3c = 4;
		} else if (token.m_3c == 4) {
			if (!PercentChance(10)) {
				pet.m_goalManager->GetActiveGoalToken()->m_34 = 5;
				break;
			}
			token.m_3c = 3;
		} else if (token.m_3c == 2)
			token.m_3c = PercentChance(50) ? 3 : 4;
		else
			token.m_3c++;
		pet.m_goalManager->GetActiveGoalToken()->m_34 = 0;
		pet.m_goalManager->UpdateGoals();
		break;
	case 4:
		pet.m_goalManager->GetActiveGoalToken()->m_34 = 5;
		break;
	}
}

const char *GoalSniffPet::c_goalName = "sniffPet";

GoalSniffPet::GoalSniffPet() : Goal(20092, c_goalName, true, 'DEF ')
{
	m_14 = true;
	m_15 = true;
	m_19 = true;
	m_forInfant = true;
}

GoalSniffPet::GoalSniffPet(const GoalSniffPet &other) : Goal(other)
{
}

int GoalSniffPet::Filter(CharacterSprite &sprite, GoalSearchContext context, EventName event, int &a,
	XTSmartPtr<AlpoSprite *> &first, XTSmartPtr<AlpoSprite *> &second, int &b, int &c, int &d)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	if (!pet.IsAgeRight(m_19, m_forNewborn, m_forInfant))
		return 0;
	return pet.FilterByRelationship(m_registryIndex, sprite, context, event, a, first, second, b, c, d, RelationshipRange(2, 1, 2, 0), (EventName)-1);
}

void GoalSniffPet::Execute(CharacterSprite &sprite, GoalToken &token)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	token.m_139 = true;
	pet.StandardFaceToFaceGoalLogic(token, (UAction)0x14b, (UAction)0x14c, 0);
}

const char *GoalSniffSprite::c_goalName = "sniffSprite";

GoalSniffSprite::GoalSniffSprite() : Goal(20093, c_goalName, true, 'DEF ')
{
	m_forInfant = true;
}

GoalSniffSprite::GoalSniffSprite(const GoalSniffSprite &other) : Goal(other)
{
}

int GoalSniffSprite::Filter(CharacterSprite &sprite, GoalSearchContext context, EventName event, int &a,
	XTSmartPtr<AlpoSprite *> &first, XTSmartPtr<AlpoSprite *> &second, int &b, int &c, int &d)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	int mood = 0, count = 0, attitude = 0, liking = 0, other = 0, otherCount = 0, bonus = 0;
	double factor = 1.0;
	int score = 0;
	if (!pet.IsAgeRight(m_19, m_forNewborn, m_forInfant) || context != 3 || !pet.AmIDoglike()
		|| !g_ShlGlobals->m_30 || !pet.AmIOKToDoStuff()
		|| (first != 0 && (first->GetAdjValue((EAdj)0) == 4 || first->GetAdjValue((EAdj)0) == 5))
		|| (first && first != g_EmptySprite))
		return 0;
	AlpoSprite *toy = pet.FindSniffableToy();
	const XRegion &region = g_Oberon.m_0004->GetAdjRegion((EAreaAdj)5);
	if (region.GetN() > 0 && (toy == 0 || PercentChance(65))) {
		int i = Random() % region.GetN();
		XTPoint<int> point;
		point.x = region[i].left;
		point.y = region[i].top;
		pet.m_4ae4->SetDrawPoint(point);
		first = pet.m_4ae4;
	} else {
		if (!toy)
			return 0;
		first = toy;
	}
	if (first != pet.m_4ae4) {
		if (!pet.IFeelOKAbout(first) || pet.IFeelFinickyAbout(first))
			return 0;
		attitude = first == XTSmartPtr<AlpoSprite *>(g_EmptySprite) ? 0 : pet.GetPersonality()->MatchAttitude(DataValue(100, 100), XTSmartPtr<AlpoSprite *>(first));
	}
	if (second == 0 || second == g_EmptySprite)
		second = XTSmartPtr<AlpoSprite *>(g_EmptySprite);
	else if (second == g_CursorSprite) {
		second = XTSmartPtr<AlpoSprite *>(g_EmptySprite);
		factor = 0.5;
	} else
		return 0;
	a = second == g_CursorSprite ? 98 : 75;
	bonus = 75;
	score = (count == 0 ? 0 : mood / count) + attitude / 3 + liking / 3 + (otherCount == 0 ? 0 : other / (otherCount * 3));
	score += bonus;
	return (int)(score * factor);
}

void GoalSniffSprite::Execute(CharacterSprite &, GoalToken &token)
{
	token.m_139 = true;
	switch (token.m_34) {
	case 0:
		token.m_plan.m_index = 0x56;
		break;
	case 3:
	case 4:
		token.m_34 = 5;
		break;
	}
}

const char *GoalSnubSprite::c_goalName = "snubSprite";

GoalSnubSprite::GoalSnubSprite() : Goal(20094, c_goalName, true, 'DEF ')
{
}

GoalSnubSprite::GoalSnubSprite(const GoalSnubSprite &other) : Goal(other)
{
}

int GoalSnubSprite::Filter(CharacterSprite &sprite, GoalSearchContext context, EventName event, int &a,
	XTSmartPtr<AlpoSprite *> &first, XTSmartPtr<AlpoSprite *> &second, int &b, int &c, int &d)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	if (!pet.IsAgeRight(m_19, m_forNewborn, m_forInfant) || (context != 0 && context != 2) || !g_ShlGlobals->m_30 || !pet.AmIOKToDoStuff()
		|| (first != 0 && (first->GetAdjValue((EAdj)0) == 4 || first->GetAdjValue((EAdj)0) == 5)))
		return 0;
	if (first && first != g_EmptySprite) {
		if (pet.IsSpriteInStrongContainer1(first) && !first->GetRooted())
			return 0;
	} else if (second && second != g_EmptySprite)
		first = second;
	else if (context == 2)
		first = XTSmartPtr<AlpoSprite *>(g_CursorSprite);
	else
		return 0;
	if (!pet.IFeelOKAbout(first) || !pet.IFeelFinickyAbout(first))
		return 0;
	second = XTSmartPtr<AlpoSprite *>(g_EmptySprite);
	a = context == 0 && event != 20 && event != 5 && event != 6 && event != 21 && event != 4 ? 25 : 98;
	int mood = pet.GetPersonality()->MatchAttitude(DataValue(100, 50), 9);
	int other = pet.GetPersonality()->MatchAttitude(DataValue(100, 50), 2);
	other += pet.GetPersonality()->MatchAttitude(DataValue(0, 50), 7);
	other += pet.GetPersonality()->MatchAttitude(DataValue(0, 50), 6);
	return other / 9 + mood;
}

void GoalSnubSprite::Execute(CharacterSprite &, GoalToken &token)
{
	token.m_139 = true;
	switch (token.m_34) {
	case 0: {
		token.m_138 = true;
		token.m_plan.m_index = 0x57;
		if (token.m_second != g_EmptySprite)
			token.m_first = token.m_plan.m_first = token.m_second;
		break;
	}
	case 3:
	case 4:
		token.m_34 = 5;
		break;
	}
}

const char *GoalSprayed::c_goalName = "sprayed";

GoalSprayed::GoalSprayed() : Goal(20095, c_goalName, true, 'DEF ')
{
	m_16 = false;
}

GoalSprayed::GoalSprayed(const GoalSprayed &other) : Goal(other)
{
}

int GoalSprayed::Filter(CharacterSprite &, GoalSearchContext, EventName, int &, XTSmartPtr<AlpoSprite *> &,
	XTSmartPtr<AlpoSprite *> &, int &, int &, int &)
{
	return 0;
}

void GoalSprayed::Execute(CharacterSprite &, GoalToken &token)
{
	token.m_139 = false;
	switch (token.m_34) {
	case 0:
		token.m_138 = true;
		token.m_plan.m_index = 0x59;
		token.m_plan.m_28 = token.m_28;
		token.m_plan.m_2c = token.m_2c;
		break;
	case 3:
	case 4:
		token.m_34 = 5;
		break;
	}
}

const char *GoalSpraySprite::c_goalName = "spraySprite";

GoalSpraySprite::GoalSpraySprite() : Goal(20096, c_goalName, true, 'DEF ')
{
	m_14 = true;
}

GoalSpraySprite::GoalSpraySprite(const GoalSpraySprite &other) : Goal(other)
{
}

int GoalSpraySprite::Filter(CharacterSprite &sprite, GoalSearchContext context, EventName event, int &a,
	XTSmartPtr<AlpoSprite *> &first, XTSmartPtr<AlpoSprite *> &second, int &b, int &c, int &d)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	int mood = 0, count = 0, attitude = 0, liking = 0, other = 0, otherCount = 0, bonus = 0;
	double factor = 1.0;
	int score = 0;
	if (!pet.IsAgeRight(m_19, m_forNewborn, m_forInfant))
		return 0;
	if (context != 0)
		return 0;
	if (!g_ShlGlobals->m_30)
		return 0;
	if (!pet.AmIOKToDoStuff())
		return 0;
	if (first != 0 && (first->GetAdjValue((EAdj)0) == 4 || first->GetAdjValue((EAdj)0) == 5))
		return 0;
	if (!pet.IsThisAPet(second))
		return 0;
	if (pet.AlreadyInvolvedWith(second, event, false))
		return 0;
	EventName offer = (EventName)-1;
	if (event >= 0x18 && event <= 0x25) {
		Goal *goal = SBehaviorRegistry::GetGoal(((PetSprite *)(AlpoSprite *)second)->m_goalManager->GetActiveGoalToken()->m_index);
		if (!goal || GetRegistryIndex() != goal->GetRegistryIndex())
			return 0;
		offer = event;
	} else if (event != -1 && event != 0x13)
		return 0;
	if (!first || first == g_EmptySprite) {
		pfvector<AlpoSprite *, const char *> toys;
		AdjMatch match(eMatchAll);
		match.Append((EAdj)2, eTestEqual, 27);
		int n = GetAlpoList(*g_Oberon.m_0004, toys, match, 2);
		if (!n)
			return 0;
		first = toys[(rand() >> 2) % n];
	}
	if (pet.IsSpriteInStrongContainer1(first) || first->GetAdjValue((EAdj)2) != 27 || first->GetAdjValue((EAdj)8) == 100)
		return 0;
	RelationshipRange range(0, 0, 0, 0);
	if (!pet.MatchRelationships(second, range, event != offer))
		return 0;
	if (event == 0x13) {
		if (!PercentChance(pet.ChanceOfInteractingWithNearbyPet()))
			return 0;
		factor = 10.0;
		b = 1;
	} else if (event == offer) {
		factor = 10.0;
		b = 0;
	}
	a = 98;
	mood += pet.GetPersonality()->MatchAttitude(DataValue(100, 100), 10);
	count++;
	score = (count == 0 ? 0 : mood / count) + attitude / 3 + liking / 3 + (otherCount == 0 ? 0 : other / (otherCount * 3));
	score += bonus;
	return (int)(score * factor);
}

void GoalSpraySprite::Execute(CharacterSprite &sprite, GoalToken &token)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	token.m_139 = true;
	switch (token.m_34) {
	case 0:
		token.m_138 = true;
		if (pet.IsSpriteInStrongContainer1(token.m_first)) {
			token.m_34 = 5;
			break;
		}
		if (pet.IsSpriteInContainer1(token.m_first))
			token.m_3c = 0;
		else if (pet.m_3300 != token.m_first)
			token.m_3c = 1;
		else
			token.m_3c = 2;
		switch (token.m_3c) {
		case 0:
			token.m_plan.m_index = 0x61;
			break;
		case 1:
			token.m_plan.m_index = pet.CanISnagHang() && pet.IsSpriteBeingHeldByCursor1(token.m_first) && g_ShlGlobals->m_30 ? 0x54 : 0x41;
			token.m_plan.m_28 = 0;
			token.m_plan.m_2c = 0;
			break;
		case 2:
			token.m_plan.m_index = 0x5a;
			break;
		}
		break;
	case 3:
		if (token.m_3c < 2) {
			pet.m_goalManager->GetActiveGoalToken()->m_34 = 0;
			pet.m_goalManager->UpdateGoals();
		} else
			token.m_34 = 5;
		break;
	case 4:
		token.m_34 = 5;
		break;
	}
}

const char *GoalSSBringProp::c_goalName = "ssBringProp";

GoalSSBringProp::GoalSSBringProp() : Goal(20097, c_goalName, true, 'DEF ')
{
	m_16 = false;
	m_19 = true;
}

GoalSSBringProp::GoalSSBringProp(const GoalSSBringProp &other) : Goal(other)
{
}

int GoalSSBringProp::Filter(CharacterSprite &, GoalSearchContext, EventName, int &, XTSmartPtr<AlpoSprite *> &,
	XTSmartPtr<AlpoSprite *> &, int &, int &, int &)
{
	return 0;
}

void GoalSSBringProp::Execute(CharacterSprite &sprite, GoalToken &token)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	token.m_139 = false;
	switch (token.m_34) {
	case 0:
		if (token.m_28 == 0) {
			AlpoSprite *prop = pet.MyGet1AlpoByAdj(false, 0, 0, 0, 6, -1);
			token.m_first = token.m_plan.m_first = prop;
			if (token.m_first == 0) {
				token.m_34 = 5;
				break;
			}
			if (pet.m_3300 != token.m_first)
				token.m_3c = 0;
			else
				token.m_3c = 1;
		} else
			token.m_3c = 1;
		switch (token.m_3c) {
		case 0:
			token.m_plan.m_index = 0x41;
			token.m_plan.m_28 = 0;
			token.m_plan.m_2c = 0;
			break;
		case 1:
			token.m_plan.m_index = 0x5b;
			token.m_plan.m_28 = token.m_28;
			break;
		}
		break;
	case 3:
		if (token.m_3c == 0) {
			pet.m_goalManager->GetActiveGoalToken()->m_34 = 0;
			pet.m_goalManager->UpdateGoals();
		} else
			token.m_34 = 5;
		break;
	case 4:
		token.m_34 = 5;
		break;
	}
}

const char *GoalSSIdle::c_goalName = "ssIdle";

GoalSSIdle::GoalSSIdle() : Goal(20098, c_goalName, true, 'DEF ')
{
	m_16 = false;
	m_19 = true;
	m_forInfant = true;
}

GoalSSIdle::GoalSSIdle(const GoalSSIdle &other) : Goal(other)
{
}

int GoalSSIdle::Filter(CharacterSprite &, GoalSearchContext, EventName, int &, XTSmartPtr<AlpoSprite *> &,
	XTSmartPtr<AlpoSprite *> &, int &, int &, int &)
{
	return 0;
}

void GoalSSIdle::Execute(CharacterSprite &, GoalToken &token)
{
	token.m_139 = false;
	switch (token.m_34) {
	case 0:
		token.m_plan.m_index = 0x5c;
		break;
	case 3:
	case 4:
		token.m_34 = 5;
		break;
	}
}

const char *GoalStalkAttackSprite::c_goalName = "stalkAttackSprite";

GoalStalkAttackSprite::GoalStalkAttackSprite() : Goal(20099, c_goalName, true, 'DEF ')
{
}

GoalStalkAttackSprite::GoalStalkAttackSprite(const GoalStalkAttackSprite &other) : Goal(other)
{
}

int GoalStalkAttackSprite::Filter(CharacterSprite &sprite, GoalSearchContext context, EventName event, int &a,
	XTSmartPtr<AlpoSprite *> &first, XTSmartPtr<AlpoSprite *> &second, int &b, int &c, int &d)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	int mood = 0, count = 0, attitude = 0, liking = 0, other = 0, otherCount = 0, bonus = 0;
	double factor = 1.0;
	int score = 0;
	if (!pet.IsAgeRight(m_19, m_forNewborn, m_forInfant))
		return 0;
	if (context != 0 && context != 2 && context != 3)
		return 0;
	if (!pet.AmIOKToDoStuff())
		return 0;
	if (!pet.AmICatlike())
		return 0;
	if (first != 0) {
		if (first->GetAdjValue((EAdj)0) == 4 || first->GetAdjValue((EAdj)0) == 5)
			return 0;
	}
	if (first && first != g_EmptySprite) {
		if (pet.IsSpriteInStrongContainer1(first))
			return 0;
		if (first->GetAdjValue((EAdj)8) == 100)
			return 0;
		if (first->GetAdjValue((EAdj)36) > 90)
			factor = 10.0;
		else if (pet.GetSpriteSpeed1(first) > 0 || pet.IsSpriteBeingHeldByCursor1(first))
			factor = 2.0;
		else if (first->GetAdjValue((EAdj)36) > 50)
			factor = 1.5;
	} else {
		first = pet.FindAttackableToy();
		if (!first)
			return 0;
	}
	if (!pet.IFeelOKAbout(first) || pet.IFeelFinickyAbout(first))
		return 0;
	attitude = first == XTSmartPtr<AlpoSprite *>(g_EmptySprite) ? 0 : pet.GetPersonality()->MatchAttitude(DataValue(100, 100), XTSmartPtr<AlpoSprite *>(first));
	if (second == 0 || second == g_EmptySprite)
		second = XTSmartPtr<AlpoSprite *>(g_EmptySprite);
	else if (second == g_CursorSprite) {
		second = XTSmartPtr<AlpoSprite *>(g_EmptySprite);
		factor *= 0.75;
	} else
		return 0;
	if (first->GetAdjValue((EAdj)36) > 90 && !IsSaverOn())
		a = 99;
	else
		a = context == 0 && event != 20 && event != 5 && event != 6 && event != 21 && event != 4 ? 25 : second == g_CursorSprite ? 98 : 75;
	mood += pet.GetPersonality()->MatchAttitude(DataValue(0, 150), 1);
	count++;
	mood += pet.GetPersonality()->MatchAttitude(DataValue(100, 150), 0);
	count++;
	score = (count == 0 ? 0 : mood / count) + attitude / 3 + liking / 3 + (otherCount == 0 ? 0 : other / (otherCount * 3));
	score += bonus;
	return (int)(score * factor);
}

void GoalStalkAttackSprite::Execute(CharacterSprite &, GoalToken &token)
{
	token.m_139 = true;
	switch (token.m_34) {
	case 0:
		token.m_plan.m_index = 0x5d;
		break;
	case 3:
	case 4:
		token.m_34 = 5;
		break;
	}
}

const char *GoalStealToy::c_goalName = "stealToy";

GoalStealToy::GoalStealToy() : Goal(20100, c_goalName, true, 'DEF ')
{
	m_14 = true;
}

GoalStealToy::GoalStealToy(const GoalStealToy &other) : Goal(other)
{
}

int GoalStealToy::Filter(CharacterSprite &sprite, GoalSearchContext context, EventName event, int &a,
	XTSmartPtr<AlpoSprite *> &first, XTSmartPtr<AlpoSprite *> &second, int &b, int &c, int &d)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	int mood = 0, count = 0, attitude = 0, liking = 0, other = 0, otherCount = 0, bonus = 0;
	double factor = 1.0;
	int score = 0;
	if (!pet.IsAgeRight(m_19, m_forNewborn, m_forInfant))
		return 0;
	if (context != 0)
		return 0;
	if (event != 0x13 && event != 0x15 && event != 0x21)
		return 0;
	if (!pet.AmIDoglike() || !g_ShlGlobals->m_30)
		return 0;
	if (first != 0) {
		if (first->GetAdjValue((EAdj)0) == 4 || first->GetAdjValue((EAdj)0) == 5)
			return 0;
	}
	if (!pet.IsThisAPet(second))
		return 0;
	if (!second->GetIsDogz())
		return 0;
	XTSmartPtr<AlpoSprite *> held(pet.GetWhatThisSpriteIsHolding1(second));
	if (held == 0)
		return 0;
	first = held;
	int goal = ((PetSprite *)(AlpoSprite *)second)->m_goalManager->GetActiveGoalToken()->m_index;
	if (goal != 0xf) {
		if (goal != 0x68)
			return 0;
		if (event != 0x21)
			return 0;
	}
	RelationshipRange range(0, 0, 1, 0, 0);
	PetSprite *partner = (PetSprite *)(AlpoSprite *)second;
	bool adult = pet.AmIAnAdultToYou(partner) || partner->AmIAnAdultToYou(&pet);
	if (!pet.MatchRelationshipRangeCheck(range, adult))
		return 0;
	if (!adult) {
		if (!pet.MatchRelationships(second, range, true))
			return 0;
	}
	a = 98;
	if (event == 0x21) {
		bonus = 10000;
	} else {
		mood += pet.GetPersonality()->MatchAttitude(DataValue(100, 50), 4);
		count++;
		if (pet.GetTraitValue2(&pet, (BehaviorTrait)4) > 50)
			factor = 10.0;
	}
	score = (count == 0 ? 0 : mood / count) + attitude / 3 + liking / 3 + (otherCount == 0 ? 0 : other / (otherCount * 3));
	score += bonus;
	return (int)(score * factor);
}

void GoalStealToy::Execute(CharacterSprite &sprite, GoalToken &token)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	token.m_139 = true;
	switch (token.m_34) {
	case 0:
		token.m_plan.m_index = 0x5e;
		break;
	case 3:
		token.m_34 = 5;
		break;
	case 4:
		token.m_34 = 5;
		if (!pet.IsSpriteBeingHeldByCursor1(token.m_first))
			pet.m_goalManager->AddGoal(GoalToken(0xf, token.m_38, token.m_first, g_EmptySprite, -1, -1, -1));
		break;
	}
}

const char *GoalSunYourself::c_goalName = "sunYourself";

GoalSunYourself::GoalSunYourself() : Goal(20102, c_goalName, true, 'DEF ')
{
}

GoalSunYourself::GoalSunYourself(const GoalSunYourself &other) : Goal(other)
{
}

int GoalSunYourself::Filter(CharacterSprite &sprite, GoalSearchContext context, EventName event, int &a,
	XTSmartPtr<AlpoSprite *> &first, XTSmartPtr<AlpoSprite *> &second, int &b, int &c, int &d)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	int mood = 0, count = 0, attitude = 0, liking = 0, other = 0, otherCount = 0, bonus = 0;
	double factor = 1.0;
	int score = 0;
	if (!pet.IsAgeRight(m_19, m_forNewborn, m_forInfant) || (context != 3 && context != 2))
		return 0;
	if (!pet.AmIOKToDoStuff())
		return 0;
	if (first != 0) {
		if (first->GetAdjValue((EAdj)0) == 4 || first->GetAdjValue((EAdj)0) == 5)
			return 0;
	}
	if (first && first != g_EmptySprite)
		return 0;
	int regions = g_Oberon.m_0004->GetAdjRegion((EAreaAdj)7).GetN();
	if (regions == 0)
		return 0;
	first = XTSmartPtr<AlpoSprite *>(g_EmptySprite);
	if (second == 0 || second == g_EmptySprite)
		second = XTSmartPtr<AlpoSprite *>(g_EmptySprite);
	else
		return 0;
	a = 98;
	mood += pet.GetPersonality()->MatchAttitude(DataValue(0, 100), 0);
	count++;
	if (context == 3)
		factor = 3.0;
	score = (count == 0 ? 0 : mood / count) + attitude / 3 + liking / 3 + (otherCount == 0 ? 0 : other / (otherCount * 3));
	score += bonus;
	return (int)(score * factor);
}

void GoalSunYourself::Execute(CharacterSprite &, GoalToken &token)
{
	token.m_139 = true;
	switch (token.m_34) {
	case 0:
		token.m_138 = true;
		token.m_plan.m_index = 0x60;
		break;
	case 3:
	case 4:
		token.m_34 = 5;
		break;
	}
}

const char *GoalSwitchSprite::c_goalName = "switchSprite";

GoalSwitchSprite::GoalSwitchSprite() : Goal(20103, c_goalName, true, 'DEF ')
{
}

GoalSwitchSprite::GoalSwitchSprite(const GoalSwitchSprite &other) : Goal(other)
{
}

int GoalSwitchSprite::Filter(CharacterSprite &sprite, GoalSearchContext context, EventName event, int &a,
	XTSmartPtr<AlpoSprite *> &first, XTSmartPtr<AlpoSprite *> &second, int &b, int &c, int &d)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	int mood = 0, count = 0, attitude = 0, liking = 0, other = 0, otherCount = 0, bonus = 0;
	double factor = 1.0;
	int score = 0;
	if (!pet.IsAgeRight(m_19, m_forNewborn, m_forInfant) || context != 2 || !pet.AmIDoglike() || IsSaverOn()
		|| g_ShlGlobals->m_shellMode == 0 || !pet.AmIOKToDoStuff() || pet.GetTraitValue2(&pet, (BehaviorTrait)10) < 95)
		return 0;
	if (first && first != g_EmptySprite)
		return 0;
	first = g_EmptySprite;
	pfvector<XTSmartPtr<AlpoSprite *>, const char *> &toys = pet.m_internals.m_0adc;
	if ((pet.GetAllToys(false, 0, toys, false, false) == 0 || PercentChance(50)) && pet.IsShelfHere0())
		pet.GetAllToys(false, g_Case, toys, false, false);
	int n = pet.RemoveSpritesWeDontKnowAbout(toys);
	if (n == 0)
		return 0;
	for (int i = 0; i < pet.m_internals.m_0adc.GetSize() && first == g_EmptySprite; i++) {
		RelationshipType relation;
		pet.GetSpriteRelationship(pet.m_internals.m_0adc[i], relation, false);
		if (relation.m_0 < 40)
			first = pet.m_internals.m_0adc[i];
	}
	if (first == g_EmptySprite)
		return 0;
	if (second && second != g_EmptySprite)
		return 0;
	second = XTSmartPtr<AlpoSprite *>(g_EmptySprite);
	a = 98;
	mood += pet.GetPersonality()->MatchAttitude(DataValue(100, 100), 10);
	count++;
	score = (count == 0 ? 0 : mood / count) + attitude / 3 + liking / 3 + (otherCount == 0 ? 0 : other / (otherCount * 3));
	score += bonus;
	return (int)(score * factor);
}

void GoalSwitchSprite::Execute(CharacterSprite &sprite, GoalToken &token)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	token.m_139 = true;
	switch (token.m_34) {
	case 0:
		if (pet.IsSpriteInStrongContainer1(token.m_first)) {
			pet.m_goalManager->GetFirstGoal()->m_34 = 5;
			break;
		}
		if (pet.IsSpriteInContainer1(token.m_first))
			token.m_3c = 1;
		else if (pet.m_3300 != token.m_first)
			token.m_3c = 2;
		else
			token.m_3c = 3;
		switch (token.m_3c) {
		case 1:
			token.m_plan.m_index = 0x61;
			break;
		case 2:
			token.m_plan.m_index = pet.IsSpriteBeingHeldByCursor1(token.m_first) && g_ShlGlobals->m_30 ? 0x54 : 0x41;
			token.m_plan.m_28 = 0;
			token.m_plan.m_2c = 0;
			break;
		case 3:
			token.m_plan.m_index = 0x62;
			break;
		}
		break;
	case 3:
		if (token.m_3c < 3) {
			pet.m_goalManager->GetFirstGoal()->m_34 = 0;
			pet.m_goalManager->UpdateGoals();
		} else
			pet.m_goalManager->GetFirstGoal()->m_34 = 5;
		break;
	case 4:
		pet.m_goalManager->GetFirstGoal()->m_34 = 5;
		break;
	}
}

const char *GoalSuckleSprite::c_goalName = "suckleSprite";

GoalSuckleSprite::GoalSuckleSprite() : Goal(20101, c_goalName, true, 'DEF ')
{
	m_19 = true;
	m_forInfant = true;
	m_forNewborn = true;
}

GoalSuckleSprite::GoalSuckleSprite(const GoalSuckleSprite &other) : Goal(other)
{
}

int GoalSuckleSprite::Filter(CharacterSprite &sprite, GoalSearchContext context, EventName event, int &a,
	XTSmartPtr<AlpoSprite *> &first, XTSmartPtr<AlpoSprite *> &second, int &b, int &c, int &d)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	int mood = 0, count = 0, attitude = 0, liking = 0, other = 0, otherCount = 0, bonus = 0;
	double factor = 1.0;
	int score = 0;
	if (!pet.IsAgeRight(m_19, m_forNewborn, m_forInfant) || context != 0 || IsSaverOn() || !g_ShlGlobals->m_30
		|| (first != 0 && (first->GetAdjValue((EAdj)0) == 4 || first->GetAdjValue((EAdj)0) == 5))
		|| event != 0x14 || !first || first == g_EmptySprite || pet.IsSpriteInStrongContainer1(first)
		|| first->GetAdjValue((EAdj)2) != 18 || !pet.IFeelOKAbout(first))
		return 0;
	attitude = first == XTSmartPtr<AlpoSprite *>(g_EmptySprite) ? 0 : pet.GetPersonality()->MatchAttitude(DataValue(100, 100), XTSmartPtr<AlpoSprite *>(first));
	if (!second || second == g_EmptySprite || second != g_CursorSprite || !pet.IFeelOKAbout(second) || pet.IFeelFinickyAbout(second))
		return 0;
	liking = second == XTSmartPtr<AlpoSprite *>(g_EmptySprite) ? 0 : pet.GetPersonality()->MatchAttitude(DataValue(100, 100), XTSmartPtr<AlpoSprite *>(second));
	a = 98;
	bool isYoung = pet.GetPetBiorhythm2(&pet, (PetBiorhythm)8) <= PetzInfo::GetAdultAge();
	bool isFinicky = pet.IFeelFinickyAbout(first);
	bool isShy = pet.GetTraitValue2(&pet, (BehaviorTrait)0) <= 30 && pet.GetTraitValue2(&pet, (BehaviorTrait)2) <= 30
		&& pet.GetTraitValue2(&pet, (BehaviorTrait)1) >= 70;
	DataValue taste;
	pet.GetPersonality()->GetSpriteAttitude(7, taste);
	bool isTasty = taste.HasState(4);
	if (!isYoung && !isShy && !isTasty) {
		if (isFinicky)
			return 0;
		mood += pet.GetPersonality()->MatchAttitude(DataValue(0, 25), 0);
		count++;
		mood += pet.GetPersonality()->MatchAttitude(DataValue(0, 25), 2);
		count++;
		mood += pet.GetPersonality()->MatchAttitude(DataValue(100, 25), 1);
		count++;
	} else {
		bonus = 500;
	}
	score = (count == 0 ? 0 : mood / count) + attitude / 3 + liking / 3 + (otherCount == 0 ? 0 : other / (otherCount * 3));
	score += bonus;
	return (int)(score * factor);
}

void GoalSuckleSprite::Execute(CharacterSprite &, GoalToken &token)
{
	token.m_139 = false;
	switch (token.m_34) {
	case 0:
		token.m_plan.m_index = 0x5f;
		break;
	case 3:
	case 4:
		token.m_34 = 5;
		break;
	}
}

const char *GoalTossSpriteWithPet::c_goalName = "tossSpriteWithPet";

GoalTossSpriteWithPet::GoalTossSpriteWithPet() : Goal(20104, c_goalName, true, 'DEF ')
{
	m_14 = true;
}

GoalTossSpriteWithPet::GoalTossSpriteWithPet(const GoalTossSpriteWithPet &other) : Goal(other)
{
}

int GoalTossSpriteWithPet::Filter(CharacterSprite &sprite, GoalSearchContext context, EventName event, int &a,
	XTSmartPtr<AlpoSprite *> &first, XTSmartPtr<AlpoSprite *> &second, int &b, int &c, int &d)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	int mood = 0, count = 0, attitude = 0, liking = 0, other = 0, otherCount = 0, bonus = 0;
	double factor = 1.0;
	int score = 0;
	if (!pet.IsAgeRight(m_19, m_forNewborn, m_forInfant) || context != 0 || !pet.AmIDoglike() || !g_ShlGlobals->m_30 || !pet.AmIOKToDoStuff()
		|| (first != 0 && (first->GetAdjValue((EAdj)0) == 4 || first->GetAdjValue((EAdj)0) == 5))
		|| !pet.IsThisAPet(second) || pet.AlreadyInvolvedWith(second, event, false))
		return 0;
	EventName offer = (EventName)-1;
	if (event >= 0x18 && event <= 0x25) {
		Goal *goal = SBehaviorRegistry::GetGoal(((PetSprite *)(AlpoSprite *)second)->m_goalManager->GetActiveGoalToken()->m_index);
		if (!goal || GetRegistryIndex() != goal->GetRegistryIndex())
			return 0;
		offer = event;
	} else if (event != -1 && event != 0x13)
		return 0;
	if (first && first != g_EmptySprite) {
		if (pet.IsSpriteInStrongContainer1(first) || first == g_CursorSprite || first->GetAdjValue((EAdj)8) >= 50 || pet.IsThisAPet(first))
			return 0;
		if (first->GetAdjValue((EAdj)25) > 50 && first->GetAdjValue((EAdj)26) > 50)
			factor = 1.5;
	} else {
		first = pet.FindTossToy();
		if (!first)
			return 0;
	}
	RelationshipRange range(1, 0, 2, 0, 0);
	if (!pet.MatchRelationships(second, range, event != offer))
		return 0;
	attitude = second == XTSmartPtr<AlpoSprite *>(g_EmptySprite) ? 0 : pet.GetPersonality()->MatchAttitude(DataValue(100, 100), XTSmartPtr<AlpoSprite *>(second));
	if (event == 0x13) {
		if (!PercentChance(pet.ChanceOfInteractingWithNearbyPet()))
			return 0;
		factor *= 10.0;
		b = 1;
	} else if (event == offer) {
		factor *= 10.0;
		b = 0;
	}
	a = 98;
	mood += pet.GetPersonality()->MatchAttitude(DataValue(100, 50), 5);
	count++;
	score = (count == 0 ? 0 : mood / count) + attitude / 3 + liking / 3 + (otherCount == 0 ? 0 : other / (otherCount * 3));
	score += bonus;
	return (int)(score * factor);
}

void GoalTossSpriteWithPet::Execute(CharacterSprite &sprite, GoalToken &token)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	token.m_139 = true;
	switch (token.m_34) {
	case 0:
		token.m_138 = true;
		if (token.m_28 == 0)
			token.m_3c = 2;
		else {
			if (pet.IsSpriteInStrongContainer1(token.m_first)) {
				token.m_34 = 5;
				break;
			}
			if (pet.IsSpriteInContainer1(token.m_first))
				token.m_3c = 0;
			else if (pet.m_3300 != token.m_first)
				token.m_3c = 1;
			else
				token.m_3c = 2;
		}
		switch (token.m_3c) {
		case 0:
			token.m_plan.m_index = 0x61;
			break;
		case 1:
			token.m_plan.m_index = pet.CanISnagHang() && pet.IsSpriteBeingHeldByCursor1(token.m_first) && g_ShlGlobals->m_30 ? 0x54 : 0x41;
			token.m_plan.m_28 = 0;
			token.m_plan.m_2c = 0;
			break;
		case 2:
			token.m_plan.m_index = 0x63;
			token.m_plan.m_28 = token.m_28;
			break;
		}
		break;
	case 3:
		if (token.m_3c < 2) {
			pet.m_goalManager->GetActiveGoalToken()->m_34 = 0;
			pet.m_goalManager->UpdateGoals();
		} else
			token.m_34 = 5;
		break;
	case 4:
		token.m_34 = 5;
		break;
	}
}

const char *GoalTrainTricks::c_goalName = "trainTricks";

GoalTrainTricks::GoalTrainTricks() : Goal(20105, c_goalName, true, 'DEF ')
{
}

GoalTrainTricks::GoalTrainTricks(const GoalTrainTricks &other) : Goal(other)
{
}

int GoalTrainTricks::Filter(CharacterSprite &, GoalSearchContext, EventName, int &, XTSmartPtr<AlpoSprite *> &,
	XTSmartPtr<AlpoSprite *> &, int &, int &, int &)
{
	return 0;
}

void GoalTrainTricks::Execute(CharacterSprite &sprite, GoalToken &token)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	token.m_139 = true;
	switch (token.m_34) {
	case 0:
		token.m_138 = true;
		switch (token.m_3c) {
		case 0:
			if (token.m_134 == 0) {
				pet.m_internals.m_0020 = 0;
				pet.m_internals.m_trickToDo = -1;
				pet.m_internals.m_0028 = -1;
			}
			token.m_plan.m_index = 0x68;
			token.m_plan.m_28 = token.m_134;
			token.m_134++;
			break;
		case 1:
			token.m_plan.m_28 = token.m_28;
			token.m_plan.m_2c = token.m_2c;
			token.m_plan.m_index = token.m_30;
			token.m_plan.m_30 = 0;
			pet.m_other = 0;
			break;
		case 2:
			token.m_plan.m_index = 0x61;
			token.m_plan.m_first = pet.m_other;
			break;
		case 3:
			token.m_plan.m_index = 0x41;
			token.m_plan.m_first = pet.m_other;
			token.m_plan.m_28 = 0;
			token.m_plan.m_2c = 0;
			break;
		case 4:
			token.m_plan.m_28 = token.m_28;
			token.m_plan.m_2c = token.m_2c;
			token.m_plan.m_index = token.m_30;
			token.m_plan.m_30 = 3;
			token.m_plan.m_first = pet.m_other;
			BannerAble::s_BEvent = g_BannerSprite->m_banners[13];
			break;
		case 5:
			token.m_plan.m_index = 0x36;
			token.m_plan.m_28 = 0x1ff;
			token.m_plan.m_2c = 0;
			token.m_plan.m_30 = 0;
			pet.m_internals.m_0028 = -1;
			token.m_134 = 0;
			BannerAble::s_BEvent = g_BannerSprite->m_banners[11];
			break;
		}
		break;
	case 3:
		if (!pet.IsSpriteBeingHeldBySprite2(token.m_first, token.m_second)) {
			token.m_34 = 5;
			break;
		}
		if (token.m_3c == 0)
			token.m_3c = 1;
		else if (token.m_3c == 1) {
			if (pet.m_petzInfo->m_0008 > 0 && PercentChance(90)) {
				pet.m_petzInfo->m_0008--;
				token.m_3c = 5;
			} else if (token.m_plan.m_30 == 1)
				token.m_3c = 2;
			else if (token.m_plan.m_30 == 2)
				token.m_3c = 3;
			else if (token.m_plan.m_30 == 3)
				token.m_3c = 4;
		} else if (token.m_3c == 2 || token.m_3c == 3)
			token.m_3c = 1;
		else if (token.m_3c == 4)
			token.m_3c = 0;
		else if (token.m_3c == 5)
			token.m_3c = 0;
		pet.m_goalManager->GetActiveGoalToken()->m_34 = 0;
		pet.m_goalManager->UpdateGoals();
		break;
	case 4:
		token.m_34 = 5;
		break;
	}
}

const char *GoalTugOnSprite::c_goalName = "tugOnSprite";

GoalTugOnSprite::GoalTugOnSprite() : Goal(20106, c_goalName, true, 'DEF ')
{
	m_14 = true;
}

GoalTugOnSprite::GoalTugOnSprite(const GoalTugOnSprite &other) : Goal(other)
{
}

int GoalTugOnSprite::Filter(CharacterSprite &sprite, GoalSearchContext context, EventName event, int &a,
	XTSmartPtr<AlpoSprite *> &first, XTSmartPtr<AlpoSprite *> &second, int &b, int &c, int &d)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	int mood = 0, count = 0, attitude = 0, liking = 0, other = 0, otherCount = 0, bonus = 0;
	double factor = 1.0;
	int score = 0;
	// That these conditions stand apart is likely: 34 source lines as recorded, and 45 lines of difference, not 138.
	if (!pet.IsAgeRight(m_19, m_forNewborn, m_forInfant))
		return 0;
	if (context != 0)
		return 0;
	if (!pet.AmIDoglike() || !g_ShlGlobals->m_30 || !pet.AmIOKToDoStuff())
		return 0;
	if (first != 0 && (first->GetAdjValue((EAdj)0) == 4 || first->GetAdjValue((EAdj)0) == 5))
		return 0;
	if (event == 0x13) {
		if (!pet.IsThisAPet(second) || !second->GetIsDogz() || !PercentChance(pet.ChanceOfInteractingWithNearbyPet())
			|| pet.AlreadyInvolvedWith(second, (EventName)0x13, false) || (first && first != g_EmptySprite))
			return 0;
		first = pet.FindTugToy();
		if (!first)
			return 0;
		RelationshipRange range(1, 0, 2, 0, 0);
		PetSprite *partner = (PetSprite *)(AlpoSprite *)second;
		bool adult = pet.AmIAnAdultToYou(partner) || partner->AmIAnAdultToYou(&pet);
		if (!pet.MatchRelationshipRangeCheck(range, adult) || (!adult && !pet.MatchRelationships(second, range, true)))
			return 0;
		mood += pet.GetPersonality()->MatchAttitude(DataValue(100, 100), 1);
		count++;
		mood += pet.GetPersonality()->MatchAttitude(DataValue(100, 100), 0);
		count++;
	} else if (event == 0x14) {
		if (!first || first == g_EmptySprite || pet.IsSpriteInStrongContainer1(first) || first->GetAdjValue((EAdj)2) != 35
			|| second != g_CursorSprite)
			return 0;
		bonus = 500;
		other += pet.GetPersonality()->MatchAttitude(DataValue(100, 50), 0);
		otherCount++;
		other += pet.GetPersonality()->MatchAttitude(DataValue(100, 50), 1);
		otherCount++;
	} else
		return 0;
	if (!pet.IFeelOKAbout(first) || pet.IFeelFinickyAbout(first))
		return 0;
	attitude = first == XTSmartPtr<AlpoSprite *>(g_EmptySprite) ? 0 : pet.GetPersonality()->MatchAttitude(DataValue(100, 100), XTSmartPtr<AlpoSprite *>(first));
	if (!pet.IFeelOKAbout(second) || pet.IFeelFinickyAbout(second))
		return 0;
	liking = second == XTSmartPtr<AlpoSprite *>(g_EmptySprite) ? 0 : pet.GetPersonality()->MatchAttitude(DataValue(100, 100), XTSmartPtr<AlpoSprite *>(second));
	a = 98;
	score = (count == 0 ? 0 : mood / count) + attitude / 3 + liking / 3 + (otherCount == 0 ? 0 : other / (otherCount * 3));
	score += bonus;
	return (int)(score * factor);
}

void GoalTugOnSprite::Execute(CharacterSprite &sprite, GoalToken &token)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	token.m_139 = true;
	switch (token.m_34) {
	case 0: {
		AlpoSprite *holder = pet.GetSpriteHoldingSprite1(token.m_first);
		if (pet.IsSpriteInStrongContainer1(token.m_first)) {
			token.m_34 = 5;
			break;
		}
		if (pet.IsSpriteInContainer1(token.m_first))
			token.m_3c = 0;
		else if (!holder) {
			token.m_3c = 1;
			token.m_28 = 1;
		} else if (holder == &pet) {
			token.m_3c = 2;
			token.m_28 = 1;
		} else {
			token.m_28 = 0;
			token.m_3c = 2;
		}
		switch (token.m_3c) {
		case 0:
			token.m_plan.m_index = 0x61;
			break;
		case 1:
			token.m_plan.m_index = 0x41;
			token.m_plan.m_28 = 1;
			token.m_plan.m_2c = 0;
			break;
		case 2:
			token.m_138 = true;
			token.m_plan.m_index = 0x6b;
			break;
		}
		break;
	}
	case 3:
		if (token.m_3c < 2) {
			pet.m_goalManager->GetActiveGoalToken()->m_34 = 0;
			pet.m_goalManager->UpdateGoals();
		} else
			token.m_34 = 5;
		break;
	case 4:
		if (pet.GetSpriteHoldingSprite1(token.m_first) == g_CursorSprite) {
			pet.m_goalManager->GetActiveGoalToken()->m_34 = 0;
			pet.m_goalManager->UpdateGoals();
		} else
			token.m_34 = 5;
		break;
	}
}

const char *GoalVoiceBringSprite::c_goalName = "voiceBringSprite";

GoalVoiceBringSprite::GoalVoiceBringSprite() : Goal(20107, c_goalName, true, 'DEF ')
{
	m_forInfant = true;
}

GoalVoiceBringSprite::GoalVoiceBringSprite(const GoalVoiceBringSprite &other) : Goal(other)
{
}

int GoalVoiceBringSprite::Filter(CharacterSprite &, GoalSearchContext, EventName, int &, XTSmartPtr<AlpoSprite *> &,
	XTSmartPtr<AlpoSprite *> &, int &, int &, int &)
{
	return 0;
}

void GoalVoiceBringSprite::Execute(CharacterSprite &sprite, GoalToken &token)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	token.m_139 = false;
	switch (token.m_34) {
	case 0:
		if (pet.IsSpriteInStrongContainer1(token.m_first) && token.m_3c > 0) {
			token.m_34 = 5;
			break;
		}
		if (token.m_3c == 0) {
			if (PercentChance(pet.MapTraitToRange((BehaviorTrait)10, 10, 60))) {
				pet.DetachSprites(rand2(5, 10), 0x29a);
				token.m_3c++;
			}
		} else if (pet.IsSpriteInContainer1(token.m_first))
			token.m_3c = 1;
		else
			token.m_3c = pet.m_3300 == token.m_first ? 3 : 2;
		switch (token.m_3c) {
		case 0:
			pet.DetachSprites(rand2(5, 10), 0x29a);
			token.m_plan.m_index = 0x48;
			token.m_plan.m_28 = 0x192;
			token.m_plan.m_2c = token.m_2c;
			break;
		case 1:
			pet.LookAtSprite1(token.m_first);
			token.m_plan.m_index = 0x61;
			break;
		case 2:
			token.m_plan.m_index = pet.CanISnagHang() && pet.IsSpriteBeingHeldByCursor1(token.m_first) && g_ShlGlobals->m_30 ? 0x54 : 0x41;
			token.m_plan.m_28 = 0;
			token.m_plan.m_2c = 0;
			break;
		case 3:
			token.m_plan.m_index = 6;
			break;
		}
		break;
	case 3:
		if (token.m_3c < 3) {
			pet.m_goalManager->GetActiveGoalToken()->m_34 = 0;
			pet.m_goalManager->UpdateGoals();
		} else
			token.m_34 = 5;
		break;
	case 4:
		token.m_34 = 5;
		break;
	}
}

const char *GoalWatchClouds::c_goalName = "watchClouds";

GoalWatchClouds::GoalWatchClouds() : Goal(20108, c_goalName, true, 'DEF ')
{
	m_forInfant = true;
}

GoalWatchClouds::GoalWatchClouds(const GoalWatchClouds &other) : Goal(other)
{
}

int GoalWatchClouds::Filter(CharacterSprite &sprite, GoalSearchContext context, EventName event, int &a,
	XTSmartPtr<AlpoSprite *> &first, XTSmartPtr<AlpoSprite *> &second, int &b, int &c, int &d)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	int mood = 0, count = 0, attitude = 0, liking = 0, other = 0, otherCount = 0, bonus = 0;
	double factor = 1.0;
	int score = 0;
	if (!pet.IsAgeRight(m_19, m_forNewborn, m_forInfant) || (context != 3 && context != 2))
		return 0;
	if (!pet.AmIOKToDoStuff())
		return 0;
	if (first != 0) {
		if (first->GetAdjValue((EAdj)0) == 4 || first->GetAdjValue((EAdj)0) == 5)
			return 0;
	}
	if (first && first != g_EmptySprite)
		return 0;
	int regions = g_Oberon.m_0004->GetAdjRegion((EAreaAdj)6).GetN();
	if (regions == 0)
		return 0;
	first = XTSmartPtr<AlpoSprite *>(g_EmptySprite);
	if (second == 0 || second == g_EmptySprite)
		second = XTSmartPtr<AlpoSprite *>(g_EmptySprite);
	else
		return 0;
	a = 98;
	mood += pet.GetPersonality()->MatchAttitude(DataValue(0, 150), 0);
	count++;
	if (context == 3)
		factor = 3.0;
	other += pet.GetPersonality()->MatchAttitude(DataValue(100, 75), 10);
	otherCount++;
	score = (count == 0 ? 0 : mood / count) + attitude / 3 + liking / 3 + (otherCount == 0 ? 0 : other / (otherCount * 3));
	score += bonus;
	return (int)(score * factor);
}

void GoalWatchClouds::Execute(CharacterSprite &, GoalToken &token)
{
	token.m_139 = true;
	switch (token.m_34) {
	case 0:
		token.m_138 = true;
		token.m_plan.m_index = 0x6d;
		break;
	case 3:
	case 4:
		token.m_34 = 5;
		break;
	}
}

const char *GoalWatchObject::c_goalName = "watchObject";

GoalWatchObject::GoalWatchObject() : Goal(20109, c_goalName, true, 'DEF ')
{
	m_forInfant = true;
}

GoalWatchObject::GoalWatchObject(const GoalWatchObject &other) : Goal(other)
{
}

int GoalWatchObject::Filter(CharacterSprite &sprite, GoalSearchContext context, EventName event, int &a,
	XTSmartPtr<AlpoSprite *> &first, XTSmartPtr<AlpoSprite *> &second, int &b, int &c, int &d)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	int mood = 0, count = 0, attitude = 0, liking = 0, other = 0, otherCount = 0, bonus = 0;
	double factor = 1.0;
	int score = 0;
	if ((context != 0 && context != 3) || !pet.AmIOKToDoStuff()
		|| (first != 0 && (first->GetAdjValue((EAdj)0) == 4 || first->GetAdjValue((EAdj)0) == 5))
		|| pet.m_goalManager->GetCurrentGoalOf(pet.m_goalManager->GetActiveGoalToken()->m_index, 0, 0, 0)
		|| (event != 0x13 && event != 0x15))
		return 0;
	if (first && first != g_EmptySprite) {
		if ((pet.IsSpriteInStrongContainer1(first) && !first->GetRooted()) || first->GetAdjValue((EAdj)28) < 50
			|| first->GetAdjValue((EAdj)8) == 100)
			return 0;
	} else {
		pfvector<AlpoSprite *, const char *> toys;
		int n = GetAlpoList(*g_Oberon.m_0004, toys, AdjMatch((EAdj)2, eTestEqual, 21), 0);
		if (!n)
			return 0;
		first = XTSmartPtr<AlpoSprite *>(toys[(rand() >> 2) % n]);
		if (!first)
			return 0;
		if (!pet.IsSpriteAboveHorizon1(first))
			return 0;
	}
	if (first->GetRooted() && pet.m_goalManager->DidGoalMinutes(m_registryIndex, 3) && PercentChance(95))
		return 0;
	if (!pet.IFeelOKAbout(first) || pet.IFeelFinickyAbout(first))
		return 0;
	attitude = first == XTSmartPtr<AlpoSprite *>(g_EmptySprite) ? 0 : pet.GetPersonality()->MatchAttitude(DataValue(100, 100), XTSmartPtr<AlpoSprite *>(first));
	if (second && second != g_EmptySprite && second != g_CursorSprite)
		return 0;
	second = XTSmartPtr<AlpoSprite *>(g_EmptySprite);
	a = 75;
	DataValue adjective;
	pet.GetPersonality()->GetSpriteAttitude(28, adjective);
	bonus += adjective.GetValue() + first->GetAdjValue((EAdj)28);
	other += pet.GetPersonality()->MatchAttitude(DataValue(100, 75), 7);
	otherCount++;
	score = (count == 0 ? 0 : mood / count) + attitude / 3 + liking / 3 + (otherCount == 0 ? 0 : other / (otherCount * 3));
	score += bonus;
	return (int)(score * factor);
}

void GoalWatchObject::Execute(CharacterSprite &sprite, GoalToken &token)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	token.m_139 = true;
	switch (token.m_34) {
	case 0:
		token.m_138 = true;
		switch (token.m_3c) {
		case 0:
			token.m_plan.m_index = 0x23;
			token.m_plan.m_first = token.m_first;
			token.m_plan.m_28 = 0;
			token.m_plan.m_2c = pet.m_internals.m_0000 * 2;
			token.m_plan.m_30 = 1;
			return;
		case 1:
			pet.LookAtSprite1(token.m_first);
			token.m_plan.m_index = 0x36;
			token.m_plan.m_28 = 0x1ce;
			token.m_plan.m_2c = 1;
			token.m_plan.m_30 = 0;
			return;
		}
	case 3:
		if (token.m_3c == 0) {
			token.m_3c = 1;
			pet.m_goalManager->GetFirstGoal()->m_34 = 0;
			pet.m_goalManager->UpdateGoals();
		} else
			token.m_34 = 5;
		break;
	case 4:
		token.m_34 = 5;
		break;
	}
}

const char *GoalWrestlePet::c_goalName = "wrestlePet";

GoalWrestlePet::GoalWrestlePet() : Goal(20110, c_goalName, true, 'DEF ')
{
	m_14 = true;
	m_08 = 1;
}

GoalWrestlePet::GoalWrestlePet(const GoalWrestlePet &other) : Goal(other)
{
}

int GoalWrestlePet::Filter(CharacterSprite &sprite, GoalSearchContext context, EventName event, int &a,
	XTSmartPtr<AlpoSprite *> &first, XTSmartPtr<AlpoSprite *> &second, int &b, int &c, int &d)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	if (!pet.IsAgeRight(m_19, m_forNewborn, m_forInfant))
		return 0;
	if (event >= 0x18 && event <= 0x25)
		return 0;
	b = 1;
	return pet.FilterByRelationship(m_registryIndex, sprite, context, event, a, first, second, b, c, d, RelationshipRange(0, 0, 1, 0, 0), (EventName)-1);
}

void GoalWrestlePet::Execute(CharacterSprite &sprite, GoalToken &token)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	token.m_139 = false;
	switch (token.m_34) {
	case 0:
		token.m_138 = true;
		if (token.m_28 == 0 && token.m_2c != 0 && token.m_3c == 0)
			token.m_3c = 1;
		switch (token.m_3c) {
		case 0: {
			token.m_plan.m_index = 3;
			if (!pet.IsThisAPet(token.m_second) || token.m_second == &pet) {
				token.m_34 = 5;
				break;
			}
			GoalToken *active = ((PetSprite *)(AlpoSprite *)token.m_second)->m_goalManager->GetActiveGoalToken();
			if (active && active->m_index == 0x6c && active->m_28 == token.m_28) {
				token.m_34 = 5;
				break;
			}
			token.m_plan.m_28 = token.m_28;
			token.m_plan.m_2c = token.m_2c;
			break;
		}
		case 1:
			token.m_plan.m_index = 0x6e;
			token.m_plan.m_28 = token.m_28;
			break;
		}
		break;
	case 3:
		if (token.m_3c != 0 || token.m_plan.m_2c == 0) {
			token.m_34 = 5;
			break;
		}
		pet.m_goalManager->GetActiveGoalToken()->m_34 = 0;
		token.m_3c = 1;
		pet.m_goalManager->UpdateGoals();
		break;
	case 4:
		token.m_34 = 5;
		break;
	}
}

// Two pets act in turn, face to face: the first step sets the scene, the second plays it.
void PetSprite::StandardFaceToFaceGoalLogic(GoalToken &token, UAction mine, UAction theirs, int distance)
{
	switch (token.m_34) {
	case 0:
		switch (token.m_3c) {
		case 0:
			DetachSprites(-1, 0x29a);
			SetupFaceToFaceMaltoscript(token, distance, (EventName)0x1a, 0x33);
			break;
		case 1:
			StartFaceToFaceMaltoscript(token, mine, theirs);
			break;
		}
		break;
	case 3:
		if (token.m_3c == 0) {
			m_goalManager->GetActiveGoalToken()->m_34 = 0;
			token.m_3c = 1;
			m_goalManager->UpdateGoals();
		} else
			token.m_34 = 5;
		break;
	case 4:
		token.m_34 = 5;
		break;
	}
}

void PetSprite::SetupFaceToFaceMaltoscript(GoalToken &token, int distance, EventName event, int time)
{
	token.m_plan.m_index = 0x1f;
	GoalToken *active = ((PetSprite *)(AlpoSprite *)token.m_second)->m_goalManager->GetActiveGoalToken();
	if (active->m_index == token.m_index && active->m_28 != 0) {
		token.m_28 = 0;
		token.m_30 = -1;
	}
	token.m_plan.m_28 = token.m_28;
	token.m_plan.m_2c = time;
	if (token.m_28 != 0) {
		token.m_plan.m_30 = distance;
		((PetSprite *)(AlpoSprite *)token.m_second)->PushEvent(event, g_EmptySprite, this);
	}
}

void PetSprite::StartFaceToFaceMaltoscript(GoalToken &token, UAction mine, UAction theirs)
{
	if (!GetPersonality()->DoIKnowOfSprite(token.m_second))
		SetFreshPetAffinity((PetSprite *)(AlpoSprite *)token.m_second);
	AffinityDescriptor affinity;
	if (!GetPersonality()->GetAffinity(token.m_second->m_loadInfo.m_guid, affinity))
		SetFreshPetAffinity((PetSprite *)(AlpoSprite *)token.m_second);
	token.m_plan.m_index = 0x33;
	if (token.m_28 != 0) {
		token.m_plan.m_28 = mine;
		token.m_plan.m_2c = theirs;
	} else {
		GoalToken *active = ((PetSprite *)(AlpoSprite *)token.m_second)->m_goalManager->GetActiveGoalToken();
		token.m_plan.m_28 = active->m_plan.m_28;
		token.m_plan.m_2c = active->m_plan.m_2c;
	}
	token.m_plan.m_30 = 0;
	token.m_138 = true;
}

// The common Filter of the goals that two pets share.
int PetSprite::MCIFilter(int index, CharacterSprite &sprite, GoalSearchContext context, EventName event, int &a,
	XTSmartPtr<AlpoSprite *> &first, XTSmartPtr<AlpoSprite *> &second, int &b, int &c, int &d, RelationshipRange range, EventName offer)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	int mood = 0, count = 0, attitude = 0, liking = 0, other = 0, otherCount = 0, bonus = 0;
	double factor = 1.0;
	int score = 0;
	if (context != 0 || !g_ShlGlobals->m_30 || !pet.AmIOKToDoStuff()
		|| (first != 0 && (first->GetAdjValue((EAdj)0) == 4 || first->GetAdjValue((EAdj)0) == 5))
		|| !pet.IsThisAPet(second) || AlreadyInvolvedWith(second, event, false))
		return 0;
	PetSprite *partner = (PetSprite *)(AlpoSprite *)second;
	bool adult = pet.AmIAnAdultToYou(partner) || partner->AmIAnAdultToYou(&pet);
	if (range.m_20 != 1) {
		if (adult) {
			if (range.m_20 == 0)
				return 0;
		} else if (range.m_20 == 2)
			return 0;
	}
	if (offer == -1 && event >= 0x18 && event <= 0x25) {
		Goal *goal = SBehaviorRegistry::GetGoal(((PetSprite *)(AlpoSprite *)second)->m_goalManager->GetActiveGoalToken()->m_index);
		if (!goal || index != goal->GetRegistryIndex())
			return 0;
		offer = event;
	} else if (event != offer && event != 0x13)
		return 0;
	if (first && first != g_EmptySprite)
		return 0;
	first = XTSmartPtr<AlpoSprite *>(g_EmptySprite);
	if (!adult && !pet.MatchRelationships(second, range, event != offer))
		return 0;
	attitude = second == XTSmartPtr<AlpoSprite *>(g_EmptySprite) ? 0
		: pet.GetPersonality()->MatchAttitude(DataValue(range.m_low.m_8 >= 1 ? 100 : 0, 100), XTSmartPtr<AlpoSprite *>(second));
	if (event == 0x13) {
		if (!percentChance(pet.ChanceOfInteractingWithNearbyPet()))
			return 0;
		factor = 10.0;
		b = 1;
	} else if (event == offer) {
		factor = 10.0;
		b = 0;
	}
	a = 98;
	mood += pet.GetPersonality()->MatchAttitude(DataValue(100, 100), 2);
	count++;
	score = (count == 0 ? 0 : mood / count) + attitude / 3 + liking / 3 + (otherCount == 0 ? 0 : other / (otherCount * 3));
	score += bonus;
	return (int)(score * factor);
}

bool PetSprite::MatchRelationships(XTSmartPtr<AlpoSprite *> &sprite, RelationshipRange range, bool isStrict)
{
	if (range.m_low.m_8 == -1)
		return true;
	RelationshipType mine, theirs;
	GetSpriteRelationship(sprite, mine, false);
	((PetSprite *)(AlpoSprite *)sprite)->GetSpriteRelationship(this, theirs, false);
	if (range.m_low.m_8 >= 1) {
		if (!IFeelOKAbout(sprite) || IFeelFinickyAbout(sprite))
			return false;
		if (mine.m_8 < range.m_low.m_8 || mine.m_8 > range.m_high.m_8 || theirs.m_8 < range.m_low.m_8 || theirs.m_8 > range.m_high.m_8)
			return false;
		if (range.m_low.m_8 >= 2) {
			if (mine.m_c < range.m_low.m_c || mine.m_c > range.m_high.m_c || theirs.m_c < range.m_low.m_c || theirs.m_c > range.m_high.m_c)
				return false;
		}
	} else if (isStrict) {
		if (mine.m_8 < range.m_low.m_8 || mine.m_8 > range.m_high.m_8)
			return false;
	}
	return true;
}

bool PetSprite::MatchRelationshipRangeCheck(RelationshipRange range, bool isAdult)
{
	if (range.m_20 == 1)
		return true;
	if (isAdult) {
		if (range.m_20 == 0)
			return false;
	} else if (range.m_20 == 2)
		return false;
	return true;
}
