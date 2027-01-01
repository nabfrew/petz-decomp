// The description of a pet's looks: an .lnz file, read, written out and mixed from two parents.
// Names of functions and classes true, of fields, parameters and local variables guessed.
#include "PetzCommon.h"
#include "XLinez.h"
#include "Clothing.h"
#include "LinezCache.h"
#include "XBallz.h"
#include "XFurInfo.h"
#include "XTColorRamps.h"
#include "myistrstream.h"

static const int c_LnzStreamDelim = 0x3bbccaa;

ClothingSpec::ClothingSpec()
{
	Clear();
}

EClothType ClothingSpec::GetClothType() const
{
	return m_clothType;
}

const char *ClothingSpec::GetToyDLLName() const
{
	return m_04;
}

void EyelidInfo::Init(LinezCache &cache)
{
	cache.GetATwoIntLine(m_color, m_area, true);
	m_color2 = ColorRamps::FixupColor(m_color);
}

Linez::Linez(const XLibraryList *libraries)
{
	m_cache = new LinezCache;
	m_stream = 0;
	m_clothing = 0;
	m_adjustment = 0;
	m_furInfo = 0;
	SetBallzData(0);
	CopyLibraries(libraries);
}

inline void Linez::DeleteByteStream()
{
	if (m_stream && m_stream->rdbuf())
		m_stream->rdbuf()->freeze(0);
	SafeDelete(m_stream);
}

Linez::~Linez()
{
	SafeDelete(m_clothing);
	SafeDelete(m_adjustment);
	SafeDelete(m_furInfo);
	ClearTextures();
	SafeDelete(m_libraries);
	SafeDelete(m_cache);
	DeleteByteStream();
}

bool Linez::IsBallPartOf(int ball, ETrait trait) const
{
	bool is = XSpeciesInfo::IsBallPartOf(ball, trait);
	if (trait == 10) {
		if (ball >= m_balls && m_furInfo && m_furInfo->IsPatternBall(ball))
			is = true;
	}
	else if (is && ball >= m_balls && m_furInfo && m_furInfo->IsPatternBall(ball))
		is = false;
	return is;
}

const char *Linez::GetFileName() const
{
	return m_cache->GetFileName();
}

unsigned int Linez::GetRandSeed() const
{
	return m_cache->GetSeed();
}

char *Linez::GetKittenLnzFileName(char *to) const
{
	const char *name = m_cache->GetFileName();
	if (strrchr(name, '\\')) {
		strcpy(to, name);
		*(strrchr(to, '\\') + 1) = 0;
		strcat(to, m_littleOne);
	}
	else
		strcpy(to, m_littleOne);
	return to;
}

Linez &Linez::SetExtraFuzz(int ball, int fuzz)
{
	if (m_bodyAreas[ball] != 19 && m_bodyAreas[ball] != 20 && !(m_clothing && m_clothing->m_covered[ball]))
		m_extraFuzz[ball] = fuzz;
	return *this;
}

Linez &Linez::ClearExtraFuzz()
{
	m_extraFuzz.SetNull(GetAllBalls());
	return *this;
}

void Linez::ParseTexture(LinezCache &cache, pfvector<TextureLookup, const char *> &textures, const XLibraryList *libraries)
{
	textures.SetNull();
	const char *line;
	while ((line = cache.m_lines.GetNextLine()) != 0) {
		int width = 0x100;
		int height = 0x100;
		myistrstream in(line);
		char name[0x104];
		int color;
		in >> name >> color;
		if (!strnicmp(name, "end", 3))
			break;
		bool plain = color > 0;
		int ramp = color > 1 ? ColorRamps::RampIndexFromColor(color) : -1;
		if (!(in >> ws).eof())
			in >> width >> commaOptional >> height;
		XTexture *texture = new XTexture(libraries, name, width, height, plain, ramp);
		if (!texture->VerifyActualLoad()) {
			cprintf(0x40, "#### WARNING: texture '%s' did not load!!!", texture->m_name);
			SafeDelete(texture);
		}
		textures.Append(TextureLookup(texture));
	}
}

void Linez::ClearTextures()
{
	m_textures.SetNull();
	m_ownTextures = 0;
}

void Linez::CopyTextures(const Linez &other)
{
	m_textures = other.m_textures;
	m_ownTextures = other.m_ownTextures;
}

void Linez::ClearTextureInfo()
{
	for (int i = 511; i >= 0; i--)
		m_textureInfo[i].Clear();
}

void Linez::CopyTextureInfo(const Linez &other)
{
	for (int i = 511; i >= 0; i--)
		m_textureInfo[i] = other.m_textureInfo[i];
}

void Linez::CleanupTextureInfo()
{
	int balls = GetAllBalls();
	for (int i = 0; i < balls; i++) {
		int texture = m_textureInfo[i].m_texture;
		if (texture >= 0 && !m_textures[texture].m_0)
			m_textureInfo[i].m_texture = -1;
	}
	for (; i < 512; i++)
		m_textureInfo[i].Clear();
	for (i = 0; i < balls; i++)
		for (int j = 0; j < m_textureInfo[i].m_paint.GetSize(); j++) {
			if (m_textureInfo[i].m_paint[j].m_34 >= 0 && !m_textures[m_textureInfo[i].m_paint[j].m_34].m_0)
				m_textureInfo[i].m_paint[j].m_34 = -1;
		}
}

const BallMove *Linez::GetBallMove(int ball, int relativeTo) const
{
	const BallMove *found = 0;
	if (relativeTo < 0)
		relativeTo = ball;
	for (int i = 0; i < m_moveCount; i++) {
		const BallMove &move = m_moves[i];
		if (move.m_ball == ball && move.m_relativeTo == relativeTo) {
			found = &move;
			break;
		}
	}
	return found;
}

inline int Linez::GetOtherBall(int ball, int line) const
{
	return m_lines[line].m_start == ball ? m_lines[line].m_end : m_lines[line].m_start;
}

void Linez::SetBodyAreaDefaults()
{
	InitBodyAreaDefaults();
	for (int i = 0; i < m_addedBalls; i++) {
		int area = m_added[i].m_bodyArea;
		if (!area)
			area = m_bodyAreas[m_added[i].m_base];
		if (m_omitted[m_balls + i])
			area = 0;
		m_added[i].m_bodyArea = m_bodyAreas[m_balls + i] = (EBodyArea)area;
	}
	for (i = 0; i < m_addedBalls; i++) {
		int area = m_bodyAreas[m_balls + i];
		if (area == 8) {
			for (int j = m_linesOfBall[m_balls + i].m_count - 1; j >= 0; j--) {
				int other = m_bodyAreas[GetOtherBall(m_balls + i, m_linesOfBall[m_balls + i].m_lines[j])];
				if (other != 8 && other != 1)
					area = other;
			}
			m_added[i].m_bodyArea = m_bodyAreas[m_balls + i] = (EBodyArea)area;
		}
	}
	FixupBodyAreas();
}

void Linez::FixupBodyAreas()
{
	for (int i = 0; i < 16; i++) {
		if (m_whiskers[i].m_start == m_whiskers[i].m_end) break;
		m_bodyAreas[m_whiskers[i].m_end] = (EBodyArea)14;
		if (m_whiskers[i].m_end >= m_balls)
			m_added[m_whiskers[i].m_end - m_balls].m_bodyArea = m_bodyAreas[m_whiskers[i].m_end];
	}
	XSpeciesInfo::FixupBodyAreas();
}

