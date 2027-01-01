// How the looks of a kitten or puppy are put together: part by part from the breeds its phenotype names.
#include "PetzCommon.h"
#include "Clothing.h"
#include "ClothingInfo.h"
#include "XFurInfo.h"
#include "XLinez.h"
#include "XPhenotype.h"
#include "XSex.h"
#include "XSkeleton.h"

// Draws random numbers from a seed of its own as long as it stands.
class StSetRandSeed {
public:
	StSetRandSeed(unsigned int seed) { srand(seed); }
	~StSetRandSeed() { Randomize(); }
};

inline void TakeAllOff(Clothing &clothing) { clothing.m_flats.SetNull(); clothing.m_adds.SetNull(); }
inline void TakePercent(XTVector3<int, long> &v, int percent)
{
	v *= percent;
	v /= 100;
}
inline bool IsIris(const XSpeciesInfo &info, int ball) { return ball == info.m_iris1 || ball == info.m_iris2; }
inline int GetFurIndex(int color);
inline int GetColorArea(int color) { return GetFurIndex(color) + 5; }
inline int GetArea(const XFurInfo &info, int ball) { return info.m_traits[ball] - eTrait_FurColor1; }
inline bool IsEyeBall(const XSpeciesInfo &info, int ball)
{
	return IsIris(info, ball) || ball == info.m_eye1 || ball == info.m_eye2;
}
inline bool IsPawBall(const XSpeciesInfo &info, int ball)
{
	const EBodyArea &area = info.m_bodyAreas[ball];
	return area == 6 || area == 7 || area == 4 || area == 5;
}
inline bool IsEarBall(const XSpeciesInfo &info, int ball)
{
	const EBodyArea &area = info.m_bodyAreas[ball];
	return area == 11 || area == 12;
}
inline bool IsTongueBall(const XSpeciesInfo &info, int ball) { return info.m_bodyAreas[ball] == 16; }
inline bool HasNoOutline(DrawModeType type) { return type == -1 || type == -4 || type == -3; }
inline int GetFurIndex(int color) { return FurColor::s_Self.m_indices[ColorRamps::IsInRamp(color) ? ColorRamps::RampIndexFromColor(color) : 2]; }

void XSex::ResetBeforeMixTraits()
{
	m_cache->ClearCache();
	m_cache->SetFile("Kid", 1);
	TakeAllOff(*m_clothing);
	SafeDelete(m_adjustment);
	SafeDelete(m_furInfo);
	m_furInfo = new XFurInfo(*this);
	m_littleOne[0] = 0;
	ClearTextures();
	ClearTextureInfo();
	for (int i = 0; i < m_balls; i++)
		if (m_bodyAreas[i] > 0)
			m_omitted[i] = false;
	m_14 = c_lnzVersion;
	m_lineCount = 0;
	m_37d0 = 0;
	m_lines.Clear();
	m_linesOfBall.Clear();
	m_whiskers.Clear();
	m_ballsOfBall.Clear();
	m_bodyExtension = 0;
	m_faceExtension = 0;
	m_earExtension = 100;
	m_legExtension1 = 0;
	m_legExtension2 = 0;
	m_headEnlargement1 = 100;
	m_headEnlargement2 = 0;
	m_feetEnlargement1 = 100;
	m_feetEnlargement2 = 0;
	m_defaultScale1 = 100;
	m_defaultScale2 = 130;
	m_fatPercent.Clear();
	m_fatAdd.Clear();
	m_moveCount = 0;
	m_15108 = false;
	m_addedBalls = m_addedCount = 10;
	m_1510c = 0;
	m_adds.Clear();
	m_adds.SetN(m_addedBalls);
	m_1b268 = false;
	m_projectCount = 0;
	m_fuzz.Clear();
	m_ballSize.Clear();
	m_extraFuzz.Clear();
	SetBallInfoDefaults();
}

void XSex::InitFromBaseLNZ(const Linez &linez)
{
	for (int i = 0; i < 10; i++) {
		BallAdd &add = m_added[i];
		add = linez.m_added[i];
		add.m_texture = -1;
		add.m_colorArea = -1;
	}
}

int XSex::GetEffectiveBaseTongueSize(int ball, const Linez &linez) const
{
	static const int c_TongeSizes[][2] = { { 20, 23 }, { 13, 16 }, { 20, 23 }, { 20, 23 } };
	return c_TongeSizes[m_species][ball - (m_species == 1 ? 55 : 63)];
}

int XSex::CalcBallSizeDiff(int ball, int diff, const Linez &linez) const
{
	EBodyArea area = linez.m_bodyAreas[ball];
	int percent;
	if (linez.IsAHeadBall(ball))
		percent = linez.m_headEnlargement2 + linez.m_headEnlargement1;
	else if (IsPawBall(linez, ball))
		percent = linez.m_feetEnlargement2 + linez.m_feetEnlargement1;
	else
		percent = 100;
	int size = m_mother.m_ballSizes[ball];
	int newSize = size * percent / 100;
	if (size <= 0) {
		if (area == 16)
			newSize = size = GetEffectiveBaseTongueSize(ball, linez);
		else
			newSize = size = 0;
	}
	return (diff + newSize) * linez.m_defaultScale2 / linez.m_defaultScale1 - size;
}

