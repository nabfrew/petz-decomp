// The ramps of the palette: from colour Base on Ramps ramps of PerRamp colours each.
// Names of the class and of its static functions true, the others guessed.
#ifndef XTCOLORRAMPS_H
#define XTCOLORRAMPS_H

#include <stdlib.h>

// A check that makes no code, as in pfvector. That RampIndexFromColor and BaseRampColorFromColor cost about 20 more than
// their code is measured in XFurInfo::FixupPaintBalls (which matches only so) and agrees with
// XPhenotype::GetTraitValueFromLnz; that RampIndexFromColor is not tiny is proven by its calls in objects 36, 46, 51
// and 59. That it is two checks, and of what, is a guess.
#define RAMP_CHECK(x) if (0 && !(x)) abort()

template <int Base, int Ramps, int PerRamp, int P4, int P5> class XTColorRamps {	// P4, P5: not known (1, 2)
public:
	static bool IsInRamp(int color) { return color >= Base && color < Base + Ramps * PerRamp; }
	static int RampIndexFromColor(int color)
	{
		RAMP_CHECK(color >= 0);
		RAMP_CHECK(color < 256);
		int ramp = 0;
		if (IsInRamp(color))
			ramp = (color - Base) / PerRamp;
		return ramp;
	}
	// the place in its ramp; a true name, by its calls in object 59
	static int IndexInRamp(int color)
	{
		RAMP_CHECK(color >= 0);
		RAMP_CHECK(color < 256);
		int index = 0;
		if (IsInRamp(color))
			index = (color - Base) % PerRamp;
		return index;
	}
	// guessed name, by XBallz::SetIndivBallColor and SetGroupColor
	static int ColorFromRamp(int ramp, int shade) { int base = ramp * PerRamp + Base; return base + shade; }
	// the four colours of an .lnz file that stand for others
	static int FixupColor(int &color)
	{
		if (color == 0)
			color = 0xf4;
		if (color == 0xff)
			color = 0xf5;
		if (color == 8)
			color = 0xf8;
		if (color == 9)
			color = 7;
		return color;
	}
	static int BaseRampColorFromColor(int color)
	{
		RAMP_CHECK(color >= 0);
		RAMP_CHECK(color < 256);
		int base = color;
		if (IsInRamp(color))
			base = RampIndexFromColor(color) * PerRamp + Base;
		return base;
	}
	static bool SameRamp(int a, int b)
	{
		return a == b || (IsInRamp(a) && IsInRamp(b) && RampIndexFromColor(a) == RampIndexFromColor(b));
	}
};

typedef XTColorRamps<10, 14, 10, 1, 2> ColorRamps;	// guessed name

#endif
