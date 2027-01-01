// What a pet hands down: two sets of three chromosomes, one from each parent. Names of the classes and their
// functions true, of fields and parameters guessed.
#ifndef GENOME_H
#define GENOME_H

#include "PfVector.h"
#include "DataValue.h"

class GoalDescriptor;
class SpriteDescriptor;

class Chromosome {
public:
	Chromosome();
	Chromosome(int count);
	Chromosome(const Chromosome &);
	virtual ~Chromosome();
	virtual Chromosome *Clone() const = 0;
	static DataValue MapToPhenotype(const Chromosome &, const Chromosome &, int);
	static Chromosome *CrossoverAndMutate(const Chromosome &, const Chromosome &);
	void Print() const;
	void StreamOut(ostream &) const;
	void StreamIn(istream &);

	pfvector<Allele, const char *> m_alleles;	// 0x4
};

class SpriteChromosome : public Chromosome {	// what it likes in others: 41 alleles, by EAdj
public:
	SpriteChromosome();
	SpriteChromosome(const SpriteChromosome &);
	virtual ~SpriteChromosome();
	virtual Chromosome *Clone() const { return new SpriteChromosome(*this); }
};

class BehaviorChromosome : public Chromosome {	// 22 alleles, by the names in Traits.h
public:
	BehaviorChromosome();
	BehaviorChromosome(const BehaviorChromosome &);
	virtual ~BehaviorChromosome();
	virtual Chromosome *Clone() const { return new BehaviorChromosome(*this); }
};

class LooksChromosome : public Chromosome {	// 25 alleles, by ETrait
public:
	LooksChromosome();
	LooksChromosome(const LooksChromosome &);
	virtual ~LooksChromosome();
	virtual Chromosome *Clone() const { return new LooksChromosome(*this); }
};

class Genome {
public:
	Genome();
	Genome(const pfvector<Chromosome *, const char *> &, const pfvector<Chromosome *, const char *> &);
	Genome(const Genome &);
	~Genome();
	SpriteDescriptor *CreateSpriteAttitudes() const;
	GoalDescriptor *CreateBehaviorAttitudes() const;
	void Print() const;
	void StreamIn(istream &);
	void StreamOut(ostream &) const;
	void GetGamete(pfvector<Chromosome *, const char *> &) const;

	// each: [0] Sprite-, [1] Behavior-, [2] LooksChromosome
	pfvector<Chromosome *, const char *> m_first;	// 0x0
	pfvector<Chromosome *, const char *> m_second;	// 0xc
};

#endif
