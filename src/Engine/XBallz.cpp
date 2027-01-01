// The balls of the pets and 3D toys: the frames of the .bdt files, how they are turned and scaled, and how they are drawn.
#include "PetzCommon.h"
#include "XBallz.h"
#include "XLinez.h"
#include "Clothing.h"
#include "XSprite.h"
#include "XTColorRamps.h"
#include "ShlGlobals.h"

// The version of the .bhd and the .bdt files.
#define BALLZ_VERSION 15
#define BALLZ_COPYRIGHT "PFM_[V4.015] (c) 1999 The Learning Company Properties, Inc. (Hi Mom, indeed!)"

class XBallGroupMaster;

// The frames of one .bdt file. All that are in memory hang in a ring, the one used last in front.
class XBallGroup : public XMemory, public XDLink {
public:
	XBallGroup(XBallGroupMaster *master, const XLibraryList *libraries) : XMemory(libraries), m_master(master) {}
	virtual ~XBallGroup();
	virtual void Detach();
	virtual void AttachTo(XDLink &other);
	virtual void XAllocate(long size, unsigned int flags);
	virtual void FreeMyMemory();
	void Add();

	// guessed names
	bool IsLoaded() const { return m_handle != 0; }
	bool IsLocked() const { return m_locks > 0; }
	XBallGroup *GetPreviousGroup() const { return static_cast<XBallGroup *>(XDLink::GetPrevious()); }

	XBallGroupMaster *m_master;	// 0x2c
};

// Keeps how much memory the frames take, and throws out those not used for longest.
class XBallGroupMaster {
public:
	XBallGroupMaster(unsigned int limit);
	~XBallGroupMaster() {}

	bool IsOverLimit() const { return m_used > m_limit; }	// guessed name

	static XBallGroupMaster *GetGlobal() { return &s_Global; }	// guessed, proven that there is a call

	static XBallGroupMaster s_Global;

	XBallGroup m_ring;		// 0x00
	int m_30;			// never used
	unsigned int m_used;		// 0x34
	unsigned int m_limit;		// 0x38
};

#pragma pack(push, 2)
struct BallzHeader {			// a .bhd file
	short m_headerSize;		// 0x000
	short m_frameHeaderSize;	// 0x002
	short m_version;		// 0x004
	short m_ballCount;		// 0x006
	int m_firstFrame;		// 0x008
	int m_frameCount;		// 0x00c
	int m_standFrame;		// 0x010
	short m_bounds[6];		// 0x014  of all frames; not read
	short m_20[3];			// not read
	short m_ballSizes[67];		// 0x026
	short m_groupCount;		// 0x0ac
	short m_groupEnd[500];		// 0x0ae  the first frame behind each .bdt file
	XBallGroup *m_groups[500];	// 0x496  zero in the file
	int m_frameOffsets[1];		// 0xc66  as many as there are frames; each within its .bdt file
};

struct BallzData {			// a .bdt file
	int m_size;
	short m_version;
	char m_copyright[0x4e];
};
#pragma pack(pop)

// Room for a frame of a dog or cat with a change of size for each ball
#define WORK_FRAME_SIZE (FIELD_OFFSET(BallFrame, m_balls) + 67 * sizeof(XPointRot3_16) + sizeof(short) + 67 * sizeof(BallSizeMod))

XBallzDataBase *XBallzData::s_BallzGeneratingLast_bdtFileNotFound_Error = 0;
XBallGroupMaster XBallGroupMaster::s_Global(0x200000);

BallState &BallState::Clear()
{
	StackedInfo *stacked = m_stacked;
	memset(this, 0, sizeof(*this));
	m_stacked = stacked;
	stacked->m_sprites.SetNull();
	stacked->m_0c = 0;
	m_stackedBall = -2;
	return *this;
}

BallState::BallState() : m_stacked(0)
{
	m_stacked = new StackedInfo;
	Clear();
}

BallState::~BallState()
{
	SafeDelete(m_stacked);
}

BallState &BallState::operator=(const BallState &other)
{
	StackedInfo *stacked = m_stacked;
	memcpy(this, &other, sizeof(*this));
	m_stacked = stacked;
	*m_stacked = *other.m_stacked;
	return *this;
}

BallState::BallState(const BallState &other) : m_stacked(0)
{
	m_stacked = new StackedInfo;
	*this = other;
}

BallFrameEx::BallFrameEx(unsigned int balls) : m_balls(balls)
{
	SetNoFrame();
	m_balls.SetFull();
}

XBallGroupMaster::XBallGroupMaster(unsigned int limit) : m_ring(this, 0), m_30(0), m_used(0), m_limit(limit)
{
}

void XBallGroup::Detach()
{
	XDLink::Detach();
}

void XBallGroup::AttachTo(XDLink &other)
{
	if (!IsLinked())
		m_master->m_used += m_size;
	XDLink::AttachTo(other);
}

XBallGroup::~XBallGroup()
{
	FreeMyMemory();
	Detach();
}

void XBallGroup::XAllocate(long size, unsigned int flags)
{
	XMemory::XAllocate(size, flags);
	if (IsLinked())
		m_master->m_used += m_size;
}

void XBallGroup::FreeMyMemory()
{
	if (IsLinked())
		m_master->m_used -= m_size;
	XMemory::FreeMyMemory();
}

void XBallGroup::Add()
{
	AttachTo(*(XDLink *)&m_master->m_ring);
	if (!m_master->IsOverLimit())
		return;
	XBallGroup *group = m_master->m_ring.GetPreviousGroup();
	do {
		if (group != this && group != &m_master->m_ring) {
			if (!group->IsLocked())
				group->FreeMyMemory();
			group = group->GetPreviousGroup();
		} else
			return;
	} while (m_master->IsOverLimit());
}

void XBallzData::_LoadData(char *const file, XMemory &memory, unsigned int flags, const char *extension)
{
	sprintf(file, "%s%s%s", m_path, m_name, extension);
	memory.XLoadFromFile(file, "rb", flags, true);
}

void XBallzData::_LoadBallzHeader()
{
	char file[260] = "";
	_ClearBallDataMemory();
	try {
		m_header = new XMemory(m_libraries);
		_LoadData(file, *m_header, 0, ".bhd");
	}
	catch (ErrorType) {
		SafeDelete(m_header);
#line 309
		PETZ_THROW(XApex::theirError);
	}
	BallzHeader *header = (BallzHeader *)m_header->XLock(false, false);
	if (header->m_version != BALLZ_VERSION) {
		dprintf("###ERROR!  File %s is corrupt.  Verison number is %ld and should be %ld", file, header->m_version, BALLZ_VERSION);
		SafeStringCopy(XApex::theirErrorParamString1, file, 0x3ff);
#line 318
		PETZ_THROW(9);
	}
	if (header->m_groupCount >= 500) {
		dprintf("#### BIG 'OL ERROR:  You have %d groups -- TOO MANY", header->m_groupCount);
#line 322
		SafeStringCopy(XApex::theirErrorParamString1, file, 0x3ff); PETZ_THROW(9);
	}
	if (header->m_headerSize != 0xc66) {
		dprintf("#### ERROR: ballData->headerSize (%ld) != sizeof(*ballData) (%ld)", header->m_headerSize, sizeof(*header));
#line 330
		SafeStringCopy(XApex::theirErrorParamString1, file, 0x3ff); PETZ_THROW(9);
	}
	if (header->m_frameHeaderSize != 14) {
		dprintf("#### ERROR: ballData->BallFrameHeaderSize (%ld) != sizeof(BallFrame) (%ld)", header->m_frameHeaderSize, sizeof(BallFrame));
#line 337
		SafeStringCopy(XApex::theirErrorParamString1, file, 0x3ff); PETZ_THROW(9);
	}
	m_ballCount = header->m_ballCount;
	m_frameCount = header->m_frameCount;
	m_firstFrame = header->m_firstFrame;
	m_groupCount = header->m_groupCount;
	m_standFrame = header->m_standFrame;
	int i;
	for (i = 0; i < m_groupCount; i++)
		header->m_groups[i] = 0;
	m_groupOfFrame.SetN(m_frameCount);
	int frame;
	for (i = 0, frame = 0; i < m_groupCount; i++)
		while (frame < header->m_groupEnd[i]) {
			m_groupOfFrame[frame] = i;
			frame++;
		}
	m_alignments.SetN(m_frameCount);
	for (i = 0; i < m_frameCount; i++)
		m_alignments[i] = 9998;
	m_header->XUnlock();
}

XBallzData *XBallzData::_GetRealData(long frame, bool mustBeThere) const
{
	const XBallzData *data = this;
	do {
		if (frame >= data->m_firstFrame && frame < data->m_firstFrame + data->m_frameCount)
			return (XBallzData *)data;
		data = (const XBallzData *)data->GetNext();
	} while (data != this);
	if (mustBeThere) {
#line 387
		sprintf(XApex::theirErrorParamString1, "%ld", frame); PETZ_THROW(0x24);
	}
	return 0;
}

BallFrame *XBallzData::GetRawFramePtr(long frame)
{
	char file[260];
	XBallzData *data = _GetRealData(frame, true);
	if (data != this)
		return data->GetRawFramePtr(frame);
	frame -= m_firstFrame;
	BallzHeader *header = (BallzHeader *)m_header->XLock(false, false);
	BallzData *frames;
	int group = m_groupOfFrame[frame];
	if (!header->m_groups[group] || !(frames = (BallzData *)header->m_groups[group]->XLock(true, false))) {
		s_BallzGeneratingLast_bdtFileNotFound_Error = 0;
		try {
			char extension[32];
			if (!header->m_groups[group])
				header->m_groups[group] = new XBallGroup(GetMaster(), m_libraries);
			sprintf(extension, "%ld.bdt", group);
			_LoadData(file, *header->m_groups[group], 2, extension);
		}
		catch (ErrorType) {
			m_header->XUnlock();
			if (XApex::theirError == 6 || XApex::theirError == 14) {
				XApex::ClearError();
				dprintf("*********************************************");
				dprintf("*                                           *");
				dprintf("*     didnt find BDT file number %d         *", group);
				dprintf("*                                           *");
				dprintf("*********************************************");
				s_BallzGeneratingLast_bdtFileNotFound_Error = m_owner;
#line 447
				SafeStringCopy(XApex::theirErrorParamString1, file, 0x3ff); PETZ_THROW(7);
			}
#line 450
			PETZ_THROW(XApex::theirError);
		}
		frames = (BallzData *)header->m_groups[group]->XLock(false, false);
		if (!frames) {
#line 459
			SafeStringCopy(XApex::theirErrorParamString1, file, 0x3ff); PETZ_THROW(6);
		}
		try {
			if (frames->m_size > header->m_groups[group]->GetSize()) {
				dprintf("###ERROR:  file %s is corrupt.  Size if %ld and should be %ld", file, header->m_groups[group]->GetSize(), frames->m_size);
#line 469
				SafeStringCopy(XApex::theirErrorParamString1, file, 0x3ff); PETZ_THROW(9);
			}
			if (frames->m_version != BALLZ_VERSION) {
				dprintf("###ERROR:  file %s is corrupt.  Version number is %ld and should be %ld", file, frames->m_version, BALLZ_VERSION);
#line 474
				SafeStringCopy(XApex::theirErrorParamString1, file, 0x3ff); PETZ_THROW(10);
			}
			if (strncmp(frames->m_copyright, BALLZ_COPYRIGHT, sizeof(BALLZ_COPYRIGHT))) {
				dprintf("###ERROR:  file %s has bad copywright string", file);
#line 479
				SafeStringCopy(XApex::theirErrorParamString1, file, 0x3ff); PETZ_THROW(9);
			}
		}
		catch (ErrorType) {
			if (header->m_groups[group])
				header->m_groups[group]->XUnlock();
			delete header->m_groups[group];
			header->m_groups[group] = 0;
			m_header->XUnlock();
#line 485
			PETZ_THROW(XApex::theirError);
		}
		ModifyRawBallzData(group);
	}
	if (m_owner->m_master)
		header->m_groups[group]->Add();
	BallFrame *raw = (BallFrame *)((char *)frames + header->m_frameOffsets[frame]);
	m_header->XUnlock();
	return raw;
}

