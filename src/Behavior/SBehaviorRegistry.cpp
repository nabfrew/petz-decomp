// The registry of goals, plans and states. The name of the file is guessed.
#include "PetzCommon.h"
#include "XStruct.h"
#include "Sprites.h"
#include "Affinity.h"
#include "NullString.h"
#include "SBehaviorRegistry.h"
#include "Goals.h"
#include "Plans.h"
#include "States.h"

pfvector<Goal *, const char *> SBehaviorRegistry::s_registeredGoals;
pfvector<Plan *, const char *> SBehaviorRegistry::s_registeredPlans;
pfvector<State *, const char *> SBehaviorRegistry::s_registeredStates;

void SBehaviorRegistry::Initialize()
{
	s_registeredGoals.SetSize(100).SetNull();
	s_registeredPlans.SetSize(100).SetNull();
	s_registeredStates.SetSize(100).SetNull();
	RegisterDefaultGoals();
	RegisterDefaultPlans();
	RegisterDefaultStates();
}

void SBehaviorRegistry::Finalize()
{
	s_registeredGoals.DeletePointers().SetNull();
	s_registeredPlans.DeletePointers().SetNull();
	s_registeredStates.DeletePointers().SetNull();
}

PetGoalName SBehaviorRegistry::RegisterGoal(const Goal &goal, const XLibraryList *libraries)
{
	int i = 0;
	for (i = 0; i < s_registeredGoals.GetSize(); i++) {
		const Goal &other = *s_registeredGoals[i];
		if (goal == other)
			break;
	}
	if (i == s_registeredGoals.GetSize()) {
		Goal *added = s_registeredGoals.Append(goal.Clone());
		i = s_registeredGoals.GetSize() - 1;
		added->SetRegistryIndex(i);
		added->SetLibraryList(libraries);
	}
	return (PetGoalName)i;
}

PetPlanName SBehaviorRegistry::RegisterPlan(const Plan &plan, const XLibraryList *libraries)
{
	int i = 0;
	for (i = 0; i < s_registeredPlans.GetSize(); i++) {
		const Plan &other = *s_registeredPlans[i];
		if (plan == other)
			break;
	}
	if (i == s_registeredPlans.GetSize()) {
		Plan *added = s_registeredPlans.Append(plan.Clone());
		i = s_registeredPlans.GetSize() - 1;
		added->SetRegistryIndex(i);
		added->SetLibraryList(libraries);
	}
	return (PetPlanName)i;
}

PetState SBehaviorRegistry::RegisterState(const State &state, const XLibraryList *libraries)
{
	int i = 0;
	for (i = 0; i < s_registeredStates.GetSize(); i++) {
		const State &other = *s_registeredStates[i];
		if (state == other)
			break;
	}
	if (i == s_registeredStates.GetSize()) {
		State *added = s_registeredStates.Append(state.Clone());
		i = s_registeredStates.GetSize() - 1;
		added->SetRegistryIndex(i);
		added->SetLibraryList(libraries);
	}
	return (PetState)i;
}

void SBehaviorRegistry::DispatchState(CharacterSprite &sprite, bool isNew, bool isLeaving, int index)
{
	if (s_registeredStates[index])
		s_registeredStates[index]->Execute(sprite, isNew, isLeaving);
}

void SBehaviorRegistry::DispatchGoal(CharacterSprite &sprite, GoalToken &token, int index)
{
	if (s_registeredGoals[index])
		s_registeredGoals[index]->Execute(sprite, token);
}

void SBehaviorRegistry::DispatchPlan(CharacterSprite &sprite, PlanToken &token, int index)
{
	if (s_registeredPlans[index])
		s_registeredPlans[index]->Execute(sprite, token);
}

const char *SBehaviorRegistry::GetGoalStringName(int index)
{
	if (index == -1)
		return nullString;
	if (s_registeredGoals[index])
		return s_registeredGoals[index]->GetName();
	return 0;
}

const char *SBehaviorRegistry::GetPlanStringName(int index)
{
	if (index == -1)
		return nullString;
	if (s_registeredPlans[index])
		return s_registeredPlans[index]->GetName();
	return 0;
}

