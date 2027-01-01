// Bowls for food and water. What fills itself up does it step by step.
// Names of the class and its functions true, of fields and parameters guessed.
#ifndef SPRITE_BOWL_H
#define SPRITE_BOWL_H

#include "ToySprite.h"

class Sprite_Bowl : public ToySprite {
public:
	Sprite_Bowl();
	virtual int GetEatenSize() { return m_size; }
	virtual void IncrementSize(int size) { m_size = Min(100, m_size + size); }	// 0x2f0
	virtual int SetRush(int);	// 0x2f4
	virtual int GetFullyEatenSize() { return m_fullyEatenSize; }
	virtual bool GetMedicated() { return m_medicated; }	// 0x2f8
	virtual void SetMedicated(bool b) { m_medicated = b; }	// 0x2fc
	virtual void RunAlways();
	virtual void RunUpdate();
	virtual void RunClicksGrabbed(const char *);
	virtual void RunClicksDropped(const char *, const char *);
	virtual void SetUsed(AlpoSprite *);
	virtual bool Eat();
	virtual XTPoint<int> GetEatOffset(int);
	virtual void AddInHostExtraCode(Host &);
	virtual void RemInHostExtraCode(Host &, const char *, const char *);
	virtual void Draw(XTRect<int, long> *, XTRect<int, long> *, XDrawPort *, EStackDraw);

private:
	int m_servings;	// 0x3c70
	int m_size;	// 0x3c74  how much is in it, of 100
	int m_stage;	// 0x3c78  the picture, 0: full
	bool m_refills;	// 0x3c7c
	int m_rush;	// 0x3c80  so many steps come faster
	int m_timer;	// 0x3c84
	int m_fullyEatenSize;	// 0x3c88  what one meal takes
	bool m_medicated;	// 0x3c8c
};

#endif
