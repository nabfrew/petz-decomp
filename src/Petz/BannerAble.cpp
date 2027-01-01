#include "PetzCommon.h"
#include "XMemory.h"
#include "BannerAble.h"
#include "BannerSprite.h"

// The list has a value for each of the 16 fields. As its first field is an array and has no braces of its
// own, all of them go into the first 16 letters of the text: a mistake of the original.
Banner BannerAble::s_BEvent = { 0, 0, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, 1, 1, 1, 1 };

void BannerAble::GetBannerDataFromFile(const char *file, pfvector<Banner, const char *> &banners) const
{
	XMemory memory(GetLibraryListForBanner());
	if (memory.XLoadFromFile(file, "rt", 4, false)) {
		dprintf("AlpoSprite::GetBannerFromTxt() - Unable to load banner file!");
	} else {
		memory.XLock(false, false);
		BannerSprite::AddBannerDataToBArray((char *)memory.GetPointer(), banners);
		memory.XUnlock();
	}
}
