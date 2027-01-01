// What a pet inherits, one by one. In a file of its own because XSkeleton.cpp uses it and does not know
// XPhenotype.h: by the numbers of its initialisers. Name of the enum true, of the file guessed.
#ifndef ETRAIT_H
#define ETRAIT_H

// Values true, names guessed after what GetTraitValueFromLnz reads for them and after the balls that belong
// to them (XSpeciesInfo::IsBallPartOf).
enum ETrait {
	eTrait_PrimaryBreed = 1,	// 1 and 3 to 11: which ancestor it is from
	eTrait_Size,
	eTrait_Ears,
	eTrait_Head,
	eTrait_Whiskers,
	eTrait_Feet,
	eTrait_Legs,
	eTrait_Tail,
	eTrait_Body,
	eTrait_10,			// 10, 11: not known
	eTrait_11,
	eTrait_EyeColor,		// an index into the possible colours
	eTrait_EyeLidColor,
	eTrait_FurColor1,		// to 18: an index into FurColor
	eTrait_FurColor5 = 18,
	eTrait_MarkingFactor,
	eTrait_SpotFactor,
	eTrait_21,			// 21, 22: from an ancestor too
	eTrait_22,
	eTrait_LegExtension,
	eTrait_BodyExtension,
	eTrait_Count			// true value: all loops end here
};

#endif
