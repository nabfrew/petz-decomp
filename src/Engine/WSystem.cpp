// Memory of Windows, files and keys.
#include "PetzCommon.h"
#include "XMemory.h"
#include "ShlGlobals.h"
#include "DlgGlobals.h"
#include "SSvGlobals.h"
#include "WarnErr.h"
#include <mmreg.h>
#include <msacm.h>
#include <sys/types.h>
#include <sys/stat.h>

static const long c_MagicXMemoryStreamNumber = 0x15aa7;

const char XSystem::s_FilterChars[] = "\\/:*?<>|\"";

bool XSystem::Stat(const char *name, struct _stat &info)
{
	char copy[MAX_PATH];
	const char *path = name;
	if (path[strlen(path) - 1] == '\\') {
		path = strcpy(copy, path);
		copy[strlen(copy) - 1] = 0;
	}
	return _stat(path, &info) == 0;
}

bool XSystem::DoesDirectoryExist(const char *path)
{
	struct _stat info;
	return Stat(path, info) && (info.st_mode & _S_IFDIR);
}

bool XSystem::DoesFileExist(const char *path)
{
	struct _stat info;
	return Stat(path, info) && !(info.st_mode & _S_IFDIR);
}

bool XSystem::NonTestingKeyIsPressed(int key)
{
	if (!(GetAsyncKeyState(key) & 0x8000))
		return false;
	HWND window = GetForegroundWindow();
	if (!window)
		return false;
	return GetWindowThreadProcessId(window, 0) == GetCurrentThreadId() ? true : false;
}

char *XSystem::StripTrailingBlanksAndNonLegalChars(char *text)
{
	int to = 0;
	StripTrailingBlanks(text);
	int length = strlen(text);
	for (int i = 0; i < length; i++)
		if (!strchr(s_FilterChars, text[i]))
			text[to++] = text[i];
	text[to] = 0;
	return text;
}

mystring XSystem::basename(const char *path, int end)
{
	char name[MAX_PATH];
	char *slash = strrchr(path, '\\');
	if (slash && slash[1])
		strcpy(name, slash + 1);
	else
		strcpy(name, path);
	if (end != -1) {
		char *dot = strrchr(name, end);
		if (dot)
			*dot = 0;
	}
	return name;
}

void GetPetzString(int id, char *text, unsigned int size)
{
	LoadString(g_ShlGlobals->m_instance, id, text, size);
}

XMemory::XMemory(const XLibraryList *libraries)
{
	m_pointer = 0;
	m_size = 0;
	m_locks = 0;
	m_position = 0;
	m_10 = false;
	m_handle = 0;
	if (g_ShlGlobals)
		g_ShlGlobals->UpdateInitGasGuage();
	if (libraries)
		m_libraries = libraries->Clone();
	else
		m_libraries = 0;
}

XMemory::~XMemory()
{
	if (m_handle)
		XMemory::FreeMyMemory();
	SafeDelete(m_libraries);
}

void XMemory::FreeMyMemory()
{
	while (m_locks > 0)
		XUnlock();
	if (m_handle)
		GlobalFree(m_handle);
	m_handle = 0;
	m_size = 0;
	m_locks = 0;
}

#line 305
void XMemory::XAllocate(long size, unsigned int flags)
{
	unsigned int how = GMEM_MOVEABLE | GMEM_DDESHARE;
	if (m_handle)
		FreeMyMemory();
	if (flags & 1)
		how = GMEM_MOVEABLE | GMEM_DDESHARE | GMEM_ZEROINIT;
	if (flags & 2)
		how |= GMEM_DISCARDABLE;
	m_handle = GlobalAlloc(how, max<long>(size, 1));
	if (!m_handle) {
		sprintf(XApex::theirErrorParamString1, "%ld", size);
#line 316
		PETZ_THROW(1);
	}
	m_size = size;
}

void *XMemory::XLockClear()
{
	void *p = XLock(false, false);
	memset(p, 0, m_size);
	return p;
}

