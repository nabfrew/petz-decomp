// What is kept of a pet: reading and writing its file, the pets that are adopted, and how old one is.
#include "PetzCommon.h"
#include "XStruct.h"
#include "XSystem.h"
#include "DxSound.h"
#include "XCursor.h"
#include "XDib.h"
#include "ShlGlobals.h"
#include "SSvGlobals.h"
#include "DlgGlobals.h"
#include "PetzApp.h"
#include "WarnErr.h"
#include "PetzInfo.h"
#include "LoadInfo.h"
#include "DownloadInfo.h"
#include "xdownload.h"
#include "FindFiles.h"
#include "DirSpyTask.h"
#include "VeterinaryInfo.h"
#include "CommentInfo.h"
#include "Genome.h"
#include "Personality.h"
#include "Traits.h"
#include "Affinity.h"
#include "PetSprite.h"
#include "PetzMatch.h"
#include "Oberon.h"
#include "VoiceRec.h"
#include <sys/stat.h>

short GetNewSessionID(short id);	// AlpoSprite.cpp
bool TranslateBreedName(ELoadType type, char *name);	// Genome.cpp

pfvector_unsafe<LoadInfo> PetzInfo::s_AdoptedPetLoadInfo;
pfvector_safe<XTSmartPtr<PetzInfo *> > PetzInfo::s_AdoptedPetPetzInfo;
char PetzInfo::s_MixedBreedText[50];

// what stands between the parts of a file
static const char c_InfoFileTag[] = "p.f.magicpetzIII";
static const char c_InfoFileTag2[] = "PFMAGICPETZIII";
static const char c_InfoFileTag3[] = "PfMaGiCpEtZIII";

#define VERSION_2 0x4d3
#define VERSION_3 0xacb0002

// Guessed: the order in which its two times are taken is proven.
static inline int DaysBetween(const XTimestamp &then, const XTimestamp &now = XTimestamp())
{
	return now.DaysSince(then);
}

// Adds up what is written to it and keeps nothing else.
class chksum_streambuf : public streambuf {
public:
	chksum_streambuf() : m_checksum(0)
	{
		setp(m_buffer, m_buffer + sizeof(m_buffer));
	}
	unsigned long GetChecksum() const { return m_checksum + checksumbuf(); }	// guessed name

protected:
	virtual int overflow(int c);
	virtual int underflow();
	virtual int sync();

private:
	unsigned long checksumbuf() const;

	char m_buffer[0x200];		// 0x04c
	unsigned long m_checksum;	// 0x24c
};

class chksum_ostream : public ostream {
public:
	chksum_ostream() : ostream(&m_buffer) {}
	unsigned short GetChecksum() const { return (unsigned short)m_buffer.GetChecksum(); }	// guessed name

private:
	chksum_streambuf m_buffer;	// 0x008
};

// What a pet thinks of another one or of a toy, as the second version wrote it.
struct P2AttitudeType {
	short m_key;	// -1: none
	int m_values[5];
	XTimestamp m_time;	// 0x18
};

// the toys a pet of the second version had got used to, or something of the kind; kept until it is turned into a new one
struct P2GeneType {
	int m_00, m_04, m_08, m_0c, m_10, m_14, m_18, m_1c, m_20, m_24, m_28, m_2c, m_30, m_34;
};

// a pet in a file of the second version
struct PetzInfo_V2 {
	int m_0004;		// 0x0000, named as in PetzInfoPOD
	int m_0008, m_000c, m_0010, m_0014, m_0018, m_001c, m_0020, m_0024, m_0028;
	int m_002c;		// 0x0028
	XTimestamp m_0030, m_0034, m_0038, m_003c, m_0040, m_0044, m_0048;
	unsigned int m_004c;	// 0x0048
	P2AttitudeType m_attitudes[200];	// 0x004c
	TrickMemoryType m_tricks0[40][5][3];	// 0x162c
	TrickMemoryType m_tricks[40][5][3];	// 0x450c
	int m_73ec[555];
	int m_biorhythms[6];	// 0x7c98
	int m_7cb0[8];
	int m_neglect, m_7cd4, m_age;	// 0x7cd0
	P2GeneType m_genes;	// 0x7cdc
	int m_9bc;		// 0x7d14
	int m_7d18[298];
	XDib *m_picture;	// 0x81c0
};

unsigned long chksum_streambuf::checksumbuf() const
{
	unsigned long sum = 0;
	for (const char *p = pbase(); p < pptr(); p++)
		sum += *p & 0xff;
	return sum;
}

int chksum_streambuf::overflow(int c)
{
	m_checksum += checksumbuf();
	setp(pbase(), epptr());
	if (c != EOF)
		return sputc(c);
	return EOF;
}

int chksum_streambuf::underflow()
{
	return EOF;
}

int chksum_streambuf::sync()
{
	return 0;
}

// Guessed names, likely members of the two. Proven: the constructor clears both by an inline function each, by what is
// called there and what is put in place. They stand here because PetzInfo.h reaches Genome.cpp, where one inline
// function more in a header turns two registers.
static inline void ClearBlocks(PetzInfoPOD &pet) { memset(pet.m_tricks, 0, sizeof(pet.m_tricks)); }
static inline void ClearColors(PetSavedColorInfo &colors) { colors.m_isSet = colors.m_isChanged = false; }

PetzInfoPOD::PetzInfoPOD()
	: m_0004(true), m_0008(0), m_000c(0), m_0010(0), m_0014(0), m_0018(0), m_001c(0), m_0020(0), m_0024(0),
	m_002c(false), m_0030(0), m_0034(0), m_0038(0), m_003c(0), m_0040(0), m_0044(0), m_0048(0), m_004c(0),
	m_biorhythms(9), m_9bc(0)
{
	m_biorhythms.SetN(9);
	m_biorhythms[0].SetVal(50);
	m_biorhythms[1].SetVal(50);
	m_biorhythms[3].SetVal(0);
	m_biorhythms[4].SetVal(0);
	m_biorhythms[5].SetVal(0);
	m_biorhythms[6].SetVal(10);
	m_biorhythms[2].SetVal(50);
	m_biorhythms[7].SetVal(0);
	m_biorhythms[8].SetVal(0);
	ClearBlocks(*this);
	ClearColors(m_colors);
}