void Linez::SetValid()
{
	InitAddedBallz(0, m_addedBalls);
	CalcUnusedColorAreas();
	m_ballColor.Copy(m_color, 512);
	m_valid = true;
	if (m_furInfo)
		m_furInfo->Init();
}

void Linez::SetBallInfoDefaults()
{
	for (int i = 0; i < 512; i++) {
		m_color[i] = 0xf8;
		m_outlineColor[i] = 0xf4;
		m_outline[i] = 2;
	}
	m_ballColor.Copy(m_color, 512);
	m_colorArea.Set(-1);
	CalcUnusedColorAreas();
}

Linez &Linez::SetDefaults()
{
	XSpeciesInfo::SetDefaults();
	ClearTextures();
	ClearTextureInfo();
	m_ballState.Clear();
	SafeDelete(m_clothing);
	SafeDelete(m_adjustment);
	SafeDelete(m_furInfo);
	m_balls = m_ballzData ? m_ballzData->m_ballCount : -1;
	m_drawLinezBeforeBallz = 1;
	m_circleRenderMode = 0;
	m_lineRenderMode = 0;
	m_defaultGlueBall = -1;
	m_zShadeSlope = 0;
	m_forceToFemale = 0;
	m_forceToMale = 0;
	m_drawSmallBalls = 1;
	m_sounds[0] = 0;
	m_breedName[0] = 0;
	m_littleOne[0] = 0;
	m_additionalFrames[0] = 0;
	m_headRotationMin = -80;
	m_headRotationMax = 80;
	m_headTiltMin = -75;
	m_headTiltMax = 75;
	m_eyelid.SetDefaults();
	m_omitted.Clear();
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
	m_1510c = 0;
	m_1b268 = false;
	m_projectCount = 0;
	for (int i = 0; i < 512; i++)
		m_fuzz[i] = 1;
	m_ballSize.Clear();
	m_extraFuzz.Clear();
	SetBallInfoDefaults();
	return *this;
}

Linez &Linez::SetDefaultsAndClear()
{
	SafeDelete(m_libraries);
	CopyLibraries(0);
	SetDefaults();
	m_ballzData = 0;
	m_cache->ClearCache();
	return *this;
}

bool Linez::GetOneIntVal(int i, SOneInt &val) const
{
	SOneInt vals[] = {
		{ "[Num Ballz]", &m_balls },
		{ "[Lnz Version]", &m_14 },
		{ "[Species]", (const int *)&m_species },
		{ "[Draw Linez Before Ballz]", &m_drawLinezBeforeBallz },
		{ "[Circle Render Mode]", &m_circleRenderMode },
		{ "[Line Render Mode]", &m_lineRenderMode },
		{ "[Default Glue Ball]", &m_defaultGlueBall },
		{ "[Z Shade Slope]", &m_zShadeSlope },
		{ "[Force To Female]", &m_forceToFemale },
		{ "[Force To Male]", &m_forceToMale },
		{ "[Draw Small Balls]", &m_drawSmallBalls },
		{ "[Body Extension]", &m_bodyExtension },
		{ "[Face Extension]", &m_faceExtension },
		{ "[Ear Extension]", &m_earExtension },
	};
	if (i < sizeof(vals) / sizeof(vals[0])) {
		val = vals[i];
		return true;
	}
	return false;
}

bool Linez::GetOneIntVal(int i, SOneIntSet &val) const
{
	SOneInt from;
	if (GetOneIntVal(i, from)) {
		val = from;
		return true;
	}
	return false;
}

bool Linez::GetOneStrVal(int i, SOneStr &val) const
{
	SOneStr vals[] = {
		{ "[Sounds]", (char *)m_sounds, sizeof(m_sounds), false },
		{ "[Breed Name]", (char *)m_breedName, sizeof(m_breedName), true },
		{ "[Little one]", (char *)m_littleOne, sizeof(m_littleOne), false },
		{ "[Additional Frames]", (char *)m_additionalFrames, sizeof(m_additionalFrames), false },
	};
	if (i < sizeof(vals) / sizeof(vals[0])) {
		val = vals[i];
		return true;
	}
	return false;
}

bool Linez::GetOneStrVal(int i, SOneStrSet &val) const
{
	SOneStr from;
	if (GetOneStrVal(i, from)) {
		val = from;
		return true;
	}
	return false;
}

bool Linez::GetTwoIntVal(int i, STwoInt &val) const
{
	STwoInt vals[] = {
		{ "[Leg Extension]", &m_legExtension1, &m_legExtension2 },
		{ "[Head Enlargement]", &m_headEnlargement1, &m_headEnlargement2 },
		{ "[Feet Enlargement]", &m_feetEnlargement1, &m_feetEnlargement2 },
		{ "[Default Scales]", &m_defaultScale1, &m_defaultScale2 },
	};
	if (i < sizeof(vals) / sizeof(vals[0])) {
		val = vals[i];
		return true;
	}
	return false;
}

bool Linez::GetTwoIntVal(int i, STwoIntSet &val) const
{
	STwoInt from;
	if (GetTwoIntVal(i, from)) {
		val = from;
		return true;
	}
	return false;
}

bool Linez::GetTwoIntOneLineVal(int i, STwoInt &val) const
{
	STwoInt vals[] = {
		{ "[Head Rotation Limits]", &m_headRotationMin, &m_headRotationMax },
		{ "[Head Tilt Limits]", &m_headTiltMin, &m_headTiltMax },
	};
	if (i < sizeof(vals) / sizeof(vals[0])) {
		val = vals[i];
		return true;
	}
	return false;
}

bool Linez::GetTwoIntOneLineVal(int i, STwoIntSet &val) const
{
	STwoInt from;
	if (GetTwoIntOneLineVal(i, from)) {
		val = from;
		return true;
	}
	return false;
}

void Linez::MakeCachedByteStream()
{
	DeleteByteStream();
	m_stream = new ostrstream;
	m_stream->rdbuf()->setbuf(0, 0x1400);
}

void Linez::StreamInCache(istream &from)
{
	int delim = 0;
	m_valid = false;
	MakeCachedByteStream();
	from.get(*m_stream->rdbuf(), '\0');
	from.get();
	from.read((char *)&delim, sizeof(delim));
	if (delim != c_LnzStreamDelim)
		from.clear(ios::failbit);
	if (!from.good())
		DeleteByteStream();
	else {
		m_stream->put('\0');
		if (!*m_stream->rdbuf()->str())
			DeleteByteStream();
	}
}

void Linez::StreamInCache(const Linez &other)
{
	const char *text = other.m_stream->rdbuf()->str();
	int size = strlen(text) + 1;
	MakeCachedByteStream();
	m_stream->write(text, size);
	m_stream->rdbuf()->str();
}

void Linez::StreamOutCache(ostream &to)
{
	if (m_stream) {
		const char *text = m_stream->rdbuf()->str();
		to.write(text, strlen(text) + 1);
	}
	else {
		if (!IsValid()) {
			to.put('\0');
			to.write((const char *)&c_LnzStreamDelim, sizeof(c_LnzStreamDelim));
			return;
		}
		MakeCachedByteStream();
		StreamOut(*m_stream);
		m_stream->put('\0');
		const char *text = m_stream->rdbuf()->str();
		to.write(text, strlen(text) + 1);
	}
	to.write((const char *)&c_LnzStreamDelim, sizeof(c_LnzStreamDelim));
}

template <class T> class StSaveValue {	// name true, the rest guessed: a value for as long as this one lives
public:
	StSaveValue(T &value, const T &now) : m_value(value), m_old(value) { m_value = now; }
	~StSaveValue() { m_value = m_old; }

	T &m_value;
	T m_old;
};

