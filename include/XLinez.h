// The description of a pet's looks. Names of the classes and functions true, of fields and parameters guessed.
// Functions from the map (tools/make_header.py), home is object 49; of the fields only those used so far.
#ifndef XLINEZ_H
#define XLINEZ_H

#include "BallState.h"
#include "PfVector.h"
#include "TextureInfo.h"
#include "XBallz.h"
#include "XRefCount.h"
#include "XSpeciesInfo.h"
#include "XTexture.h"

enum EClothType;	// true name; 1 to 16 stand in ClothingInfo::s_ClothType, 17: unknown
class Clothing;
class ClothingAdjustment;
class LinezCache;
class ostrstream;
class XFurInfo;
class XLibraryList;

class TextureLookup {
public:
	TextureLookup(XTexture *texture = 0) { m_0 = texture; }
	~TextureLookup() { Clear(); }
	void Clear() { SafeDelete(m_0); }
	TextureLookup &operator=(const TextureLookup &other)
	{
		Clear();
		m_0 = other.m_0 ? new XTexture(*other.m_0) : 0;
		return *this;
	}
	// guessed: the same picture; by XSex::GetMyTextureIndexByTextureIndex
	bool operator==(const TextureLookup &o) const { return m_0 == o.m_0 || (m_0 && o.m_0 && m_0->IsSame(*o.m_0)); }

	XTexture *m_0;
};

struct LinezInfo {			// a line; the first eight as they stand in [Linez]
	int m_start, m_end;		// the two balls
	int m_fuzz;			// 0x08
	int m_startThickness;		// 0x0c  in percent
	int m_endThickness;		// 0x10
	int m_color;			// 0x14
	int m_leftColor, m_rightColor;	// 0x18, 0x1c
	int m_20;
	bool m_24;
};

class BallAttachInfo {
public:
	BallAttachInfo() { Init(); }
	void Init()
	{
		m_clothType = (EClothType)0;
		m_04 = 0x100;
		m_08 = 0x100;
		m_0c = 0;
		m_firstBall = -1;
		m_firstLine = -1;
	}

	EClothType m_clothType;
	int m_04, m_08, m_0c;
	int m_firstBall, m_firstLine;	// 0x10, 0x14
};

// guessed names
inline XTVector3<int, long> &operator+=(XTVector3<int, long> &a, const XTVector3<int, long> &v)
{
	a.x += v.x;
	a.y += v.y;
	a.z += v.z;
	return a;
}
template <class T> inline void SetNull(XTVector3<T, long> &a) { a.x = a.y = a.z = 0; }

typedef XTVector3<long, long> MoveOffset;	// guessed; long and not int as in BallAdd: proven by ReallyLoadLinezFile, which reads it by >> for long

struct BallAdd {			// a ball that is added to those of a pet
	BallAdd() {}		// proven by SetN: an empty constructor costs the inliner something
	void SetDefaults()	// guessed name
	{
		m_base = -1;
		SetNull(m_offset);
		m_color = 0xf8;
		m_outlineColor = -1;
		m_fuzz = 0;
		m_colorArea = -1;
		m_outline = -1;
		m_ballSize = 0;
		m_bodyArea = 0;
		m_group = 0;
		m_texture = -1;
		m_likeBall = -1;
	}

	int m_base;			// the ball it hangs on
	XTVector3<int, long> m_offset;	// 0x04  written as one thing by Linez::StreamOut
	int m_color;			// 0x10
	int m_outlineColor;		// 0x14
	int m_fuzz;			// 0x18
	int m_colorArea;		// 0x1c
	int m_outline;			// 0x20
	int m_ballSize;			// 0x24
	int m_bodyArea;			// 0x28  an EBodyArea
	int m_group;			// 0x2c  its size can be changed with that of the others of the group
	int m_texture;
	int m_likeBall;			// 0x34  the ball whose changes of size it follows, -1: none
};

// Which number of an added ball a list changes. Names true.
struct BallAddRef {
	virtual int &operator()(BallAdd &ball) const = 0;
};

