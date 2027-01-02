// The pets.
// Names of functions and types true, of fields guessed; m_xxxx: its place, use not known.
// LocomoteType, RecentFlagsType and ActivitiesType: true names of what stands in the pet at these places.
#ifndef PETSPRITE_H
#define PETSPRITE_H

#include "CharacterSprite.h"
#include "XStateMachine.h"
#include "PetzInternals.h"
#include "PetzInfo.h"
#include "EventList.h"
#include "VoicePhrase.h"
#include "DramaManager.h"
#include "XTimestamp.h"

class CharacterDebugManager;
class EmotionManager;
class GlobalPetStateMachine;
class Goal;
class GoalManager;
class SliderWindow;
class Sprite_Dirt;
class XPhenotype;
enum BasketPeekType;
enum ColorTypes;
enum ETrait;
enum EdgeName;
enum EventName;
enum GestureType;
enum GoalSearchContext;
enum PetGoalName;
enum PetPlanName;
enum PetReaction;
enum PetSoundType;
enum PetState;
enum PettingMode;
enum PettingRegion;
enum PurrLevel;
enum ScreenArea;
enum TargetHeight;
enum TraitLevel;
enum UNeutral;
struct TrickMemoryType;

struct RelationshipType {
	int m_0;	// guessed, all four
	bool m_4;
	int m_8, m_c;
};
struct RelationshipRange {	// 0x24 bytes; guessed: from one to the other
	RelationshipType m_low, m_high;
	int m_20;
	RelationshipRange() {}
	RelationshipRange(int kind, int from, int to, int f)
	{
		m_low.m_8 = kind;
		m_low.m_c = from;
		m_high.m_8 = kind;
		m_high.m_c = to;
		m_20 = f;
	}
	RelationshipRange(int fromKind, int from, int toKind, int to, int f)
	{
		m_low.m_8 = fromKind;
		m_low.m_c = from;
		m_high.m_8 = toKind;
		m_high.m_c = to;
		m_20 = f;
	}
};

// Names guessed, types by what the fields are given to.
class LocomoteType {
public:
	int m_reach;	// 0x0000  how near it has to come
	int m_lowest;	// 0x0004  these two: the angles that it may come from
	int m_highest;	// 0x0008
	int m_mostTurn;	// 0x000c  difference of angle allowed
	ScreenArea m_area;	// 0x0010  where on the screen
	bool m_0014;	// 0x0014
	bool m_0015;	// 0x0015
	bool m_0016;	// 0x0016
	bool m_0017;	// 0x0017
	bool m_0018;	// 0x0018
	bool m_0019;	// 0x0019
	int m_topSpeed;	// 0x001c  of the one it walks to
	bool m_toMiddle;	// 0x0020  the distance is measured between the middles
	bool m_0021;	// 0x0021
	PetSoundType m_sound;	// 0x0024
	int m_gait;	// 0x0028  0 to 9, how it goes
	bool m_002c;	// 0x002c
	UAction m_catchAction;	// 0x0030  -1: none
	XTPoint<int> m_here;	// 0x0034  where it is, and where it was a step before
	XTPoint<int> m_before;	// 0x003c
	bool m_0044;	// 0x0044
	HeadTrackMode m_headTrack;	// 0x0048
	XTPoint<int> m_beside;	// 0x004c  goes there instead, seen from the other one
	int m_ball;	// 0x0054  of the other one
	bool m_0058;	// 0x0058
	UAction m_layer;	// 0x005c
	UAction m_60;	// 0x0060
	UAction m_action;	// 0x0064
	bool m_68;	// 0x0068
	XTSmartPtr<AlpoSprite *> m_goTo;	// 0x006c  the sprite that this one walks to
	XTSmartPtr<AlpoSprite *> m_7c;	// 0x007c
};

class RecentFlagsType {
public:
	bool m_0000;	// 0x0000
	bool m_0001;		// 0x0001  by its use in StatesBasic.cpp
	bool m_0002;	// 0x0002
	bool m_03;	// 0x0003
	bool m_0004;	// 0x0004
	bool m_0005;	// 0x0005
	bool m_0006;	// 0x0006
	bool m_0007;	// 0x0007
	bool m_0008;	// 0x0008
	bool m_0009;	// 0x0009
	bool m_000a;	// 0x000a
	bool m_000b;	// 0x000b
	bool m_0c;	// 0x000c
	XTimestamp m_10;	// 0x0010
	bool m_0014;	// 0x0014
	int m_0018;	// 0x0018
	int m_001c;	// 0x001c
	int m_0020;	// 0x0020
	XTSmartPtr<AlpoSprite *> m_24;	// 0x0024
};