void XBallzData::ReleaseRawFramePtr(long frame)
{
	XBallzData *data = _GetRealData(frame, true);
	if (data != this) {
		data->ReleaseRawFramePtr(frame);
		return;
	}
	frame -= m_firstFrame;
	BallzHeader *header = (BallzHeader *)m_header->XLock(false, false);
	header->m_groups[m_groupOfFrame[frame]]->XUnlock();
	m_header->XUnlock();
}

void XBallzData::InitBallSize(pfarray<int, 512> &sizes)
{
	BallzHeader *header = (BallzHeader *)m_header->XLock(false, false);
	for (int i = 0; i < m_ballCount; i++)
		sizes[i] = header->m_ballSizes[i];
	m_header->XUnlock();
}

void XBallzData::_PurgeAllBallData()
{
	BallzHeader *header = (BallzHeader *)m_header->XLock(false, false);
	for (int i = 0; i < m_groupCount; i++)
		if (header->m_groups[i] && header->m_groups[i]->IsLoaded())
			header->m_groups[i]->FreeMyMemory();
	m_header->XUnlock();
}

void XBallzData::PurgeAllBallData()
{
	XBallzData *data = this;
	do {
		data->_PurgeAllBallData();
		data = (XBallzData *)data->GetNext();
	} while (data != this);
}

int XBallzData::GetAlignment(long frame)
{
	XBallzData *data = _GetRealData(frame, true);
	if (data != this)
		return data->GetAlignment(frame);
	if (m_alignments[frame - m_firstFrame] == 9998) {
		GetRawFramePtr(frame);
		ReleaseRawFramePtr(frame);
	}
	int alignment = m_alignments[frame - m_firstFrame];
	return alignment == 9999 ? 0 : alignment;
}

int XBallzData::CheckAlignment(long frame1, long frame2)
{
	XBallzData *data1 = _GetRealData(frame1, true);
	XBallzData *data2 = _GetRealData(frame2, true);
	if (data1->m_alignments[frame1 - data1->m_firstFrame] == 9998) {
		data1->GetRawFramePtr(frame1);
		data1->ReleaseRawFramePtr(frame1);
	}
	if (data2->m_alignments[frame2 - data2->m_firstFrame] == 9998) {
		data2->GetRawFramePtr(frame2);
		data2->ReleaseRawFramePtr(frame2);
	}
	frame1 -= data1->m_firstFrame;
	frame2 -= data2->m_firstFrame;
	if (data1->m_alignments[frame1] != 9999 && data2->m_alignments[frame2] != 9999)
		return data1->m_alignments[frame1] - data2->m_alignments[frame2];
	return 0;
}

XBallzData::XBallzData(XBallzDataBase *owner, const XLibraryList *libraries)
{
	m_owner = owner;
	m_libraries = libraries ? libraries->Clone() : 0;
	m_path[0] = 0;
	m_name[0] = 0;
	m_ballCount = 0;
	m_firstFrame = 0;
	m_frameCount = 0;
	m_groupCount = 0;
	m_standFrame = -1;
	m_header = 0;
}

XBallzData::~XBallzData()
{
	_ClearBallDataMemory();
	SafeDelete(m_libraries);
}

void XBallzData::_ClearBallDataMemory()
{
	if (m_header) {
		BallzHeader *header = (BallzHeader *)m_header->XLock(true, false);
		if (header) {
			for (int i = 0; i < m_groupCount; i++)
				SafeDelete(header->m_groups[i]);
			m_header->XUnlock();
		}
		SafeDelete(m_header);
	}
}

void XBallzData::InitBallzData(const char *path, const char *name, const Linez *linez)
{
	m_owner->m_linez = (Linez *)linez;
	strcpy(m_path, path);
	strcpy(m_name, name);
}

XBallzDataBase::~XBallzDataBase()
{
	SafeDelete(m_breedFrames);
	SafeDelete(m_downloadedFrames);
}

void XBallzDataBase::LoadBallzHeader()
{
	_LoadBallzHeader();
	Linez *linez = m_linez;
	if (linez) {
		linez->SetBallzData(this);
		linez->SetBallCount(m_ballCount);
	}
	InitBallSize(m_ballSizes);
	m_master = XBallGroupMaster::GetGlobal();
}

XBallzData *XBallzDataBase::LoadAdditionalFrames(const char *file, const XLibraryList *libraries)
{
	XBallzData *data = 0;
	char path[260], name[260];
	strcpy(path, file);
	RemoveFilename(path);
	GetFilenameWOExtension(name, file);
	try {
		data = new XBallzData(m_owner, libraries);
		data->InitBallzData(path, name, m_owner->m_linez);
		data->_LoadBallzHeader();
		if (m_ballCount != data->m_ballCount) {
#line 741
			SafeStringCopy(XApex::theirErrorParamString1, path, 0x3ff); PETZ_THROW(9);
		}
		data->AttachTo(*XBallzData::GetNext());
	}
	catch (ErrorType) {
		delete data;
		dprintf("#### WARNING: LoadAdditionalFrames failed:\n#### \"%s%s.bhd\"", path, name);
#line 748
		PETZ_THROW(XApex::theirError);
	}
	return data;
}

void XBallzDataBase::DoInitBallz()
{
	LoadBallzHeader();
	FirstTimeBallMods();
}

void XBallzDataBase::DoReloadLinezFile(const Linez &linez)
{
	PurgeAllBallData();
	m_linez = (Linez *)&linez;
	DoInitBallz();
}

void XBallzDataBase::LoadDownloadedFrames(const char *file, const XLibraryList *libraries)
{
	SafeDelete(m_downloadedFrames);
	m_downloadedFrames = LoadAdditionalFrames(file, libraries);
}

void XBallzDataBase::LoadBreedFrames(const char *file)
{
	if (!file)
		file = m_linez->m_additionalFrames;
	SafeDelete(m_breedFrames);
	m_breedFrames = LoadAdditionalFrames(file, m_libraries);
}

XBallzQuick::XBallzQuick(const XBallzDataBase &other) : XBallzDataBase(other.m_libraries)
{
	InitBallzData(other.m_path, other.m_name, 0);
	DoInitBallz();
}

BallFrame *XBallzQuick::GetRawStandFrame()
{
	int frame = GetStandFrame();
	if (frame < 0)
		return 0;
	return GetRawFramePtr(frame);
}

XBallz::XBallz(const XLibraryList *libraries) : XBallzDataBase(libraries)
{
	m_09c8 = false;
	m_lastFrame = 0;
	m_nextFrame = 0;
	memset(m_frames.m_data, 0, sizeof(m_frames.m_data));
	m_textureChanged.Clear();
	int i;
	for (i = 14; i >= 0; i--)
		m_areaColor[i] = -1;
	for (i = 0; i < 512; i++) {
		m_zOrder[i] = i;
		m_zShade[i] = 0;
		m_depth[i] = 9999;
		m_paintCache[i].Clear();
	}
	m_workMemory = 0;
	m_afterTilt = -7;
	m_workFrame = 0;
	m_9a1c = _fround(1.0 / sin(abs(m_afterTilt) * M_RAD_PER_ANG));
	m_addCount = 0;
	m_addActive.Clear();
	m_morph.Clear();
	m_addGroups.m_bits[0] = -1;
	m_addGroups.m_bits[1] = -1;
	m_fatness = -1;
	m_isZOrderNew = true;
}

XBallz::~XBallz()
{
	for (int i = 0; i < 4; i++)
		SafeDelete(m_frames[i]);
	if (m_workMemory)
		m_workMemory->XUnlock();
	SafeDelete(m_workMemory);
	m_workFrame = 0;
}

void XBallz::InitBallz(const char *path, const Linez *linez, const char *name)
{
	InitBallzData(path, name, linez);
	DoInitBallz();
	SetupBallzCache();
	InitAddedBallz();
	LoadTextures(false);
}

void XBallz::InitAddedBallz()
{
	int i;
	m_morph[0] = 100;
	for (i = 1; i < 16; i++)
		m_morph[i] = -1;
	for (i = 0; i < m_linez->m_addedBalls; i++) {
		const BallAdd &add = m_linez->m_added[i];
		if (add.m_group == 0) {
			m_addOffset[i] = add.m_offset;
			m_ballSizes[m_ballCount + i] = add.m_ballSize;
		} else {
			m_addOffset[i].x = m_addOffset[i].y = m_addOffset[i].z = 0;
			m_ballSizes[m_ballCount + i] = 0;
			m_morph[add.m_group] = 0;
		}
	}
	for (i = 0; i < 512; i++)
		m_zOrder[i] = i;
	MorphAddedBallz(0, 100, true);
	SetFatness(50, true);
}

// A ball in another colour than that of the breed cannot keep a texture of many colours: it gets the first one.
// Name guessed; that it is a function of its own is supported by the calls of SafeDelete in SetIndivBallIndex.
// Guessed names. That they are functions is proven by what the compiler left as calls in UsePlainTexture, SetIndivBallIndex
// and LoadTextures.
inline XTexture *TextureOf(const TextureLookup &texture) { return texture.m_0; }
inline bool IsPlain(const XTexture *texture) { return texture->m_plain; }
// Eyes and what is under clothes keep their color.
inline bool IsColorFixed(const Linez *linez, int ball)
{
	return linez->m_bodyAreas[ball] == 19 || linez->m_bodyAreas[ball] == 20 || linez->m_clothing && linez->m_clothing->m_covered[ball];
}

inline void XBallz::UsePlainTexture(int ball)
{
	if (m_textures[ball].m_0 && (!m_textures[ball].m_0->m_plain || m_textures[ball].m_0->m_ramp >= 0)) {
		m_textures[ball].Clear();
		const TextureLookup *first = m_linez->m_textures.GetSize() > 0 ? &m_linez->m_textures[0] : 0;
		if (first && TextureOf(*first) && IsPlain(TextureOf(*first)))
			m_textures[ball] = *first;
	}
}

void XBallz::LoadTextures(bool clothes)
{
	m_textures.SetN(m_owner->m_linez->GetAllBalls());
	int i;
	for (i = 0; i < m_textures.GetSize(); i++) {
		const TextureLookup *texture = m_linez->GetTexture(i);
		if (texture)
			m_textures[i] = *texture;
		else
			m_textures[i].Clear();
	}
	if (clothes) {
		for (i = 0; i < m_owner->m_linez->GetAllBalls(); i++) {
			if (m_textureChanged[i] && !IsColorFixed(m_owner->m_linez, i))
				UsePlainTexture(i);
		}
	}
}

void XBallz::SetupBallzCache()
{
	for (int i = 0; i < 4; i++)
		{ int balls = m_ballCount; m_frames[i] = new BallFrameEx(balls + 445); }
	m_workMemory = new XMemory;
	m_workMemory->XAllocate(WORK_FRAME_SIZE, 0);
	m_workFrame = (BallFrame *)m_workMemory->XLock(false, true);
}

