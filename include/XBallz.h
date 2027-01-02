// The balls that a pet or a 3D toy is made of, and its frames.
// Names of functions and types true, of fields guessed; m_xxxx: its place, use not known.
#ifndef XBALLZ_H
#define XBALLZ_H

#include "PfVector.h"
#include "XPoint.h"
#include "XDLink.h"
#include "XRefCount.h"
#include "XRotation.h"
#include "BallState.h"
#include "XPointRot3_16.h"
#include "XSpeciesInfo.h"

class CircleRenderBlock;
class Clothing;
class Linez;
class PetSavedColorInfo;
class RotateParams;
class TextureLookup;
class XBallGroupMaster;
struct BallzHeader;
class XBallzDataBase;
class XDrawPort;
class XLibraryList;
class XMemory;
class XSprite;
enum EStackMode;

// Guessed name; that _fround stands in a function in place shows in XBallz::MorphAddedBallz, which calls it three times.
inline int ScaleSize(int x, double factor)
{
	double d = x * factor;
	return _fround(d);
}

struct AddOffset {		// guessed; an XTVector3 here would make XBallz's constructor call that of XRefCountSmartObject
	int &operator[](int i) { return (&x)[i]; }
	int operator[](int i) const { return (&x)[i]; }
	AddOffset &operator=(const XTVector3<int, long> &v)
	{
		memcpy(this, &v, sizeof(*this));
		return *this;
	}
	int x, y, z;
	void operator*=(double f) { x = ScaleSize(x, f); y = ScaleSize(y, f); z = ScaleSize(z, f); }
};

struct BallSizeMod {		// a change of size of one ball in a frame
	short m_ball, m_delta;
};

struct BallFrame {			// a frame as it stands in a .bdt file
	short m_bounds[6];		// 0x00  minx, miny, minz, maxx, maxy, maxz
	unsigned short m_flags;		// 0x0c  a set bit: that paw is in the air
	XPointRot3_16 m_balls[1];	// 0x0e  as many as there are balls; behind them the changes of size

	// guessed names
	const short &GetSizeModCount(int balls) const { return *(const short *)&m_balls[balls]; }
	short &GetSizeModCount(int balls) { return *(short *)&m_balls[balls]; }
	const BallSizeMod *GetSizeMods(int balls) const { return (const BallSizeMod *)(&GetSizeModCount(balls) + 1); }
	BallSizeMod *GetSizeMods(int balls) { return (BallSizeMod *)(&GetSizeModCount(balls) + 1); }
};

// A frame worked out for one BallState: turned, scaled, with the added balls.
class BallFrameEx {
public:
	BallFrameEx(unsigned int balls);
	void GetBounds(XTRect<int, long> &to) const		// guessed
	{
		to.left = m_bounds[0];
		to.top = m_bounds[1];
		to.right = m_bounds[3];
		to.bottom = m_bounds[4];
	}
	void SetNoFrame()		// guessed name, proven call
	{
		m_state.m_frame = -1;
		m_state.m_isValid = 0;
	}

	short m_bounds[6];		// 0x000  as in BallFrame
	int m_00c;			// never used
	BallState m_state;		// 0x010  what it was worked out for
	pfarray<short, 512> m_radius;	// 0x144
	pfvector<XPointRot3_16, const char *> m_balls;	// 0x544
};

