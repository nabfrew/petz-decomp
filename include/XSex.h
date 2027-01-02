// How the looks of a kitten or puppy are put together from those of its line. Names of the classes and functions
// true (tools/make_header.py), home is object 59; fields, constants and parameters guessed.
#ifndef XSEX_H
#define XSEX_H

#include "Clothing.h"
#include "PfVector.h"
#include "XBallz.h"
#include "XLinez.h"
#include "XPhenotype.h"

enum DrawModeType;
class PaintBallInfo;

inline int GetShade(const int &color) { return ColorRamps::IsInRamp(color) ? ColorRamps::IndexInRamp(color) : 2; }
inline int ToShade(int color, int index) { return ColorRamps::IsInRamp(color) ? ColorRamps::ColorFromRamp(ColorRamps::RampIndexFromColor(color), index) : color; }
inline int WithShade(int color, int index) { return ColorRamps::IsInRamp(color) ? ColorRamps::BaseRampColorFromColor(color) + index : color; }

class XSex : public Linez {
public:
	class AddLookup {		// where an added ball comes from
	public:
		AddLookup() {}
		AddLookup(const Linez *linez, int add, ETrait trait) : m_linez(linez), m_add(add), m_trait(trait) {}

		int GetBall() const { return m_linez->m_balls + m_add; }	// guessed name: its number among all balls there

		const Linez *m_linez;
		int m_add;		// its number among the added balls there
		ETrait m_trait;
	};
	class ParentLine {		// where a line comes from
	public:
		ParentLine(const Linez *linez = 0, int line = -1) : m_linez(linez), m_line(line) {}

		const Linez *m_linez;
		int m_line;
	};

	XSex(const XBallzDataBase &mother) : m_mother(mother), m_adds(30) {}
	virtual XSex &MixTraits(const XPhenotype &);
	virtual void ResetBeforeMixTraits();
	virtual void InitFromBaseLNZ(const Linez &);
	virtual void CleanAfterGeometryTraits();
	virtual int CalcBallSizeDiff(int, int, const Linez &) const;
	virtual int GetEffectiveBaseTongueSize(int, const Linez &) const;
	virtual int CalcOutlineColor(int, int, DrawModeType, bool) const;
	virtual int GetFurColorTraitArea(const Linez &, int) const;
	virtual void CopyBallInfo(int, const Linez &, ETrait);
	virtual void CopyLinezInfo(const Linez &, ETrait);
	virtual bool CheckForExtraOffset(const Linez &, ETrait);
	virtual XTVector3<long, long> GetAverageEarOffset(const Linez &, EBodyArea, int) const;
	virtual bool CheckForBaseOffset(const Linez &, ETrait);
	virtual int FindMyBallIndex(int, const Linez &, ETrait);
	virtual int GetMyBallIndex(int, const Linez &, ETrait);
	virtual int GetMyTextureIndex(int, const Linez &);
	virtual int GetMyTextureIndexByTextureIndex(int, const Linez &);
	virtual void SetMyTextureInfo(TextureInfo &, int, const Linez &);
	virtual void SetBaseTexture(const Linez &);
	virtual void SetBallTextureAndColor(int, const Linez &);
	virtual bool MatchClothingAndTrait(EClothType, ETrait) const;
	virtual void ChangeColorArea(int, int);
	virtual void AddPaintBall(int, const PaintBallInfo &, int, const Linez &, bool, int);
	virtual void MixClothingAdjustment(const Linez &, ETrait);
	virtual void MixGeometry(const Linez &, ETrait);
	virtual void MixFur(const Linez &);
	virtual void MixFurColors(const Linez &);
	virtual void MixInPaintBallsFromGroup(int, const Linez &);
	virtual void MixPrimaryMarkingPaintBalls(const Linez &);
	virtual void MixPawMarkingPaintBalls(const Linez &);
	virtual void MixTongueColor(const Linez &);
	virtual void MixEyeColor(int);
	virtual void MixEyeLidColor(int);
	virtual void MixWhiskers(const Linez &);
	virtual void MixSpot(ETrait);
	virtual void DoMixSpot(const Linez &);
	virtual void FixupEyeSizes();
	virtual bool CanAttach(int, int) const;
	virtual bool OkProjectBalls(const Linez &, const BallProject &) const;
	// guessed names: the ramp of another colour, at the ball's own place in its ramp
	void ChangeBallShade(int ball, int color, int index)
	{
		if (ColorRamps::IsInRamp(color))
			ChangeBallColor(ball, ColorRamps::ColorFromRamp(ColorRamps::RampIndexFromColor(color), index));
		else
			ChangeBallColor(ball, color);
	}
	void ChangeBallShade2(int ball, int color, int index)
	{
		if (ColorRamps::IsInRamp(color))
			ChangeBallColor(ball, ColorRamps::BaseRampColorFromColor(color) + index);
		else
			ChangeBallColor(ball, color);
	}
	void ChangeBallColor(int ball, int color)
	{
		m_color[ball] = color;
		if (ball >= m_balls)
			m_added[ball - m_balls].m_color = m_color[ball];
	}

	XBallzQuick m_mother;		// 0x1e274  for the sizes of the balls
	XPhenotype m_phenotype;		// 0x1ebfc
	pfvector<AddLookup, const char *> m_adds;	// 0x1ec74  for each added ball
	pfvector<ParentLine, const char *> m_parentLines;	// 0x1ec80  for each line
};

void DoLnzMate(Linez &adult, Linez &kitten, XPhenotype &phenotype, const XBallz &mother);
void TestMate(const XPhenotype &phenotype, XBallz &ballz);

#endif