class ActivitiesType {
public:
	int m_swatPaw;	// 0x0000  guessed name: 0 or 1, with which it swats
	bool m_hasMissed;	// 0x0004  guessed name
	TargetHeight m_swatHeight;	// 0x0008  guessed name: of the target when it last swatted
	int m_swatStyle;	// 0x000c  guessed name: 1 or 2, chooses between two sets of actions
	int m_0010;	// 0x0010  not known
	int m_climbAction;	// 0x0014  guessed name: what it does on the edge
	EdgeName m_edge;	// 0x0018
	XTSmartPtr<Ledge *> m_onLedge;	// 0x001c  the one that this pet is on, or goes to
	bool m_002c;	// 0x002c
	XTPoint<int> m_tugPoint;	// 0x0030  guessed name: where the toy is that is tugged at
	XTPoint<int> m_tugStart;	// 0x0038  guessed name: where it was when the pet last gave way
	int m_tugAngle;	// 0x0040  guessed name
	bool m_isTuggedByHand;	// 0x0044  guessed name: by the user, not by another pet
	bool m_isWrestling;	// 0x0045  or comes to it
	bool m_46;	// 0x0046
	int m_48;	// 0x0048
	bool m_004c;	// 0x004c
	XTPoint<int> m_sniffPlace;	// 0x0050  where the other one was when this one began to sniff; name guessed
	bool m_0058;	// 0x0058
	int m_fightTurn;	// 0x005c  by how much the other cat turns at each step of a fight; name guessed
	bool m_0060;	// 0x0060
	XTPoint<int> m_mountPlace;	// 0x0064  where the other one was, as m_sniffPlace; name guessed
	// what petting needs; names guessed
	PettingMode m_modes[40];	// 0x006c  the newest first
	int m_balls[3];	// 0x010c  the newest first
	int m_fuzz[3];	// 0x0118  how far they are ruffled
	XTPoint<int> m_cursor;	// 0x0124  where the mouse was, seen from the pet
	PettingMode m_lastMode;	// 0x012c
	char m_0130[0x4];	// 0x0130  not known
	bool m_isGoingToSleep;	// 0x0134
	bool m_0135;	// 0x0135
	bool m_0136;	// 0x0136
	PettingRegion m_region;	// 0x0138
	bool m_013c;	// 0x013c
	XTSmartPtr<AlpoSprite *> m_140;	// 0x0140
	XTSmartPtr<AlpoSprite *> m_150;	// 0x0150
	XTSmartPtr<AlpoSprite *> m_160;	// 0x0160
	XTSmartPtr<AlpoSprite *> m_170;	// 0x0170
	XTSmartPtr<Sprite_Dirt *> m_180;	// 0x0180
};

