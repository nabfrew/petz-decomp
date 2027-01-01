#include "PetzCommon.h"
#include <limits.h>
#include "Clothing.h"
#include "myistrstream.h"
#include "ScriptSprite.h"
#include "ShlGlobals.h"
#include "XLibraryList.h"
#include "XTColorRamps.h"
#include "xdownload.h"

// guessed: that these are functions, and where they stand
inline ostream &operator<<(ostream &out, const XTVector3<int, long> &v)
{
	return out << v.x << " " << v.y << " " << v.z;
}
inline istream &operator>>(istream &in, XTVector3<int, long> &v)
{
	return in >> v.x >> commaOptional >> v.y >> commaOptional >> v.z;
}
// by ESpecies; that there is a fourth value shows in the exe by where the next table begins
static const unsigned int c_SpeciesRandSeed[] = { 3, 2, 5, 0 };

const char *ClothingInfo::s_ClothType[] = {
	0, "Shirt", "Pant", "Sock_FrontL", "Sock_FrontR", "Sock_BackL", "Sock_BackR",
	"Tail", "Hat", "Hat2", "NoseThing", "NoseThing2", "Glasses",
	"EarringL", "EarringR", "EarringL2", "EarringR2",
};

EClothType ClothingInfo::GetType(const char *name)
{
	for (int i = 1; i < sizeof(s_ClothType) / sizeof(s_ClothType[0]); i++)
		if (!strcmp(name, s_ClothType[i]))
			break;
	return (EClothType)i;
}

const char *ClothingInfo::GetTypeName(EClothType type)
{
	return s_ClothType[type];
}

XLibraryList *ClothingInfo::OpenToyDLL(const char *name)
{
	HINSTANCE library = g_ShlGlobals->LoadAndCheckLibrary(name, XDownload::GetOldEntry(name) != 0, -1, -1);
	return library ? new XLibraryListSmall(library, 0) : 0;
}

bool ClothingInfo::InitFromLnz(const char *line, ESpecies species, EClothType &type)
{
	XLibraryList *libraries = 0;
	LinezCache cache;
	myistrstream in(line);
	char name[256];
	char quote;
	type = (EClothType)0;
	in >> ws >> name >> ws >> quote;
	in.getline(m_04, sizeof(m_04), quote);
	in >> ws >> quote;
	in.getline(m_44, sizeof(m_44), quote);
	EClothType wanted = GetType(name);
	if (!strcmp(m_04, "none")) {
		type = wanted;
		return false;
	}
	try {
		libraries = OpenToyDLL(m_04);
		if (cache.SetupCache(m_44, c_SpeciesRandSeed[species], libraries, 0) == eNoError)
			if (cache.SetFilePosition(GetTag()))
				while (Parse(cache, libraries))
					if (m_clothType == wanted)
						break;
	}
	catch (...) {
		SafeDelete(libraries);
		throw;
	}
	SafeDelete(libraries);
	return m_clothType > 0 && m_clothType == wanted;
}

bool ClothingInfo::InitFromFile(pfvector<ClothingInfo *, const char *> &list, const char *file, const char *library,
	EClothType type, ESpecies species, const XLibraryList *libraries)
{
	ClothingInfo *info = 0;
	bool isFlat;
	LinezCache cache;
	try {
		if (cache.SetupCache(file, c_SpeciesRandSeed[species], libraries, 0) == eNoError) {
			isFlat = true;
			if (cache.SetFilePosition("[Flat Clothing]")) {
				isFlat = true;
				info = new FlatClothingInfo;
			}
			if (cache.SetFilePosition("[Add Clothing]")) {
				isFlat = false;
				info = new AddClothingInfo;
			}
			if (!info)
				return false;
			strcpy(info->m_44, file);
			if (library)
				strcpy(info->m_04, library);
			while (info->Parse(cache, libraries))
				if (!type || info->GetClothType() == type)
				{
					ClothingInfo *copy = isFlat ? (ClothingInfo *)new FlatClothingInfo(*(FlatClothingInfo *)info) : (ClothingInfo *)new AddClothingInfo(*(AddClothingInfo *)info);
					list.AppendAllocate() = copy;
				}
		}
	}
	catch (...) {
		SafeDelete(info);
		list.DeletePointers();
		list.SetNull();
		throw;
	}
	SafeDelete(info);
	return list.GetSize() > 0;
}