inline Clothing *XBallz::GetClothing() const { return m_owner->m_linez->m_clothing; }

void XBallz::ReloadLinezFile(const Linez &linez)
{
	DoReloadLinezFile(linez);
	InitAddedBallz();
	LoadTextures(false);
	InvalidateCache();
	if (GetClothing())
		GetClothing()->PutOnAll(*this, true);
}

void XBallz::ClothesAddBallzChanged()
{
	InitAddedBallz();
	LoadTextures(true);
	InvalidateCache();
}

void XBallz::InvalidateCache()
{
	for (int i = 0; i < 4; i++)
		m_frames[i]->m_state.SetInvalid();
}

// How large the added balls of a group are, in percent
void XBallz::MorphAddedBallz(int group, unsigned int percent, bool always)
{
	if (m_morph[group] == -1)
		return;
	if (m_morph[group] == percent && !always)
		return;
	m_morph[group] = percent;
	m_addCount = 0;
	double scale = percent * 0.01;
	int i;
	for (i = 0; i < m_linez->m_addedBalls; i++) {
		const BallAdd &add = m_linez->m_added[i];
		if (add.m_group == group) {
			m_addOffset[i] = add.m_offset;
			if (add.m_likeBall < 0)
				m_ballSizes[m_ballCount + i] = _fround(add.m_ballSize * scale);
			m_addOffset[i] *= scale;
		}
		m_addActive[i] = m_morph[add.m_group];
		if (m_addActive[i] > 0 || m_linez->IsAHeadBall(m_ballCount + i))
			m_addCount = i + 1;
	}
	AddGroupMask groups;
	groups.Clear();
	for (i = 0; i < m_linez->m_1510c; i++)
		if (m_morph[i] > 0)
			groups.Set(i);
	if (groups != m_addGroups) {
		int shown = m_ballCount + m_addCount;
		int all = m_owner->m_linez->GetAllBalls();
		m_isZOrderNew = true;
		for (i = 0; i < shown; i++) {
			int ball = m_zOrder[i];
			if (ball >= shown) {
				for (int j = shown; j < all; j++)
					if (m_zOrder[j] < shown) {
						m_zOrder[i] = m_zOrder[j];
						m_zOrder[j] = ball;
						break;
					}
			}
		}
	}
	m_addGroups = groups;
}

int XBallz::GetBallSize(const BallState *state, int ball)
{
	return ((m_fatDelta[ball] + m_ballSizes[ball]) * state->m_ballScale) >> 8;
}

void XBallz::SetStackedSprite(BallState &state, XSprite *sprite, EStackMode mode, int i)
{
	switch (mode) {
	case 0:
		if (i + 1 > state.m_stacked->m_sprites.GetSize())
			state.m_stacked->m_sprites.SetN(i + 1);
		state.m_stacked->m_sprites[i] = sprite;
		break;
	case 1:
		state.m_stacked->m_0c = sprite;
		break;
	}
}

void XBallz::EndStackedSprite(BallState &state)
{
	BallState::StackedInfo *stacked = state.m_stacked;
	stacked->m_sprites.SetNull();
	stacked->m_0c = 0;
}

void XBallz::GetCenterOffset(BallState *a, BallState *b, XTPoint<int> *offset)
{
	GetCartesianCoordinates(a);
	GetCartesianCoordinates(b);
	offset->x = (a->m_bounds.right - b->m_bounds.right - b->m_bounds.left + a->m_bounds.left) / 2;
	offset->y = (a->m_bounds.bottom - b->m_bounds.bottom - b->m_bounds.top + a->m_bounds.top) / 2;
}

void XBallz::MoveFrameRect(XTRect<int, long> *rect, BallState *a, BallState *b)
{
	if (*a == *b)
		return;
	if (a->m_stackedBall >= 0) {
		MoveFrameRectBall(rect, a, b, a->m_stackedBall);
		return;
	}
	GetCartesianCoordinates(a);
	RotateParams rotation = b->m_rotation;
	b->m_rotation = a->m_rotation;
	b->m_afterTiltFixed = true;
	GetCartesianCoordinates(b);
	rect->Offset(a->m_bounds.left - b->m_bounds.left, a->m_bounds.top - b->m_bounds.top);
	rect->right = a->m_bounds.right - a->m_bounds.left + rect->left;
	rect->bottom = a->m_bounds.bottom - a->m_bounds.top + rect->top;
	b->m_rotation = rotation;
	b->m_afterTiltFixed = false;
}

void XBallz::MoveFrameRectBall(XTRect<int, long> *rect, BallState *a, BallState *b, int ball)
{
	if (*a == *b)
		return;
	XTRect<int, long> old = *rect;
	const BallFrameEx *frameB = GetCartesianCoordinates(b);
	XTPoint<int> to = MakePoint(frameB->m_balls[ball].x - frameB->m_bounds[0] + old.left,
		frameB->m_balls[ball].y - frameB->m_bounds[1] + old.top);
	GetCartesianCoordinates(a);
	XTRect<int, long> bounds;
	bounds = a->m_bounds;
	const BallFrameEx *frameA = GetCartesianCoordinates(a);
	XTPoint<int> from = MakePoint(frameA->m_balls[ball].x - frameA->m_bounds[0] + bounds.left,
		frameA->m_balls[ball].y - frameA->m_bounds[1] + bounds.top);
	rect->left = bounds.left + to.x - from.x;
	rect->top = bounds.top - from.y + to.y;
	rect->right = rect->left - bounds.left + bounds.right;
	rect->bottom = rect->top - bounds.top + bounds.bottom;
	if (b->m_isClipped || a->m_isClipped)
		a->m_clipZ += frameB->m_balls[ball].z - frameA->m_balls[ball].z;
}

// Whether two frames look the same but for their direction and place.
bool XBallz::AreRawFramesEquivalent(int frame1, int frame2, int tolerance)
{
	if (frame1 == frame2)
		return true;
	BallState state1, state2;
	state1.m_petScale = state2.m_petScale = 0x100;
	state1.m_ballScale = state2.m_ballScale = 0x100;
	state1.m_frame = frame1;
	state2.m_frame = frame2;
	state1.m_rotation.m_angle = AddAngles(CheckAlignment(frame1, frame2), state1.m_rotation.m_angle);
	const BallFrameEx *ex1 = GetCartesianCoordinates(&state1);
	const BallFrameEx *ex2 = GetCartesianCoordinates(&state2);
	const XPointRot3_16 *balls1 = &ex1->m_balls[0];
	const XPointRot3_16 *balls2 = &ex2->m_balls[0];
	int chest = m_linez->m_keyBalls[1];
	XTVector3<int, long> d;
	d.x = balls1[chest].x - balls2[chest].x;
	d.y = balls1[chest].y - balls2[chest].y;
	d.z = balls1[chest].z - balls2[chest].z;
	int count = m_ballCount;
	int i;
	for (i = 0; i < count; i++) {
		if (!m_linez->m_omitted[i]) {
			const XPointRot3_16 &p1 = balls1[i];
			const XPointRot3_16 &p2 = balls2[i];
			if (Abs(p1.x - p2.x - d.x) > tolerance)
				break;
			if (Abs(p1.y - p2.y - d.y) > tolerance)
				break;
			if (Abs(p1.z - p2.z - d.z) > tolerance)
				break;
		}
	}
	return i == count;
}

const BallFrameEx *XBallz::GetBallOffset(XTPoint<int> *offset, BallState *state, const XTRect<int, long> &rect, int ball)
{
	const BallFrameEx *frame = GetCartesianCoordinates(state);
	offset->x = frame->m_balls[ball].x - frame->m_bounds[0] + rect.left;
	offset->y = frame->m_balls[ball].y - frame->m_bounds[1] + rect.top;
	return frame;
}

XTPoint<int> XBallz::GetBallPoint(BallState *state, const XTRect<int, long> &rect, int ball)
{
	const BallFrameEx *frame = GetCartesianCoordinates(state);
	XTPoint<int> p;
	p.x = frame->m_balls[ball].x - frame->m_bounds[0] + rect.left;
	p.y = frame->m_balls[ball].y - frame->m_bounds[1] + rect.top;
	return p;
}

void XBallz::CenterFrameOnBall(XTRect<int, long> *rect, BallState *state, const XTPoint<int> *point)
{
	GetCartesianCoordinates(state);
	*rect = state->m_bounds;
	int chest = m_linez->m_keyBalls[1] < 0 ? 0 : m_linez->m_keyBalls[1];
	XTPoint<int> p = GetBallPoint(state, *rect, chest);
	rect->right -= rect->left;
	rect->left = 0;
	rect->bottom -= rect->top;
	rect->top = 0;
	rect->Offset(point->x - p.x, point->y - p.y);
}

XTVector3<int, long> XBallz::GetRawOffset(int from, int to, int ball)
{
	const BallFrame *frame1 = GetRawFramePtr(from);
	const BallFrame *frame2 = GetRawFramePtr(to);
	int angle = NormalizeAngleFunc(CheckAlignment(from, to));
	XPointRot3_16 p2 = frame2->m_balls[ball];
	XPointRot3_16 p1 = frame1->m_balls[ball];
	if (angle)
		p2.TurnY(angle);
	XTVector3<int, long> offset(p1.x - p2.x, p1.y - p2.y, p1.z - p2.z);
	ReleaseRawFramePtr(from);
	ReleaseRawFramePtr(to);
	return offset;
}

inline void XBallz::CopyToWorkFrame(const BallFrame *frame)
{
	if (m_workFrame != frame) {
		*m_workFrame = *frame;
		memcpy(&m_workFrame->m_balls[1], &frame->m_balls[1], (m_ballCount - 1) * sizeof(XPointRot3_16));
		m_workFrame->GetSizeModCount(m_ballCount) = 0;
	}
}

// Something between two frames
const BallFrame *XBallz::GenerateBlendFrame(const BallFrame *frame, const BallState *state)
{
	int weight = state->m_blendWeight;
	int blendWeight = 100 - weight;
	const BallFrame *to = GetRawFramePtr(state->m_frame);
	const BallFrame *from = GetRawFramePtr(state->m_blendFrame);
	CopyToWorkFrame(frame);
	XTVector3<int, long> offset = state->m_blendOffset;
	int angle = NormalizeAngleFunc(CheckAlignment(state->m_frame, state->m_blendFrame));
	for (int i = 0; i < m_ballCount; i++) {
		XPointRot3_16 p1 = from->m_balls[i];
		XPointRot3_16 p2 = to->m_balls[i];
		if (angle)
			p1.TurnY(angle);
		m_workFrame->m_balls[i].x = ((p1.x + offset.x) * blendWeight + p2.x * weight) / 100;
		m_workFrame->m_balls[i].y = ((p1.y + offset.y) * blendWeight + p2.y * weight) / 100;
		m_workFrame->m_balls[i].z = ((p1.z + offset.z) * blendWeight + p2.z * weight) / 100;
	}
	m_workFrame->GetSizeModCount(m_ballCount) = 0;
	ReleaseRawFramePtr(state->m_frame);
	ReleaseRawFramePtr(state->m_blendFrame);
	return m_workFrame;
}