class XBallzData : public XDLink {
public:
	virtual bool _AmIChild() const { return true; }
	XBallGroupMaster *GetMaster() const;	// guessed name
	// guessed name; that it is a function in place is shown by DogzExtendLegLength, which lacks one without it
	BallzHeader *GetHeader() const { return (BallzHeader *)m_header->GetPointer(); }
	int GetBallCount() const { return m_ballCount; }	// guessed name; XBallz::SetupBallzCache asks for it after operator new
	void ModifyRawBallzData(int);
	void ProjectBallz(int);
	void MoveBallz(int);
	void DoSpeciesSpecificMods(BallFrameEx *, const BallMods &);
	void _LoadData(char *const, XMemory &, unsigned int, const char *);
	void _LoadBallzHeader();
	XBallzData *_GetRealData(long, bool) const;
	bool HasFrame(long frame) const { return _GetRealData(frame, false) != 0; }	// guessed name
	BallFrame *GetRawFramePtr(long);
	void ReleaseRawFramePtr(long);
	void InitBallSize(pfarray<int, 512> &);
	void _PurgeAllBallData();
	void PurgeAllBallData();
	int GetAlignment(long);
	int CheckAlignment(long, long);
	XBallzData(XBallzDataBase *, const XLibraryList *);
	virtual ~XBallzData();
	void _ClearBallDataMemory();
	void InitBallzData(const char *, const char *, const Linez *);
	void CatzModifyRawBallzData(int);
	void CatzUpdateAlignmentList(int);
	void CatzExtendLegLength(BallFrameEx *, int, int);
	void CatzExtendLegLength(int, int, int);
	void CatzExtendBody(int, int);
	void CatzExtendFace(int, int);
	void CatzEnlargeHead(int, int);
	void CatzExtendEars(int, int);
	void CatzEnlargeFeet(int, int);
	void DogzModifyRawBallzData(int);
	void DogzUpdateAlignmentList(int);
	void DogzExtendLegLength(BallFrameEx *, int, int);
	void DogzExtendLegLength(int, int, int);
	void DogzExtendBody(int, int);
	void DogzExtendFace(int, int);
	void DogzEnlargeHead(int, int);
	void DogzExtendEars(int, int);
	void DogzEnlargeFeet(int, int);
	static XBallzDataBase * s_BallzGeneratingLast_bdtFileNotFound_Error;

	XBallzDataBase *m_owner;	// 0x00c
	XLibraryList *m_libraries;	// 0x010  a copy of its own
	char m_path[260];		// 0x014
	char m_name[32];		// 0x118  of the .bhd file and, with a number, of the .bdt files
	pfvector<int, const char *> m_groupOfFrame;	// 0x138  which .bdt file it stands in
	pfvector<int, const char *> m_alignments;	// 0x144  9998: not known yet, 9999: none
	int m_ballCount;		// 0x150
	int m_frameCount;		// 0x154
	int m_firstFrame;		// 0x158
	int m_groupCount;		// 0x15c
	int m_standFrame;		// 0x160
	XMemory *m_header;		// 0x164  the .bhd file, a BallzHeader
};

class XBallzDataBase : public XBallzData, public XRefCountSmartObject {
public:
	void FirstTimeBallMods();
	virtual ~XBallzDataBase();
	void LoadBallzHeader();
	XBallzData *LoadAdditionalFrames(const char *, const XLibraryList *);
	void DoInitBallz();
	void DoReloadLinezFile(const Linez &);
	void LoadDownloadedFrames(const char *, const XLibraryList *);
	void LoadBreedFrames(const char *);
	virtual bool _AmIChild() const { return false; }

	XBallzDataBase(const XLibraryList *libraries) : XBallzData(this, libraries), m_breedFrames(0), m_downloadedFrames(0),
		m_master(0), m_linez(0) {}

	XBallzData *m_breedFrames;	// 0x178
	XBallzData *m_downloadedFrames;	// 0x17c
	XBallGroupMaster *m_master;	// 0x180
	Linez *m_linez;			// 0x184
	pfarray<int, 512> m_ballSizes;	// 0x188
};

class PetSavedColorInfo {		// the painted pet: what is kept of it in a .pet file; fields guessed
public:
	void StreamIn(istream &);
	void StreamOut(ostream &) const;
	void ImportPetzIColor(int, const pfvector<int, const char *> &);

	bool m_isSet;
	bool m_isChanged;		// 0x01  false: only the paint is taken off
	int m_eyelidColor;		// 0x04
	pfarray<bool, 512> m_textureChanged;	// 0x08
	pfarray<int, 15> m_areaColor;	// 0x208
	pfarray<int, 512> m_color;	// 0x244
};