int XSex::CalcOutlineColor(int color, int ballColor, DrawModeType type, bool keep) const
{
	if (color >= 0 && !(ColorRamps::IsInRamp(color) && ColorRamps::IsInRamp(ballColor)
		&& ColorRamps::RampIndexFromColor(color) == ColorRamps::RampIndexFromColor(ballColor) && (keep || HasNoOutline(type)))
		&& !HasNoOutline(type)) {
		if (!ColorRamps::IsInRamp(color) && color != 0xf4)
			cprintf(0x40, "#### WARNING: non-ramp/non-black outlinecolor = %d, incolor = %d", color, ballColor);
		return 0xf4;
	}
	return -1;
}

int XSex::GetFurColorTraitArea(const Linez &linez, int ball) const
{
	if (linez.m_furInfo)
		return linez.m_furInfo->m_traits[ball] - eTrait_FurColor1;
	return linez.m_colorArea[ball] >= 0 ? 0 : -1;
}

void XSex::CopyBallInfo(int ball, const Linez &linez, ETrait trait)
{
	int area = GetFurColorTraitArea(linez, ball);
	if (ball < linez.m_balls) {
		m_omitted[ball] = linez.m_omitted[ball];
		m_ballSize[ball] = CalcBallSizeDiff(ball, linez.m_ballSize[ball], linez);
		DrawModeType type = (DrawModeType)linez.m_outline[ball];
		m_outline[ball] = type;
		m_outlineColor[ball] = IsEyeBall(linez, ball) ? linez.m_outlineColor[ball]
			: CalcOutlineColor(linez.m_outlineColor[ball], linez.m_ballColor[ball], type, false);
		m_fuzz[ball] = linez.m_fuzz[ball];
		m_colorArea[ball] = area;
		m_color[ball] = linez.m_ballColor[ball];
	} else {
		m_omitted[m_balls + m_addedBalls] = linez.m_omitted[ball];
		int i = ball - linez.m_balls;
		const BallAdd &from = linez.m_added[i];
		BallAdd &to = m_added[m_addedBalls];
		m_adds.Append(AddLookup(&linez, i, trait));
		to.SetDefaults();
		to.m_base = from.m_base;
		to.m_offset = from.m_offset;
		to.m_ballSize = linez.m_defaultScale2 * from.m_ballSize / linez.m_defaultScale1;
		to.m_bodyArea = from.m_bodyArea;
		to.m_group = from.m_group;
		to.m_likeBall = from.m_likeBall;
		to.m_colorArea = area;
		to.m_outline = from.m_outline;
		to.m_outlineColor = IsEyeBall(linez, ball) ? from.m_outlineColor
			: CalcOutlineColor(from.m_outlineColor, from.m_color, (DrawModeType)to.m_outline, false);
		to.m_fuzz = from.m_fuzz;
		to.m_color = from.m_color;
		if (area < 0 || trait == eTrait_10) {
			TextureInfo info;
			SetMyTextureInfo(info, ball, linez);
			to.m_texture = info.m_texture;
		}
		if (to.m_likeBall >= 0)
			m_15108 = true;
		m_addedBalls++;
		m_addedCount = m_addedBalls;
	}
	int mine = GetMyBallIndex(ball, linez, trait);
	m_fatPercent[mine] = linez.m_fatPercent[ball];
	m_fatAdd[mine] = linez.m_fatAdd[ball];
	if (trait == eTrait_10)
		m_furInfo->SetFurPatternAddball(mine);
}

void XSex::CopyLinezInfo(const Linez &linez, ETrait trait)
{
	for (int i = 0; i < linez.m_lineCount; i++) {
		const LinezInfo &from = linez.m_lines[i];
		bool start = linez.IsBallPartOf(from.m_start, trait);
		bool end = linez.IsBallPartOf(from.m_end, trait);
		if (!start && !end)
			continue;
		LinezInfo &to = m_lines[m_37d0];
		to = from;
		if ((!start && from.m_start >= linez.m_balls) || (!end && from.m_end >= linez.m_balls)) {
			cprintf(0x40, "#### ERROR: can't handle this case (linez crossing body areas)");
			continue;
		}
		to.m_start = GetMyBallIndex(from.m_start, linez, trait);
		to.m_end = GetMyBallIndex(from.m_end, linez, trait);
		if (!start || !end) {
			int other = end ? from.m_start : from.m_end;
			if (m_linesOfBall[other].m_count > 0 && linez.GetTraitFromBall(other) < trait)
				continue;
		}
		AddLineSpec(m_37d0);
		m_37d0++;
		m_lineCount = m_37d0;
		m_parentLines.Append(ParentLine(&linez, i));
	}
}

inline XTVector3<int, long> operator-(const XPointRot3_16 &a, const XPointRot3_16 &b)
{
	XTVector3<short, int> by;
	by.x = a.x - b.x;
	by.y = a.y - b.y;
	by.z = a.z - b.z;
	return XTVector3<int, long>(by.x, by.y, by.z);
}
template <class T, class V> inline T &operator-=(T &a, const V &b)
{
	a.x -= b.x;
	a.y -= b.y;
	a.z -= b.z;
	return a;
}
template <class T, class V> inline T &operator+=(T &a, const V &b)
{
	a.x += b.x;
	a.y += b.y;
	a.z += b.z;
	return a;
}
template <class T> inline bool IsNull(const T &v) { return v.x == 0 && v.y == 0 && v.z == 0; }

inline XTVector3<long, long> operator-(const XTVector3<long, long> &a, const XTVector3<long, long> &b)
{
	return XTVector3<long, long>(a.x - b.x, a.y - b.y, a.z - b.z);
}

