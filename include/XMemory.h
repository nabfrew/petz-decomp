// A block of memory of Windows, from a resource, a file or empty. It can be read like a file.
// Names of functions true, of fields and parameters guessed.
#ifndef XMEMORY_H
#define XMEMORY_H

#include "XLibraryList.h"

class XMemory {
public:
	XMemory(const XLibraryList *libraries = 0);
	virtual ~XMemory();
	virtual void XAllocate(long size, unsigned int flags);	// flags: 1 zeroed, 2 purgable
	virtual void FreeMyMemory();
	void *XLockClear();
	// flags: 4 one byte more, 8 only from a file, 0x10 only from a resource
	ErrorType TestLoadFromFile(const char *name, const char *mode, unsigned int flags);
	ErrorType XLoadFromFile(const char *name, const char *mode, unsigned int flags, bool mustThrow);
	ErrorType XReallyLoadFromFile(const char *name, const char *mode, unsigned int flags);
	ErrorType XReallyLoadFromResource(const char *name, const char *mode, unsigned int flags);
	static void XFindNamedResource(const char *name, HINSTANCE *instance, HRSRC *resource, const HINSTANCE *instances);
	ErrorType XLoadResource(const char *type, int id, unsigned int flags, bool mustThrow);
	void *XLock(bool, bool);	// neither is looked at
	void XUnlock();
	bool MarkPurgable(bool purgable);
	void FreeLibraryList();
	void SetLibraryList(const XLibraryList *libraries);
	void StreamOut(ostream &to);
	void StreamIn(istream &from);

	unsigned int fread(void *to, unsigned int size, unsigned int count);
	int ftell();
	int fseek(int offset, int from);
	char *fgets(char *to, unsigned int size);
	void rewind();

	void *GetPointer() const { return m_pointer; }	// guessed name
	long GetSize() const { return m_size; }	// guessed name
	const XLibraryList *GetLibraryList() const { return m_libraries; }	// guessed name

protected:
	void *m_pointer;	// 0x04  while it is locked
	long m_size;		// 0x08
	int m_locks;		// 0x0c
	bool m_10;		// only ever set to false
	int m_position;		// 0x14  of fread and fgets
public:	// guessed: XTexture looks at it, by a name of its own or directly
	HGLOBAL m_handle;	// 0x18
private:
	XLibraryList *m_libraries;	// 0x1c  a copy of its own
};

#endif
