// A living thing: a pet or the mouse.
// Names of functions and types true, of fields guessed; m_xxxx: its place, use not known.
#ifndef CHARACTERSPRITE_H
#define CHARACTERSPRITE_H

#include "AlpoSprite.h"

class EmotionToken;
class GoalToken;
class Personality;
class PlanToken;
class WatchWindow;
class XBrain;
enum BehaviorTrait;
enum EChrz;
enum FacingDirection;
enum LookMode;
enum PetBiorhythm;

// A place that a pet has marked as its own. Name true.
struct TerritoryMarking {
	TerritoryMarking() { m_id = 0; }

	short m_id;		// 0x00  whose it is, 0: nobody's
	XTPoint<int> m_place;	// 0x04
	int m_strength;		// 0x0c
	bool m_used;		// 0x10  only written
	int m_frame;		// 0x14  when it was made
};

class CharacterSprite : public AlpoSprite {
public:
	virtual ~CharacterSprite() { }
	virtual bool GetIsChrz() const { return true; }
	virtual void GenerateNewGoal() { }	// 0x2dc
	virtual bool MaybeAddPauseGoal(int) { return false; }	// 0x2e0
	virtual void CleanUpAfterPreviousGoal() { }	// 0x2e4
	virtual void FilterGoal(int, int *, AlpoSprite *, AlpoSprite *) { }	// 0x2e8
	virtual int GetOverallEmotionValue(int) const { return 0; }	// 0x2ec
	virtual Personality *GetPersonality() const { return 0; }	// 0x2f0
	virtual pfvector<XBrain, const char *> &GetBiorhythms() = 0;	// 0x2f4
	virtual void DispatchGoals(int, GoalToken &) { }	// 0x2f8
	virtual void DispatchPlans(PlanToken &) { }	// 0x2fc
	virtual void DispatchEmotions(EmotionToken &) { }	// 0x300
	virtual const char *GetGoalStringName(int) const { return 0; }	// 0x304
	virtual const char *GetPlanStringName(int) const { return 0; }	// 0x308
	virtual const char *GetEmotionStringName(int) const { return 0; }	// 0x30c
	virtual int GetMaxPetEmotionName() const { return 0; }	// 0x310
	virtual bool AreWeAsleep() const { return false; }	// 0x314
	virtual int GetDistanceToSprite1(AlpoSprite *) const;	// 0x318
	virtual XTPoint<int> GetSpriteLocation1(AlpoSprite *) const;	// 0x31c
	virtual int GetAngleBetweenSprites2(AlpoSprite *, AlpoSprite *) const;	// 0x320
	virtual int GetDistanceFromPointToSprite2(XTPoint<int>, AlpoSprite *) const;	// 0x324
	virtual int GetSpriteSpeed1(AlpoSprite *) const;	// 0x328
	virtual XTRect<int, long> GetSpriteDrawRect1(AlpoSprite *) const;	// 0x32c
	virtual bool IsSpriteBeingHeldByAPetOrMouse1(AlpoSprite *) const;	// 0x330
	virtual bool IsSpriteBeingHeldByCursor1(AlpoSprite *) const;	// 0x334
	virtual bool IsSpriteBeingHeldBySprite2(AlpoSprite *, AlpoSprite *) const;	// 0x338
	virtual bool IsSpriteBeingHeldByThisPetOrMouse2(AlpoSprite *, AlpoSprite *) const;	// 0x33c
	virtual AlpoSprite *GetSpriteHoldingSprite1(AlpoSprite *) const;	// 0x340
	virtual AlpoSprite *GetWhatThisSpriteIsHolding1(AlpoSprite *) const;	// 0x344
	virtual int GetSecondsSinceFrame(long) const;	// 0x348
	virtual bool IsSpriteInShelf1(AlpoSprite *) const;	// 0x34c
	virtual bool IsShelfMinimized0() const;	// 0x350
	virtual bool IsShelfHere0() const;	// 0x354
	virtual bool IsSpriteJuxtaposedWithShelf1(AlpoSprite *, bool);	// 0x358
	virtual bool IsSpriteInContainer1(AlpoSprite *) const;	// 0x35c
	virtual bool IsSpriteInStrongContainer1(AlpoSprite *) const;	// 0x360
	virtual bool IsSpriteInThisContainer2(AlpoSprite *, AlpoSprite *) const;	// 0x364
	virtual bool IsSpriteAboveHorizon1(AlpoSprite *) const;	// 0x368
	virtual bool IsPointAboveHorizon1(XTPoint<int>) const;	// 0x36c
	virtual bool AmIAttachedToSprite1(AlpoSprite *) const;	// 0x370
	virtual bool AmIOverlappingWithSprite1(AlpoSprite *) const;	// 0x374
	virtual int GetSpriteRotation1(AlpoSprite *) const;	// 0x378
	virtual void GetGoalInfo5(AlpoSprite *, int *, int *, AlpoSprite **, AlpoSprite **) const;	// 0x37c
	virtual int PtToPtAngle(XTPoint<int> *, XTPoint<int> *) const;	// 0x380
	virtual AlpoSprite *__cdecl MyGet1AlpoByAdj(bool, AlpoSprite *, ...) const;	// 0x384
	virtual int GetAllToys(bool, AlpoSprite *, pfvector<XTSmartPtr<AlpoSprite *>, const char *> &, bool, bool);	// 0x388
	virtual ScriptDialogState GetScriptDialogState() const;	// 0x38c
	virtual bool IsSafeToAttachSprite(AlpoSprite *, int, int) const;	// 0x390
	virtual bool IsPositionSafeToAttachSprite(AlpoSprite *, int, int) const;	// 0x394
	virtual void AttachSprite(AlpoSprite *, int, E3DToyAttach, int, AlpoSprite *, bool, EStackMode);	// 0x398
	virtual bool CanIPounce() const;	// 0x39c
	virtual bool CanISnagHang() const;	// 0x3a0
	virtual void DetachSprites(int, int);	// 0x3a4
	virtual void EnterBackyard();	// 0x3a8
	virtual void LookAtRandomPoint();	// 0x3ac
	virtual void LookForward();	// 0x3b0
	virtual void LookAtUser();	// 0x3b4
	virtual void ResetEyelids();	// 0x3b8
	virtual void EyesNormal();	// 0x3bc
	virtual void EyesClosed();	// 0x3c0
	virtual void EyesWideOpen();	// 0x3c4
	virtual void EyesSad();	// 0x3c8
	virtual void EyesMean();	// 0x3cc
	virtual void EyesPleased();	// 0x3d0
	virtual void EyesTired();	// 0x3d4
	virtual void GetOrientationInfo(int, XTPoint<int> *, AlpoSprite *, XTPoint<int> *, FacingDirection *, XTPoint<int> *);	// 0x3d8
	virtual bool ArePointsTooFarApart(XTPoint<int>, XTPoint<int>, int) const;	// 0x3dc
	virtual XTPoint<int> GetAndrewFuturePoint(int, XTPoint<int>, XTPoint<int>);	// 0x3e0
	virtual XTPoint<int> ProjectPointGivenRotation(XTPoint<int>, int, XTPoint<int>, bool);	// 0x3e4
	virtual bool AreWeNearPetDoor() const;	// 0x3e8
	virtual bool GetStrongestTerritoryMarking(XTPoint<int> *);	// 0x3ec
	virtual void SetTerritoryMarking(XTPoint<int>, int);	// 0x3f0
	virtual AlpoSprite *GetHoleToBuryInto();	// 0x3f4
	virtual AlpoSprite *GetHoleToDigUp();	// 0x3f8
	virtual AlpoSprite *GetBasketNearby();	// 0x3fc
	virtual AlpoSprite *GetNewSSProp();	// 0x400
	virtual void ReturnSSProp();	// 0x404
	virtual bool IsUserHoldingBrush() const;	// 0x408
	virtual AlpoSprite *GetPillowWeWereDroppedOn();	// 0x40c
	virtual int MapBiorhythmToRange(PetBiorhythm, int, int);	// 0x410
	virtual int MapTraitToRange(BehaviorTrait, int, int);	// 0x414
	virtual int GetTraitValue2(const CharacterSprite *, BehaviorTrait);	// 0x418
	virtual void IncrementTraitValue3(const CharacterSprite *, BehaviorTrait, int);	// 0x41c
	virtual void DecrementTraitValue3(const CharacterSprite *, BehaviorTrait, int);	// 0x420
	virtual bool GetOtherPetSprites(pfvector<XTSmartPtr<CharacterSprite *>, const char *> &, EChrz) const;	// 0x424
	virtual bool GetOtherSuitablePet(XTSmartPtr<CharacterSprite *> &, EChrz) const;	// 0x428
	virtual LookMode GetFreeToAutoLook() const { return m_freeToAutoLook; }	// 0x42c
	virtual bool GetFreeToAutoMood() const { return m_freeToAutoMood; }	// 0x430
	virtual bool GetFreeToAutoTalk() const { return m_freeToAutoTalk; }	// 0x434
	virtual bool IsMicOn() const;	// 0x438
	bool AmICatlike() const { return GetAdjValue((EAdj)1) == 0; }
	bool AmIDoglike() const { return GetAdjValue((EAdj)1) == 1; }	// guessed name
	virtual XSprite *GetSpritePtrFromGenericType(EScriptSpriteToken) const;
	static int Map0To100ToRange(int, int, int);
	static int MapValueTo0To100Range(int, int, int);
	static int GetPetDistanceSort(const void *, const void *);
	virtual void DoPhysics();
	static pfarray<TerritoryMarking, 2> s_TerritoryMarkings;
	static XTSmartPtr<CharacterSprite *> s_DistanceSortReference;

