// Which balls make up a dog or a cat, and which ball hangs on which.
#include "PetzCommon.h"
#include "LinezCache.h"
#include "ETrait.h"

// Values true, names guessed after the sections of the .lnz files.
enum EBodyArea {
	eBodyArea_None,
	eBodyArea_Body,
	eBodyArea_RightLeg,
	eBodyArea_LeftLeg,
	eBodyArea_RightHand,
	eBodyArea_LeftHand,
	eBodyArea_RightFoot,
	eBodyArea_LeftFoot,
	eBodyArea_Head,
	eBodyArea_RightArm,
	eBodyArea_LeftArm,
	eBodyArea_RightEar,
	eBodyArea_LeftEar,
	eBodyArea_Tail,
	eBodyArea_Whisker,
	eBodyArea_Jowlz,
	eBodyArea_Nose,
	eBodyArea_RightBrow,
	eBodyArea_LeftBrow,
	eBodyArea_Extra,
	eBodyArea_ExtraHead,
};

struct BodyAreaEntry {
	int m_ball;
	EBodyArea m_area;
};

const int XSpeciesInfo::c_lnzVersion = 2;

const XSpeciesInfo::Tag XSpeciesInfo::c_BodyAreaInfo[21] = {
	{ 0, false },
	{ "[Body Balls]", false },
	{ "[Right Leg Balls]", false },
	{ "[Left Leg Balls]", false },
	{ "[Right Hand Balls]", false },
	{ "[Left Hand Balls]", false },
	{ "[Right Foot Balls]", false },
	{ "[Left Foot Balls]", false },
	{ "[Head Balls]", true },
	{ "[Right Arm Balls]", false },
	{ "[Left Arm Balls]", false },
	{ "[Right Ear Balls]", true },
	{ "[Left Ear Balls]", true },
	{ "[Tail Balls]", false },
	{ "[Whisker Balls]", true },
	{ "[Jowlz Balls]", true },
	{ 0, true },
	{ "[Right Brow Balls]", true },
	{ "[Left Brow Balls]", true },
	{ "[Extra Balls]", false },
	{ "[Extra Head Balls]", true },
};

static const BodyAreaEntry c_CatBodyAreas[67] = {
	{ 0, eBodyArea_LeftLeg }, { 1, eBodyArea_RightLeg }, { 2, eBodyArea_Body }, { 3, eBodyArea_Body },
	{ 4, eBodyArea_Jowlz }, { 5, eBodyArea_Jowlz }, { 6, eBodyArea_Body }, { 7, eBodyArea_Jowlz },
	{ 8, eBodyArea_LeftEar }, { 9, eBodyArea_LeftEar }, { 10, eBodyArea_RightEar }, { 11, eBodyArea_RightEar },
	{ 12, eBodyArea_LeftArm }, { 13, eBodyArea_RightArm }, { 14, eBodyArea_Head }, { 15, eBodyArea_Head },
	{ 16, eBodyArea_LeftHand }, { 17, eBodyArea_LeftHand }, { 18, eBodyArea_LeftHand }, { 19, eBodyArea_RightHand },
	{ 20, eBodyArea_RightHand }, { 21, eBodyArea_RightHand }, { 22, eBodyArea_LeftHand }, { 23, eBodyArea_RightHand },
	{ 24, eBodyArea_Head }, { 25, eBodyArea_LeftLeg }, { 26, eBodyArea_RightLeg }, { 27, eBodyArea_Head },
	{ 28, eBodyArea_Head }, { 29, eBodyArea_Jowlz }, { 30, eBodyArea_Jowlz }, { 31, eBodyArea_Jowlz },
	{ 32, eBodyArea_LeftLeg }, { 33, eBodyArea_RightLeg }, { 34, eBodyArea_LeftFoot }, { 35, eBodyArea_RightFoot },
	{ 36, eBodyArea_Head }, { 37, eBodyArea_Jowlz }, { 38, eBodyArea_LeftArm }, { 39, eBodyArea_RightArm },
	{ 40, eBodyArea_Jowlz }, { 41, eBodyArea_LeftFoot }, { 42, eBodyArea_RightFoot }, { 43, eBodyArea_Tail },
	{ 44, eBodyArea_Tail }, { 45, eBodyArea_Tail }, { 46, eBodyArea_Tail }, { 47, eBodyArea_Tail },
	{ 48, eBodyArea_Tail }, { 49, eBodyArea_LeftFoot }, { 50, eBodyArea_LeftFoot }, { 51, eBodyArea_LeftFoot },
	{ 52, eBodyArea_RightFoot }, { 53, eBodyArea_RightFoot }, { 54, eBodyArea_RightFoot }, { 55, eBodyArea_Nose },
	{ 56, eBodyArea_Nose }, { 57, eBodyArea_Whisker }, { 58, eBodyArea_Whisker }, { 59, eBodyArea_Whisker },
	{ 60, eBodyArea_Whisker }, { 61, eBodyArea_Whisker }, { 62, eBodyArea_Whisker }, { 63, eBodyArea_LeftArm },
	{ 64, eBodyArea_RightArm }, { 65, eBodyArea_None }, { 66, eBodyArea_None },
};

