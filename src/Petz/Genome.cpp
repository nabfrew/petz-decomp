#include "PetzCommon.h"
#include "XStruct.h"
#include "Sprites.h"
#include "Traits.h"
#include "Affinity.h"
#include "PetzInfo.h"
#include "Personality.h"
#include "XLinez.h"
#include "XPhenotype.h"
#include "LnzInfo.h"
#include "PetSprite.h"
#include "Genome.h"

const int Allele::cMinDataValueValue = 0;
const int Allele::cMidDataValueValue = 50;
const int Allele::cMaxDataValueValue = 100;
const int Allele::cDontCareValue = -1;
const unsigned long Allele::cBitsDontCareValue = 0xffffffff;
const int DataValue::c_DefaultCenteringRate = 60;

static const int c_SpriteAlleles = 41;		// guessed name
static const int c_BehaviorAlleles = 22;	// guessed name


Genome::Genome()
{
	SpriteChromosome *sprite = new SpriteChromosome;
	m_first.Append(sprite);
	m_second.Append(dynamic_cast<SpriteChromosome *>(sprite->Clone()));
	BehaviorChromosome *behavior = new BehaviorChromosome;
	m_first.Append(behavior);
	m_second.Append(dynamic_cast<BehaviorChromosome *>(behavior->Clone()));
	LooksChromosome *looks = new LooksChromosome;
	m_first.Append(looks);
	m_second.Append(dynamic_cast<LooksChromosome *>(looks->Clone()));
}

Genome::Genome(const pfvector<Chromosome *, const char *> &first, const pfvector<Chromosome *, const char *> &second)
	: m_first(first.m_size), m_second(second.m_size)
{
	m_first.SetN(3);
	m_second.SetN(3);
	m_first[0] = dynamic_cast<SpriteChromosome *>(first[0]->Clone());
	m_second[0] = dynamic_cast<SpriteChromosome *>(second[0]->Clone());
	m_first[1] = dynamic_cast<BehaviorChromosome *>(first[1]->Clone());
	m_second[1] = dynamic_cast<BehaviorChromosome *>(second[1]->Clone());
	m_first[2] = dynamic_cast<LooksChromosome *>(first[2]->Clone());
	m_second[2] = dynamic_cast<LooksChromosome *>(second[2]->Clone());
}

Genome::Genome(const Genome &other) : m_first(3), m_second(3)
{
	m_first.SetN(3);
	m_second.SetN(3);
	m_first[0] = dynamic_cast<SpriteChromosome *>(other.m_first[0]->Clone());
	m_second[0] = dynamic_cast<SpriteChromosome *>(other.m_second[0]->Clone());
	m_first[1] = dynamic_cast<BehaviorChromosome *>(other.m_first[1]->Clone());
	m_second[1] = dynamic_cast<BehaviorChromosome *>(other.m_second[1]->Clone());
	m_first[2] = dynamic_cast<LooksChromosome *>(other.m_first[2]->Clone());
	m_second[2] = dynamic_cast<LooksChromosome *>(other.m_second[2]->Clone());
}

Genome::~Genome()
{
	m_first.DeletePointers();
	m_second.DeletePointers();
}

SpriteDescriptor *Genome::CreateSpriteAttitudes() const
{
	return new SpriteDescriptor(*dynamic_cast<SpriteChromosome *>(m_first[0]), *dynamic_cast<SpriteChromosome *>(m_second[0]));
}

GoalDescriptor *Genome::CreateBehaviorAttitudes() const
{
	return new GoalDescriptor(*dynamic_cast<BehaviorChromosome *>(m_first[1]), *dynamic_cast<BehaviorChromosome *>(m_second[1]));
}

void Genome::Print() const
{
}

void Genome::StreamIn(istream &in)
{
	m_first.DeletePointers().SetN(0);
	SpriteChromosome *sprite = new SpriteChromosome;
	sprite->StreamIn(in);
	m_first.Append(sprite);
	BehaviorChromosome *behavior = new BehaviorChromosome;
	behavior->StreamIn(in);
	m_first.Append(behavior);
	LooksChromosome *looks = new LooksChromosome;
	looks->StreamIn(in);
	m_first.Append(looks);
	m_second.DeletePointers().SetN(0);
	SpriteChromosome *sprite2 = new SpriteChromosome;
	sprite2->StreamIn(in);
	m_second.Append(sprite2);
	BehaviorChromosome *behavior2 = new BehaviorChromosome;
	behavior2->StreamIn(in);
	m_second.Append(behavior2);
	LooksChromosome *looks2 = new LooksChromosome;
	looks2->StreamIn(in);
	m_second.Append(looks2);
}