PetzInfoPOD &PetzInfoPOD::operator=(const PetzInfoPOD &other)
{
	m_0004 = other.m_0004;
	m_0008 = other.m_0008;
	m_000c = other.m_000c;
	m_0010 = other.m_0010;
	m_0014 = other.m_0014;
	m_0018 = other.m_0018;
	m_001c = other.m_001c;
	m_0020 = other.m_0020;
	m_0024 = other.m_0024;
	m_0028 = other.m_0028;
	m_002c = other.m_002c;
	m_0030 = other.m_0030;
	m_0034 = other.m_0034;
	m_0038 = other.m_0038;
	m_003c = other.m_003c;
	m_0040 = other.m_0040;
	m_0044 = other.m_0044;
	m_0048 = other.m_0048;
	m_004c = other.m_004c;
	memcpy(m_tricks, other.m_tricks, sizeof(m_tricks));
	m_biorhythms = other.m_biorhythms;
	m_9bc = other.m_9bc;
	m_colors = other.m_colors;
	return *this;
}

PetzInfoPODandThumb::PetzInfoPODandThumb() : m_picture(0)
{
}

PetzInfoPODandThumb::~PetzInfoPODandThumb()
{
	SafeDelete(m_picture);
}

void PetzInfo::DeallocatePetzInfoArray()
{
	for (int i = 0; i < s_AdoptedPetPetzInfo.GetSize(); i++)
		delete s_AdoptedPetPetzInfo[i];
}

PetzInfo::PetzInfo()
	: m_5bb78(0), m_5bb7c(0), m_5bb80(0), m_5bb84(0), m_5bb88(0), m_5bb8c(0), m_5bb90(0), m_5bb94(0), m_5bb98(false),
	m_5bb9c(0), m_5bba0(true), m_5bba1(false), m_isDependent(false), m_5bba4(0), m_5bba8(0), m_5bbac(0), m_5bbbc(0),
	m_5bbc0(0), m_5bbc4(0), m_5bbc8(false), m_5bbf0(0), m_5bc04(0)
{
}

PetzInfo::~PetzInfo()
{
	SafeDelete(m_5bb78);
	SafeDelete(m_5bb7c);
	SafeDelete(m_5bb80);
	SafeDelete(m_5bb84);
	SafeDelete(m_5bb88);
	SafeDelete(m_5bb8c);
	SafeDelete(m_5bb90);
	SafeDelete(m_5bb9c);
	SafeDelete(m_5bba4);
	SafeDelete(m_5bba8);
	SafeDelete(m_5bbac);
	m_5bbb0.DeletePointers();
	DeleteObject(m_5bbf4);
	if (m_5bc04) {
		delete m_5bc04;
		m_5bc04 = 0;
	}
}

int PetzInfo::SessionIDtoIndex(short id)
{
	for (int i = 0; i < s_AdoptedPetLoadInfo.GetSize() && id != s_AdoptedPetLoadInfo[i].m_id; i++) ;
	return i;
}

unsigned short PetzInfo::CheckSum(const void *data, unsigned int size)
{
	unsigned int sum = 0;
	for (unsigned int i = 0; i < size; i++)
		sum += ((const unsigned char *)data)[i];
	return (unsigned short)sum;
}

void PetzInfo::MoveBadPetzFile(const char *file, const char *folder)
{
	char from[MAX_PATH], to[MAX_PATH], name[MAX_PATH];
	CShlGlobals::MakeFullPath(file, from);
	CShlGlobals::MakeFullPath(folder, to);
	CreateDirectory(to, 0);
	GetFilename(name, file);
	strcat(to, "\\");
	strcat(to, name);
	if (XSystem::DoesFileExist(to))
		DeleteFile(to);
	MoveFile(from, to);
}

bool PetzInfo::LoadAPet(ifstream &from, LoadInfo &info, PetzInfo &pet, bool onlyInfo, bool &isWrongKind, bool &isBreedMissing)
{
	isBreedMissing = false;
	SafeDelete(pet.m_picture);
	info.StreamIn(from);
	bool isGood = from.good() != 0;
	unsigned short checksum = info.m_31c;
	info.m_31c = 0;
	if (isGood) {
		chksum_ostream sum;
		info.StreamOut(sum);
		isGood = checksum == sum.GetChecksum();
	}
	isWrongKind = (g_ShlGlobals->m_runMode == 1 && info.m_type == 0) || (g_ShlGlobals->m_runMode == 0 && info.m_type == 1);
	if (isWrongKind)
		return false;
	if (!onlyInfo && isGood) {
		checksum = info.m_31e;
		if (info.m_version == VERSION_2) {
			TranslateBreedName((ELoadType)info.m_type, info.m_baseName);
			const LoadInfo *breed = DownloadInfo::FindLoadInfo((ELoadType)info.m_type, DownloadInfo::_MatchByName(info.m_baseName));
			if (!breed) {
				isGood = false;
				isBreedMissing = true;
			} else {
				strcpy(info.m_displayName, breed->m_displayName);
				info.m_count = breed->m_count;
				info.m_30c = breed->m_30c;
				info.m_flags &= 0xc00;
				info.m_flags |= breed->m_flags;
				isGood = LoadAV2Pet(from, pet, checksum);
				if (isGood) {
					AncestryInfo *ancestry = new AncestryInfo(pet.m_5bba0, true);
					ancestry->m_id = info.m_guid;
					ancestry->SetName(info.m_file);
					ancestry->SetBreed(info.m_baseName);
					ancestry->SetAdopter(g_ShlGlobals->m_userName);
					pet.m_5bba4 = ancestry;
				}
			}
		} else {
			pet.StreamIn(from);
			isGood = from.good() != 0;
			if (isGood) {
				chksum_ostream sum;
				pet.StreamOut(sum);
				isGood = checksum == sum.GetChecksum();
			}
		}
		int days = XTimestamp().DaysSince(pet.m_0048);
		if (isGood) {
			if (days > 1) {
				long seconds = (days - 1) * 86400;
				pet.m_5bb78->SynchTime(seconds);
				if (pet.m_5bb94)
					pet.m_5bb94 = seconds + pet.m_5bb94;
			}
			if (!pet.m_5bc04) {
				char tag[sizeof(c_InfoFileTag2)];
				from.read(tag, sizeof(tag));
			}
			pet.m_picture = new XDib;
			isGood = pet.m_picture->Load(from);
			if (!isGood) {
				SafeDelete(pet.m_picture);
				pet.m_picture = 0;
				if (info.m_version == VERSION_2)
					isGood = true;
			}
			if (isGood && pet.m_5bbf4) {
				pet.m_5bbf4->m_picture = new XDib;
				isGood = pet.m_5bbf4->m_picture->Load(from);
				if (!isGood) {
					SafeDelete(pet.m_5bbf4->m_picture);
					pet.m_5bbf4->m_picture = 0;
				}
			}
		}
	}
	return isGood;
}