ClothingInfo *ClothingInfo::InitFromFile(const char *file, const char *library, EClothType type, ESpecies species,
	const XLibraryList *libraries)
{
	ClothingInfo *info = 0;
	pfvector<ClothingInfo *, const char *> list;
	if (InitFromFile(list, file, library, type, species, libraries))
		info = list[0];
	return info;
}

bool ClothingInfo::Parse(LinezCache &cache, const XLibraryList *libraries)
{
	const char *line = cache.m_lines.GetNextLine();
	m_clothType = (EClothType)0;
	m_textures.SetNull();
	if (!line || !_stricmp(line, "end"))
		return false;
	m_clothType = GetType(line);
	Linez::ParseTexture(cache, m_textures, libraries);
	return true;
}

void ClothingInfo::PutOn(XBallz &ballz)
{
	m_cc = ballz.m_owner->m_linez->m_textures.GetSize();
	for (int i = 0; i < m_textures.GetSize(); i++)
		ballz.m_owner->m_linez->m_textures.Append(m_textures[i]);
	m_wornOn = &ballz;
	DoPutOn();
}

void ClothingInfo::TakeOff()
{
	Linez &linez = *m_wornOn->m_owner->m_linez;
	if (m_cc + m_textures.GetSize() >= linez.m_textures.GetSize())
		linez.m_textures.SetN(m_cc);
	else
		for (int i = 0; i < m_textures.GetSize(); i++)
			linez.m_textures[m_cc + i].Clear();
	DoTakeOff();
	ClearBeingWorn();
}

int ClothingInfo::CalcColorArea(int area, const Linez &linez) const
{
	int color;
	if (area >= 0) {
		color = linez.m_unusedAreas[area];
		if (color < 0)
			if (linez.m_freeAreas > 0) {
				color = linez.m_unusedAreas[area % linez.m_freeAreas];
				dprintf("####WARNING: Need to double up extra color groups!");
			}
			else {
				color = 0;
				dprintf("####WARNING: No color groups left at all!, using 0");
			}
	}
	else
		color = -1;
	return color;
}

int ClothingInfo::CalcTextureIndex(int texture) const
{
	if (texture >= 0 && m_textures[texture].m_0)
		return m_cc + texture;
	return -1;
}

// guessed name: four numbers in the files stand for other colours
inline void TrueColor(int &color)
{
	if (color == 0)
		color = 0xf4;
	else if (color == 0xff)
		color = 0xf5;
	else if (color == 8)
		color = 0xf8;
	else if (color == 9)
		color = 7;
}

bool FlatClothingInfo::Parse(LinezCache &cache, const XLibraryList *libraries)
{
	m_balls.SetNull();
	m_ec.SetNull();
	m_lines.SetNull();
	m_104.SetNull();
	if (!ClothingInfo::Parse(cache, libraries))
		return false;
	for (const char *line = cache.m_lines.GetNextLine(); line; line = cache.m_lines.GetNextLine()) {
		if (!_stricmp(line, "end"))
			break;
		myistrstream in(line);
		BallDrawInfo ball;
		in >> ball.m_ball >> commaOptional >> ball.m_color >> commaOptional >> ball.m_0c >> commaOptional >> ball.m_10 >> commaOptional
			>> ball.m_14 >> commaOptional >> ball.m_18 >> commaOptional >> ball.m_1c >> commaOptional >> ball.m_20;
		TrueColor(ball.m_color);
		TrueColor(ball.m_0c);
		ball.m_08 = ball.m_color;
		m_balls.Append(ball);
	}
	for (line = cache.m_lines.GetNextLine(); line; line = cache.m_lines.GetNextLine()) {
		if (!_stricmp(line, "end"))
			break;
		myistrstream in(line);
		int ball;
		in >> ball >> commaOptional;
		for (int i = 0; i < m_balls.GetSize(); i++)
			if (m_balls[i].m_ball == ball)
				break;
		m_balls[i].m_paint.AppendAllocate().Parse(in);
	}
	for (line = cache.m_lines.GetNextLine(); line; line = cache.m_lines.GetNextLine()) {
		if (!_stricmp(line, "end"))
			break;
		myistrstream in(line);
		LineDrawInfo spec;
		Linez::ParseALineSpec(spec, in, false, 100);
		m_lines.Append(spec);
	}
	m_balls.Trim();
	m_lines.Trim();
	for (int i = 0; i < m_balls.GetSize(); i++)
		m_balls[i].m_paint.Trim();
	return true;
}