class PetSprite : public CharacterSprite, public StateMachine {
public:
	virtual void PlayFoleySound(EFoleySound, EFlavor) { }
	virtual void AddBreedSpecificGoal() { }	// 0x43c
	virtual pfvector<XBrain, const char *> &GetBiorhythms() { return m_petzInfo->m_biorhythms; }
	virtual bool GetIsPetz() const { return true; }
	virtual short GetClassID() const { return AlpoSprite::GetClassID(); }
	virtual void InitBreedSprite(const LoadInfo &, bool) = 0;	// 0x444
	virtual void InitBreedSprite(const LoadInfo &, char *, bool, bool) { }	// 0x440
	virtual void InitPersonalityBiorhythms() = 0;	// 0x448
	virtual bool GetIsFullyInitialized() const { return m_isFullyInitialized; }	// 0x44c
	virtual Personality *GetPersonality() const { return m_personality; }
	virtual void CreateHeadShot(ColorTypes);	// 0x450
	virtual Filmstrip &GetCaseIcon() const;	// 0x454
	virtual Filmstrip &GetAdptIcon() const;	// 0x458
	virtual bool GetIsNewborn() const { return m_petzInfo->GetIsNewborn(); }	// 0x45c
	virtual bool GetIsInfant() const { return m_petzInfo->GetIsInfant(); }	// 0x460
	virtual bool GetIsDependent() const { return m_petzInfo->GetIsDependent(); }
	virtual bool GetIsJuvenile() const { return m_petzInfo->GetIsJuvenile(); }	// 0x464
	virtual bool GetIsAdult() const { return m_petzInfo->GetIsAdult(); }	// 0x468
	virtual bool GetIsAtBreedableAge() const { return m_petzInfo->GetIsAtBreedableAge(); }	// 0x46c
	virtual bool GetIsBehindPetDoor() const { return m_internals.m_isBehindPetDoor; }
	virtual int GetSwatCone(bool) const { return 30; }	// 0x470
	virtual void DoDownloadPreBreeding(LnzInfo &, XPhenotype &, const PetSprite &) const { }	// 0x474
	virtual bool DoDownloadBreeding(LnzInfo &, XPhenotype &, const PetSprite &) const { return false; }	// 0x478
	virtual void FixupTrait(ETrait, XPhenotype &) const { }	// 0x47c
	virtual void ConstructGenome(Genome &);	// 0x480
	virtual bool PopScript(int *);	// 0x484
	virtual void SnagHangDraw();	// 0x488
	virtual void SetupPounce();	// 0x48c
	virtual BasketPeekType GetInitialBasketPeekType(AlpoSprite *);	// 0x490
	virtual AlpoSprite *GetOtherPetInBasket(AlpoSprite *);	// 0x494
	virtual void ForcePetInBasket(AlpoSprite *);	// 0x498
	virtual void DoBasketAnimation(bool);	// 0x49c
	virtual void DoBasketClipping(bool);	// 0x4a0
	virtual void CleanUpAfterCatFighting(bool);	// 0x4a4
	virtual UAction MapCatFighterMasterToSlave(PetSprite *);	// 0x4a8
	virtual UAction GetCatFighterAction();	// 0x4ac
	virtual XTPoint<int> GetBounceDockPoint(AlpoSprite *, int);	// 0x4b0
	virtual void InitDramaManager();	// 0x4b4
	virtual void IngestSprite(AlpoSprite *);	// 0x4b8
	virtual void PetJustAteSomething(AlpoSprite *);	// 0x4bc
	virtual bool MeetFoodFinickinessRequirement(AlpoSprite *);	// 0x4c0
	virtual AlpoSprite *FindSomethingToEat();	// 0x4c4
	virtual bool AmITooCloseToSprite(AlpoSprite *);	// 0x4c8
	virtual bool IfOffscreenThenAnimateOnscreen();	// 0x4cc
	virtual void ResumeAfterHeld(bool);	// 0x4d0
	virtual void HandleBlinking();	// 0x4d4
	virtual void HandleMiscEnvironment();	// 0x4d8
	virtual void HandleCaseZSort();	// 0x4dc
	virtual void HandleBiorhythms();	// 0x4e0
	virtual void HandleUserTugging();	// 0x4e4
	virtual void HandlePetting();	// 0x4e8
	virtual void HandleSpriteDestroyed(AlpoSprite *, short);	// 0x4ec
	virtual void HandleMiscLayering();	// 0x4f0
	virtual void HandleCatnipped(bool);	// 0x4f4
	virtual XTPoint<int> GetHandBorderPoint();	// 0x4f8
	virtual void SetHandBorderPoint(XTPoint<int>, int, int);	// 0x4fc
	virtual bool ComputeJumpDownPoint(XTPoint<int> &);	// 0x500
	virtual void HandleLedgeMoveDuringJump();	// 0x504
	virtual void HandleLedgeMoveWhenOnLedge();	// 0x508
	virtual void SetupForJump(int *, int *, PetState *);	// 0x50c
	virtual void PutUtilityAtJumpOnEdge(const XTSmartPtr<Ledge *> &, EdgeName);	// 0x510
	virtual EdgeName PutUtilityAtClosestEdge();	// 0x514
	virtual XTRect<int, long> GetJumpOnSpriteRect(AlpoSprite *, EdgeName);	// 0x518
	virtual bool CanWeClimbInThisDirection(int);	// 0x51c
	virtual ScreenArea GetSpriteScreenArea(AlpoSprite *);	// 0x520
	virtual bool IsLocomotionTargetReached(AlpoSprite *);	// 0x524
	virtual bool GetOnscreenIfNeeded(XTPoint<int> *);	// 0x528
	virtual void TargetACornerToAvoidSprite(AlpoSprite *, XTPoint<int> *);	// 0x52c
	virtual void BumpAnyToys();	// 0x530
	virtual bool CheckForCustomLocomoteConditions();	// 0x534
	virtual int GetNumFramesInJumpOrSkid(UAction);	// 0x538
	virtual bool ComputeCatchToyStuff(XTPoint<int>, XTPoint<int>, UAction *, XTPoint<int> *, UAction);	// 0x53c
	virtual bool CheckForBlendAlign();	// 0x540
	virtual XTPoint<int> GetMyLocomoteFuturePt(int);	// 0x544
	virtual void StartLocomotionLayering(UAction);	// 0x548
	virtual void StopLocomotionLayering();	// 0x54c
	virtual void DoLocomoteHeadTracking(int);	// 0x550
	virtual UAction GetPostureLayerToDo() { return (UAction)0; }	// 0x554
	virtual bool AmILoyalToSomeoneElse(PetSprite *);	// 0x558
	virtual bool AmIFertile();	// 0x55c
	virtual bool AreWeDestinedToBeInLove(PetSprite *);	// 0x560
	virtual bool GetFreeLoveMode(PetSprite *);	// 0x564
	virtual int GetMyCompatibilityWithYou(PetSprite *);	// 0x568
	virtual int GetOurCombinedCompatibility(PetSprite *);	// 0x56c
	virtual bool MutualHorniness(PetSprite *);	// 0x570
	virtual bool AreWeIncestuous(PetSprite *);	// 0x574
	virtual bool AreEitherOfUsParents(PetSprite *);	// 0x578
	virtual int GetCourtshipRate(PetSprite *);	// 0x57c
	virtual void ModifyCourtshipStage(PetSprite *, bool);	// 0x580
	virtual long ComputeMatchmakerID();	// 0x584
	virtual bool AmIYourFather(PetSprite *);	// 0x588
	virtual bool AmIYourMother(PetSprite *);	// 0x58c
	virtual bool AmIYourSibling(PetSprite *);	// 0x590
	virtual UAction GetNipperAction();	// 0x594
	virtual void CleanUpAfterNipping(bool);	// 0x598
	virtual UAction MapNipperMasterToSlave(PetSprite *);	// 0x59c
	virtual void InitPettingModes();	// 0x5a0
	virtual int WhichBallBeingPet();	// 0x5a4
	virtual void DefuzzPet();	// 0x5a8
	virtual void PetRegionSwitch(PettingRegion);	// 0x5ac
	virtual void SetPettingMode(PettingMode);	// 0x5b0
	virtual PettingMode GetPettingModeHistory(int);	// 0x5b4
	virtual bool IsPetGettingMoreIntimate();	// 0x5b8
	virtual PettingRegion WhichRegionBeingPet();	// 0x5bc
	virtual int GetCursorMovement();	// 0x5c0
	virtual bool HasUserStoppedPetting();	// 0x5c4
	virtual void CleanUpAfterPetting();	// 0x5c8
	virtual PetReaction GetBadPetReaction();	// 0x5cc
	virtual void UpdatePettingCursor();	// 0x5d0
	virtual void UpdatePettingFuzz();	// 0x5d4
	virtual bool CanGoToSleepAfterPetting();	// 0x5d8
	virtual bool AmIPetting();	// 0x5dc
	virtual void HandleSocialAwareness();	// 0x5e0
	virtual void StopAnySocialDiversion();	// 0x5e4
	virtual void ResumeSocialDiversion() { m_internals.m_009c = true; }	// 0x5e8
	virtual long GetFrameLastNoticed(short);	// 0x5ec
	virtual void SetFrameLastNoticed(short, long);	// 0x5f0
	virtual void InfectOthers(bool);	// 0x5f4
	virtual int GetSwatMissDistance();	// 0x5f8
	virtual TargetHeight GetTargetHeight(AlpoSprite *, int);	// 0x5fc
	virtual void TuggeeBecomesTugger(AlpoSprite *);	// 0x600
	virtual void CleanUpAfterTugging(bool);	// 0x604
	virtual void TuggeeDraw(AlpoSprite *);	// 0x608
	virtual void EndUserTugToyTugging();	// 0x60c
	virtual void HandleVoiceRecognition();	// 0x610
	virtual void ReactToVoiceInterpretation(WordConceptIndex);	// 0x614
	virtual void CleanUpAfterWrestling(bool);	// 0x618
	virtual UAction MapWrestlerMasterToSlave(PetSprite *);	// 0x61c
	virtual UAction MapWrestlerSlaveToMaster(PetSprite *);	// 0x620
	virtual UAction GetWrestlerAction();	// 0x624
	virtual void BeContactedBySprite4(AlpoSprite *, int, UAction, bool);	// 0x628
	virtual void BeOnLedge1(const XTSmartPtr<Ledge *> &);	// 0x62c
	virtual void BePaintedBySprite1(AlpoSprite *);	// 0x630
	virtual void BeSprayedBySprite3(AlpoSprite *, UAction, bool);	// 0x634
	virtual void BlendDockToSprite1(AlpoSprite *);	// 0x638
	virtual void BounceContactDockToSprite2(AlpoSprite *, UAction);	// 0x63c
	virtual void BounceDockToSprite2(AlpoSprite *, int);	// 0x640
	virtual void BounceDockToSpriteHeldBySprite2(AlpoSprite *, AlpoSprite *);	// 0x644
	virtual void BounceToRotation1(int);	// 0x648
	virtual void CarryPetDockToPet1(AlpoSprite *);	// 0x64c
	virtual void CatFight2(AlpoSprite *, bool);	// 0x650
	virtual void CatMoment0();	// 0x654
	virtual void CatStalkSprite1(AlpoSprite *);	// 0x658
	virtual void Conceive2(UAction, AlpoSprite *);	// 0x65c
	virtual void CrawlToSprite1(AlpoSprite *);	// 0x660
	virtual void DropSprite2(UAction, AlpoSprite *);	// 0x664
	virtual void EatCapturedSprite0();	// 0x668
	virtual void EatDrinkFromBowl1(AlpoSprite *);	// 0x66c
	virtual void EatFromHand0();	// 0x670
	virtual void EnterPetDoor0();	// 0x674
	virtual void EyeTrackSprite1(AlpoSprite *);	// 0x678
	virtual void GimmeSpace0();	// 0x67c
	virtual void InBasket3(AlpoSprite *, bool, bool);	// 0x680
	virtual void JumpOnAndRideSprite1(AlpoSprite *);	// 0x684
	virtual void JumpToCeiling1(AlpoSprite *);	// 0x688
	virtual void JumpToClosestEdgeAndClimb0();	// 0x68c
	virtual void JumpToEdgeAndClimb2(EdgeName, bool);	// 0x690
	virtual void JumpToLedge2(const XTSmartPtr<Ledge *> &, EdgeName);	// 0x694
	virtual void JumpToSpriteLedge2(AlpoSprite *, EdgeName);	// 0x698
	virtual void LeanOnLedge2(const XTSmartPtr<Ledge *> &, AlpoSprite *);	// 0x69c
	virtual void LocomoteToPoint2(int, int);	// 0x6a0
	virtual void LocomoteToSprite1(AlpoSprite *);	// 0x6a4
	virtual void LookAroundAtToys1(UAction);	// 0x6a8
	virtual void LookAtSprite1(AlpoSprite *);	// 0x6ac
	virtual void LookAtUserEarCock();	// 0x6b0
	virtual void MountSprite1(AlpoSprite *);	// 0x6b4
	virtual void NipAtPet2(AlpoSprite *, bool);	// 0x6b8
	virtual void PickUpSprite4(AlpoSprite *, UAction, AlpoSprite *, bool);	// 0x6bc
	virtual void PlayCatAction4(int, bool, AlpoSprite *, AlpoSprite *);	// 0x6c0
	virtual void PlayDogAction4(int, bool, AlpoSprite *, AlpoSprite *);	// 0x6c4
	virtual void PlayDogSleepWalkAction4(int, bool, AlpoSprite *, AlpoSprite *);	// 0x6c8
	virtual void PlayUAction4(UAction, bool, AlpoSprite *, AlpoSprite *, bool);	// 0x6cc
	virtual void PlayMaltoUAction4(UAction, UAction, bool, AlpoSprite *);	// 0x6d0
	virtual void PounceOnSprite1(AlpoSprite *);	// 0x6d4
	virtual void PreStalkSprite1(AlpoSprite *);	// 0x6d8
	virtual void RegrabSprite1(AlpoSprite *);	// 0x6dc
	virtual void RideOnSprite1(AlpoSprite *);	// 0x6e0
	virtual void SitOnSpriteLedge1(AlpoSprite *);	// 0x6e4
	virtual void SkidorJumpDockToSprite2(AlpoSprite *, UAction);	// 0x6e8
	virtual void SnagPounceOnSprite1(AlpoSprite *);	// 0x6ec
	virtual void StealToyFromSprite1(AlpoSprite *);	// 0x6f0
	virtual void SuckleSprite1(AlpoSprite *);	// 0x6f4
	virtual void SwatSprite1(AlpoSprite *);	// 0x6f8
	virtual void ThrowSprite1(UAction);	// 0x6fc
	virtual void TossSpriteWithPet2(AlpoSprite *, AlpoSprite *);	// 0x700
	virtual void TugOfWarWithSprite1(AlpoSprite *);	// 0x704
	virtual void UserTugSprite1(AlpoSprite *);	// 0x708
	virtual void WaitAndWatchSprite3(AlpoSprite *, UAction, bool);	// 0x70c
	virtual void WrestlePet2(AlpoSprite *, bool);	// 0x710
	virtual PetState GetPetCurrentState1(AlpoSprite *) const;	// 0x714
	virtual int GetPetBiorhythm2(const AlpoSprite *, PetBiorhythm) const;	// 0x718
	virtual void SetPetBiorhythm3(AlpoSprite *, PetBiorhythm, int) const;	// 0x71c
	virtual void IncrementPetBiorhythm3(AlpoSprite *, PetBiorhythm, int) const;	// 0x720
	virtual void SetPetIAmCarrying(PetSprite *);	// 0x724
	virtual PetSprite *GetPetIAmCarrying() const { return m_internals.m_carrying; }	// 0x728
	virtual void ResetLocomoteVariables0();	// 0x72c
	virtual void ResetDockingVariables0();	// 0x730
	virtual void ResetPickUpVariables0();	// 0x734
	virtual EdgeName TryToTargetAnEdge6(EdgeName, bool, XTPoint<int> *, int *, int *, const XTSmartPtr<Ledge *> &);	// 0x738
	virtual void PotatoBug2(int, int);	// 0x73c
	virtual int CountHoardedObjects(XTPoint<int>);	// 0x740
	virtual void SnootyNose();	// 0x744
	virtual bool AmINeverAfraid();	// 0x748
	virtual void GetSpriteRelationship(AlpoSprite *, RelationshipType &, bool);	// 0x74c
	virtual void SetFreshPetAffinity(PetSprite *);	// 0x750
	virtual AlpoSprite *GetFavoriteToy();	// 0x754
	virtual void PrintRelationships();	// 0x758
	virtual void PrintPhenotype();	// 0x75c
	virtual void EmotionHappy(EmotionToken &);	// 0x760
	virtual void EmotionSad(EmotionToken &);	// 0x764
	virtual void EmotionAnger(EmotionToken &);	// 0x768
	virtual void EmotionFear(EmotionToken &);	// 0x76c
	virtual void EmotionCrave(EmotionToken &);	// 0x770
	virtual void EmotionJealous(EmotionToken &);	// 0x774
	virtual void EmotionShame(EmotionToken &);	// 0x778
	virtual void PushEvent(EventName, AlpoSprite *, AlpoSprite *);	// 0x77c
	virtual void HandleEvents();	// 0x780
	virtual bool IsThisATrainableTreat(AlpoSprite *);	// 0x784
	virtual bool HandleOnLedge(EventToken &);	// 0x788
	virtual void EventAphrodisiac(EventToken &, int);	// 0x78c
	virtual void EventBackgroundChange(EventToken &, int);	// 0x790
	virtual void EventCamera(EventToken &, int);	// 0x794
	virtual void EventClothed(EventToken &, int);	// 0x798
	virtual void EventCursor(EventToken &, int);	// 0x79c
	virtual void EventDisciplineToy(EventToken &, int);	// 0x7a0
	virtual void EventIngested(EventToken &, int);	// 0x7a4
	virtual void EventLedgesRemoved(EventToken &, int);	// 0x7a8
	virtual void EventLoudNoise(EventToken &, int);	// 0x7ac
	virtual void EventMedicine(EventToken &, int);	// 0x7b0
	virtual void EventOverDisciplined(EventToken &, int);	// 0x7b4
	virtual void EventPaint(EventToken &, int);	// 0x7b8
	virtual void EventPet(EventToken &, int);	// 0x7bc
	virtual void EventTreat(EventToken &, int);	// 0x7c0
	virtual void EventUnfamiliarSprite(EventToken &, int);	// 0x7c4
	virtual void EventVoiceCommand(EventToken &, int);	// 0x7c8
	virtual void EventWateringCan(EventToken &, int);	// 0x7cc
	virtual bool AlreadyInvolvedWith(AlpoSprite *, EventName, bool);	// 0x7d0
	virtual bool IsPetInAnAlignmentGoal(PetSprite *);	// 0x7d4
	virtual bool AmIOKToDoStuff();	// 0x7d8
	virtual void GotPlayedWith();	// 0x7dc
	virtual bool IFeelOKAbout(AlpoSprite *);	// 0x7e0
	virtual bool IFeelFinickyAbout(AlpoSprite *);	// 0x7e4
	virtual int ChanceOfInteractingWithNearbyPet();	// 0x7e8
	virtual void SetNeglectedThresholds();	// 0x7ec
	virtual void RunGoalDiagnostics();	// 0x7f0
	virtual PetGoalName MapGoal(PetGoalName) const;	// 0x7f4
	virtual PetPlanName MapPlan(PetPlanName) const;	// 0x7f8
	virtual PetState MapState(PetState) const;	// 0x7fc
	virtual void StandardFaceToFaceGoalLogic(GoalToken &, UAction, UAction, int);	// 0x800
	virtual void SetupFaceToFaceMaltoscript(GoalToken &, int, EventName, int);	// 0x804
	virtual void StartFaceToFaceMaltoscript(GoalToken &, UAction, UAction);	// 0x808
	virtual int MCIFilter(int, CharacterSprite &, GoalSearchContext, EventName, int &, XTSmartPtr<AlpoSprite *> &, XTSmartPtr<AlpoSprite *> &, int &, int &, int &, RelationshipRange, EventName);	// 0x80c
	virtual bool MatchRelationships(XTSmartPtr<AlpoSprite *> &, RelationshipRange, bool);	// 0x810
	virtual bool MatchRelationshipRangeCheck(RelationshipRange, bool);	// 0x814
	virtual void MakeVocalSound(AlpoSprite *);	// 0x818
	virtual void MapAndPlayPetSound(PetSoundType);	// 0x81c
	virtual UAction MapPetSound(PetSoundType);	// 0x820
	virtual void SetPurring(PurrLevel);	// 0x824
	virtual AlpoSprite *FindABouncyBallishProp();	// 0x828
	virtual AlpoSprite *FindAFetchProp();	// 0x82c
	virtual AlpoSprite *FindAFoodProp();	// 0x830
	virtual AlpoSprite *FindBouncyBallishPropNearSprite(AlpoSprite *);	// 0x834
	virtual AlpoSprite *GenericFindToyMatch(const Match &, bool);	// 0x838
	virtual AlpoSprite *GenericFindDesktopToyMatch(const Match &, bool);	// 0x83c
	virtual AlpoSprite *FindBuryToy();	// 0x840
	virtual AlpoSprite *FindChewToy();	// 0x844
	virtual AlpoSprite *FindPlayToy();	// 0x848
	virtual AlpoSprite *FindSweetKindToy();	// 0x84c
	virtual AlpoSprite *FindGroomVanityToy();	// 0x850
	virtual AlpoSprite *FindChildToy();	// 0x854
	virtual AlpoSprite *FindSmallDesktopToy();	// 0x858
	virtual AlpoSprite *FindRomanticToy();	// 0x85c
	virtual AlpoSprite *FindFetchToy();	// 0x860
	virtual AlpoSprite *FindRideableToy();	// 0x864
	virtual AlpoSprite *FindSharpenableToy();	// 0x868
	virtual AlpoSprite *FindSniffableToy();	// 0x86c
	virtual AlpoSprite *FindAttackableToy();	// 0x870
	virtual AlpoSprite *FindTossToy();	// 0x874
	virtual AlpoSprite *FindTugToy();	// 0x878
	virtual AlpoSprite *FindFetchPartner();	// 0x87c
	virtual AlpoSprite *FindTugPartner();	// 0x880
	virtual void DebugFindToy();	// 0x884
	virtual void InitTrickMemory();	// 0x888
	virtual void PrintTrickMemory();	// 0x88c
	virtual void GetTrickToDo(AlpoSprite *, GestureType, AlpoSprite *, PetPlanName *, int *, int *);	// 0x890
	virtual TrickMemoryType *GetRandomNewTrickForThisGesture(GestureType);	// 0x894
	virtual void LearnTrick(bool);	// 0x898
	virtual int GetCurrentLearningRate(bool);	// 0x89c
	virtual GestureType GetCurrentGesture();	// 0x8a0
	virtual void HandleRewarded(AlpoSprite *, AlpoSprite *, bool, bool);	// 0x8a4
	virtual void HandleDisciplined(AlpoSprite *, AlpoSprite *, bool);	// 0x8a8
	virtual void LearnByReinforcement(GoalToken &, bool, bool, bool);	// 0x8ac
	virtual int MapFromUNeutral(UNeutral);	// 0x8b0
	virtual void PushUAction(UAction);	// 0x8b4
	virtual int MapFromUAction(UAction);	// 0x8b8
	virtual void PushCatAction(int);	// 0x8bc
	virtual void PushDogAction(int);	// 0x8c0
	virtual void PushLayeredUAction(UAction, int, int);	// 0x8c4
	virtual void PushCatLayeredAction(int, int, int);	// 0x8c8
	virtual void PushDogLayeredAction(int, int, int);	// 0x8cc
	virtual int MapBreedSpecificAction(UAction) = 0;	// 0x8d0
	virtual bool IsThisADogLieDownNeutral(int);	// 0x8d4
	virtual void PetGetsTiredAndHungry(int, int);	// 0x8d8
	virtual AlpoSprite *FindSleepToy(const pfvector<AlpoSprite *, char const *> &);	// 0x8dc
	virtual bool CanISoundAdult() const;	// 0x8e0
	virtual void LoadPetBiorhythms();	// 0x8e4
	virtual void LoadLinezFileStuff(const char *);	// 0x8e8
	virtual void UpdateLinezFileStuff();	// 0x8ec
	virtual XTPoint<int> GetNosePointIfFacingForward();	// 0x8f0
	virtual XTPoint<int> GetBallPointAfterSimulation(int, int, int, int, XTPoint<int>, int);	// 0x8f4
	virtual int GetMyAdoptedPetIndex(bool) const;	// 0x8f8
	virtual bool GetIsEatableSizeObject(AlpoSprite *);	// 0x8fc
	virtual void FailSafe();	// 0x900
	virtual const Goal *GetActiveGoal();	// 0x904
	virtual void LoadPetzInfo(int);	// 0x908
	virtual void SavePetzInfo(bool);	// 0x90c
	virtual bool SavePetToDisk() const;	// 0x910
	virtual void ResetPet();	// 0x914
	virtual void SwitchToNewEnvironment();	// 0x918
	virtual bool AmIAnAdultToYou(AlpoSprite *) const;	// 0x91c
	virtual bool AmIAChildToYou(AlpoSprite *) const;	// 0x920
	virtual bool AmIOlderThanYou(AlpoSprite *) const;	// 0x924
	virtual bool AmIYoungerThanYou(AlpoSprite *) const;	// 0x928
	virtual bool AmIHostChar() { return m_internals.m_isHostChar; }	// 0x92c
	virtual bool PutUtilityAtMouseHole();	// 0x930
	virtual bool AreAnyMiceOut(bool);	// 0x934
	virtual bool GetPointNearMouseHole(XTPoint<int> *);	// 0x938
	virtual AlpoSprite *GetHoardingSprite();	// 0x93c
	virtual int DetermineDistance(XTPoint<int>, XTPoint<int>);	// 0x940
	virtual XTPoint<int> GetHaulToPoint();	// 0x944
	virtual bool InMySnubCone(AlpoSprite *);	// 0x948
	virtual void KnockRandomToyOffShelf();	// 0x94c
	virtual void BumpNearbyToys();	// 0x950
	virtual AlpoSprite *GetCloseToy(AlpoSprite *);	// 0x954
	virtual XTSmartPtr<Ledge *> GetLedgeNearby();	// 0x958
	virtual void HandleLedgeHasMoved(const Ledge &);	// 0x95c
	virtual int RemoveSpritesWeDontKnowAbout(pfvector<XTSmartPtr<AlpoSprite *>, const char *> &);	// 0x960
	virtual int RemoveRootedSprites(pfvector<XTSmartPtr<AlpoSprite *>, const char *> &);	// 0x964
	virtual bool GetOkToBeGrabbed();	// 0x968
	virtual void EZSetGeneGoalTrait(Genome &, BehaviorTrait, TraitLevel);	// 0x96c
	virtual void EZSetGeneSpriteTrait(Genome &, EAdj, TraitLevel);	// 0x970
	virtual XTRect<int, long> GetSpriteDrawRectLog(AlpoSprite *, int);	// 0x974
	virtual XTPoint<int> GetSpriteDrawPointLog(AlpoSprite *, int);	// 0x978
	virtual void GetOffEdgePoint(CharacterSprite &, XTPoint<int> &) const;	// 0x97c
	virtual void GetAnyOffEdgePoint(CharacterSprite &, XTPoint<int> &) const;	// 0x980
	virtual void ILoveYouMom(PetGoalName);	// 0x984
private:
	virtual void InitNewPetSprite(int);	// 0x988
public:
	short GetDependentID() const { return m_internals.m_dependentID; }
	short GetMotherID() const { return m_internals.m_0afe; }	// guessed name
	virtual void GenerateNewGoal();
	virtual void FilterGoal(int, int *, AlpoSprite *, AlpoSprite *);
	virtual int GetMaxPetEmotionName() const;
	virtual const char *GetEmotionStringName(int) const;
	virtual void DispatchEmotions(EmotionToken &);
	virtual int GetOverallEmotionValue(int) const;
	virtual const char *GetGoalStringName(int) const;
	virtual void DispatchGoals(int, GoalToken &);
	virtual bool MaybeAddPauseGoal(int);
	virtual void CleanUpAfterPreviousGoal();
	virtual const char *GetPlanStringName(int) const;
	virtual void DispatchPlans(PlanToken &);
	void PrintAssociationMatrix();
	virtual int MapFromUBall(UBall);
	virtual bool GetShouldIDoHorizon() const;
	virtual bool GetMustIDoHorizon() const;
	virtual bool GetShouldIDoFootprints() const;
	virtual long HandleCallbacks(CallbackType, long);
	virtual bool AreWeAsleep() const;
	bool IsOffspringDue() const;
	PetSprite *DeliverOffspring();
	static bool Mate(const PetSprite &, PetSprite &);
	virtual void ResetStack(ResetType, int);
	bool AmIYourChild(PetSprite &) const;
	bool AmIYourParent(PetSprite &) const;
	bool CarryBaby();
	void CreateGenome(Genome &);
	PetSprite();
	virtual ~PetSprite();
	void InitPetSprite(const LoadInfo &, EChrz, char *, char *, char *, bool, int);
	virtual void RunClicks();
	virtual void RunUpdate();
	void NewState(PetState);
	virtual void Dispatch(bool, bool);
	virtual void Draw(XTRect<int, long> *, XTRect<int, long> *, XDrawPort *, EStackDraw);
	virtual void DebugDump();
	virtual bool SetShouldIBeDeleted(bool);
	virtual bool GetIsCatz() const = 0;
	virtual bool GetIsDogz() const = 0;
	static int const cHaulDistance;
	// by where m_registryIndex is read and which constants stay in registers (18 goals).
int FilterByRelationship(int index, CharacterSprite &sprite, GoalSearchContext context, EventName event, int &a,
	XTSmartPtr<AlpoSprite *> &first, XTSmartPtr<AlpoSprite *> &second, int &b, int &c, int &d,
	RelationshipRange range, EventName other)
{
	return MCIFilter(index, sprite, context, event, a, first, second, b, c, d, range, other);
}
// guessed name: may a pet of this age do something that is for ...
bool IsAgeRight(bool a, bool newborn, bool infant)
{
	if (m_internals.m_dependentID != -1 && !a)
		return false;
	if (GetIsNewborn() && !newborn)
		return false;
	if (GetIsInfant() && !infant)
		return false;
	return true;
}

