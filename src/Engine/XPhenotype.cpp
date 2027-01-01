// What a pet inherits: which breed of its line each part of it comes from, and its colours and sizes.
#include "PetzCommon.h"
#include "Clothing.h"
#include "XFurInfo.h"
#include "XLinez.h"
#include "XPhenotype.h"

// Colours of the palette. The number is true, by the ends of the loops.
static const int c_PossibleEyeColors[93] = {
	75, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 244, 171, 172, 173, 174,
	175, 176, 177, 178, 6, 110, 111, 112, 113, 114, 115, 116, 117, 118, 119, 130,
	131, 132, 133, 134, 135, 2, 136, 137, 138, 139, 203, 120, 121, 122, 123, 124,
	125, 126, 127, 128, 129, 100, 101, 102, 103, 104, 105, 106, 107, 108, 109, 60,
	61, 62, 63, 64, 65, 66, 67, 68, 69, 50, 51, 52, 53, 54, 55, 56,
	57, 58, 59, 90, 91, 92, 93, 94, 95, 96, 97, 98, 99,
};

static const int c_PossibleEyeLidColors[18] = {
	18, 19, 25, 28, 29, 30, 35, 36, 39, 59, 65, 91, 95, 99, 105, 109,
	125, 244,
};

// An inline function of XDrawPort.h by the way the linker took it. It stands here because its text is not yet the
// original's, and in the common header it changes the order of the exception tables of object 133.
inline long XDrawPort::ColorDistance(int a, int b)
{
	XRGBColor_tag c;
	c.red = XAbstractDraw::theirIdealBitmap.bmiColors[b].rgbRed;
	c.green = XAbstractDraw::theirIdealBitmap.bmiColors[b].rgbGreen;
	c.blue = XAbstractDraw::theirIdealBitmap.bmiColors[b].rgbBlue;
	int r = c.red, g = c.green, l = c.blue;
	c.red = XAbstractDraw::theirIdealBitmap.bmiColors[a].rgbRed;
	c.green = XAbstractDraw::theirIdealBitmap.bmiColors[a].rgbGreen;
	c.blue = XAbstractDraw::theirIdealBitmap.bmiColors[a].rgbBlue;
	int red = c.red, green = c.green, blue = c.blue;
	red -= r;
	green -= g;
	blue -= l;
	return red * red + green * green + blue * blue;
}

#define COUNT(a) (sizeof(a) / sizeof((a)[0]))

FurColor FurColor::s_Self;

FurColor::FurColor()
{
	int ramps[10] = { 0, 1, 2, 3, 4, 5, 8, 9, 10, 11 };
	int defaults[5] = { 0, 5, 2, 7, 1 };
	m_indices.SetNull();
	for (int i = 0; i < COUNT(ramps); i++) {
		m_ramps[i] = ramps[i];
		m_indices[m_ramps[i]] = i;
	}
	memcpy(m_defaults, defaults, sizeof(m_defaults));
}

int XPhenotype::GetIntVal(int trait) const
{
	int value = m_traits[trait];
	switch (trait) {
	case eTrait_EyeColor:
		return c_PossibleEyeColors[value];
	case eTrait_EyeLidColor:
		return c_PossibleEyeLidColors[value];
	case eTrait_FurColor1:
	case eTrait_FurColor1 + 1:
	case eTrait_FurColor1 + 2:
	case eTrait_FurColor1 + 3:
	case eTrait_FurColor5:
		return FurColor::GetRamp(value);
	}
	return value;
}

// guessed name: the index of the colour that looks most like it
inline int FindNearestColor(int color, const int *colors, unsigned int count)
{
	int best = 0;
	int distance = XDrawPort::ColorDistance(color, colors[0]);
	for (unsigned int i = 1; i < count; i++) {
		int d = XDrawPort::ColorDistance(color, colors[i]);
		if (d < distance) {
			best = i;
			distance = d;
			if (d <= 0)
				break;
		}
	}
	return best;
}