struct BallAddRef_outlineColor : public BallAddRef {
	virtual int &operator()(BallAdd &ball) const { return ball.m_outlineColor; }
};

struct BallAddRef_fuzz : public BallAddRef {
	virtual int &operator()(BallAdd &ball) const { return ball.m_fuzz; }
};

struct BallAddRef_ballSize : public BallAddRef {
	virtual int &operator()(BallAdd &ball) const { return ball.m_ballSize; }
};

struct BallMove {			// a ball that stands elsewhere
	int m_ball;
	MoveOffset m_offset;	// 0x04
	int m_relativeTo;		// 0x10  the ball in whose directions
};

struct BallProject {			// a ball that is pushed out or in
	int m_base, m_ball;
	int m_percent;		// 0x08  of the distance to m_base
};

struct WhiskerInfo {
	int m_start, m_end;		// the two balls
	int m_8;
};

class LinezLookup {			// the lines that end at a ball
public:
	void Init() { m_count = 0; m_24 = false; m_25 = false; }	// guessed name

	int m_count;
	unsigned char m_lines[32];
	bool m_24;			// one of the lines has m_24
	bool m_25;			// no line ends here
};

template <int N> class TReverseIndex {	// the balls that hang on a ball
public:
	void Append(int ball) { m_balls[m_count++] = ball; }

	int m_count;
	unsigned char m_balls[N];
};

class EyelidInfo {
public:
	void Init(LinezCache &cache);
	int GetArea() const { return m_area; }
	int GetColor() const { return m_color; }
	void SetColor(int color) { m_color = color < 0 ? m_color2 : color; }	// guessed
	void Restore() { m_color = m_color2; }	// guessed
	void SetDefaults() { m_area = -1; m_color = m_color2 = 0xf4; }

	int m_color, m_color2;
	int m_area;
};

class Linez : public XSpeciesInfo {	// true size 123,508
public:
	// a section of the .lnz file with one number, and where it is kept: to read it out, and to set it
	struct SOneInt {
		const char *m_tag;
		const int *m_value;
	};
	struct SOneIntSet {
		SOneIntSet &operator=(const SOneInt &other)
		{
			m_tag = other.m_tag;
			m_value = (int *)other.m_value;
			return *this;
		}

		const char *m_tag;
		int *m_value;
	};
	struct SOneStr {
		const char *m_tag;
		const char *m_text;
		int m_size;
		bool m_c;
	};
	struct SOneStrSet {
		SOneStrSet &operator=(const SOneStr &other)
		{
			m_tag = other.m_tag;
			m_text = (char *)other.m_text;
			m_size = other.m_size;
			m_c = other.m_c;
			return *this;
		}

		const char *m_tag;
		char *m_text;
		int m_size;
		bool m_c;
	};
	struct STwoInt {
		const char *m_tag;
		const int *m_first, *m_second;
	};
	struct STwoIntSet {
		STwoIntSet &operator=(const STwoInt &other)
		{
			m_tag = other.m_tag;
			m_first = (int *)other.m_first;
			m_second = (int *)other.m_second;
			return *this;
		}

		const char *m_tag;
		int *m_first, *m_second;
	};

