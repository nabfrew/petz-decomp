// Pictures and texts of the pets and toys for menus and dialogs. Names of the classes and functions true.
#ifndef PETZICONS_H
#define PETZICONS_H

#include "PfVector.h"
#include "MyString.h"

class LoadInfo;
enum EPetzTextType;

class PetzIcons {
public:
	PetzIcons();
	~PetzIcons() { Clear(); }
	PetzIcons &Clear();
	static HBITMAP LoadAnIcon(HINSTANCE, int, bool);
	PetzIcons &Init();
	void Kill();
	HBITMAP const GetIcon(const LoadInfo &) const;

	static PetzIcons s_Self;

	HBITMAP m_0, m_4, m_8;	// of dogs, of cats, 506
};

class PetzText {
public:
	PetzText() {}
	PetzText &Init();
	void Kill();
	const char *GetText(EPetzTextType, const LoadInfo &) const;

	static PetzText s_Self;

	pfarray<mystring, 2> m_dogs;	// 0x0  by EPetzTextType
	pfarray<mystring, 2> m_cats;	// 0x8
};

#endif
