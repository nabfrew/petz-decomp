// How a pet does what it wants: one class per plan. Names of classes and functions true, of fields guessed.
#ifndef PLAN_H
#define PLAN_H

#include "State.h"
#include "BehaviorToken.h"

// Name true. Every object with plans has a copy (87, 88, 101, 104); a plan takes its name from here.
static const char *PetPlanNameStrings[] = {
	"actNeglected", "adoptionKitFaceoff", "affectionToCursor", "ambushPet", "battEyes", "beOnLedge",
	"bringSpriteToSprite", "bringToyInShame", "bounceOffShelf", "captureSprite", "carryPet", "catFight",
	"catMoment", "catNap", "chaseFlirt", "chaseSprite", "chewOnSprite", "circleTogether", "climbWall",
	"comfortPet", "defendMe", "defendToy", "dig", "dropZone", "eatCapturedSprite", "eatDrinkFromBowl",
	"emotional", "enterPetDoor", "exploreOceanWaves", "fierceInfant", "followSprite", "getFaceToFace",
	"givingGifts", "goToOpenArea", "goToOpenFullscreenArea", "goToSprite", "groomCapturedSprite", "guardSprites",
	"hairball", "hideBehindSprite", "hoardSprites", "inBasket", "insanity", "investigateSprite",
	"jumpThroughHoop", "jumpToCeiling", "leanOnLedge", "lonely", "lookAroundAtToys", "lookAtLover", "lureMouse",
	"maltoscript", "markTerritory", "mate", "metascript", "mothering", "mountSprite", "naughtyHideAllToys",
	"naughtyMetascript", "naughtyMakeAMess", "newbornCrawl", "nipAtPet", "nudged", "nurse", "painted",
	"pickUpSprite", "playFetch", "playWithCapturedSprite", "postMating", "potatoBug", "pushWithNose", "putToBed",
	"reactToSound", "rideOnSprite", "rollOnGround", "runAround", "runAwayFlirt", "runAwayFromSprite", "scarePet",
	"sharpenClaws", "sinkDrink", "sleepOnSprite", "sleepTogether", "sleepWalk", "snagHangFromSprite", "sniffPet",
	"sniffSprite", "snubSprite", "snubSpriteFinicky", "sprayed", "spraySprite", "ssBringProp", "ssIdle",
	"stalkAttackSprite", "stealToy", "suckleSprite", "sunYourself", "swatSprite", "switchSprite",
	"tossSpriteWithPet", "trickBounceOnSprite", "trickFetchSprite", "trickPerformLeftOrRight",
	"trickPerformMetascript", "trickPreWait", "trickSlideOnWall", "trickToyBalance", "tugOnSprite",
	"wantAttention", "watchClouds", "wrestlePet",
};

class Plan : public XDownloadBase {
public:
	Plan();
	Plan(PetPlanName, const char *name, unsigned long pack);
	Plan(const Plan &other);
	virtual ~Plan();
	virtual void Execute(CharacterSprite &, PlanToken &);
	virtual Plan *Clone() const;
	bool operator==(const Plan &other) const
	{
		return m_pack == other.m_pack && m_name == other.m_name;
	}
	void SetRegistryIndex(int index) { m_registryIndex = index; }	// this and the following: guessed names
	const char *GetName() const { return m_name; }
	PetPlanName GetNumber() const { return m_number; }

private:
	const char *m_name;		// 0x08
	int m_registryIndex;		// 0x0c
	unsigned long m_pack;		// 0x10  'DEF ': comes with the game
	PetPlanName m_number;		// 0x14
};

#define PLAN(NAME)								\
	class NAME : public Plan {						\
	public:									\
		NAME();								\
		NAME(const NAME &other);					\
		virtual ~NAME() {}						\
		virtual void Execute(CharacterSprite &, PlanToken &);		\
		virtual Plan *Clone() const { return new NAME(*this); }		\
	}

#endif
