// A number that goes to where it shall be bit by bit: an angle, a size, a place.
// Names of functions and types true, of fields guessed; m_xxxx: its place, use not known.
#ifndef XFUDGER_H
#define XFUDGER_H

#include "XStruct.h"

enum FudgeMode;

static const double c_DefaultPendulumFriction = 0.2;	// objects 45 and 56 have it

class Fudger {
public:
	Fudger();
	void InitFudger(const char *, FudgeMode);
	void SetFudgerNow(long);
	void SetLowerLim(long);
	void SetUpperLim(long);
	void Suspend();
	void Resume();
	void Reset();
	void SetAimTarget(long);
	void SetDefaultAimRate(long, int, int, int);
	void SetAimRate(long);
	void SetDriftTarget(long);
	void SetupAlign(long);
	void AlignOverStepsGo(int);
	void DecayToTarget(long, long, long);
	void SetSwingTarget(long, bool, int, double);
	void DoFudgeModeAim(long);
	void DoFudgeModeDrift(long);
	void DoFudgeModeAlign(long);
	void DoFudgeModeDecay(long);
	void DoFudgeModeSwing(long, bool);
	long InternalUpdate(long);
	void SetIsAimOff(bool isAimOff) { m_isAimOff = isAimOff; }	// guessed name; that it is a call shows in the order in PlanNewbornCrawl
	long Update(long value) { m_value = value; return m_state || m_isNow ? InternalUpdate(value) : value; }
	// guessed: angles are brought back into the circle
	long Normalize(long value)
	{
		long angle = value;
		if (m_mode == 1 || m_mode == 2)
			angle = NormalizeAngleFunc(value);
		return angle;
	}

	FudgeMode m_mode;	// 0x0000
	bool m_isNow;	// 0x0004  the next update goes to the end at once
	int m_state;	// 0x0008  0 idle, 1 suspended, 2 aim, 3 drift, 4 align, 5 decay, 6 and 7 swing
	int m_savedState;	// 0x000c
	long m_target;	// 0x0010
	long m_lowerLim;	// 0x0014
	long m_upperLim;	// 0x0018
	long m_previous;	// 0x001c
	long m_value;	// 0x0020
	double m_speed;	// 0x0028
	int m_defaultTarget;	// 0x0030  0x7fffffff: none
	bool m_isAimOff;	// 0x0034
	double m_aimRate;	// 0x0038  change of the speed per update
	double m_defaultAimRate;	// 0x0040
	double m_maxSpeed;	// 0x0048
	double m_defaultMaxSpeed;	// 0x0050
	double m_damping;	// 0x0058
	double m_defaultDamping;	// 0x0060
	int m_steps;	// 0x0068
	int m_stopSteps;	// 0x006c
	bool m_hasDefaults;	// 0x0070
	long m_drift;	// 0x0074
	long m_alignFrom;	// 0x0078
	bool m_isAlignSet;	// 0x007c
	int m_alignSteps;	// 0x0080
	int m_alignStep;	// 0x0084
	double m_aligned;	// 0x0088
	double m_alignRate;	// 0x0090
	long m_decay;	// 0x0098
	long m_previousSwing;	// 0x009c
	double m_swingSpeed;	// 0x00a0
	int m_swingLength;	// 0x00a8
	double m_swingDamping;	// 0x00b0
};

// the names of the values are guessed after the names in the exe (table theFudgeName)

#endif