// Adds to a frame what frame 2 has other than frame 1: so a smile, a yawn or a wag is put onto any frame.
const BallFrame *XBallz::GenerateDiffFrame(const BallFrame *frame, int from, int to, bool unturned)
{
	pfarray<int, 512> sizes;
	pfarray<int, 512> tongueOld;
	pfarray<int, 512> tongueNew;
	sizes.Clear();
	const BallFrame *frame1 = GetRawFramePtr(from);
	const BallFrame *frame2 = GetRawFramePtr(to);
	CopyToWorkFrame(frame);
	int count = frame->GetSizeModCount(m_ballCount);
	int count1 = frame1->GetSizeModCount(m_ballCount);
	int count2 = frame2->GetSizeModCount(m_ballCount);
	const BallSizeMod *mods = frame->GetSizeMods(m_ballCount);
	const BallSizeMod *mods1 = frame1->GetSizeMods(m_ballCount);
	const BallSizeMod *mods2 = frame2->GetSizeMods(m_ballCount);
	int i;
	for (i = 0; i < count1; i++, mods1++)
		sizes[mods1->m_ball] -= mods1->m_delta;
	for (i = 0; i < count2; i++, mods2++)
		sizes[mods2->m_ball] += mods2->m_delta;
	if (m_linez->m_89e) {
		sizes[m_linez->m_keyBalls[4]] = max(0, sizes[m_linez->m_keyBalls[4]]);
		sizes[m_linez->m_keyBalls[5]] = max(0, sizes[m_linez->m_keyBalls[5]]);
		tongueNew[m_linez->m_keyBalls[4]] = sizes[m_linez->m_keyBalls[4]];
		tongueNew[m_linez->m_keyBalls[5]] = sizes[m_linez->m_keyBalls[5]];
		tongueOld[m_linez->m_keyBalls[4]] = 0;
		tongueOld[m_linez->m_keyBalls[5]] = 0;
	}
	for (i = 0; i < count; i++, mods++) {
		int ball = mods->m_ball;
		if (m_linez->m_bodyAreas[ball] == 16) {
			tongueOld[ball] = max(0, (int)mods->m_delta);
			sizes[ball] = max(sizes[ball], tongueOld[ball]);
		} else
			sizes[ball] += mods->m_delta;
	}
	for (i = 0; i < m_ballCount; i++) {
		XTVector3<long, long> diff;
		diff.x = frame2->m_balls[i].x - frame1->m_balls[i].x;
		diff.y = frame2->m_balls[i].y - frame1->m_balls[i].y;
		diff.z = frame2->m_balls[i].z - frame1->m_balls[i].z;
		if (diff.x || diff.y || diff.z) {
			if (!unturned)
				sRotatePoint(diff, m_workFrame->m_balls[i]);
			m_workFrame->m_balls[i].x += (short)diff.x;
			m_workFrame->m_balls[i].y += (short)diff.y;
			m_workFrame->m_balls[i].z += (short)diff.z;
		}
	}
	if (m_linez->m_89e && (sizes[m_linez->m_keyBalls[4]] > 0 || sizes[m_linez->m_keyBalls[5]] > 0)) {
		// the tongue goes with the jaw
		int jaw = m_linez->m_keyBalls[3];
		int tongue = m_linez->m_keyBalls[4];
		while (1) {
			XTVector3<long, long> old, diff;
			old.x = frame->m_balls[tongue].x - frame->m_balls[jaw].x;
			old.y = frame->m_balls[tongue].y - frame->m_balls[jaw].y;
			old.z = frame->m_balls[tongue].z - frame->m_balls[jaw].z;
			diff.x = frame2->m_balls[tongue].x - frame1->m_balls[jaw].x;
			diff.y = frame2->m_balls[tongue].y - frame1->m_balls[jaw].y;
			diff.z = frame2->m_balls[tongue].z - frame1->m_balls[jaw].z;
			if (!unturned)
				sRotatePoint(diff, m_workFrame->m_balls[jaw]);
			int sum = tongueOld[tongue] + tongueNew[tongue];
			if (sum > 0) {
				int percent = tongueNew[tongue] * 100 / sum;
				diff.x = (diff.x - old.x) * percent / 100 + old.x;
				diff.y = (diff.y - old.y) * percent / 100 + old.y;
				diff.z = (diff.z - old.z) * percent / 100 + old.z;
			}
			m_workFrame->m_balls[tongue] = frame->m_balls[jaw];
			m_workFrame->m_balls[tongue].x += (short)diff.x;
			m_workFrame->m_balls[tongue].y += (short)diff.y;
			m_workFrame->m_balls[tongue].z += (short)diff.z;
			if (tongue == m_linez->m_keyBalls[5])
				break;
			tongue = m_linez->m_keyBalls[5];
		}
	}
	int n = 0;
	BallSizeMod *out = m_workFrame->GetSizeMods(m_ballCount);
	for (i = 0; i < m_ballCount; i++) {
		if (sizes[i]) {
			out->m_ball = i;
			out->m_delta = sizes[i];
			n++;
			out++;
		}
	}
	m_workFrame->GetSizeModCount(m_ballCount) = n;
	ReleaseRawFramePtr(from);
	ReleaseRawFramePtr(to);
	return m_workFrame;
}

void XBallz::sRotatePoint(XTVector3<long, long> &p, int angle, int roll, int tilt, int afterTilt)
{
	if (angle) {
		long x = (p.x * theCosTable[angle + 128] + p.z * theSinTable[angle + 128]) >> 8;
		long z = (p.z * theCosTable[angle + 128] - p.x * theSinTable[angle + 128]) >> 8;
		p.x = x;
		p.z = z;
	}
	if (roll) {
		long x = (p.x * theCosTable[roll + 128] + p.y * theSinTable[roll + 128]) >> 8;
		long y = (p.y * theCosTable[roll + 128] - p.x * theSinTable[roll + 128]) >> 8;
		p.x = x;
		p.y = y;
	}
	if (tilt) {
		long y = (p.y * theCosTable[tilt + 128] + p.z * theSinTable[tilt + 128]) >> 8;
		long z = (p.z * theCosTable[tilt + 128] - p.y * theSinTable[tilt + 128]) >> 8;
		p.y = y;
		p.z = z;
	}
	if (afterTilt) {
		long y = (p.y * theCosTable[afterTilt + 128] + p.z * theSinTable[afterTilt + 128]) >> 8;
		long z = (p.z * theCosTable[afterTilt + 128] - p.y * theSinTable[afterTilt + 128]) >> 8;
		p.y = y;
		p.z = z;
	}
}

void XBallz::DoHeadRotation(XTVector3<long, long> &p, const HeadTrackParams &head, const XPointRot3_16 *center) const
{
	if (center) {
		p.x -= center->x;
		p.y -= center->y;
		p.z -= center->z;
	}
	if (head.m_cock) {
		long x = (p.x * theCosTable[head.m_cock + 128] + p.y * theSinTable[head.m_cock + 128]) >> 8;
		long y = (p.y * theCosTable[head.m_cock + 128] - p.x * theSinTable[head.m_cock + 128]) >> 8;
		p.x = x;
		p.y = y;
	}
	if (head.m_tilt) {
		long y = (p.y * theCosTable[head.m_tilt + 128] + p.z * theSinTable[head.m_tilt + 128]) >> 8;
		long z = (p.z * theCosTable[head.m_tilt + 128] - p.y * theSinTable[head.m_tilt + 128]) >> 8;
		p.y = y;
		p.z = z;
	}
	if (head.m_rotation) {
		long x = (p.x * theCosTable[head.m_rotation + 128] + p.z * theSinTable[head.m_rotation + 128]) >> 8;
		long z = (p.z * theCosTable[head.m_rotation + 128] - p.x * theSinTable[head.m_rotation + 128]) >> 8;
		p.x = x;
		p.z = z;
	}
	if (center) {
		p.x += center->x;
		p.y += center->y;
		p.z += center->z;
	}
}

// Everything is seen a little from above, and more so when it stands towards the viewer or away.
int XBallz::CalcAfterTilt(int angle, const XPointRot3_16 *balls)
{
	int afterTilt = m_afterTilt;
	if (afterTilt) {
		int turn = angle;
		if (m_linez->m_keyBalls[1] >= 0) {
			XTVector3<long, long> p(0, 0, 100);
			sRotatePoint(p, balls[m_linez->m_keyBalls[1]]);
			if (p.x || p.z)
				turn += ArcTan(p.z, p.x);
		}
		turn = NormalizeAngleFunc(turn);
		if (turn > 0)
			afterTilt += abs(64 - turn) / -10;
		else
			afterTilt += abs(turn + 64) / -10;
	}
	return afterTilt;
}

inline bool XBallz::IsAHeadBall(int ball) const
{
	return m_linez->IsAHeadBall(ball) && (ball < m_ballCount || m_addActive[ball - m_ballCount] > 0);
}

void XBallz::RotateBallPoint(XTVector3<long, long> &p, const BallState &state, int ball, const XPointRot3_16 &turn) const
{
	sRotatePoint(p, turn.m_turn[1], turn.m_turn[2], turn.m_turn[0], 0);
	if (IsAHeadBall(ball))
		DoHeadRotation(p, state.m_head, 0);
	sRotatePoint(p, state.m_rotation);
}

// The balls of a state as they are drawn: the frame with everything the state wants, turned and scaled. The last
// four are kept.
// Guessed names. That there are functions of about this cost shows in GetCartesianCoordinates, which calls what the original
// calls only with them.
inline void PutPoint(XPointRot3_16 &to, const XTVector3<long, long> &p)
{
	to.x = p.x;
	to.y = p.y;
	to.z = p.z;
}
inline XTVector3<long, long> TakePoint(const XPointRot3_16 &p) { return XTVector3<long, long>(p.x, p.y, p.z); }
inline void AddToBounds(XTVector3<int, long> &low, XTVector3<int, long> &high, const XPointRot3_16 &p, int radius)
{
	if (p.x - radius < low.x)
		low.x = p.x - radius;
	if (p.x + radius > high.x)
		high.x = p.x + radius;
	if (p.y - radius < low.y)
		low.y = p.y - radius;
	if (p.y + radius > high.y)
		high.y = p.y + radius;
	if (p.z - radius < low.z)
		low.z = p.z - radius;
	if (p.z + radius > high.z)
		high.z = p.z + radius;
}

