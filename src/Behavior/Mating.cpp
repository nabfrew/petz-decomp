// Two pets that have a child, and what makes them come to it. The name of the file is guessed.
#include "PetzCommon.h"
#include <stdlib.h>
#include "XStruct.h"
#include "Sprites.h"
#include "Affinity.h"
#include "ShlGlobals.h"
#include "Oberon.h"
#include "Area.h"
#include "GoalManager.h"
#include "States.h"
#include "Personality.h"
#include "CursorSprite.h"
#include "DxSound.h"
#include "Sprite_Hart.h"
#include "VeterinaryInfo.h"
#include "XBrain.h"

// To go when PetzInfo.h and ShlGlobals.h declare these fields as XTimestamp: that they are is proven, without the
// object in between neither GetFreeLoveMode nor ModifyCourtshipStage matches.
#define AsTimestamp(T) (*(const XTimestamp *)&(T))

StateConceive::StateConceive() : State(0x48, 'DEF ')
{
}

StateConceive::StateConceive(const StateConceive &other) : State(other)
{
}

void StateConceive::Execute(CharacterSprite &sprite, bool isNew, bool isLeaving)
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	if (isNew) {
		pet.m_internals.m_001c = 0;
		pet.m_4b7c = false;
		pet.m_4b78 = 0;
		if (pet.m_action)
			pet.PushUAction(pet.m_action);
		if (pet.m_4ba0) {
			if (PetSprite::Mate(pet, *(PetSprite *)(AlpoSprite *)pet.m_second)) {
				dprintf("************************************");
				dprintf("****  CONCEPTION HAPPENS HERE  *****");
				dprintf("************************************");
				PetSprite &mate = *(PetSprite *)(AlpoSprite *)pet.m_second;
				pet.m_petzInfo->m_biorhythms[0].Decrement(20);
				mate.m_petzInfo->m_biorhythms[0].Decrement(20);
				g_CursorSprite->PlaySoundIndex(3, false, 100, 0, 0);
				char mateName[256], name[256], kind[256];
				strcpy(name, pet.m_petzInfo->m_5bba4->m_name);
				strcpy(mateName, ((PetSprite *)(AlpoSprite *)pet.m_second)->m_petzInfo->m_5bba4->m_name);
				if (pet.GetIsDogz())
					strcpy(kind, "puppy");
				else
					strcpy(kind, "kitten");
				XTPoint<int> here = pet.GetSpriteLocation1(&pet);
				XTPoint<int> there = mate.GetSpriteLocation1(&mate);
				pet.m_4b80.x = (here.x + there.x) / 2;
				pet.m_4b80.y = (here.y + there.y) / 2;
				mate.m_4b80.x = pet.m_4b80.x + rand2(-10, 10);
				mate.m_4b80.y = pet.m_4b80.y + rand2(-10, 10);
				XTRect<int, long> screen = g_ShlGlobals->m_screen;
				if (pet.m_4b80.y + 150 > screen.bottom)
					pet.m_4b80.y = (screen.top + screen.bottom) / 2;
				if (pet.m_petzInfo->m_5bba0)
					g_Hart->Start(pet.m_4b80, name, mateName, kind);
				else
					g_Hart->Start(pet.m_4b80, mateName, name, kind);
			}
		}
	}
	if (isLeaving) {
		pet.m_recentFlags.m_0c = true;
		pet.ResetStack((ResetType)2, 5);
		pet.PushUAction((UAction)4);
		return;
	}
	if (pet.m_internals.m_001c == 7) {
		pet.m_recentFlags.m_0c = false;
		((PetSprite *)(AlpoSprite *)pet.m_second)->m_recentFlags.m_0c = false;
		pet.SetDrawPoint(pet.m_4b80);
	}
	if (pet.m_4ba0 && g_Hart && (Area *)g_Oberon.m_0004 != GetHostArea(*g_Hart))
		pet.m_goalManager->SetPlanStepStatus((PlanStatus)3);
	pet.m_internals.m_001c++;
}

bool PetSprite::AmILoyalToSomeoneElse(PetSprite *pet)
{
	int loyalty = GetTraitValue2(this, (BehaviorTrait)19);
	if (!loyalty)
		return false;
	if (!m_petzInfo->m_5bbcc.GetSize())
		return false;
	HistoryType last = m_petzInfo->m_5bbcc[m_petzInfo->m_5bbcc.GetSize() - 1];
	if (pet->m_loadInfo.m_guid == last.m_id)
		return false;
	if (loyalty == 100)
		return true;
	XTimestamp now;
	return now.DaysSince(last.m_time) < loyalty;
}

bool PetSprite::AmIFertile()
{
	int fertility = GetTraitValue2(this, (BehaviorTrait)18);
	if (!fertility || m_petzInfo->m_5bba1)
		return false;
	if (fertility == 100)
		return true;
	return m_petzInfo->m_5bbd8.GetSize() < fertility;
}

