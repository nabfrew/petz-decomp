// A picture frame that shows a bitmap of the user; it can hang on the wall.
// Names of the class and its functions true, of fields and parameters guessed.
#ifndef SPRITE_PICT_H
#define SPRITE_PICT_H

#include "ToySprite.h"
#include "Filmstrip.h"

class Sprite_Pict : public ToySprite {
public:
	Sprite_Pict();
	virtual void LoadPicture(const char *name, bool tell);	// 0x2f0
	virtual const char *GetPictName() const { return m_pictName; }	// 0x2f4
	virtual void DrawPictureTo(XAbstractDraw &port, const XTRect<int, long> &rect);	// 0x2f8
	virtual void CreateScaled();	// 0x2fc
	virtual ~Sprite_Pict();
	virtual void InitToyExtraCode(bool, Host *);
	virtual void RunClicksClicked();
	virtual void RunClicksDropped(const char *, const char *);
	virtual void FixRects(bool force);
	virtual void RemInHostExtraCode(Host &, const char *, const char *);
	virtual void Draw(XTRect<int, long> *, XTRect<int, long> *, XDrawPort *, EStackDraw);
	virtual void DrawAwayFrameTo(XDrawPort *);

private:
	XTRect<int, long> m_inside;	// 0x3c70
	char m_pictName[MAX_PATH];	// 0x3c80
	Filmstrip m_picture;	// 0x3d84
	Filmstrip m_scaled;	// 0x3eb0  as large as the frame
};

#endif