int XPhenotype::GetTraitValueFromLnz(ETrait trait, const Linez &linez)
{
	int value = 0;
	switch (trait) {
	case eTrait_EyeColor:
		value = FindNearestColor(linez.m_outlineColor[linez.m_iris1], c_PossibleEyeColors, COUNT(c_PossibleEyeColors));
		break;
	case eTrait_EyeLidColor:
		value = FindNearestColor(linez.m_eyelid.m_color2, c_PossibleEyeLidColors, COUNT(c_PossibleEyeLidColors));
		break;
	case eTrait_FurColor1:
	case eTrait_FurColor1 + 1:
	case eTrait_FurColor1 + 2:
	case eTrait_FurColor1 + 3:
	case eTrait_FurColor5:
		if (linez.m_furInfo) {
			int area = trait - eTrait_FurColor1;
			if (linez.m_furInfo->m_areas[area].m_ball < 0) {
				pfvector<int, const char *> areas(5);
				for (int i = 0; i < 5; i++) {
					XFurInfo *fur = linez.m_furInfo;
					if (fur->m_areas[i].m_ball >= 0)
						areas.Append(i);
				}
				if (areas.GetSize() > 0)
					area = trait < eTrait_FurColor5 ? areas[Rand(areas.GetSize())] : areas[0];
			}
			if (linez.m_furInfo->m_areas[area].m_ball >= 0)
				value = FurColor::IndexFromColor(linez.m_furInfo->GetAreaColor(area));
		}
		break;
	case eTrait_MarkingFactor:
	case eTrait_SpotFactor:
		if (linez.m_furInfo)
			value = trait == eTrait_MarkingFactor ? linez.m_furInfo->GetMarkingFactor() : linez.m_furInfo->GetSpotFactor();
		else
			value = GetNormal(trait);
		break;
	case eTrait_LegExtension:
		value = (linez.m_legExtension1 + linez.m_legExtension2) / 2;
		break;
	case eTrait_BodyExtension:
		value = linez.m_bodyExtension;

		break;
	}
	return value;
}

int XPhenotype::MixNumericAllele(ETrait trait, int a, int b) const
{
	int value = PercentChance(50) ? a : b;
	static int s_CutoffIndex = -1;
	if (s_CutoffIndex < 0)
		for (s_CutoffIndex = 0; s_CutoffIndex < COUNT(c_PossibleEyeColors); s_CutoffIndex++)
			if (c_PossibleEyeColors[s_CutoffIndex] == 120)
				break;
	switch (trait) {
	case eTrait_EyeColor:
		// the colours from the cutoff on prevail
		if ((a < s_CutoffIndex) != (b < s_CutoffIndex))
			value = a < s_CutoffIndex ? b : a;
		if (PercentChance(20)) {
			int change = rand2(0, 10) - 5;
			if (change && change + value)
				value = Clamp(change + value, 0, 92);
		}
		break;
	case eTrait_Size:
	case eTrait_MarkingFactor:
	case eTrait_SpotFactor:
	case eTrait_LegExtension:
	case eTrait_BodyExtension:
		value = a < b ? rand2(a, b) : rand2(b, a);
		break;
	}
	return value;
}

void XPhenotype::GetStaticInfo(int trait, int &low, int &high, int &normal)
{
	low = 0;
	high = -32768;
	normal = 0;
	switch (trait) {
	case eTrait_Size:
		low = 75;
		high = 160;
		normal = 100;
		break;
	case eTrait_EyeColor:
		low = 0;
		high = COUNT(c_PossibleEyeColors) - 1;
		normal = (low + high) / 2;
		break;
	case eTrait_EyeLidColor:
		low = 0;
		high = COUNT(c_PossibleEyeLidColors) - 1;
		normal = (low + high) / 2;
		break;
	case eTrait_FurColor1:
	case eTrait_FurColor1 + 1:
	case eTrait_FurColor1 + 2:
	case eTrait_FurColor1 + 3:
	case eTrait_FurColor5:
		high = 9;
		normal = FurColor::GetDefault(trait - eTrait_FurColor1);
		break;
	case eTrait_MarkingFactor:
	case eTrait_SpotFactor:
		high = 100;
		normal = 100;
		break;
	case eTrait_LegExtension:
		low = -20;
		normal = 0;
		high = 20;
		break;
	case eTrait_BodyExtension:
		low = -50;
		normal = 0;
		high = 30;
		break;
	}
}

XPhenotype::EVal XPhenotype::GetInfo(int trait, int &low, int &high, int &normal) const
{
	low = 0;
	high = -32768;
	normal = 0;
	EVal kind = eVal_Number;
	switch (trait) {
	case eTrait_PrimaryBreed:
	case eTrait_Ears:
	case eTrait_Head:
	case eTrait_Whiskers:
	case eTrait_Feet:
	case eTrait_Legs:
	case eTrait_Tail:
	case eTrait_Body:
	case eTrait_10:
	case eTrait_11:
		high = Max(0, GetAncestorCount() - 1);
		kind = eVal_Ancestor;
		break;
	case eTrait_21:
	case eTrait_22:
		high = Max(0, GetAncestorCount() - 1);
		kind = eVal_Ancestor;
		break;
	default:
		GetStaticInfo(trait, low, high, normal);
		break;
	}
	return kind;
}

int XPhenotype::AppendAncestor(const char *name, unsigned int seed, const XLibraryList *libraries)
{
	for (int i = 0; i < GetAncestorCount(); i++) {
		const Linez &linez = GetAncestor(i);
		if (seed == linez.GetRandSeed() && _stricmp(name, linez.GetFileName()) == 0)
			return i;
	}
	m_ancestors->m_list.AppendAllocate();
	_Load(i, name, seed, libraries);
	return i;
}

