// The looks of a pet: how they are loaded, kept in its file, and mixed from those of its parents.
#include "PetzCommon.h"
#include "XStruct.h"
#include "Traits.h"
#include "Affinity.h"
#include "XSystem.h"
#include "XLinez.h"
#include "XSex.h"
#include "XPhenotype.h"
#include "Clothing.h"
#include "Genome.h"
#include "PetzInfo.h"
#include "LnzInfo.h"
#include "LoadInfo.h"
#include "DownloadInfo.h"
#include "xdownload.h"
#include "VeterinaryInfo.h"
#include "PetSprite.h"
#include "Area.h"
#include "Oberon.h"

// A list of DLLs that belongs to its owner. Name of the class true, those of its functions guessed.
template <class T> class XTLibraryListPtr {
public:
	XTLibraryListPtr() : m_list(0) {}
	~XTLibraryListPtr() { Delete(); }
	void Delete() { SafeDelete(m_list); }
	T *operator=(T *list)
	{
		SafeDelete(m_list);
		m_list = list;
		return list;
	}
	XTLibraryListPtr &operator=(const XTLibraryListPtr &other)
	{
		SafeDelete(m_list);
		m_list = other.m_list ? (T *)other.m_list->Clone() : 0;
		return *this;
	}
	operator T *() const { return m_list; }
	T *operator->() const { return m_list; }

	T *m_list;
};

// Names of the classes and functions true, of fields guessed.
class LnzInfo::Internals {
public:
	class BreedInfo {
	public:
		BreedInfo() : m_breed(-1) {}
		BreedInfo(short breed) : m_breed(breed) { m_name = DownloadInfo::GetBreedClassLoadInfo(m_breed).m_displayName; }
		void StreamOut(ostream &to) const	// guessed name
		{
			to.write((const char *)&m_breed, sizeof(m_breed));
			m_name.StreamOut(to);
		}

		short m_breed;		// 0x0
		mystring m_name;	// 0x4
	};
	// what is needed while a young one is made
	class BreedStuff {
	public:
		BreedStuff(XPhenotype &phenotype, Chromosome &first, Chromosome &second)
			: m_pets(eTrait_Count - 1), m_alleles(eTrait_Count), m_breeds(eTrait_Count - 1), m_phenotype(phenotype), m_first(first), m_second(second)
		{
			m_look.Set(-1);
			m_breedOfAncestor.Set(-1);
		}
		~BreedStuff()
		{
			int count = m_pets.m_size;
			for (AlpoSprite **pet = m_pets.m_data; count--; pet++)
				SafeDelete(*pet);
		}

		pfvector<AlpoSprite *, const char *> m_pets;	// 0x00  one of each breed
		pfvector<Allele, const char *> m_alleles;	// 0x0c  what the young one gets, by ETrait
		pfvector<short, const char *> m_breeds;	// 0x18
		pfarray<int, eTrait_Count> m_look;	// 0x24  for each trait an index into m_breeds
		pfarray<int, eTrait_Count> m_breedOfAncestor;	// 0x88  the same for each .lnz file of the phenotype
		XPhenotype &m_phenotype;	// 0xec
		Chromosome &m_first;		// 0xf0
		Chromosome &m_second;		// 0xf4
	};

	Internals() : m_breeds(2) {}
	~Internals() { m_libraries.Delete(); }
	const XLibraryList *MakeLibraryList(const XLibraryList *);
	void Clear() { m_breeds.SetNull(); m_libraries.Delete(); }	// guessed name
	void AppendAncestors(BreedStuff &, const Chromosome &);
	void CreateInitBreedList(BreedStuff &);
	void CreateBrdIndexAndLook(BreedStuff &);
	Allele MixNumericAllele(const BreedStuff &, ETrait) const;
	void CreatePhenotype(XPhenotype &, Chromosome &, Chromosome &, mystring &);
	void StreamIn(istream &from)	// guessed name, as the next two
	{
		from.read((char *)&m_clothes, sizeof(m_clothes));
		StreamInBreeds(m_breeds, from);
	}
	static void StreamInBreeds(pfvector<BreedInfo, const char *> &breeds, istream &from);	// guessed
	void StreamOut(ostream &to) const
	{
		to.write((const char *)&m_clothes, sizeof(m_clothes));
		to.write((const char *)&m_breeds.m_size, sizeof(m_breeds.m_size));
		for (int i = 0; i < m_breeds.GetSize(); i++)
			m_breeds[i].StreamOut(to);
	}