// Guessed name and place. Proven is one inline function between DoPutOn and SetN: the first call in a function
// is refused only from inside another one.
inline void SetCount(pfvector<int, const char *> &list, int count) { list.SetN(count); }

void FlatClothingInfo::DoPutOn()
{
	Linez &linez = *m_wornOn->m_owner->m_linez;
	pfvector<int, const char *> index(linez.m_balls);
	SetCount(index, linez.m_balls);
	if (!linez.m_species) {
		dprintf("#### ERROR: can't put FlatClothing on non-petz!");
		return;
	}
	m_dc = m_balls.GetSize();
	for (int i = 0; i < m_balls.GetSize(); i++)
		index[m_balls[i].m_ball] = i + 1;
	for (i = 10; i < linez.m_addedCount; i++) {
		int n = index[linez.m_added[i].m_base] - 1;
		if (n > 0) {
			BallDrawInfo ball = m_balls[n];
			ball.m_ball = linez.m_balls + i;
			m_balls.Append(ball);
		}
	}
	m_ec = m_balls;
	for (i = 0; i < m_ec.GetSize(); i++) {
		int ball = m_balls[i].m_ball;
		m_ec[i].m_color = linez.m_color[ball];
		m_ec[i].m_08 = linez.m_ballColor[ball];
		m_ec[i].m_0c = linez.m_outlineColor[ball];
		m_ec[i].m_10 = linez.m_fuzz[ball];
		m_ec[i].m_14 = linez.m_outline[ball];
		m_ec[i].m_18 = linez.m_ballSize[ball];
		m_ec[i].m_1c = linez.m_colorArea[ball];
		m_ec[i].m_20 = linez.m_textureInfo[ball].m_texture;
		m_ec[i].m_paint = linez.m_textureInfo[ball].m_paint;
	}
	for (i = 0; i < m_balls.GetSize(); i++) {
		int ball = m_balls[i].m_ball;
		linez.m_color[ball] = m_balls[i].m_color;
		linez.m_ballColor[ball] = m_balls[i].m_08;
		linez.m_outlineColor[ball] = m_balls[i].m_0c;
		linez.m_fuzz[ball] = m_balls[i].m_10;
		linez.m_outline[ball] = m_balls[i].m_14;
		linez.m_ballSize[ball] += m_balls[i].m_18;
		linez.m_colorArea[ball] = CalcColorArea(m_balls[i].m_1c, linez);
		linez.m_textureInfo[ball].m_texture = CalcTextureIndex(m_balls[i].m_20);
		linez.m_clothing->m_covered[ball] = true;
		linez.m_textureInfo[ball].m_paint = m_balls[i].m_paint;
		for (int j = 0; j < linez.m_textureInfo[ball].m_paint.GetSize(); j++) {
			PaintBallInfo &paint = linez.m_textureInfo[ball].m_paint[j];
			paint.m_34 = CalcTextureIndex(paint.m_34);
			paint.m_48 = CalcColorArea(paint.m_48, linez);
		}
	}
	m_104.SetN(m_lines.GetSize());
	memset(m_104.m_data, 0, m_lines.GetSize() * sizeof(LinezInfo));
	for (i = 0; i < m_lines.GetSize(); i++) {
		LineDrawInfo &spec = m_lines[i];
		LinezInfo &old = m_104[i];
		spec.m_28 = -1;
		for (int j = 0; j < linez.m_lineCount; j++) {
			LinezInfo &line = linez.m_lines[j];
			if ((line.m_start == spec.m_start || line.m_start == spec.m_end) && (line.m_end == spec.m_start || line.m_end == spec.m_end)) {
				spec.m_28 = j;
				old = line;
				line = spec;
				break;
			}
		}
	}
	linez.FixupLines();
}