bool PetzInfo::SaveAPet(const char *file, const LoadInfo &loadInfo, PetzInfo &pet)
{
	LoadInfo info = loadInfo;
	bool isSaved = false;
	XDib *picture = pet.m_picture, *youngPicture = picture;
	pet.m_picture = 0;
	try {
		info.m_version = VERSION_3;
		if (pet.m_5bbf4) {
			youngPicture = pet.m_5bbf4->m_picture;
			pet.m_5bbf4->m_picture = 0;
		}
		{
			chksum_ostream sum;
			pet.StreamOut(sum);
			info.m_31e = sum.GetChecksum();
		}
		info.m_31c = 0;
		{
			chksum_ostream sum;
			info.StreamOut(sum);
			info.m_31c = sum.GetChecksum();
		}
		ofstream to(CShlGlobals::MakeFullPath(file, 0), ios::out | ios::binary);
		if (to.is_open()) {
			cprintf(4, "<--- Writing Pet to Disk file %-42s --->", file);
			info.StreamOut(to);
			pet.StreamOut(to);
			to.write(c_InfoFileTag2, sizeof(c_InfoFileTag2));
			if (!to.fail() && picture->Write(to)) {
				if (pet.m_5bbf4) {
					if (!to.fail() && youngPicture->Write(to)) {
						to.close();
						isSaved = !to.fail();
					}
				} else {
					to.close();
					isSaved = !to.fail();
				}
			}
		}
	} catch (...) {
		pet.m_picture = picture;
		if (pet.m_5bbf4)
			pet.m_5bbf4->m_picture = youngPicture;
		throw;
	}
	pet.m_picture = picture;
	if (pet.m_5bbf4)
		pet.m_5bbf4->m_picture = youngPicture;
	return isSaved;
}

bool PetzInfo::LoadAnAdoptedPet(const char *file, LoadInfo &info, PetzInfo &pet, long *time, bool onlyInfo)
{
	ifstream from(CShlGlobals::MakeFullPath(file, 0), ios::in | ios::nocreate | ios::binary);
	if (!from.is_open()) {
		if (!g_SSvGlobals->m_10)
			WarnErr::WarningMessageString((ErrorType)6, file, 0x1597, 0x1598, WARNERR_DEFAULT_STYLE, true);
		return false;
	}
	bool isWrongKind, isBreedMissing;
	if (!LoadAPet(from, info, pet, onlyInfo, isWrongKind, isBreedMissing)) {
		if (isBreedMissing) {
			from.close();
			MoveBadPetzFile(file, "\\Petz Missing Breedz");
			if (!g_SSvGlobals->m_10)
				WarnErr::WarningMessageWithShutoff((ErrorType)0x44, 0x1588, 0x15b2, &g_DlgGlobals->m_warnNoBreed, 0, 0, 0, 0);
		} else if (!g_SSvGlobals->m_10 && !isWrongKind)
			WarnErr::WarningMessageString((ErrorType)9, file, 0x1597, 0x1598, WARNERR_DEFAULT_STYLE, true);
		return false;
	}
	if (!onlyInfo) {
		pet.m_0004 = false;
		if (time) {
			struct _stat status;
			if (_fstat(from.fd(), &status))
				*time = 0x7fffffff;
			else
				*time = Max(status.st_mtime, status.st_ctime);
		}
	}
	return true;
}

void PetzInfo::FixUpGuids(LoadInfo &info, PetzInfo *pet, long &time, pfvector<long, const char *> &times)
{
	for (int i = 0; i < s_AdoptedPetLoadInfo.GetSize(); i++) {
		if (info.m_guid == s_AdoptedPetLoadInfo[i].m_guid) {
			LARGE_INTEGER counter;
			QueryPerformanceCounter(&counter);
			if (time < times[i]) {
				s_AdoptedPetLoadInfo[i].m_guid.MakeGUID();
				s_AdoptedPetPetzInfo[i]->m_5bba4->m_id = s_AdoptedPetLoadInfo[i].m_guid;
				s_AdoptedPetPetzInfo[i]->m_9bc = counter.LowPart;
				if (s_AdoptedPetPetzInfo[i]->m_5bbf4)
					s_AdoptedPetPetzInfo[i]->m_5bbf4->m_5bba4->m_mother->m_id = s_AdoptedPetLoadInfo[i].m_guid;
				if (s_AdoptedPetPetzInfo[i]->m_isDependent)
					s_AdoptedPetPetzInfo[i - 1]->m_5bbf4->m_5bba4->m_id = s_AdoptedPetLoadInfo[i].m_guid;
			} else {
				info.m_guid.MakeGUID();
				pet->m_5bba4->m_id = info.m_guid;
				pet->m_9bc = counter.LowPart;
				if (pet->m_5bbf4)
					pet->m_5bbf4->m_5bba4->m_mother->m_id = info.m_guid;
				if (pet->m_isDependent)
					s_AdoptedPetPetzInfo[s_AdoptedPetLoadInfo.GetSize() - 1]->m_5bbf4->m_5bba4->m_id = info.m_guid;
			}
			return;
		}
	}
}