const BallFrameEx *XBallz::GetCartesianCoordinates(BallState *state)
{
	int count = m_ballCount + m_addCount;
	XTVector3<int, long> low(9999, 9999, 9999);
	XTVector3<int, long> high(-9999, -9999, -9999);
	int i;
	for (i = 0; i < 4; i++) {
		const BallState &old = m_frames[i]->m_state;
		if (old.m_isValid && old == *state) {
			m_lastFrame = i;
			state->m_bounds.left = m_frames[i]->m_bounds[0];
			state->m_bounds.top = m_frames[i]->m_bounds[1];
			state->m_bounds.right = m_frames[i]->m_bounds[3];
			state->m_bounds.bottom = m_frames[i]->m_bounds[4];
			return m_frames[i];
		}
	}
	if (++m_nextFrame >= 4)
		m_nextFrame = 0;
	m_lastFrame = m_nextFrame;
	BallFrameEx *ex = m_frames[m_lastFrame];
	ex->m_state = *state;
	ex->m_state.m_isValid = 1;
	const BallFrame *frame = GetRawFramePtr(state->m_frame);
	for (i = 0; i < 5; i++) {
		if (state->m_diffFrom[i] >= 0 && state->m_diffTo[i] >= 0 && state->m_diffFrom[i] != state->m_diffTo[i]
			&& HasFrame(state->m_diffFrom[i]) && HasFrame(state->m_diffTo[i]))
			frame = GenerateDiffFrame(frame, state->m_diffFrom[i], state->m_diffTo[i], state->m_diffUnturned[i]);
	}
	if (state->m_blendWeight)
		frame = GenerateBlendFrame(frame, state);
	ex->m_radius.SetNull(count);
	ex->m_balls.Copy(frame->m_balls, m_ballCount);
	DoSpeciesSpecificMods(ex, state->m_mods);
	for (i = 0; i < m_addCount; i++) {
		XPointRot3_16 &p = ex->m_balls[m_ballCount + i];
		if (m_addActive[i] <= 0)
			p.x = p.y = p.z = 0x5000;
		else {
			const XPointRot3_16 &base = ex->m_balls[m_linez->m_added[i].m_base];
			p = base;
			if (m_addOffset[i].x || m_addOffset[i].y || m_addOffset[i].z) {
				XTVector3<long, long> offset(m_addOffset[i].x, m_addOffset[i].y, m_addOffset[i].z);
				sRotatePoint(offset, ex->m_balls[m_linez->m_added[i].m_base]);
				p.x += (short)offset.x;
				p.y += (short)offset.y;
				p.z += (short)offset.z;
			}
		}
	}
	if (m_linez->m_1b268) {
		for (i = 0; i < m_linez->m_projectCount; i++) {
			const BallProject &project = m_linez->m_projects[i];
			if (project.m_ball >= m_ballCount || project.m_base >= m_ballCount) {
				int base = project.m_base;
				int ball = project.m_ball;
				int percent = project.m_percent;
				ex->m_balls[ball].x = (ex->m_balls[ball].x - ex->m_balls[base].x) * percent / 100 + ex->m_balls[base].x;
				ex->m_balls[ball].y = (ex->m_balls[ball].y - ex->m_balls[base].y) * percent / 100 + ex->m_balls[base].y;
				ex->m_balls[ball].z = (ex->m_balls[ball].z - ex->m_balls[base].z) * percent / 100 + ex->m_balls[base].z;
			}
		}
	}
	for (i = 0; i < count; i++) {
		if (IsAHeadBall(i)) {
			XTVector3<long, long> p(ex->m_balls[i].x, ex->m_balls[i].y, ex->m_balls[i].z);
			DoHeadRotation(p, state->m_head, &ex->m_balls[m_linez->m_keyBalls[2]]);
			PutPoint(ex->m_balls[i], p);
		}
	}
	if (!state->m_afterTiltFixed)
		state->m_rotation.m_afterTilt = CalcAfterTilt(state->m_rotation.m_angle, frame->m_balls);
	XTVector3<int, long> scale(state->m_scaleX + state->m_petScale, state->m_scaleY + state->m_petScale,
		state->m_scaleZ + state->m_petScale);
	bool isPlain = !state->m_preRotation.m_angle && !state->m_preRotation.m_tilt && !state->m_preRotation.m_roll
		&& !state->m_preRotation.m_afterTilt;
	for (i = 0; i < count; i++) {
		int radius;
		XTVector3<long, long> p;
		if (!IsShown(i)) {
			p.x = p.y = 0x5000;
			radius = 0;
		} else {
			p.x = (ex->m_balls[i].x * scale.x) >> 8;
			p.y = (ex->m_balls[i].y * scale.y) >> 8;
			p.z = (ex->m_balls[i].z * scale.z) >> 8;
			if (!isPlain)
				sRotatePoint(p, state->m_preRotation);
			sRotatePoint(p, state->m_rotation);
			int size = m_fatDelta[i] + m_ballSizes[i];
			radius = (state->m_ballScale * size) >> 9;
			if (m_linez->m_drawSmallBalls && radius <= 0 && size > 0)
				radius = 1;
		}
		ex->m_radius[i] = radius;
		PutPoint(ex->m_balls[i], p);
	}
	DoDynamicBallSizeMods(state, frame, ex->m_radius);
	for (i = 0; i < count; i++) {
		if (IsShown(i) && !m_linez->m_omitted[i]) {
			const XPointRot3_16 &p = ex->m_balls[i];
			int radius = ex->m_radius[i];
			AddToBounds(low, high, p, radius);
		}
	}
	low.x -= 5;
	low.y -= 5;
	high.x += 5;
	high.y += 5;
	ex->m_state.m_bounds.Set(low.x, low.y, high.x, high.y);
	state->m_bounds.Set(low.x, low.y, high.x, high.y);
	ex->m_bounds[0] = low.x;
	ex->m_bounds[1] = low.y;
	ex->m_bounds[2] = low.z;
	ex->m_bounds[3] = high.x;
	ex->m_bounds[4] = high.y;
	ex->m_bounds[5] = high.z;
	ex->m_state.m_maxZ = high.z;
	state->m_maxZ = high.z;
	ex->m_state.m_maxZ = high.z;
	ex->m_state.m_minZ = low.z;
	state->m_minZ = low.z;
	ex->m_state.m_minZ = low.z;
	ex->m_state.m_depth = high.z - low.z;
	state->m_depth = high.z - low.z;
	ex->m_state.m_depth = high.z - low.z;
	ReleaseRawFramePtr(state->m_frame);
	return ex;
}

void XBallz::SetFatness(int fatness, bool always)
{
	if (fatness == m_fatness && !always)
		return;
	int count = m_owner->m_linez->GetAllBalls();
	m_fatness = fatness;
	int i;
	m_fatDelta.Copy(m_linez->m_ballSize, count);
	if (fatness != 50) {
		for (i = 0; i < count; i++) {
			int size = fatness < 50 ? m_linez->m_fatPercent[i] : m_linez->m_fatAdd[i];
			int part = fatness < 50 ? size * fatness : (100 - fatness) * size;
			m_fatDelta[i] += size - part / 50;
		}
	}
}

void XBallz::ShowOrHideBall(int ball, bool show)
{
	m_owner->m_linez->m_omitted[ball] = !show;
}

// Guessed; proven that DoDynamicBallSizeMods does not call CalcHalfWidth itself: it would be put in place there.
inline long XBallz::GetHalfWidth(const BallState *state, long size) const
{
	return CalcHalfWidth(state->m_ballScale, size, m_linez->m_drawSmallBalls != 0);
}

void XBallz::DoDynamicBallSizeMods(const BallState *state, const BallFrame *frame, pfarray<short, 512> &radius)
{
	int count = m_ballCount + m_addCount;
	int i;
	const BallSizeMod *mod = frame->GetSizeMods(m_ballCount);
	int mods = frame->GetSizeModCount(m_ballCount);
	for (i = 0; i < mods; i++, mod++)
		radius[mod->m_ball] = GetHalfWidth(state, m_fatDelta[mod->m_ball] + m_ballSizes[mod->m_ball] + mod->m_delta);
	if (m_linez->m_eye1 >= 0)
		radius[m_linez->m_eye1] += (short)state->m_eyeSizeRight;
	if (m_linez->m_eye2 >= 0)
		radius[m_linez->m_eye2] += (short)state->m_eyeSizeLeft;
	if (m_linez->m_15108) {
		for (i = 0; i < m_addCount; i++) {
			int like = m_linez->m_added[i].m_likeBall;
			if (like >= 0)
				radius[m_ballCount + i] = radius[like] + (short)((m_ballSizes[m_ballCount + i] * state->m_ballScale) >> 8);
		}
	}
	for (i = 0; i < count; i++)
		radius[i] = Clamp(radius[i], (short)0, (short)64);
}

void XBallz::SetIndivBallIndex(int ball, int color)
{
	if (IsColorFixed(m_owner->m_linez, ball) || IsSaverOn())
		return;
	if (color < 0) {
		color = m_linez->m_ballColor[ball];
		m_textures[ball].Clear();
		const TextureLookup *texture = m_linez->GetTexture(ball);
		if (texture)
			m_textures[ball] = *texture;
		m_textureChanged[ball] = false;
	} else {
		UsePlainTexture(ball);
		m_textureChanged[ball] = true;
	}
	m_linez->m_color[ball] = color;
}

void XBallz::SetIndivBallColor(int ball, int ramp)
{
	int color = -1;
	if (ramp >= 0) {
		int shade = 2;
		if (ColorRamps::IsInRamp(m_linez->m_ballColor[ball]))
			shade = ColorRamps::IndexInRamp(m_linez->m_ballColor[ball]);
		color = ColorRamps::ColorFromRamp(ramp, shade);
	}
	SetIndivBallIndex(ball, color);
}

void XBallz::SetGroupIndex(int area, int color)
{
	if (area == -1)
		return;
	m_areaColor[area] = color;
	for (int i = 0; i < m_owner->m_linez->GetAllBalls(); i++)
		if (m_linez->m_colorArea[i] == area)
			SetIndivBallIndex(i, color);
	Linez *linez = m_linez;
	if (area == linez->m_eyelid.m_area)
		linez->m_eyelid.SetColor(color);
}

void XBallz::SetGroupColor(int area, int ramp)
{
	if (area == -1)
		return;
	int color = ramp < 0 ? -1 : ColorRamps::ColorFromRamp(ramp, 2);
	m_areaColor[area] = color;
	for (int i = 0; i < m_owner->m_linez->GetAllBalls(); i++)
		if (m_linez->m_colorArea[i] == area)
			SetIndivBallColor(i, ramp);
	Linez *linez = m_linez;
	if (area == linez->m_eyelid.m_area)
		linez->m_eyelid.SetColor(color);
}

void XBallz::SetGroupBallIndex(int ball, int color)
{
	int area = m_linez->m_colorArea[ball];
	if (area >= 0)
		SetGroupIndex(area, color);
}

void XBallz::SetGroupBallColor(int ball, int ramp)
{
	int area = m_linez->m_colorArea[ball];
	if (area >= 0)
		SetGroupColor(area, ramp);
}

// While it lives, a pet has nothing on.
class StTakeOffClothes {
public:
	StTakeOffClothes(const Linez *linez) : m_linez(linez), m_ballz(0)
	{
		if (m_linez->m_clothing)
			m_ballz = m_linez->m_clothing->TakeOffAll();
	}
	~StTakeOffClothes()
	{
		if (m_ballz)
			m_linez->m_clothing->PutOnAll(*m_ballz, false);
	}

	const Linez *m_linez;
	XBallz *m_ballz;
};

void XBallz::RestoreBallzColor()
{
	StTakeOffClothes clothes(m_owner->m_linez);
	m_textureChanged.Clear();
	for (int i = 14; i >= 0; i--)
		m_areaColor[i] = -1;
	m_linez->m_color.Copy(m_linez->m_ballColor, 512);
	m_linez->m_eyelid.Restore();
	LoadTextures(false);
}

void XBallz::_loadColorInfo(const PetSavedColorInfo &info)
{
	EyelidInfo &eyelid = m_owner->m_linez->m_eyelid;
	int color = info.m_eyelidColor;
	if (color < 0)
		color = eyelid.m_color2;
	eyelid.m_color = color;
	m_textureChanged.Copy(info.m_textureChanged, 512);
	m_areaColor.Copy(info.m_areaColor, 15);
	for (int i = 0; i < 512; i++)
		if (info.m_textureChanged[i])
			m_owner->m_linez->m_color[i] = info.m_color[i];
}

void XBallz::SaveChangedColors(PetSavedColorInfo &info)
{
	StTakeOffClothes clothes(m_owner->m_linez);
	info.m_isSet = true;
	info.m_isChanged = false;
	info.m_eyelidColor = m_owner->m_linez->m_eyelid.GetColor();
	info.m_textureChanged.Copy(m_textureChanged, 512);
	info.m_areaColor.Copy(m_areaColor, 15);
	info.m_color.Copy(m_owner->m_linez->m_color, 512);
}