	pfarray<ClothingSpec, 17> m_clothes;	// 0x000
	XTLibraryListPtr<XLibraryListLarge> m_libraries;	// 0xd04
	pfvector<BreedInfo, const char *> m_breeds;	// 0xd08
};

inline void LnzInfo::Internals::StreamInBreeds(pfvector<BreedInfo, const char *> &breeds, istream &from)
{
	int count;
	from.read((char *)&count, sizeof(count));
	breeds.SetN(count);
	for (int i = 0; i < breeds.m_size; i++) {
		BreedInfo &info = breeds[i];
		from.read((char *)&info.m_breed, sizeof(info.m_breed));
		info.m_name.StreamIn(from);
	}
}

// guessed name
static inline void ClearAncestors(XPhenotype &phenotype) { phenotype.m_ancestors->m_list.SetNull(); }

// guessed names
static inline int GetLowest(const XPhenotype &phenotype, int trait)
{
	int low, high, normal;
	phenotype.GetInfo(trait, low, high, normal);
	return low;
}
static inline int GetHighest(const XPhenotype &phenotype, int trait)
{
	int low, high, normal;
	phenotype.GetInfo(trait, low, high, normal);
	return high;
}

// Guessed name. That it is a function of its own is shown by CreateInitBreedList.
static inline PetSprite *MakePet(const LoadInfo &info)
{
	return dynamic_cast<PetSprite *>(XDownload::DLLNew((ELoadType)0, info.m_displayName, 0));
}

// The original puts a comma only before the first breed that is missing, and none between the others.
#line 191
const XLibraryList *LnzInfo::Internals::MakeLibraryList(const XLibraryList *libraries)
{
	m_libraries.Delete();
	if (m_breeds.GetSize() > 1 || !libraries) {
		mystring names;
		int missing = 0;
		for (int i = 0; i < m_breeds.GetSize(); i++) {
			const LoadInfo *info = DownloadInfo::FindBreedClassLoadInfo(m_breeds[i].m_breed);
			PetSprite *pet = info ? MakePet(*info) : 0;
			if (!info) {
				if (!missing)
					names += ", ";
				names += m_breeds[i].m_name;
				missing++;
			} else if (!missing) {
				if (!m_libraries)
					m_libraries = new XLibraryListLarge(pet->GetLibraryList(), 2);
				else
					m_libraries->Append(pet->GetLibraryList());
			}
			delete pet;
		}
		if (missing) {
			m_libraries.Delete();
#line 212
			SafeStringCopy(XApex::theirErrorParamString1, names, 0x3ff); PETZ_THROW(0x46);
		}
	}
	if (!m_libraries)
		m_libraries = new XLibraryListLarge(libraries, 2);
	m_libraries->Append(g_Oberon.m_0004->GetAreaLibraryList());
	return m_libraries;
}

LnzInfo::LnzInfo() : m_seed(0)
{
	m_now.SetDefaults();
	m_young.SetDefaults();
	m_adult.SetDefaults();
	m_internals = new Internals;
}

LnzInfo::~LnzInfo()
{
	SafeDelete(m_internals);
}

const XLibraryList *LnzInfo::GetAncestorLibraryList() const
{
	return m_internals->m_libraries;
}

void LnzInfo::StreamIn(istream &from)
{
	m_young.StreamInCache(from);
	m_adult.StreamInCache(from);
	from.read((char *)&m_seed, sizeof(m_seed));
	m_internals->StreamIn(from);
}

void LnzInfo::StreamIn(const LnzInfo &other)
{
	m_young.StreamInCache(other.m_young);
	m_adult.StreamInCache(other.m_adult);
	*m_internals = *other.m_internals;
}

void LnzInfo::StreamOut(ostream &to)
{
	m_young.StreamOutCache(to);
	m_adult.StreamOutCache(to);
	if (m_now.IsValid() && m_now.m_clothing)
		m_now.m_clothing->SaveClothingSpec(m_internals->m_clothes);
	to.write((const char *)&m_seed, sizeof(m_seed));
	m_internals->StreamOut(to);
}

const Linez &LnzInfo::LoadAdultSexLinez(Linez &linez) const
{
	if (linez.LoadSexLinezFileIfExists(m_young.GetFileName(), m_young.GetRandSeed(), 0))
		return linez;
	return m_young;
}