void FlatClothingInfo::DoTakeOff()
{
	Linez &linez = *m_wornOn->m_owner->m_linez;
	if (!linez.m_species)
		return;
	for (int i = 0; i < m_balls.GetSize(); i++) {
		int ball = m_balls[i].m_ball;
		linez.m_color[ball] = m_ec[i].m_color;
		linez.m_ballColor[ball] = m_ec[i].m_08;
		linez.m_outlineColor[ball] = m_ec[i].m_0c;
		linez.m_fuzz[ball] = m_ec[i].m_10;
		linez.m_outline[ball] = m_ec[i].m_14;
		linez.m_ballSize[ball] = m_ec[i].m_18;
		linez.m_colorArea[ball] = m_ec[i].m_1c;
		linez.m_textureInfo[ball].m_texture = m_ec[i].m_20;
		linez.m_textureInfo[ball].m_paint.Copy(m_ec[i].m_paint);
		linez.m_clothing->m_covered[ball] = false;
	}
	m_balls.SetN(m_dc);
	m_dc = -1;
	for (i = 0; i < m_lines.GetSize(); i++) {
		LineDrawInfo &line = m_lines[i];
		if (line.m_28 >= 0) {
			linez.m_lines[line.m_28] = m_104[i];
			line.m_28 = -1;
		}
	}
	linez.FixupLines();
}

int FlatClothingInfo::DoGetBaseBall() const
{
	if (m_balls.GetSize() > 0)
		return m_balls[0].m_ball;
	return 0;
}

bool FlatClothingInfo::HasThisBall(int ball) const
{
	for (int i = 0; i < m_balls.GetSize(); i++)
		if (m_balls[i].m_ball == ball)
			return true;
	return false;
}

// Works the same, does not match: see config/parked.csv
bool AddClothingInfo::Parse(LinezCache &cache, const XLibraryList *libraries)
{
	m_attach.Init();
	m_10c = -1;
	m_110 = -1;
	m_extras.SetNull();
	m_balls.SetNull();
	m_120 = -1;
	m_124 = -1;
	m_lines.SetNull();
	if (!ClothingInfo::Parse(cache, libraries))
		return false;
	myistrstream in(cache.m_lines.GetNextLine());
	in >> m_attach.m_04 >> commaOptional >> m_attach.m_08 >> commaOptional >> m_attach.m_0c >> commaOptional;
	if (!in.eof())
		in >> m_attach.m_firstBall >> commaOptional >> m_attach.m_firstLine;
	m_attach.m_clothType = m_clothType;
	for (const char *line = cache.m_lines.GetNextLine(); line && _stricmp(line, "end"); line = cache.m_lines.GetNextLine()) {
		myistrstream in(line);
		BallAdd ball;
		ball.m_base = -1;
		ball.m_offset.x = ball.m_offset.y = ball.m_offset.z = 0;
		ball.m_color = 0xf8;
		ball.m_outlineColor = -1;
		ball.m_fuzz = 0;
		ball.m_colorArea = -1;
		ball.m_outline = -1;
		ball.m_ballSize = 0;
		ball.m_bodyArea = 0;
		ball.m_group = 0;
		ball.m_texture = -1;
		ball.m_likeBall = -1;
		in >> ws;
		in.peek();
		ball.m_bodyArea = 19;
		in >> ball.m_base >> commaOptional >> ball.m_offset.x >> commaOptional >> ball.m_offset.y >> commaOptional >> ball.m_offset.z >> commaOptional
			>> ball.m_color >> commaOptional >> ball.m_outlineColor >> commaOptional >> ball.m_fuzz >> commaOptional >> ball.m_colorArea >> commaOptional
			>> ball.m_outline >> commaOptional >> ball.m_ballSize >> commaOptional >> ball.m_texture >> commaOptional;
		TrueColor(ball.m_color);
		TrueColor(ball.m_outlineColor);
		m_extras.Append(ExtraInfo());
		m_balls.Append(ball);
	}
	int i = 0;
	for (line = cache.m_lines.GetNextLine(); line && _stricmp(line, "end"); line = cache.m_lines.GetNextLine(), i++) {
		myistrstream in(line);
		LinezInfo spec;
		Linez::ParseALineSpec(spec, in, false, 100);
		m_lines.Append(spec);
	}
	if (m_attach.m_firstBall < 0)
		m_attach.m_firstBall = m_balls.GetSize();
	if (m_attach.m_firstLine < 0)
		m_attach.m_firstLine = m_lines.GetSize();
	for (line = cache.m_lines.GetNextLine(); line && _stricmp(line, "end"); line = cache.m_lines.GetNextLine()) {
		myistrstream in(line);
		in >> i >> commaOptional >> m_extras[i].m_0;
	}
	return true;
}