static const BodyAreaEntry c_DogBodyAreas[67] = {
	{ 0, eBodyArea_LeftLeg }, { 1, eBodyArea_LeftBrow }, { 2, eBodyArea_LeftBrow }, { 3, eBodyArea_LeftBrow },
	{ 4, eBodyArea_LeftEar }, { 5, eBodyArea_LeftEar }, { 6, eBodyArea_LeftEar }, { 7, eBodyArea_LeftArm },
	{ 8, eBodyArea_Head }, { 9, eBodyArea_LeftHand }, { 10, eBodyArea_LeftHand }, { 11, eBodyArea_LeftHand },
	{ 12, eBodyArea_LeftFoot }, { 13, eBodyArea_LeftHand }, { 14, eBodyArea_Head }, { 15, eBodyArea_Jowlz },
	{ 16, eBodyArea_LeftLeg }, { 17, eBodyArea_Jowlz }, { 18, eBodyArea_LeftArm }, { 19, eBodyArea_LeftLeg },
	{ 20, eBodyArea_LeftFoot }, { 21, eBodyArea_LeftFoot }, { 22, eBodyArea_LeftFoot }, { 23, eBodyArea_LeftArm },
	{ 24, eBodyArea_RightLeg }, { 25, eBodyArea_RightBrow }, { 26, eBodyArea_RightBrow }, { 27, eBodyArea_RightBrow },
	{ 28, eBodyArea_RightEar }, { 29, eBodyArea_RightEar }, { 30, eBodyArea_RightEar }, { 31, eBodyArea_RightArm },
	{ 32, eBodyArea_Head }, { 33, eBodyArea_RightHand }, { 34, eBodyArea_RightHand }, { 35, eBodyArea_RightHand },
	{ 36, eBodyArea_RightFoot }, { 37, eBodyArea_RightHand }, { 38, eBodyArea_Head }, { 39, eBodyArea_Jowlz },
	{ 40, eBodyArea_RightLeg }, { 41, eBodyArea_Jowlz }, { 42, eBodyArea_RightArm }, { 43, eBodyArea_RightLeg },
	{ 44, eBodyArea_RightFoot }, { 45, eBodyArea_RightFoot }, { 46, eBodyArea_RightFoot }, { 47, eBodyArea_RightArm },
	{ 48, eBodyArea_Body }, { 49, eBodyArea_Body }, { 50, eBodyArea_Body }, { 51, eBodyArea_Jowlz },
	{ 52, eBodyArea_Head }, { 53, eBodyArea_Jowlz }, { 54, eBodyArea_Head }, { 55, eBodyArea_Jowlz },
	{ 56, eBodyArea_Jowlz }, { 57, eBodyArea_Tail }, { 58, eBodyArea_Tail }, { 59, eBodyArea_Tail },
	{ 60, eBodyArea_Tail }, { 61, eBodyArea_Tail }, { 62, eBodyArea_Tail }, { 63, eBodyArea_Nose },
	{ 64, eBodyArea_Nose }, { 65, eBodyArea_None }, { 66, eBodyArea_None },
};

// ball, the ball it hangs on
static const XSkeleton::STreeInfo c_CatTreeInfo[59] = {
	{ 0, 32 }, { 4, 24 }, { 8, 24 }, { 9, 8 }, { 12, 38 }, { 14, 24 }, { 16, 22 }, { 17, 22 }, { 18, 22 }, { 22, 63 },
	{ 25, 3 }, { 27, 14 }, { 30, 24 }, { 32, 25 }, { 34, 41 }, { 38, 6 }, { 63, 12 }, { 41, 0 }, { 49, 34 }, { 50, 34 },
	{ 51, 34 }, { 1, 33 }, { 5, 24 }, { 10, 24 }, { 11, 10 }, { 13, 39 }, { 15, 24 }, { 19, 23 }, { 20, 23 }, { 21, 23 },
	{ 23, 64 }, { 26, 3 }, { 28, 15 }, { 31, 24 }, { 33, 26 }, { 35, 42 }, { 39, 6 }, { 64, 13 }, { 42, 1 }, { 52, 35 },
	{ 53, 35 }, { 54, 35 }, { 2, -1 }, { 3, 2 }, { 6, 2 }, { 7, 29 }, { 24, 36 }, { 29, 40 }, { 36, 6 }, { 37, 40 },
	{ 40, 24 }, { 43, 3 }, { 44, 43 }, { 45, 44 }, { 46, 45 }, { 47, 46 }, { 48, 47 }, { 55, 40 }, { 56, 40 },
};

