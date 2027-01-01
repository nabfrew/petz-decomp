// A file of the game that can be loaded: a toy, a breed, a scene. Names of the classes and functions
// true, of fields guessed.
#ifndef LOADINFO_H
#define LOADINFO_H

#include "XGUID.h"

// as the second version of the game wrote it into its files
class LoadInfo_V2 {
public:
	LoadInfo_V2(const char *file = 0);

	short m_id;		// 0x000
	char m_file[0x100];	// 0x002
	char m_baseName[0x100];	// 0x102  B in ConstructDNameFromBName
	char m_displayName[MAX_PATH];	// 0x202  D there: \Resource\Dogz\name.dog
	int m_count;		// 0x308
	int m_30c;		// 0x30c
	int m_type;		// 0x310  1: Dogz
	int m_flags;		// 0x314  8 = sorted before the others, and only by name
	int m_version;		// 0x318  0xacb0002
	short m_31c, m_31e;
};

class LoadInfo : public LoadInfo_V2 {
public:
	LoadInfo(short id = -1, const char *file = 0);
	LoadInfo &ExtraToyDllItem(const char *file, int id, unsigned long flags);
	bool IsClothingSpec() const;
	LoadInfo &ConstructDNameFromBName();
	void StreamOut(ostream &) const;
	void StreamIn(istream &);

	XGUID m_guid;		// 0x320
	char m_name[0x100];	// 0x330
};

#endif