bool PetSprite::AreWeDestinedToBeInLove(PetSprite *pet)
{
	int mine = GetTraitValue2(this, (BehaviorTrait)17);
	int yours = GetTraitValue2(pet, (BehaviorTrait)17);
	int destiny = max(mine, yours);
	if (!destiny)
		return false;
	int myNumber = m_petzInfo->m_5bbbc;
	int yourNumber = pet->m_petzInfo->m_5bbbc;
	for (int i = 0; i < destiny; i++) {
		int divisor = max(1, i * 10);
		if (myNumber / divisor % 10 / 3 == yourNumber / divisor % 10 / 3)
			return true;
	}
	return false;
}

bool PetSprite::GetFreeLoveMode(PetSprite *pet)
{
	int conceptions = g_ShlGlobals->m_conceptions;
	if (conceptions < 2)
		return true;
	if (conceptions < 4) {
		XTimestamp now;
		return now.DaysSince(AsTimestamp(g_ShlGlobals->m_firstLaunched)) > (conceptions - 1) * 5 ? true : false;
	}
	return false;
}

int PetSprite::GetMyCompatibilityWithYou(PetSprite *pet)
{
	return 100;
}

int PetSprite::GetOurCombinedCompatibility(PetSprite *pet)
{
	int mine = GetMyCompatibilityWithYou(pet);
	int yours = pet->GetMyCompatibilityWithYou(this);
	if (mine < 25 || yours < 25)
		return 0;
	return (mine + yours) / 2;
}

bool PetSprite::MutualHorniness(PetSprite *pet)
{
	int mine = GetPetBiorhythm2(this, (PetBiorhythm)6);
	int yours = GetPetBiorhythm2(pet, (PetBiorhythm)6);
	if (mine <= 20 && yours <= 20)
		return false;
	return percentChance(min(100, mine + yours));
}

bool PetSprite::AmIYourFather(PetSprite *pet)
{
	if (!pet || !IsThisAPet(pet))
		return false;
	AncestryInfo *father = pet->m_petzInfo->m_5bba4->m_father;
	return father && m_loadInfo.m_guid == father->m_id;
}

bool PetSprite::AmIYourMother(PetSprite *pet)
{
	if (!pet || !IsThisAPet(pet))
		return false;
	AncestryInfo *mother = pet->m_petzInfo->m_5bba4->m_mother;
	return mother && m_loadInfo.m_guid == mother->m_id;
}

bool PetSprite::AmIYourSibling(PetSprite *pet)
{
	if (!pet || !IsThisAPet(pet))
		return false;
	AncestryInfo *father = m_petzInfo->m_5bba4->m_father;
	AncestryInfo *mother = m_petzInfo->m_5bba4->m_mother;
	AncestryInfo *yourFather = pet->m_petzInfo->m_5bba4->m_father;
	AncestryInfo *yourMother = pet->m_petzInfo->m_5bba4->m_mother;
	if (father && yourFather && father == yourFather)
		return true;
	if (mother && yourMother && mother == yourMother)
		return true;
	return false;
}

bool PetSprite::AreWeIncestuous(PetSprite *pet)
{
	if (!pet || !IsThisAPet(pet))
		return false;
	return AmIYourSibling(pet) || AmIYourFather(pet) || AmIYourMother(pet) || pet->AmIYourFather(this) || pet->AmIYourMother(this);
}

bool PetSprite::AreEitherOfUsParents(PetSprite *pet)
{
	return m_petzInfo->m_5bb8c || pet->m_petzInfo->m_5bb8c || m_internals.m_dependentID != -1 || pet->m_internals.m_dependentID != -1;
}

int PetSprite::GetCourtshipRate(PetSprite *pet)
{
	int rate = 1;
	if (GetFreeLoveMode(pet))
		return 1;
	if (AreWeDestinedToBeInLove(pet))
		return 1;
	int mine = GetPetBiorhythm2(this, (PetBiorhythm)6);
	int yours = GetPetBiorhythm2(pet, (PetBiorhythm)6);
	if (mine > 50 && yours > 50)
		return 1;
	int compatibility = GetOurCombinedCompatibility(pet);
	int minutes = 30 - g_Oberon.m_0004->GetLoveMood() / 10 - compatibility / 10;
	if (MutualHorniness(pet))
		minutes -= 15;
	return max(minutes, rate);
}