const Goal *SBehaviorRegistry::GetGoalByClassID(short number)
{
	for (int i = 0; i < s_registeredGoals.GetSize(); i++) {
		Goal *goal = s_registeredGoals[i];
		if (goal && goal->GetNumber() == number)
			return goal;
	}
	return 0;
}

const Plan *SBehaviorRegistry::GetPlanByPlanName(PetPlanName number)
{
	for (int i = 0; i < s_registeredPlans.GetSize(); i++) {
		Plan *plan = s_registeredPlans[i];
		if (plan && plan->GetNumber() == number)
			return plan;
	}
	return 0;
}

const State *SBehaviorRegistry::GetStateByClassID(short number)
{
	for (int i = 0; i < s_registeredStates.GetSize(); i++) {
		State *state = s_registeredStates[i];
		if (state && state->GetNumber() == number)
			return state;
	}
	return 0;
}

Goal *SBehaviorRegistry::ReplaceGoal(const Goal &goal, int index)
{
	Goal *old = index >= 0 && index < s_registeredGoals.GetSize() ? s_registeredGoals[index] : 0;
	s_registeredGoals[index] = goal.Clone();
	return old;
}

Plan *SBehaviorRegistry::ReplacePlan(const Plan &plan, int index)
{
	Plan *old = index >= 0 && index < s_registeredPlans.GetSize() ? s_registeredPlans[index] : 0;
	s_registeredPlans[index] = plan.Clone();
	return old;
}

State *SBehaviorRegistry::ReplaceState(const State &state, int index)
{
	State *old = index >= 0 && index < s_registeredStates.GetSize() ? s_registeredStates[index] : 0;
	s_registeredStates[index] = state.Clone();
	return old;
}