void LnzInfo::Init(PetSprite *pet)
{
	m_internals->m_libraries.Delete();
	m_now.SetDefaultsAndClear();
	m_young.SetDefaultsAndClear();
	m_adult.SetDefaultsAndClear();
	if (pet && pet->m_petzInfo->m_5bb8c && pet->m_petzInfo->m_5bb9c)
		pet->m_petzInfo->m_5bb9c->Init(0);
}

void LnzInfo::Load(PetSprite &pet, const char *name, unsigned int seed)
{
	const XLibraryList *libraries = m_internals->MakeLibraryList(pet.GetLibraryList());
	if (pet.m_petzInfo->m_5bb8c && pet.m_petzInfo->m_5bb9c && pet.m_petzInfo->m_5bb9c->m_internals)
		pet.m_petzInfo->m_5bb9c->m_internals->MakeLibraryList(0);
	m_now.SetLibraries(libraries);
	m_young.SetLibraries(libraries);
	m_adult.SetLibraries(libraries);
	m_young.LoadLinezFile(name, pet.m_ballz, seed);
	char path[MAX_PATH];
	m_young.GetKittenLnzFileName(path);
	m_adult.LoadLinezFile(path, pet.m_ballz, m_young.GetRandSeed());
	m_seed = m_young.GetRandSeed();
}

// Guessed name. That something small is called there is shown by what is put in place before it.
static inline ESpecies GetSpecies(const Linez &linez) { return linez.m_species; }

bool LnzInfo::LoadClothes()
{
	SafeDelete(m_young.m_clothing);
	SafeDelete(m_adult.m_clothing);
	m_young.m_clothing = new Clothing;
	bool isLoaded = m_young.m_clothing->LoadClothingSpec(m_internals->m_clothes, GetSpecies(m_young));
	m_adult.m_clothing = new Clothing(*m_young.m_clothing);
	return isLoaded;
}

void LnzInfo::Mate(const PetSprite &mother, const PetSprite &father, bool &isPurebred, mystring &breed)
{
	XPhenotype phenotype;
	phenotype.m_74 = m_seed = Random() + 1;
	Chromosome &first = *mother.m_petzInfo->m_5bb8c->m_first[2];
	Chromosome &second = *mother.m_petzInfo->m_5bb8c->m_second[2];
	m_internals->CreatePhenotype(phenotype, first, second, breed);
	mother.DoDownloadPreBreeding(*this, phenotype, father);
	father.DoDownloadPreBreeding(*this, phenotype, mother);
	if (!mother.DoDownloadBreeding(*this, phenotype, father) && !father.DoDownloadBreeding(*this, phenotype, mother))
		DoLnzMate(m_young, m_adult, phenotype, *mother.m_ballz);
	isPurebred = mother.m_petzInfo->m_5bba4->m_purebred && father.m_petzInfo->m_5bba4->m_purebred
		&& mother.GetClassID() == father.GetClassID();
	m_internals->MakeLibraryList(0);
}

// Find gives -1 for a breed that is not there yet: a breed is left out only if it is the first of the list, every other
// one is written down again each time it comes.
void LnzInfo::Internals::AppendAncestors(BreedStuff &stuff, const Chromosome &chromosome)
{
	const pfvector<Allele, const char *> &alleles = chromosome.m_alleles;
	for (int i = 2; i < alleles.GetSize(); i++) {
		if (stuff.m_phenotype.IsAncestor(i)) {
			short breed = (short)alleles[i].Center();
			if (stuff.m_breeds.Find(breed))
				stuff.m_breeds.Append(breed);
		}
	}
}

void LnzInfo::Internals::CreateInitBreedList(BreedStuff &stuff)
{
	Clear();
	AppendAncestors(stuff, stuff.m_first);
	AppendAncestors(stuff, stuff.m_second);
	stuff.m_pets.SetN(stuff.m_breeds.GetSize());
	for (int i = 0; i < stuff.m_breeds.GetSize(); i++) {
		const LoadInfo *info = DownloadInfo::FindBreedClassLoadInfo(stuff.m_breeds[i]);
		if (info)
			stuff.m_pets[i] = MakePet(*info);
		if (!stuff.m_pets[i]) {
			if (info) {
#line 493
				SafeStringCopy(XApex::theirErrorParamString1, info->m_displayName, 0x3ff); PETZ_THROW(6);
			} else {
				sprintf(XApex::theirErrorParamString1, "%ld", stuff.m_breeds[i]); PETZ_THROW(4);
			}
		}
	}
}