template <class T, class U> inline ostream &operator<<(ostream &to, const XTVector3<T, U> &v)
{
	return to << v.x << " " << v.y << " " << v.z;
}

inline int GetWidth(const XTRect<int, long> &rect) { return rect.right - rect.left; }	// guessed: members of XTRect
inline int GetHeight(const XTRect<int, long> &rect) { return rect.bottom - rect.top; }

void Linez::StreamOut(ostream &to) const
{
	XBallz *ballz = 0;
	if (m_clothing)
		ballz = m_clothing->TakeOffAll();
	int i;
	if (m_ownTextures > 0) {
		to << "[Texture List]" << endl;
		for (i = 0; i < m_ownTextures; i++) {
			const TextureLookup &lookup = m_textures[i];
			XTexture *texture = lookup.m_0;
			if (texture) {
				to << texture->m_name << " ";
				if (!texture->m_plain)
					to << 0;
				else if (texture->m_ramp >= 0)
					to << texture->m_ramp * 10 + 10;
				else
					to << 1;
				to << " " << GetWidth(texture->GetBounds()) << " " << GetHeight(texture->GetBounds()) << endl;
			}
		}
	}
	SOneInt val;
	{
		StSaveValue<int> version((int &)m_14, c_lnzVersion);
		for (i = 0; GetOneIntVal(i, val); i++)
			if (val.m_value) {
				to << val.m_tag << endl;
				to << *val.m_value << endl;
			}
	}
	SOneStr strVal;
	for (i = 0; GetOneStrVal(i, strVal); i++)
		if (strVal.m_text && *strVal.m_text) {
			to << strVal.m_tag << endl;
			to << strVal.m_text << endl;
		}

	{
		STwoInt twoVal;
		for (i = 0; GetTwoIntVal(i, twoVal); i++)
			if (twoVal.m_first) {
				to << twoVal.m_tag << endl;
				to << *twoVal.m_first << endl;
				to << *twoVal.m_second << endl;
			}
	}
	{
		STwoInt lineVal;
		for (i = 0; GetTwoIntOneLineVal(i, lineVal); i++)
			if (lineVal.m_first) {
				to << lineVal.m_tag << endl;
				to << *lineVal.m_first << " " << *lineVal.m_second << endl;
			}
	}
	for (i = 0; i < 512; i++)
		if (!m_textureInfo[i].m_4)
			break;
	if (i < 512) {
		to << "[No Texture Rotate]" << endl;
		for (i = 0; i < 512; i++)
			if (m_textureInfo[i].m_4)
				break;
		if (i < 512) {
			for (i = 0; i < GetAllBalls(); i++)
				if (!m_textureInfo[i].m_4)
					to << i << endl;
		}
		else
			to << "-1" << endl;
	}
	if (m_ballState.m_petScale > 0) {
		to << "[Head Shot]" << endl;
		to << m_ballState.m_frame << endl;
		to << m_ballState.m_rotation.GetAngle() << endl;
		to << m_ballState.m_rotation.GetRoll() << endl;
		to << m_ballState.m_rotation.GetTilt() << endl;
		to << m_ballState.m_head.m_rotation << endl;
		to << m_ballState.m_head.m_tilt << endl;
		to << m_ballState.m_head.m_cock << endl;
		to << m_ballState.m_eyelidRight << " " << m_ballState.m_eyelidLeft << endl;
		to << m_ballState.m_eyelidTiltRight << " " << m_ballState.m_eyelidTiltLeft << endl;
		to << m_ballState.m_eyeTargetX << " " << m_ballState.m_eyeTargetY << endl;
	}
	to << "[256 Eyelid Color]" << endl;
	to << m_eyelid.GetColor() << " " << m_eyelid.GetArea() << endl;
	if (m_addedBalls > 0) {
		to << "[Add Ball]" << endl;
		for (i = 0; i < m_addedBalls; i++) {
			const BallAdd &ball = m_added[i];
			to << ball.m_base << " " << ball.m_offset << " " << ball.m_color << " " << ball.m_outlineColor << " " << "0 " << ball.m_fuzz << " " << ball.m_colorArea
				<< " " << ball.m_outline << " " << ball.m_ballSize << " " << ball.m_bodyArea << " " << ball.m_group << " "
				<< ball.m_texture << " " << ball.m_likeBall;
			to << endl;
		}
	}
	for (int count = 512; count > 0; count--)
		if (m_fatPercent[count - 1] || m_fatAdd[count - 1])
			break;
	if (count > 0) {
		to << "[Thin/Fat]" << endl;
		for (i = 0; i < count; i++)
			if (m_fatPercent[i] || m_fatAdd[i])
				to << i << " " << m_fatPercent[i] << " " << m_fatAdd[i] << endl;
	}
	if (m_moveCount > 0) {
		to << "[Move]" << endl;
		for (i = 0; i < m_moveCount; i++)
			to << m_moves[i].m_ball << " " << m_moves[i].m_offset << " " << m_moves[i].m_relativeTo << endl;
	}
	if (m_projectCount > 0) {
		to << "[Project Ball]" << endl;
		for (i = 0; i < m_projectCount; i++)
			to << m_projects[i].m_base << " " << m_projects[i].m_ball << " " << m_projects[i].m_percent << endl;
	}
	XSpeciesInfo::StreamOut(to);
	to << "[Omissions]" << endl;
	for (i = 0; i < GetAllBalls(); i++)
		if (m_omitted[i])
			to << i << endl;
	if (m_lineCount > 0) {
		to << "[Linez]" << endl;
		for (i = 0; i < m_lineCount; i++) {
			const LinezInfo &line = m_lines[i];
			to << line.m_start << " " << line.m_end << " " << line.m_fuzz << " " << line.m_color << " " << line.m_leftColor << " "
				<< line.m_rightColor << " " << line.m_startThickness << " " << line.m_endThickness << " " << line.m_20 << " "
				<< (int)line.m_24 << endl;
		}
	}
	to << "[Ballz Info]" << endl;
	for (i = 0; i < m_balls; i++) {
		to << m_ballColor[i] << " " << m_outlineColor[i] << " " << "0 " << m_fuzz[i] << " " << m_outline[i] << " " << m_ballSize[i]
			<< " " << m_colorArea[i] << " " << m_textureInfo[i].m_texture;
		to << endl;
	}
	if (m_whiskers[0].m_start != m_whiskers[0].m_end) {
		to << "[Whiskers]" << endl;
		for (i = 0; i < 16; i++) {
			if (m_whiskers[i].m_start == m_whiskers[i].m_end)
				break;
			to << m_whiskers[i].m_start << " " << m_whiskers[i].m_end << " " << endl;
		}
	}
	for (i = 0; i < GetAllBalls(); i++)
		if (m_textureInfo[i].m_paint.GetSize() > 0)
			break;
	if (i < GetAllBalls()) {
		to << "[Paint Ballz]" << endl;
		for (; i < GetAllBalls(); i++)
			for (int j = 0; j < m_textureInfo[i].m_paint.GetSize(); j++)
				to << i << " " << m_textureInfo[i].m_paint[j] << endl;
	}
	if (m_adjustment)
		m_adjustment->StreamOut(to);
	if (m_furInfo)
		m_furInfo->StreamOut(to);
	if (ballz) {
		m_clothing->StreamOut(to);
		m_clothing->PutOnAll(*ballz, false);
	}
}