// Guessed names and place. That asking for the watcher and calling it stand in functions is shown by LoadAdoptedPets,
// where the exe calls Unlock itself.
static inline void LockPets() { if (DirSpyTask::g_MonitorPetDir) DirSpyTask::g_MonitorPetDir->Lock(); }
static inline void UnlockPets() { if (DirSpyTask::g_MonitorPetDir) DirSpyTask::g_MonitorPetDir->Unlock(true); }
void PetzInfo::LoadAdoptedPets()
{
	FindFiles files;
	LoadInfo info;
	pfvector<long, const char *> times;
	files.Find("\\Adopted Petz\\", "*.pet", 0);
	s_AdoptedPetLoadInfo.Allocate(files.m_files.GetSize());
	s_AdoptedPetPetzInfo.Allocate(files.m_files.GetSize());
	for (int i = 0; i < files.m_files.GetSize(); i++) {
		char name[MAX_PATH], path[MAX_PATH];
		files.GetFoundFile(i, name);
		sprintf(path, "\\Adopted Petz\\%s", name);
		PetzInfo *pet = new PetzInfo;
		long time;
		if (LoadAnAdoptedPet(path, info, *pet, &time, false)) {
			for (int j = 0; j < s_AdoptedPetLoadInfo.GetSize(); j++) {
				if (info.m_id == s_AdoptedPetLoadInfo[j].m_id) {
					LARGE_INTEGER counter;
					QueryPerformanceCounter(&counter);
					if (time < times[j]) {
						s_AdoptedPetLoadInfo[j].m_id = -1;
						s_AdoptedPetPetzInfo[j]->m_9bc = counter.LowPart;
					} else {
						info.m_id = -1;
						pet->m_9bc = counter.LowPart;
					}
					break;
				}
			}
			FixUpGuids(info, pet, time, times);
			RemoveExtension(name);
			strcpy(info.m_file, name);
			pet->m_5bba4->SetName(name);
			s_AdoptedPetLoadInfo.Append(info);
			s_AdoptedPetPetzInfo.Append(pet);
			times.Append(time);
			if (pet->m_5bbf4) {
				LoadInfo young = info;
				young.m_guid = pet->m_5bbf4->m_5bba4->m_id;
				young.m_id = -1;
				strcpy(young.m_file, pet->m_5bbf4->m_5bba4->m_name);
				strcpy(young.m_baseName, pet->m_5bbf4->m_5bba4->m_breed);
				strcpy(young.m_name, DownloadInfo::GetVisualBreedFromBreedName(young.m_baseName, (ELoadType)young.m_type));
				young.ConstructDNameFromBName();
				pet->m_5bbf4->m_isDependent = true;
				FixUpGuids(young, pet->m_5bbf4, time, times);
				s_AdoptedPetLoadInfo.Append(young);
				s_AdoptedPetPetzInfo.Append(pet->m_5bbf4);
				times.Append(time);
			}
		}
	}
	for (i = 0; i < s_AdoptedPetPetzInfo.GetSize(); i++) {
		if (s_AdoptedPetLoadInfo[i].m_id == -1) {
			s_AdoptedPetLoadInfo[i].m_id = GetNewSessionID(3000);
			if (!s_AdoptedPetPetzInfo[i]->m_isDependent && !s_AdoptedPetPetzInfo[i]->m_5bc04) {
				LockPets();
				SaveAnAdoptedPet(s_AdoptedPetLoadInfo[i], *s_AdoptedPetPetzInfo[i], true);
				UnlockPets();
			}
		}
		if (DaysBetween(s_AdoptedPetPetzInfo[i]->m_0030, s_AdoptedPetPetzInfo[i]->m_0034) > 0
			&& DaysBetween(s_AdoptedPetPetzInfo[i]->m_0034) > 0) {
			if (s_AdoptedPetPetzInfo[i]->m_biorhythms[7].GetVal() < s_AdoptedPetPetzInfo[i]->m_0020) {
				if (!s_AdoptedPetPetzInfo[i]->m_isDependent && !s_AdoptedPetPetzInfo[i]->m_5bbf4)
					s_AdoptedPetPetzInfo[i]->m_biorhythms[7].Increment(s_AdoptedPetPetzInfo[i]->m_000c);
				s_AdoptedPetPetzInfo[i]->m_0030 = s_AdoptedPetPetzInfo[i]->m_0034;
			}
		}
		if (DaysBetween(s_AdoptedPetPetzInfo[i]->m_0038, s_AdoptedPetPetzInfo[i]->m_003c) > 0
			&& DaysBetween(s_AdoptedPetPetzInfo[i]->m_003c) > 0) {
			if (s_AdoptedPetPetzInfo[i]->m_biorhythms[7].GetVal() < s_AdoptedPetPetzInfo[i]->m_0024) {
				if (!s_AdoptedPetPetzInfo[i]->m_isDependent && !s_AdoptedPetPetzInfo[i]->m_5bbf4)
					s_AdoptedPetPetzInfo[i]->m_biorhythms[7].Increment(s_AdoptedPetPetzInfo[i]->m_0010);
				s_AdoptedPetPetzInfo[i]->m_0038 = s_AdoptedPetPetzInfo[i]->m_003c;
			}
		}
		s_AdoptedPetPetzInfo[i]->m_0004 = false;
		if (g_ShlGlobals->m_isNewDay) {
			int age = s_AdoptedPetPetzInfo[i]->m_biorhythms[8].GetVal();
			if (age <= 12)
				age += 3;
			else
				age += 6;
			if (age > 100)
				age = 100;
			s_AdoptedPetPetzInfo[i]->m_biorhythms[8].SetVal(age);
			s_AdoptedPetPetzInfo[i]->m_0004 = true;
		}
	}
	s_AdoptedPetLoadInfo.Trim();
	s_AdoptedPetPetzInfo.Trim();
	if (VoiceRec::s_Self)
		VoiceRec::s_Self->DefinePetNameVocabulary();
}

