// A sprite moved by a script: a pet, a toy, the hand.
// Names of functions and types true, of fields guessed; m_xxxx: its place, use not known.
#ifndef SCRIPTSPRITE_H
#define SCRIPTSPRITE_H

#include "XSprite.h"
#include "XFudger.h"
#include "BallState.h"
#include "DualArray.h"
#include "XBallz.h"

class Stack;
enum CallbackType;
enum CueType;
enum EBFF;
enum EScriptSpriteToken;
enum EShiftMode;
enum FudgerType;
enum HeadTrackMode;
enum ResetType;
enum ScriptDialogState;
enum ScriptSpriteInitMode;
enum UBall;

// Guessed: that these four numbers are a structure. They stand at a place not divisible by 4, so what holds them
// is packed.
#pragma pack(push, 2)
struct ScriptPlace {
	int m_0;
	int m_4;		// -12 at the start
	int m_8;		// -11 at the start
	int m_c;
};
#pragma pack(pop)

class ScriptSprite : public XSprite {
public:
	virtual void ResetStack(ResetType, int);	// 0x084
	virtual void ResetParams();	// 0x088
	virtual void InvalidateBallState();	// 0x08c
	virtual void __cdecl PushScriptElements(long, ...);	// 0x090
	virtual int GetLayeredFramesRemaining(int) const;	// 0x094
	virtual int GetNumFramesRemainingInCurAction() const;	// 0x098
	virtual void GetFirstAndLastFrames(int *, int *) const;	// 0x09c
	virtual void StopWaitingForOtherPet(ScriptSprite *);	// 0x0a0
	virtual void PushScript(const long *, int, Stack *);	// 0x0a4
	virtual int GetNumDialogElements(long);	// 0x0a8
	virtual int PushStoredAction(long, int, bool);	// 0x0ac
	virtual void ResetAllLayeredActions();	// 0x0b0
	virtual void ResetLayeredAction(int);	// 0x0b4
	virtual void PushLayeredAction(long, int, int, int, int);	// 0x0b8
	virtual void SupressNextAutoTransition();	// 0x0bc
	virtual void SetTargetLocation(XTPoint<int> *);	// 0x0c0
	virtual void SetHeadTarget(XTPoint<int> *, int);	// 0x0c4
	virtual void SetEyesTarget(XTPoint<int> *);	// 0x0c8
	virtual void MakeFocusRect(XTRect<int, long> *, XTPoint<int> *, int, int, int);	// 0x0cc
	virtual void MakeFocusRectBall(XTRect<int, long> *, int, int, int, int);	// 0x0d0
	virtual void SetHeft(int heft) { m_heft = heft; }	// 0x0d4
	virtual void SetTargetSprite(XSprite *sprite) { m_target = sprite; }	// 0x0d8
	virtual void SetHeadTracking(bool, XSprite *, HeadTrackMode, int, bool);	// 0x0dc
	virtual void SetEyesTracking(XSprite *);	// 0x0e0
	virtual void DoLocationClipping(XTRect<int, long> *);	// 0x0e4
	virtual int MapFromUBall(UBall) { return 0; }	// 0x0e8
	virtual bool GetIfPawIsInAir(EBFF);	// 0x0ec
	virtual void CheckForFootstepCues(unsigned long);	// 0x0f0
	virtual XTPoint<int> SetBallPoint(int, XTPoint<int>);	// 0x0f4
	virtual XTPoint<int> GetBallPoint(int);	// 0x0f8
	virtual ScriptSprite *SetControlSprite(ScriptSprite *, EShiftMode, EStackMode, int, int);	// 0x0fc
	virtual ScriptSprite *GetControlSprite() const { return m_controlled; }	// 0x100
	virtual ScriptSprite *EndControlSprite();	// 0x104
	virtual void UpdateShiftSprite();	// 0x108
	virtual void Shift(XTPoint<int>);	// 0x10c
	virtual void SetXYZRotation(int, int, int, bool);	// 0x110
	virtual void GetXYZRotation(int *, int *, int *) const;	// 0x114
	virtual XSprite *GetSpritePtrFromGenericType(EScriptSpriteToken) const { return 0; }	// 0x118
	void InitBallStates()
	{
		m_ballState.Clear();
		m_nextBallState.Clear();
		m_2d49 = true;
	}
	virtual long HandleCallbacks(CallbackType, long);	// 0x11c
	virtual void AdvanceToNextBallState(bool);	// 0x120
	virtual void UpdateFudgers();	// 0x124
	virtual void UpdateSwing();	// 0x128
	virtual void PopStackList();	// 0x12c
	virtual void PushStackList();	// 0x130
	virtual bool GetHasRemoveDownloadActionReqest() { return m_hasRemoveDownloadActionReqest; }	// 0x134
	void RequestRemoveDownloadAction() { m_3388 = false; m_hasRemoveDownloadActionReqest = true; }	// guessed name
	ScriptSprite();
	virtual ~ScriptSprite();
	virtual ScriptSprite *Clone(bool) const;
	virtual void RestoreFromClone(const XSprite *);
	void CloneCopy(const ScriptSprite &);
	void SaveEnvironment(bool);
	void RestoreEnvironment();
	ScriptSprite *GetOtherPetPtr_NoNull();
	ScriptSprite *GetOtherPetPtr_CanReturnNull();
	void InitScriptSprite(const char *, const Linez &, const char *, long, ScriptSpriteInitMode);
	void InitScriptSprite(const char *, const Linez &, const char *, long);
	int ScriptRand();
	bool LoadDownloadedScripts(const char *, bool, const XLibraryList *);
	void UnloadDownloadedScripts();
	void LoadScripts(const char *, const char *, unsigned const char *, int);
	bool IsCued(CueType) const;
	bool IsLayerCued(CueType) const;
	void SetLastScriptIndex(int, int);
	virtual void SetClean();
	int GetGlueBall(int) const;
	void ResetHeadEyes();
	void ResetEyes();
	virtual XTPoint<int> GetHoldPoint() const;
	int PopScriptOnHoldPoint();
	bool BuildTransition(long *, int, int);
	bool PushTransitionToNeutralPos(int);
	bool PushTransitionToAction(long);
	long ReadNextScriptNumber(const long **);
	void UpdateRequestedFudgerList(FudgerType);
	void InitializeThrowRequest(XTRect<int, long> *);
	void ProcessAlignRequest(XTRect<int, long> *);
	void InitializeAlignRequest(XTRect<int, long> *);
	int GetStackRemaining() const;
	virtual void Draw(XTRect<int, long> *, XTRect<int, long> *, XDrawPort *, EStackDraw);
	int WalkFramesBackwards(Stack *, int);
	void SkipToEndOfLoop(Stack *);
	void PopScriptLight();
	int PopScript();
	bool HandleSoundVerb(int, Stack *);
	XTPoint<int> GetUBallPoint(UBall ball) { return GetBallPoint(MapFromUBall(ball)); }	// guessed name
	long GetTransition(const int &from, const int &to) { return m_transitions(from, to); }	// guessed name, 0: none
	int GetNeutral() const { return m_neutral; }	// guessed name
	void SetSwingSprite(ScriptSprite *sprite) { m_3358 = sprite; }	// guessed name; that it is a call is supported by NewState and DoMouseDangling
	// The three names are guessed. That they are functions is supported by SetControlSprite and EndControlSprite, which
	// match only with them: what is called there and what stands in place depends on the number of inline calls.
	void Set3300(ScriptSprite *sprite) { m_3300 = sprite; }
	void Set3310(int ball) { m_3310 = ball; }
	void Set3314(ScriptSprite *sprite) { m_3314 = sprite; }