	Linez(const XLibraryList * = 0);
	virtual ~Linez();
	virtual bool IsBallPartOf(int, ETrait) const;
	const char *GetFileName() const;
	unsigned int GetRandSeed() const;
	char *GetKittenLnzFileName(char *) const;
	Linez &SetExtraFuzz(int, int);
	Linez &ClearExtraFuzz();
	static void ParseTexture(LinezCache &, pfvector<TextureLookup, const char *> &, const XLibraryList *);
	void ClearTextures();
	void CopyTextures(const Linez &);
	void ClearTextureInfo();
	void CopyTextureInfo(const Linez &);
	void CleanupTextureInfo();
	const BallMove *GetBallMove(int, int) const;
	void SetBodyAreaDefaults();
	void FixupBodyAreas();
	void SetValid();
	void SetBallInfoDefaults();
	Linez &SetDefaults();
	Linez &SetDefaultsAndClear();
	bool GetOneIntVal(int, SOneInt &) const;
	bool GetOneIntVal(int, SOneIntSet &) const;
	bool GetOneStrVal(int, SOneStr &) const;
	bool GetOneStrVal(int, SOneStrSet &) const;
	bool GetTwoIntVal(int, STwoInt &) const;
	bool GetTwoIntVal(int, STwoIntSet &) const;
	bool GetTwoIntOneLineVal(int, STwoInt &) const;
	bool GetTwoIntOneLineVal(int, STwoIntSet &) const;
	void MakeCachedByteStream();
	void StreamInCache(istream &);
	void StreamInCache(const Linez &);
	void StreamOutCache(ostream &);
	void StreamOut(ostream &) const;
	void LoadLinezFile(const char *, XBallz *, unsigned int);
	bool LoadSexLinezFileIfExists(const char *, unsigned int, XBallz *);
	void LoadSexLinezFile(const char *, unsigned int, XBallz *);
	void ReallyLoadLinezFile(const char *, unsigned int, XBallz *, LinezCache &);
	void FixupAddBalls(const BallAttachInfo &, const pfvector<BallAdd, const char *> &, int);
	void AddXtraBallz(const BallAttachInfo &, const pfvector<BallAdd, const char *> &, int &, const pfvector<LinezInfo, const char *> &, int &);
	void RemoveXtraBallz(int, int, int, int);
	void InitAddedBallz(int, int);
	void InitAddedBallz();
	void CalcUnusedColorAreas();
	static void ParseALineSpec(LinezInfo &, istream &, bool, int);
	void AddLineSpec(int);
	void FixupLines();
	void DoGenOverride(const char *, LinezCache &, pfarray<int, 512> &, const BallAddRef &);
	int LoadVariableBallList(const char *, pfarray<bool, 512> &, LinezCache &);
	Linez &Copy(const Linez &, bool);
	Linez &operator=(const Linez &other) { return Copy(other, true); }	// proven by the vector of them in XPhenotype.cpp
	void Average(const Linez &, const Linez &, int);
	void AverageTextureInfo(const pfarray<TextureInfo, 512> &, const pfarray<TextureInfo, 512> &, int);
	void AverageFatList(const Linez &, const Linez &, int);
	void AverageBallMoveList(const pfarray<BallMove, 512> &, int, const pfarray<BallMove, 512> &, int, int);
	void AverageBallAddedList(const Linez &, const Linez &, int);
	void AverageBallProjectList(const pfarray<BallProject, 512> &, int, const pfarray<BallProject, 512> &, int, int);

	// guessed names
	void SetBallzData(XBallzDataBase *data) { m_ballzData = data; }	// proven call, by the constructor
	const PaintBallInfo &GetPaintBall(int ball, int paintBall) const { return m_textureInfo[ball].m_paint[paintBall]; }	// guessed name
	int GetBallTexture(int ball) const { return m_textureInfo[ball].m_texture; }
	int GetBallColor(int ball) const { return ball < m_balls ? m_color[ball] : m_added[ball - m_balls].m_color; }
	void DeleteByteStream();
	XLibraryList *GetLibraries() const { return m_libraries; }
	void CopyLibraries(const XLibraryList *libraries) { m_libraries = libraries ? libraries->Clone() : 0; }
	const TextureLookup *GetTexture(int ball) const
	{
		return ball < 0 || m_textureInfo[ball].m_texture < 0 ? 0 : &m_textures[m_textureInfo[ball].m_texture];
	}
	void SetLibraries(const XLibraryList *libraries)
	{
		SafeDelete(m_libraries);
		CopyLibraries(libraries);
	}
	const TextureLookup *GetFirstTexture() const { return m_textures.GetSize() > 0 ? &m_textures[0] : 0; }	// guessed
	int GetOtherBall(int ball, int i) const;	// the ball at the other end of the i-th line of this one

