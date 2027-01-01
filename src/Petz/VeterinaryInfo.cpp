#include "PetzCommon.h"
#include "VeterinaryInfo.h"
#include "PetzInfo.h"
#include <iostream.h>
#include <string.h>

const int VeterinaryHistory::c_MaxBiorhythmChecks = 10;

VeterinaryInfo::VeterinaryInfo() : m_kind('    '), m_most(30)
{
}

VeterinaryInfo::VeterinaryInfo(unsigned long kind, int most) : m_kind(kind), m_most(most)
{
}

VeterinaryInfo::VeterinaryInfo(const VeterinaryInfo &other)
	: m_kind(other.m_kind), m_most(other.m_most), m_times(other.m_times), m_values(other.m_values)
{
}

VeterinaryInfo::~VeterinaryInfo()
{
}

void VeterinaryInfo::AddInfo(const XTimestamp &time, int value)
{
	if (m_values.GetSize() == m_most) {
		m_values.Remove(0);
		m_times.Remove(0);
	}
	m_values.Append(value);
	m_times.Append(time);
}

void VeterinaryInfo::SynchTime(long seconds)
{
	for (int i = 0; i < m_times.GetSize(); i++)
		m_times[i].m_time += seconds;
}

void VeterinaryInfo::Print() const
{
}

BiorhythmInfo::BiorhythmInfo()
{
	m_values.SetNull();
}

BiorhythmInfo::BiorhythmInfo(const PetzInfo &info)
{
	for (int i = 0; i < 9; i++)
		m_values[i] = info.m_biorhythms[i].GetVal();
}

BiorhythmInfo::BiorhythmInfo(const BiorhythmInfo &other) : m_time(other.m_time)
{
	for (int i = 0; i < 9; i++)
		m_values[i] = other.m_values[i];
}

BiorhythmInfo::~BiorhythmInfo()
{
}

void BiorhythmInfo::StreamOut(ostream &stream) const
{
	stream.write((const char *)&m_values, sizeof(m_values));
	stream.write((const char *)&m_time, sizeof(m_time));
}

void BiorhythmInfo::StreamIn(istream &stream)
{
	stream.read((char *)&m_values, sizeof(m_values));
	stream.read((char *)&m_time, sizeof(m_time));
}

void BiorhythmInfo::Print() const
{
}

VeterinaryHistory::VeterinaryHistory()
{
}

VeterinaryHistory::VeterinaryHistory(const VeterinaryHistory &other)
{
	int i;
	for (i = 0; i < other.m_infos.GetSize(); i++)
		m_infos.Append(new VeterinaryInfo(*other.m_infos[i]));
	for (i = 0; i < other.m_biorhythms.GetSize(); i++)
		m_biorhythms.Append(new BiorhythmInfo(*other.m_biorhythms[i]));
}

VeterinaryHistory::~VeterinaryHistory()
{
	m_infos.DeletePointers();
	m_biorhythms.DeletePointers();
}

void VeterinaryHistory::Record(unsigned long kind, int value, long seconds)
{
	XTimestamp now;
	int at = FindDiagnosticInfo(kind);
	if (at >= 0) {
		VeterinaryInfo *info = m_infos[at];
		if (now.m_time - info->m_times[info->m_times.GetSize() - 1].m_time > seconds)
			info->AddInfo(now, value);
	} else {
		VeterinaryInfo *info = new VeterinaryInfo(kind, 30);
		info->AddInfo(now, value);
		m_infos.Append(info);
	}
}

// guessed
inline int DayOfYear(const XTimestamp &time) { return time.GetLocalTime()->tm_yday; }

void VeterinaryHistory::RecordBiorhythms(const PetzInfo &info)
{
	if (m_biorhythms.GetSize()
		&& DayOfYear(m_biorhythms[m_biorhythms.GetSize() - 1]->m_time) == DayOfYear(XTimestamp()))
		return;
	if (m_biorhythms.GetSize() == c_MaxBiorhythmChecks)
		m_biorhythms.Remove(0);
	m_biorhythms.Append(new BiorhythmInfo(info));
}

void VeterinaryHistory::SynchTime(long seconds)
{
	for (int i = 0; i < m_infos.GetSize(); i++)
		m_infos[i]->SynchTime(seconds);
}