inline XTVector3<long, long> GetMove(const Linez &linez, int ball, int relativeTo)
{
	const BallMove *move = linez.GetBallMove(ball, relativeTo);
	if (move)
		return move->m_offset;
	return XTVector3<long, long>(0, 0, 0);
}

inline BallMove &FindMove(Linez &linez, int ball, int relativeTo)
{
	int i;
	for (i = 0; i < linez.m_moveCount; i++) {
		const BallMove &move = linez.m_moves[i];
		if (move.m_ball == ball && move.m_relativeTo == relativeTo)
			break;
	}
	if (i >= linez.m_moveCount) {
		linez.m_moveCount++;
		BallMove &move = linez.m_moves[i];
		move.m_ball = ball;
		move.m_offset.x = move.m_offset.y = move.m_offset.z = 0;
		move.m_relativeTo = ball;
		linez.m_moves[i].m_relativeTo = relativeTo;
	}
	return linez.m_moves[i];
}

inline void TakeBoth(XTVector3<int, long> &a, XTVector3<int, long> &b, int percent) { TakePercent(a, percent); TakePercent(b, percent); }
bool XSex::CheckForExtraOffset(const Linez &linez, ETrait trait)
{
	int base = -1;
	XTVector3<long, long> offset;
	int i;
	for (i = 0; i < linez.m_addedBalls; i++) {
		const BallAdd &add = linez.m_added[i];
		if (linez.IsBallPartOf(linez.m_balls + i, trait) && linez.GetTraitFromBall(add.m_base) != trait) {
			const BallMove *move = linez.GetBallMove(add.m_base, -1);
			if (move) {
				offset = move->m_offset;
				base = add.m_base;
			}
		}
	}
	if (base < 0)
		return false;
	int right = -1, left = -1;
	XTVector3<int, long> leftOffset(0, 0, 0), rightOffset(0, 0, 0);
	if (trait == eTrait_Ears) {
		for (i = 0; i < linez.m_addedBalls; i++) {
			const BallAdd &add = linez.m_added[i];
			if (linez.IsBallPartOf(linez.m_balls + i, eTrait_Ears) && linez.GetTraitFromBall(add.m_base) == eTrait_Ears) {
				if (add.m_bodyArea == 11)
					right = add.m_base;
				else
					left = add.m_base;
			}
		}
	}
	const BallMove *move = GetBallMove(base, -1);
	if (move)
		offset -= move->m_offset;
	if (trait == eTrait_Ears && linez.m_headEnlargement1 - linez.m_headEnlargement2 != m_headEnlargement1 - m_headEnlargement2
		&& right >= 0 && left >= 0 && linez.GetTraitFromBall(base) == eTrait_Head) {
		int percent = linez.m_headEnlargement2 - linez.m_headEnlargement1 - m_headEnlargement2 + m_headEnlargement1;
		const XPointRot3_16 *balls = m_mother.GetRawStandFrame()->m_balls;
		leftOffset = balls[left] - balls[base];
		rightOffset = balls[right] - balls[base];
		TakeBoth(rightOffset, leftOffset, percent);
		m_mother.ReleaseRawFramePtr(m_mother.GetStandFrame());
	}
	if (offset[0] == 0 && offset[1] == 0 && offset[2] == 0 && leftOffset[0] == 0 && leftOffset[1] == 0 && leftOffset[2] == 0 && rightOffset[0] == 0 && rightOffset[1] == 0 && rightOffset[2] == 0)
		return false;
	for (i = 0; i < linez.GetAllBalls(); i++) {
		if (!linez.IsBallPartOf(i, trait))
			continue;
		int mine = GetMyBallIndex(i, linez, trait);
		if (mine < m_balls) {
			BallMove &to = FindMove(*this, mine, base);
			to.m_offset[0] -= offset[0];
			to.m_offset[1] -= offset[1];
			to.m_offset[2] -= offset[2];
		} else {
			BallAdd &add = m_added[mine - m_balls];
			if (linez.GetTraitFromBall(add.m_base) != trait) {
				if (add.m_bodyArea == 12) {
					add.m_offset[0] += leftOffset[0];
					add.m_offset[1] += leftOffset[1];
					add.m_offset[2] += leftOffset[2];
				}
				if (add.m_bodyArea == 11) {
					add.m_offset[0] += rightOffset[0];
					add.m_offset[1] += rightOffset[1];
					add.m_offset[2] += rightOffset[2];
				}
			}
		}
	}
	return true;
}

XTVector3<long, long> XSex::GetAverageEarOffset(const Linez &linez, EBodyArea area, int relativeTo) const
{
	XTVector3<long, long> sum = XTVector3<long, long>(0, 0, 0);
	int count = 0;
	for (int i = 0; i < linez.m_balls; i++) {
		if (!linez.m_omitted[i] && linez.m_bodyAreas[i] == area) {
			sum += GetMove(linez, i, relativeTo);
			count++;
		}
	}
	if (count > 0)
		sum /= count;
	return sum;
}

bool XSex::CheckForBaseOffset(const Linez &linez, ETrait trait)
{
	int base = m_keyBalls[0];
	const Linez &head = m_phenotype.GetTraitLinez(eTrait_Head);
	XTVector3<long, long> from = GetMove(linez, base, -1), to = GetMove(head, base, -1);
	XTVector3<long, long> offset(to.x - from.x, to.y - from.y, to.z - from.z);
	if (!IsNull(offset)) {
		for (int i = 0; i < linez.m_balls; i++) {
			if (linez.IsBallPartOf(i, trait)) {
				int mine = GetMyBallIndex(i, linez, trait);
				FindMove(*this, mine, base).m_offset += offset;
			}
		}
	}
	return false;
}