void SBehaviorRegistry::RegisterDefaultGoals()
{
	RegisterGoal(GoalActNeglected());
	RegisterGoal(GoalAdoptionKitFaceoff());
	RegisterGoal(GoalAdultAndChildTogether());
	RegisterGoal(GoalAffectionToCursor());
	RegisterGoal(GoalBattEyes());
	RegisterGoal(GoalBeOnLedge());
	RegisterGoal(GoalBondWithBuddy());
	RegisterGoal(GoalBringSpriteToSprite());
	RegisterGoal(GoalBringToyInShame());
	RegisterGoal(GoalBurySprite());
	RegisterGoal(GoalCarryPet());
	RegisterGoal(GoalCatFight());
	RegisterGoal(GoalCatNap());
	RegisterGoal(GoalChaseFlirt());
	RegisterGoal(GoalChaseSprite());
	RegisterGoal(GoalChewOnSprite());
	RegisterGoal(GoalCircleTogether());
	RegisterGoal(GoalClimbWall());
	RegisterGoal(GoalClothed());
	RegisterGoal(GoalComfortPet());
	RegisterGoal(GoalDealWithEnemy());
	RegisterGoal(GoalDefendMe());
	RegisterGoal(GoalDefendToy());
	RegisterGoal(GoalDigUpSprite());
	RegisterGoal(GoalEat());
	RegisterGoal(GoalEmotional());
	RegisterGoal(GoalEnterPetDoor());
	RegisterGoal(GoalExploreOceanWaves());
	RegisterGoal(GoalFierceInfant());
	RegisterGoal(GoalFollowSprite());
	RegisterGoal(GoalGiveGiftSolo());
	RegisterGoal(GoalGivingGiftsTogether());
	RegisterGoal(GoalGoToOpenFullscreenArea());
	RegisterGoal(GoalGravityGame());
	RegisterGoal(GoalGreetPet());
	RegisterGoal(GoalGoToSprite());
	RegisterGoal(GoalGreetNewSpecies());
	RegisterGoal(GoalGreetUser());
	RegisterGoal(GoalGroom());
	RegisterGoal(GoalGroomCapturedSprite());
	RegisterGoal(GoalGroomOther());
	RegisterGoal(GoalHairball());
	RegisterGoal(GoalHoardSprites());
	RegisterGoal(GoalHostPassThrough());
	RegisterGoal(GoalIdle());
	RegisterGoal(GoalIdleWithPet());
	RegisterGoal(GoalInBasket());
	RegisterGoal(GoalInsanity());
	RegisterGoal(GoalInvestigateSprite());
	RegisterGoal(GoalJumpThroughHoop());
	RegisterGoal(GoalLickNoses());
	RegisterGoal(GoalLonely());
	RegisterGoal(GoalLookAroundAtToys());
	RegisterGoal(GoalLookAtLover());
	RegisterGoal(GoalLoveEyes());
	RegisterGoal(GoalLureMouse());
	RegisterGoal(GoalMarkTerritory());
	RegisterGoal(GoalMate());
	RegisterGoal(GoalMetascript());
	RegisterGoal(GoalMothering());
	RegisterGoal(GoalMotheringGroom());
	RegisterGoal(GoalMountSprite());
	RegisterGoal(GoalNaughty());
	RegisterGoal(GoalNesting());
	RegisterGoal(GoalNewbornWriggle());
	RegisterGoal(GoalNipAtPet());
	RegisterGoal(GoalNudged());
	RegisterGoal(GoalNurse());
	RegisterGoal(GoalPainted());
	RegisterGoal(GoalPause());
	RegisterGoal(GoalPlayFetch());
	RegisterGoal(GoalPlayWithSprite());
	RegisterGoal(GoalPostMating());
	RegisterGoal(GoalPropUsed());
	RegisterGoal(GoalPushWithNose());
	RegisterGoal(GoalPutToBed());
	RegisterGoal(GoalReactToSound());
	RegisterGoal(GoalReactToYesNo());
	RegisterGoal(GoalRideOnSprite());
	RegisterGoal(GoalRollOnGround());
	RegisterGoal(GoalRunAround());
	RegisterGoal(GoalRunAwayFlirt());
	RegisterGoal(GoalRunAwayFromSprite());
	RegisterGoal(GoalScarePet());
	RegisterGoal(GoalSharpenClawsOnSprite());
	RegisterGoal(GoalShowOff());
	RegisterGoal(GoalSinkDrink());
	RegisterGoal(GoalSleep());
	RegisterGoal(GoalSleepTogether());
	RegisterGoal(GoalSleepWalk());
	RegisterGoal(GoalSniffPet());
	RegisterGoal(GoalSniffSprite());
	RegisterGoal(GoalSnubSprite());
	RegisterGoal(GoalSprayed());
	RegisterGoal(GoalSpraySprite());
	RegisterGoal(GoalSSBringProp());
	RegisterGoal(GoalSSIdle());
	RegisterGoal(GoalStalkAttackSprite());
	RegisterGoal(GoalStealToy());
	RegisterGoal(GoalSuckleSprite());
	RegisterGoal(GoalSunYourself());
	RegisterGoal(GoalSwitchSprite());
	RegisterGoal(GoalTossSpriteWithPet());
	RegisterGoal(GoalTrainTricks());
	RegisterGoal(GoalTugOnSprite());
	RegisterGoal(GoalVoiceBringSprite());
	RegisterGoal(GoalWatchClouds());
	RegisterGoal(GoalWatchObject());
	RegisterGoal(GoalWrestlePet());
}

