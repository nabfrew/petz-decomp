// The mouse.
// Names of functions and types true, of fields guessed; m_xxxx: its place, use not known.
#ifndef MOUSESPRITE_H
#define MOUSESPRITE_H

#include "CharacterSprite.h"
#include "XStateMachine.h"
#include "XBrain.h"

class GlobalMouseStateMachine;
class SliderWindow;
class Sprite_Util;
enum MouseBiorhythm;
enum MouseInterestLevel;
enum MouseState;

class MouseSprite : public CharacterSprite, public StateMachine {
public:
	virtual bool AmIAboveHorizon();	// 0x43c
	virtual bool IsMouseHoleCovered();	// 0x440
	virtual void CheeseJustTakenOut();	// 0x444
	virtual bool IsSpriteInShelf(AlpoSprite *);	// 0x448
	virtual void DoGSInMouseHole(bool, bool);	// 0x44c
	virtual void DoGSMouseExplore(bool, bool);	// 0x450
	virtual void DoGSMouseFlee(bool, bool);	// 0x454
	virtual void DoMouseDangling(bool, bool);	// 0x458
	virtual void DoMousePostDangling(bool, bool);	// 0x45c
	virtual MouseSprite *GetOther();	// 0x460
	virtual void HandleSpriteDestroyed(AlpoSprite *);	// 0x464
	virtual bool IsSpriteBeingHeldByCursor(AlpoSprite *);	// 0x468
	virtual void ResetMouse();	// 0x46c
	virtual void DoMouseWaitInHole(bool, bool);	// 0x470
	virtual void DoMouseMightComeOut(bool, bool);	// 0x474
	virtual void DoMouseLocomote(bool, bool);	// 0x478
	virtual void DoMouseSniffingInterest(bool, bool);	// 0x47c
	virtual void DoMouseLookAround(bool, bool);	// 0x480
	virtual void DoMousePlayDead(bool, bool);	// 0x484
	virtual bool IsSpriteTooCloseForComfort(AlpoSprite *);	// 0x488
	virtual bool ComputeComfort(AlpoSprite *);	// 0x48c
	virtual bool IsMouseInDanger();	// 0x490
	virtual void ModifyVector(XTPoint<int> *, AlpoSprite *, MouseInterestLevel, int);	// 0x494
	virtual int MouseToPtAngle(XTPoint<int> *);	// 0x498
	virtual bool CollisionDetect(AlpoSprite *);	// 0x49c
	virtual AlpoSprite *GetNextCuriosity();	// 0x4a0
	virtual bool TechnicalConstraintsOkay();	// 0x4a4
	virtual AlpoSprite *GetMouseHole();	// 0x4a8
	virtual void BumpAnyToys();	// 0x4ac
	virtual int GetNewMouseholeIndex();	// 0x4b0
	virtual int MapBiorhythmToRange(MouseBiorhythm, int, int);	// 0x4b4
	virtual bool GetIsMice() const { return true; }
	virtual short GetClassID() const { return 300; }
	virtual pfvector<XBrain, const char *> &GetBiorhythms() { return m_biorhythms; }
	virtual bool PositiveTrait(MouseBiorhythm trait) { return m_biorhythms[trait].GetVal() >= 50; }	// 0x4b8
	virtual void PlayFoleySound(EFoleySound, EFlavor) { }
	MouseSprite();
	virtual ~MouseSprite();
	void InitMouseSprite(short);
	virtual void DoPhysics();
	virtual void RunClicks();
	virtual void RunUpdate();
	void InitBrain();
	void NewState(MouseState);
	virtual void Dispatch(bool, bool);
	virtual void Draw(XTRect<int, long> *, XTRect<int, long> *, XDrawPort *, EStackDraw);
	virtual bool GetShouldIDoHorizon() const;

	Linez *m_3d4c;	// 0x3d4c
	GlobalMouseStateMachine *m_3d50;	// 0x3d50
	pfvector<XBrain, const char *> m_biorhythms;	// 0x3d54
	SliderWindow *m_3d60;	// 0x3d60
	bool m_isCockroach;	// 0x3d64
	int m_3d68;	// 0x3d68  ?
	bool m_3d6c;	// 0x3d6c
	int m_3d70;	// 0x3d70
	int m_3d74;	// 0x3d74
	XTSmartPtr<AlpoSprite *> m_3d78;	// 0x3d78
	XTSmartPtr<AlpoSprite *> m_3d88;	// 0x3d88
	XTSmartPtr<AlpoSprite *> m_3d98;	// 0x3d98
	bool m_3da8;	// 0x3da8
	bool m_3da9;	// 0x3da9
	bool m_3daa;	// 0x3daa
	bool m_3dab;	// 0x3dab  ?
	bool m_3dac;	// 0x3dac
	XTSmartPtr<Sprite_Util *> m_3db0;	// 0x3db0
	XTSmartPtr<Sprite_Util *> m_3dc0;	// 0x3dc0
};

extern pfvector<XTSmartPtr<MouseSprite *>, const char *> g_MouseSprite;	// two mice and three cockroaches

#endif
