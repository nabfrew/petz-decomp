// How a pet stands with the sprites it meets. The name of the file is guessed.
#include "PetzCommon.h"
#include "XStruct.h"
#include "Sprites.h"
#include "Affinity.h"
#include "ShlGlobals.h"
#include "PetSprite.h"
#include "Personality.h"
#include "Oberon.h"
#include "Area.h"

static inline AffinityType GetType(const AffinityDescriptor &affinity) { return affinity.m_type; }
static inline AffinityModifier GetModifier(const AffinityDescriptor &affinity) { return affinity.m_modifier; }

void PetSprite::GetSpriteRelationship(AlpoSprite *sprite, RelationshipType &relation, bool isQuiet)
{
	relation.m_4 = m_personality->DoIKnowOfSprite(sprite);
	if (relation.m_4 && !IsSaverOn()) {
		relation.m_0 = m_personality->GetAttitudeTowardsSprite(sprite);
		if (IsThisAPet(sprite)) {
			AffinityDescriptor affinity;
			GetPersonality()->GetAffinity(sprite->m_loadInfo.m_guid, affinity);
			relation.m_8 = GetType(affinity);
			relation.m_c = GetModifier(affinity);
		} else {
			relation.m_8 = eAffinityNeutral;
			relation.m_c = eAffinityNone;
		}
	} else {
		relation.m_0 = 50;
		relation.m_8 = eAffinityNeutral;
		relation.m_c = eAffinityNone;
		if (!isQuiet && !IsThisAPet(sprite) && !IsThisATrainableTreat(sprite) && !IsSaverOn() && sprite->GetAdjValue((EAdj)2) != 12 && percentChance(MapTraitToRange((BehaviorTrait)3, 50, 10)))
			PushEvent((EventName)22, sprite, g_EmptySprite);
	}
}

// A pet that is met for the first time is liked or disliked by chance; its own kind is easier to like.
void PetSprite::SetFreshPetAffinity(PetSprite *pet)
{
	AffinityDescriptor affinity;
	if (pet != this) {
		affinity.m_type = eAffinityNeutral;
		affinity.m_modifier = eAffinityNone;
		int chance = rand2(1, 16);
		if (pet->GetAdjValue((EAdj)1) == GetAdjValue((EAdj)1)) {
			if (chance <= 8)
				affinity.m_type = eAffinityNeutral;
			else
				affinity.m_type = chance <= 13 ? eAffinityPositive : eAffinityNegative;
		} else if (AmICatlike()) {
			if (chance <= 6)
				affinity.m_type = eAffinityNeutral;
			else
				affinity.m_type = chance <= 9 ? eAffinityPositive : eAffinityNegative;
		} else {
			if (chance <= 6)
				affinity.m_type = eAffinityNeutral;
			else
				affinity.m_type = chance <= 9 ? eAffinityPositive : eAffinityNegative;
		}
	} else {
		affinity.m_modifier = eAffinityNone;
		affinity.m_type = eAffinityNeutral;
	}
	GetPersonality()->LearnAboutSprite((AlpoSprite *)pet);
	GetPersonality()->SetAffinity(pet->m_loadInfo.m_guid, affinity);
}

AlpoSprite *PetSprite::GetFavoriteToy()
{
	AlpoSprite *favorite = m_personality->GetFavoriteSprite((EType)6);
	pfvector<XTSmartPtr<AlpoSprite *>, const char *> toys;
	int count = GetAllToys(true, 0, toys, true, false);
	for (int i = 0; i < count; i++)
		if (toys[i] == favorite)
			return favorite;
	return 0;
}

bool PetSprite::AmINeverAfraid()
{
	return GetTraitValue2(this, (BehaviorTrait)3) == 100;
}

void PetSprite::PrintRelationships()
{
}

void PetSprite::PrintPhenotype()
{
}
