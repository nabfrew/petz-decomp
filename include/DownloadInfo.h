// The files that the game finds and may load. Names of the classes and functions true, of fields guessed.
#ifndef DOWNLOADINFO_H
#define DOWNLOADINFO_H

#include "PfVector.h"
#include "LoadInfo.h"
#include "FindFiles.h"
#include "MyString.h"

enum ELoadType;

// The scenes that the player made.
class UserAreaFindFiles : public FindFiles {
public:
	void Find();
	virtual bool FoundAFile(const char *path, const char *name);
	mystring GetUserAreaName(int i);
};

class DownloadInfo : public pfvector_unsafe<LoadInfo> {
public:
	// what a search looks for
	class _Match {
	public:
		virtual bool IsEqual(const LoadInfo &) const = 0;
	};
	class _MatchByDLL : public _Match {
	public:
		_MatchByDLL(const char *file, int count) : m_file(file), m_count(count) {}
		virtual bool IsEqual(const LoadInfo &info) const
		{
			if (m_count == info.m_count && _stricmp(m_file, info.m_displayName) == 0)
				return true;
			return false;
		}

		const char *m_file;	// 0x04
		int m_count;		// 0x08
	};

	class _MatchByName : public _Match {
	public:
		_MatchByName(const char *name) : m_name(name) {}
		virtual bool IsEqual(const LoadInfo &info) const { if (strcmp(m_name, info.m_baseName) == 0) return true; return false; }

		const char *m_name;	// 0x04
	};
	class _MatchByClassID : public _Match {
	public:
		_MatchByClassID(short id) : m_id(id) {}
		virtual bool IsEqual(const LoadInfo &info) const { if (m_id == info.m_id) return true; return false; }

		short m_id;	// 0x04
	};

	static const bool IsValidUserArea(istream &from);
	void FindDownloadedFile(const char *directory, const char *pattern, ELoadType type);
	const LoadInfo *FindLoadInfo(const _Match &match) const;
	static const LoadInfo *FindLoadInfo(ELoadType type, const _Match &match);
	// in this header, line 175: proven by the text of its error
	static const LoadInfo &GetClassLoadInfo(ELoadType type, const char *name)
	{
		const LoadInfo *info = FindLoadInfo(type, _MatchByName(name));
		if (!info) {
			SafeStringCopy(XApex::theirErrorParamString1, name, 0x3ff);
#line 175 "C:\\Petz\\Alpo\\Source\\Petz\\DownloadInfo.h"
			PETZ_THROW(6);
		}
		return *info;
	}
	static const LoadInfo *FindBreedClassLoadInfo(short id);
	static const LoadInfo &GetBreedClassLoadInfo(short id);
	static const char *GetVisualBreedFromBreedName(const char *breed, ELoadType type);
	static void LoadAll();
	static void SortAndCheckLists();

	static DownloadInfo s_DownloadedToyz;
	static DownloadInfo s_DownloadedArea;
	static DownloadInfo s_DownloadedPetz;
	static UserAreaFindFiles s_DownloadedUserArea;
};

#endif