// guessed name and form. Proven: one more small inline call at this place or behind it, and a counter that
// shares its place on the stack with nothing
inline int ReadCounter(LARGE_INTEGER &counter)
{
	QueryPerformanceCounter(&counter);
	return counter.LowPart;
}

bool PetzInfo::SaveAnAdoptedPet(const LoadInfo &info, PetzInfo &pet, bool mustAskSprite)
{
	pfvector<AlpoSprite *, const char *> list;
	LARGE_INTEGER counter;
	char path[MAX_PATH];
	sprintf(path, "\\Adopted Petz\\%s.pet", info.m_file);
	if (mustAskSprite) {
		PetzMatch(eMatchAll).ScreenList(g_Oberon.m_sprites, list, false);
		for (int i = list.GetSize() - 1; i >= 0; i--) {
			if (list[i]->GetID() == info.m_id) {
				((PetSprite *)list[i])->SavePetzInfo(false);
				break;
			}
		}
	}
	if (!pet.m_9bc)
		pet.m_9bc = ReadCounter(counter);
	bool isSaved = false;
	int answer = IDCANCEL;
	do {
		if (SaveAPet(path, info, pet)) {
			isSaved = true;
			break;
		}
		if (!g_PetzApp.m_drawing)
			answer = WarnErr::WarningMessageString((ErrorType)0x33, info.m_file, 0x15a0, 0x1589, MB_RETRYCANCEL | MB_ICONHAND, true);
	} while (answer == IDRETRY);
	return isSaved;
}

bool PetzInfo::UpdatePetsStuff()
{
	pfvector<AlpoSprite *, const char *> list;
	if (!g_ShlGlobals || !g_ShlGlobals->m_30 || !g_ShlGlobals->m_2c)
		return false;
	PetzMatch(eMatchAll).ScreenList(g_Oberon.m_sprites, list, false);
	for (int i = list.GetSize() - 1; i >= 0; i--) {
		PetSprite *pet = (PetSprite *)list[i];
		if (pet->m_petzInfo && pet->m_petzInfo->m_5bb78)
			pet->m_petzInfo->m_5bb78->RecordBiorhythms(*pet->m_petzInfo);
		pet->SavePetzInfo(false);
	}
	for (i = 0; i < s_AdoptedPetPetzInfo.GetSize(); i++) {
		if (s_AdoptedPetPetzInfo[i]) {
			if (DaysBetween(s_AdoptedPetPetzInfo[i]->m_0030) > 0)
				s_AdoptedPetPetzInfo[i]->m_0034 = XTimestamp();
			if (DaysBetween(s_AdoptedPetPetzInfo[i]->m_0038) > 0)
				s_AdoptedPetPetzInfo[i]->m_003c = XTimestamp();
		}
	}
	return true;
}

void PetzInfo::SaveAdoptedPets()
{
	if (UpdatePetsStuff()) {
		CreateDirectory(CShlGlobals::MakeFullPath("\\Adopted Petz\\", 0), 0);
		for (int i = 0; i < s_AdoptedPetLoadInfo.GetSize(); i++)
			if (s_AdoptedPetPetzInfo[i] && !s_AdoptedPetPetzInfo[i]->m_isDependent)
				SaveAnAdoptedPet(s_AdoptedPetLoadInfo[i], *s_AdoptedPetPetzInfo[i], false);
		s_AdoptedPetLoadInfo.Trim();
		s_AdoptedPetPetzInfo.Trim();
	}
}

bool PetzInfo::IsAdopted() const
{
	return m_5bba4->m_mother == 0;
}

ELoadType PetzInfo::CheckForValidV2Pet(const char *file)
{
	LoadInfo info;
	PetzInfo_V2 old;
	ifstream from(CShlGlobals::MakeFullPath(file, 0), ios::in | ios::nocreate | ios::binary);
	if (!from.is_open())
		return (ELoadType)-1;
	info.StreamIn(from);
	unsigned short checksum = info.m_31c;
	bool isGood = from.good() != 0;
	info.m_31c = 0;
	if (isGood) {
		chksum_ostream sum;
		info.StreamOut(sum);
		isGood = checksum == sum.GetChecksum() && info.m_version == VERSION_2;
		if (isGood) {
			from.read((char *)&old, sizeof(old));
			isGood = from.good() && from.gcount() == sizeof(old) && (unsigned short)info.m_31e == CheckSum(&old, sizeof(old));
		}
	}
	ELoadType type = isGood ? (ELoadType)info.m_type : (ELoadType)-1;
	if (isGood) {
		TranslateBreedName(type, info.m_baseName);
		if (!DownloadInfo::FindLoadInfo((ELoadType)info.m_type, DownloadInfo::_MatchByName(info.m_baseName)))
			type = (ELoadType)5;
	}
	return type;
}

