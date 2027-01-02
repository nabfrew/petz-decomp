// All plans of the game, in the order of the exe, by the object that holds most of them. Names of the classes true,
// that they share a header is guessed. Made by tools/make_behaviour.py: change it there.
#ifndef PLANS_H
#define PLANS_H

#include "Plan.h"

// object 101
PLAN(PlanActNeglected);
PLAN(PlanAdoptionKitFaceoff);
PLAN(PlanAffectionToCursor);
PLAN(PlanAmbushPet);
PLAN(PlanBattEyes);
PLAN(PlanBeOnLedge);
PLAN(PlanBringSpriteToSprite);
PLAN(PlanBringToyInShame);
PLAN(PlanBounceOffShelf);
PLAN(PlanCaptureSprite);
PLAN(PlanCarryPet);
PLAN(PlanCatFight);
PLAN(PlanCatMoment);
class PlanCatNap : public Plan {
public:
	PlanCatNap();
	PlanCatNap(const PlanCatNap &other);
	virtual ~PlanCatNap() {}
	virtual void Execute(CharacterSprite &, PlanToken &);
	virtual Plan *Clone() const { return new PlanCatNap(*this); }
	static const char *c_planName;
};
PLAN(PlanChaseFlirt);
PLAN(PlanChaseSprite);
PLAN(PlanChewOnSprite);
PLAN(PlanCircleTogether);
PLAN(PlanClimbWall);
PLAN(PlanComfortPet);
PLAN(PlanDefendMe);
PLAN(PlanDefendToy);
PLAN(PlanDig);
PLAN(PlanDropZone);
PLAN(PlanEatCapturedSprite);
PLAN(PlanEatDrinkFromBowl);
PLAN(PlanEmotional);
PLAN(PlanEnterPetDoor);
PLAN(PlanExploreOceanWaves);
PLAN(PlanFierceInfant);
PLAN(PlanFollowSprite);
PLAN(PlanWantAttention);
PLAN(PlanGetFaceToFace);
PLAN(PlanGivingGifts);
PLAN(PlanGoToOpenArea);
PLAN(PlanGoToOpenFullscreenArea);
PLAN(PlanGoToSprite);
PLAN(PlanGroomCapturedSprite);
PLAN(PlanGuardSprites);
PLAN(PlanHairball);
PLAN(PlanHideBehindSprite);
PLAN(PlanHoardSprites);
PLAN(PlanInBasket);
PLAN(PlanInsanity);
PLAN(PlanInvestigateSprite);
PLAN(PlanJumpThroughHoop);
PLAN(PlanJumpToCeiling);
PLAN(PlanLeanOnLedge);
PLAN(PlanLonely);
PLAN(PlanLookAroundAtToys);
PLAN(PlanLookAtLover);
PLAN(PlanLureMouse);
PLAN(PlanMaltoscript);
PLAN(PlanMarkTerritory);
PLAN(PlanMate);
PLAN(PlanMetascript);
PLAN(PlanMothering);
PLAN(PlanMountSprite);
PLAN(PlanNaughtyHideAllToys);
PLAN(PlanNaughtyMakeAMess);
PLAN(PlanNaughtyMetascript);
PLAN(PlanNewbornCrawl);
PLAN(PlanNipAtPet);
PLAN(PlanNudged);
PLAN(PlanNurse);
PLAN(PlanPainted);
PLAN(PlanPickUpSprite);
PLAN(PlanPlayFetch);
PLAN(PlanPlayWithCapturedSprite);
PLAN(PlanPostMating);
PLAN(PlanPotatoBug);
PLAN(PlanPushWithNose);
PLAN(PlanPutToBed);
PLAN(PlanReactToSound);
PLAN(PlanRideOnSprite);
PLAN(PlanRollOnGround);
PLAN(PlanRunAround);
PLAN(PlanRunAwayFlirt);
PLAN(PlanRunAwayFromSprite);
PLAN(PlanScarePet);
PLAN(PlanSharpenClawsOnSprite);
PLAN(PlanSinkDrink);
PLAN(PlanSleepOnSprite);
PLAN(PlanSleepTogether);
PLAN(PlanSleepWalk);
PLAN(PlanSnagHangFromSprite);
PLAN(PlanSniffPet);
PLAN(PlanSniffSprite);
PLAN(PlanSnubSprite);
PLAN(PlanSnubSpriteFinicky);
PLAN(PlanSprayed);
PLAN(PlanSpraySprite);
PLAN(PlanSSBringProp);
PLAN(PlanSSIdle);
PLAN(PlanStalkAttackSprite);
PLAN(PlanStealToy);
PLAN(PlanSuckleSprite);
PLAN(PlanSunYourself);
PLAN(PlanSwatSprite);
class PlanSwitchSprite : public Plan {
public:
	PlanSwitchSprite();
	PlanSwitchSprite(const PlanSwitchSprite &other);
	virtual ~PlanSwitchSprite() {}
	virtual void Execute(CharacterSprite &, PlanToken &);
	virtual Plan *Clone() const { return new PlanSwitchSprite(*this); }
	virtual bool GetEdgePoint(CharacterSprite &, XTPoint<int> &) const;
	virtual AlpoSprite *GetNewToy(CharacterSprite &) const;

private:
	int m_toy;	// 0x18  guessed name; 4 or 29, drawn once when the plan is made
};
PLAN(PlanTossSpriteWithPet);
PLAN(PlanTugOnSprite);
PLAN(PlanWatchClouds);
PLAN(PlanWrestlePet);

// object 104
PLAN(PlanTrickBounceOnSprite);
PLAN(PlanTrickFetchSprite);
PLAN(PlanTrickPerformLeftOrRight);
PLAN(PlanTrickPerformMetascript);
PLAN(PlanTrickPreWait);
PLAN(PlanTrickSlideOnWall);
PLAN(PlanTrickToyBalance);

#endif
