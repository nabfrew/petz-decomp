// The two kinds of clothes. Names of classes and functions true, of fields guessed. Whoever sees
// Clothing.h sees them too: objects 36 and 51 count ClothingInfo::s_ClothType (docs/common_header.md). That they have a
// file of their own is only possible, not proven, and its name is guessed.
#ifndef CLOTHINGINFO_H
#define CLOTHINGINFO_H

#include "Clothing.h"

// that ClothingSpec is a base and not a field is proven by the test for 0 in the copy constructor and operator=
class ClothingInfo : public ClothingSpec {
public:
	ClothingInfo() { Clear(); }
	virtual ~ClothingInfo() {}
	virtual void ClearBeingWorn()
	{
		m_wornOn = 0;
		m_cc = -1;
	}
	virtual const char *GetTag() const = 0;
	virtual bool Parse(LinezCache &, const XLibraryList *) = 0;	// pure and with a body: the virtual table says so
	virtual void DoPutOn() = 0;
	virtual void DoTakeOff() = 0;
	virtual int DoGetBaseBall() const = 0;
	void PutOn(XBallz &);
	void TakeOff();
	int CalcColorArea(int, const Linez &) const;
	int CalcTextureIndex(int) const;
	void Clear()
	{
		ClothingSpec::Clear();
		m_wornOn = 0;
		m_cc = -1;
		m_textures.SetNull();
	}
	static XLibraryList *OpenToyDLL(const char *name);
	static bool InitFromFile(pfvector<ClothingInfo *, const char *> &list, const char *file, const char *library, EClothType type,
		ESpecies species, const XLibraryList *libraries);
	static ClothingInfo *InitFromFile(const char *file, const char *library, EClothType type, ESpecies species,
		const XLibraryList *libraries);
	bool InitFromLnz(const char *, ESpecies, EClothType &);
	static EClothType GetType(const char *name);
	static const char *GetTypeName(EClothType type);
	static const char *s_ClothType[];

	XBallz *m_wornOn;		// 0xc8
	int m_cc;
	pfvector<TextureLookup, const char *> m_textures;	// 0xd0
};

class AddClothingInfo : public ClothingInfo {
public:
	struct ExtraInfo {
		ExtraInfo() { m_0 = -1; }
		int m_0;		// -1 or a number from the file
	};

	AddClothingInfo() { ClothingInfo::ClearBeingWorn(); m_10c = -1; m_110 = -1; m_120 = -1; m_124 = -1; }
	virtual void ClearBeingWorn()
	{
		ClothingInfo::ClearBeingWorn();
		m_10c = -1;
		m_110 = -1;
		m_120 = -1;
		m_124 = -1;
	}
	virtual const char *GetTag() const { return "[Add Clothing]"; }
	virtual bool Parse(LinezCache &, const XLibraryList *);
	virtual void DoPutOn();
	virtual void DoTakeOff();
	virtual int DoGetBaseBall() const;
	bool HasThisBall(int) const;

	BallAttachInfo m_attach;	// 0xdc
	pfvector<ExtraInfo, const char *> m_extras;	// 0xf4
	pfvector<BallAdd, const char *> m_balls;	// 0x100
	int m_10c, m_110;
	pfvector<LinezInfo, const char *> m_lines;	// 0x114
	int m_120, m_124;
};

class FlatClothingInfo : public ClothingInfo {
public:
	struct BallDrawInfo {
		int m_ball;
		int m_color, m_08, m_0c;	// numbers of colours
		int m_10, m_14, m_18, m_1c, m_20;
		pfvector<PaintBallInfo, const char *> m_paint;	// 0x24
	};
	struct LineDrawInfo : public LinezInfo {
		LineDrawInfo() : m_28(-1) {}
		int m_28;
	};

	FlatClothingInfo() : m_dc(-1) {}
	virtual const char *GetTag() const { return "[Flat Clothing]"; }
	virtual bool Parse(LinezCache &, const XLibraryList *);
	virtual void DoPutOn();
	virtual void DoTakeOff();
	virtual int DoGetBaseBall() const;
	bool HasThisBall(int) const;

	int m_dc;
	pfvector<BallDrawInfo, const char *> m_balls;	// 0xe0
	pfvector<BallDrawInfo, const char *> m_ec;	// 0xec
	pfvector<LineDrawInfo, const char *> m_lines;	// 0xf8
	pfvector<LinezInfo, const char *> m_104;	// 0x104
};

#endif
