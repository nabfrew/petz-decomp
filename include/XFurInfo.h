// Which balls have which colour of the fur, and the groups of markings that are inherited together.
// Names of classes and functions true, of fields and parameters guessed.
#ifndef XFURINFO_H
#define XFURINFO_H

#include "PaintBallSpec.h"
#include "PfVector.h"
#include "XLinez.h"
#include "XTColorRamps.h"

enum ETrait;
enum EBodyArea;

class LinezCache;

class XFurInfo {
public:
	// one of the five colours of the fur
	struct AreaInfo {
		AreaInfo() { m_ball = -1; m_rampBase = -1; }

		int m_ball;		// 0x0  the ball that shows the colour
		int m_rampBase;		// 0x4
	};
	// a ball that does not have the colour of its area
	struct BallFurInfo {
		BallFurInfo(int area = -1, int ball = -1) { m_area = area; m_ball = ball; }

		int m_area;		// 0x0
		int m_ball;		// 0x4
	};
	// that this is a PaintBallSpec with one field more is guessed from IsMarkingPaintBall, which compares the two
	class PBInfo : public PaintBallSpec {
	public:
		PBInfo() { m_8 = false; }
		bool Get8() const { return m_8; }
		PBInfo(int ball, int paintBall) : PaintBallSpec(ball, paintBall) { m_8 = false; }

		bool m_8;
	};
	struct MarkingGroup {
		MarkingGroup() : m_0(0), m_34(-1) {}
		// guessed names
		int GetCount() const { return m_10.GetSize() + m_28.GetSize(); }
		bool IsKind(int kind) const { return GetCount() > 0 && m_0 == kind; }

		int m_0;
		pfvector<int, const char *> m_balls;	// 0x04
		pfvector<int, const char *> m_10;
		pfvector<PBInfo, const char *> m_paintBalls;	// 0x1c
		pfvector<PBInfo, const char *> m_28;
		int m_34;
	};

	XFurInfo(Linez &linez) : m_linez(linez), m_markingFactor(100), m_spotFactor(100), m_ac(false) { m_colors.Set(-1); }
	// a copy for another Linez; the original takes the marking factor for both
	XFurInfo(Linez &linez, XFurInfo &o) : m_linez(linez), m_areas(o.m_areas), m_colors(o.m_colors),
		m_exceptions(o.m_exceptions), m_patternBalls(o.m_patternBalls), m_groups(o.m_groups), m_markingFactor(o.m_markingFactor),
		m_spotFactor(o.m_markingFactor), m_traits(o.m_traits), m_a0(o.m_a0), m_ac(o.m_ac) {}
	static void DoParse(XFurInfo *&info, Linez &linez, LinezCache &cache);
	bool Parse(LinezCache &cache);
	void StreamOut(ostream &to) const;
	bool IsMarkingPaintBall(const PaintBallSpec &spec) const;
	void SetFurPatternAddball(int ball);
	void SetFurColor(int area, int ball);
	void SetRampBaseIndex(int area, int index);
	void ChangeFurColorArea(int ball, int area);
	BallFurInfo *GetBallFurInfo(int ball) const;
	// guessed name: the ramp of the ball that gives its area the colour
	int GetBaseFurColor(int ball) const { return ColorRamps::BaseRampColorFromColor(m_linez.m_ballColor[m_areas[m_traits[ball] - 0xe].m_ball]); }
	// guessed names; that there are such is supported by XPhenotype::GetTraitValueFromLnz, which matches only so
	int GetMarkingFactor() const { return m_markingFactor; }
	int GetSpotFactor() const { return m_spotFactor; }
	// guessed name
	int GetAreaColor(int area) const { return ColorRamps::BaseRampColorFromColor(m_linez.m_ballColor[m_areas[area].m_ball]); }
	// guessed name; an inline function in between is what keeps GetBallFurInfo a call in Init
	int GetBallArea(int ball) const { BallFurInfo *info = GetBallFurInfo(ball); return info ? info->m_area : -1; }
	// guessed name; Linez::IsBallPartOf
	bool IsPatternBall(int ball) const
	{
		if (ball >= m_linez.m_balls) {
			int i = ball - m_linez.m_balls;
			if (i < m_patternBalls.GetSize())
				return m_patternBalls[i];
		}
		return false;
	}
	void Init();
	void FixupBalls(int);
	void FixupPaintBalls(int);
	EBodyArea GetMarkingGroupBodyArea(const MarkingGroup &group) const
	{
		if (group.m_0 == 1 && group.GetCount() > 0)
			return m_linez.m_bodyAreas[group.m_10[0]];
		return (EBodyArea)0;
	}
	EBodyArea GetMarkingGroupBodyArea(int group) const { return GetMarkingGroupBodyArea(m_groups[group]); }	// guessed

	Linez &m_linez;			// 0x00
	pfarray<AreaInfo, 5> m_areas;	// 0x04
	pfarray<int, 15> m_colors;	// 0x2c
	pfvector<BallFurInfo, const char *> m_exceptions;	// 0x68
	pfvector<bool, const char *> m_patternBalls;	// 0x74  per added ball
	pfvector<MarkingGroup, const char *> m_groups;	// 0x80
	int m_markingFactor;		// 0x8c
	int m_spotFactor;		// 0x90
	pfvector<ETrait, const char *> m_traits;	// 0x94
	pfvector<int, const char *> m_a0;
	bool m_ac;
};

#endif
