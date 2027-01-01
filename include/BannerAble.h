// What can bring a banner. Names of the class and its functions true.
#ifndef BANNERABLE_H
#define BANNERABLE_H

#include "PfVector.h"
#include "XLibraryList.h"

// one line of a file "bcycles.txt" or the like; 0x240 bytes, name true, fields guessed
struct Banner {
	char m_text[MAX_PATH];		// 0x000
	char m_file[MAX_PATH];		// 0x104  guessed
	int m_kind;			// 0x208  0: a text, 1: a picture, m_text its name in the library m_file; -1: none
	// when it may be shown, 0: always, -1: never
	int m_night;			// 0x20c  1: when CShlGlobals::m_30 is set, 2: when not
	int m_runMode;			// 0x210  1: not in run mode 0, 2: not in run mode 1
	int m_shellMode;		// 0x214  1: only in mode 2, 2: only in mode 0, 3: only in mode 1
	int m_218[7];			// not read
	int m_rarity;			// 0x234  one of so many times
	int m_time;			// 0x238  how long it is shown
	int m_23c;			// not read
};

class BannerAble {
public:
	virtual ~BannerAble() { }	// 0x000
	virtual const XLibraryList *GetLibraryListForBanner() const = 0;	// 0x004
	virtual void GetBannerDataFromFile(const char *, pfvector<Banner, const char *> &) const;	// 0x008
	static Banner s_BEvent;

	pfvector<Banner, const char *> m_banners;	// 0x0004
};

#endif