void Linez::LoadLinezFile(const char *name, XBallz *ballz, unsigned int seed)
{
	SetDefaults();
	ReallyLoadLinezFile(name, seed, ballz, *m_cache);
}

bool Linez::LoadSexLinezFileIfExists(const char *name, unsigned int seed, XBallz *ballz)
{
	char prefix[] = "raw_";
	XMemory memory(m_libraries);
	SetDefaults();
	char file[50];
	char path[275];
	GetFilename(file, name);
	strcat(strcat(RemoveFilename(strcpy(path, name)), prefix), file);
	if (memory.TestLoadFromFile(path, "rt", 4) == 0) {
		ReallyLoadLinezFile(path, seed, ballz, *m_cache);
		return true;
	}
	return false;
}

void Linez::LoadSexLinezFile(const char *name, unsigned int seed, XBallz *ballz)
{
	if (!LoadSexLinezFileIfExists(name, seed, ballz))
		ReallyLoadLinezFile(name, seed, ballz, *m_cache);
}

inline istream &operator>>(istream &in, XTVector3<double, double> &v)
{
	return in >> v.x >> commaOptional >> v.y >> commaOptional >> v.z;
}

inline istream &operator>>(istream &in, XTVector3<int, long> &v)
{
	return in >> v.x >> commaOptional >> v.y >> commaOptional >> v.z;
}

inline istream &operator>>(istream &in, MoveOffset &v)
{
	return in >> v.x >> commaOptional >> v.y >> commaOptional >> v.z;
}

// guessed: one more small inline call is needed behind the paint balls, nothing shows which
inline ESpecies GetSpecies(const XSpeciesInfo &info) { return info.m_species; }