ELoadType PetzInfo::CheckForValidV3Pet(const char *file)
{
	LoadInfo info;
	PetzInfo pet;
	ifstream from(CShlGlobals::MakeFullPath(file, 0), ios::in | ios::nocreate | ios::binary);
	if (!from.is_open())
		return (ELoadType)-1;
	info.StreamIn(from);
	unsigned short checksum = info.m_31c;
	bool isGood = from.good() != 0;
	info.m_31c = 0;
	if (isGood) {
		chksum_ostream sum;
		info.StreamOut(sum);
		isGood = checksum == sum.GetChecksum() && info.m_version == VERSION_3;
		if (isGood) {
			unsigned short petChecksum = info.m_31e;
			pet.StreamIn(from);
			isGood = from.good() != 0;
			if (isGood) {
				chksum_ostream petSum;
				pet.StreamOut(petSum);
				isGood = petChecksum == petSum.GetChecksum();
			}
		}
	}
	ELoadType type = isGood ? (ELoadType)info.m_type : (ELoadType)-1;
	const LoadInfo *found = DownloadInfo::FindLoadInfo((ELoadType)info.m_type, DownloadInfo::_MatchByName(info.m_baseName));
	if (!found)
		type = (ELoadType)5;
	return type;
}

bool PetzInfo::LoadAV2Pet(ifstream &from, PetzInfo &pet, unsigned short checksum)
{
	PetzInfo_V2 old;
	int blocks[8] = { 20, 21, 22, 23, 15, 14, 17, 16 };
	from.read((char *)&old, sizeof(old));
	bool isGood = from.good() && from.gcount() == sizeof(old) && checksum == CheckSum(&old, sizeof(old));
	if (!isGood)
		return false;
	pet.m_0004 = old.m_0004 != 0;
	pet.m_0008 = old.m_0008;
	pet.m_000c = old.m_000c;
	pet.m_0010 = old.m_0010;
	pet.m_0014 = old.m_0014;
	pet.m_0018 = old.m_0018;
	pet.m_001c = old.m_001c;
	pet.m_0020 = old.m_0020;
	pet.m_0024 = old.m_0024;
	pet.m_0028 = old.m_0028;
	pet.m_002c = old.m_002c != 0;
	pet.m_0030 = old.m_0030;
	pet.m_0034 = old.m_0034;
	pet.m_0038 = old.m_0038;
	pet.m_003c = old.m_003c;
	pet.m_0040 = old.m_0040;
	pet.m_0044 = old.m_0044;
	pet.m_0048 = old.m_0048;
	pet.m_004c = old.m_004c;
	for (int i = 0; i < 8; i++)
		memcpy(pet.m_tricks[i], old.m_tricks[blocks[i]], sizeof(pet.m_tricks[i]));
	pet.m_biorhythms[0].SetVal(old.m_biorhythms[0]);
	pet.m_biorhythms[1].SetVal(old.m_biorhythms[1]);
	pet.m_biorhythms[2].SetVal(old.m_biorhythms[2]);
	pet.m_biorhythms[3].SetVal(old.m_biorhythms[3]);
	pet.m_biorhythms[4].SetVal(old.m_biorhythms[4]);
	pet.m_biorhythms[5].SetVal(old.m_biorhythms[5]);
	pet.m_biorhythms[6].SetVal(old.m_neglect);
	pet.m_biorhythms[7].SetVal(old.m_7cd4);
	pet.m_biorhythms[8].SetVal(old.m_age + 12);
	P2GeneType *genes = new P2GeneType;
	genes->m_00 = old.m_genes.m_00;
	genes->m_04 = old.m_genes.m_04;
	genes->m_08 = old.m_genes.m_08;
	genes->m_0c = old.m_genes.m_0c;
	genes->m_10 = old.m_genes.m_10;
	genes->m_14 = old.m_genes.m_14;
	genes->m_18 = old.m_genes.m_18;
	genes->m_1c = old.m_genes.m_1c;
	genes->m_20 = old.m_genes.m_20;
	genes->m_24 = old.m_genes.m_24;
	genes->m_28 = old.m_genes.m_28;
	genes->m_2c = old.m_genes.m_2c;
	genes->m_30 = old.m_genes.m_30;
	genes->m_34 = old.m_genes.m_34;
	pet.m_5bc04 = genes;
	pet.m_9bc = old.m_9bc;
	pet.m_colors.m_isSet = pet.m_colors.m_isChanged = false;
	pet.m_picture = old.m_picture;
	pet.m_5bb78 = new VeterinaryHistory;
	pet.m_5bb7c = new AssociationMatrix;
	for (i = 0; i < 200; i++)
		if (old.m_attitudes[i].m_key != -1)
			pet.m_5bb7c->Load(old.m_attitudes[i]);
	pet.m_5bb94 = 0;
	pet.m_5bb98 = false;
	pet.m_5bba0 = PercentChance(50);
	pet.m_5bba1 = false;
	pet.m_5bbbc = rand2(100000, 999999);
	pet.m_5bbc0 = 0;
	pet.m_5bbc4 = 0;
	pet.m_5bbc8 = false;
	pet.m_5bbf0 = 0;
	pet.m_5bba8 = new TextInfo(g_ShlGlobals->m_userName, -1);
	return true;
}

// Guessed names, perhaps members of LoadInfo. Proven: that four small inline calls stand behind the assignment of the
// smart pointer, by what is called there and what is put in place.
static inline int GetFlags(const LoadInfo &info) { return info.m_flags; }
static inline void SetFlags(LoadInfo &info, int flags) { info.m_flags = flags; }
static inline void AddFlags(LoadInfo &info, int flags) { info.m_flags |= flags; }
static inline void SetVersion(LoadInfo &info, int version) { info.m_version = version; }

// Guessed name, as NewToy in Host.cpp. That it is a function is shown by the order of its arguments below.
static inline PetSprite *NewPet(const char *name, int count)
{
	return dynamic_cast<PetSprite *>(XDownload::DLLNew((ELoadType)0, name, count));
}

