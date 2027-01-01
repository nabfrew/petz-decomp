// Seeds that grow where there is earth, and the packet they come from.
// Names of the class and its functions true, of fields and parameters guessed.
#ifndef SPRITE_SBOX_H
#define SPRITE_SBOX_H

#include "ToySprite.h"

class Sprite_Seed : public ToySprite {
public:
	Sprite_Seed();
	virtual bool GetLive() { return m_live; }	// 0x2f0
	virtual int GetEatenSize() { return m_size; }
	virtual int GetFullyEatenSize() { return m_fullyEatenSize; }
	virtual void InitToyExtraCode(bool, Host *);
	virtual void RunAlways();
	virtual void RunClicksGrabbed(const char *);
	virtual void RunClicksDropped(const char *, const char *);
	virtual void SetUsed(AlpoSprite *);
	virtual void SetLive();	// 0x2f4
	virtual void SetDead();	// 0x2f8
	virtual int SetRush(int);	// 0x2fc
	virtual bool Eat();
	virtual XTPoint<int> GetEatOffset(int);
	virtual bool GetRooted();
	virtual void RemInHostExtraCode(Host &, const char *, const char *);

private:
	bool m_isNew;	// 0x3c70  not sown yet
	int m_kind;	// 0x3c74
	bool m_live;	// 0x3c78
	int m_servings;	// 0x3c7c
	int m_stage;	// 0x3c80  the picture, 0: in full bloom
	int m_size;	// 0x3c84
	int m_rush;	// 0x3c88
	int m_timer;	// 0x3c8c
	int m_fullyEatenSize;	// 0x3c90
};

class Sprite_SBox : public ToySprite {
public:
	Sprite_SBox();
	virtual bool GetMoreRoom() const { return true; }
	virtual void GetNewSeed();	// 0x2f0
	virtual Sprite_Seed *NewNewSeed() = 0;	// 0x2f4  true name, from the .toy files
	virtual void InitToyHostStuff();
	virtual EDrop GetDropTest(const AlpoSprite &) const;
	virtual bool MoveAlpoInside(AlpoSprite &, AlpoSprite *);
	virtual void RemAlpoExtraCode(AlpoSprite &);
	virtual void FixRects(bool force);

private:
	XTRect<int, long> m_inside;	// 0x3c70
};

#endif