int VeterinaryHistory::FindDiagnosticInfo(unsigned long kind) const
{
	for (int i = 0; i < m_infos.GetSize(); i++)
		if (m_infos[i]->m_kind == kind)
			return i;
	return -1;
}

void VeterinaryHistory::Print() const
{
}

void VeterinaryInfo::StreamOut(ostream &stream) const
{
	stream.write((const char *)&m_kind, sizeof(m_kind));
	stream.write((const char *)&m_most, sizeof(m_most));
	int count = m_times.GetSize();
	stream.write((const char *)&count, sizeof(count));
	int i;
	for (i = 0; i < count; i++)
		stream.write((const char *)&m_times[i], sizeof(XTimestamp));
	count = m_values.GetSize();
	stream.write((const char *)&count, sizeof(count));
	for (i = 0; i < count; i++)
		stream.write((const char *)&m_values[i], sizeof(int));
}

void VeterinaryInfo::StreamIn(istream &stream)
{
	stream.read((char *)&m_kind, sizeof(m_kind));
	stream.read((char *)&m_most, sizeof(m_most));
	int count;
	long time;
	int value;
	stream.read((char *)&count, sizeof(count));
	m_times.SetN(count);
	int i;
	for (i = 0; i < count; i++) {
		stream.read((char *)&time, sizeof(time));
		m_times[i].m_time = time;
	}
	stream.read((char *)&count, sizeof(count));
	m_values.SetN(count);
	for (i = 0; i < count; i++) {
		stream.read((char *)&value, sizeof(value));
		m_values[i] = value;
	}
}

void VeterinaryHistory::StreamOut(ostream &stream) const
{
	int count = m_infos.GetSize();
	stream.write((const char *)&count, sizeof(count));
	int i;
	for (i = 0; i < count; i++)
		m_infos[i]->StreamOut(stream);
	count = m_biorhythms.GetSize();
	stream.write((const char *)&count, sizeof(count));
	for (i = 0; i < count; i++)
		m_biorhythms[i]->StreamOut(stream);
}

void VeterinaryHistory::StreamIn(istream &stream)
{
	int count;
	stream.read((char *)&count, sizeof(count));
	int i;
	for (i = 0; i < count; i++) {
		VeterinaryInfo *info = new VeterinaryInfo;
		info->StreamIn(stream);
		m_infos.Append(info);
	}
	stream.read((char *)&count, sizeof(count));
	for (i = 0; i < count; i++) {
		BiorhythmInfo *info = new BiorhythmInfo;
		info->StreamIn(stream);
		m_biorhythms.Append(info);
	}
}

AncestryInfo::AncestryInfo()
	: m_mother(0), m_father(0), m_name(0), m_breed(0), m_adopter(0), m_0014(0), m_adopted(0), m_generations(1),
	  m_purebred(false), m_female(false)
{
}

AncestryInfo::AncestryInfo(bool female, bool purebred)
	: m_mother(0), m_father(0), m_name(0), m_breed(0), m_adopter(0), m_0014(0), m_adopted(0), m_generations(1),
	  m_purebred(purebred), m_female(female)
{
}

AncestryInfo::AncestryInfo(const AncestryInfo &other)
	: m_mother(0), m_father(0), m_name(0), m_breed(0), m_adopter(0), m_0014(other.m_0014),
	  m_adopted(other.m_adopted), m_id(other.m_id), m_generations(other.m_generations),
	  m_purebred(other.m_purebred), m_female(other.m_female)
{
	if (other.m_name) {
		m_name = new char[strlen(other.m_name) + 1];
		strcpy(m_name, other.m_name);
	}
	if (other.m_breed) {
		m_breed = new char[strlen(other.m_breed) + 1];
		strcpy(m_breed, other.m_breed);
	}
	if (other.m_adopter) {
		m_adopter = new char[strlen(other.m_adopter) + 1];
		strcpy(m_adopter, other.m_adopter);
	}
}

AncestryInfo::~AncestryInfo()
{
	SafeDeleteVector(m_name);
	SafeDeleteVector(m_breed);
	SafeDeleteVector(m_adopter);
	SafeDelete(m_mother);
	SafeDelete(m_father);
}

AncestryInfo *AncestryInfo::CloneAncestry(const AncestryInfo &other)
{
	AncestryInfo *info = new AncestryInfo(other);
	if (other.m_mother)
		info->AdoptMother(info->CloneAncestry(*other.m_mother));
	if (other.m_father)
		info->AdoptFather(info->CloneAncestry(*other.m_father));
	return info;
}