void AddClothingInfo::DoPutOn()
{
	pfvector<BallAdd, const char *> balls(m_balls);
	pfvector<LinezInfo, const char *> lines(m_lines);
	Linez &linez = *m_wornOn->m_owner->m_linez;
	for (int i = 0; i < balls.GetSize(); i++) {
		BallAdd &ball = balls[i];
		ExtraInfo &extra = m_extras[i];
		if (i == 0) {
			ball.m_base = abs(ball.m_base);
			if (!linez.m_species) {
				ball.m_base = 0;
				ball.m_offset.x = ball.m_offset.y = ball.m_offset.z = 0;
			}
			if (ball.m_base >= linez.m_balls) {
				BallAdd &base = linez.m_added[ball.m_base - linez.m_balls];
				ball.m_base = base.m_base;
				ball.m_offset.x += base.m_offset.x;
				ball.m_offset.y += base.m_offset.y;
				ball.m_offset.z += base.m_offset.z;
			}
		}
		else {
			BallAdd &base = balls[ball.m_base];
			ball.m_base = base.m_base;
			ball.m_offset.x += base.m_offset.x;
			ball.m_offset.y += base.m_offset.y;
			ball.m_offset.z += base.m_offset.z;
		}
		if (linez.IsAHeadBall(ball.m_base))
			ball.m_bodyArea = 20;
		if (!linez.m_species) {
			if (ColorRamps::IsInRamp(ball.m_color))
				ball.m_color = ColorRamps::BaseRampColorFromColor(ball.m_color) + 2;
			if (ColorRamps::IsInRamp(ball.m_outlineColor))
				ball.m_outlineColor = ColorRamps::BaseRampColorFromColor(ball.m_outlineColor) + 2;
		}
		ball.m_colorArea = CalcColorArea(ball.m_colorArea, linez);
		ball.m_texture = CalcTextureIndex(ball.m_texture);
		if (linez.m_species && extra.m_0 >= 0) {
			ball.m_color = linez.m_color[extra.m_0];
			ball.m_colorArea = linez.m_colorArea[extra.m_0];
		}
	}
	if (linez.m_species) {
		balls.SetN(m_attach.m_firstBall);
		lines.SetN(m_attach.m_firstLine);
	}
	m_110 = balls.GetSize();
	m_124 = lines.GetSize();
	linez.AddXtraBallz(m_attach, balls, m_10c, lines, m_120);
}

void AddClothingInfo::DoTakeOff()
{
	m_wornOn->m_owner->m_linez->RemoveXtraBallz(m_10c, m_110, m_120, m_124);
}

int AddClothingInfo::DoGetBaseBall() const
{
	if (m_balls.GetSize() > 0)
		return abs(m_balls[0].m_base);
	return 0;
}

bool AddClothingInfo::HasThisBall(int ball) const
{
	ball -= m_wornOn->m_owner->m_linez->m_balls;
	return ball >= m_10c && ball < m_10c + m_balls.GetSize();
}

