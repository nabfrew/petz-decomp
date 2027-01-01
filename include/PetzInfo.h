// What is kept of a pet in its file.
// Names of functions and types true, of fields guessed; m_xxxx: its place, use not known.
#ifndef PETZINFO_H
#define PETZINFO_H

#include "PfVector.h"
#include "XDLink.h"
#include "XBrain.h"
#include "XBallz.h"
#include "LnzInfo.h"
#include "XGUID.h"
#include "XTimestamp.h"

class AncestryInfo;
class AssociationMatrix;
class CommentInfo;
class Genome;
class GoalDescriptor;
class LoadInfo;
class SpriteDescriptor;
class TextInfo;
class VeterinaryHistory;
class XDib;
enum ELoadType;
enum PetPlanName;

// name true; that the compiler makes its constructor is proven, and by that what the fields are
struct HistoryType {
	XGUID m_id;		// 0x00
	XTimestamp m_time;	// 0x10
	int m_14;
};

// What is learnt for a gesture. True name of the type, the fields guessed.
struct TrickMemoryType {
	PetPlanName m_plan;	// 0x00
	int m_trick;		// 0x04  an action; for the plan 105 another number
	int m_hardTrick;	// 0x08  -1: none; now and then done instead when the trick is known well
	int m_number;		// 0x0c  given to the plan when there is no sprite
	int m_strength;		// 0x10  in percent
};

class PetzInfoPOD {
public:
	virtual ~PetzInfoPOD() { }	// 0x000
	virtual void StreamOut(ostream &) const;	// 0x004
	virtual void StreamIn(istream &);	// 0x008
	PetzInfoPOD();
	PetzInfoPOD &operator=(const PetzInfoPOD &);

	bool m_0004;	// 0x0004
	int m_0008;	// 0x0008  ?
	int m_000c;	// 0x000c
	int m_0010;	// 0x0010
	int m_0014;	// 0x0014
	int m_0018;	// 0x0018
	int m_001c;	// 0x001c  ?
	int m_0020;	// 0x0020
	int m_0024;	// 0x0024
	int m_0028;	// 0x0028  ?
	bool m_002c;	// 0x002c
	XTimestamp m_0030;	// 0x0030
	XTimestamp m_0034;	// 0x0034
	XTimestamp m_0038;	// 0x0038
	XTimestamp m_003c;	// 0x003c
	XTimestamp m_0040;	// 0x0040
	XTimestamp m_0044;	// 0x0044
	XTimestamp m_0048;	// 0x0048
	unsigned int m_004c;	// 0x004c  ?
	// for each flavour of what is held out, each gesture and each of three alternatives; the name guessed
	TrickMemoryType m_tricks[8][5][3];	// 0x0050
	pfvector<XBrain, const char *> m_biorhythms;	// 0x09b0
	int m_9bc;	// 0x09bc  a number of the clock of Windows, so that two files of one pet can be told apart
	PetSavedColorInfo m_colors;	// 0x09c0
};

class PetzInfoPODandThumb : public PetzInfoPOD {
public:
	PetzInfoPODandThumb();
	virtual ~PetzInfoPODandThumb();
	virtual void StreamOut(ostream &) const;
	virtual void StreamIn(istream &);
	HBITMAP GetPictureHandle() const;	// guessed name; written out in Wintrfce.cpp, which has XDib.h

	XDib *m_picture;	// 0x1404
};

class PetzInfo : public PetzInfoPODandThumb, public XSmartObject {
public:
	virtual bool IsAdopted() const;	// 0x00c
	static void DeallocatePetzInfoArray();
	PetzInfo();
	virtual ~PetzInfo();
	static int SessionIDtoIndex(short);
	static unsigned short CheckSum(const void *, unsigned int);
	static void MoveBadPetzFile(const char *, const char *);
	static bool LoadAPet(ifstream &, LoadInfo &, PetzInfo &, bool, bool &, bool &);
	static bool SaveAPet(const char *, const LoadInfo &, PetzInfo &);
	static bool LoadAnAdoptedPet(const char *, LoadInfo &, PetzInfo &, long *, bool);
	static void FixUpGuids(LoadInfo &, PetzInfo *, long &, pfvector<long, const char *> &);
	static void LoadAdoptedPets();
	static bool SaveAnAdoptedPet(const LoadInfo &, PetzInfo &, bool);
	static bool UpdatePetsStuff();
	static void SaveAdoptedPets();
	static ELoadType CheckForValidV2Pet(const char *);
	static ELoadType CheckForValidV3Pet(const char *);
	static bool LoadAV2Pet(ifstream &, PetzInfo &, unsigned short);
	static void FixUpVersionIIPetz(bool);
	static const char *GetBreedText(int);
	static int GetNewbornAge();
	bool GetIsNewborn() const;
	static int GetInfantAge();
	bool GetIsInfant() const;
	static int GetJuvenileAge();
	bool GetIsJuvenile() const;
	bool GetIsReallyJuvenile() const;
	static int GetAdultAge();
	bool GetIsAdult() const;
	bool GetIsReallyAdult() const;
	bool GetIsAtBreedableAge() const;
	bool GetIsDependent() const;
	bool GetIsRunaway();
	// guessed names, by InitPetSprite: the time is taken before the pointer is read
	void SetTime5bbc0(int seconds) { m_5bbc0 = seconds; }
	void SetTime5bbc4(int seconds) { m_5bbc4 = seconds; }
	virtual void StreamOut(ostream &) const;
	virtual void StreamIn(istream &);
private:
	static char s_MixedBreedText[50];
public:
	static pfvector_unsafe<LoadInfo> s_AdoptedPetLoadInfo;
	static pfvector_safe<XTSmartPtr<PetzInfo *> > s_AdoptedPetPetzInfo;

	LnzInfo m_lnzInfo;	// 0x1414
	VeterinaryHistory *m_5bb78;	// 0x5bb78
	AssociationMatrix *m_5bb7c;	// 0x5bb7c
	SpriteDescriptor *m_5bb80;	// 0x5bb80
	GoalDescriptor *m_5bb84;	// 0x5bb84
	Genome *m_5bb88;	// 0x5bb88
	Genome *m_5bb8c;	// 0x5bb8c
	AncestryInfo *m_5bb90;	// 0x5bb90
	int m_5bb94;	// 0x5bb94
	bool m_5bb98;	// 0x5bb98
	LnzInfo *m_5bb9c;	// 0x5bb9c
	bool m_5bba0;	// 0x5bba0
	bool m_5bba1;	// 0x5bba1
	bool m_isDependent;	// 0x5bba2
	AncestryInfo *m_5bba4;	// 0x5bba4
	TextInfo *m_5bba8;	// 0x5bba8
	CommentInfo *m_5bbac;	// 0x5bbac
	pfvector<CommentInfo *, const char *> m_5bbb0;	// 0x5bbb0
	int m_5bbbc;	// 0x5bbbc  ?
	XTimestamp m_5bbc0;	// 0x5bbc0
	XTimestamp m_5bbc4;	// 0x5bbc4
	bool m_5bbc8;	// 0x5bbc8
	pfvector<HistoryType, const char *> m_5bbcc;	// 0x5bbcc
	pfvector<HistoryType, const char *> m_5bbd8;	// 0x5bbd8
	pfvector<HistoryType, const char *> m_5bbe4;	// 0x5bbe4
	long m_5bbf0;	// 0x5bbf0  ?
	XTSmartPtr<PetzInfo *> m_5bbf4;	// 0x5bbf4
	void *m_5bc04;	// 0x5bc04
};

#endif
