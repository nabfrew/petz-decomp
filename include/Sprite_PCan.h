// The can with the paint.
// Names of functions and types true, of fields guessed; m_xxxx: its place, use not known.
#ifndef SPRITE_PCAN_H
#define SPRITE_PCAN_H

#include "ToySprite.h"

class Sprite_PBru;

class Sprite_PCan : public ToySprite {
public:
	virtual bool GetMoreRoom() const { return GetHostSize(0) == 0; }
	virtual int GetColor() { return m_color; }	// 0x2f0
	virtual int SetColor(int);	// 0x2f4
	virtual void Paint();	// 0x2f8
	virtual Sprite_PBru *NewNewPBru() = 0;	// 0x2fc
	Sprite_PCan();
	virtual ~Sprite_PCan();
	virtual void InitToyExtraCode(bool, Host *);
	virtual void InitToyHostStuff();
	virtual void RealFillOnce(ERunMode, bool);
	virtual void RunUpdate();
	virtual void RunClicksClicked();
	virtual void RunClicksGrabbed(const char *);
	virtual void RunClicksDropped(const char *, const char *);
	virtual EDrop GetDropTest(const AlpoSprite &) const;
	virtual bool MoveAlpoInside(AlpoSprite &, AlpoSprite *);
	virtual void SetUsed(AlpoSprite *);
	virtual void MoveAwayFrameTo(int, XTRect<int, long> &, XTPoint<int> &);
	virtual void AddAlpoExtraCode(AlpoSprite &);
	virtual void RemAlpoExtraCode(AlpoSprite &);
	virtual void RemInHostExtraCode(Host &, const char *, const char *);
	virtual void FixRects(bool);

	XTRect<int, long> m_inside;	// 0x3c70
	int m_ticks;	// 0x3c80  before it can paint again
	int m_color;	// 0x3c84
};

#endif