void Clothing::PutOnAll(XBallz &ballz, bool quiet)
{
	bool changed = false;
	for (int i = 0; i < m_flats.GetSize(); i++)
		if (!m_flats[i].m_wornOn) {
			m_flats[i].PutOn(ballz);
			changed = true;
		}
	for (i = 0; i < m_adds.GetSize(); i++)
		if (!m_adds[i].m_wornOn) {
			m_adds[i].PutOn(ballz);
			changed = true;
		}
	if (changed && !quiet)
		ballz.ClothesAddBallzChanged();
}

XBallz *Clothing::TakeOffAll()
{
	XBallz *ballz = GetBallzWornOn();
	bool changed = false;
	for (int i = 0; i < m_flats.GetSize(); i++)
		if (m_flats[i].m_wornOn) {
			m_flats[i].TakeOff();
			changed = true;
		}
	for (i = 0; i < m_adds.GetSize(); i++)
		if (m_adds[i].m_wornOn) {
			m_adds[i].TakeOff();
			changed = true;
		}
	if (changed)
		ballz->ClothesAddBallzChanged();
	m_covered.Clear();
	return ballz;
}

Clothing &Clothing::RemoveSlot(EClothType type, XBallz *)
{
	for (int i = 0; i < m_flats.GetSize(); i++)
		if (m_flats[i].GetClothType() == type) {
			if (m_flats[i].m_wornOn)
				m_flats[i].TakeOff();
			m_flats.Remove(i);
			break;
		}
	for (i = 0; i < m_adds.GetSize(); i++)
		if (m_adds[i].GetClothType() == type) {
			if (m_adds[i].m_wornOn)
				m_adds[i].TakeOff();
			m_adds.Remove(i);
			break;
		}
	return *this;
}

void Clothing::AddTo(const ClothingInfo &info, XBallz *ballz)
{
	EClothType type = info.GetClothType();
	RemoveSlot(type, ballz);
	const FlatClothingInfo *flat = dynamic_cast<const FlatClothingInfo *>(&info);
	const AddClothingInfo *add = dynamic_cast<const AddClothingInfo *>(&info);
	if (flat) {
		m_flats.Append(*flat);
		if (ballz)
			m_flats[m_flats.GetSize() - 1].PutOn(*ballz);
	}
	else if (add) {
		pfvector<AddClothingInfo, const char *> &adds = m_adds;
		adds.Append(*add);
		if (ballz)
			adds[adds.GetSize() - 1].PutOn(*ballz);
	}
}

void Clothing::AddTo(const Clothing &other)
{
	for (int i = 0; i < other.m_flats.GetSize(); i++)
		AddTo(other.m_flats[i], 0);
	for (i = 0; i < other.m_adds.GetSize(); i++)
		AddTo(other.m_adds[i], 0);
}

XBallz *Clothing::GetBallzWornOn() const
{
	if (m_flats.GetSize() > 0)
		return m_flats[0].m_wornOn;
	if (m_adds.GetSize() > 0)
		return m_adds[0].m_wornOn;
	return 0;
}

bool Clothing::IsBeingWorn(EClothType type) const
{
	for (int i = 0; i < m_flats.GetSize(); i++)
		if (m_flats[i].GetClothType() == type)
			return true;
	for (i = 0; i < m_adds.GetSize(); i++)
		if (m_adds[i].GetClothType() == type)
			return true;
	return false;
}

Clothing::Clothing(const Clothing &other) : m_flats(other.m_flats), m_adds(other.m_adds)
{
	m_covered.Clear();
	for (int i = 0; i < m_flats.GetSize(); i++)
		m_flats[i].ClearBeingWorn();
	for (i = 0; i < m_adds.GetSize(); i++)
		m_adds[i].ClearBeingWorn();
}