void XPhenotype::ShuffleTraits()
{
	for (int i = 1; i < eTrait_Count; i++) {
		int low, high, normal;
		GetInfo(i, low, high, normal);
		m_traits[i] = rand2(low, high);
	}
	SyncSizeToPrimary();
}

void XPhenotype::ShuffleTraits(int a, int b)
{
	for (int i = 1; i < eTrait_Count; i++) {
		int low, high, normal;
		if (GetInfo(i, low, high, normal) == eVal_Ancestor)
			m_traits[i] = PercentChance(50) ? a : b;
		else
			m_traits[i] = rand2(low, high);
	}
	SyncSizeToPrimary();
}

void XPhenotype::SetToDefault(int ancestor)
{
	int low, high, normal;
	for (int i = 1; i < eTrait_Count; i++) {
		if (ancestor < 0 || (IsAncestor(i) && !(i >= eTrait_21 && i <= eTrait_22))) {
			GetInfo(i, low, high, normal);
			m_traits[i] = IsAncestor(i) && ancestor >= 0 ? ancestor : normal;
			if (i >= eTrait_21 && i <= eTrait_22)
				m_traits[i] = normal;
		}
	}
	SyncSizeToPrimary();
	m_traits[eTrait_LegExtension] = GetDefault(eTrait_LegExtension);
	m_traits[eTrait_BodyExtension] = GetDefault(eTrait_BodyExtension);
}

void XPhenotype::SyncSizeToPrimary()
{
	m_traits[eTrait_Size] = GetTraitLinez(eTrait_PrimaryBreed).m_defaultScale1;
}

void XPhenotype::SyncKittenToAdult(const XPhenotype &adult)
{
	m_traits = adult.m_traits;
	m_74 = adult.m_74;
	SyncSizeToPrimary();
}

int XPhenotype::AdjustKittenSizeTrait(ETrait trait, const ETrait from, const XPhenotype &adult)
{
	int &value = m_traits[trait];
	switch (trait) {
	case eTrait_Size:
		value = GetTraitLinez(from).m_defaultScale1 * adult.m_traits[eTrait_Size] * 100
			/ (adult.GetTraitLinez(from).m_defaultScale1 * 100);
		break;
	}
	return value;
}

XPhenotype &XPhenotype::CreateKittenFromAdult(const XPhenotype &adult)
{
	int count = adult.GetAncestorCount();
	m_ancestors->m_list.SetN(count);
	m_traits = adult.m_traits;
	m_74 = adult.m_74;
	for (int i = 0; i < count; i++) {
		char name[MAX_PATH];
		const Linez &linez = adult.m_ancestors->m_list[i];
		const XLibraryList *libraries = linez.GetLibraries();
		unsigned int seed = linez.GetRandSeed();
		_Load(i, linez.GetKittenLnzFileName(name), seed, libraries);
	}
	AdjustKittenSizeTrait(eTrait_Size, eTrait_Body, adult);
	return *this;
}

XPhenotype &XPhenotype::SetTrait(int trait, int value)
{
	int low, high, normal;
	GetInfo(trait, low, high, normal);
	m_traits[trait] = Clamp(value, low, high);
	return *this;
}

void XPhenotype::_Load(int ancestor, const char *name, unsigned int seed, const XLibraryList *libraries)
{
	Linez &linez = GetAncestor(ancestor);
	linez.SetLibraries(libraries);
	linez.LoadSexLinezFile(name, seed, 0);
	linez.m_clothing->TakeOffAll();
}

int XPhenotype::CalculatePrimaryBreed()
{
	const Linez *list = m_ancestors->m_list.m_data;
	int best = eTrait_Head;
	int size = m_traits[eTrait_Size];
	for (int i = eTrait_Ears; i <= eTrait_10; i++) {
		const Linez &b = list[m_traits[i]];
		const Linez &a = list[m_traits[best]];
		if (&a != &b && abs(b.m_defaultScale1 - size) < abs(a.m_defaultScale1 - size))
			best = i;
	}
	return m_traits[eTrait_PrimaryBreed] = m_traits[best];
}

void XPhenotype::FindMyTraits(const char *name, pfvector<ETrait, const char *> &mine, pfvector<ETrait, const char *> &others) const
{
	mine.SetNull();
	others.SetNull();
	for (int i = 1; i < eTrait_Count; i++) {
		if (IsAncestor(i)) {
			const Linez &linez = GetTraitLinez(i);
			if (_stricmp(name, linez.GetFileName()) == 0)
				mine.Append((ETrait)i);
			else
				others.Append((ETrait)i);
		}
	}
}
