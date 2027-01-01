// The hand of the player.
// Names of functions and types true, of fields guessed; m_xxxx: its place, use not known.
#ifndef CURSORSPRITE_H
#define CURSORSPRITE_H

#include "AlpoSprite.h"

enum CursorSequence;
enum GestureType;

class CursorSprite : public AlpoSprite {
public:
	virtual XTPoint<int> SetDrawPointForSpriteOnly(XTPoint<int>);	// 0x2dc
	virtual void PlayCursorAnimation(CursorSequence);	// 0x2e0
	virtual void HandleCursorWiggling();	// 0x2e4
	virtual void ClearCursorWigglingHistory();	// 0x2e8
	CursorSprite();
	virtual short GetClassID() const { return 100; }
	virtual EDrop GetDropTest(const AlpoSprite &) const { return (EDrop)0; }
	void InitCursorSprite(short);
	virtual void RunUpdate();
	virtual const XTRect<int, long> &SetDrawRect(const XTRect<int, long> &);
	virtual XTPoint<int> SetDrawPoint(XTPoint<int>);
	virtual void Draw(XTRect<int, long> *, XTRect<int, long> *, XDrawPort *, EStackDraw);

	int m_moves;		// 0x3c68  how many of m_directions are known
	pfarray<int, 20> m_directions;	// 0x3c6c  of the last moves, 1: up left, 2: up right, 3: down left, 4: down right
	XTPoint<int> m_last;	// 0x3cbc  where it was
	int m_3cc4;		// 0x3cc4  for how many ticks it has not moved; Goals.cpp and Plans.cpp use this name
	GestureType m_gesture;	// 0x3cc8  what is being taught to the pet, -1: nothing
	AlpoSprite *m_ball;	// 0x3ccc  the prop that bounces, for gesture 0
	bool m_3cd0;		// 0x3cd0  no change of direction in the last moves
	char m_3cd1[0x7];	// 0x3cd1  not known
};

extern CursorSprite *g_CursorSprite;

#endif