void Genome::StreamOut(ostream &out) const
{
	for (int i = 0; i < 3; i++)
		m_first[i]->StreamOut(out);
	for (i = 0; i < 3; i++)
		m_second[i]->StreamOut(out);
}

void Genome::GetGamete(pfvector<Chromosome *, const char *> &gamete) const
{
	gamete.Append(dynamic_cast<SpriteChromosome *>(Chromosome::CrossoverAndMutate(*m_first[0], *m_second[0])));
	gamete.Append(dynamic_cast<BehaviorChromosome *>(Chromosome::CrossoverAndMutate(*m_first[1], *m_second[1])));
	gamete.Append(dynamic_cast<LooksChromosome *>(Chromosome::CrossoverAndMutate(*m_first[2], *m_second[2])));
}

Chromosome::Chromosome()
{
}

Chromosome::Chromosome(int count) : m_alleles(count)
{
	m_alleles.SetN(count);
}

Chromosome::Chromosome(const Chromosome &other) : m_alleles(other.m_alleles)
{
}

Chromosome::~Chromosome()
{
}

DataValue Chromosome::MapToPhenotype(const Chromosome &first, const Chromosome &second, int index)
{
	return Allele::Combine(first.m_alleles[index], second.m_alleles[index]);
}

// one part from one parent, the rest from the other; nothing mutates
Chromosome *Chromosome::CrossoverAndMutate(const Chromosome &first, const Chromosome &second)
{
	bool isFirst = PercentChance(50);
	Chromosome *child = isFirst ? first.Clone() : second.Clone();
	int count = child->m_alleles.m_size;
	for (int i = rand2(0, count); i < count; i++)
		child->m_alleles[i] = isFirst ? second.m_alleles[i] : first.m_alleles[i];
	return child;
}

void Chromosome::Print() const
{
}

void Chromosome::StreamOut(ostream &out) const
{
	int count = m_alleles.m_size;
	out.write((char *)&count, sizeof(count));
	for (int i = 0; i < count; i++)
		m_alleles[i].StreamOut(out);
}

void Chromosome::StreamIn(istream &in)
{
	int count;
	in.read((char *)&count, sizeof(count));
	m_alleles.SetN(count);
	for (int i = 0; i < count; i++)
		m_alleles[i].StreamIn(in);
}

Allele::Allele() : m_weight(100), m_dominance(1), m_11(0), m_isStates(false)
{
	m_center = cDontCareValue;
	m_range = 0;
}

Allele::Allele(int center, int range, int weight, unsigned char dominance, unsigned char c)
	: m_weight(weight), m_dominance(dominance), m_11(c), m_isStates(false)
{
	m_center = center;
	m_range = range;
}

Allele::Allele(bool isStates, int weight, unsigned char dominance)
	: m_weight(weight), m_dominance(dominance), m_11(0), m_isStates(isStates)
{
	m_center = cDontCareValue;
	m_range = 0;
	if (m_isStates)
		m_states = cBitsDontCareValue;
}

Allele::Allele(const Allele &other)
	: m_weight(other.m_weight), m_dominance(other.m_dominance), m_11(other.m_11), m_isStates(other.m_isStates)
{
	if (m_isStates)
		m_states = other.m_states;
	else {
		m_center = other.m_center;
		m_range = other.m_range;
	}
}

Allele::~Allele()
{
}

bool Allele::DontCare() const
{
	if (m_isStates)
		return m_states == cBitsDontCareValue ? true : false;
	else
		return m_center == cDontCareValue ? true : false;
}

void Allele::AddState(int state)
{
	if (m_states == cBitsDontCareValue)
		m_states = 0;
	m_states |= 1 << state;
}

bool Allele::HasState(int state) const
{
	if (m_states == cBitsDontCareValue)
		return true;
	return (m_states & 1 << state) != 0;
}

// always the first
int Allele::PickState() const
{
	if (m_states == cBitsDontCareValue)
		return cDontCareValue;
	for (int i = 0, bit = 1; !(m_states & bit); i++)
		bit <<= 1;
	return i;
}