void XBallz::LoadChangedColors(const PetSavedColorInfo &info)
{
	StTakeOffClothes clothes(m_owner->m_linez);
	RestoreBallzColor();
	if (!info.m_isChanged && info.m_isSet) {
		_loadColorInfo(info);
		for (int i = 0; i < m_owner->m_linez->GetAllBalls(); i++) {
			if (m_textureChanged[i])
				UsePlainTexture(i);
		}
	}
}

void PetSavedColorInfo::StreamIn(istream &from)
{
	from.read((char *)&m_isSet, sizeof(m_isSet));
	from.read((char *)&m_isChanged, sizeof(m_isChanged));
	from.read((char *)&m_eyelidColor, sizeof(m_eyelidColor));
	int count;
	int i;
	from.read((char *)&count, sizeof(count));
	for (i = 0; i < count; i++)
		from.read((char *)&m_textureChanged[i], sizeof(bool));
	from.read((char *)&count, sizeof(count));
	for (i = 0; i < count; i++)
		from.read((char *)&m_areaColor[i], sizeof(int));
	from.read((char *)&count, sizeof(count));
	for (i = 0; i < count; i++)
		from.read((char *)&m_color[i], sizeof(int));
}

void PetSavedColorInfo::StreamOut(ostream &to) const
{
	to.write((const char *)&m_isSet, sizeof(m_isSet));
	to.write((const char *)&m_isChanged, sizeof(m_isChanged));
	to.write((const char *)&m_eyelidColor, sizeof(m_eyelidColor));
	int count = 512;
	int i;
	to.write((const char *)&count, sizeof(count));
	for (i = 0; i < count; i++)
		to.write((const char *)&m_textureChanged[i], sizeof(bool));
	count = 15;
	to.write((const char *)&count, sizeof(count));
	for (i = 0; i < count; i++)
		to.write((const char *)&m_areaColor[i], sizeof(int));
	count = 512;
	to.write((const char *)&count, sizeof(count));
	for (i = 0; i < count; i++)
		to.write((const char *)&m_color[i], sizeof(int));
}

// From a pet of Petz 3 or older, which keeps only the colours
void PetSavedColorInfo::ImportPetzIColor(int eyelidColor, const pfvector<int, const char *> &colors)
{
	m_areaColor.Set(-1);
	m_textureChanged.Clear();
	for (int i = colors.GetSize() - 1; i >= 0; i--) {
		if (colors[i] >= 0) {
			m_textureChanged[i] = true;
			m_color[i] = colors[i];
		}
	}
	m_isSet = true;
	m_eyelidColor = eyelidColor;
	m_isChanged = true;
}

int XBallz::HitTest(const XTRect<int, long> &rect, BallState &state, const XTPoint<int> &point)
{
	const BallFrameEx *frame = GetCartesianCoordinates(&state);
	int hit = -1;
	XTPoint<int> origin = MakePoint(rect.left - frame->m_bounds[0], rect.top - frame->m_bounds[1]);
	for (int i = m_owner->m_linez->GetAllBalls() - 1; i >= 0; i--) {
		int ball = m_zOrder[i];
		if (IsShown(ball) && !m_linez->m_omitted[ball]) {
			int radius = frame->m_radius[ball];
			int x = frame->m_balls[ball].x + origin.x;
			int y = frame->m_balls[ball].y + origin.y;
			if (point.x > x - radius && point.x < x + radius && point.y > y - radius && point.y < y + radius)
				{
					hit = ball;
					break;
				}
		}
	}
	return hit;
}

// The ball under the point that a thing to wear can go on, with some room around it; if none, the topmost one
int XBallz::HitTestForClothes(const XTRect<int, long> &rect, BallState &state, const XTPoint<int> &point, int room)
{
	const BallFrameEx *frame = GetCartesianCoordinates(&state);
	int hit = -1;
	XTPoint<int> origin = MakePoint(rect.left - frame->m_bounds[0], rect.top - frame->m_bounds[1]);
	for (int i = m_owner->m_linez->GetAllBalls() - 1; i >= 0; i--) {
		int ball = m_zOrder[i];
		if (IsShown(ball) && !m_linez->m_omitted[ball]) {
			int radius = frame->m_radius[ball];
			int x = frame->m_balls[ball].x + origin.x;
			int y = frame->m_balls[ball].y + origin.y;
			if (hit < 0 && point.x > x - radius && point.x < x + radius && point.y > y - radius && point.y < y + radius)
				hit = ball;
			if (m_linez->m_bodyAreas[ball] == 19 || m_linez->m_bodyAreas[ball] == 20
				|| m_linez->m_clothing && m_linez->m_clothing->m_covered[ball]) {
				radius += room;
				if (point.x > x - radius && point.x < x + radius && point.y > y - radius && point.y < y + radius)
					return ball;
			}
		}
	}
	return hit;
}

long XBallz::HitTestDistance(int ball, const XTRect<int, long> &rect, BallState &state, const XTPoint<int> &point)
{
	const BallFrameEx *frame = GetCartesianCoordinates(&state);
	const XPointRot3_16 &p = frame->m_balls[ball];
	XTVector3<int, long> at(p.x - frame->m_bounds[0] + rect.left, p.y - frame->m_bounds[1] + rect.top, p.z);
	XTVector3<int, long> q(point.x, point.y, 0);
	int x = at.x - q.x, y = at.y - q.y, z = at.z - q.z;
	return _fround(sqrt(x * x + y * y + z * z));
}

// The group of colours under the point: that of a spot, or else that of the ball
int XBallz::HitColorGroupTest(const XTRect<int, long> &rect, BallState &state, const XTPoint<int> &point)
{
	int ball = HitTest(rect, state, point);
	if (ball >= 0) {
	int i = m_linez->m_textureInfo[ball].m_paint.GetSize() - 1;
	if (i >= 0) {
		const BallFrameEx *frame = GetCartesianCoordinates(&state);
		XTPoint<int> origin = MakePoint(rect.left - frame->m_bounds[0], rect.top - frame->m_bounds[1]);
		for (; i >= 0; i--) {
			PaintBallInfo &paint = m_linez->m_textureInfo[ball].m_paint[i];
			int radius = frame->m_radius[ball];
			XTRect<int, long> bounds;
			bounds.Set(-radius, -radius, radius, radius);
			bounds += MakePoint(frame->m_balls[ball].x + origin.x, frame->m_balls[ball].y + origin.y);
			XTVector3<long, long> offset;
			CircleRenderBlock *block = paint.Update(bounds.right - bounds.left - 1, offset);
			sRotatePoint(offset, frame->m_balls[ball]);
			if (IsAHeadBall(ball))
				DoHeadRotation(offset, state.m_head, 0);
			sRotatePoint(offset, state.m_rotation);
			if (paint.CalcBounds(offset, bounds) && point.x >= block->m_rect.left && point.x < block->m_rect.right
				&& point.y >= block->m_rect.top && point.y < block->m_rect.bottom)
				return paint.m_48;
		}
	}
	return m_linez->m_colorArea[ball];
	}
	return -1;
}

static const int cMaxCircleDiameterActual = 127;	// true name

inline const int &minmax(const int &a, const int &low, const int &high)
{
	return a < low ? low : a > high ? high : a;
}

inline XTVector3<long, long> Average(const XTVector3<long, long> &a, const XTVector3<long, long> &b)
{
	XTVector3<long, long> c;
	c.x = (a.x + b.x) / 2;
	c.y = (a.y + b.y) / 2;
	c.z = (a.z + b.z) / 2;
	return c;
}

// guessed names
inline void Swap(int &a, int &b)
{
	b ^= a;
	a ^= b;
	b ^= a;
}

// Another shade of a colour, within its ramp
inline int AddShade(int color, int shade)
{
	if (ColorRamps::IsInRamp(color)) {
		int ramp = ColorRamps::RampIndexFromColor(color);
		color = minmax(color + shade, ramp * 10 + 10, ramp * 10 + 19);
	}
	return color;
}

inline void AddShade(RenderBlock &block, int shade) { block.m_color = AddShade(block.m_color, shade); }
// A texture can only be put on a colour of a ramp.
inline bool ApplyTexture(RenderBlock &block, XTexture *texture)
{
	if (texture && ColorRamps::IsInRamp(block.m_color)) {
		texture->SetRemap(block.m_color);
		block.m_texture = texture;
		block.m_textureAdd = texture->GetTextureOffset();
		block.m_addToLowOnly = texture->m_ramp >= 0;
		return true;
	}
	block.m_texture = 0;
	block.m_textureAdd = 0;
	block.m_addToLowOnly = false;
	return false;
}

// Sorts the balls: those behind first. Two change places only if they lie further apart than limit. The balls of
// the head get darker with the distance.
inline int ZShade(int z, double slope, int depth) { return _fround(z * 6 * slope / depth); }

void XBallz::ZOrder(const BallFrameEx *frame, int limit)
{
	int place[512];
	bool shaded = false;
	int middle = -1;
	int count = m_addCount + m_ballCount;
	int depth = frame->m_state.m_depth;
	if (m_linez->m_keyBalls[1] >= 0 && m_linez->m_keyBalls[8] >= 0 && depth) {
		shaded = true;
		middle = (frame->m_balls[m_linez->m_keyBalls[8]].z + frame->m_balls[m_linez->m_keyBalls[1]].z) / 2;
	}
	bool swapped;
	int i;
	do {
		swapped = false;
		for (i = 1; i < count; i++) {
			int a = m_zOrder[i - 1];
			int b = m_zOrder[i];
			if (frame->m_balls[b].z - frame->m_balls[a].z > limit) {
				m_zOrder[i] = a;
				m_zOrder[i - 1] = b;
				swapped = true;
			}
		}
	} while (swapped);
	double slope = m_linez->m_zShadeSlope * 0.02 + 2.2;
	for (i = 0; i < count; i++) {
		if (IsShown(i) && shaded) {
			int z = frame->m_balls[i].z - middle;
			int change = z - m_depth[i];
			if (change < 0)
				change = -change;
			if (change > 10) {
				m_zShade[i] = ZShade(z, slope, depth);
				if (m_zShade[i] > 6)
					m_zShade[i] = 6;
				if (m_zShade[i] < -6)
					m_zShade[i] = -6;
				m_depth[i] = z;
			}
		}
	}
	if (m_linez->m_keyBalls[0] >= 0 && m_linez->m_eye1 >= 0 && m_linez->m_eye2 >= 0 && m_linez->m_keyBalls[3] >= 0) {
		for (i = 0; i < count; i++)
			place[m_zOrder[i]] = i;
		// an eye that lies before the head is drawn after it
		if (frame->m_balls[m_linez->m_eye2].z < frame->m_balls[m_linez->m_keyBalls[0]].z
			&& place[m_linez->m_eye2] < place[m_linez->m_keyBalls[0]]) {
			m_zOrder[place[m_linez->m_eye2]] = m_linez->m_keyBalls[0];
			m_zOrder[place[m_linez->m_keyBalls[0]]] = m_linez->m_eye2;
			Swap(place[m_linez->m_keyBalls[0]], place[m_linez->m_eye2]);
		}
		if (frame->m_balls[m_linez->m_eye1].z < frame->m_balls[m_linez->m_keyBalls[0]].z
			&& place[m_linez->m_eye1] < place[m_linez->m_keyBalls[0]]) {
			m_zOrder[place[m_linez->m_eye1]] = m_linez->m_keyBalls[0];
			m_zOrder[place[m_linez->m_keyBalls[0]]] = m_linez->m_eye1;
			Swap(place[m_linez->m_keyBalls[0]], place[m_linez->m_eye1]);
		}
		if (m_linez->m_89e && m_linez->m_89d) {
			// jaw, key ball 6 and the tongue in this order
			int balls[4] = { m_linez->m_keyBalls[3], m_linez->m_keyBalls[6], m_linez->m_keyBalls[4], m_linez->m_keyBalls[5] };
			for (i = 0; i < 4; i++) {
				for (int j = 0; j < i; j++) {
					int a = balls[j];
					int b = balls[j + 1];
					if (place[a] > place[b]) {
						m_zOrder[place[a]] = b;
						m_zOrder[place[b]] = a;
						Swap(place[b], place[a]);
					}
				}
			}
		}
	}
}