void SBehaviorRegistry::RegisterDefaultPlans()
{
	RegisterPlan(PlanActNeglected());
	RegisterPlan(PlanAdoptionKitFaceoff());
	RegisterPlan(PlanAffectionToCursor());
	RegisterPlan(PlanAmbushPet());
	RegisterPlan(PlanBattEyes());
	RegisterPlan(PlanBeOnLedge());
	RegisterPlan(PlanBringSpriteToSprite());
	RegisterPlan(PlanBringToyInShame());
	RegisterPlan(PlanBounceOffShelf());
	RegisterPlan(PlanCaptureSprite());
	RegisterPlan(PlanCarryPet());
	RegisterPlan(PlanCatFight());
	RegisterPlan(PlanCatMoment());
	RegisterPlan(PlanCatNap());
	RegisterPlan(PlanChaseFlirt());
	RegisterPlan(PlanChaseSprite());
	RegisterPlan(PlanChewOnSprite());
	RegisterPlan(PlanCircleTogether());
	RegisterPlan(PlanClimbWall());
	RegisterPlan(PlanComfortPet());
	RegisterPlan(PlanDefendMe());
	RegisterPlan(PlanDefendToy());
	RegisterPlan(PlanDig());
	RegisterPlan(PlanDropZone());
	RegisterPlan(PlanEatCapturedSprite());
	RegisterPlan(PlanEatDrinkFromBowl());
	RegisterPlan(PlanEmotional());
	RegisterPlan(PlanEnterPetDoor());
	RegisterPlan(PlanExploreOceanWaves());
	RegisterPlan(PlanFierceInfant());
	RegisterPlan(PlanFollowSprite());
	RegisterPlan(PlanGetFaceToFace());
	RegisterPlan(PlanGivingGifts());
	RegisterPlan(PlanGoToOpenArea());
	RegisterPlan(PlanGoToOpenFullscreenArea());
	RegisterPlan(PlanGoToSprite());
	RegisterPlan(PlanGroomCapturedSprite());
	RegisterPlan(PlanGuardSprites());
	RegisterPlan(PlanHairball());
	RegisterPlan(PlanHideBehindSprite());
	RegisterPlan(PlanHoardSprites());
	RegisterPlan(PlanInBasket());
	RegisterPlan(PlanInsanity());
	RegisterPlan(PlanInvestigateSprite());
	RegisterPlan(PlanJumpThroughHoop());
	RegisterPlan(PlanJumpToCeiling());
	RegisterPlan(PlanLeanOnLedge());
	RegisterPlan(PlanLonely());
	RegisterPlan(PlanLookAroundAtToys());
	RegisterPlan(PlanLookAtLover());
	RegisterPlan(PlanLureMouse());
	RegisterPlan(PlanMaltoscript());
	RegisterPlan(PlanMarkTerritory());
	RegisterPlan(PlanMate());
	RegisterPlan(PlanMetascript());
	RegisterPlan(PlanMothering());
	RegisterPlan(PlanMountSprite());
	RegisterPlan(PlanNaughtyHideAllToys());
	RegisterPlan(PlanNaughtyMetascript());
	RegisterPlan(PlanNaughtyMakeAMess());
	RegisterPlan(PlanNewbornCrawl());
	RegisterPlan(PlanNipAtPet());
	RegisterPlan(PlanNudged());
	RegisterPlan(PlanNurse());
	RegisterPlan(PlanPainted());
	RegisterPlan(PlanPickUpSprite());
	RegisterPlan(PlanPlayFetch());
	RegisterPlan(PlanPlayWithCapturedSprite());
	RegisterPlan(PlanPostMating());
	RegisterPlan(PlanPotatoBug());
	RegisterPlan(PlanPushWithNose());
	RegisterPlan(PlanPutToBed());
	RegisterPlan(PlanReactToSound());
	RegisterPlan(PlanRideOnSprite());
	RegisterPlan(PlanRollOnGround());
	RegisterPlan(PlanRunAround());
	RegisterPlan(PlanRunAwayFlirt());
	RegisterPlan(PlanRunAwayFromSprite());
	RegisterPlan(PlanScarePet());
	RegisterPlan(PlanSharpenClawsOnSprite());
	RegisterPlan(PlanSinkDrink());
	RegisterPlan(PlanSleepOnSprite());
	RegisterPlan(PlanSleepTogether());
	RegisterPlan(PlanSleepWalk());
	RegisterPlan(PlanSnagHangFromSprite());
	RegisterPlan(PlanSniffPet());
	RegisterPlan(PlanSniffSprite());
	RegisterPlan(PlanSnubSprite());
	RegisterPlan(PlanSnubSpriteFinicky());
	RegisterPlan(PlanSprayed());
	RegisterPlan(PlanSpraySprite());
	RegisterPlan(PlanSSBringProp());
	RegisterPlan(PlanSSIdle());
	RegisterPlan(PlanStalkAttackSprite());
	RegisterPlan(PlanStealToy());
	RegisterPlan(PlanSuckleSprite());
	RegisterPlan(PlanSunYourself());
	RegisterPlan(PlanSwatSprite());
	RegisterPlan(PlanSwitchSprite());
	RegisterPlan(PlanTossSpriteWithPet());
	RegisterPlan(PlanTrickBounceOnSprite());
	RegisterPlan(PlanTrickFetchSprite());
	RegisterPlan(PlanTrickPerformLeftOrRight());
	RegisterPlan(PlanTrickPerformMetascript());
	RegisterPlan(PlanTrickPreWait());
	RegisterPlan(PlanTrickSlideOnWall());
	RegisterPlan(PlanTrickToyBalance());
	RegisterPlan(PlanTugOnSprite());
	RegisterPlan(PlanWantAttention());
	RegisterPlan(PlanWatchClouds());
	RegisterPlan(PlanWrestlePet());
}