class XBallz : public XBallzDataBase {
public:
	XBallz(const XLibraryList *);
	virtual ~XBallz();
	void InitBallz(const char *, const Linez *, const char *);
	void InitAddedBallz();
	void LoadTextures(bool);
	void SetupBallzCache();
	void ReloadLinezFile(const Linez &);
	void ClothesAddBallzChanged();
	void InvalidateCache();
	void MorphAddedBallz(int, unsigned int, bool);
	int GetBallSize(const BallState *, int);
	void SetStackedSprite(BallState &, XSprite *, EStackMode, int);
	void EndStackedSprite(BallState &);
	void GetCenterOffset(BallState *, BallState *, XTPoint<int> *);
	void MoveFrameRect(XTRect<int, long> *, BallState *, BallState *);
	void MoveFrameRectBall(XTRect<int, long> *, BallState *, BallState *, int);
	bool AreRawFramesEquivalent(int, int, int);
	const BallFrameEx *GetBallOffset(XTPoint<int> *, BallState *, const XTRect<int, long> &, int);
	XTPoint<int> GetBallPoint(BallState *, const XTRect<int, long> &, int);
	void CenterFrameOnBall(XTRect<int, long> *, BallState *, const XTPoint<int> *);
	XTVector3<int, long> GetRawOffset(int, int, int);
	const BallFrame *GenerateBlendFrame(const BallFrame *, const BallState *);
	const BallFrame *GenerateDiffFrame(const BallFrame *, int, int, bool);
	static void sRotatePoint(XTVector3<long, long> &, int, int, int, int);
	void DoHeadRotation(XTVector3<long, long> &, const HeadTrackParams &, const XPointRot3_16 *) const;
	int CalcAfterTilt(int, const XPointRot3_16 *);
	void RotateBallPoint(XTVector3<long, long> &, const BallState &, int, const XPointRot3_16 &) const;
	const BallFrameEx *GetCartesianCoordinates(BallState *);
	void SetFatness(int, bool);
	void ShowOrHideBall(int, bool);
	void DoDynamicBallSizeMods(const BallState *, const BallFrame *, pfarray<short, 512> &);
	void SetIndivBallIndex(int, int);
	void SetIndivBallColor(int, int);
	void SetGroupIndex(int, int);
	void SetGroupColor(int, int);
	void SetGroupBallIndex(int, int);
	void SetGroupBallColor(int, int);
	void RestoreBallzColor();
	void _loadColorInfo(const PetSavedColorInfo &);
	void SaveChangedColors(PetSavedColorInfo &);
	void LoadChangedColors(const PetSavedColorInfo &);
	int HitTest(const XTRect<int, long> &, BallState &, const XTPoint<int> &);
	int HitTestForClothes(const XTRect<int, long> &, BallState &, const XTPoint<int> &, int);
	long HitTestDistance(int, const XTRect<int, long> &, BallState &, const XTPoint<int> &);
	int HitColorGroupTest(const XTRect<int, long> &, BallState &, const XTPoint<int> &);
	void ZOrder(const BallFrameEx *, int);
	void SetBallTextureInfo(CircleRenderBlock &, const BallState &, const pfvector<XPointRot3_16, char const *> &, int);
	void DrawPaintBallz(XDrawPort &, int, const CircleRenderBlock &, const BallState &, const pfvector<XPointRot3_16, char const *> &);
	static void sRotatePoint(XTVector3<long, long> &p, const RotateParams &r) { sRotatePoint(p, r.m_angle, r.m_roll, r.m_tilt, r.m_afterTilt); }
	static void sRotatePoint(XTVector3<long, long> &p, const XPointRot3_16 &r) { sRotatePoint(p, r.m_turn[1], r.m_turn[2], r.m_turn[0], 0); }	// guessed
	void DrawAllLines(XDrawPort *, const BallState *, const BallFrameEx *, pfarray<bool, 512> &, int, const XTPoint<int> &);
	void DrawAllWhiskers(XDrawPort *, const BallState &, const BallFrameEx *, int, const XTPoint<int> &);
	int GetZDepthBall(BallState *, int);
	void Clip(BallState &, const XTRect<int, long> &, XDrawPort &, XDrawPort &) const;
	void DisplayBallzFrame(XDrawPort *, const XTRect<int, long> *, BallState *);
	static long CalcHalfWidth(int, long, bool);
	long GetHalfWidth(const BallState *state, long size) const;	// guessed
	void GetHeadRectBounds(const XTRect<int, long> *, XTRect<int, long> *, BallState *);
	void CalcEyeDir(XTVector3<long, long> &, const BallState &, const pfvector<XPointRot3_16, char const *> &);
	void DrawEyeball(XDrawPort *, const BallFrameEx *, const BallState *, int, const CircleRenderBlock &, int, const XTPoint<int> &);
	void DoDrawLine(XDrawPort *, const BallState *, const BallFrameEx *, int, const XTPoint<int> &);
	void *Snapshot(const BallState *, const XTRect<int, long> *, const XTRect<int, long> *, int, XSprite *, XSprite *);