inline void XBallz::GetBallRotation(XIntRotation &out, const BallState &state, int ball, const XPointRot3_16 &turn) const
{
	out.SetToIdentity();
	RotateBallPoint(out[0], state, ball, turn);
	RotateBallPoint(out[1], state, ball, turn);
	RotateBallPoint(out[2], state, ball, turn);
}
// The texture of a ball moves with the turning of the ball since the picture before.
void XBallz::SetBallTextureInfo(CircleRenderBlock &circle, const BallState &state, const pfvector<XPointRot3_16, char const *> &balls, int ball)
{
	if (ApplyTexture(circle, m_textures[ball].m_0)) {
		if (m_linez->m_textureInfo[ball].m_4) {
			XIntRotation now, turned;
			GetBallRotation(now, state, ball, balls[ball]);
			m_paintCache[ball].m_rotation.TransposeTimes(now, turned);
			m_paintCache[ball].m_step.x = turned[2][0] || turned[2][2] ? ArcTan(turned[2][2], turned[2][0]) : 0;
			m_paintCache[ball].m_step.y = turned[2][1] || turned[2][2] ? ArcTan(turned[2][2], turned[2][1]) : 0;
			m_paintCache[ball].m_scroll += m_paintCache[ball].m_step;
			m_paintCache[ball].m_rotation = now;
			circle.m_scroll = &m_paintCache[ball].m_scroll;
		} else
			circle.m_scroll = 0;
	}
}

// The spots on a ball
void XBallz::DrawPaintBallz(XDrawPort &port, int ball, const CircleRenderBlock &circle, const BallState &state,
	const pfvector<XPointRot3_16, char const *> &balls)
{
	int i = m_linez->m_textureInfo[ball].m_paint.GetSize() - 1;
	int size = circle.m_rect.right - circle.m_rect.left - 1;
	if (size < 4)
		return;
	for (; i >= 0; i--) {
		PaintBallInfo &paint = m_linez->m_textureInfo[ball].m_paint[i];
		XTVector3<long, long> offset;
		CircleRenderBlock *block = paint.Update(size, offset);
		RotateBallPoint(offset, state, ball, balls[ball]);
		if (paint.m_48 >= 0 && m_areaColor[paint.m_48] >= 0)
			block->m_color = m_areaColor[paint.m_48];
		AddShade(*block, m_zShade[ball]);
		if (paint.m_34 >= 0) {
			const TextureLookup *texture = &m_linez->m_textures[paint.m_34];
			if (texture) {
				if (ApplyTexture(*block, texture->m_0) && circle.m_scroll && block->m_scroll)
					*block->m_scroll += m_paintCache[ball].m_step;
			}
		}
		paint.DrawIt(port, offset, circle);
	}
}

// The lines that end at a ball and are not drawn yet
void XBallz::DrawAllLines(XDrawPort *port, const BallState *state, const BallFrameEx *frame, pfarray<bool, 512> &isLineDrawn, int ball,
	const XTPoint<int> &origin)
{
	if (g_ShlGlobals->m_veryFastRender || m_09c8)
		return;
	for (int i = m_linez->m_linesOfBall[ball].m_count - 1; i >= 0; i--) {
		int line = m_linez->m_linesOfBall[ball].m_lines[i];
		if (!isLineDrawn[line] && (!m_linez->m_lines[line].m_24 || (m_isDrawn[m_linez->m_lines[line].m_start] && m_isDrawn[m_linez->m_lines[line].m_end]))) {
			DoDrawLine(port, state, frame, line, origin);
			isLineDrawn[line] = true;
		}
	}
}

void XBallz::DrawAllWhiskers(XDrawPort *port, const BallState &state, const BallFrameEx *frame, int ball, const XTPoint<int> &origin)
{
	WhiskerRenderBlock whisker;
	whisker.m_index = state.m_whiskerTick;
	whisker.m_from.x = frame->m_balls[ball].x + origin.x;
	whisker.m_from.y = frame->m_balls[ball].y + origin.y;
	for (int i = m_linez->m_ballsOfBall[ball].m_count - 1; i >= 0; i--) {
		const WhiskerInfo &info = m_linez->m_whiskers[m_linez->m_ballsOfBall[ball].m_balls[i]];
		whisker.m_to.x = frame->m_balls[info.m_end].x + origin.x;
		whisker.m_to.y = frame->m_balls[info.m_end].y + origin.y;
		whisker.m_color = info.m_8;
		port->XDrawWhiskerLine(whisker);
	}
}

// The first ball in the order of drawing that lies before z
int XBallz::GetZDepthBall(BallState *state, int z)
{
	const BallFrameEx *frame = GetCartesianCoordinates(state);
	int count = m_addCount + m_ballCount;
	int ball = 0;
	ZOrder(frame, 4);
	for (int i = 0; i < count; i++) {
		ball = m_zOrder[i];
		if (frame->m_balls[ball].z < z + state->m_clipZ)
			return ball;
	}
	return ball;
}

// Copies the picture around m_clipRect
void XBallz::Clip(BallState &state, const XTRect<int, long> &rect, XDrawPort &from, XDrawPort &to) const
{
	XTRect<int, long> r;
	r = rect;
	r.bottom = state.m_clipRect.top;
	from.XCopyBits(&to, &r, &r, (BrushType)0);
	r = rect;
	r.top = state.m_clipRect.bottom;
	from.XCopyBits(&to, &r, &r, (BrushType)0);
	r = rect;
	r.bottom = state.m_clipRect.bottom;
	r.top = state.m_clipRect.top;
	r.right = state.m_clipRect.left;
	from.XCopyBits(&to, &r, &r, (BrushType)0);
	r = rect;
	r.bottom = state.m_clipRect.bottom;
	r.top = state.m_clipRect.top;
	r.left = state.m_clipRect.right;
	from.XCopyBits(&to, &r, &r, (BrushType)0);
}

void XBallz::DisplayBallzFrame(XDrawPort *port, const XTRect<int, long> *rect, BallState *state)
{
	CircleRenderBlock circle = CircleRenderBlock((RenderMode)m_linez->m_circleRenderMode);
	int headBalls = 0;
	bool isHeadBegun = false;
	int count = m_addCount + m_ballCount;
	const BallFrameEx *frame = GetCartesianCoordinates(state);
	bool isClipDone = false;
	XDrawPort *behind = 0;
	if (rect->left < rect->right && rect->top < rect->bottom) {
		if (state->m_isClipped) {
			XTRect<int, long> r = MakeRect(0, 0, rect->right - rect->left, rect->bottom - rect->top);
			behind = new XDrawPort;
			behind->XInitPort(&r, 8, false, true, false);
			behind->SetOrigin(-rect->left, -rect->top);
			behind->XCopyBits(port, rect, rect, (BrushType)0);
		}
		XTPoint<int> origin = MakePoint(rect->left - frame->m_bounds[0], rect->top - frame->m_bounds[1]);
		pfarray<bool, 512> isLineDrawn;
		isLineDrawn.SetNull();
		m_isDrawn.SetNull(count);
		if (m_isZOrderNew) {
			ZOrder(frame, 0);
			m_isZOrderNew = false;
		} else
			ZOrder(frame, 4);
		for (int i = 0; i < count; i++) {
			int ball = m_zOrder[i];
			if (m_linez->IsAHeadBall(ball)) {
				headBalls++;
				if (!isHeadBegun) {
					isHeadBegun = true;
					if (state->m_stacked->m_0c)
						state->m_stacked->m_0c->DrawStacked(port, (EStackDraw)1);
				}
				if (headBalls == m_linez->m_headBalls && state->m_stacked->m_0c)
					state->m_stacked->m_0c->DrawStacked(port, (EStackDraw)2);
			}
			if (!IsShown(ball))
				continue;
			bool isEye = ball == m_linez->m_eye1 || ball == m_linez->m_eye2;
			if (ball == m_linez->m_iris1 || ball == m_linez->m_iris2)
				continue;
			if (m_linez->m_omitted[ball]) {
				if (ball < state->m_stacked->m_sprites.GetSize() && state->m_stacked->m_sprites[ball])
					state->m_stacked->m_sprites[ball]->DrawStacked(port, (EStackDraw)0);
				continue;
			}
			int radius = frame->m_radius[ball];
			if (radius <= 0 || m_linez->m_bodyAreas[ball] == 14)
				continue;
			if (state->m_isClipped && !isClipDone && frame->m_balls[ball].z < state->m_clipZ + state->m_clipBase) {
				isClipDone = true;
				Clip(*state, *rect, *behind, *port);
			}
			XTPoint<int> center = origin;
			center.x += frame->m_balls[ball].x;
			center.y += frame->m_balls[ball].y;
			circle.m_rect = MakeRect(center.x - radius, center.y - radius, center.x + radius, center.y + radius);
			if (m_linez->m_linesOfBall[ball].m_count > 0)
				DrawAllLines(port, state, frame, isLineDrawn, ball, origin);
			if (state->m_eyeGrow && isEye) {
				circle.m_rect.left -= state->m_eyeGrow;
				circle.m_rect.top -= state->m_eyeGrow;
				circle.m_rect.right += state->m_eyeGrow;
				circle.m_rect.bottom += state->m_eyeGrow;
			}
			circle.m_type = m_linez->m_outline[ball];
			if (isEye)
				circle.m_color = m_linez->m_color[ball];
			else
				circle.m_color = AddShade(m_linez->m_color[ball], m_zShade[ball]);
			circle.m_outline = m_linez->m_outlineColor[ball];
			circle.m_fuzz = m_linez->m_extraFuzz[ball] + m_linez->m_fuzz[ball];
			SetBallTextureInfo(circle, *state, frame->m_balls, ball);
			if (g_ShlGlobals->m_fastRender)
				circle.m_texture = 0;
			if (port->XFillCircleEx(&circle)) {
				if (m_linez->m_textureInfo[ball].m_paint.GetSize() > 0)
					DrawPaintBallz(*port, ball, circle, *state, frame->m_balls);
				if (isEye)
					DrawEyeball(port, frame, state, ball, circle, radius, center);
				if (m_linez->m_ballsOfBall[ball].m_count > 0)
					DrawAllWhiskers(port, *state, frame, ball, origin);
			}
			m_isDrawn[ball] = true;
			if (ball < state->m_stacked->m_sprites.GetSize() && state->m_stacked->m_sprites[ball])
				state->m_stacked->m_sprites[ball]->DrawStacked(port, (EStackDraw)0);
			if (m_linez->m_linesOfBall[ball].m_24 && m_linez->m_linesOfBall[ball].m_count > 0)
				DrawAllLines(port, state, frame, isLineDrawn, ball, origin);
		}
		if (state->m_isClipped && !isClipDone)
			Clip(*state, *rect, *behind, *port);
		delete behind;
	}
}