void Linez::ReallyLoadLinezFile(const char *name, unsigned int seed, XBallz *ballz, LinezCache &cache)
{
	m_ballzData = ballz;
	m_balls = ballz ? ballz->m_ballCount : -1;
	if (seed <= 0)
		seed = max(1, rand());
	if (cache.SetupCache(name, seed, m_libraries, m_stream ? m_stream->rdbuf()->str() : 0) != 0)
		return;
	if (cache.SetFilePosition("[Texture List]")) {
		ParseTexture(cache, m_textures, m_libraries);
		m_ownTextures = m_textures.GetSize();
	}
	int i;
	SOneIntSet val;
	for (i = 0; GetOneIntVal(i, val); i++)
		if (cache.SetFilePosition(val.m_tag) && val.m_value)
			cache.GetAOneIntLine(*val.m_value);
	SOneStrSet strVal;
	for (i = 0; GetOneStrVal(i, strVal); i++)
		if (cache.SetFilePosition(strVal.m_tag) && strVal.m_text)
			cache.LinezGetz(strVal.m_text, strVal.m_size);
	if (m_littleOne[0] == 'X' && m_littleOne[1] == '\0')
		m_littleOne[0] = '\0';
	STwoIntSet twoVal;
	for (i = 0; GetTwoIntVal(i, twoVal); i++)
		if (cache.SetFilePosition(twoVal.m_tag) && twoVal.m_first) {
			cache.GetAOneIntLine(*twoVal.m_first);
			cache.GetAOneIntLine(*twoVal.m_second);
		}
	for (i = 0; GetTwoIntOneLineVal(i, twoVal); i++)
		if (cache.SetFilePosition(twoVal.m_tag) && twoVal.m_first)
			cache.GetATwoIntLine(*twoVal.m_first, *twoVal.m_second, false);
	if (cache.SetFilePosition("[No Texture Rotate]")) {
		for (i = 0; i < 512; i++)
			m_textureInfo[i].m_4 = true;
		if (cache.GetAOneIntLine(i)) {
			if (i == -1) {
				cprintf(0x40, "Setting all ballz to not rotate textures!!!");
				for (i = 0; i < 512; i++)
					m_textureInfo[i].m_4 = false;
			}
			else
				do
					m_textureInfo[i].m_4 = false;
				while (cache.GetAOneIntLine(i));
		}
	}
	if (cache.SetFilePosition("[Head Shot]")) {
		m_ballState.m_petScale = m_defaultScale1;
		int number;
		cache.GetAOneIntLine(number);
		m_ballState.m_frame = number;
		cache.GetAOneIntLine(number);
		m_ballState.m_rotation.m_angle = number;
		cache.GetAOneIntLine(number);
		m_ballState.m_rotation.m_roll = number;
		cache.GetAOneIntLine(number);
		m_ballState.m_rotation.m_tilt = number;
		cache.GetAOneIntLine(m_ballState.m_head.m_rotation);
		cache.GetAOneIntLine(m_ballState.m_head.m_tilt);
		cache.GetAOneIntLine(m_ballState.m_head.m_cock);
		cache.GetATwoIntLine(m_ballState.m_eyelidRight, m_ballState.m_eyelidLeft, false);
		cache.GetATwoIntLine(m_ballState.m_eyelidTiltRight, m_ballState.m_eyelidTiltLeft, false);
		XTPoint<int> target;
		cache.GetATwoIntLine(target.x, target.y, false);
		if (target.x != 0 || target.y != 0) {
			m_ballState.m_eyeTargetX = target.x;
			m_ballState.m_eyeTargetY = target.y;
			m_ballState.m_0088 = 1;
		}
	}
	ParseKeyBalls(cache);
	if (m_defaultGlueBall < 0)
		m_defaultGlueBall = m_keyBalls[1] < 0 ? 0 : m_keyBalls[1];
	if (cache.SetFilePosition("[256 Eyelid Color]"))
		m_eyelid.Init(cache);
	const char *line;
	if (cache.SetFilePosition("[Add Ball]")) {
		m_15108 = false;
		m_addedBalls = 0;
		m_addedCount = 0;
		m_1510c = 0;
		while ((line = cache.GetNextLine()) != 0) {
			myistrstream in(line);
			BallAdd &ball = m_added[m_addedBalls];
			ball.SetDefaults();
			int notUsed;
			in >> ball.m_base >> commaOptional >> ball.m_offset >> commaOptional
				>> ball.m_color >> commaOptional >> ball.m_outlineColor >> commaOptional >> notUsed >> commaOptional
				>> ball.m_fuzz >> commaOptional >> ball.m_colorArea >> commaOptional >> ball.m_outline >> commaOptional
				>> ball.m_ballSize >> commaOptional >> ball.m_bodyArea >> commaOptional >> ball.m_group >> commaOptional;
			if (!(in >> ws).eof())
				in >> ball.m_texture >> commaOptional;
			if (!(in >> ws).eof()) {
				in >> ball.m_likeBall >> commaOptional;
				if (ball.m_likeBall >= 0)
					m_15108 = true;
			}
			ColorRamps::FixupColor(ball.m_color);
			ColorRamps::FixupColor(ball.m_outlineColor);
			if (ball.m_base >= m_balls) {		// it hangs on another added ball
				int other = ball.m_base - m_balls;
				ball.m_base = m_added[other].m_base;
				ball.m_offset += m_added[other].m_offset;
			}
			m_addedBalls++;
		}
		m_addedCount = m_addedBalls;
	}
	if (cache.SetFilePosition("[Thin/Fat]")) {
		m_fatPercent.SetNull();
		m_fatAdd.SetNull();
		while ((line = cache.GetNextLine()) != 0) {
			myistrstream in(line);
			in >> i >> commaOptional;
			in >> m_fatPercent[i] >> commaOptional >> m_fatAdd[i];
		}
	}
	if (cache.SetFilePosition("[Omissions]")) {
		m_omitted.SetNull();
		while (cache.GetAOneIntLine(i))
			m_omitted[i] = true;
	}
	if (cache.SetFilePosition("[Move]")) {
		m_moveCount = 0;
		while ((line = cache.GetNextLine()) != 0) {
			myistrstream in(line);
			BallMove &move = m_moves[m_moveCount];
			in >> move.m_ball >> commaOptional >> move.m_offset >> commaOptional;
			if (!(in >> ws).eof())
				in >> move.m_relativeTo;
			else
				move.m_relativeTo = move.m_ball;
			m_moveCount++;
		}
	}
	if (cache.SetFilePosition("[Project Ball]")) {
		m_1b268 = false;
		m_projectCount = 0;
		while ((line = cache.GetNextLine()) != 0) {
			myistrstream in(line);
			BallProject &project = m_projects[m_projectCount];
			in >> project.m_base >> commaOptional >> project.m_ball >> commaOptional >> project.m_percent;
			m_projectCount++;
		}
		for (i = 0; i < m_projectCount; i++)
			if (m_projects[i].m_base >= m_balls || m_projects[i].m_ball >= m_balls) {
				m_1b268 = true;
				break;
			}
	}
	int thickness = 100;
	if (cache.SetFilePosition("[Default Linez Thickness]"))
		cache.GetAOneIntLine(thickness);
	if (cache.SetFilePosition("[Linez]")) {
		m_37d0 = m_lineCount = 0;
		m_lines.SetNull();
		m_linesOfBall.SetNull();
		for (i = 0; (line = cache.GetNextLine()) != 0; i++) {
			myistrstream in(line);
			LinezInfo &info = m_lines[i];
			ParseALineSpec(info, in, m_drawLinezBeforeBallz == 0, thickness);
			if (!m_omitted[info.m_start] && !m_omitted[info.m_end])
				AddLineSpec(i);
			else {
				cprintf(0x40, "#### WARNING: drawing line to omited ball %d, end = %d", info.m_start, info.m_end);
				i--;
			}
		}
		m_lineCount = i;
		m_37d0 = i;
	}
	if (cache.SetFilePosition("[Ballz Info]")) {
		SetBallInfoDefaults();
		for (i = 0; (line = cache.GetNextLine()) != 0; i++) {
			myistrstream in(line);
			int notUsed;
			in >> m_color[i] >> commaOptional >> m_outlineColor[i] >> commaOptional >> notUsed >> commaOptional >> m_fuzz[i] >> commaOptional
				>> m_outline[i] >> commaOptional >> m_ballSize[i] >> commaOptional >> m_colorArea[i] >> commaOptional >> m_textureInfo[i].m_texture;
			ColorRamps::FixupColor(m_color[i]);
			ColorRamps::FixupColor(m_outlineColor[i]);
		}
		CleanupTextureInfo();
	}
	if (cache.SetFilePosition("[Color Info Override]")) {
		int color;
		int area, texture;
		for (area = texture = 0x80000000; (line = cache.GetNextLine()) != 0; area = texture = 0x80000000) {
			myistrstream in(line);
			in >> i >> commaOptional >> color >> commaOptional;
			ColorRamps::FixupColor(color);
			if (!(in >> ws).eof())
				in >> area >> commaOptional;
			if (!(in >> ws).eof())
				in >> texture >> commaOptional;
			if (i < GetBalls()) {
				m_color[i] = color;
				if (area >= -1)
					m_colorArea[i] = area;
				if (texture >= -1)
					m_textureInfo[i].m_texture = texture;
			}
			else {
				i -= GetBalls();
				m_added[i].m_color = color;
				if (area >= -1)
					m_added[i].m_colorArea = area;
				if (texture >= -1)
					m_added[i].m_texture = texture;
			}
		}
		CleanupTextureInfo();
	}
	DoGenOverride("[Ball Size Override]", cache, m_ballSize, BallAddRef_ballSize());
	DoGenOverride("[Fuzz Override]", cache, m_fuzz, BallAddRef_fuzz());
	DoGenOverride("[Outline Color Override]", cache, m_outlineColor, BallAddRef_outlineColor());
	if (cache.SetFilePosition("[Add Ball Override]"))
		while ((line = cache.GetNextLine()) != 0) {
			myistrstream in(line);
			in >> i >> commaOptional;
			i -= GetBalls();
			in >> m_added[i].m_offset >> commaOptional;
		}
	if (cache.SetFilePosition("[Whiskers]")) {
		m_whiskers.SetNull();
		m_ballsOfBall.SetNull();
		i = 0;
		while ((line = cache.GetNextLine()) != 0) {
			myistrstream in(line);
			WhiskerInfo &whisker = m_whiskers[i];
			in >> whisker.m_start >> commaOptional >> whisker.m_end;
			whisker.m_8 = GetBallColor(whisker.m_end);
			m_ballsOfBall[whisker.m_start].Append(i);
			i++;
		}
	}
	else
		for (i = 0; i < 16; i++) {
			WhiskerInfo &whisker = m_whiskers[i];
			if (whisker.m_start == whisker.m_end)
				break;
			whisker.m_8 = GetBallColor(whisker.m_end);
		}
	SetBodyAreaDefaults();
	ParseBodyAreas(cache);
	if (cache.SetFilePosition("[Paint Ballz]")) {
		while ((line = cache.GetNextLine()) != 0) {
			myistrstream in(line);
			in >> i >> commaOptional;
			PaintBallInfo &paint = m_textureInfo[i].m_paint.AppendAllocate().Parse(in);
			if (paint.GetTexture() >= 0 && m_14 <= 1) {	// older files name a ball that has the texture
				if (paint.GetTexture() != GetBallTexture(paint.GetTexture()))
					cprintf(0x40, "#### WARNING: paint ball texture index probably wrong on ball %d (%d vs %d)", i, paint.GetTexture(), m_textureInfo[paint.GetTexture()].m_texture);
				paint.m_34 = GetBallTexture(paint.GetTexture());
			}
		}
		for (i = 0; i < 512; i++)
			m_textureInfo[i].m_paint.Trim();
	}
	m_clothing = new Clothing(cache, GetSpecies(*this));
	if (cache.SetFilePosition("[Adjust Clothing]"))
		m_adjustment = new ClothingAdjustment(cache);
	XFurInfo::DoParse(m_furInfo, *this, cache);
	InitAddedBallz();
	m_ballColor = m_color;
	m_valid = true;
	if (m_furInfo)
		m_furInfo->Init();
}

// guessed: that these are functions, their names, and that they do not stand in a header
template <class T> inline T Average(T from, T to, int percent)
{
	T average = from + (to - from) * percent / 100;
	return average;
}


template <class T, class U> inline XTVector3<T, U> AverageV(const XTVector3<T, U> &from, const XTVector3<T, U> &to, int percent)
{
	XTVector3<T, U> v;
	v[0] = ::Average(from[0], to[0], percent);
	v[1] = ::Average(from[1], to[1], percent);
	v[2] = ::Average(from[2], to[2], percent);
	return v;
}

// guessed: what a value becomes when it is made larger by a factor
inline int Scale(int value, double factor)
{
	double scaled = value * factor;
	return _fround(scaled);
}