	LinezCache *m_cache;		// 0x8b0
	ostrstream *m_stream;		// 0x8b4  what StreamOut would write
	XLibraryList *m_libraries;	// 0x8b8  a copy of its own
	XTRefCountSmartPtr<XBallzDataBase *> m_ballzData;	// 0x8bc
	pfvector<TextureLookup, const char *> m_textures;	// 0x8cc
	int m_ownTextures;		// 0x8d8  so many of them are written out
	pfarray<TextureInfo, 512> m_textureInfo;	// 0x8dc
	BallState m_ballState;		// 0x30dc  [Head Shot]
	ClothingAdjustment *m_adjustment;	// 0x3210
	XFurInfo *m_furInfo;		// 0x3214
	Clothing *m_clothing;		// 0x3218
	int m_321c;			// not known
	int m_drawLinezBeforeBallz;	// 0x3220
	int m_circleRenderMode;		// 0x3224
	int m_lineRenderMode;		// 0x3228
	int m_defaultGlueBall;		// 0x322c
	int m_zShadeSlope;		// 0x3230
	int m_forceToFemale;		// 0x3234
	int m_forceToMale;		// 0x3238
	int m_drawSmallBalls;		// 0x323c
	char m_sounds[0x104];		// 0x3240
	char m_breedName[0x64];		// 0x3344
	char m_littleOne[0x104];	// 0x33a8  the .lnz file of the young
	char m_additionalFrames[0x104];	// 0x34ac
	int m_headRotationMin, m_headRotationMax;	// 0x35b0
	int m_headTiltMin, m_headTiltMax;	// 0x35b8
	EyelidInfo m_eyelid;		// 0x35c0
	pfarray<bool, 512> m_omitted;	// 0x35cc
	int m_lineCount;		// 0x37cc
	int m_37d0;
	pfarray<LinezInfo, 512> m_lines;	// 0x37d4
	pfarray<LinezLookup, 512> m_linesOfBall;	// 0x87d4
	pfarray<int, 512> m_color;	// 0xd7d4
	pfarray<int, 512> m_ballColor;	// 0xdfd4
	pfarray<int, 512> m_outlineColor;	// 0xe7d4
	pfarray<int, 512> m_outline;	// 0xefd4  the kind
	pfarray<int, 512> m_colorArea;	// 0xf7d4
	int m_freeAreas;		// 0xffd4
	int m_unusedAreas[15];		// 0xffd8
	pfarray<WhiskerInfo, 16> m_whiskers;	// 0x10014
	pfarray<TReverseIndex<8>, 512> m_ballsOfBall;	// 0x100d4
	int m_118d4;			// not known
	int m_bodyExtension;		// 0x118d8
	int m_faceExtension;		// 0x118dc
	int m_earExtension;		// 0x118e0
	int m_legExtension1, m_legExtension2;	// 0x118e4
	int m_headEnlargement1, m_headEnlargement2;	// 0x118ec
	int m_feetEnlargement1, m_feetEnlargement2;	// 0x118f4
	int m_defaultScale1, m_defaultScale2;	// 0x118fc
	pfarray<int, 512> m_fatPercent;	// 0x11904  [Thin/Fat]
	pfarray<int, 512> m_fatAdd;	// 0x12104
	int m_moveCount;		// 0x12904
	pfarray<BallMove, 512> m_moves;	// 0x12908
	bool m_15108;
	int m_1510c;
	pfarray<BallAdd, 445> m_added;	// 0x15110  proven by AddClothingInfo::DoPutOn; 445: what fits, 512 less 67
	bool m_1b268;
	int m_projectCount;		// 0x1b26c
	pfarray<BallProject, 512> m_projects;	// 0x1b270
	pfarray<int, 512> m_fuzz;	// 0x1ca70
	pfarray<int, 512> m_ballSize;	// 0x1d270
	pfarray<int, 512> m_extraFuzz;	// 0x1da70
	int m_1e270;			// not known
};

#endif