Allele &Allele::operator=(const Allele &other)
{
	m_isStates = other.m_isStates;
	if (m_isStates)
		m_states = other.m_states;
	else {
		m_center = other.m_center;
		m_range = other.m_range;
	}
	m_weight = other.m_weight;
	m_dominance = other.m_dominance;
	m_11 = other.m_11;
	return *this;
}

// The original's mistake: whether both are of one kind decides what is compared, not which kind it is.
bool Allele::operator==(const Allele &other) const
{
	if (m_weight != other.m_weight || m_dominance != other.m_dominance || m_11 != other.m_11)
		return false;
	if (m_isStates == other.m_isStates)
		return m_center == other.m_center;
	else
		return m_center == other.m_center && m_range == other.m_range;
}

DataValue Allele::Combine(const Allele &a, const Allele &b)
{
	DataValue value;
	value.m_isStates = a.m_isStates;
	if (a.m_isStates) {
		if (a.DontCare())
			value.m_states = b.m_states;
		else if (b.DontCare())
			value.m_states = a.m_states;
		else
			value.m_states = a.m_states | b.m_states;
	} else {
		if (a.DontCare()) {
			value.m_center = b.Center();
			value.m_range = b.m_range;
		} else if (b.DontCare()) {
			value.m_center = a.Center();
			value.m_range = a.m_range;
		} else if (!a.m_11) {
			int first = a.Center();
			int second = b.Center();
			if (PercentChance(50)) {
				int center = PercentChance(50) ? first : second;
				value.m_center = center;
			} else if (PercentChance(25))
				value.m_center = second >= first ? rand2(first, second) : rand2(second, first);
			else
				value.m_center = (first + second) / 2;
			value.m_range = (a.m_range + b.m_range) / 2;
		}
	}
	value.m_weight = (a.GetWeight() + b.GetWeight()) / 2;
	value.m_dominance = PercentChance(50) ? a.GetDominance() : b.GetDominance();
	return value;
}

int Allele::GetAdjustedWeight(int percent) const
{
	int weight = m_weight;
	if (weight) {
		int part = weight * percent / 100;
		weight = m_dominance == 2 ? weight - part : part;
	}
	return weight;
}

void Allele::StreamOut(ostream &out) const
{
	out.write((char *)&m_center, sizeof(m_center) + sizeof(m_range));
	out.write((char *)&m_isStates, sizeof(m_isStates));
	out.write((char *)&m_weight, sizeof(m_weight));
	out.write((char *)&m_dominance, sizeof(m_dominance));
	out.write((char *)&m_11, sizeof(m_11));
}

void Allele::StreamIn(istream &in)
{
	in.read((char *)&m_center, sizeof(m_center) + sizeof(m_range));
	in.read((char *)&m_isStates, sizeof(m_isStates));
	in.read((char *)&m_weight, sizeof(m_weight));
	in.read((char *)&m_dominance, sizeof(m_dominance));
	in.read((char *)&m_11, sizeof(m_11));
}

void Allele::Print() const
{
}

DataValue::DataValue() : m_offset(0), m_centeringRate(c_DefaultCenteringRate), m_time(0)
{
}

DataValue::DataValue(int center, int range)
	: Allele(center, range, 100, 1, 0), m_offset(0), m_centeringRate(c_DefaultCenteringRate), m_time(0)
{
}

DataValue::DataValue(bool isStates)
	: Allele(isStates, 100, 1), m_offset(0), m_centeringRate(c_DefaultCenteringRate), m_time(0)
{
}

// The offset and the rate are not copied; operator= does that, but leaves the time.
DataValue::DataValue(const DataValue &other)
	: Allele(other), m_offset(0), m_centeringRate(c_DefaultCenteringRate), m_time(other.m_time)
{
}

DataValue::~DataValue() {}

// one step back to the centre for every m_centeringRate seconds
void DataValue::Update()
{
	if (m_isStates)
		return;
	if (!m_offset)
		return;
	unsigned int now = GetTicks();
	if (m_time < now) {
		unsigned int rate = m_centeringRate * 60;
		int steps = (now - m_time) / rate;
		if (m_offset > 0) {
			if (steps > m_offset)
				m_offset = 0;
			else
				m_offset -= steps;
		} else if (m_offset < 0) {
			if (steps > -m_offset)
				m_offset = 0;
			else
				m_offset += steps;
		}
		m_time = now + rate;
	}
}