ErrorType XMemory::TestLoadFromFile(const char *name, const char *mode, unsigned int flags)
{
	if (m_handle)
		FreeMyMemory();
	flags &= 0x18;
	if (flags != 0x10) {
		FILE *file = Petzfopen(name, mode, false);
		if (file) {
			fclose(file);
			return eNoError;
		}
	}
	if (flags != 8) {
		HINSTANCE instance;
		HRSRC resource = 0;
		XFindNamedResource(name, &instance, &resource, m_libraries ? m_libraries->GetInstanceList() : 0);
		if (resource)
			return eNoError;
	}
	return (ErrorType)6;
}

ErrorType XMemory::XLoadFromFile(const char *name, const char *mode, unsigned int flags, bool mustThrow)
{
	if (m_handle)
		FreeMyMemory();
	if (g_ShlGlobals->m_18) {
		if (XReallyLoadFromFile(name, mode, flags) == eNoError)
			return eNoError;
		if (XReallyLoadFromResource(name, mode, flags) == eNoError)
			return eNoError;
	} else {
		if (XReallyLoadFromResource(name, mode, flags) == eNoError)
			return eNoError;
		if (XReallyLoadFromFile(name, mode, flags) == eNoError) {
			cprintf(4, "Resource loaded from external file: %s", name);
			return eNoError;
		}
	}
	if (mustThrow) {
		SafeStringCopy(XApex::theirErrorParamString1, name, sizeof(XApex::theirErrorParamString1) - 1);
#line 428
		PETZ_THROW(14);
	}
	return (ErrorType)14;
}

ErrorType XMemory::XReallyLoadFromFile(const char *name, const char *mode, unsigned int flags)
{
	if ((flags & 0x18) == 0x10)
		return (ErrorType)6;
	FILE *file = Petzfopen(name, mode, false);
	if (!file)
		return (ErrorType)6;
	::fseek(file, 0, SEEK_END);
	long size = ::ftell(file);
	long length = size;
	::fseek(file, 0, SEEK_SET);
	if (flags & 4)
		size++;
	try {
		XAllocate(size, flags & ~1);
		XLock(false, false);
		long read = ::fread(m_pointer, 1, length, file);
		if (ferror(file)) {
			SafeStringCopy(XApex::theirErrorParamString1, name, sizeof(XApex::theirErrorParamString1) - 1);
#line 477
			PETZ_THROW(8);
		}
		fclose(file);
		if (size > read)
			memset((char *)m_pointer + read, 0, m_size - read);
		XUnlock();
	} catch (ErrorType) {
		ErrorType error = XApex::theirError;
		XApex::ClearError();
		fclose(file);
		XUnlock();
		FreeMyMemory();
		return error;
	}
	return eNoError;
}

ErrorType XMemory::XReallyLoadFromResource(const char *name, const char *mode, unsigned int flags)
{
	if ((flags & 0x18) == 8 || !name || !*name)
		return (ErrorType)14;
	try {
		HINSTANCE instance;
		HRSRC resource = 0;
		XFindNamedResource(name, &instance, &resource, m_libraries ? m_libraries->GetInstanceList() : 0);
		if (!resource) {
			sprintf(XApex::theirErrorParamString1, "%ld", -1);
#line 544
			PETZ_THROW(4);
		}
		unsigned long size = SizeofResource(instance, resource);
		HGLOBAL loaded = LoadResource(instance, resource);
		if (size <= 0 || !loaded) {
			sprintf(XApex::theirErrorParamString1, "%ld", -1);
#line 550
			PETZ_THROW(5);
		}
		if (mode[1] == 'b') {
			XAllocate(size, flags & ~1);
			void *to = XLock(false, false);
			memcpy(to, LockResource(loaded), size);
		} else {
			const char *from = (const char *)LockResource(loaded);
			unsigned long i;
			unsigned long count = size + 1;
			for (i = 0; i < size; i++)
				if (from[i] == '\r')
					count--;
			XAllocate(count, flags & ~1);
			char *to = (char *)XLock(false, false);
			for (i = 0; i < size; i++)
				if (from[i] != '\r')
					*to++ = from[i];
			*to = 0;
		}
		FreeResource(loaded);
		XUnlock();
	} catch (ErrorType) {
		ErrorType error = XApex::theirError;
		XApex::ClearError();
		return error;
	}
	return eNoError;
}

