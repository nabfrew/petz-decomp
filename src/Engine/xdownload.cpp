// What stands in DLLs: toys, breeds and scenes, and the program's own new and delete.
#include "PetzCommon.h"
#include "xdownload.h"
#include "XMemory.h"
#include "ShlGlobals.h"
#include "DownloadInfo.h"
#include "Filmstrip.h"
#include "XStruct.h"

// The types of the functions in the DLLs. Names guessed; the functions' names stand in s_ProcName.
typedef XDownload *(*NewProc)(const LoadInfo &, XLibraryList *);
typedef void (*GetLoadInfoProc)(pfvector<LoadInfo, const char *> &, ELoadType, const char *, XLibraryList *);

// What a DLL holds: its resource 1003 of type 10. Guessed names.
struct DllItem {
	char m_text[0x20];
	char m_file[0x20];
	int m_id;		// 0x40
	unsigned long m_flags;	// 0x44
};

struct DllTable {
	int m_count;
	DllItem m_items[1];
};

const char *XDownload::s_ProcName[5] = { "GetSprite", "GetSprite", "GetSprite", "GetFilmstrip", "GetSprite" };
HINSTANCE XDownload::s_NullLibInstance;
HINSTANCE XDownloadBase::s_NullLibInstance;

XDownload::XDownload()
{
	m_libraries = 0;
}

XDownload::~XDownload()
{
	SafeDelete(m_libraries);
}

void XDownload::InitDownload(const LoadInfo &info, XLibraryList *libraries)
{
	DoInitDownload(info, libraries);
}

void XDownload::DoInitDownload(const LoadInfo &info, XLibraryList *libraries)
{
	m_libraries = libraries;
}

const SOldDLLEntry *XDownload::GetOldEntry(const char *name)
{
	return 0;
}

XDownload *XDownload::DLLNew(ELoadType type, const char *name, int index)
{
	XDownload *made = 0;
	const LoadInfo *info = DownloadInfo::FindLoadInfo(type, DownloadInfo::_MatchByDLL(name, index));
	if (!info) {
		dprintf("#### ERROR: DownloadInfo::FindLoadInfo(%s/%d) failed", name, index);
		return 0;
	}
	if (info->m_type == 1)
		type = (ELoadType)1;
	HINSTANCE library = g_ShlGlobals->LoadAndCheckLibrary(name, false, -1, -1);
	if (library) {
		NewProc proc = (NewProc)GetProcAddress(library, s_ProcName[type]);
		if (proc)
			made = proc(*info, new XLibraryListSmall(library, 0));
		else
			FreeLibrary(library);
	}
	return made;
}

void XDownload::GetLoadInfoFromDLL(pfvector<LoadInfo, const char *> &infos, ELoadType type, const char *file)
{
	HINSTANCE library = g_ShlGlobals->LoadAndCheckLibrary(file, false, -1, -1);
	if (library) {
		GetLoadInfoProc proc = (GetLoadInfoProc)GetProcAddress(library, "GetLoadInfo");
		if (proc)
			proc(infos, type, file, new XLibraryListSmall(library, 0));
		else
			FreeLibrary(library);
	}
}

bool XDownload::GetDefaultLoadInfoFromDLL(pfvector<LoadInfo, const char *> &infos, ELoadType type, const char *file,
	XLibraryList *libraries)
{
	LoadInfo info;
	XMemory memory(libraries);
	char name[0x104];

	info.m_type = type;
	info.m_count = 0;
	strcpy(info.m_displayName, file);
	const HINSTANCE *list = libraries->GetInstanceList();
	HINSTANCE library = *list;
	LoadString(library, 1000, info.m_file, sizeof info.m_file);
	LoadString(library, 1001, info.m_baseName, sizeof info.m_baseName);
	if (!LoadString(library, 1004, info.m_name, sizeof info.m_name))
		strcpy(info.m_name, info.m_baseName);
	if (memory.XLoadResource((const char *)10, 1003, 0, false) != 0)
		return false;
	DllTable *table = (DllTable *)memory.XLock(false, false);
	if (table->m_count < 1 || memory.GetSize() != table->m_count * sizeof(DllItem) + 4)
		return false;
	info.m_id = (short)table->m_items[0].m_id;
	if (_stricmp(GetFilenameWOExtension(name, file), info.m_baseName) != 0)
		return false;
	for (int i = 0; i < infos.GetSize(); i++)
		if (infos[i].m_id == info.m_id)
			return false;
	if (type == 2) {
		GetExtension(name, file);
		bool isClothing = info.IsClothingSpec();
		if ((_stricmp(name, ".toy" + 1) == 0 && isClothing) || (_stricmp(name, ".clo" + 1) == 0 && !isClothing))
			return false;
	}
	info.m_flags = table->m_items[0].m_flags;
	if (!(info.m_flags & 1) && g_ShlGlobals && !g_ShlGlobals->m_30)
		return false;
	infos.AppendAllocate() = info;
	for (i = 1; i < table->m_count; i++) {
		info.ExtraToyDllItem(table->m_items[i].m_file, table->m_items[i].m_id, table->m_items[i].m_flags);
		infos.Append(info);
	}
	memory.XUnlock();
	return true;
}

Filmstrip *XDownload::GetFilmstripFromDLL(const char *name, XLibraryList *libraries)
{
	Filmstrip *filmstrip = 0;
	const char *toy = name + 7;
	char file[0x104] = "\0";
	sprintf(file, "%s%s\\%s_Away.flm", "\\Art\\Sprites\\Toyz\\", toy, toy);
	try {
		filmstrip = new Filmstrip(libraries);
		filmstrip->LoadFilmstrip(file);
		filmstrip->FreeLibraryList();
	} catch (ErrorType) {
		SafeDelete(filmstrip);
		XApex::ClearError();
	}
	delete libraries;
	return filmstrip;
}

#line 352
void *PetzNew(unsigned int size)
{
	void *p = calloc(max(1U, size), 1);

	if (!p) { sprintf(XApex::theirErrorParamString1, "%ld", size); PETZ_THROW(1) }
	return p;
}

void PetzDelete(void *p)
{
	free(p);
}

void *operator new(unsigned int size) { return PetzNew(size); }
void operator delete(void *p) { PetzDelete(p); }
