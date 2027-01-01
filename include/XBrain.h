// class XBrain: one inner value of a pet (0 to 100) that changes with time. The names of fields and
// constants are guessed, those of the functions are true.
#ifndef XBRAIN_H
#define XBRAIN_H

// The numbers are true, the names guessed.
enum BrainType { eBrainPlain = 0, eBrainDrift = 2, eBrainSine = 3, eBrainOnOff = 4 };

class XBrain {
public:
	XBrain();
	virtual ~XBrain();
	virtual void InitBrain(BrainType type, int b);
	virtual void Update();
	virtual const int GetVal() const;
	virtual void SetVal(int val);
	virtual void Increment(int by);
	virtual void Decrement(int by);
	virtual void SetPeriodicity(int seconds);
	virtual void SetPeriodicityWeight(int weight);
	virtual int GetDerivative();
	virtual void SetCenterVal(int val);
	virtual void SetCenteringRate(int seconds);
	virtual int GetCenterVal() { return m_centerVal; }
	virtual BrainType GetType() { return m_type; }
	virtual void StreamOut(ostream &s) const;
	virtual void StreamIn(istream &s);

private:
	int m_val;			// 0x04
	int m_oldVal;			// 0x08
	int m_periodicity;		// 0x0c  seconds
	int m_periodicityWeight;	// 0x10
	int m_centerVal;		// 0x14
	int m_centeringRate;		// 0x18  seconds
	BrainType m_type;		// 0x1c
	int m_20;			// 0x20
	unsigned int m_nextTime;	// 0x24  ticks
	int m_phase;			// 0x28  ticks
};

#endif
