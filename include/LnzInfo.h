// The looks of a pet: as it is now, as a young one and grown up. Names of the class and its functions true,
// fields guessed.
#ifndef LNZINFO_H
#define LNZINFO_H

#include "XLinez.h"

class PetSprite;

class LnzInfo {
public:
	class Internals;	// what was inherited from which breeds; in LnzInfo.cpp, the only file that knows it

	LnzInfo();
	~LnzInfo();
	const XLibraryList *GetAncestorLibraryList() const;
	void StreamIn(istream &);
	void StreamIn(const LnzInfo &);
	void StreamOut(ostream &);
	const Linez &LoadAdultSexLinez(Linez &) const;
	void Init(PetSprite *);
	void Load(PetSprite &, const char *, unsigned int);
	bool LoadClothes();
	void Mate(const PetSprite &, const PetSprite &, bool &, mystring &);

	unsigned int GetSeed() const { return m_seed; }	// guessed name, by the registers of DeliverOffspring

	Linez m_now;		// 0x00000
	Linez m_young;		// 0x1e274
	Linez m_adult;		// 0x3c4e8
	unsigned int m_seed;	// 0x5a75c
	Internals *m_internals;	// 0x5a760
};

#endif
