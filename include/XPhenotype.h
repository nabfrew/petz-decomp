// What a pet has inherited: 24 traits, and the .lnz files of the breeds in its line. Names of the classes and
// their functions true, of fields, constants and parameters guessed.
#ifndef XPHENOTYPE_H
#define XPHENOTYPE_H

#include "ETrait.h"
#include "PfVector.h"
#include "XLinez.h"
#include "XRefCount.h"
#include "XTColorRamps.h"

class XLibraryList;

// The colours a fur can have: one per ramp of the palette, a few of the ramps left out.
class FurColor {
public:
	FurColor();
	static FurColor s_Self;

	// guessed names
	static int GetRamp(int index) { return s_Self.m_ramps[index]; }
	static int GetDefault(int area) { return s_Self.m_defaults[area]; }
	static int IndexFromColor(int color)
	{
		int ramp = color == 0xf4 ? 2 : ColorRamps::RampIndexFromColor(color);
		return s_Self.m_indices[ramp];
	}

	pfarray<int, 10> m_ramps;	// 0x00
	pfarray<int, 14> m_indices;	// 0x28  the way back
	int m_defaults[5];	// 0x60  of the five areas of the fur
};

class XPhenotype {
public:
	struct AncestorList : public XRefCountSmartObject {
		pfvector<Linez, const char *> m_list;	// 0x10
	};
	enum EVal { eVal_Number, eVal_Ancestor };

	XPhenotype() : m_74(1) { m_ancestors = new AncestorList; }
	XPhenotype &operator=(const XPhenotype &o)
	{
		m_traits = o.m_traits;
		m_ancestors = (AncestorList *)o.m_ancestors;
		m_74 = o.m_74;
		return *this;
	}
	int GetIntVal(int trait) const;
	static int GetTraitValueFromLnz(ETrait trait, const Linez &linez);
	int MixNumericAllele(ETrait trait, int a, int b) const;
	static void GetStaticInfo(int trait, int &low, int &high, int &normal);
	EVal GetInfo(int trait, int &low, int &high, int &normal) const;
	int AppendAncestor(const char *name, unsigned int seed, const XLibraryList *libraries);
	void ShuffleTraits();
	void ShuffleTraits(int a, int b);
	void SetToDefault(int ancestor);
	void SyncSizeToPrimary();
	void SyncKittenToAdult(const XPhenotype &adult);
	int AdjustKittenSizeTrait(ETrait trait, const ETrait from, const XPhenotype &adult);
	XPhenotype &CreateKittenFromAdult(const XPhenotype &adult);
	XPhenotype &SetTrait(int trait, int value);
	void _Load(int ancestor, const char *name, unsigned int seed, const XLibraryList *libraries);
	int CalculatePrimaryBreed();
	void FindMyTraits(const char *name, pfvector<ETrait, const char *> &mine, pfvector<ETrait, const char *> &others) const;

	// guessed names; inline functions that ask for one of the three are proven by the separate calls in XFurInfo::Parse
	static int GetLow(int trait) { int low, high, normal; GetStaticInfo(trait, low, high, normal); return low; }
	static int GetHigh(int trait) { int low, high, normal; GetStaticInfo(trait, low, high, normal); return high; }
	static int GetNormal(int trait) { int low, high, normal; GetStaticInfo(trait, low, high, normal); return normal; }
	// guessed names
	int GetDefault(int trait) const { int low, high, normal; GetInfo(trait, low, high, normal); return normal; }
	bool IsAncestor(int trait) const { int low, high, normal; return GetInfo(trait, low, high, normal) == eVal_Ancestor; }
	int GetAncestorCount() const { return m_ancestors->m_list.GetSize(); }
	Linez &GetAncestor(int i) const { return m_ancestors->m_list[i]; }
	Linez &GetTraitLinez(int trait) const
	{
		int ancestor = m_traits[trait];
		return GetAncestor(ancestor);
	}

	pfarray<int, eTrait_Count> m_traits;	// 0x00  the first is not used
	XTRefCountSmartPtr<AncestorList *> m_ancestors;	// 0x64
	int m_74;			// not known; 1, copied with the traits
};

#endif
