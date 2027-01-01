// Which balls make up a dog or a cat. Names of the class and its functions true, of fields guessed.
// Made from the map (tools/make_header.py); home is object 60.
#ifndef XSPECIESINFO_H
#define XSPECIESINFO_H

#include "PfVector.h"

class LinezCache;
enum ESpecies;
enum ETrait;
enum EBodyArea;

class XSpeciesInfo {
public:
	struct Tag {
		const char *m_section;	// of the .lnz file
		bool m_isHead;		// the area belongs to the head
	};
	struct BodyAreaInfo {
		int m_count;		// how many balls the area has
	};

	XSpeciesInfo() { SetDefaults(); }	// proven by the constructor of Linez
	virtual ~XSpeciesInfo() {}
	virtual bool IsBallPartOf(int, ETrait) const;
	bool IsAHeadBall(int ball) const { const EBodyArea &area = m_bodyAreas[ball]; return c_BodyAreaInfo[area].m_isHead; }
	bool IsValid() const;
	XSpeciesInfo &SetDefaults();
	void InitBodyAreaDefaults();
	void ParseKeyBalls(LinezCache &);
	void ParseBodyAreas(LinezCache &);
	void FixupBodyAreas();
	void StreamOut(ostream &) const;
	ETrait GetTraitFromBall(int) const;
	static const int c_lnzVersion;
	static const Tag c_BodyAreaInfo[21];

	// guessed names
	int GetBalls() const { return m_balls; }
	int GetAllBalls() const { return m_addedBalls + m_balls; }
	void SetBallCount(int balls) { m_balls = balls; }	// guessed; proven that XBallzDataBase::LoadBallzHeader calls one more

	bool m_valid;
	int m_balls;			// 0x08  balls of the skeleton; the added ones are counted from here on
	int m_addedBalls;
	int m_addedCount;		// 0x10  compared with the index of an added ball (Clothing.cpp)
	int m_14;
	ESpecies m_species;		// 0x18  0: none
	pfarray<BodyAreaInfo, 21> m_areaInfo;	// 0x1c
	int m_headBalls;		// 0x70  in the areas of the head
	pfarray<EBodyArea, 512> m_bodyAreas;	// 0x74  of each ball
	pfarray<int, 10> m_keyBalls;	// 0x874
	bool m_89c;			// there are key balls 4 and 5
	bool m_89d;			// and 6
	bool m_89e;			// and 3
	int m_eye1, m_eye2;		// 0x8a0
	int m_iris1, m_iris2;	// 0x8a8  their colour is the eye colour (XPhenotype)
};

#endif