void LnzInfo::Internals::CreateBrdIndexAndLook(BreedStuff &stuff)
{
	stuff.m_alleles.SetN(eTrait_Count);
	for (int i = 2; i < eTrait_Count; i++) {
		if (stuff.m_phenotype.IsAncestor(i)) {
			stuff.m_alleles[i] = PercentChance(50) ? stuff.m_first.m_alleles[i] : stuff.m_second.m_alleles[i];
			stuff.m_look[i] = stuff.m_breeds.Find((short)stuff.m_alleles[i].Center());
		}
	}
	for (i = 2; i < eTrait_Count; i++)
		if (!stuff.m_phenotype.IsAncestor(i))
			stuff.m_alleles[i] = MixNumericAllele(stuff, (ETrait)i);
}

// One time in ten the young one's gene from its first parent is replaced by any value that is allowed: a mutation.
Allele LnzInfo::Internals::MixNumericAllele(const BreedStuff &stuff, ETrait trait) const
{
	Allele &first = stuff.m_first.m_alleles[trait];
	Allele &second = stuff.m_second.m_alleles[trait];
	switch (trait) {
	case 12: case 13: case 14: case 15: case 16: case 17: case 19: case 20:
		if (PercentChance(10))
			stuff.m_first.m_alleles[trait] = Allele(rand2(GetLowest(stuff.m_phenotype, trait), GetHighest(stuff.m_phenotype, trait)), 0, 100, 1, 0);
	}
	const int value = stuff.m_phenotype.MixNumericAllele(trait, first.Center(), second.Center());
	return Allele(value, 0, 100, 1, 0);
}

// Matches, but its text is not settled: value and pet in the last loop, breedIndex and name are four locals too many
// (36 source lines, the original has 32); they stand for cost that is missing elsewhere. See the working notes.
void LnzInfo::Internals::CreatePhenotype(XPhenotype &phenotype, Chromosome &first, Chromosome &second, mystring &breed)
{
	BreedStuff stuff(phenotype, first, second);
	ClearAncestors(phenotype);
	CreateInitBreedList(stuff);
	CreateBrdIndexAndLook(stuff);
	for (int i = 2; i < eTrait_Count; i++) {
		if (phenotype.IsAncestor(i)) {
			unsigned int seed = stuff.m_alleles[i].m_range;
			AlpoSprite *pet = stuff.m_pets[stuff.m_look[i]];
			char tag[50];
			pet->GetResourceTag(tag, sizeof(tag));
			const char *dir = pet->GetIsDogz() ? "\\PtzFiles\\Dog\\" : "\\PtzFiles\\Cat\\";
			char path[MAX_PATH];
			sprintf(path, "%s%s\\%s%s", dir, tag, tag, ".lnz");
			int ancestor = phenotype.AppendAncestor(path, seed, pet->GetLibraryList());
			stuff.m_breedOfAncestor[ancestor] = stuff.m_look[i];
			phenotype.SetTrait(i, ancestor);
		} else {
			const int value = stuff.m_alleles[i].Center();
			phenotype.SetTrait(i, value);
		}
	}
	int primary = phenotype.CalculatePrimaryBreed();
	stuff.m_look[1] = stuff.m_breedOfAncestor[primary];
	m_breeds.Append(BreedInfo(stuff.m_breeds[stuff.m_breedOfAncestor[primary]]));
	for (i = 0; i < phenotype.GetAncestorCount(); i++) {
		const int breedIndex = stuff.m_breedOfAncestor[i];
		short id = stuff.m_breeds[breedIndex];
		for (int k = 0; k < m_breeds.GetSize() && id != m_breeds[k].m_breed; k++) ;
		if (k >= m_breeds.GetSize())
			m_breeds.Append(BreedInfo(id));
	}
	const char *name = m_breeds[0].m_name;
	breed = XSystem::basename(name, '.');
	for (i = 1; i < eTrait_Count; i++)
		if (phenotype.IsAncestor(i)) {
			PetSprite *pet = (PetSprite *)stuff.m_pets[stuff.m_look[i]];
			pet->FixupTrait((ETrait)i, phenotype);
		}
}