	bool m_3c68;	// 0x3c68
	int m_3c6c;	// 0x3c6c
	int m_3c70;	// 0x3c70
	int m_3c74;	// 0x3c74  from here to 0x3c98 for docking
	int m_3c78;	// 0x3c78
	bool m_3c7c;	// 0x3c7c
	int m_3c80;	// 0x3c80  ?
	int m_3c84;	// 0x3c84  ?
	int m_3c88;	// 0x3c88
	XTPoint<int> m_3c8c;	// 0x3c8c
	int m_3c94;	// 0x3c94
	bool m_3c98;	// 0x3c98
	int m_contactAngle;	// 0x3c9c  how the pet is turned when a contact begins; name guessed
	XTPoint<int> m_3ca0;	// 0x3ca0
	XTPoint<int> m_dockPlace;	// 0x3ca8  the ball of the other one that is docked to; name guessed
	XTPoint<int> m_carryPlace;	// 0x3cb0  the same when a pet is carried; name guessed
	int m_3cb8;	// 0x3cb8
	int m_3cbc;	// 0x3cbc  ?
	int m_3cc0;	// 0x3cc0
	int m_3cc4;	// 0x3cc4
	int m_3cc8;	// 0x3cc8
	XTPoint<int> m_3ccc;	// 0x3ccc  where to go
	int m_3cd4;	// 0x3cd4  the turn to end with
	XTSmartPtr<CharacterSprite *> m_3cd8;	// 0x3cd8
	int m_3ce8;	// 0x3ce8
	WatchWindow *m_watchWindow;	// 0x3cec
	WatchWindow *m_watchWindow2;	// 0x3cf0
	LookMode m_freeToAutoLook;	// 0x3cf4
	bool m_freeToAutoMood;	// 0x3cf8
	bool m_freeToAutoTalk;	// 0x3cf9
	char m_3cfa[0xe];	// 0x3cfa  not known
};

#endif