int XSex::FindMyBallIndex(int ball, const Linez &linez, ETrait trait)
{
	int index;
	if (ball >= linez.m_balls) {
		index = -1;
		ball -= linez.m_balls;
		for (int i = 10; i < m_addedBalls; i++)
			if (&linez == m_adds[i].m_linez && ball == m_adds[i].m_add)
				return m_balls + i;
	} else
		index = ball;
	return index;
}

int XSex::GetMyBallIndex(int ball, const Linez &linez, ETrait trait)
{
	return FindMyBallIndex(ball, linez, trait);
}

bool XSex::CanAttach(int a, int b) const
{
	ESpecies species = m_species;
	return XSkeleton::Get(species).CanAttach(a, b);
}

bool XSex::OkProjectBalls(const Linez &linez, const BallProject &project) const
{
	if (linez.m_bodyAreas[project.m_base] == 15 && linez.IsBallPartOf(project.m_ball, eTrait_Whiskers))
		return true;
	if (m_species == 2) {
		if ((project.m_base == 0 && project.m_ball == 12) || (project.m_base == 24 && project.m_ball == 36)
			|| (project.m_base == 23 && project.m_ball == 13) || (project.m_base == 47 && project.m_ball == 37)
			|| (project.m_base == 52 && linez.IsBallPartOf(project.m_ball, eTrait_Ears))
			|| (linez.IsBallPartOf(project.m_base, eTrait_Head) && project.m_base < linez.m_balls
				&& linez.IsBallPartOf(project.m_ball, eTrait_Ears))
			|| (project.m_base == 49 && linez.IsBallPartOf(project.m_ball, eTrait_Tail)))
			return true;
	}
	if (m_species == 1) {
		if ((project.m_base == 0 && project.m_ball == 41) || (project.m_base == 1 && project.m_ball == 42)
			|| (project.m_base == 63 && project.m_ball == 22) || (project.m_base == 64 && project.m_ball == 23)
			|| (project.m_base == 24 && linez.IsBallPartOf(project.m_ball, eTrait_Ears))
			|| (project.m_base < linez.m_balls && CanAttach(project.m_base,
				project.m_ball < linez.m_balls ? project.m_ball : linez.m_added[project.m_ball - linez.m_balls].m_base))
			|| (project.m_base == 3 && linez.IsBallPartOf(project.m_ball, eTrait_Tail)))
			return true;
	}
	return false;
}

bool XSex::MatchClothingAndTrait(EClothType type, ETrait trait) const
{
	bool match = false;
	switch (type) {
	case 1:
	case 2:
		match = trait == eTrait_Body;
		break;
	case 3:
	case 4:
	case 5:
	case 6:
		match = trait == eTrait_Feet;
		break;
	case 7:
		match = trait == eTrait_Tail;
		break;
	case 8:
	case 9:
	case 10:
	case 11:
	case 12:
		match = trait == eTrait_Head;
		break;
	case 13:
	case 14:
	case 15:
	case 16:
		match = trait == eTrait_Ears;
		break;
	}
	return match;
}

void XSex::MixClothingAdjustment(const Linez &linez, ETrait trait)
{
	for (int i = 1; i < 17; i++) {
		if (linez.m_adjustment->m_points[i].m_isSet && MatchClothingAndTrait((EClothType)i, trait)) {
			if (!m_adjustment)
				m_adjustment = new ClothingAdjustment;
			m_adjustment->m_points[i] = linez.m_adjustment->m_points[i];
		}
	}
}

void XSex::MixGeometry(const Linez &linez, ETrait trait)
{
	int i;
	for (i = 0; i < linez.GetAllBalls(); i++)
		if (linez.IsBallPartOf(i, trait))
			CopyBallInfo(i, linez, trait);
	for (i = 0; i < linez.m_moveCount; i++)
		if (linez.IsBallPartOf(linez.m_moves[i].m_ball, trait)) {
			m_moves[m_moveCount] = linez.m_moves[i];
			m_moveCount++;
		}
	for (i = 0; i < linez.m_projectCount; i++) {
		const BallProject &from = linez.m_projects[i];
		if (linez.IsBallPartOf(from.m_ball, trait)) {
			BallProject &to = m_projects[m_projectCount];
			to = from;
			to.m_ball = GetMyBallIndex(from.m_ball, linez, trait);
			to.m_base = GetMyBallIndex(from.m_base, linez, trait);
			if (to.m_base >= m_balls || to.m_ball >= m_balls)
				m_1b268 = true;
			m_projectCount++;
		}
	}
	CopyLinezInfo(linez, trait);
	if (linez.m_adjustment)
		MixClothingAdjustment(linez, trait);
}

void XSex::MixWhiskers(const Linez &linez)
{
	if (linez.m_areaInfo[14].m_count > 0) {
		MixGeometry(linez, eTrait_Whiskers);
		for (int i = 0; i < 16; i++) {
			const WhiskerInfo &from = linez.m_whiskers[i];
			if (from.m_start == from.m_end)
				break;
			WhiskerInfo &to = m_whiskers[i];
			to = from;
			to.m_start = GetMyBallIndex(from.m_start, linez, eTrait_Whiskers);
			to.m_end = GetMyBallIndex(from.m_end, linez, eTrait_Whiskers);
			m_ballsOfBall[to.m_start].Append(i);
		}
	}
}