void XMemory::XFindNamedResource(const char *name, HINSTANCE *instance, HRSRC *resource, const HINSTANCE *instances)
{
	char extension[64];
	char base[128];
	GetExtension(extension, name);
	GetFilenameWOExtension(base, name);
	*resource = 0;
	if (instances) {
		for (int i = 0; instances[i] && !*resource; i++) {
			*instance = instances[i];
			*resource = FindResource(*instance, base, extension);
		}
	}
	if (!*resource) {
		*instance = g_ShlGlobals->m_instance;
		*resource = FindResource(*instance, base, extension);
		if (_stricmp(extension, "WAV") == 0) {
			for (int i = 0; i < g_ShlGlobals->m_soundLibraries.m_size; i++) {
				*instance = g_ShlGlobals->m_soundLibraries[i];
				*resource = FindResource(*instance, base, extension);
				if (*resource)
					break;
			}
		}
		if (!*resource) {
			for (int i = 0; i < g_ShlGlobals->m_libraries.m_size; i++) {
				*instance = g_ShlGlobals->m_libraries[i];
				*resource = FindResource(*instance, base, extension);
				if (*resource)
					break;
			}
		}
	}
}

ErrorType XMemory::XLoadResource(const char *type, int id, unsigned int flags, bool mustThrow)
{
	HGLOBAL loaded = 0;
	HINSTANCE instance = m_libraries ? *m_libraries->GetInstanceList() : g_ShlGlobals->m_instance;
	try {
		HRSRC resource = FindResource(instance, MAKEINTRESOURCE(id), type);
		if (!resource) {
			sprintf(XApex::theirErrorParamString1, "%ld", id);
#line 697
			PETZ_THROW(4);
		}
		long size = SizeofResource(instance, resource);
		loaded = LoadResource(instance, resource);
		if (!loaded) {
			sprintf(XApex::theirErrorParamString1, "%ld", id);
#line 705
			PETZ_THROW(5);
		}
		XAllocate(size, flags & ~1);
		void *to = XLock(false, false);
		memcpy(to, LockResource(loaded), size);
		XUnlock();
		FreeResource(loaded);
	} catch (ErrorType) {
		if (loaded)
			FreeResource(loaded);
		if (mustThrow) {
#line 718
			dprintf("%s(%d) : Petz Exception %d thrown", __FILE__, __LINE__, XApex::theirError); throw XApex::theirError;
		}
		ErrorType error = XApex::theirError;
		XApex::ClearError();
		return error;
	}
	return eNoError;
}

void *XMemory::XLock(bool, bool)
{
	if (!m_handle)
		return 0;
	if (++m_locks <= 1) {
		m_pointer = GlobalLock(m_handle);
		if (!m_pointer) {
			dprintf("###NOTE:  Block purged, size = %ld", m_size);
			m_locks--;
		}
	}
	return m_pointer;
}

void XMemory::XUnlock()
{
	if (m_locks > 0 && --m_locks <= 0) {
		m_pointer = 0;
		GlobalUnlock(m_handle);
	}
}

bool XMemory::MarkPurgable(bool purgable)
{
	bool was = (GlobalFlags(m_handle) >> 8) & 1;
	GlobalReAlloc(m_handle, max<long>(m_size, 1), GMEM_MODIFY | (purgable ? GMEM_DISCARDABLE : 0));
	return was;
}

void XMemory::FreeLibraryList()
{
	MarkPurgable(false);
	SafeDelete(m_libraries);
}

void XMemory::SetLibraryList(const XLibraryList *libraries)
{
	FreeMyMemory();
	SafeDelete(m_libraries);
	m_libraries = libraries ? libraries->Clone() : 0;
}

