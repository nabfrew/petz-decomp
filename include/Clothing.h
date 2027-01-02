// What pets can wear. Names of classes and functions true, of fields guessed. Only what is used so far.
#ifndef CLOTHING_H
#define CLOTHING_H

#include <strstrea.h>
#include "LinezCache.h"
#include "PfVector.h"
#include "TextureInfo.h"
#include "XLinez.h"
#include "XMemory.h"
#include "XRotation.h"
#include "XBallz.h"
#include "XStruct.h"
#include "XTexture.h"

enum ESpecies;
class AddClothingInfo;
class ClothingInfo;
class FlatClothingInfo;
class ScriptSprite;
class XLibraryList;

class ClothingSpec {
public:
	ClothingSpec();
	EClothType GetClothType() const;
	const char *GetToyDLLName() const;

	void Clear()
	{
		m_clothType = (EClothType)0;
		memset(m_04, 0, sizeof(m_04));
		memset(m_44, 0, sizeof(m_44));
	}

	EClothType m_clothType;
	char m_04[0x40];
	char m_44[0x80];
};

class Clothing {				// all that a pet wears
public:
	Clothing() { m_covered.Clear(); }	// by LnzInfo::LoadClothes
	Clothing(const Clothing &);
	Clothing(LinezCache &, ESpecies);
	// guessed name; that there is such a function shows in the copy constructor, which calls _construct
	void ClearCovered() { m_covered.Clear(); }
	void PutOnAll(XBallz &, bool);
	XBallz *TakeOffAll();
	void GetClothesSpecs(pfvector<ClothingSpec, const char *> &);
	bool LoadClothingSpec(const ClothingSpec &, ESpecies);
	bool LoadClothingSpec(const pfarray<ClothingSpec, 17> &, ESpecies);
	void StreamOut(ostream &) const;
	void SaveClothingSpec(pfarray<ClothingSpec, 17> &) const;
	XTPoint<int> PrepareForClothingEvent(ScriptSprite &);
	void FixupAfterClothingEvent(ScriptSprite &, const XTPoint<int> &);
	bool PutOnNearestEmptySlot(ScriptSprite &, const pfvector<ClothingInfo *, const char *> &, const XTPoint<int> &);
	bool RemoveItemFromPet(ScriptSprite &, int, ClothingSpec &);
	Clothing &RemoveSlot(EClothType, XBallz *);
	void AddTo(const ClothingInfo &, XBallz *);
	void AddTo(const Clothing &);
	XBallz *GetBallzWornOn() const;
	bool IsBeingWorn(EClothType) const;

	pfvector_unsafe<FlatClothingInfo> m_flats;
	pfvector_unsafe<AddClothingInfo> m_adds;	// 0xc
	pfarray<bool, 512> m_covered;	// the balls that wear something
};

class ClothingAdjustment {		// how clothes are moved to fit a breed
public:
	struct CAPoint {
		// guessed: of some 80 forms only those that name the offset once are right both here in place (object 59) and
		// as a call (object 39)
		CAPoint()
		{
			m_isSet = false;
			XTVector3<int, long> &offset = m_offset;
			offset[0] = 0;
			offset[1] = 0;
			offset[2] = 0;
			m_scale = 1.0;
		}

		bool m_isSet;
		XTVector3<int, long> m_offset;	// that it is one thing is proven by StreamOut and Average
		double m_scale;
	};

	ClothingAdjustment() {}
	ClothingAdjustment(LinezCache &);
	void StreamOut(ostream &) const;
	void Average(const ClothingAdjustment &, const ClothingAdjustment &, int);

	pfarray<CAPoint, 17> m_points;	// by EClothType
};

#include "ClothingInfo.h"	// at the end: its classes need ClothingSpec

#endif
