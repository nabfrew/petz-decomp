// A clock that shows the time; it can hang on the wall.
// Names of the class and its functions true, of fields and parameters guessed.
#ifndef SPRITE_CLOC_H
#define SPRITE_CLOC_H

#include "ToySprite.h"

class Sprite_Cloc : public ToySprite {
public:
	Sprite_Cloc();
	virtual void DrawFace(XDrawPort &);	// 0x2f0
	virtual ~Sprite_Cloc();
	virtual void InitToyExtraCode(bool, Host *);
	virtual void RunUpdate();
	virtual void RunClicksDropped(const char *, const char *);
	virtual void FixRects(bool force);
	virtual void RemInHostExtraCode(Host &, const char *, const char *);
	virtual void Draw(XTRect<int, long> *, XTRect<int, long> *, XDrawPort *, EStackDraw);

private:
	XTRect<int, long> m_face;	// 0x3c70
};

#endif