Clothing::Clothing(LinezCache &cache, ESpecies species)
{
	m_covered.Clear();
	if (cache.SetFilePosition("[Flat Clothing]"))
		for (const char *line = cache.m_lines.GetNextLine(); line; line = cache.m_lines.GetNextLine()) {
			FlatClothingInfo info;
			EClothType type;
			if (info.InitFromLnz(line, species, type))
				AddTo(info, 0);
			else if (type > 0)
				RemoveSlot(type, 0);
		}
	if (cache.SetFilePosition("[Add Clothing]"))
		for (const char *line = cache.m_lines.GetNextLine(); line; line = cache.m_lines.GetNextLine()) {
			AddClothingInfo info;
			EClothType type;
			if (info.InitFromLnz(line, species, type))
				AddTo(info, 0);
			else if (type > 0)
				RemoveSlot(type, 0);
		}
}

void Clothing::GetClothesSpecs(pfvector<ClothingSpec, const char *> &list)
{
	list.SetN(m_flats.GetSize() + m_adds.GetSize());
	int n;
	int i;
	for (n = i = 0; i < m_flats.GetSize(); i++, n++)
		list[n] = m_flats[i];
	for (i = 0; i < m_adds.GetSize(); i++, n++)
		list[n] = m_adds[i];
}

bool Clothing::LoadClothingSpec(const ClothingSpec &spec, ESpecies species)
{
	bool ok = true;
	ClothingInfo *info = 0;
	XLibraryList *libraries = ClothingInfo::OpenToyDLL(spec.m_04);
	if (libraries)
		info = ClothingInfo::InitFromFile(spec.m_44, spec.m_04, spec.m_clothType, species, libraries);
	if (info)
		AddTo(*info, 0);
	else
		ok = false;
	SafeDelete(libraries);
	SafeDelete(info);
	return ok;
}

bool Clothing::LoadClothingSpec(const pfarray<ClothingSpec, 17> &specs, ESpecies species)
{
	bool ok = true;
	m_flats.SetNull();
	m_adds.SetNull();
	for (int i = 1; i < 17; i++)
		if (specs[i].m_04[0] && specs[i].m_44[0])
			if (!LoadClothingSpec(specs[i], species)) {
				dprintf("#### ERROR: failed to open %s", specs[i].m_04);
				ok = false;
			}
	return ok;
}

void Clothing::StreamOut(ostream &out) const
{
	if (m_flats.GetSize() > 0) {
		out << "[Flat Clothing]" << endl;
		for (int i = 0; i < m_flats.GetSize(); i++) {
			out << ClothingInfo::GetTypeName(m_flats[i].GetClothType());
			out << " \"" << m_flats[i].m_04 << "\" \"" << m_flats[i].m_44 << '"' << endl;
		}
	}
	if (m_adds.GetSize() > 0) {
		out << "[Add Clothing]" << endl;
		for (int i = 0; i < m_adds.GetSize(); i++) {
			out << ClothingInfo::GetTypeName(m_adds[i].GetClothType());
			out << " \"" << m_adds[i].m_04 << "\" \"" << m_adds[i].m_44 << '"' << endl;
		}
	}
}

void Clothing::SaveClothingSpec(pfarray<ClothingSpec, 17> &specs) const
{
	specs.SetNull();
	for (int i = 0; i < m_flats.GetSize(); i++) {
		EClothType type = m_flats[i].GetClothType();
		specs[type] = m_flats[i];
	}
	for (i = 0; i < m_adds.GetSize(); i++) {
		EClothType type = m_adds[i].GetClothType();
		specs[type] = m_adds[i];
	}
}

XTPoint<int> Clothing::PrepareForClothingEvent(ScriptSprite &sprite)
{
	XTPoint<int> p;
	sprite.m_ballz->GetBallOffset(&p, &sprite.m_ballState, sprite.GetDrawRect(), sprite.GetGlueBall(-1));
	return p;
}

void Clothing::FixupAfterClothingEvent(ScriptSprite &sprite, const XTPoint<int> &before)
{
	sprite.m_ballz->ClothesAddBallzChanged();
	XTPoint<int> after = PrepareForClothingEvent(sprite);
	XTRect<int, long> rect = sprite.GetDrawRect();
	rect += before - after;
	sprite.SetDrawRect(rect);
}