static const XSkeleton::STreeInfo c_DogTreeInfo[65] = {
	{ 0, 16 }, { 1, 52 }, { 2, 52 }, { 3, 52 }, { 4, 6 }, { 5, 6 }, { 6, 52 }, { 7, 18 }, { 8, 52 }, { 9, 13 },
	{ 10, 13 }, { 11, 13 }, { 12, 0 }, { 13, 23 }, { 14, 8 }, { 15, 52 }, { 16, 19 }, { 17, 55 }, { 18, 50 }, { 19, 49 },
	{ 20, 12 }, { 21, 12 }, { 22, 12 }, { 23, 7 }, { 24, 40 }, { 25, 52 }, { 26, 52 }, { 27, 52 }, { 28, 30 }, { 29, 30 },
	{ 30, 52 }, { 31, 42 }, { 32, 52 }, { 33, 37 }, { 34, 37 }, { 35, 37 }, { 36, 24 }, { 37, 47 }, { 38, 32 }, { 39, 52 },
	{ 40, 43 }, { 41, 55 }, { 42, 50 }, { 43, 49 }, { 44, 36 }, { 45, 36 }, { 46, 36 }, { 47, 31 }, { 48, -1 }, { 49, 48 },
	{ 50, 48 }, { 51, 53 }, { 52, 54 }, { 53, 56 }, { 54, 50 }, { 55, 56 }, { 56, 52 }, { 57, 49 }, { 58, 57 }, { 59, 58 },
	{ 60, 59 }, { 61, 60 }, { 62, 61 }, { 63, 56 }, { 64, 56 },
};

pfarray<XSkeleton *, 4> XSkeleton::s_Skeletons;

// Guessed: name and form. The exe has a destructor of something static that deletes the skeletons, and no
// name for it. Of 50 names tried s_SkeletonFree is the one that leaves the constants in .bss where they are.
static struct SkeletonFree {
	~SkeletonFree() { XSkeleton::s_Skeletons._deletePointers(XSkeleton::s_Skeletons.m_data, 4); }
} s_SkeletonFree;

bool XSpeciesInfo::IsValid() const
{
	return m_valid;
}

XSpeciesInfo &XSpeciesInfo::SetDefaults()
{
	m_valid = false;
	m_balls = -1;
	m_addedBalls = 0;
	m_addedCount = 0;
	m_14 = 1;
	m_species = (ESpecies)0;
	m_areaInfo.SetNull();
	m_headBalls = 0;
	m_bodyAreas.SetNull();
	m_keyBalls.Set(-1);
	m_iris2 = m_iris1 = m_eye2 = m_eye1 = -1;
	m_89e = m_89d = m_89c = false;
	return *this;
}

void XSpeciesInfo::InitBodyAreaDefaults()
{
	int i;
	switch (m_species) {
	case 1:
		for (i = 0; i < 67; i++)
			m_bodyAreas[i] = c_CatBodyAreas[i].m_area;
		break;
	case 2:
		for (i = 0; i < 67; i++)
			m_bodyAreas[i] = c_DogBodyAreas[i].m_area;
		break;
	}
}

void XSpeciesInfo::ParseKeyBalls(LinezCache &cache)
{
	if (cache.SetFilePosition("[Key Balls]")) {
		m_keyBalls.Set(-1);
		m_89e = m_89d = m_89c = false;
		for (int i = 0; i < 10 && cache.GetAOneIntLine(m_keyBalls[i]); i++)
			;
	}
	m_89c = m_keyBalls[4] >= 0 && m_keyBalls[5] >= 0;
	m_89d = m_89c && m_keyBalls[6] >= 0;
	m_89e = m_89c && m_keyBalls[3] >= 0;
	if (cache.SetFilePosition("[Eyes]")) {
		cache.GetATwoIntLine(m_eye1, m_eye2, false);
		cache.GetATwoIntLine(m_iris1, m_iris2, false);
	}
}

void XSpeciesInfo::ParseBodyAreas(LinezCache &cache)
{
	if (m_species == 0 || m_14 > 1) {
		for (int i = 1; i < 21; i++) {
			if (c_BodyAreaInfo[i].m_section && cache.SetFilePosition(c_BodyAreaInfo[i].m_section)) {
				int ball;
				while (cache.GetAOneIntLine(ball))
					m_bodyAreas[ball] = (EBodyArea)i;
			}
		}
	}
	FixupBodyAreas();
}

