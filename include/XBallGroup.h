// The files with the frames of the balls: .bhd (the list) and .bdt (the frames). Names of the classes true, of the
// structures and fields guessed, the name of this header too. Read by XBallz.cpp, XCatz.cpp and XDogz.cpp.
#ifndef XBALLGROUP_H
#define XBALLGROUP_H

#include "XMemory.h"
#include "XDLink.h"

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

#endif
