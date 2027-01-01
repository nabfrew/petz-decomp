// Lists of DLLs to look for resources in. Names of classes and functions are true, fields guessed.
#ifndef XLIBRARYLIST_H
#define XLIBRARYLIST_H

#include "PfVector.h"

class XLibraryList {
public:
	virtual ~XLibraryList() {}
	virtual HINSTANCE const *GetInstanceList() const = 0;
	virtual XLibraryList *Clone() const = 0;
	static void s_FreeDLLs();
	static pfvector<HINSTANCE, const char *> s_DLLsToFree;
};

// Empty: XLibraryListSmall::Clone copies it as one byte, and that class's own fields begin at the same place.
// Whether it has a constructor of its own is not proven either way.
class DebugInfo {
};

// A list of one or two DLLs. Copies are linked in a ring; the last of them has the DLLs freed.
class XLibraryListSmall : public XLibraryList, public XDLink, public DebugInfo {
public:
	XLibraryListSmall(HINSTANCE first, HINSTANCE second)
	{
		HINSTANCE *list = m_instances.m_list;
		list[0] = first;
		list[1] = second;
		list[2] = 0;
	}
	XLibraryListSmall(const XLibraryListSmall &other) : DebugInfo(other), m_instances(other.m_instances) { AttachTo((XDLink &)other); }
	virtual ~XLibraryListSmall();
	virtual HINSTANCE const *GetInstanceList() const { return m_instances.m_list; }
	virtual XLibraryList *Clone() const { return new XLibraryListSmall(*this); }
private:
	struct Instances { HINSTANCE m_list[3]; } m_instances;	// 0x10  guessed form
};

class XLibraryListLarge : public XLibraryList {
public:
	XLibraryListLarge(const XLibraryList *list, int size);
	XLibraryListLarge(const XLibraryListLarge &other);
	virtual ~XLibraryListLarge();
	XLibraryListLarge &Append(const XLibraryList *list);
	virtual HINSTANCE const *GetInstanceList() const { return m_instances.m_data; }
	virtual XLibraryList *Clone() const { return new XLibraryListLarge(*this); }
private:
	pfvector<XLibraryList *, const char *> m_lists;		// 0x04
	pfvector<HINSTANCE, const char *> m_instances;		// 0x10
};

#endif