void Linez::FixupAddBalls(const BallAttachInfo &attach, const pfvector<BallAdd, const char *> &balls, int first)
{
	int base = balls[0].m_base;
	int size = m_species ? (m_ballzData->m_ballSizes[base] + m_ballSize[base]) / 2 : attach.m_0c;
	cprintf(0x40, "Real base ballsize is %d (clothes spec is %d)", size, attach.m_0c);
	double scaleX = attach.m_04 / (double)m_defaultScale1;
	double scaleY = attach.m_08 / (double)m_defaultScale2;
	double scale = size / ((attach.m_0c + balls[0].m_ballSize) * scaleY - balls[0].m_ballSize * scaleY);
	if (m_adjustment && m_adjustment->m_points[attach.m_clothType].m_isSet)
		scale *= m_adjustment->m_points[attach.m_clothType].m_scale;
	scaleX *= scale;
	scaleY *= scale;
	for (int i = 0; i < balls.GetSize(); i++) {
		m_omitted[m_balls + i + first] = false;
		m_added[i + first] = balls[i];
		m_linesOfBall[m_balls + i + first].Init();
		m_added[i + first].m_offset[0] = Scale(m_added[i + first].m_offset[0], scaleX);
		m_added[i + first].m_offset[1] = Scale(m_added[i + first].m_offset[1], scaleY);
		m_added[i + first].m_offset[2] = Scale(m_added[i + first].m_offset[2], scaleX);
		if (m_adjustment && m_adjustment->m_points[attach.m_clothType].m_isSet)
			m_added[i + first].m_offset += m_adjustment->m_points[attach.m_clothType].m_offset;
		m_added[i + first].m_ballSize = Scale(m_added[i + first].m_ballSize, scaleY);
	}
}
void Linez::AddXtraBallz(const BallAttachInfo &attach, const pfvector<BallAdd, const char *> &balls, int &firstBall, const pfvector<LinezInfo, const char *> &lines, int &firstLine)
{
	firstBall = m_addedBalls;
	if (balls.GetSize() > 0) {
		int i, j;
		// the first gap that is large enough, or the end
		i = m_addedCount;
		for (;;) {
			for (; i < m_addedBalls; i++)
				if (m_added[i].m_bodyArea == 0)
					break;
			if (i >= m_addedBalls)
				break;
			for (j = i; j < m_addedBalls; j++)
				if (m_added[j].m_bodyArea != 0 || j - i + 1 >= balls.GetSize())
					break;
			if (j >= m_addedBalls || (j - i + 1 >= balls.GetSize() && m_added[j].m_bodyArea == 0))
				break;
			i = j + 1;
		}
		FixupAddBalls(attach, balls, i);
		m_addedBalls = max(m_addedBalls, i + balls.GetSize());
		InitAddedBallz(i, balls.GetSize());
		FixupBodyAreas();
		firstBall = i;
		i = m_lineCount;
		for (;;) {
			for (; i < m_37d0; i++)
				if (m_lines[i].m_start < 0)
					break;
			if (i >= m_37d0)
				break;
			for (j = i; j < m_37d0; j++)
				if (m_lines[j].m_start >= 0 || j - i + 1 >= lines.GetSize())
					break;
			if (j >= m_37d0 || (j - i + 1 >= lines.GetSize() && m_lines[j].m_start < 0))
				break;
			i = j + 1;
		}
		for (j = 0; j < lines.GetSize(); j++) {
			LinezInfo &line = m_lines[i + j];
			line = lines[j];
			line.m_start += m_balls + firstBall;
			line.m_end += m_balls + firstBall;
			AddLineSpec(i + j);
		}
		m_37d0 = max(m_37d0, i + lines.GetSize());
		firstLine = i;
	}
}

void Linez::RemoveXtraBallz(int firstBall, int balls, int firstLine, int lines)
{
	int i;
	int end = firstBall + balls;
	if (end >= m_addedBalls)
		m_addedBalls -= balls;
	else
		for (i = firstBall; i < end; i++) {
			m_omitted[m_balls + i] = true;
			m_added[i].m_ballSize = 0;
			m_added[i].m_bodyArea = 0;
			m_linesOfBall[m_balls + i].m_25 = true;
			m_textureInfo[m_balls + i].Clear();
		}
	for (i = m_addedBalls - 1; i >= 0 && m_added[i].m_bodyArea == 0; i--)
		m_addedBalls--;
	FixupBodyAreas();
	end = firstLine + lines;
	if (end >= m_37d0)
		m_37d0 -= lines;
	else
		for (i = firstLine; i < end; i++)
			m_lines[i].m_start = m_lines[i].m_end = -1;
	for (i = m_37d0 - 1; i >= 0 && m_lines[i].m_start < 0; i--)
		m_37d0--;
}

void Linez::InitAddedBallz(int first, int count)
{
	int i;
	if (count > 0) {
		for (i = first; i < first + count; i++) {
			int ball = m_balls + i;
			m_color[ball] = m_added[i].m_color;
			m_ballColor[ball] = m_added[i].m_color;
			m_outlineColor[ball] = m_added[i].m_outlineColor;
			m_fuzz[ball] = m_added[i].m_fuzz;
			m_colorArea[ball] = m_added[i].m_colorArea;
			m_outline[ball] = m_added[i].m_outline;
			m_textureInfo[ball].m_texture = m_added[i].m_texture;
			m_bodyAreas[ball] = (EBodyArea)m_added[i].m_bodyArea;
		}
		CleanupTextureInfo();
	}
	m_1510c = 0;
	for (i = 0; i < m_addedBalls; i++)
		if (m_added[i].m_group + 1 > m_1510c)
			m_1510c = m_added[i].m_group + 1;
}

void Linez::InitAddedBallz()
{
	InitAddedBallz(0, m_addedBalls);
	CalcUnusedColorAreas();
}

void Linez::CalcUnusedColorAreas()
{
	int i;
	if (m_balls > 0) {
		pfarray<int, 15> used;
		used.Clear();
		for (i = 0; i < m_balls + m_addedCount; i++) {
			if (m_colorArea[i] >= 0)
				used[m_colorArea[i]]++;
			for (int j = m_textureInfo[i].m_paint.GetSize() - 1; j >= 0; j--)
				if (m_textureInfo[i].m_paint[j].m_48 >= 0)
					used[m_textureInfo[i].m_paint[j].m_48]++;
		}
		m_freeAreas = 0;
		int area = -1;
		for (i = 0; i < 15; i++) {
			for (area++; area < 15; area++)
				if (used[area] <= 0)
					break;
			if (area < 15) {
				m_unusedAreas[i] = area;
				m_freeAreas++;
			}
			else
				m_unusedAreas[i] = -1;
		}
	}
	else {
		m_freeAreas = 15;
		for (i = 0; i < 15; i++)
			m_unusedAreas[i] = i;
	}
}

void Linez::ParseALineSpec(LinezInfo &line, istream &in, bool on, int thickness)
{
	line.m_color = -1;
	line.m_leftColor = 0xf4;
	line.m_fuzz = 0;
	line.m_rightColor = 0xf4;
	line.m_startThickness = thickness;
	line.m_endThickness = thickness;
	int a = -2;
	int b = -1;
	in >> line.m_start >> commaOptional >> line.m_end >> commaOptional;
	in >> line.m_fuzz >> commaOptional >> line.m_color >> commaOptional
		>> line.m_leftColor >> commaOptional >> line.m_rightColor >> commaOptional >> line.m_startThickness >> commaOptional
		>> line.m_endThickness >> commaOptional >> a >> commaOptional >> b;
	if (a == -2)
		a = line.m_leftColor == -1 && line.m_rightColor == -1 ? -1 : 0;
	if (b != -1)
		on = b != 0;
	line.m_20 = a;
	line.m_24 = on;
	ColorRamps::FixupColor(line.m_color);
	ColorRamps::FixupColor(line.m_leftColor);
	ColorRamps::FixupColor(line.m_rightColor);
}

