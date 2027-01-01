// The centre where pets are adopted; stands in for the case.
// Names of functions and types true, of fields guessed; m_xxxx: its place, use not known.
#ifndef SPRITE_ADPT_H
#define SPRITE_ADPT_H

#include "AlpoSprite.h"

class Filmstrip;
class Sprite_Door;

class Sprite_Adpt : public AlpoSprite {
public:
	virtual void GetIconList(pfvector<XTSmartPtr<AlpoSprite *>, const char *> &) const;	// 0x2dc
	Sprite_Adpt();
	virtual short GetClassID() const { return 200; }
	virtual ~Sprite_Adpt();
	void InitAdpt(short);
	virtual void RunClicks();
	virtual void RunUpdate();
	virtual void FixRects(bool);
	void AreaGoToCode();
	bool PickLoadPetz();
	void PickPetz(int);
	bool LoadPetz(int, bool, bool);
	void KillPetz();
	void LoadPetzBMPs();
	void KillPetzBMPs();
	void RunAdoptCertificate();
	short GetButtIndex(int);
	short GetIconIndex(int);
	virtual void Draw(XTRect<int, long> *, XTRect<int, long> *, XDrawPort *, EStackDraw);

	XTRect<int, long> m_buttons[4];	// 0x3c68  the two pets, "adopt" and the way out
	int m_pressed[4];	// 0x3ca8  0: no, 1: the button of the mouse is held, 2: to be done
	int m_frames[4];	// 0x3cb8  added to the first picture of a button: 1 when it is down
	bool m_isOutside[4];	// 0x3cc8  held, but the mouse has left it
	XTRect<int, long> m_icons[2];	// 0x3ccc
	XTSmartPtr<PetSprite *> m_pets[2];	// 0x3cec
	int m_place;	// 0x3d0c  where the next pet goes, -1: nowhere
	Filmstrip *m_3d10;	// 0x3d10
	Filmstrip *m_3d14;	// 0x3d14
	Filmstrip *m_3d18;	// 0x3d18
	Filmstrip *m_3d1c;	// 0x3d1c
	HBITMAP *m_bitmaps;	// 0x3d20  one for each kind of pet, for the menu
	Sprite_Door *m_door;	// 0x3d24
};

extern XTSmartPtr<Sprite_Adpt *> g_Adpt;

#endif