void XSpeciesInfo::FixupBodyAreas()
{
	m_areaInfo.Clear();
	for (int i = 0; i < GetAllBalls(); i++)
		m_areaInfo[m_bodyAreas[i]].m_count++;
	m_headBalls = m_areaInfo[eBodyArea_Head].m_count + m_areaInfo[eBodyArea_RightEar].m_count
		+ m_areaInfo[eBodyArea_LeftEar].m_count + m_areaInfo[eBodyArea_Whisker].m_count
		+ m_areaInfo[eBodyArea_Jowlz].m_count + m_areaInfo[eBodyArea_Nose].m_count
		+ m_areaInfo[eBodyArea_RightBrow].m_count + m_areaInfo[eBodyArea_LeftBrow].m_count
		+ m_areaInfo[eBodyArea_ExtraHead].m_count;
}

void XSpeciesInfo::StreamOut(ostream &to) const
{
	if (m_species == 0) {
		for (int i = 1; i < 21; i++) {
			if (c_BodyAreaInfo[i].m_section && m_areaInfo[i].m_count > 0) {
				to << c_BodyAreaInfo[i].m_section << endl;
				for (int ball = 0; ball < m_balls; ball++) {
					if (m_bodyAreas[ball] == i)
						to << ball << endl;
				}
			}
		}
	}
	to << "[Eyes]" << endl;
	to << m_eye1 << " " << m_eye2 << endl;
	to << m_iris1 << " " << m_iris2 << endl;
	for (int count = 10; count > 0; count--)
		if (m_keyBalls[count - 1] != -1)
			break;
	if (count > 0) {
		to << "[Key Balls]" << endl;
		for (int i = 0; i < count; i++)
			to << m_keyBalls[i] << endl;
	}
}

bool XSpeciesInfo::IsBallPartOf(int ball, ETrait trait) const
{
	bool is = false;
	EBodyArea area;
	switch (trait) {
	case eTrait_Ears:
		area = m_bodyAreas[ball];
		is = area == eBodyArea_LeftEar || area == eBodyArea_RightEar;
		break;
	case eTrait_Head:
		area = m_bodyAreas[ball];
		is = c_BodyAreaInfo[area].m_isHead && area != eBodyArea_LeftEar && area != eBodyArea_RightEar && area != eBodyArea_Whisker;
		break;
	case eTrait_Whiskers:
		is = m_bodyAreas[ball] == eBodyArea_Whisker;
		break;
	case eTrait_Feet:
		area = m_bodyAreas[ball];
		is = area == eBodyArea_RightFoot || area == eBodyArea_LeftFoot || area == eBodyArea_RightHand || area == eBodyArea_LeftHand;
		break;
	case eTrait_Legs:
		area = m_bodyAreas[ball];
		is = area == eBodyArea_RightLeg || area == eBodyArea_LeftLeg || area == eBodyArea_RightArm || area == eBodyArea_LeftArm;
		break;
	case eTrait_Tail:
		is = m_bodyAreas[ball] == eBodyArea_Tail;
		break;
	case eTrait_Body:
		is = m_bodyAreas[ball] == eBodyArea_Body;
		break;
	}
	return is;
}

ETrait XSpeciesInfo::GetTraitFromBall(int ball) const
{
	ETrait trait = eTrait_Count;
	for (int i = eTrait_Ears; i <= eTrait_10; i++)
		if (IsBallPartOf(ball, (ETrait)i)) {
			trait = (ETrait)i;
			break;
		}
	return trait;
}

XSkeleton::XSkeleton(ESpecies species) : m_species(species), m_nodes(67), m_count(67), m_root(-1)
{
	switch (m_species) {
	case 1:
		_initTree(2, c_CatTreeInfo, 59);
		break;
	case 2:
		_initTree(48, c_DogTreeInfo, 65);
		break;
	}
}

XSkeleton::~XSkeleton()
{
	m_nodes.DeletePointers().SetNull();
}

bool XSkeleton::CanAttach(int a, int b) const
{
	if (m_nodes[a]->m_parent == b || m_nodes[b]->m_parent == a)
		return true;
	return false;
}

void XSkeleton::_initTree(int root, const STreeInfo *const info, unsigned int count)
{
	pfvector<int, const char *> children(m_count);
	m_nodes.SetN(m_count);
	for (int i = count - 1; i >= 0; i--)
		AddNode(info[i]);
	m_root = root;
	children.SetN(m_nodes.GetSize()).Clear();
	for (i = 0; i < m_nodes.GetSize(); i++)
		if (m_nodes[i] && m_nodes[i]->m_parent >= 0)
			children[m_nodes[i]->m_parent]++;
	for (i = 0; i < m_nodes.GetSize(); i++)
		if (m_nodes[i])
			m_nodes[i]->m_children.SetSize(children[i]);
	for (i = 0; i < m_nodes.GetSize(); i++)
		if (m_nodes[i] && m_nodes[i]->m_parent >= 0)
			m_nodes[m_nodes[i]->m_parent]->m_children.Append(i);
}