// in percent
int DataValue::Overlap(const DataValue &other) const
{
	static const int c_OverlapKonstant = 100;
	((DataValue *)this)->Update();
	if (DontCare() || other.DontCare())
		return 50;
	int overlap;
	if (m_isStates)
		overlap = (m_states & other.m_states) > 0 ? 100 : 0;
	else {
		int range = m_range, otherRange = other.m_range;
		overlap = c_OverlapKonstant - abs(Center() - other.Center()) * c_OverlapKonstant / (range + otherRange + 1);
		if (overlap < 0)
			overlap = 0;
	}
	return overlap;
}

DataValue &DataValue::operator=(const DataValue &other)
{
	((DataValue &)other).Update();
	Allele::operator=(other);
	m_offset = other.m_offset;
	m_centeringRate = other.m_centeringRate;
	return *this;
}

bool DataValue::operator==(const DataValue &other) const
{
	((DataValue *)this)->Update();
	((DataValue &)other).Update();
	if (!Allele::operator==(other) || m_isStates)
		return false;
	return m_offset == other.m_offset && m_centeringRate == other.m_centeringRate;
}

void DataValue::StreamOut(ostream &out) const
{
	((DataValue *)this)->Update();
	Allele::StreamOut(out);
	out.write((char *)&m_offset, sizeof(m_offset));
	out.write((char *)&m_centeringRate, sizeof(m_centeringRate));
}

void DataValue::StreamIn(istream &in)
{
	Allele::StreamIn(in);
	in.read((char *)&m_offset, sizeof(m_offset));
	in.read((char *)&m_centeringRate, sizeof(m_centeringRate));
}

void DataValue::Print() const
{
}

SpriteChromosome::SpriteChromosome() : Chromosome(c_SpriteAlleles)
{
	for (int i = 0; i < 8; i++)
		m_alleles[i] = Allele(true, 100, 1);
	m_alleles[37] = Allele(true, 100, 1);
	m_alleles[38] = Allele(true, 100, 1);
	m_alleles[39] = Allele(true, 100, 1);
}

SpriteChromosome::SpriteChromosome(const SpriteChromosome &other) : Chromosome(other)
{
}

SpriteChromosome::~SpriteChromosome()
{
}

BehaviorChromosome::BehaviorChromosome() : Chromosome(c_BehaviorAlleles)
{
}

BehaviorChromosome::BehaviorChromosome(const BehaviorChromosome &other) : Chromosome(other)
{
}

BehaviorChromosome::~BehaviorChromosome()
{
}

LooksChromosome::LooksChromosome() : Chromosome(eTrait_Count)
{
}

LooksChromosome::LooksChromosome(const LooksChromosome &other) : Chromosome(other)
{
}

LooksChromosome::~LooksChromosome()
{
}

void PetSprite::CreateGenome(Genome &genome)
{
	ConstructGenome(genome);
	if (m_petzInfo->m_5bc04) {
		SafeDelete(m_petzInfo->m_5bc04);
		m_petzInfo->m_5bc04 = 0;
	}
}