int XSex::GetMyTextureIndex(int ball, const Linez &linez)
{
	if (ball < 0) {
		if (m_ownTextures == 0) {
			const TextureLookup &texture = linez.m_textures[0];
			if (!texture.m_0) {
				sprintf(XApex::theirErrorParamString1, "%ld", 0xacb0);
#line 875
				PETZ_THROW(4);
			}
			m_textures.Append(texture);
			m_ownTextures++;
		}
		return 0;
	}
	int texture = linez.m_textureInfo[ball].m_texture;
	return GetMyTextureIndexByTextureIndex(texture, linez);
}

int XSex::GetMyTextureIndexByTextureIndex(int index, const Linez &linez)
{
	int i;
	if (index >= 0) {
		const TextureLookup &texture = linez.m_textures[index];
		if (!texture.m_0) {
			sprintf(XApex::theirErrorParamString1, "%ld", 0xacb0);
#line 902
			PETZ_THROW(4);
		}
		for (i = m_textures.GetSize() - 1; i >= 0; i--) {
			if (m_textures[i] == texture)
				break;
		}
		if (i < 0) {
			m_textures.Append(texture);
			i = m_textures.GetSize() - 1;
			m_ownTextures++;
		}
	} else
		i = -1;
	return i;
}

void XSex::SetMyTextureInfo(TextureInfo &info, int ball, const Linez &linez)
{
	info.m_texture = GetMyTextureIndex(ball, linez);
	info.m_4 = linez.m_textureInfo[ball].m_4;
}

void XSex::SetBaseTexture(const Linez &linez)
{
	GetMyTextureIndex(-1, linez);
}

void XSex::SetBallTextureAndColor(int ball, const Linez &linez)
{
	bool added = ball >= m_balls;
	int from = added ? m_added[ball - m_balls].m_base : ball;
	int colorBall = from;
	if (added && &linez == m_adds[ball - m_balls].m_linez)
		from = m_adds[ball - m_balls].m_linez->m_balls + m_adds[ball - m_balls].m_add;
	int area = GetFurColorTraitArea(linez, from);
	if (added && m_colorArea[ball] < 0)
		return;
	if (linez.m_furInfo) {
		if (m_colorArea[ball] >= 0) {
			if (area < 0)
				area = 0;
			if (m_colorArea[ball] + eTrait_FurColor1 < eTrait_FurColor5 && area + eTrait_FurColor1 < eTrait_FurColor5)
				m_colorArea[ball] = area;
			else if (linez.m_furInfo->m_areas[m_colorArea[ball]].m_ball < 0)
				m_colorArea[ball] = area + eTrait_FurColor1 < eTrait_FurColor5 ? area : 0;
		}
		if (m_colorArea[ball] >= 0 && linez.m_furInfo)
			colorBall = linez.m_furInfo->m_areas[m_colorArea[ball]].m_ball;
	} else if (m_colorArea[ball] >= 0)
		m_colorArea[ball] = 0;
	if (!m_furInfo->IsPatternBall(ball)) {
		SetMyTextureInfo(m_textureInfo[ball], from, linez);
		m_color[ball] = linez.m_ballColor[colorBall];
		if (added) {
			BallAdd &add = m_added[ball - m_balls];
			add.m_colorArea = m_colorArea[ball];
			add.m_texture = m_textureInfo[ball].m_texture;
			add.m_color = m_color[ball];
		}
	}
	int mine = m_colorArea[ball];
	if (mine >= 0 && m_furInfo->m_areas[mine].m_ball < 0) {
		m_furInfo->SetFurColor(mine, colorBall);
		if (linez.m_furInfo) {
			int index = linez.m_furInfo->m_areas[m_colorArea[ball]].m_rampBase;
			if (index >= 0)
				m_furInfo->SetRampBaseIndex(m_colorArea[ball], index);
		}
	}
}

void XSex::MixFur(const Linez &linez)
{
	int i;
	for (i = 0; i < m_balls; i++) {
		SetBallTextureAndColor(i, linez);
		m_fuzz[i] = linez.m_fuzz[i];
	}
	for (i = m_balls + 10; i < m_balls + m_addedCount; i++) {
		int index = i - m_balls;
		BallAdd &add = m_added[index];
		SetBallTextureAndColor(i, linez);
		if (&linez != m_adds[index].m_linez && add.m_bodyArea != 11 && add.m_bodyArea != 12)
			add.m_fuzz = m_fuzz[i] = m_fuzz[add.m_base];
	}
	for (i = 0; i < m_lineCount; i++) {
		LinezInfo &line = m_lines[i];
		const LinezInfo &parent = m_parentLines[i].m_linez->m_lines[m_parentLines[i].m_line];
		if (!IsEarBall(*this, line.m_start) && !IsEarBall(*this, line.m_end)
			&& !IsTongueBall(*this, line.m_start) && !IsTongueBall(*this, line.m_end))
			line.m_fuzz = (m_fuzz[line.m_start] + m_fuzz[line.m_end]) / 2;
		int color = line.m_color;
		if (color < 0)
			color = m_parentLines[i].m_linez->m_ballColor[parent.m_start];
		line.m_leftColor = CalcOutlineColor(line.m_leftColor, color, (DrawModeType)1, true);
		line.m_rightColor = CalcOutlineColor(line.m_rightColor, color, (DrawModeType)1, true);
	}
	MixFurColors(linez);
	SetValid();
	MixPrimaryMarkingPaintBalls(linez);
	MixPawMarkingPaintBalls(m_phenotype.GetTraitLinez(eTrait_Feet));
}

