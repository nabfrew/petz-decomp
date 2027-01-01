// The case for the toys and the pets.
// Names of functions and types true, of fields guessed; m_xxxx: its place, use not known.
#ifndef SPRITE_CASE_H
#define SPRITE_CASE_H

#include "AlpoSprite.h"

class Sprite_Door;
enum ECaseSize;

class Sprite_Case : public AlpoSprite {
public:
	virtual void PickPetz(int);	// 0x2dc
	virtual bool LoadPetz(int, bool, bool, bool);	// 0x2e0
	virtual void GetIconList(pfvector<XTSmartPtr<AlpoSprite *>, const char *> &) const;	// 0x2e4
	virtual void SetIconList(const pfvector<XTSmartPtr<AlpoSprite *>, char const *> &);	// 0x2e8
	virtual void FixIconList(PetSprite *, PetSprite *);	// 0x2ec
	virtual void CleanUpPlaypen(bool);	// 0x2f0
	virtual void DestroyAllToys();	// 0x2f4
	Sprite_Case();
	virtual short GetClassID() const { return 201; }
	virtual ~Sprite_Case();
	const char *GetMainDisplayGroup();
	void InitCase(short);
	virtual void RealFillOnce(ERunMode, bool);
	virtual void RunClicks();
	virtual void RunUpdate();
	virtual void RunClicksGrabbed(const char *);
	virtual void RunClicksDropped(const char *, const char *);
	virtual EDrop GetDropTest(const AlpoSprite &) const;
	virtual bool MoveAlpoInside(AlpoSprite &, AlpoSprite *);
	virtual void FixRects(bool);
	ECaseSize SetSize(ECaseSize);
	virtual void SetUsed(AlpoSprite *);
	void AreaMoveCode();
	bool PickLoadPetz();
	virtual void AddAlpoExtraCode(AlpoSprite &);
	short GetButtIndex(int);
	short GetIconIndex(int);
	virtual void Draw(XTRect<int, long> *, XTRect<int, long> *, XDrawPort *, EStackDraw);
	// guessed names, as in Sprite_CClo: where the place with this number lies
	int GetColumn(int i) const { return i % m_columns; }
	int GetRow(int i) const { return i / m_columns; }

	ECaseSize m_size;	// 0x3c68  1: open, with the toys
	XTRect<int, long> m_buttons[5];	// 0x3c6c  two for the pets, one for the shell, the list of scenes, the size
	int m_presses[5];	// 0x3cbc  1: pressed, 2: let go of inside
	int m_buttonFrames[5];	// 0x3cd0
	bool m_isOutside[5];	// 0x3ce4  the mouse has left the button that it holds
	XTRect<int, long> m_icons[2];	// 0x3cec  of the pets
	XTSmartPtr<PetSprite *> m_pets[2];	// 0x3d0c  those on the buttons
	int m_pick;	// 0x3d2c  the button whose pet is chosen, -1: none
	Filmstrip *m_catFemale;	// 0x3d30  pictures for the buttons
	Filmstrip *m_catMale;	// 0x3d34
	Filmstrip *m_dogFemale;	// 0x3d38
	Filmstrip *m_dogMale;	// 0x3d3c
	Sprite_Door *m_door;	// 0x3d40
	XTRect<int, long> m_place;	// 0x3d44  of the toys
	int m_columns;	// 0x3d54
	int m_rows;	// 0x3d58
	int m_count;	// 0x3d5c  of places for toys
	int m_columnWidth;	// 0x3d60
	int m_rowHeight;	// 0x3d64
	pfvector<XTRect<int, long>, const char *> m_spots;	// 0x3d68
	pfvector<XTPoint<int>, const char *> m_offsets;	// 0x3d74  how crooked each toy lies
};

extern XTSmartPtr<Sprite_Case *> g_Case;

#endif