void XMemory::StreamOut(ostream &to)
{
	bool locked = false;
	if (m_locks == 0) {
		XLock(false, false);
		locked = true;
	}
	to.write((const char *)&c_MagicXMemoryStreamNumber, sizeof(c_MagicXMemoryStreamNumber));
	to.write((const char *)&m_size, sizeof(m_size));
	to.write((const char *)m_pointer, m_size);
	if (locked)
		XUnlock();
}

void XMemory::StreamIn(istream &from)
{
	long magic;
	from.read((char *)&magic, sizeof(magic));
	if (magic != c_MagicXMemoryStreamNumber) {
		SafeStringCopy(XApex::theirErrorParamString1, "", sizeof(XApex::theirErrorParamString1) - 1);
#line 832
		PETZ_THROW(9);
	}
	long size;
	from.read((char *)&size, sizeof(size));
	XAllocate(size, 0);
	XLock(false, false);
	from.read((char *)m_pointer, size);
}

// Can Windows play the compressed sounds? False only if the player means to install what is missing.
bool XSystem::CheckACMAvail()
{
	DWORD size;
	MMRESULT error = acmMetrics(0, ACM_METRIC_MAX_SIZE_FORMAT, &size);
	if (!error) {
		size = max(size, (DWORD)sizeof(IMAADPCMWAVEFORMAT));
		WAVEFORMATEX *plain = (WAVEFORMATEX *)new char[size];
		IMAADPCMWAVEFORMAT *packed = (IMAADPCMWAVEFORMAT *)new char[size];
		memset(plain, 0, size);
		memset(packed, 0, size);
		plain->wFormatTag = WAVE_FORMAT_PCM;
		plain->nChannels = 1;
		plain->nSamplesPerSec = 22050;
		plain->wBitsPerSample = 8;
		packed->wfx.wFormatTag = WAVE_FORMAT_IMA_ADPCM;
		packed->wfx.nChannels = 1;
		packed->wfx.nSamplesPerSec = 22050;
		packed->wfx.nAvgBytesPerSec = 11100;
		packed->wfx.nBlockAlign = 512;
		packed->wfx.wBitsPerSample = 4;
		packed->wfx.cbSize = 2;
		packed->wSamplesPerBlock = 1017;
		error = acmFormatSuggest(0, &packed->wfx, plain, size, ACM_FORMATSUGGESTF_WFORMATTAG
			| ACM_FORMATSUGGESTF_NCHANNELS | ACM_FORMATSUGGESTF_NSAMPLESPERSEC | ACM_FORMATSUGGESTF_WBITSPERSAMPLE);
		SafeDelete(plain);
		SafeDelete(packed);
	}
	if (error == MMSYSERR_NODRIVER) {
		if (g_DlgGlobals->m_16d) {
			HWND window = FindWindow("#32770", "Add/Remove Programs Properties");
			if (window)
				SetForegroundWindow(window);
			else {
				WinExec("Rundll32.exe shell32.dll,Control_RunDLL appwiz.cpl,@0,2", SW_SHOW);
				Sleep(100);
			}
			Sleep(10);
			int answer = WarnErr::WarningMessageWithShutoff((ErrorType)0x30, 0x1599, 0x1589, &g_DlgGlobals->m_16d,
				MB_OKCANCEL | MB_ICONINFORMATION | MB_TOPMOST, 0, 0, MMSYSERR_NODRIVER);
			if (g_DlgGlobals->m_16d && answer != IDCANCEL)
				return false;
		}
	} else if (error) {
		WarnErr::WarningMessageWithShutoff((ErrorType)0x31, 0x1599, 0x1589, &g_DlgGlobals->m_16e,
			MB_OK | MB_ICONINFORMATION | MB_TOPMOST, 0, 0, error);
	} else
		return true;
	if (g_ShlGlobals && g_SSvGlobals) {
		g_SSvGlobals->m_08 = false;
		g_ShlGlobals->m_380 = false;
	}
	return true;
}