void XSex::MixInPaintBallsFromGroup(int group, const Linez &linez)
{
	const pfvector<XFurInfo::PBInfo, const char *> &spots = linez.m_furInfo->m_groups[group].m_28;
	for (int i = 0; i < spots.GetSize(); i++) {
		int spotBall = spots[i].m_ball;
		int ball = FindMyBallIndex(spotBall, linez, (ETrait)0);
		if (ball >= 0) {
			const XFurInfo::PBInfo &from = spots[i];
			const PaintBallInfo &paint = linez.m_textureInfo[from.m_ball].m_paint[from.m_paintBall];
			if (paint.m_48 >= 0) {
				int area = linez.m_furInfo->m_colors[paint.m_48];
				if (area < 0)
					area = m_colorArea[ball];
				AddPaintBall(ball, paint, area, linez, false, ColorRamps::RampIndexFromColor(m_furInfo->GetAreaColor(area)));
			} else
				AddPaintBall(ball, paint, -1, linez, false, -1);
		}
	}
}

void XSex::MixPrimaryMarkingPaintBalls(const Linez &linez)
{
	if (linez.m_furInfo) {
		for (int i = 0; i < linez.m_furInfo->m_groups.GetSize(); i++)
			if (linez.m_furInfo->m_groups[i].IsKind(2))
				MixInPaintBallsFromGroup(i, linez);
	}
}

void XSex::MixPawMarkingPaintBalls(const Linez &linez)
{
	if (linez.m_furInfo) {
		for (int i = 0; i < linez.m_furInfo->m_groups.GetSize(); i++)
			if (linez.m_furInfo->m_groups[i].IsKind(3))
				MixInPaintBallsFromGroup(i, linez);
	}
}

void XSex::MixFurColors(const Linez &linez)
{
	for (int i = 0; i < GetAllBalls(); i++) {
		int area = m_colorArea[i];
		if (area >= 0 && !m_furInfo->IsPatternBall(i)) {
			int color = m_color[i];
			int ramp = m_phenotype.GetIntVal(area + eTrait_FurColor1);
			if (ColorRamps::IsInRamp(color))
				ChangeBallColor(i, ColorRamps::ColorFromRamp(ramp, ColorRamps::IndexInRamp(color)));
			else if (color == 0xf4 && linez.m_furInfo) {
				int base = linez.m_furInfo->m_areas[area].m_rampBase;
				if (base >= 0) {
					int baseRamp = m_phenotype.GetIntVal(base + eTrait_FurColor1);
					if (ramp != 2 || baseRamp != ramp)
						ChangeBallColor(i, ColorRamps::ColorFromRamp(ramp, 9));
				}
			}
		}
	}
}

void XSex::MixTongueColor(const Linez &linez)
{
	int color = -1, ball = -1;
	int i;
	for (i = 0; i < linez.GetAllBalls(); i++) {
		if (linez.m_bodyAreas[i] == 16) {
			color = linez.m_ballColor[i];
			if (ball < 0)
				ball = i;
		}
	}
	if (color < 0)
		color = 1;
	for (i = 0; i < GetAllBalls(); i++) {
		if (m_bodyAreas[i] == 16) {
			SetMyTextureInfo(m_textureInfo[i], ball, linez);
			m_colorArea[i] = -1;
			m_color[i] = color;
			if (i >= m_balls) {
				m_added[i - m_balls].m_colorArea = m_colorArea[i];
				m_added[i - m_balls].m_color = m_color[i];
				m_added[i - m_balls].m_texture = m_textureInfo[i].m_texture;
			}
		}
	}
	for (i = 0; i < linez.m_lineCount; i++) {
		LinezInfo &line = m_lines[i];
		if (m_bodyAreas[line.m_start] == 16 && m_bodyAreas[line.m_end] == 16) {
			line.m_color = -1;
			if (line.m_20 == -1)
				line.m_leftColor = line.m_rightColor = -1;
			else {
				if (line.m_leftColor != 0xf4)
					line.m_leftColor = color;
				if (line.m_rightColor != 0xf4)
					line.m_rightColor = color;
			}
		}
	}
}

void XSex::MixEyeColor(int color)
{
	m_outlineColor[m_iris1] = color;
	m_outlineColor[m_iris2] = color;
}

void XSex::MixEyeLidColor(int color)
{
	m_eyelid.m_area = -1;
	m_eyelid.m_color = m_eyelid.m_color2 = color;
}

void XSex::MixSpot(ETrait trait)
{
	const Linez &linez = m_phenotype.GetTraitLinez(trait);
	if (linez.m_furInfo) {
		int i;
		for (i = eTrait_21; i < trait; i++)
			if (&m_phenotype.GetTraitLinez(i) == &linez)
				break;
		if (i == trait)
			DoMixSpot(linez);
	}
}

void XSex::ChangeColorArea(int ball, int area)
{
	m_furInfo->ChangeFurColorArea(ball, area);
	if (m_colorArea[ball] != area) {
		m_colorArea[ball] = area;
		if (ball >= m_balls)
			m_added[ball - m_balls].m_colorArea = area;
	}
}

void XSex::AddPaintBall(int ball, const PaintBallInfo &paint, int area, const Linez &linez, bool ownColor, int ramp)
{
	PaintBallInfo &to = m_textureInfo[ball].m_paint.Append(paint);
	to.m_34 = GetMyTextureIndexByTextureIndex(to.GetTexture(), linez);
	if (ownColor) {
		int mine = m_furInfo->m_traits[ball] - eTrait_FurColor1;
		if (mine >= 0)
			ramp = ColorRamps::RampIndexFromColor(m_furInfo->GetAreaColor(mine));
	} else
		to.m_48 = area;
	if (ramp >= 0) {
		to.m_color = ColorRamps::ColorFromRamp(ramp, ColorRamps::IndexInRamp(to.m_color));
		to.m_block.m_color = to.m_color;
	}
}