void PetzInfo::FixUpVersionIIPetz(bool isNew)
{
	for (int i = 0; i < s_AdoptedPetLoadInfo.GetSize(); i++) {
		if (s_AdoptedPetPetzInfo[i]->m_5bc04) {
			PetSprite *pet = NewPet(s_AdoptedPetLoadInfo[i].m_displayName, s_AdoptedPetLoadInfo[i].m_count);
			if (pet) {
				s_AdoptedPetPetzInfo[i]->m_5bba4->SetAdopted(XTimestamp());
				bool isSexUnknown;
				if (s_AdoptedPetLoadInfo[i].m_flags & 0xc00) {
					isSexUnknown = false;
					s_AdoptedPetPetzInfo[i]->m_5bba0 = (s_AdoptedPetLoadInfo[i].m_flags & 0x800) != 0;
					s_AdoptedPetPetzInfo[i]->m_5bba4->SetFemale(s_AdoptedPetPetzInfo[i]->m_5bba0);
					s_AdoptedPetLoadInfo[i].m_flags &= ~0xc00;
				}
				else
					isSexUnknown = true;
				DeleteObject(pet->m_petzInfo);
				pet->m_petzInfo = XTSmartPtr<PetzInfo *>(s_AdoptedPetPetzInfo[i]);
				pet->InitBreedSprite(s_AdoptedPetLoadInfo[i], true);
				pet->CreateHeadShot(eColor0xF3);
				int flags = GetFlags(s_AdoptedPetLoadInfo[i]);
				if (isNew)
					AddFlags(pet->m_loadInfo, 0x200);
				delete pet;
				if (isSexUnknown)
					flags |= 0xc00;
				SetFlags(s_AdoptedPetLoadInfo[i], flags);
				SetVersion(s_AdoptedPetLoadInfo[i], VERSION_3);
			}
		}
	}
}

const char *PetzInfo::GetBreedText(int i)
{
	if (s_AdoptedPetPetzInfo[i]->m_5bba4->m_purebred)
		return s_AdoptedPetLoadInfo[i].m_name;
	if (!*s_MixedBreedText)
		GetPetzString(0x1c05, s_MixedBreedText, sizeof(s_MixedBreedText));
	return s_MixedBreedText;
}

int PetzInfo::GetNewbornAge()
{
	return 0;
}

bool PetzInfo::GetIsNewborn() const
{
	int age = m_biorhythms[8].GetVal();
	return age >= GetNewbornAge() && age < GetInfantAge();
}

int PetzInfo::GetInfantAge()
{
	return 6;
}

bool PetzInfo::GetIsInfant() const
{
	int age = m_biorhythms[8].GetVal();
	return age >= GetInfantAge() && age < GetJuvenileAge();
}

int PetzInfo::GetJuvenileAge()
{
	return 12;
}

bool PetzInfo::GetIsJuvenile() const
{
	int age = m_biorhythms[8].GetVal();
	if (age < GetJuvenileAge())
		return false;
	if (age >= GetAdultAge())
		return false;
	age -= GetJuvenileAge();
	const int &years = age;
	return PercentChance((int)(years * (100.0 / 18.0)));
}

bool PetzInfo::GetIsReallyJuvenile() const
{
	int age = m_biorhythms[8].GetVal();
	return age >= GetJuvenileAge() && age < GetAdultAge();
}

int PetzInfo::GetAdultAge()
{
	return 30;
}

bool PetzInfo::GetIsAdult() const
{
	int age = m_biorhythms[8].GetVal();
	return age >= GetJuvenileAge() && !GetIsJuvenile();
}

bool PetzInfo::GetIsReallyAdult() const
{
	return m_biorhythms[8].GetVal() >= GetAdultAge();
}

bool PetzInfo::GetIsAtBreedableAge() const
{
	return m_biorhythms[8].GetVal() >= GetAdultAge();
}

bool PetzInfo::GetIsDependent() const
{
	return m_isDependent;
}

bool PetzInfo::GetIsRunaway()
{
	if (m_biorhythms[7].GetVal() >= m_0028) {
		if (!m_isDependent && !m_5bbf4)
			return true;
		m_biorhythms[7].SetVal(0);
	}
	return false;
}

// Writes one field or the count of a list.
#define WRITE(field) do { to.write((const char *)&(field), sizeof(field)); } while (0)
#define READ(field) do { from.read((char *)&(field), sizeof(field)); } while (0)

void PetzInfo::StreamOut(ostream &to) const
{
	PetzInfoPODandThumb::StreamOut(to);
	WRITE(c_InfoFileTag);
	((PetzInfo *)this)->m_lnzInfo.StreamOut(to);
	WRITE(c_InfoFileTag);
	WRITE(m_5bba0);
	WRITE(m_5bba1);
	WRITE(m_isDependent);
	bool isPregnant = m_5bb8c != 0;
	WRITE(isPregnant);
	m_5bb78->StreamOut(to);
	if (m_5bb88)
		m_5bb88->StreamOut(to);
	if (isPregnant) {
		m_5bb8c->StreamOut(to);
		m_5bb9c->StreamOut(to);
		m_5bb90->StreamOut(to);
		WRITE(m_5bb94);
		WRITE(m_5bb98);
	}
	WRITE(c_InfoFileTag);
	if (m_5bb80)
		m_5bb80->StreamOut(to);
	if (m_5bb84)
		m_5bb84->StreamOut(to);
	if (m_5bb7c)
		m_5bb7c->StreamOut(to);
	WRITE(c_InfoFileTag3);
	WRITE(m_5bbf0);
	if (m_5bba4)
		m_5bba4->StreamOut(to);
	if (m_5bba8)
		m_5bba8->StreamOut(to);
	if (m_5bbac)
		m_5bbac->StreamOut(to);
	int count = m_5bbb0.GetSize();
	WRITE(count);
	for (int i = 0; i < count; i++)
		m_5bbb0[i]->StreamOut(to);
	bool hasYoung = m_5bbf4 != 0;
	WRITE(hasYoung);
	if (m_5bbf4)
		m_5bbf4->StreamOut(to);
	WRITE(m_5bbbc);
	WRITE(m_5bbc0);
	WRITE(m_5bbc4);
	WRITE(m_5bbc8);
	count = m_5bbcc.GetSize();
	WRITE(count);
	for (i = 0; i < count; i++)
		WRITE(m_5bbcc[i]);
	count = m_5bbd8.GetSize();
	WRITE(count);
	for (i = 0; i < count; i++)
		WRITE(m_5bbd8[i]);
	count = m_5bbe4.GetSize();
	WRITE(count);
	for (i = 0; i < count; i++)
		WRITE(m_5bbe4[i]);
}

