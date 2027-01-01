// The sounds a pet makes. The name of the file is guessed.
#include "PetzCommon.h"
#include <stdlib.h>
#include "XStruct.h"
#include "Sprites.h"
#include "Affinity.h"
#include "ShlGlobals.h"
#include "Personality.h"
#include "EmotionToken.h"
#include "EmotionManager.h"

// Says something that fits how the pet feels, and how it feels about the other one.
void PetSprite::MakeVocalSound(AlpoSprite *sprite)
{
	int ball = m_3310;
	if (ball == MapFromUBall((UBall)3) || m_internals.m_carrying)
		return;
	int e6 = m_emotionManager->GetEmotionValueTowardsSprite(6, sprite);
	int e1 = m_emotionManager->GetEmotionValueTowardsSprite(1, sprite);
	int e2 = m_emotionManager->GetEmotionValueTowardsSprite(2, sprite);
	int e8 = m_emotionManager->GetEmotionValueTowardsSprite(8, sprite);
	int e4 = m_emotionManager->GetEmotionValueTowardsSprite(4, sprite);
	int isFriend = 0;
	int isAfraid = 0;
	int isEnemy = 0;
	int relationship = 50;
	int energy = GetPetBiorhythm2(this, (PetBiorhythm)0);
	if (sprite) {
		if (sprite->GetIsPetz()) {
			if (!AmIAnAdultToYou(sprite) && !AmIAChildToYou(sprite)) {
				AffinityDescriptor affinity;
				GetPersonality()->GetAffinity(sprite->m_loadInfo.m_guid, affinity);
				if (affinity.m_type == eAffinityPositive)
					isFriend = 1;
				else if (affinity.m_type == eAffinityNegative) {
					if (affinity.m_modifier == eAffinityTerrified)
						isAfraid = 1;
					else
						isEnemy = 1;
				}
			}
		} else {
			RelationshipType type;
			GetSpriteRelationship(sprite, type, false);
			relationship = type.m_0;
		}
	}
	int tired = MapTraitToRange((BehaviorTrait)0, 40, 20);
	if (GetTraitValue2(this, (BehaviorTrait)10) == 0 && GetTraitValue2(this, (BehaviorTrait)15) < 40 && AreWeAsleep()) {
		MapAndPlayPetSound((PetSoundType)(AmIDoglike() ? PickFrom2(22, 46) : PickFrom2(22, 57)));
	} else if (e6 > 50 || isAfraid) {
		EyesSad();
		MapAndPlayPetSound((PetSoundType)(AmIDoglike() ? PickFrom2(22, 46) : PickFrom2(22, 57)));
	} else if (energy < tired || energy < tired + 10 && percentChance(50)) {
		EyesTired();
		if (percentChance(10))
			MapAndPlayPetSound((PetSoundType)23);
		else
			MapAndPlayPetSound((PetSoundType)(AmIDoglike() ? PickFrom3(3, 40, 42) : PickFrom3(28, 27, 31)));
	} else if (e2 > 50) {
		EyesSad();
		MapAndPlayPetSound((PetSoundType)(AmIDoglike() ? PickFrom2(51, 46) : PickFrom2(22, 57)));
	} else if (e8 > 50) {
		EyesMean();
		MapAndPlayPetSound((PetSoundType)(AmIDoglike() ? PickFrom2(25, 7) : PickFrom3(25, 7, 54)));
	} else if (e4 > 50 || isEnemy || relationship < 25) {
		EyesMean();
		MapAndPlayPetSound((PetSoundType)(AmIDoglike() ? PickFrom2(25, 48) : PickFrom3(25, 7, 54)));
	} else if (e1 > 50 || isFriend || relationship == 100) {
		EyesNormal();
		MapAndPlayPetSound((PetSoundType)(AmIDoglike() ? PickFrom2(27, 47) : PickFrom3(28, 27, 31)));
	} else
		MapAndPlayPetSound((PetSoundType)PickFrom2(27, 28));
}

void PetSprite::MapAndPlayPetSound(PetSoundType sound)
{
	if (GetLayeredFramesRemaining(0) > 0) {
		switch (sound) {
		case 2: case 17: case 24: case 30: case 32:
			ResetLayeredAction(0);
			break;
		default:
			return;
		}
	}
	UAction action = MapPetSound(sound);
	PushLayeredUAction(action, 1, 0);
}