void XSex::DoMixSpot(const Linez &linez)
{
	pfvector<int, const char *> balls;
	pfvector<int, const char *> groups;
	pfvector<PaintBallSpec, const char *> spots;
	StSetRandSeed seed(m_phenotype.m_74);
	int markingFactor = m_phenotype.GetIntVal(eTrait_MarkingFactor);
	int spotFactor = m_phenotype.GetIntVal(eTrait_SpotFactor);
	int i, j;
	for (i = 0; i < linez.GetAllBalls(); i++) {
		if (linez.m_omitted[i])
			continue;
		ETrait trait = (ETrait)linez.m_furInfo->m_traits[i];
		int area = trait - eTrait_FurColor1;
		if (area >= 0 && !ColorRamps::SameRamp(linez.m_ballColor[i], linez.m_furInfo->GetAreaColor(area))
			&& linez.m_furInfo->m_a0[i] < 0 && !linez.m_furInfo->IsPatternBall(i)) {
			if (FindMyBallIndex(i, linez, (ETrait)0) >= 0)
				balls.Append(i);
			else
				cprintf(0x40, "**** WARNING: spot on addball %d (from %s) not in geometry", i, linez.GetFileName());
		}
		for (j = 0; j < linez.m_textureInfo[i].m_paint.GetSize(); j++) {
			PaintBallSpec spec(i, j);
			if (!linez.m_furInfo->IsMarkingPaintBall(spec))
				spots.Append(spec);
		}
	}
	for (i = 0; i < linez.m_furInfo->m_groups.GetSize(); i++)
		if (linez.m_furInfo->m_groups[i].GetCount() > 0 && !linez.m_furInfo->m_groups[i].IsKind(2) && !linez.m_furInfo->m_groups[i].IsKind(3))
			groups.Append(i);
	if (balls.GetSize() > 0) {
		balls.Shuffle();
		for (i = balls.GetSize() * spotFactor / 100 - 1; i >= 0; i--) {
			int ball = FindMyBallIndex(balls[i], linez, (ETrait)0);
			int color = linez.m_ballColor[balls[i]];
			ChangeBallShade(ball, color, GetShade(m_color[ball]));
			ChangeColorArea(ball, GetColorArea(linez.m_ballColor[balls[i]]));
		}
	}
	if (groups.GetSize() > 0) {
		groups.Shuffle();
		for (i = groups.GetSize() * markingFactor / 100 - 1; i >= 0; i--) {
			EBodyArea bodyArea = linez.m_furInfo->GetMarkingGroupBodyArea(groups[i]);
			const XFurInfo::MarkingGroup &group = linez.m_furInfo->m_groups[groups[i]];
			int color = group.m_34;
			int area = GetColorArea(color);
			if (bodyArea > 0) {
				for (j = GetAllBalls() - 1; j >= 0; j--) {
					if (m_bodyAreas[j] == bodyArea) {
						ChangeBallShade2(j, color, GetShade(m_color[j]));
						ChangeColorArea(j, area);
					}
				}
			}
			for (j = 0; j < group.m_10.GetSize(); j++) {
				int ball = FindMyBallIndex(group.m_10[j], linez, (ETrait)0);
				if (ball >= 0 && m_bodyAreas[ball] != bodyArea) {
					ChangeBallShade2(ball, color, GetShade(m_color[ball]));
					ChangeColorArea(ball, area);
				}
			}
			const pfvector<XFurInfo::PBInfo, const char *> &paint = linez.m_furInfo->m_groups[groups[i]].m_28;
			for (j = 0; j < paint.GetSize(); j++) {
				int ball = FindMyBallIndex(paint[j].GetBall(), linez, (ETrait)0);
				if (ball >= 0)
					AddPaintBall(ball, linez.GetPaintBall(paint[j].GetBall(), paint[j].GetPaintBall()), area, linez, paint[j].Get8(), -1);
			}
		}
	}
	if (spots.GetSize() > 0) {
		spots.Shuffle();
		for (i = spots.GetSize() * spotFactor / 100 - 1; i >= 0; i--) {
			const PaintBallSpec &spec = spots[i];
			PaintBallInfo paint = linez.GetPaintBall(spec.GetBall(), spec.GetPaintBall());
			int area = GetColorArea(paint.GetColor());
			int ball = FindMyBallIndex(spec.GetBall(), linez, (ETrait)0);
			if (ball >= 0)
				AddPaintBall(ball, paint, area, linez, false, -1);
			else
				cprintf(0x40, "#### WARNING: single spot on addball %d", spec.GetBall());
		}
	}
}

void XSex::FixupEyeSizes()
{
	for (int i = 0; i < m_balls; i++) {
		if (IsEyeBall(*this, i)) {
			int low = IsIris(*this, i) ? 2100 : 2700;
			int high = IsIris(*this, i) ? 4000 : 7000;
			int size = (m_mother.m_ballSizes[i] + m_ballSize[i]) * m_defaultScale1;
			if (size < low) {
				cprintf(0x40, "# WARNING: %s ball %d pegged to %ld (was %ld)", IsIris(*this, i) ? "iris" : "eye", i, low, size);
				m_ballSize[i] += (m_defaultScale1 - size + low - 1) / m_defaultScale1;
			}
			if (size > high) {
				cprintf(0x40, "# WARNING: %s ball %d pegged to %ld (was %ld)", IsIris(*this, i) ? "iris" : "eye", i, high, size);
				m_ballSize[i] -= (m_defaultScale1 - high + size - 1) / m_defaultScale1;
			}
		}
	}
}