void PetSprite::ModifyCourtshipStage(PetSprite *pet, bool isForward)
{
	if (!isForward) {
		XTimestamp now;
		if (now.MinutesSince(AsTimestamp(m_petzInfo->m_5bbc4)) <= 20)
			return;
		RelationshipType mine, yours;
		GetSpriteRelationship(pet, mine, false);
		if (!mine.m_4)
			return;
		pet->GetSpriteRelationship(this, yours, false);
		if (!yours.m_4)
			return;
		AffinityDescriptor affinity;
		if (!GetPersonality()->GetAffinity(pet->m_loadInfo.m_guid, affinity))
			SetFreshPetAffinity(pet);
		m_petzInfo->m_5bbc4 = XTimestamp().m_time;
		pet->m_petzInfo->m_5bbc4 = XTimestamp().m_time;
		bool isParent = AreEitherOfUsParents(pet);
		AffinityDescriptor next;
		next.m_type = eAffinityPositive;
		if (mine.m_c == 3)
			next.m_modifier = eAffinitySecondBase;
		else if (mine.m_c == 2)
			next.m_modifier = eAffinityFirstBase;
		else if (isParent)
			next.m_modifier = eAffinityFirstBase;
		else if (mine.m_c == 1)
			next.m_modifier = eAffinityNone;
		else {
			GetPersonality()->ResetAffinity(pet->m_loadInfo.m_guid, next);
			pet->GetPersonality()->ResetAffinity(m_loadInfo.m_guid, next);
			return;
		}
		GetPersonality()->SetTemporaryAffinity(pet->m_loadInfo.m_guid, next);
		pet->GetPersonality()->SetTemporaryAffinity(m_loadInfo.m_guid, next);
	} else {
		RelationshipType mine, yours;
		GetSpriteRelationship(pet, mine, false);
		if (!mine.m_4)
			return;
		pet->GetSpriteRelationship(this, yours, false);
		if (!yours.m_4)
			return;
		AffinityDescriptor affinity;
		if (!GetPersonality()->GetAffinity(pet->m_loadInfo.m_guid, affinity))
			SetFreshPetAffinity(pet);
		bool isSameKind = GetAdjValue((EAdj)1) == pet->GetAdjValue((EAdj)1);
		bool isFemale = m_petzInfo->m_5bba0;
		bool isOtherSex = isFemale != pet->m_petzInfo->m_5bba0;
		bool isOldEnough = GetIsAtBreedableAge() && pet->GetIsAtBreedableAge();
		bool isLoyal = AmILoyalToSomeoneElse(pet) || pet->AmILoyalToSomeoneElse(this);
		bool isFertile = AmIFertile() && pet->AmIFertile();
		bool isDestined = AreWeDestinedToBeInLove(pet);
		bool isFreeLove = GetFreeLoveMode(pet);
		bool isCompatible = GetOurCombinedCompatibility(pet) > 0;
		bool isHorny = MutualHorniness(pet);
		bool isParent = AreEitherOfUsParents(pet);
		bool isIncest = AreWeIncestuous(pet);
		if (isSameKind && isOtherSex && isOldEnough && !isLoyal && isFertile && !isParent
			&& (isDestined && !isIncest || isCompatible && isHorny || isFreeLove && !isIncest)) {
			XTimestamp now;
			if (now.MinutesSince(m_petzInfo->m_5bbc0) >= GetCourtshipRate(pet)) {
				m_petzInfo->m_5bbc0 = XTimestamp().m_time;
				pet->m_petzInfo->m_5bbc0 = XTimestamp().m_time;
				AffinityDescriptor next;
				next.m_type = eAffinityPositive;
				if (mine.m_8 != 2)
					next.m_modifier = eAffinityNone;
				else if (mine.m_c == 0)
					next.m_modifier = eAffinityFirstBase;
				else if (mine.m_c == 1)
					next.m_modifier = eAffinitySecondBase;
				else
					next.m_modifier = mine.m_c == 2 ? eAffinityThirdBase : eAffinityHomeRun;
				GetPersonality()->SetTemporaryAffinity(pet->m_loadInfo.m_guid, next);
				pet->GetPersonality()->SetTemporaryAffinity(m_loadInfo.m_guid, next);
				SetPetBiorhythm3(this, (PetBiorhythm)0, 80);
				SetPetBiorhythm3(this, (PetBiorhythm)1, 80);
				SetPetBiorhythm3(pet, (PetBiorhythm)0, 80);
				SetPetBiorhythm3(pet, (PetBiorhythm)1, 80);
			}
		}
	}
}

long PetSprite::ComputeMatchmakerID()
{
	int id = m_petzInfo->m_5bbbc;
	if (id >= 1000000)
		id %= 1000000;
	bool isCat = GetAdjValue((EAdj)1) == 1;
	id += ((GetIsAtBreedableAge() ? 1 : 0) * 10 + (isCat ? 1 : 0)) * 1000000;
	id += (AmILoyalToSomeoneElse(this) ? 1 : 0) * 100000000;
	id += (AmIFertile() && !m_petzInfo->m_5bb8c ? 1 : 0) * 1000000000;
	return id;
}