UAction PetSprite::MapPetSound(PetSoundType sound)
{
	bool isDog = HandleCallbacks((CallbackType)1, 0) != 0;
	switch (sound) {
	case 1:
		return (UAction)0x26a;
	case 2:
		return (UAction)(isDog ? 0x26c : 0x28b);
	case 3:
		return (UAction)(isDog ? 0x26d : 0x28c);
	case 4:
		return (UAction)(isDog ? 0x26e : 0x28d);
	case 5:
		return (UAction)0x26f;
	case 6:
		return (UAction)(isDog ? 0x270 : 0x28e);
	case 7:
		return (UAction)(isDog ? 0x271 : 0x28f);
	case 8:
		return (UAction)(isDog ? 0x272 : 0x290);
	case 9:
		return (UAction)(isDog ? 0x273 : 0x291);
	case 10:
		return (UAction)(isDog ? 0x274 : 0x292);
	case 11:
		return (UAction)0x275;
	case 12:
		return (UAction)0x276;
	case 13:
		return (UAction)0x277;
	case 14:
		return (UAction)0x278;
	case 15:
		return (UAction)(isDog ? 0x279 : 0x293);
	case 16:
		return (UAction)(isDog ? 0x27a : 0x294);
	case 17:
		return (UAction)(isDog ? 0x27b : 0x295);
	case 18:
		return (UAction)(isDog ? 0x27c : 0x296);
	case 19:
		return (UAction)(isDog ? 0x27d : 0x297);
	case 20:
		return (UAction)(isDog ? 0x27e : 0x298);
	case 21:
		return (UAction)(isDog ? 0x27f : 0x299);
	case 22:
		return (UAction)(isDog ? 0x280 : 0x29a);
	case 23:
		return (UAction)(isDog ? 0x281 : 0x29b);
	case 24:
		return (UAction)(isDog ? 0x282 : 0x29c);
	case 25:
		return (UAction)(isDog ? 0x283 : 0x29d);
	case 26:
		return (UAction)(isDog ? 0x284 : 0x29e);
	case 27:
		return (UAction)(isDog ? 0x285 : 0x29f);
	case 28:
		return (UAction)(isDog ? 0x286 : 0x2a0);
	case 29:
		return (UAction)(isDog ? 0x287 : 0x2a1);
	case 31:
		return (UAction)(isDog ? 0x289 : 0x2a3);
	case 30:
		return (UAction)(isDog ? 0x288 : 0x2a2);
	case 32:
		return (UAction)(isDog ? 0x28a : 0x2a4);
	case 33:
		return (UAction)(isDog ? 0x2a5 : 0x2ba);
	case 34:
		return (UAction)(isDog ? 0x2a6 : 0x2bb);
	case 35:
		return (UAction)(isDog ? 0x2a7 : 0x2bc);
	case 36:
		return (UAction)(isDog ? 0x2a8 : 0x2bd);
	case 37:
		return (UAction)(isDog ? 0x2a9 : 0x2be);
	case 38:
		return (UAction)(isDog ? 0x2aa : 0x2bf);
	case 39:
		return (UAction)(isDog ? 0x2ab : 0x2c0);
	case 40:
		return (UAction)(isDog ? 0x2ac : 0x2c1);
	case 41:
		return (UAction)(isDog ? 0x2ad : 0x2c2);
	case 42:
		return (UAction)(isDog ? 0x2ae : 0x2c3);
	case 43:
		return (UAction)(isDog ? 0x2af : 0x2c4);
	case 44:
		return (UAction)(isDog ? 0x2b0 : 0x2c5);
	case 45:
		return (UAction)(isDog ? 0x2b1 : 0x2c6);
	case 46:
		return (UAction)(isDog ? 0x2b2 : 0x2c7);
	case 47:
		return (UAction)(isDog ? 0x2b3 : 0x2c8);
	case 48:
		return (UAction)(isDog ? 0x2b4 : 0x2c9);
	case 49:
		return (UAction)(isDog ? 0x2b5 : 0x2ca);
	case 50:
		return (UAction)(isDog ? 0x2b6 : 0x2cb);
	case 51:
		return (UAction)(isDog ? 0x2b7 : 0x2cc);
	case 52:
		return (UAction)(isDog ? 0x2b8 : 0x2cd);
	case 53:
		return (UAction)(isDog ? 0x2b9 : 0x2ce);
	case 54:
		return (UAction)(isDog ? 0x2cf : 0x2d3);
	case 55:
		return (UAction)(isDog ? 0x2d0 : 0x2d4);
	case 56:
		return (UAction)(isDog ? 0x2d1 : 0x2d5);
	case 57:
		return (UAction)(isDog ? 0x2d2 : 0x2d6);
	}
	return (UAction)0;
}

void PetSprite::SetPurring(PurrLevel level)
{
	if (AmIDoglike())
		return;
	if (level) {
		if (!m_internals.m_purring)
			PushLayeredUAction((UAction)0x266, 1, 0);
	} else if (m_internals.m_purring)
		PushLayeredUAction((UAction)0x269, 1, 0);
	m_internals.m_purring = level;
}
