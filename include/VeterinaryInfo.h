// What a pet's file keeps about its health and its family. Names of the classes and functions true, of the
// fields guessed. That the four classes stand in one header is guessed too.
#ifndef VETERINARYINFO_H
#define VETERINARYINFO_H

#include "PfVector.h"
#include "XTimestamp.h"
#include "XGUID.h"

class istream;
class ostream;
class PetzInfo;

// One kind of finding with its last values and when they were taken.
class VeterinaryInfo {
public:
	VeterinaryInfo();
	VeterinaryInfo(unsigned long kind, int most);
	VeterinaryInfo(const VeterinaryInfo &other);
	~VeterinaryInfo();
	void AddInfo(const XTimestamp &time, int value);
	void SynchTime(long seconds);
	void Print() const;
	void StreamOut(ostream &stream) const;
	void StreamIn(istream &stream);

	unsigned long m_kind;			// 0x00  four letters
	int m_most;				// 0x04  so many values are kept
	pfvector_unsafe<XTimestamp> m_times;	// 0x08
	pfvector_unsafe<int> m_values;		// 0x14
};

// The nine biorhythms at one moment.
class BiorhythmInfo {
public:
	BiorhythmInfo();
	BiorhythmInfo(const PetzInfo &info);
	BiorhythmInfo(const BiorhythmInfo &other);
	~BiorhythmInfo();
	void StreamOut(ostream &stream) const;
	void StreamIn(istream &stream);
	void Print() const;

	XTimestamp m_time;			// 0x00
	pfarray<int, 9> m_values;		// 0x04
};

class VeterinaryHistory {
public:
	VeterinaryHistory();
	VeterinaryHistory(const VeterinaryHistory &other);
	~VeterinaryHistory();
	void Record(unsigned long kind, int value, long seconds);
	void RecordBiorhythms(const PetzInfo &info);
	void SynchTime(long seconds);
	int FindDiagnosticInfo(unsigned long kind) const;
	void Print() const;
	void StreamOut(ostream &stream) const;
	void StreamIn(istream &stream);

	static const int c_MaxBiorhythmChecks;

	pfvector<VeterinaryInfo *, const char *> m_infos;	// 0x00
	pfvector_unsafe<BiorhythmInfo *> m_biorhythms;	// 0x0c
};

class AncestryInfo {
public:
	AncestryInfo();
	AncestryInfo(bool female, bool purebred);
	AncestryInfo(const AncestryInfo &other);
	~AncestryInfo();
	AncestryInfo *CloneAncestry(const AncestryInfo &other);
	void AdoptMother(AncestryInfo *mother);
	void AdoptFather(AncestryInfo *father);
	void SetName(const char *name);
	void SetBreed(const char *breed);
	void SetAdopter(const char *adopter);
	void StreamOut(ostream &stream) const;
	void StreamIn(istream &stream);
	// guessed names: GetMother by DoReturnPetDialog, the three others by DrawNextNode, which reads all three at once
	AncestryInfo *GetMother() const { return m_mother; }
	char *GetName() const { return m_name; }
	char *GetBreed() const { return m_breed; }
	char *GetAdopter() const { return m_adopter; }
	unsigned int GetGenerations() const { return m_generations; }	// guessed name; the inliner needs it

	AncestryInfo *m_mother;			// 0x00
	AncestryInfo *m_father;			// 0x04
	char *m_name;				// 0x08
	char *m_breed;				// 0x0c
	char *m_adopter;			// 0x10
	XTimestamp m_0014;			// 0x14
	// Guessed names. That SetAdopted and SetFemale are two is shown by PetzInfo::FixUpVersionIIPetz, which matches only with both.
	void SetBorn(const XTimestamp &time) { m_0014 = time; }
	void SetAdopted(const XTimestamp &time) { m_adopted = time; }
	void SetFemale(bool isFemale) { m_female = isFemale; }

	XTimestamp m_adopted;			// 0x18
	XGUID m_id;				// 0x1c
	unsigned int m_generations;		// 0x2c
	bool m_purebred;			// 0x30
	bool m_female;				// 0x31
};

#endif