void PetSprite::ConstructGenome(Genome &genome)
{
	genome.m_first[0]->m_alleles[8] = Allele(Allele::cMidDataValueValue, 0, 0, 1, 0);
	genome.m_second[0]->m_alleles[8] = Allele(Allele::cMidDataValueValue, 0, 0, 1, 0);
	genome.m_first[0]->m_alleles[9] = Allele(Allele::cMidDataValueValue, 0, 0, 1, 0);
	genome.m_second[0]->m_alleles[9] = Allele(Allele::cMidDataValueValue, 0, 0, 1, 0);
	genome.m_first[0]->m_alleles[10] = Allele(Allele::cMidDataValueValue, 0, 0, 1, 0);
	genome.m_second[0]->m_alleles[10] = Allele(Allele::cMidDataValueValue, 0, 0, 1, 0);
	genome.m_first[0]->m_alleles[12] = Allele(Allele::cMidDataValueValue, 0, 0, 1, 0);
	genome.m_second[0]->m_alleles[12] = Allele(Allele::cMidDataValueValue, 0, 0, 1, 0);
	genome.m_first[0]->m_alleles[14] = Allele(Allele::cMidDataValueValue, 0, 0, 1, 0);
	genome.m_second[0]->m_alleles[14] = Allele(Allele::cMidDataValueValue, 0, 0, 1, 0);
	genome.m_first[0]->m_alleles[21] = Allele(Allele::cMidDataValueValue, 0, 0, 1, 0);
	genome.m_second[0]->m_alleles[21] = Allele(Allele::cMidDataValueValue, 0, 0, 1, 0);
	genome.m_first[0]->m_alleles[22] = Allele(Allele::cMidDataValueValue, 0, 0, 1, 0);
	genome.m_second[0]->m_alleles[22] = Allele(Allele::cMidDataValueValue, 0, 0, 1, 0);
	EZSetGeneSpriteTrait(genome, (EAdj)11, (TraitLevel)5);
	EZSetGeneSpriteTrait(genome, (EAdj)13, (TraitLevel)5);
	EZSetGeneSpriteTrait(genome, (EAdj)15, (TraitLevel)(percentChance(50) ? 0 : 5));
	EZSetGeneSpriteTrait(genome, (EAdj)16, (TraitLevel)0);
	EZSetGeneSpriteTrait(genome, (EAdj)17, (TraitLevel)6);
	genome.m_first[0]->m_alleles[18] = Allele(percentChance(90) ? 0 : 100, rand2(0, 25), 100, 0, 0);
	genome.m_second[0]->m_alleles[18] = Allele(percentChance(90) ? 0 : 100, rand2(0, 25), 100, 0, 0);
	if (percentChance(90)) {
		genome.m_first[0]->m_alleles[19] = Allele(AmIDoglike() ? rand2(50, 100) : rand2(0, 25), rand2(0, 25), 100, 1, 0);
		genome.m_second[0]->m_alleles[19] = Allele(AmIDoglike() ? rand2(50, 100) : rand2(0, 25), rand2(0, 25), 100, 1, 0);
	} else {
		genome.m_first[0]->m_alleles[19] = Allele(AmIDoglike() ? rand2(0, 25) : rand2(75, 100), rand2(0, 25), 100, 1, 0);
		genome.m_second[0]->m_alleles[19] = Allele(AmIDoglike() ? rand2(0, 25) : rand2(75, 100), rand2(0, 25), 100, 1, 0);
	}
	if (percentChance(90)) {
		genome.m_first[0]->m_alleles[20] = Allele(AmIDoglike() ? rand2(50, 100) : 0, rand2(0, 25), 100, 1, 0);
		genome.m_second[0]->m_alleles[20] = Allele(AmIDoglike() ? rand2(50, 100) : 0, rand2(0, 25), 100, 1, 0);
	} else {
		genome.m_first[0]->m_alleles[20] = Allele(AmIDoglike() ? rand2(0, 25) : 0, rand2(0, 25), 100, 1, 0);
		genome.m_second[0]->m_alleles[20] = Allele(AmIDoglike() ? rand2(0, 25) : 0, rand2(0, 25), 100, 1, 0);
	}
	EZSetGeneSpriteTrait(genome, (EAdj)23, (TraitLevel)5);
	EZSetGeneSpriteTrait(genome, (EAdj)24, (TraitLevel)(AmICatlike() ? 3 : 1));
	EZSetGeneSpriteTrait(genome, (EAdj)25, (TraitLevel)5);
	EZSetGeneSpriteTrait(genome, (EAdj)26, (TraitLevel)5);
	EZSetGeneSpriteTrait(genome, (EAdj)27, (TraitLevel)(AmICatlike() ? 3 : 1));
	EZSetGeneSpriteTrait(genome, (EAdj)29, (TraitLevel)0);
	EZSetGeneSpriteTrait(genome, (EAdj)28, (TraitLevel)2);
	EZSetGeneSpriteTrait(genome, (EAdj)30, (TraitLevel)0);
	EZSetGeneSpriteTrait(genome, (EAdj)31, (TraitLevel)(AmICatlike() ? 3 : 1));
	if (percentChance(AmICatlike() ? 90 : 20))
		EZSetGeneSpriteTrait(genome, (EAdj)32, (TraitLevel)0);
	else
		EZSetGeneSpriteTrait(genome, (EAdj)32, (TraitLevel)5);
	EZSetGeneSpriteTrait(genome, (EAdj)33, (TraitLevel)5);
	EZSetGeneSpriteTrait(genome, (EAdj)34, (TraitLevel)5);
	EZSetGeneSpriteTrait(genome, (EAdj)35, (TraitLevel)(percentChance(50) ? 3 : 1));
	if (percentChance(AmICatlike() ? 95 : 75))
		EZSetGeneSpriteTrait(genome, (EAdj)36, (TraitLevel)5);
	else
		EZSetGeneSpriteTrait(genome, (EAdj)36, (TraitLevel)0);
	Allele states6(true, 100, 1);
	int state6;
	if (percentChance(95))
		state6 = PickFrom4(4, 5, 2, 3);
	else
		state6 = PickFrom6(7, 9, 0, 1, 8, 11);
	states6.AddState(state6);
	genome.m_first[0]->m_alleles[6] = states6;
	genome.m_second[0]->m_alleles[6] = states6;
	bool isLikely = AmIDoglike() && percentChance(95) || percentChance(5);
	Allele states7(true, 100, 1);
	states7.AddState(isLikely ? PickFrom6(1, 1, 1, 1, 11, 7) : PickFrom6(0, 2, 2, 3, 7, 4));
	genome.m_first[0]->m_alleles[7] = states7;
	genome.m_second[0]->m_alleles[7] = states7;
	Allele states37(true, 100, 1);
	if (percentChance(15))
		states37.AddState(percentChance(50) ? rand2(1, 7) : rand2(8, 24));
	else
		states37.AddState(0);
	genome.m_first[0]->m_alleles[37] = states37;
	genome.m_second[0]->m_alleles[37] = states37;
	Allele states38(true, 100, 1);
	if (percentChance(50)) {
		int state = rand2(1, 6);
		if (state == 6 && !AmICatlike())
			state = 0;
		states38.AddState(state);
	} else
		states38.AddState(0);
	genome.m_first[0]->m_alleles[38] = states38;
	genome.m_second[0]->m_alleles[38] = states38;
	Allele states39(true, 100, 1);
	states39.AddState(0);
	genome.m_first[0]->m_alleles[39] = states39;
	genome.m_second[0]->m_alleles[39] = states39;
	genome.m_first[0]->m_alleles[40] = Allele(Allele::cMaxDataValueValue, rand2(25, 75), 100, 1, 0);
	genome.m_second[0]->m_alleles[40] = Allele(Allele::cMaxDataValueValue, rand2(25, 75), 100, 1, 0);
	genome.m_first[1]->m_alleles[0] = Allele(Allele::cMidDataValueValue, 0, 100, 0, 0);
	genome.m_second[1]->m_alleles[0] = Allele(Allele::cMidDataValueValue, 0, 100, 0, 0);
	genome.m_first[1]->m_alleles[1] = Allele(Allele::cMidDataValueValue, 0, 100, 0, 0);
	genome.m_second[1]->m_alleles[1] = Allele(Allele::cMidDataValueValue, 0, 100, 0, 0);
	genome.m_first[1]->m_alleles[2] = Allele(Allele::cMidDataValueValue, 0, 100, 0, 0);
	genome.m_second[1]->m_alleles[2] = Allele(Allele::cMidDataValueValue, 0, 100, 0, 0);
	genome.m_first[1]->m_alleles[3] = Allele(Allele::cMidDataValueValue, 0, 100, 0, 0);
	genome.m_second[1]->m_alleles[3] = Allele(Allele::cMidDataValueValue, 0, 100, 0, 0);
	genome.m_first[1]->m_alleles[4] = Allele(Allele::cMidDataValueValue, 0, 100, 0, 0);
	genome.m_second[1]->m_alleles[4] = Allele(Allele::cMidDataValueValue, 0, 100, 0, 0);
	genome.m_first[1]->m_alleles[5] = Allele(Allele::cMidDataValueValue, 0, 100, 0, 0);
	genome.m_second[1]->m_alleles[5] = Allele(Allele::cMidDataValueValue, 0, 100, 0, 0);
	genome.m_first[1]->m_alleles[6] = Allele(Allele::cMidDataValueValue, 0, 100, 0, 0);
	genome.m_second[1]->m_alleles[6] = Allele(Allele::cMidDataValueValue, 0, 100, 0, 0);
	EZSetGeneGoalTrait(genome, (BehaviorTrait)7, (TraitLevel)3);
	EZSetGeneGoalTrait(genome, (BehaviorTrait)8, (TraitLevel)3);
	EZSetGeneGoalTrait(genome, (BehaviorTrait)9, (TraitLevel)(AmICatlike() ? 1 : 0));
	EZSetGeneGoalTrait(genome, (BehaviorTrait)10, (TraitLevel)2);
	EZSetGeneGoalTrait(genome, (BehaviorTrait)11, (TraitLevel)1);
	EZSetGeneGoalTrait(genome, (BehaviorTrait)12, (TraitLevel)(percentChance(15) ? 1 : 0));
	EZSetGeneGoalTrait(genome, (BehaviorTrait)13, (TraitLevel)0);
	EZSetGeneGoalTrait(genome, (BehaviorTrait)14, (TraitLevel)2);
	EZSetGeneGoalTrait(genome, (BehaviorTrait)15, (TraitLevel)2);
	EZSetGeneGoalTrait(genome, (BehaviorTrait)16, (TraitLevel)(AmIDoglike() || percentChance(10) ? 5 : 0));
	genome.m_first[1]->m_alleles[17] = Allele(1, 0, 100, 0, 0);
	genome.m_second[1]->m_alleles[17] = Allele(1, 0, 100, 0, 0);
	EZSetGeneGoalTrait(genome, (BehaviorTrait)18, (TraitLevel)5);
	EZSetGeneGoalTrait(genome, (BehaviorTrait)19, (TraitLevel)0);
	EZSetGeneGoalTrait(genome, (BehaviorTrait)20, (TraitLevel)2);
	EZSetGeneGoalTrait(genome, (BehaviorTrait)21, (TraitLevel)4);
	if (GetIsDogz() || GetIsCatz()) {
		Linez linez(m_libraries);
		const Linez &adult = m_petzInfo->m_lnzInfo.LoadAdultSexLinez(linez);
		pfvector<Allele, const char *> &first = genome.m_first[2]->m_alleles;
		pfvector<Allele, const char *> &second = genome.m_second[2]->m_alleles;
		Allele ancestor(GetClassID(), adult.GetRandSeed(), 100, 1, 0);
		first[eTrait_PrimaryBreed] = ancestor;
		second[eTrait_PrimaryBreed] = ancestor;
		first[eTrait_Size] = Allele(adult.m_defaultScale1, 0, 100, 1, 0);
		second[eTrait_Size] = Allele(adult.m_defaultScale1, 0, 100, 1, 0);
		for (int i = eTrait_Ears; i <= eTrait_10; i++) {
			first[i] = ancestor;
			second[i] = ancestor;
		}
		first[eTrait_11] = ancestor;
		second[eTrait_11] = ancestor;
		int eyes = XPhenotype::GetTraitValueFromLnz(eTrait_EyeColor, adult);
		first[eTrait_EyeColor] = Allele(eyes, 0, 100, 1, 0);
		second[eTrait_EyeColor] = Allele(eyes, 0, 100, 1, 0);
		int lids = XPhenotype::GetTraitValueFromLnz(eTrait_EyeLidColor, adult);
		first[eTrait_EyeLidColor] = Allele(lids, 0, 100, 1, 0);
		second[eTrait_EyeLidColor] = Allele(lids, 0, 100, 1, 0);
		for (i = eTrait_FurColor1; i <= eTrait_FurColor5; i++) {
			int value = XPhenotype::GetTraitValueFromLnz((ETrait)i, adult);
			first[i] = Allele(value, 0, 100, 1, 0);
			second[i] = Allele(value, 0, 100, 1, 0);
		}
		int marking = XPhenotype::GetTraitValueFromLnz(eTrait_MarkingFactor, adult);
		first[eTrait_MarkingFactor] = Allele(marking, 0, 100, 1, 0);
		second[eTrait_MarkingFactor] = Allele(marking, 0, 100, 1, 0);
		int spots = XPhenotype::GetTraitValueFromLnz(eTrait_SpotFactor, adult);
		first[eTrait_SpotFactor] = Allele(spots, 0, 100, 1, 0);
		second[eTrait_SpotFactor] = Allele(spots, 0, 100, 1, 0);
		int legs = XPhenotype::GetTraitValueFromLnz(eTrait_LegExtension, adult);
		first[eTrait_LegExtension] = Allele(legs, 0, 100, 1, 0);
		second[eTrait_LegExtension] = Allele(legs, 0, 100, 1, 0);
		int body = XPhenotype::GetTraitValueFromLnz(eTrait_BodyExtension, adult);
		first[eTrait_BodyExtension] = Allele(body, 0, 100, 1, 0);
		second[eTrait_BodyExtension] = Allele(body, 0, 100, 1, 0);
		for (i = eTrait_21; i <= eTrait_22; i++) {
			first[i] = ancestor;
			second[i] = ancestor;
		}
	}
}