// The place of the head in the picture
void XBallz::GetHeadRectBounds(const XTRect<int, long> *rect, XTRect<int, long> *bounds, BallState *state)
{
	int count = m_addCount + m_ballCount;
	const BallFrameEx *frame = GetCartesianCoordinates(state);
	bounds->SetNull();
	XTPoint<int> origin = MakePoint(rect->left - frame->m_bounds[0], rect->top - frame->m_bounds[1]);
	for (int i = 0; i < count; i++) {
		int ball = m_zOrder[i];
		if (IsShown(ball) && !m_linez->m_omitted[ball]) {
			int radius = frame->m_radius[ball];
			if (radius > 0 && m_linez->IsAHeadBall(ball)) {
				XTPoint<int> center = origin;
				center.x += frame->m_balls[ball].x;
				center.y += frame->m_balls[ball].y;
				XTRect<int, long> r;
				r.Set(center.x - radius, center.y - radius, center.x + radius, center.y + radius);
				bounds->Accumulate(r);
			}
		}
	}
}

// Turns a direction as the eyes are turned
void XBallz::CalcEyeDir(XTVector3<long, long> &dir, const BallState &state, const pfvector<XPointRot3_16, char const *> &balls)
{
	XTVector3<long, long> dir2 = dir;
	XTVector3<long, long> dir1 = dir;
	RotateBallPoint(dir2, state, m_linez->m_eye2, balls[m_linez->m_eye2]);
	RotateBallPoint(dir1, state, m_linez->m_eye1, balls[m_linez->m_eye1]);
	dir = Average(dir2, dir1);
}

// The iris and the lid of an eye
// Guessed names. That there are two functions, one with the turned axis of both eyes and one with the tilt of an axis,
// shows in what DrawEyeball calls: with them all its calls and the size of its stack are right.
// Not a member only because a new name in XBallz.h, which all files see, makes object 133 incomplete.
inline XTVector3<long, long> EyeAxis(const XBallz &ballz, long x, long y, long z, const BallFrameEx *frame, const BallState &state)
{
	XTVector3<long, long> second(x, y, z), first(x, y, z);
	ballz.RotateBallPoint(second, state, ballz.m_linez->m_eye2, frame->m_balls[ballz.m_linez->m_eye2]);
	ballz.RotateBallPoint(first, state, ballz.m_linez->m_eye1, frame->m_balls[ballz.m_linez->m_eye1]);
	return Average(second, first);
}

inline int Tilt(const XTVector3<long, long> &p) { return ArcTan(_fround(sqrt(p.x * p.x + p.y * p.y)), p.z); }

void XBallz::DrawEyeball(XDrawPort *port, const BallFrameEx *frame, const BallState *state, int ball, const CircleRenderBlock &eye,
	int radius, const XTPoint<int> &center)
{
	int iris = ball == m_linez->m_eye2 ? m_linez->m_iris2 : m_linez->m_iris1;
	int lid = ball == m_linez->m_eye2 ? state->m_eyelidLeft : state->m_eyelidRight;
	lid = minmax(lid, 0, 100);
	XTPoint<int> look = MakePoint(frame->m_balls[iris].x - frame->m_balls[ball].x, frame->m_balls[iris].y - frame->m_balls[ball].y);
	switch (state->m_0088) {
	case 1:
		look.x += state->m_eyeTargetX;
		look.y += state->m_eyeTargetY;
		break;
	case 2:
		look.x = look.y = 0;
		break;
	}
	if (look.x || look.y) {
		// the iris stays within the eye
		double length = sqrt(look.x * look.x + look.y * look.y);
		if (length > radius) {
			double f = radius / length;
			look.x = (int)(look.x * f);
			look.y = (int)(look.y * f);
		}
	}
	CircleRenderBlock circle((RenderMode)m_linez->m_circleRenderMode);
	int irisRadius = frame->m_radius[iris];
	circle.m_rect = MakeRect(-irisRadius, -irisRadius, irisRadius, irisRadius);
	circle.m_rect += MakePoint(center.x + look.x, center.y + look.y);
	circle.m_type = m_linez->m_outline[iris];
	circle.m_color = m_linez->m_color[iris];
	circle.m_outline = m_linez->m_outlineColor[iris];
	circle.m_clip = &eye;
	circle.m_fuzz = m_linez->m_fuzz[iris];
	if (lid == 0) {
		port->XFillCircleEx(&circle);
		return;
	}
	XTVector3<long, long> up = EyeAxis(*this, 0, 256, 0, frame, *state);
	XTVector3<long, long> side = EyeAxis(*this, 256, 0, 0, frame, *state);
	int tilt = Tilt(up) * 4;
	int part = abs(tilt);
	int angle;
	if (part <= 64)
		angle = -ArcTan(up.y, up.x);
	else if (part >= 192)
		angle = ArcTan(side.x, side.y);
	else {
		int upAngle = ArcTan(up.y, up.x);
		angle = (ArcTan(side.x, side.y) * part - upAngle * (256 - part)) / 256;
	}
	int open = 100 - lid;
	int lidTilt = (ball == m_linez->m_eye2 ? state->m_eyelidTiltLeft : -state->m_eyelidTiltRight) * open / 100;
	if (abs(lidTilt) <= 9) {
		int turn = Tilt(side);
		if (lidTilt <= 0)
			turn = -turn;
		int more = (turn + 27) * lidTilt / 27 - turn / 3;
		angle += more;
		if (more > 0)
			lid = _fround(lid * (1.0f + abs(more * 3) * open * open * 1.5625e-6f));
	} else
		angle += lidTilt;
	lid = minmax(lid + (100 - lid) * tilt / 256, 1, 100);
	angle = NormalizeAngleFunc(angle);
	double nx = sin(angle * M_RAD_PER_ANG);
	double ny = -cos(angle * M_RAD_PER_ANG);
	int cut = (eye.m_rect.bottom - eye.m_rect.top) * lid / 100;
	double room = -(look.x * nx + look.y * ny + (cut - radius));
	if (room < 0) {
		// the lid pushes the iris down
		look.x += _fround(room * nx);
		look.y += _fround(room * ny);
		circle.m_rect = MakeRect(-irisRadius, -irisRadius, irisRadius, irisRadius);
		circle.m_rect += center;
		circle.m_rect += MakePoint(look.x, look.y);
	}
	port->XFillCircleEx(&circle);
	circle.m_rect = eye.m_rect;
	circle.m_color = m_linez->m_eyelid.m_color;
	circle.m_outline = 0xf4;
	circle.m_fuzz = 0;
	circle.m_clip = 0;
	circle.m_type = -4;
	circle.m_angle = angle;
	circle.m_cut = cut;
	port->XFillCircleEx(&circle);
}

void XBallz::DoDrawLine(XDrawPort *port, const BallState *state, const BallFrameEx *frame, int line, const XTPoint<int> &origin)
{
	const LinezInfo &info = m_linez->m_lines[line];
	int start = info.m_start;
	int end = info.m_end;
	LineRenderBlock block = LineRenderBlock((RenderMode)m_linez->m_lineRenderMode);
	if (!IsShown(start) || !IsShown(end) || m_linez->m_omitted[start] || m_linez->m_omitted[end]
		|| frame->m_radius[start] <= 0 || frame->m_radius[end] <= 0)
		return;
	block.m_from.x = frame->m_balls[start].x + origin.x - 1;
	block.m_from.y = frame->m_balls[start].y + origin.y - 1;
	block.m_to.x = frame->m_balls[end].x + origin.x - 1;
	block.m_to.y = frame->m_balls[end].y + origin.y - 1;
	if (block.m_from.x == block.m_to.x && block.m_from.y == block.m_to.y)
		return;
	block.m_fromWidth = Min(frame->m_radius[start] * 2 - 1, cMaxCircleDiameterActual);
	block.m_toWidth = Min(frame->m_radius[end] * 2 - 1, cMaxCircleDiameterActual);
	block.m_fromWidth = info.m_startThickness * block.m_fromWidth / 100;
	block.m_toWidth = info.m_endThickness * block.m_toWidth / 100;
	if (block.m_fromWidth < 1 && block.m_toWidth < 1)
		return;
	block.m_fromWidth = Max(block.m_fromWidth, 1);
	block.m_toWidth = Max(block.m_toWidth, 1);
	block.m_color = info.m_color;
	block.m_outline = info.m_leftColor;
	block.m_right = info.m_rightColor;
	block.m_kind = info.m_20;
	if (block.m_color >= 0 && !m_textureChanged[start] && !m_textureChanged[end])
		block.m_color = AddShade(block.m_color, (m_zShade[end] + m_zShade[start]) / 2);
	else {
		// the colour of one of the balls
		int ball = block.m_color == -1 ? start : end;
		block.m_color = m_linez->m_color[ball];
		block.m_color = AddShade(block.m_color, (m_zShade[end] + m_zShade[start]) / 2);
		ApplyTexture(block, m_textures[ball].m_0);
	}
	block.m_fuzz = info.m_fuzz;
	if (g_ShlGlobals->m_fastRender)
		block.m_texture = 0;
	port->XDrawLine(&block);
}

// A picture of the pet as a file has it. rect: where the pet stands, view: the part that is wanted, 0: all of it;
// behind and before: what is drawn before and after it
// Guessed names; that there are functions of about this cost shows in what is called at the end of Snapshot.
inline void WidenToFour(XTRect<int, long> &r)
{
	int width = r.right - r.left;
	if (width % 4)
		r.right = r.left + width / 4 * 4 + 4;
}
inline void DrawInto(XSprite *sprite, XDrawPort *port)
{
	XTRect<int, long> r = sprite->GetDrawRect();
	sprite->Draw(&r, &r, port, (EStackDraw)0);
}
void *XBallz::Snapshot(const BallState *state, const XTRect<int, long> *rect, const XTRect<int, long> *view, int background,
	XSprite *behind, XSprite *before)
{
	BallState copy(*state);
	XDrawPort *port = 0;
	void *picture;
	try {
		XTRect<int, long> place, part;
		if (rect) {
			if (!view) {
				place = *rect;
				place.ZeroBase();
				part = place;
			} else {
				part = *view;
				place = *rect;
				WidenToFour(part);
			}
		} else {
			GetCartesianCoordinates(&copy);
			place = copy.m_bounds;
			place.ZeroBase();
			WidenToFour(place);
			part = place;
		}
		XTRect<int, long> size;
		size.left = 0;
		size.top = 0;
		size.right = part.right - part.left + 32;
		size.bottom = part.bottom - part.top + 32;
		port = new XDrawPort;
		port->XInitPort(&size, 8, true, true, true);
		port->SetOrigin(-part.left, -part.top);
		port->XFillRect(part, background);
		if (behind)
			DrawInto(behind, port);
		DisplayBallzFrame(port, &place, &copy);
		if (before)
			DrawInto(before, port);
		picture = port->MakePictureFromBuffer(part);
	}
	catch (ErrorType) {
		delete port;
#line 3411
		PETZ_THROW(XApex::theirError);
	}
	delete port;
	return picture;
}


// Half the width of a ball or line in dots. Defined behind DoDynamicBallSizeMods, which calls it.
inline long XBallz::CalcHalfWidth(int scale, long size, bool drawSmall)
{
	long half = (scale * size) >> 9;
	if (drawSmall && half <= 0 && size > 0)
		half = 1;
	return half;
}
