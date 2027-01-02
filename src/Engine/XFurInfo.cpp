#include "PetzCommon.h"
#include "XFurInfo.h"
#include "LinezCache.h"
#include "XLinez.h"
#include "XPhenotype.h"
#include "myistrstream.h"

static const char c_FurColorAreaTag[] = "[Fur Color Areas]";
static const char c_FurPatternTag[] = "[Fur Pattern Balls]";
static const char c_MarkingGroupTag[] = "[Fur Markings]";
static const char c_MarkFactorTag[] = "[Marking Factor]";
static const char c_SpotFactorTag[] = "[Spot Factor]";
static const char c_rampbase[] = "rampbase:";
static const char c_addballs[] = "addballs:";

void XFurInfo::DoParse(XFurInfo *&info, Linez &linez, LinezCache &cache)
{
	XFurInfo fur(linez);
	SafeDelete(info);
	if (fur.Parse(cache))
		info = new XFurInfo(linez, fur);
}

bool XFurInfo::Parse(LinezCache &cache)
{
	bool found = false;
	m_areas.Clear();
	m_colors.Set(-1);
	m_exceptions.SetNull();
	m_patternBalls.SetNull();
	m_groups.SetNull();
	m_traits.SetNull();
	m_a0.SetNull();
	m_markingFactor = XPhenotype::GetNormal(0x13);
	m_spotFactor = XPhenotype::GetNormal(0x14);
	m_ac = false;
	if (cache.SetFilePosition(c_FurColorAreaTag)) {
		for (const char *line = cache.m_lines.GetNextLine(); line; line = cache.m_lines.GetNextLine()) {
			myistrstream in(line);
			int area, ball;
			in >> area >> ball >> ws;
			area--;
			m_areas[area].m_ball = ball;
			if (in.peek() == c_rampbase[0]) {
				char word[256];
				in >> word >> ws;
				in >> m_areas[area].m_rampBase >> ws;
				m_areas[area].m_rampBase--;
			}
			in >> ws;
			while (!in.eof()) {
				if (in.peek() == '-') {
					BallFurInfo exception(area);
					in >> exception.m_ball >> commaOptional;
					exception.m_ball = -exception.m_ball;
					m_exceptions.Append(exception);
				} else {
					int color;
					in >> color >> commaOptional;
					m_colors[color] = area;
				}
				in >> ws;
			}
			found = true;
		}
	}
	if (cache.SetFilePosition(c_FurPatternTag)) {
		for (const char *line = cache.m_lines.GetNextLine(); line; line = cache.m_lines.GetNextLine()) {
			myistrstream in(line);
			char word[256];
			in >> ws;
			in >> word >> ws;
			if (!strcmp(word, c_addballs)) {
				while (!in.eof()) {
					int ball;
					in >> ball >> commaOptional;
					SetFurPatternAddball(ball);
				}
			}
			found = true;
		}
		m_patternBalls.Trim();
	}
	if (cache.SetFilePosition(c_MarkingGroupTag)) {
		while (true) {
			MarkingGroup group;
			const char *line = cache.m_lines.GetNextLine();
			if (!line)
				break;
			myistrstream in(line);
			in >> group.m_0 >> ws;
			while (!in.eof()) {
				int ball;
				in >> ball;
				if (in.peek() == ':') {
					in.get();
					int paintBall;
					in >> paintBall;
					PBInfo info(ball, paintBall);
					group.m_paintBalls.Append(info);
				} else
					group.m_balls.Append(ball);
				in >> commaOptional;
			}
			m_groups.Append(group);
		}
		m_groups.Trim();
	}
	if (cache.SetFilePosition(c_MarkFactorTag)) {
		int factor = m_markingFactor;
		cache.GetAOneIntLine(factor);
		m_markingFactor = Clamp(factor, XPhenotype::GetLow(0x13), XPhenotype::GetHigh(0x13));
	}
	if (cache.SetFilePosition(c_SpotFactorTag)) {
		int factor = m_spotFactor;
		cache.GetAOneIntLine(factor);
		m_spotFactor = Clamp(factor, XPhenotype::GetLow(0x14), XPhenotype::GetHigh(0x14));
	}
	return found;
}

void XFurInfo::StreamOut(ostream &to) const
{
	to << c_FurColorAreaTag << endl;
	for (int i = 0; i < 5; i++) {
		if (m_areas[i].m_ball >= 0) {
			to << i + 1 << " " << m_areas[i].m_ball;
			if (m_areas[i].m_rampBase >= 0)
				to << " " << c_rampbase << " " << m_areas[i].m_rampBase + 1;
			for (int j = 0; j < 15; j++)
				if (m_colors[j] == i)
					to << " " << j;
			for (j = 0; j < m_exceptions.GetSize(); j++)
				if (m_exceptions[j].m_area == i)
					to << " -" << m_exceptions[j].m_ball;
			to << endl;
		}
	}
	if (m_patternBalls.GetSize() > 0) {
		to << c_FurPatternTag << endl;
		to << c_addballs;
		for (i = 0; i < m_patternBalls.GetSize(); i++)
			if (m_patternBalls[i])
				to << " " << i + m_linez.GetBalls();
		to << endl;
	}
}