	GlobalPetStateMachine *m_3d4c;	// 0x3d4c
	SliderWindow *m_sliderWindow;	// 0x3d50
	GoalManager *m_goalManager;	// 0x3d54
	EmotionManager *m_emotionManager;	// 0x3d58
	CharacterDebugManager *m_3d5c;	// 0x3d5c
	LocomoteType m_locomote;	// 0x3d60
	XTPoint<int> m_hand;	// 0x3dec  guessed name: GetHandBorderPoint of the last frame
	XTPoint<int> m_3df4;	// 0x3df4  GetDrawPoint of the last frame
	XTPoint<int> m_push;	// 0x3dfc  guessed name: how far it pushed the carrying case in the last frame
	int m_3e04;	// 0x3e04
	PetzInternals m_internals;	// 0x3e08
	RecentFlagsType m_recentFlags;	// 0x4910
	ActivitiesType m_activities;	// 0x4944
	XTSmartPtr<Sprite_Util *> m_4ad4;	// 0x4ad4
	XTSmartPtr<Sprite_Util *> m_4ae4;	// 0x4ae4
	XTSmartPtr<Sprite_Util *> m_4af4;	// 0x4af4
	XTSmartPtr<Sprite_Util *> m_4b04;	// 0x4b04
	XTSmartPtr<AlpoSprite *> m_other;	// 0x4b14  the sprite that this one is busy with
	XTSmartPtr<AlpoSprite *> m_second;	// 0x4b24  and a second one
	UAction m_action;	// 0x4b34
	XTSmartPtr<AlpoSprite *> m_4b38;	// 0x4b38
	char m_4b48[0x4];	// 0x4b48  not known
	EventList m_events;	// 0x4b4c
	VoicePhraseHistory m_voicePhrases;	// 0x4b5c
	XTSmartPtr<PetzInfo *> m_petzInfo;	// 0x4b68
	int m_4b78;	// 0x4b78  how often, in many states
	bool m_4b7c;	// 0x4b7c
	XTPoint<int> m_4b80;	// 0x4b80
	XTRect<int, long> m_4b88;	// 0x4b88  where it runs or rolls
	bool m_4b98;	// 0x4b98
	bool m_4b99;	// 0x4b99
	bool m_4b9a;	// 0x4b9a
	int m_4b9c;	// 0x4b9c
	int m_4ba0;	// 0x4ba0
	int m_4ba4;	// 0x4ba4  an angle
	char m_4ba8[8];	// 0x4ba8  not known
	XTSmartPtr<AlpoSprite *> m_4bb0;	// 0x4bb0
	XTSmartPtr<Ledge *> m_4bc0;	// 0x4bc0
	DramaManager m_drama;	// 0x4bd0
	Personality *m_personality;	// 0x4bdc
};

// Guessed name and place. That it is a function is shown by the order of its arguments in
// CheckForValidV3Pet and LoadPetz, which are in two files.
inline PetSprite *NewPet(const char *name, int count)
{
	return dynamic_cast<PetSprite *>(XDownload::DLLNew((ELoadType)0, name, count));
}

#endif
