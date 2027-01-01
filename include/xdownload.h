// What the toys, breeds and scenes in DLLs have in common.
// Names of functions and types true, of fields guessed; m_xxxx: its place, use not known.
// The names of the file and of the class are true.
#ifndef XDOWNLOAD_H
#define XDOWNLOAD_H

#include "PfVector.h"
#include "XLibraryList.h"

class Filmstrip;
class LoadInfo;
enum ELoadType;
struct SOldDLLEntry;

// Base of goals, plans and states: which DLLs they come from. Its static stands in the data of xdownload.cpp.
class XDownloadBase {
public:
	XDownloadBase() : m_libraries(0) {}
	XDownloadBase(const XDownloadBase &other) : m_libraries(other.m_libraries ? other.m_libraries->Clone() : 0) {}
	virtual ~XDownloadBase() { SafeDelete(m_libraries); }
	XDownloadBase &SetLibraryList(const XLibraryList *libraries)
	{
		SafeDelete(m_libraries);
		m_libraries = libraries ? libraries->Clone() : 0;
		return *this;
	}

	static HINSTANCE s_NullLibInstance;

private:
	XLibraryList *m_libraries;	// 0x04
};

class XDownload {
public:
	virtual ~XDownload();	// 0x000
	virtual void DoInitDownload(const LoadInfo &, XLibraryList *);	// 0x004
	XDownload();
	void InitDownload(const LoadInfo &, XLibraryList *);
	static const SOldDLLEntry *GetOldEntry(const char *);
	static XDownload *DLLNew(ELoadType, const char *, int);
	static void GetLoadInfoFromDLL(pfvector<LoadInfo, const char *> &, ELoadType, const char *);
	static bool GetDefaultLoadInfoFromDLL(pfvector<LoadInfo, const char *> &, ELoadType, const char *, XLibraryList *);
	static Filmstrip *GetFilmstripFromDLL(const char *, XLibraryList *);
	static const char *s_ProcName[5];	// by ELoadType: the function of the DLL that makes one
	static HINSTANCE s_NullLibInstance;
	static char *s_GetResourceTag(HINSTANCE instance, char *text, unsigned int size)
	{
		if (LoadString(instance, 1002, text, size) <= 0) {
			*text = 0;
			return 0;
		}
		return text;
	}

	// guessed names: the DLL that this comes from, and its short name for files
	HINSTANCE GetInstance() const { return *(m_libraries ? m_libraries->GetInstanceList() : &s_NullLibInstance); }
	char *GetResourceTag(char *text, unsigned int size) const { return s_GetResourceTag(*(m_libraries ? m_libraries->GetInstanceList() : &s_NullLibInstance), text, size); }
	// guessed name, shown to be an inline by Sprite_Prop::InitProp (registers)
	XLibraryList *GetLibraryList() const { return m_libraries; }

	XLibraryList *m_libraries;	// 0x0004
};

#endif