void SBehaviorRegistry::RegisterDefaultStates()
{
	RegisterState(State());
	RegisterState(StateMetascript());
	RegisterState(StateMaltoscript());
	RegisterState(StateLocomote());
	RegisterState(StatePerformLocomote());
	RegisterState(StateNewbornCrawl());
	RegisterState(StateSpinOnAFoot());
	RegisterState(StateTripAndSkid());
	RegisterState(StateWaitBelowHorizon());
	RegisterState(StateHeld());
	RegisterState(StateDropped());
	RegisterState(StateGimmeSpace());
	RegisterState(StateSleepWalk());
	RegisterState(StateEnterPetDoor());
	RegisterState(StatePreExitPetDoor());
	RegisterState(StateWaitBehindPetDoor());
	RegisterState(StateExitPetDoor());
	RegisterState(StateDroppedInBasket());
	RegisterState(StateBlendDock());
	RegisterState(StateBounceDock());
	RegisterState(StateSkidorJumpDock());
	RegisterState(StateBounceContactDock());
	RegisterState(StateCarryPetDock());
	RegisterState(StateBounceToRotation());
	RegisterState(StatePickUpSprite());
	RegisterState(StateDropSprite());
	RegisterState(StateThrowSprite());
	RegisterState(StateRegrabSprite());
	RegisterState(StateJumpOnAndRideSprite());
	RegisterState(StateLeanOnLedge());
	RegisterState(StatePreStalking());
	RegisterState(StateCatStalking());
	RegisterState(StatePouncing());
	RegisterState(StateSnagPouncing());
	RegisterState(StateSnagHanging());
	RegisterState(StateLookAroundAtToys());
	RegisterState(StateEatCapturedSprite());
	RegisterState(StateEatDrinkFromBowl());
	RegisterState(StateEatFromHand());
	RegisterState(StateJumpIntoBasket());
	RegisterState(StatePeekFromBasket());
	RegisterState(StateEndPeekFromBasket());
	RegisterState(StateJumpOutOfBasket());
	RegisterState(StatePrepareForJump());
	RegisterState(StateJumpToEdge());
	RegisterState(StateCrawlUpEdge());
	RegisterState(StateCrawlAlongCeiling());
	RegisterState(StateJumpToLedge());
	RegisterState(StateBeOnLedge());
	RegisterState(StateDroppedOntoLedge());
	RegisterState(StateCatJumpToCeiling());
	RegisterState(StateCatMoment());
	RegisterState(StatePetting());
	RegisterState(StateMayEndPetting());
	RegisterState(StateAfterPetting());
	RegisterState(StateUpsetPetting());
	RegisterState(StateTuggingToSnagging());
	RegisterState(StateStealToyAttempt());
	RegisterState(StateTugger());
	RegisterState(StateTuggee());
	RegisterState(StateTugEnd());
	RegisterState(StateUserTugToyTugging());
	RegisterState(StateSwatting());
	RegisterState(StateMayEndSwatting());
	RegisterState(StateSprayed());
	RegisterState(StatePotatoBug());
	RegisterState(StatePainted());
	RegisterState(StateSucklingStand());
	RegisterState(StateSucklingOnBack());
	RegisterState(StateMounter());
	RegisterState(StateSniffer());
	RegisterState(StateContactee());
	RegisterState(StateConceive());
	RegisterState(StateWrestler());
	RegisterState(StateWrestlee());
	RegisterState(StateWrestleSwitch());
	RegisterState(StateNipper());
	RegisterState(StateNippee());
	RegisterState(StateNipToWrestle());
	RegisterState(StateTosser());
	RegisterState(StateTossee());
	RegisterState(StateTosseeCatch());
	RegisterState(StateCatFighter());
	RegisterState(StateCatFightee());
	RegisterState(StateCatFightEnd());
	RegisterState(StateFailSafeState());
}
