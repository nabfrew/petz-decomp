// A cabinet with doors, in whose spots toys stand. Names of the class and functions true, of fields and values guessed.
#ifndef SPRITE_CABN_H
#define SPRITE_CABN_H

#include "AlpoSprite.h"

class Sprite_Cabn : public AlpoSprite {
public:
	Sprite_Cabn();
	virtual short GetClassID() const { return 209; }
	virtual ~Sprite_Cabn();
	virtual void InitCabn(short id, const char *name, int kind, const XLibraryList *libraries, const char *filmstrip,
		int columns, int rows, const char *sounds);
	virtual void SetDoDropSound(bool b) { m_doDropSound = b; }
	virtual void RunClicks();
	virtual void RunUpdate();
	virtual EDrop GetDropTest(const AlpoSprite &sprite) const;
	virtual bool MoveAlpoInside(AlpoSprite &sprite, AlpoSprite *user);
	virtual void FixRects(bool force);
	virtual void RealFillOnce(ERunMode mode, bool isLate);
	virtual void AddAlpoExtraCode(AlpoSprite &sprite);
	virtual void PlayFoleySound(EFoleySound sound, EFlavor);
	virtual void Draw(XTRect<int, long> *, XTRect<int, long> *, XDrawPort *port, EStackDraw);

private:
	EOpen GetOpen() const { return m_open; }	// guessed name, by the destructor

	XTRect<int, long> m_openDoor;	// 0x3c68  where a click opens it
	XTRect<int, long> m_shutDoor;	// 0x3c78  where a click shuts it
	XTRect<int, long> m_place;	// 0x3c88  of the toys
	int m_columns;		// 0x3c98
	int m_rows;		// 0x3c9c
	int m_count;		// 0x3ca0  of spots
	int m_columnWidth;	// 0x3ca4
	int m_rowHeight;	// 0x3ca8
	bool m_doDropSound;	// 0x3cac
	pfvector<XTRect<int, long>, const char *> m_spots;	// 0x3cb0  row by row
	pfvector<XTPoint<int>, const char *> m_offsets;	// 0x3cbc  how far from the middle of its spot a toy stands
	int m_kind;		// 0x3cc8  0 to 4, what it is filled with at first
};

#endif