void AncestryInfo::AdoptMother(AncestryInfo *mother)
{
	SafeDelete(m_mother);
	m_mother = mother;
	if (m_father)
		m_generations = m_mother->GetGenerations() > m_father->GetGenerations() ? m_mother->GetGenerations() : m_father->GetGenerations();
	else
		m_generations = m_mother->GetGenerations();
	m_generations++;
}

void AncestryInfo::AdoptFather(AncestryInfo *father)
{
	SafeDelete(m_father);
	m_father = father;
	if (m_mother)
		m_generations = m_mother->GetGenerations() > m_father->GetGenerations() ? m_mother->GetGenerations() : m_father->GetGenerations();
	else
		m_generations = m_father->GetGenerations();
	m_generations++;
}

void AncestryInfo::SetName(const char *name)
{
	SafeDeleteVector(m_name);
	m_name = 0;
	if (name) {
		m_name = new char[strlen(name) + 1];
		strcpy(m_name, name);
	}
}

void AncestryInfo::SetBreed(const char *breed)
{
	SafeDeleteVector(m_breed);
	m_breed = 0;
	if (breed) {
		m_breed = new char[strlen(breed) + 1];
		strcpy(m_breed, breed);
	}
}

void AncestryInfo::SetAdopter(const char *adopter)
{
	SafeDeleteVector(m_adopter);
	m_adopter = 0;
	if (adopter) {
		m_adopter = new char[strlen(adopter) + 1];
		strcpy(m_adopter, adopter);
	}
}

void AncestryInfo::StreamOut(ostream &stream) const
{
	stream.write((const char *)&m_id, sizeof(m_id));
	int length = m_name ? strlen(m_name) : 0;
	stream.write((const char *)&length, sizeof(length));
	if (length > 0)
		stream.write(m_name, length);
	length = m_breed ? strlen(m_breed) : 0;
	stream.write((const char *)&length, sizeof(length));
	if (length > 0)
		stream.write(m_breed, length);
	length = m_adopter ? strlen(m_adopter) : 0;
	stream.write((const char *)&length, sizeof(length));
	if (length > 0)
		stream.write(m_adopter, length);
	stream.write((const char *)&m_adopted, sizeof(m_adopted));
	stream.write((const char *)&m_0014, sizeof(m_0014));
	stream.write((const char *)&m_generations, sizeof(m_generations));
	unsigned char flags = 0;
	if (m_purebred)
		flags |= 1;
	if (m_female)
		flags |= 2;
	stream.write((const char *)&flags, sizeof(flags));
	bool known = m_mother != 0;
	stream.write((const char *)&known, sizeof(known));
	if (known)
		m_mother->StreamOut(stream);
	known = m_father != 0;
	stream.write((const char *)&known, sizeof(known));
	if (known)
		m_father->StreamOut(stream);
}

void AncestryInfo::StreamIn(istream &stream)
{
	stream.read((char *)&m_id, sizeof(m_id));
	int length;
	stream.read((char *)&length, sizeof(length));
	if (length > 0) {
		m_name = new char[length + 1];
		stream.read(m_name, length);
		m_name[length] = 0;
	}
	stream.read((char *)&length, sizeof(length));
	if (length > 0) {
		m_breed = new char[length + 1];
		stream.read(m_breed, length);
		m_breed[length] = 0;
	}
	stream.read((char *)&length, sizeof(length));
	if (length > 0) {
		m_adopter = new char[length + 1];
		stream.read(m_adopter, length);
		m_adopter[length] = 0;
	}
	long time;
	stream.read((char *)&time, sizeof(time));
	m_adopted = time;
	stream.read((char *)&time, sizeof(time));
	m_0014 = time;
	stream.read((char *)&m_generations, sizeof(m_generations));
	unsigned char flags = 0;
	stream.read((char *)&flags, sizeof(flags));
	m_purebred = (flags & 1) != 0;
	m_female = (flags & 2) != 0;
	bool known;
	stream.read((char *)&known, sizeof(known));
	if (known) {
		m_mother = new AncestryInfo;
		m_mother->StreamIn(stream);
	}
	stream.read((char *)&known, sizeof(known));
	if (known) {
		m_father = new AncestryInfo;
		m_father->StreamIn(stream);
	}
}