	// guessed names
	bool IsShown(int ball) const { return ball < m_ballCount || m_addActive[ball - m_ballCount] > 0; }
	bool IsAHeadBall(int ball) const;
	Clothing *GetClothing() const;
	void UsePlainTexture(int ball);
	void GetBallRotation(XIntRotation &out, const BallState &state, int ball, const XPointRot3_16 &turn) const;
	void CopyToWorkFrame(const BallFrame *frame);

	struct PaintCache {		// guessed name: how a ball stood when its spots were last worked out
		void Clear() { m_step.Set(0, 0); m_scroll.Set(0, 0); m_rotation.SetToIdentity(); }
		XTPoint<int> m_step;		// 0x00  by how much the texture moved since the picture before
		XTPoint<int> m_scroll;		// 0x08  and altogether
		XIntRotation m_rotation;	// 0x10
	};
	void SetAfterTilt(int tilt)	// guessed name, proven by the calls that the compiler left in the constructor
	{
		m_afterTilt = tilt;
		double scale = 1.0 / sin(abs(m_afterTilt) * M_RAD_PER_ANG);
		m_9a1c = _fround(scale);
	}
	struct AddGroupMask {		// guessed name: which groups of added balls are to be seen
		AddGroupMask() {}
		void Clear()
		{
			m_bits[0] = 0;
			m_bits[1] = 0;
		}
		void SetAll()
		{
			m_bits[0] = -1;
			m_bits[1] = -1;
		}
		void Set(unsigned int i)
		{
			if (i < 32)
				m_bits[0] |= 1 << i;
			else
				m_bits[1] |= 1 << (i - 32);
		}
		bool operator!=(const AddGroupMask &other) const { return m_bits[0] != other.m_bits[0] || m_bits[1] != other.m_bits[1]; }
		int m_bits[2];
	};

	pfarray<int, 16> m_morph;	// 0x0988  size of each group of added balls in percent, -1: it does not exist
	bool m_09c8;			// ?  true: no lines are drawn
	pfarray<int, 445> m_addActive;	// 0x09cc  the size of its group, for each added ball
	int m_addCount;			// 0x10c0  so many of the added balls have to be looked at
	AddGroupMask m_addGroups;	// 0x10c4
	pfarray<BallFrameEx *, 4> m_frames;	// 0x10cc  the last ones worked out
	pfvector<TextureLookup, const char *> m_textures;	// 0x10dc  as in Linez, or those of the clothes
	pfarray<PaintCache, 512> m_paintCache;	// 0x10e8
	bool m_isZOrderNew;		// 0x78e8  the balls are to be sorted from the start
	pfarray<bool, 512> m_textureChanged;	// 0x78e9  ?
	pfarray<int, 15> m_areaColor;	// 0x7aec  ?
	int m_lastFrame;		// 0x7b28  in m_frames: the one found last
	int m_nextFrame;		// 0x7b2c  the one written last
	XMemory *m_workMemory;		// 0x7b30
	BallFrame *m_workFrame;		// 0x7b34  a frame mixed from others
	pfarray<AddOffset, 445> m_addOffset;	// 0x7b38  of the added balls, scaled
	pfarray<bool, 512> m_isDrawn;	// 0x9014  in the picture being made
	int m_fatness;			// 0x9214  0 to 100
	pfarray<int, 512> m_fatDelta;	// 0x9218  what it adds to each ball
	int m_afterTilt;		// 0x9a18
	long m_9a1c;			// 1 / sin of that
	int m_zOrder[512];		// 0x9a20  numbers of the balls, in the order they are drawn
	int m_zShade[512];		// 0xa220  added to the colour, -6 to 6
	int m_depth[512];		// 0xaa20  how far a ball lay behind the middle when m_zShade was worked out
};

inline XBallGroupMaster *XBallzData::GetMaster() const { return m_owner->m_master; }

// Only the frames, without a Linez.
class XBallzQuick : public XBallzDataBase {
public:
	int GetStandFrame() const { return m_standFrame >= 0 ? m_firstFrame + m_standFrame : -1; }	// guessed name
	XBallzQuick(const XBallzDataBase &);
	BallFrame *GetRawStandFrame();
};

#endif
