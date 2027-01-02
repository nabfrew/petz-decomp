// The lists of the toys, pets and scenes that the game finds in its folders.
#include "PetzCommon.h"
#include <fstream.h>
#include "AlpoSprite.h"
#include "Area.h"
#include "DownloadInfo.h"
#include "DxSound.h"
#include "ShlGlobals.h"
#include "xdownload.h"

const char *c_EditorCopywriteString = "Playscene Editor (c) 1999 PF. Magic / Mindscape / TLC / Mattel";

DownloadInfo DownloadInfo::s_DownloadedPetz;
DownloadInfo DownloadInfo::s_DownloadedToyz;
DownloadInfo DownloadInfo::s_DownloadedArea;
UserAreaFindFiles DownloadInfo::s_DownloadedUserArea;

void UserAreaFindFiles::Find()
{
	m_files.SetN(0);
	FindFiles::Find("\\Resource\\Area", "*.env", 0);
}

bool UserAreaFindFiles::FoundAFile(const char *path, const char *name)
{
	mystring file(g_ShlGlobals->m_rootPath);
	file += m_directory;
	file += path;
	file += "\\";
	file += name;
	ifstream from(file, ios::in | ios::binary);
	return DownloadInfo::IsValidUserArea(from);
}

mystring UserAreaFindFiles::GetUserAreaName(int i)
{
	char name[MAX_PATH];
	GetFoundFileName(i, name);
	if (strrchr(name, '.'))
		*strrchr(name, '.') = 0;
	return name;
}

const bool DownloadInfo::IsValidUserArea(istream &from)
{
	mystring text;
	int version = -1;
	from.read((char *)&version, sizeof(version));
	if (version != g_ShlGlobals->m_34)
		return false;
	text.StreamIn(from);
	if (strcmp(text, c_EditorCopywriteString) != 0)
		return false;
	return true;
}

void DownloadInfo::FindDownloadedFile(const char *directory, const char *pattern, ELoadType type)
{
	FindFiles files;
	files.Find(directory, pattern, 0);
	for (int i = 0; i < files.m_files.GetSize(); i++) {
		char name[MAX_PATH];
		files.GetFoundFile(i, name);
		const char *dot = strrchr(name, '.');
		if (dot) {
			char path[MAX_PATH];
			sprintf(path, "%s\\%s", directory, name);
			XDownload::GetLoadInfoFromDLL(*this, type, path);
		}
	}
}

const LoadInfo *DownloadInfo::FindLoadInfo(const _Match &match) const
{
	for (int i = 0; i < GetSize(); i++) {
		const LoadInfo &info = (*this)[i];
		if (match.IsEqual(info))
			return &info;
	}
	return 0;
}

const LoadInfo *DownloadInfo::FindLoadInfo(ELoadType type, const _Match &match)
{
	const LoadInfo *info = 0;
	switch (type) {
	case 0:
	case 1:
		info = s_DownloadedPetz.FindLoadInfo(match);
		break;
	case 2:
	case 3:
		info = s_DownloadedToyz.FindLoadInfo(match);
		break;
	case 4:
		info = s_DownloadedArea.FindLoadInfo(match);
		break;
	}
	return info;
}

const LoadInfo *DownloadInfo::FindBreedClassLoadInfo(short id)
{
	return s_DownloadedPetz.FindLoadInfo(_MatchByClassID(id));
}

const LoadInfo &DownloadInfo::GetBreedClassLoadInfo(short id)
{
	const LoadInfo *info = FindBreedClassLoadInfo(id);
	if (!info) {
		sprintf(XApex::theirErrorParamString1, "%ld", id);
#line 202
		PETZ_THROW(4);
	}
	return *info;
}

// Guessed name and form. All three lookups return the display name only on success.
static inline bool FindBreed(ELoadType type, const char *name, const LoadInfo *&info)
{
	info = DownloadInfo::FindLoadInfo(type, DownloadInfo::_MatchByName(name));
	return info != 0;
}

// The breed as shown, from the name of the breed in the file; -1: of any kind.
const char *DownloadInfo::GetVisualBreedFromBreedName(const char *breed, ELoadType type)
{
	const LoadInfo *info;
	if (type == -1) {
		if (FindBreed((ELoadType)1, breed, info))
			return info->m_name;
		if (FindBreed((ELoadType)0, breed, info))
			return info->m_name;
	} else if (FindBreed(type, breed, info))
		return info->m_name;
	return breed;
}

void DownloadInfo::LoadAll()
{
	s_DownloadedToyz.SetNull();
	s_DownloadedToyz.FindDownloadedFile("\\Resource\\Toyz", "*.toy", (ELoadType)2);
	s_DownloadedToyz.FindDownloadedFile("\\Resource\\Clothes", "*.clo", (ELoadType)2);
	s_DownloadedPetz.SetNull();
	if (g_ShlGlobals->m_runMode != 0)
		s_DownloadedPetz.FindDownloadedFile("\\Resource\\Dogz", "*.dog", (ELoadType)1);
	if (g_ShlGlobals->m_runMode != 1)
		s_DownloadedPetz.FindDownloadedFile("\\Resource\\Catz", "*.cat", (ELoadType)0);
	s_DownloadedArea.SetNull();
	s_DownloadedArea.FindDownloadedFile("\\Resource\\Area", "*.env", (ELoadType)4);
	s_DownloadedToyz.Trim();
	s_DownloadedPetz.Trim();
	s_DownloadedArea.Trim();
	s_DownloadedUserArea.Find();
	SortAndCheckLists();
}

static int _sortLoadInfoBySName(const void *a, const void *b)
{
	return _stricmp(((const LoadInfo *)a)->m_file, ((const LoadInfo *)b)->m_file);
}

static int _sortBreedLoadInfo(const void *a, const void *b)
{
	const LoadInfo *x = (const LoadInfo *)a;
	const LoadInfo *y = (const LoadInfo *)b;
	if ((x->m_flags ^ y->m_flags) & 8)
		return x->m_flags & 8 ? 1 : -1;
	if (!(x->m_flags & 8) && x->m_type != y->m_type)
		return y->m_type - x->m_type;
	return _stricmp(x->m_name, y->m_name);
}

static int _sortLoadInfoByID(const void *a, const void *b)
{
	return ((const LoadInfo *)b)->m_id - ((const LoadInfo *)a)->m_id;
}

void DownloadInfo::SortAndCheckLists()
{
	s_DownloadedArea.Sort(_sortLoadInfoBySName);
	s_DownloadedPetz.Sort(_sortBreedLoadInfo);
	s_DownloadedToyz.Sort(_sortLoadInfoByID);
}
