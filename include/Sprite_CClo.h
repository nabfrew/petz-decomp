// The closet for the clothes. Names of the class and functions true, of fields and values guessed; m_xxxx: its place.
#ifndef SPRITE_CCLO_H
#define SPRITE_CCLO_H

#include "AlpoSprite.h"

class Sprite_CClo : public AlpoSprite {
public:
	Sprite_CClo();
	virtual short GetClassID() const { return 202; }
	virtual ~Sprite_CClo();
	void InitCClo(short id, const XLibraryList *libraries);
	virtual void RunAlways();
	virtual void RunClicks();
	virtual void RunUpdate();
	virtual void FixRects(bool force);
	virtual EDrop GetDropTest(const AlpoSprite &sprite) const;
	virtual bool MoveAlpoInside(AlpoSprite &sprite, AlpoSprite *user);
	void LoadClotData();
	void KillClotData();
	void NukeClot();
	virtual void Draw(XTRect<int, long> *clip, XTRect<int, long> *, XDrawPort *port, EStackDraw);

private:
	// guessed names: where a spot is
	int GetColumn(int spot) const { return spot / m_rows; }
	int GetRow(int spot) const { return spot % m_rows; }
	void PlayClosetSound(int index);	// guessed
	// guessed name; that there is such a function shows in the registers of RunClicks
	bool IsOnFullSpot(int i, const XTPoint<int> &p) const { return m_spots[i].Contains(p) && m_waits[i] == 0; }

	XTRect<int, long> m_buttons[2];	// 0x3c68  to the left and to the right
	int m_presses[2];	// 0x3c88  1: the mouse is down since it was pressed here; 2: let go here
	int m_buttonFrames[2];	// 0x3c90  0: the button is up, 1: down
	bool m_isOutside[2];	// 0x3c98  the mouse is down, but no longer on the button
	int m_holdTime;		// 0x3c9c  how long a button is held
	pfvector<LoadInfo, const char *> m_3ca0;	// 0x3ca0  not used here
	pfvector<LoadInfo, const char *> m_clothes;	// 0x3cac
	pfvector<bool, const char *> m_isNew;	// 0x3cb8  by clothes
	pfvector<Filmstrip *, const char *> m_pictures;	// 0x3cc4  by clothes
public:	// DirSpyTask sets it
	bool m_wantsLoad;	// 0x3cd0  the clothes are to be read (again)
private:
	int m_first;		// 0x3cd4  the first column shown
	XTRect<int, long> m_place;	// 0x3cd8  of the clothes
	XTRect<int, long> m_clip;	// 0x3ce8  a little more
	int m_columns;		// 0x3cf8
	int m_rows;		// 0x3cfc
	int m_columnWidth;	// 0x3d00
	int m_rowHeight;	// 0x3d04
	pfvector<XTRect<int, long>, const char *> m_spots;	// 0x3d08  column by column
	pfvector<int, const char *> m_waits;	// 0x3d14  by spot, until the thing taken out of it is there again
	pfvector<short, const char *> m_putBack;	// 0x3d20  numbers of the clothes put in
};

extern Sprite_CClo *g_CClo;

#endif
