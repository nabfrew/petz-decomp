// A text that runs through the picture. Names of the class and its functions true, of fields guessed.
#ifndef BANNERSPRITE_H
#define BANNERSPRITE_H

#include "AlpoSprite.h"

class BannerSprite : public AlpoSprite {
public:
	virtual short GetClassID() const { return 101; }
	virtual void SetBannerTimer(int time) { m_bannerTimer = time; }	// 0x2dc
	BannerSprite();
	void InitBannerSprite(short);
	static bool LoadGlobalBCycles(const LoadInfo &, const char *, XLibraryList *);
	static void AddBannerDataToBArray(char *, pfvector<Banner, const char *> &);
	virtual void RunAlways();
	virtual void RunUpdate();
	Banner &SetBanner(Banner &);
	bool GetCanIShowThis(Banner &);
	int GetNewPointSize(Banner &);
	Filmstrip *GetNewFilmstrip(Banner &);
	virtual void Draw(XTRect<int, long> *, XTRect<int, long> *, XDrawPort *, EStackDraw);
	static pfvector<Banner, const char *> s_BCycle;

	Banner m_banner;	// 0x3c68
	char m_3ea8[0x4];	// 0x3ea8  not known
	int m_next;	// 0x3eac  the number in s_BCycle
	int m_bannerTimer;	// 0x3eb0
	int m_fade;	// 0x3eb4  up to 4: it blinks before it stands
	int m_newPointSize;	// 0x3eb8
	char m_3ebc[0x4];	// 0x3ebc  not known
};

extern BannerSprite *g_BannerSprite;

#endif