bool Clothing::PutOnNearestEmptySlot(ScriptSprite &sprite, const pfvector<ClothingInfo *, const char *> &list, const XTPoint<int> &at)
{
	ClothingInfo *best = 0;
	long bestDistance = INT_MAX;
	XBallz *ballz = sprite.m_ballz;
	const XTRect<int, long> &rect = sprite.GetDrawRect();
	for (int i = 0; i < list.GetSize(); i++)
		if (list[i] && !IsBeingWorn(list[i]->GetClothType())) {
			int ball = list[i]->DoGetBaseBall();
			long distance = ballz->HitTestDistance(ball, rect, sprite.m_nextBallState, at);
			if (!best || distance < bestDistance) {
				bestDistance = distance;
				best = list[i];
			}
		}
	if (!best)
		return false;
	XTPoint<int> before = PrepareForClothingEvent(sprite);
	AddTo(*best, ballz);
	FixupAfterClothingEvent(sprite, before);
	return true;
}

bool Clothing::RemoveItemFromPet(ScriptSprite &sprite, int ball, ClothingSpec &spec)
{
	XBallz *ballz = sprite.m_ballz;
	spec.Clear();
	if (!GetBallzWornOn())
		return false;
	Linez &linez = *ballz->m_owner->m_linez;
	int area = linez.m_bodyAreas[ball];
	if (area != 19 && area != 20 && !(linez.m_clothing && linez.m_clothing->m_covered[ball]))
		return false;
	if (area != 20 && area != 19) {
		for (int i = m_flats.GetSize() - 1; i >= 0; i--)
			if (m_flats[i].HasThisBall(ball)) {
				XTPoint<int> before = PrepareForClothingEvent(sprite);
				m_flats[i].TakeOff();
				spec = m_flats[i];
				m_flats.Remove(i);
				FixupAfterClothingEvent(sprite, before);
				return true;
			}
	}
	else {
		for (int i = m_adds.GetSize() - 1; i >= 0; i--)
			if (m_adds[i].HasThisBall(ball)) {
				XTPoint<int> before = PrepareForClothingEvent(sprite);
				m_adds[i].TakeOff();
				spec = m_adds[i];
				m_adds.Remove(i);
				FixupAfterClothingEvent(sprite, before);
				return true;
			}
	}
	return false;
}

// guessed: that these are functions
inline XTVector3<int, long> Between(const XTVector3<int, long> &a, const XTVector3<int, long> &b, int percent)
{
	return XTVector3<int, long>(a.x + (b.x - a.x) * percent / 100, a.y + (b.y - a.y) * percent / 100, a.z + (b.z - a.z) * percent / 100);
}
inline double Between(double a, double b, int percent) { return a + (b - a) * percent * 0.01; }

inline istream &operator>>(istream &in, ClothingAdjustment::CAPoint &p)
{
	in >> p.m_offset >> commaOptional >> p.m_scale;
	p.m_isSet = true;
	return in;
}
ClothingAdjustment::ClothingAdjustment(LinezCache &cache)
{
	for (const char *line = cache.m_lines.GetNextLine(); line; line = cache.m_lines.GetNextLine()) {
		myistrstream in(line);
		char name[256];
		in >> ws >> name >> commaOptional;
		CAPoint &point = m_points[ClothingInfo::GetType(name)];
		in >> point;
	}
}

void ClothingAdjustment::StreamOut(ostream &out) const
{
	out << "[Adjust Clothing]" << endl;
	for (int i = 0; i < 17; i++)
		if (m_points[i].m_isSet)
			out << ClothingInfo::GetTypeName((EClothType)i) << " " << m_points[i].m_offset << " " << m_points[i].m_scale << endl;
}

void ClothingAdjustment::Average(const ClothingAdjustment &a, const ClothingAdjustment &b, int percent)
{
	for (int i = 0; i < 17; i++)
		if (m_points[i].m_isSet) {
			m_points[i].m_offset = Between(a.m_points[i].m_offset, b.m_points[i].m_offset, percent);
			m_points[i].m_scale = Between(a.m_points[i].m_scale, b.m_points[i].m_scale, percent);
		}
}
