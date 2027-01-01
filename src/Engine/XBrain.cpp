#include "PetzCommon.h"
#pragma hdrstop
#include "XStruct.h"
#include "XBrain.h"

XBrain::XBrain()
{
	m_type = eBrainPlain;
	m_centeringRate = 0;
	m_val = m_oldVal = m_periodicityWeight = 50;
	m_nextTime = 0;
	m_phase = 0;
}

XBrain::~XBrain()
{
}

void XBrain::InitBrain(BrainType type, int b)
{
	m_20 = b;
	m_type = type;
}

const int XBrain::GetVal() const
{
	return m_val;
}

void XBrain::SetVal(int val)
{
	if (val < 0)
		val = 0;
	else if (val > 100)
		val = 100;
	if (m_type == eBrainSine) {
		double angle = asin(2 * pow(val * 0.01, m_periodicityWeight * 0.02) - 1);
		if (angle < 0)
			angle += twoPi;
		m_phase = _fround(angle * (m_periodicity * TICKS_PER_SECOND) / twoPi) - GetTicks();
	}
	m_val = val;
}

void XBrain::Increment(int by)
{
	SetVal(m_val + by);
}

void XBrain::Decrement(int by)
{
	SetVal(m_val - by);
}

void XBrain::SetPeriodicity(int seconds)
{
	m_periodicity = seconds;
}

void XBrain::SetPeriodicityWeight(int weight)
{
	m_periodicityWeight = weight;
}

int XBrain::GetDerivative()
{
	return m_val - m_oldVal;
}

void XBrain::SetCenterVal(int val)
{
	if (val < 0)
		val = 0;
	else if (val > 100)
		val = 100;
	m_centerVal = val;
}

void XBrain::SetCenteringRate(int seconds)
{
	m_centeringRate = seconds;
}

void XBrain::Update()
{
	int old = m_val;
	switch (m_type) {
	case eBrainOnOff: {
		int period = m_periodicity * TICKS_PER_SECOND;
		int now = (m_phase + GetTicks()) % period;
		m_val = now < (int)((double)m_periodicityWeight * period * 0.01) ? 100 : 0;
		break;
	}
	case eBrainSine: {
		double now = m_phase + GetTicks();
		m_val = _fround(pow((sin(twoPi * now / (m_periodicity * TICKS_PER_SECOND)) + 1) * 0.5, 50.0 / m_periodicityWeight) * 100);
		break;
	}
	case eBrainDrift:
		if (m_nextTime < GetTicks()) {
			if (m_val < m_centerVal)
				m_val++;
			if (m_val > m_centerVal)
				m_val--;
			m_nextTime = GetTicks() + m_centeringRate * TICKS_PER_SECOND;
		}
		break;
	}
	if (m_val != old)
		m_oldVal = old;
}

void XBrain::StreamOut(ostream &s) const
{
	s.write((const char *)&m_val, sizeof(m_val));
}

void XBrain::StreamIn(istream &s)
{
	s.read((char *)&m_val, sizeof(m_val));
}