void XSex::CleanAfterGeometryTraits()
{
	FixupEyeSizes();
	InitAddedBallz();
	FixupBodyAreas();
}

XSex &XSex::MixTraits(const XPhenotype &phenotype)
{
	m_phenotype = phenotype;
	Copy(m_phenotype.GetTraitLinez(eTrait_PrimaryBreed), true);
	ResetBeforeMixTraits();
	SetBaseTexture(phenotype.GetTraitLinez(eTrait_10));
	for (int trait = 1; trait < eTrait_Count; trait++) {
		int low, high, normal;
		switch (phenotype.GetInfo(trait, low, high, normal)) {
		case XPhenotype::eVal_Number: {
			int value = phenotype.GetIntVal(trait);
			switch (trait) {
			case eTrait_Size:
				m_defaultScale1 = value;
				m_defaultScale2 = value;
				break;
			case eTrait_EyeColor:
				MixEyeColor(value);
				break;
			case eTrait_EyeLidColor:
				MixEyeLidColor(value);
				break;
			}
			break;
		}
		case XPhenotype::eVal_Ancestor: {
			const Linez &linez = phenotype.GetTraitLinez(trait);
			switch (trait) {
			case eTrait_PrimaryBreed:
				InitFromBaseLNZ(linez);
				break;
			case eTrait_Ears:
				m_earExtension = linez.m_earExtension;
				MixGeometry(linez, (ETrait)trait);
				break;
			case eTrait_Head:
				m_ballState = linez.m_ballState;
				m_headEnlargement1 = (linez.m_headEnlargement1 - linez.m_headEnlargement2 + 100) / 2;
				m_headEnlargement2 = 100 - m_headEnlargement1;
				m_faceExtension = linez.m_faceExtension;
				m_headRotationMin = linez.m_headRotationMin;
				m_headRotationMax = linez.m_headRotationMax;
				m_headTiltMin = linez.m_headTiltMin;
				m_headTiltMax = linez.m_headTiltMax;
				MixGeometry(linez, (ETrait)trait);
				break;
			case eTrait_Whiskers:
				MixWhiskers(linez);
				break;
			case eTrait_Feet:
				m_feetEnlargement1 = (linez.m_feetEnlargement1 - linez.m_feetEnlargement2 + 100) / 2;
				m_feetEnlargement2 = 100 - m_feetEnlargement1;
				MixGeometry(linez, (ETrait)trait);
				break;
			case eTrait_Legs: {
				int low, high, normal;
				phenotype.GetInfo(eTrait_LegExtension, low, high, normal);
				double room1 = 1.0 - (double)linez.m_legExtension1 / (linez.m_legExtension1 > 0 ? high : low);
				double room2 = 1.0 - (double)linez.m_legExtension2 / (linez.m_legExtension2 > 0 ? high : low);
				double room = Max(room1, room2);
				int add = _fround(phenotype.GetIntVal(eTrait_LegExtension) * room * 0.4);
				m_legExtension1 = Clamp((int)(linez.m_legExtension1 + add), low, high);
				m_legExtension2 = Clamp((int)(linez.m_legExtension2 + add), low, high);
				MixGeometry(linez, (ETrait)trait);
				break;
			}
			case eTrait_Tail:
				MixGeometry(linez, (ETrait)trait);
				break;
			case eTrait_Body: {
				int low, high, normal;
				phenotype.GetInfo(eTrait_BodyExtension, low, high, normal);
				double room = 1.0 - (double)linez.m_bodyExtension / (linez.m_bodyExtension > 0 ? high : low);
				int extension = _fround(phenotype.GetIntVal(eTrait_BodyExtension) * room * 0.4);
				extension += linez.m_bodyExtension;
				m_bodyExtension = Clamp(extension, low, high);
				MixGeometry(linez, (ETrait)trait);
				break;
			}
			case eTrait_10:
				MixGeometry(linez, (ETrait)trait);
				CleanAfterGeometryTraits();
				MixFur(linez);
				break;
			case eTrait_11:
				MixTongueColor(linez);
				break;
			case eTrait_21:
			case eTrait_22:
				MixSpot((ETrait)trait);
				break;
			}
			break;
		}
		}
	}
{
	const Linez &linez = phenotype.GetTraitLinez(eTrait_Ears);
	if (!CheckForExtraOffset(linez, eTrait_Ears)) {
		const Linez &linez = phenotype.GetTraitLinez(eTrait_Ears);
		CheckForBaseOffset(linez, eTrait_Ears);
	}
}
	SetValid();
	return *this;
}

void DoLnzMate(Linez &adult, Linez &kitten, XPhenotype &phenotype, const XBallz &mother)
{
	XPhenotype young;
	young.CreateKittenFromAdult(phenotype);
	adult = XSex(mother).MixTraits(phenotype);
	kitten = XSex(mother).MixTraits(young);
}

inline Linez &GetLinez(XBallz &ballz) { return *ballz.m_owner->m_linez; }

void TestMate(const XPhenotype &phenotype, XBallz &ballz)
{
	GetLinez(ballz) = XSex(ballz).MixTraits(phenotype);
	ballz.ReloadLinezFile(GetLinez(ballz));
}
