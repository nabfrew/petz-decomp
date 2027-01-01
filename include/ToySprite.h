// The toys.
// Names of functions and types true, of fields guessed; m_xxxx: its place, use not known.
#ifndef TOYSPRITE_H
#define TOYSPRITE_H

#include "AlpoSprite.h"

// How ToySprite3D::AlignToPoints lays a toy between two points. What is negative or NOT_GIVEN is taken from the toy.
class AlignToyPoints {
public:
	enum { NOT_GIVEN = -129 };
	AlignToyPoints();

	bool m_canShrink;	// 0x00
	bool m_canStretch;	// 0x01
	int m_firstBall;	// 0x04  the one that comes to the first point
	int m_secondBall;	// 0x08
	bool m_isFirstHeld;	// 0x0c  the first ball lies on its point in the end; both or none: the middle is
	bool m_isSecondHeld;	// 0x0d
	int m_preRotation;	// 0x10
	int m_preRoll;		// 0x14
	int m_preTilt;		// 0x18
	int m_maxLength;	// 0x1c
};

class ToySprite : public AlpoSprite {
public:
	virtual void InitToy(bool, Host *);	// 0x2dc
	virtual bool GetIsToyz() const { return true; }
	virtual short GetClassID() const { return AlpoSprite::GetClassID(); }
	virtual bool GetDontBringToScreenSaver() const { return false; }	// 0x2e0
	virtual void InitToyResources();	// 0x2e4
	virtual void InitToyExtraCode(bool, Host *) { }	// 0x2e8
	virtual void InitToyHostStuff() { }	// 0x2ec
	virtual ~ToySprite() { SafeDelete(m_awayFilmstrip); }
	ToySprite();
	virtual void RunUpdate();
	virtual void RunClicksGrabbed(const char *);
	virtual void RunClicksDropped(const char *, const char *);
	virtual void MoveAwayFrameTo(int, XTRect<int, long> &, XTPoint<int> &);
	virtual void MoreAwayFrameTo(short, XTRect<int, long> &, XTPoint<int> &);
	virtual void DrawAwayFrameTo(XDrawPort *);
	virtual void AddInHostExtraCode(Host &);
	virtual void RemInHostExtraCode(Host &, const char *, const char *);

	Filmstrip *m_awayFilmstrip;	// 0x3c68  how it looks on the shelf
};

class ToySprite3D : public ToySprite {
public:
	virtual void RunUpdateTugging();	// 0x2f0
	virtual void AlignToPet(PetSprite *pet, bool isNow, bool isWithHead, bool keepsRotation);	// 0x2f4
	virtual PetSprite *FindClosestPet();	// 0x2f8
	virtual void PutToyInMouth(PetSprite *);	// 0x2fc
	virtual void PutToyInHand();	// 0x300
	virtual void AlignHeldToyToPet(PetSprite *);	// 0x304
	virtual int GetToyDistFromPetMouth(PetSprite *);	// 0x308
	virtual int GetHandDistFromPetMouth(PetSprite *);	// 0x30c
	virtual int GetHandDistFromHandBall();	// 0x310
	virtual void AlignToPoints(const BallState *, const XTPoint<int> &, const XTPoint<int> &, const AlignToyPoints *);	// 0x314
	virtual UBall GetSnapToUBall();	// 0x318
	virtual void InitToyLnzAndScp(const char *, unsigned int, const char *);	// 0x31c
	virtual int GetGrabbedX() { return 0; }	// 0x320
	virtual int GetGrabbedY() { return 0; }	// 0x324
	virtual int GetGrabbedZ() { return 0; }	// 0x328
	virtual int GetRestingX(bool) { return 0; }	// 0x32c
	virtual int GetRestingY(bool) { return 0; }	// 0x330
	virtual int GetRestingZ(bool) { return (rand() >> 2) % 17 - 8; }	// 0x334
	ToySprite3D();
	virtual ~ToySprite3D();
	virtual void InitToyResources();
	virtual void RunUpdate();
	virtual void RunClicksGrabbed(const char *);
	virtual void RunClicksDropped(const char *, const char *);
	virtual void RemInHostExtraCode(Host &, const char *, const char *);
	void Toss();	// starts to roll to one side
	void Rest(bool isNow);
	virtual void Draw(XTRect<int, long> *, XTRect<int, long> *, XDrawPort *, EStackDraw);

	int m_mouthBall;	// 0x3c70  the ball that lies in a mouth
	int m_3c74;	// 0x3c74  the ball that lies in the hand
	bool m_canBeTugged;	// 0x3c78
	int m_maxLength;	// 0x3c7c  that it can be stretched to
	// place 0: between mouth and hand, 1 and 2: held by a pet, in the order of m_3cac
	int m_preTilt[3];	// 0x3c80
	int m_preRotation[3];	// 0x3c8c
	int m_preRoll[3];	// 0x3c98
	Linez *m_linez;	// 0x3ca4
	PetSprite *m_tuggingPet;	// 0x3ca8  that has it in the mouth while the hand pulls
	int m_3cac;	// 0x3cac  how a pet holds it, 0: mouth, 1: paw, 2: between two balls, 3: as the hand does
};

#endif
