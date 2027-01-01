// A toy of a stick, a string and a pompom on it that swings about after the stick.
// Names of the class and its functions true, of fields and parameters guessed.
#ifndef SPRITE_DANC_H
#define SPRITE_DANC_H

#include "ToySprite.h"

class Sprite_PPom : public ToySprite {	// the pompom
public:
	Sprite_PPom();
	virtual void InitToyExtraCode(bool, Host *);
	virtual void RunUpdate();
	virtual void RunClicksGrabbed();	// 0x2f0
	virtual void RunClicksDropped();	// 0x2f4
	virtual void SetUsed(AlpoSprite *);

private:
	bool m_isUsed;	// 0x3c70
};

class Sprite_Danc : public ToySprite {
public:
	Sprite_Danc();
	virtual bool SetShouldIBeDeleted(bool isToBe);
	virtual void Draw(XTRect<int, long> *, XTRect<int, long> *, XDrawPort *, EStackDraw);
	virtual void RunClicksGrabbed(const char *);
	virtual void RunClicksDropped(const char *, const char *);
	virtual void AddInHostExtraCode(Host &host);
	virtual void RemInHostExtraCode(Host &host, const char *, const char *);
	virtual void InitToyExtraCode(bool, Host *);
	virtual void InitToyHostStuff();
	virtual void RunUpdate();
	virtual void LoadToyz() {}
	virtual void SaveToyz(bool) {}
	virtual AlpoSprite *GetPPom() { return m_ppom; }	// 0x2f0
	virtual Sprite_PPom *NewNewPPom() = 0;	// 0x2f4

private:
	Sprite_PPom *m_ppom;	// 0x3c70
	XTPoint<double> m_place;	// 0x3c78  of the pompom
	double m_ppomAngle;	// 0x3c88
	double m_ppomSpeed;	// 0x3c90
	double m_damping;	// 0x3c98
	XTPoint<double> m_goal;	// 0x3ca0  that the pompom is drawn to
	double m_swing;	// 0x3cb0  an angle
	XTPoint<int> m_tip;	// 0x3cb8  where the string is tied, from the middle
};

#endif