void Linez::AddLineSpec(int i)
{
	const LinezInfo &line = m_lines[i];
	LinezLookup &start = m_linesOfBall[line.m_start];
	start.m_lines[start.m_count++] = i;
	LinezLookup &end = m_linesOfBall[line.m_end];
	end.m_lines[end.m_count++] = i;
	if (line.m_24) {
		m_linesOfBall[line.m_start].m_24 = true;
		m_linesOfBall[line.m_end].m_24 = true;
	}
	m_linesOfBall[line.m_start].m_25 = false;
	m_linesOfBall[line.m_end].m_25 = false;
}

void Linez::FixupLines()
{
	m_linesOfBall.SetNull();
	for (int i = 0; i < m_37d0; i++)
		if (m_lines[i].m_start >= 0)
			AddLineSpec(i);
}

void Linez::DoGenOverride(const char *name, LinezCache &cache, pfarray<int, 512> &values, const BallAddRef &ref)
{
	if (cache.SetFilePosition(name)) {
		const char *line;
		while ((line = cache.m_lines.GetNextLine()) != 0) {
			myistrstream in(line);
			int ball, value;
			in >> ball >> commaOptional >> value >> commaOptional;
			if (ball < m_balls)
				values[ball] = value;
			else {
				ball -= m_balls;
				ref(m_added[ball]) = value;
			}
		}
	}
}

int Linez::LoadVariableBallList(const char *name, pfarray<bool, 512> &list, LinezCache &cache)
{
	int count = -1;
	if (cache.SetFilePosition(name)) {
		list.SetNull();
		int ball;
		while (cache.GetAOneIntLine(ball))
			list[ball] = true;
		count = 0;
		for (int i = 0; i < 512; i++)
			if (list[i])
				count++;
	}
	return count;
}

template <class T> inline T *NewCopy(T *const &p) { return p ? new T(*p) : 0; }	// guessed name

// the last argument: also the lists that Average works out itself
Linez &Linez::Copy(const Linez &other, bool all)
{
	DeleteByteStream();
	XSpeciesInfo::operator=(other);
	memcpy(&m_321c, &other.m_321c, all ? (char *)&m_1e270 - (char *)&m_321c : (char *)&m_118d4 - (char *)&m_321c);
	SetBallzData(m_ballzData ? m_ballzData : other.m_ballzData);
	SetLibraries(other.m_libraries);
	SafeDelete(m_clothing);
	m_clothing = other.m_clothing ? new Clothing(*other.m_clothing) : 0;
	SafeDelete(m_adjustment);
	m_adjustment = NewCopy(other.m_adjustment);
	SafeDelete(m_furInfo);
	m_furInfo = other.m_furInfo ? new XFurInfo(*this, *other.m_furInfo) : 0;
	CopyTextures(other);
	CopyTextureInfo(other);
	m_ballState = other.m_ballState;
	m_cache->Set(*other.m_cache);
	return *this;
}

inline LinezCache &LinezCache::Set(const LinezCache &other)
{
	ClearCache();
	strcpy(m_fileName, other.m_fileName);
	m_seed = other.m_seed;
	return *this;
}

void Linez::Average(const Linez &from, const Linez &to, int percent)
{
	Copy(from, false);
	m_bodyExtension = ::Average(from.m_bodyExtension, to.m_bodyExtension, percent);
	m_faceExtension = ::Average(from.m_faceExtension, to.m_faceExtension, percent);
	m_earExtension = ::Average(from.m_earExtension, to.m_earExtension, percent);
	m_legExtension1 = ::Average(from.m_legExtension1, to.m_legExtension1, percent);
	m_legExtension2 = ::Average(from.m_legExtension2, to.m_legExtension2, percent);
	m_headEnlargement1 = ::Average(from.m_headEnlargement1, to.m_headEnlargement1, percent);
	m_feetEnlargement1 = ::Average(from.m_feetEnlargement1, to.m_feetEnlargement1, percent);
	m_defaultScale1 = ::Average(from.m_defaultScale1, to.m_defaultScale1, percent);
	m_defaultScale2 = ::Average(from.m_defaultScale2, to.m_defaultScale2, percent);
	m_headEnlargement2 = ::Average(from.m_headEnlargement2, to.m_headEnlargement2, percent);
	m_feetEnlargement2 = ::Average(from.m_feetEnlargement2, to.m_feetEnlargement2, percent);
	AverageTextureInfo(from.m_textureInfo, to.m_textureInfo, percent);
	AverageFatList(from, to, percent);
	AverageBallMoveList(from.m_moves, from.m_moveCount, to.m_moves, to.m_moveCount, percent);
	AverageBallAddedList(from, to, percent);
	AverageBallProjectList(from.m_projects, from.m_projectCount, to.m_projects, to.m_projectCount, percent);
	for (int i = 0; i < 512; i++) {
		m_fuzz[i] = ::Average(from.m_fuzz[i], to.m_fuzz[i], percent);
		m_ballSize[i] = ::Average(from.m_ballSize[i], to.m_ballSize[i], percent);
		m_extraFuzz[i] = ::Average(from.m_extraFuzz[i], to.m_extraFuzz[i], percent);
	}
	if (m_adjustment)
		m_adjustment->Average(*from.m_adjustment, *to.m_adjustment, percent);
}

void Linez::AverageTextureInfo(const pfarray<TextureInfo, 512> &from, const pfarray<TextureInfo, 512> &to, int percent)
{
	for (int i = 511; i >= 0; i--)
		if (from[i].m_paint.GetSize() == to[i].m_paint.GetSize())
			for (int j = m_textureInfo[i].m_paint.GetSize() - 1; j >= 0; j--)
				m_textureInfo[i].m_paint[j].Average(from[i].m_paint[j], to[i].m_paint[j], percent);
		else
			cprintf(0x40, "#### WARNING: paintball lists don't match (ball %d)", i);
}

inline void Linez::AverageFatList(const Linez &from, const Linez &to, int percent)
{
	for (int i = 511; i >= 0; i--) {
		m_fatPercent[i] = ::Average(from.m_fatPercent[i], to.m_fatPercent[i], percent);
		m_fatAdd[i] = ::Average(from.m_fatAdd[i], to.m_fatAdd[i], percent);
	}
}

void Linez::AverageBallMoveList(const pfarray<BallMove, 512> &from, int fromCount, const pfarray<BallMove, 512> &to, int toCount, int percent)
{
	int i, j;
	m_moveCount = 0;
	m_moves.SetNull();
	for (i = 0; i < fromCount; i++) {
		const BallMove &a = from[i];
		for (j = 0; j < toCount; j++) {
			const BallMove &b = to[j];
			if (b.m_ball == a.m_ball && b.m_relativeTo == a.m_relativeTo) {
				m_moves[m_moveCount] = a;
				m_moves[m_moveCount].m_offset = AverageV(a.m_offset, b.m_offset, percent);
				m_moveCount++;
				break;
			}
		}
		if (j >= toCount)
			m_moves[m_moveCount++] = a;
	}
	for (j = 0; j < toCount; j++) {
		for (i = 0; i < fromCount; i++)
			if (to[j].m_ball == from[i].m_ball && to[j].m_relativeTo == from[i].m_relativeTo)
				break;
		if (i >= fromCount)
			m_moves[m_moveCount++] = to[j];
	}
}