bool XFurInfo::IsMarkingPaintBall(const PaintBallSpec &spec) const
{
	for (int i = 0; i < m_groups.GetSize(); i++) {
		const MarkingGroup &group = m_groups[i];
		for (int j = 0; j < group.m_paintBalls.GetSize(); j++) {
			const PBInfo &info = group.m_paintBalls[j];
			if (info == spec)
				return true;
		}
	}
	return false;
}

void XFurInfo::SetFurPatternAddball(int ball)
{
	int i = ball - m_linez.m_balls;
	if (i >= m_patternBalls.GetSize())
		m_patternBalls.SetN(i + 1);
	m_patternBalls[i] = true;
}

void XFurInfo::SetFurColor(int area, int ball)
{
	m_areas[area].m_ball = ball;
	m_colors[area] = area;
}

void XFurInfo::SetRampBaseIndex(int area, int index)
{
	m_areas[area].m_rampBase = index;
}

// the new area is not looked at, an error of the original
void XFurInfo::ChangeFurColorArea(int ball, int)
{
	int area = m_traits[ball] - 0xe;
	if (area >= 0 && !GetBallFurInfo(ball))
		m_exceptions.Append(BallFurInfo(area, ball));
}

XFurInfo::BallFurInfo *XFurInfo::GetBallFurInfo(int ball) const
{
	for (int i = 0; i < m_exceptions.GetSize(); i++) {
		const BallFurInfo &info = m_exceptions[i];
		if (info.m_ball == ball)
			return (BallFurInfo *)&info;
	}
	return 0;
}

void XFurInfo::Init()
{
	m_traits.SetN(m_linez.GetAllBalls()).Clear();
	m_a0.SetN(m_linez.GetAllBalls()).Set(-1);
	for (int i = 0; i < m_traits.GetSize(); i++) {
		int area = m_linez.m_colorArea[i];
		int trait = GetBallArea(i);
		if (area >= 0) {
			if (m_colors[area] >= 0)
				trait = m_colors[area];
			else if (trait < 0)
				trait = 0;
		}
		m_traits[i] = (ETrait)(trait + 0xe);
	}
	for (i = 0; i < m_groups.GetSize(); i++) {
		MarkingGroup &group = m_groups[i];
		for (int j = 0; j < group.m_balls.GetSize(); j++)
			m_a0[group.m_balls[j]] = i;
	}
	m_ac = true;
	for (i = 0; i < m_groups.GetSize(); i++) {
		FixupBalls(i);
		FixupPaintBalls(i);
	}
}

void XFurInfo::FixupBalls(int index)
{
	MarkingGroup &group = m_groups[index];
	pfvector<int, const char *> &markings = group.m_10;
	group.m_34 = -1;
	markings.SetNull();
	for (int i = 0; i < group.m_balls.GetSize(); i++) {
		int ball = group.m_balls[i];
		int color = GetBaseFurColor(ball);
		if (!ColorRamps::SameRamp(color, m_linez.m_ballColor[ball])) {
			group.m_34 = ColorRamps::BaseRampColorFromColor(m_linez.m_ballColor[ball]);
			markings.AppendAllocate() = ball;
		} else
			m_a0[ball] = -1;
	}
	int size = markings.GetSize();
	if (size < markings.GetAllocated())
		markings.SetSize(size);
}

void XFurInfo::FixupPaintBalls(int index)
{
	MarkingGroup &group = m_groups[index];
	group.m_28.SetNull();
	for (int i = 0; i < group.m_paintBalls.GetSize(); i++) {
		PBInfo info = group.m_paintBalls[i];
		if (m_linez.m_textureInfo[info.m_ball].m_paint.GetSize() > info.m_paintBall) {
			const PaintBallInfo &paint = m_linez.m_textureInfo[info.m_ball].m_paint[info.m_paintBall];
			int color = ColorRamps::BaseRampColorFromColor(paint.m_color);
			int under = -1;
			if (paint.m_48 >= 0)
				under = GetBaseFurColor(info.m_ball);
			if (group.m_34 < 0 && color != under)
				group.m_34 = color;
			if (color != group.m_34)
				info.m_8 = true;
			group.m_28.Append(info);
		}
	}
	if (group.m_0 == 1 && group.m_10.GetSize() <= 0)
		group.m_28.SetNull();
	group.m_28.Trim();
}