void PetzInfo::StreamIn(istream &from)
{
	PetzInfoPODandThumb::StreamIn(from);
	char tag[sizeof(c_InfoFileTag)];
	READ(tag);
	if (from.good() && !memcmp(tag, c_InfoFileTag, sizeof(c_InfoFileTag))) {
		m_lnzInfo.StreamIn(from);
		if (from.good()) {
			READ(tag);
			if (from.good() && !memcmp(tag, c_InfoFileTag, sizeof(c_InfoFileTag))) {
				READ(m_5bba0);
				READ(m_5bba1);
				READ(m_isDependent);
				bool isPregnant;
				READ(isPregnant);
				m_5bb78 = new VeterinaryHistory;
				m_5bb78->StreamIn(from);
				m_5bb88 = new Genome;
				m_5bb88->StreamIn(from);
				if (isPregnant) {
					m_5bb8c = new Genome;
					m_5bb8c->StreamIn(from);
					m_5bb9c = new LnzInfo;
					m_5bb9c->StreamIn(from);
					m_5bb90 = new AncestryInfo;
					m_5bb90->StreamIn(from);
					READ(m_5bb94);
					READ(m_5bb98);
				}
				READ(tag);
				if (memcmp(tag, c_InfoFileTag, sizeof(c_InfoFileTag))) {
					from.clear(ios::failbit);
					return;
				}
				m_5bb80 = new SpriteDescriptor;
				m_5bb80->StreamIn(from);
				m_5bb84 = new GoalDescriptor;
				m_5bb84->StreamIn(from);
				m_5bb7c = new AssociationMatrix;
				m_5bb7c->StreamIn(from);
				from.read(tag, sizeof(c_InfoFileTag3));
				if (from.good() && !memcmp(tag, c_InfoFileTag3, sizeof(c_InfoFileTag3))) {
					READ(m_5bbf0);
					m_5bba4 = new AncestryInfo;
					m_5bba4->StreamIn(from);
					m_5bba8 = new TextInfo;
					m_5bba8->StreamIn(from);
					m_5bbac = new CommentInfo;
					m_5bbac->StreamIn(from);
					int count;
					READ(count);
					for (int i = 0; i < count; i++) {
						CommentInfo *comment = new CommentInfo;
						comment->StreamIn(from);
						m_5bbb0.Append(comment);
					}
					bool hasYoung;
					READ(hasYoung);
					if (hasYoung) {
						PetzInfo *young = new PetzInfo;
						young->StreamIn(from);
						m_5bbf4 = XTSmartPtr<PetzInfo *>(young);
					}
					READ(m_5bbbc);
					READ(m_5bbc0);
					READ(m_5bbc4);
					READ(m_5bbc8);
					READ(count);
					m_5bbcc.SetN(count);
					for (i = 0; i < count; i++)
						READ(m_5bbcc[i]);
					READ(count);
					m_5bbd8.SetN(count);
					for (i = 0; i < count; i++)
						READ(m_5bbd8[i]);
					READ(count);
					m_5bbe4.SetN(count);
					for (i = 0; i < count; i++)
						READ(m_5bbe4[i]);
				} else
					from.clear(ios::failbit);
			} else
				from.clear(ios::failbit);
		}
	} else
		from.clear(ios::failbit);
}

void PetzInfoPOD::StreamOut(ostream &to) const
{
	WRITE(c_InfoFileTag);
	WRITE(m_0004);
	WRITE(m_0008);
	WRITE(m_000c);
	WRITE(m_0010);
	WRITE(m_0014);
	WRITE(m_0018);
	WRITE(m_001c);
	WRITE(m_0024);
	WRITE(m_0028);
	WRITE(m_002c);
	WRITE(m_0030);
	WRITE(m_0034);
	WRITE(m_0038);
	WRITE(m_003c);
	WRITE(m_0040);
	WRITE(m_0044);
	WRITE(m_0048);
	WRITE(m_004c);
	WRITE(m_tricks);
	for (int i = 0; i < 9; i++)
		m_biorhythms[i].StreamOut(to);
	WRITE(m_9bc);
	m_colors.StreamOut(to);
}

void PetzInfoPOD::StreamIn(istream &from)
{
	char tag[sizeof(c_InfoFileTag)];
	READ(tag);
	READ(m_0004);
	READ(m_0008);
	READ(m_000c);
	READ(m_0010);
	READ(m_0014);
	READ(m_0018);
	READ(m_001c);
	READ(m_0024);
	READ(m_0028);
	READ(m_002c);
	READ(m_0030);
	READ(m_0034);
	READ(m_0038);
	READ(m_003c);
	READ(m_0040);
	READ(m_0044);
	READ(m_0048);
	READ(m_004c);
	READ(m_tricks);
	for (int i = 0; i < 9; i++)
		m_biorhythms[i].StreamIn(from);
	READ(m_9bc);
	m_colors.StreamIn(from);
}

void PetzInfoPODandThumb::StreamOut(ostream &to) const
{
	PetzInfoPOD::StreamOut(to);
	WRITE(m_picture);
}

void PetzInfoPODandThumb::StreamIn(istream &from)
{
	PetzInfoPOD::StreamIn(from);
	XDib *picture;	// a pointer from long ago
	READ(picture);
}