void Linez::AverageBallAddedList(const Linez &from, const Linez &to, int percent)
{
	m_15108 = from.m_15108;
	m_1510c = from.m_1510c;
	m_addedBalls = from.m_addedBalls;
	m_addedCount = from.m_addedCount;
	m_added.Copy(from.m_added, from.m_addedBalls);
	if (from.m_addedBalls == to.m_addedBalls && from.m_addedCount == to.m_addedCount)
		for (int i = 0; i < m_addedBalls; i++) {
			BallAdd &ball = m_added[i];
			const BallAdd &other = to.m_added[i];
			ball.m_offset = AverageV(ball.m_offset, other.m_offset, percent);
			ball.m_fuzz = ::Average(ball.m_fuzz, other.m_fuzz, percent);
			ball.m_ballSize = ::Average(ball.m_ballSize, other.m_ballSize, percent);
		}
	else
		cprintf(0x40, "# WARNING: Add ball lists are different!  Using %s (instead of %s)", from.m_cache->GetFileName(), to.m_cache->GetFileName());
}

void Linez::AverageBallProjectList(const pfarray<BallProject, 512> &from, int fromCount, const pfarray<BallProject, 512> &to, int toCount, int percent)
{
	m_1b268 = false;
	int count = max(fromCount, toCount);
	for (int i = 0, n = 0; i < count; i++, n++) {
		BallProject &project = m_projects[n];
		if (i < fromCount) {
			if (i < toCount) {
				project = from[i];
				if (from[i].m_base == to[i].m_base && from[i].m_ball == to[i].m_ball)
					project.m_percent = ::Average(from[i].m_percent, to[i].m_percent, percent);
				else {
					project.m_percent = ::Average(from[i].m_percent, 100, percent);
					cprintf(0x40, "# ERROR: can't average project ballz #%d: mismatch %d/%d vs. %d/%d", i, from[i].m_base, from[i].m_ball, to[i].m_base, to[i].m_ball);
				}
			}
			else {
				project = from[i];
				project.m_percent = ::Average(from[i].m_percent, 100, percent);
			}
		}
		else {
			project = to[i];
			project.m_percent = ::Average(100, to[i].m_percent, percent);
		}
		if (project.m_base < GetAllBalls() && project.m_ball < GetAllBalls()) {
			if (project.m_base >= m_balls || project.m_ball >= m_balls)
				m_1b268 = true;
		}
		else {
			cprintf(0x40, "# WARNING: projectBall %d from second list refers to non-existant addball!", i);
			n--;
		}
	}
	m_projectCount = n;
}

inline double Average(double from, const double &to, double percent)
{
	return from + (to - from) * percent * 0.01;
}

inline XTVector3<double, double> &operator*=(XTVector3<double, double> &v, const double &factor)
{
	v.x *= factor;
	v.y *= factor;
	v.z *= factor;
	return v;
}

inline double GetLength(const XTVector3<double, double> &v) { return sqrt(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]); }

// Guessed names. That they are functions of their own: Average and Update of PaintBallInfo both come nearer with them,
// and with them Update has about the number of source lines that the exe records.
inline void SetLength(XTVector3<double, double> &v, double length) { v *= length / GetLength(v); }

inline void Round(XTVector3<double, double> &v)
{
	v.x = _fround(v.x);
	v.y = _fround(v.y);
	v.z = _fround(v.z);
}

inline void Assign(XTVector3<long, long> &to, const XTVector3<double, double> &v)
{
	to.x = (long)v.x;
	to.y = (long)v.y;
	to.z = (long)v.z;
}

ostream &operator<<(ostream &to, const PaintBallInfo &paint)
{
	return to << paint.m_18 << " " << paint.m_00 << " " << paint.m_color << " " << paint.m_block.m_outline << " " << paint.m_block.m_fuzz << " " << paint.m_block.m_type << " " << paint.m_48 << " " << paint.m_34 << " " << (int)paint.m_44;
}

PaintBallInfo &PaintBallInfo::Parse(istrstream &in)
{
	m_scroll.Set(0, 0);
	m_1c = -1;
	m_24 = -1;
	m_44 = true;
	m_48 = -1;
	m_block = CircleRenderBlock((RenderMode)0);
	m_28.x = m_28.y = m_28.z = 0;
	in >> m_18 >> commaOptional >> m_00 >> commaOptional
		>> m_color >> commaOptional >> m_block.m_outline >> commaOptional >> m_block.m_fuzz >> commaOptional
		>> m_block.m_type >> commaOptional >> m_48 >> commaOptional >> m_34 >> commaOptional;
	in >> ws;
	if (!in.eof()) {
		int on = m_44;
		in >> on >> commaOptional;
		m_44 = on != 0;
	}
	ColorRamps::FixupColor(m_color);
	ColorRamps::FixupColor(m_block.m_outline);
	m_block.m_color = m_color;
	if (m_block.m_type == -1 || m_block.m_type == -4 || m_block.m_type == -3)
		m_block.m_outline = -1;
	m_00 *= 1 / GetLength(m_00);
	return *this;
}

void PaintBallInfo::Average(const PaintBallInfo &from, const PaintBallInfo &to, int percent)
{
	m_18 = ::Average(from.m_18, to.m_18, percent);
	m_block.m_fuzz = ::Average(from.m_block.m_fuzz, to.m_block.m_fuzz, percent);
	m_00 = AverageV(from.m_00, to.m_00, percent);
	SetLength(m_00, 1);
	m_1c = -1;
}

CircleRenderBlock *PaintBallInfo::Update(int size, XTVector3<long, long> &offset)
{
	if (size != m_1c) {
		m_24 = m_18 * size / 100;
		m_block.m_rect.Set(0, 0, m_24 + 1, m_24 + 1);
		m_1c = size;
		m_20 = size / 2;
		XTVector3<double, double> v(m_00);
		SetLength(v, m_20);
		Round(v);
		Assign(m_28, v);
	}
	m_block.m_scroll = &m_scroll;
	m_block.m_texture = 0;
	offset = m_28;
	m_block.m_color = m_color;
	return &m_block;
}

inline double GetLength(int x, int y) { return sqrt((double)(x * x + y * y)); }
inline void Center(XTRect<int, long> &rect, const XTRect<int, long> &in) { rect += in.GetCenter() - rect.GetCenter(); }

bool PaintBallInfo::CalcBounds(const XTVector3<long, long> &offset, const XTRect<int, long> &rect)
{
	if (m_44) {
		if (offset.z >= 0)
			return false;
		int height = -offset.z;
		int size = m_24 * Min(m_20, height) / m_20;
		if (size <= 1)
			return false;
		m_block.m_rect.Set(0, 0, size + 1, size + 1);
	}
	Center(m_block.m_rect, rect);
	if (offset.z > 0) {
		if (offset.x == 0 && offset.y == 0)
			return false;
		double length = GetLength(offset.x, offset.y);
		int radius = m_20 + offset.z;
		m_block.m_rect.Offset(_fround(offset.x * radius / length), _fround(offset.y * radius / length));
	}
	else
		m_block.m_rect.Offset(offset.x, offset.y);
	return true;
}

void PaintBallInfo::DrawIt(XDrawPort &port, const XTVector3<long, long> &offset, const CircleRenderBlock &ball)
{
	if (CalcBounds(offset, ball.m_rect)) {
		m_block.m_clip = &ball;
		port.XFillCircleEx(&m_block);
		m_block.m_clip = 0;
	}
}