	char m_01cc[0x4];	// 0x01cc  not known
	XTPoint<int> m_01d0;	// 0x01d0  where its middle was in the last picture
	ScriptDialogState m_dialogState;	// 0x01d8
	char m_01dc[0x4];	// 0x01dc  not known
	pfarray<Fudger, 59> m_fudgers;	// 0x01e0  index: FudgerType, names in docs/classes/enums.csv
	pfarray<Fudger *, 59> m_requestedFudgers;	// 0x2c48  those the running command is for, the others 0
	bool m_2d34;	// 0x2d34
	bool m_2d35;	// 0x2d35
	bool m_2d36;	// 0x2d36
	bool m_2d37;	// 0x2d37
	bool m_2d38;	// 0x2d38  ?
	bool m_2d39;	// 0x2d39  ?
	bool m_2d3a;	// 0x2d3a
	int m_2d3c;	// 0x2d3c  ?
	double m_pendulumFriction;	// 0x2d40
	bool m_2d48;	// 0x2d48
	bool m_2d49;	// 0x2d49
	int m_2d4c;	// 0x2d4c  ?
	int m_2d50;	// 0x2d50
	int m_2d54;	// 0x2d54
	bool m_2d58;	// 0x2d58
	int m_2d5c;	// 0x2d5c
	bool m_2d60;	// 0x2d60
	int m_2d64;	// 0x2d64
	int m_2d68[5];	// 0x2d68
	int m_2d7c[5];	// 0x2d7c
	int m_2d90[5];	// 0x2d90
	int m_2da4[5];	// 0x2da4  -1 at the start, not used in object 56
	bool m_2db8[5];	// 0x2db8  one for each layer
	int m_2dc0;	// 0x2dc0
	bool m_2dc4;	// 0x2dc4
	bool m_2dc5;	// 0x2dc5
	int m_2dc8;	// 0x2dc8  ?
	int m_2dcc;	// 0x2dcc
	int m_2dd0;	// 0x2dd0
	float m_2dd4;	// 0x2dd4
	float m_2dd8;	// 0x2dd8
	float m_2ddc;	// 0x2ddc
	float m_2de0;	// 0x2de0
	int m_2de4;	// 0x2de4
	int m_2de8;	// 0x2de8
	char m_2dec[0x1];	// 0x2dec  not known
	bool m_2ded;	// 0x2ded
	int m_2df0;	// 0x2df0  ?
	int m_2df4;	// 0x2df4
	int m_2df8[100];	// 0x2df8  frames, m_2df0 of them
	int m_2f88;	// 0x2f88  ?
	int m_2f8c;	// 0x2f8c
	int m_2f90;	// 0x2f90
	int m_2f94;	// 0x2f94
	int m_2f98[10];	// 0x2f98  how often each open block is still to be run, the first place not used
	int m_2fc0;	// 0x2fc0  how many blocks are open
	int m_2fc4[10];	// 0x2fc4  where each of them begins
	int m_2fec[10];	// 0x2fec
	bool m_3014;	// 0x3014
	bool m_3015;	// 0x3015
	ScriptPlace m_3016;	// 0x3016
	int m_3028;	// 0x3028  ?
	int m_neutral;	// 0x302c  the neutral pose at the start of the action
	int m_3030;	// 0x3030
	bool m_3034;	// 0x3034
	int m_heft;	// 0x3038
	int m_303c;	// 0x303c
	int m_3040;	// 0x3040
	int m_3044;	// 0x3044
	bool m_3048;	// 0x3048
	long m_304c;	// 0x304c  ?
	int m_3050;	// 0x3050
	int m_3054;	// 0x3054
	int m_3058;	// 0x3058
	int m_305c;	// 0x305c  ?
	int m_3060;	// 0x3060  ?
	long m_3064;	// 0x3064
	unsigned long m_3068;	// 0x3068  ?
	int m_306c;	// 0x306c
	char m_3070[0x4];	// 0x3070  not known
	XTRefCountSmartPtr<XBallz *> m_ballz;	// 0x3074
	BallState m_ballState;	// 0x3084
	BallState m_nextBallState;	// 0x31b8
	XSprite *m_32ec;	// 0x32ec
	XTSmartPtr<ScriptSprite *> m_controlled;	// 0x32f0  the sprite under this one's control
	XTSmartPtr<ScriptSprite *> m_3300;	// 0x3300
	int m_3310;	// 0x3310
	XTSmartPtr<ScriptSprite *> m_3314;	// 0x3314
	XTSmartPtr<XSprite *> m_3324;	// 0x3324
	XTSmartPtr<XSprite *> m_3334;	// 0x3334
	XTSmartPtr<XSprite *> m_3344;	// 0x3344
	long m_3354;	// 0x3354  ?
	XTSmartPtr<ScriptSprite *> m_3358;	// 0x3358
	XTSmartPtr<XSprite *> m_target;	// 0x3368
	XTSmartPtr<XSprite *> m_3378;	// 0x3378
	bool m_3388;	// 0x3388
	bool m_hasRemoveDownloadActionReqest;	// 0x3389
	int m_338c;	// 0x338c
	pfvector<long, const char *> m_3390;	// 0x3390
	int m_339c;	// 0x339c
	DualArray<ActionInfo, 100000> m_actions;	// 0x33a0
	long *m_33c4;	// 0x33c4
	DualArray2D<long, 20000> m_transitions;	// 0x33c8
	int *m_random;	// 0x33f4  the locked random numbers
	XMemory *m_randomMemory;	// 0x33f8
	int *m_33fc;	// 0x33fc
	Stack *m_stacks[6];	// 0x3400
	Stack *m_stack;	// 0x3418
	Stack *m_layers[5];	// 0x341c
};

#endif
