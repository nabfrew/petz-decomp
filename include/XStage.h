// The scene: what is behind the sprites, and what of the screen has to be drawn anew.
// Names of functions and types true, of fields by their places (m_xxxx), use not known.
#ifndef XSTAGE_H
#define XSTAGE_H

#include "XPolyRegion.h"

class AlpoSprite;
class Filmstrip;
class XDrawPort;
class XSprite;
enum EShlMode;

class XStage {
public:
	virtual ~XStage();	// 0x000
	XStage();
	void InitStage(bool, bool);
	void RedoStage();
	void FillStage(EShlMode);
	void LoadTilePort(Filmstrip &, bool);
	void KillTilePort();
	const XTRect<int, long> &CopyTilePort(XDrawPort &, const XTRect<int, long> &);
	const XTRect<int, long> &CopySavePort(XDrawPort &, const XTRect<int, long> &);
	const XTRect<int, long> &FillSavePort(const XTRect<int, long> &);
	const XTRect<int, long> &FillDrawPort(const XTRect<int, long> &);
	void DrawSprites(const pfvector<AlpoSprite *, char const *> &);
	void *DrawPicture(const pfvector<AlpoSprite *, char const *> &, const XTRect<int, long> &, const bool &);
	void DrawProfile(int, int, int);
	void Draw(XSprite *, XDrawPort *, XRegion &);
	const XTRect<int, long> &SetDirty(const XTRect<int, long> &rect, bool b)
	{
		if (b)
			return m_0014.RealAppend(rect);
		return m_0048.RealAppend(rect);
	}
	// guessed: the same for a region
	void SetDirty(const XRegion &region, bool b)
	{
		if (b)
			m_0014.RealAppend(region);
		else
			m_0048.RealAppend(region);
	}

	// guessed: the constructor and DrawSprites put the same calls in place only with a function in between
	void SetClean()
	{
		m_0014.Clear();
		m_0048.Clear();
	}

	XDrawPort *m_0004;	// 0x0004
	XDrawPort *m_0008;	// 0x0008
	XDrawPort *m_000c;	// 0x000c
	bool m_0010;	// 0x0010
	bool m_0011;	// 0x0011
	XRegion m_0014;	// 0x0014
	XRegion m_0048;	// 0x0048
	XRegion m_007c;	// 0x007c
	int m_00b0;	// 0x00b0  ?
	bool m_00b4;	// 0x00b4
};

extern XStage *g_Stage;

#endif
