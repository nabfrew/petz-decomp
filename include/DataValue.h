// A value of a gene and how far it may stray. Names of classes and functions true, fields guessed.
#ifndef DATAVALUE_H
#define DATAVALUE_H

class DataValue;

class Allele {
public:
	Allele();
	Allele(int center, int range, int weight, unsigned char dominance, unsigned char);
	Allele(bool isStates, int weight, unsigned char dominance);
	Allele(const Allele &);
	virtual ~Allele();
	virtual int Center() const { return m_center; }
	virtual void StreamOut(ostream &) const;
	virtual void StreamIn(istream &);
	virtual void Print() const;

	bool DontCare() const;
	int PickState() const;
	int GetWeight() const { return m_weight; }	// guessed name
	unsigned char GetDominance() const { return m_dominance; }	// guessed name
	int GetAdjustedWeight(int) const;
	void AddState(int);
	bool HasState(int) const;
	Allele &operator=(const Allele &);
	bool operator==(const Allele &) const;
	static DataValue Combine(const Allele &, const Allele &);

	static const int cMinDataValueValue;
	static const int cMidDataValueValue;
	static const int cMaxDataValueValue;
	static const int cDontCareValue;
	static const unsigned long cBitsDontCareValue;

	union {
		int m_center;		// 0x04
		unsigned long m_states;	// one bit each
	};
	int m_range;			// 0x08
	int m_weight;			// 0x0c
	unsigned char m_dominance;	// 0x10  2: recessive
	unsigned char m_11;
	bool m_isStates;		// 0x12
};

class DataValue : public Allele {
public:
	static const int c_DefaultCenteringRate;
	DataValue();
	DataValue(int, int);
	DataValue(bool);
	DataValue(const DataValue &);
	virtual ~DataValue();
	virtual int Center() const { ((DataValue *)this)->Update(); int center = m_center; return center + m_offset; }
	virtual void StreamOut(ostream &) const;
	virtual void StreamIn(istream &);
	virtual void Print() const;

	void Update();
	int Overlap(const DataValue &) const;
	DataValue &operator=(const DataValue &);
	bool operator==(const DataValue &) const;
	int GetValue() { Update(); const int center = m_center; const int offset = m_offset; return center + offset; }

	int m_offset;			// 0x14  how far it is from its centre now
	int m_centeringRate;		// 0x18
	unsigned int m_time;			// 0x1c  of the next step back
};

#endif
