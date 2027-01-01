#include "PetzCommon.h"
#include "XFudger.h"
#include "XStruct.h"
#include <math.h>

static const int c_MinPendulumLength = 5;
static const double c_MinPendulumFriction = 0.001;

Fudger::Fudger()
{
	m_mode = (FudgeMode)0;
	m_isNow = false;
	m_state = 0;
	m_savedState = 0;
	m_target = 0;
	m_lowerLim = 0x80000000;
	m_upperLim = 0x7ffffffe;
	m_previous = 0;
	m_value = 0;
	m_speed = 0;
	m_defaultTarget = 0x7fffffff;
	m_isAimOff = false;
	m_aimRate = 0;
	m_defaultAimRate = 0;
	m_maxSpeed = 0;
	m_defaultMaxSpeed = 0;
	m_damping = 0;
	m_defaultDamping = 0;
	m_steps = 0;
	m_stopSteps = -1;
	m_hasDefaults = false;
	m_drift = 0;
	m_alignFrom = 0;
	m_isAlignSet = false;
	m_alignSteps = 0;
	m_alignStep = 0;
	m_aligned = 0;
	m_alignRate = 0;
	m_decay = 0;
	m_previousSwing = 0;
	m_swingSpeed = 0;
	m_swingLength = 147;
	m_swingDamping = c_DefaultPendulumFriction;
}

void Fudger::InitFudger(const char *, FudgeMode mode)
{
	m_mode = mode;
}

void Fudger::SetFudgerNow(long target)
{
	m_state = 0;
	m_isNow = true;
	m_value = m_target = target;
}

void Fudger::SetLowerLim(long limit)
{
	m_lowerLim = limit;
}

void Fudger::SetUpperLim(long limit)
{
	m_upperLim = limit;
}

void Fudger::Suspend()
{
	if (m_state != 1) {
		m_savedState = m_state;
		m_state = 1;
	}
}

void Fudger::Resume()
{
	if (m_state == 1)
		m_state = m_savedState;
}

void Fudger::Reset()
{
	m_maxSpeed = m_defaultMaxSpeed;
	m_aimRate = m_defaultAimRate;
	m_damping = m_defaultDamping;
	if (m_defaultTarget == 0x7fffffff)
		m_state = 0;
	else
		SetAimTarget(m_defaultTarget);
}

void Fudger::SetAimTarget(long target)
{
	m_target = target;
	m_state = 2;
	if (m_mode == 1 || m_mode == 2)
		m_target = NormalizeAngleFunc(m_target);
}

void Fudger::SetDefaultAimRate(long maxSpeed, int steps, int damping, int stopSteps)
{
	m_hasDefaults = true;
	if (steps >= 0)
		m_steps = steps;
	if (damping >= 0)
		m_damping = damping * 0.01;
	if (stopSteps >= 0)
		m_stopSteps = stopSteps;
	SetAimRate(maxSpeed);
	m_defaultMaxSpeed = m_maxSpeed;
	m_defaultAimRate = m_aimRate;
	m_defaultDamping = m_damping;
}

void Fudger::SetAimRate(long maxSpeed)
{
	m_maxSpeed = maxSpeed * 0.01;
	m_aimRate = m_maxSpeed / m_steps;
	if (m_aimRate < 1)
		m_aimRate = 1;
}

void Fudger::SetDriftTarget(long drift)
{
	m_state = 3;
	m_drift = drift;
}

void Fudger::SetupAlign(long from)
{
	m_alignFrom = from;
	m_isAlignSet = true;
}

void Fudger::AlignOverStepsGo(int steps)
{
	if (m_isAlignSet) {
		int way;
		m_isAlignSet = false;
		m_alignSteps = steps;
		m_alignStep = 0;
		m_aligned = 0;
		switch (m_mode) {
		case 0:
			way = m_value - m_alignFrom;
			break;
		case 1:
			way = MinDiffAngle(m_value, m_alignFrom);
			break;
		case 2:
			way = m_value - m_alignFrom;
			break;
		default:
			way = 0;
			break;
		}
		m_state = 4;
		m_alignRate = (double)way / steps;
	}
}

void Fudger::DecayToTarget(long, long speed, long decay)
{
	m_state = 5;
	m_speed = speed;
	m_decay = decay;
}

void Fudger::SetSwingTarget(long target, bool other, int length, double damping)
{
	int state = m_state;
	m_state = other ? 7 : 6;
	m_previousSwing = m_target;
	m_target = target;
	m_swingLength = Max(c_MinPendulumLength, length);
	m_swingDamping = Max(c_MinPendulumFriction, damping);
	if (state != m_state) {
		m_previousSwing = target;
		m_swingSpeed = 0;
	}
}

void Fudger::DoFudgeModeAim(long now)
{
	if (m_isAimOff) {
		m_value = now;
		return;
	}
	int way;
	switch (m_mode) {
	case 0:
		way = m_target - now;
		break;
	case 1:
		way = MinDiffAngle(now, m_target);
		break;
	case 2:
		way = m_target - now;
		break;
	default:
		way = 0;
		break;
	}
	// how far it goes on while it comes to a stop
	double speed = m_speed;
	int i = 0;
	bool isUp = m_speed > 0;
	double distance = 0;
	if (m_speed != 0) {
		do {
			distance += speed;
			speed += isUp ? -m_aimRate : m_aimRate;
			if (isUp != speed > 0)
				break;
		} while (++i < 10000);
	}
	distance /= m_stopSteps + 1;
	if (m_speed <= m_aimRate && -m_aimRate <= m_speed &&
		((now + m_speed - m_aimRate <= m_target && m_target <= now + m_aimRate + m_speed) ||
		 (now + m_aimRate + m_speed >= m_target && m_target >= now + m_speed - m_aimRate))) {
		m_value = m_target;
		m_speed = 0;
	} else if ((now <= m_target && m_target <= now + distance) || (now >= m_target && m_target >= now + distance)) {
		m_speed -= m_speed > 0 ? m_aimRate : -m_aimRate;
		if (m_speed > m_maxSpeed)
			m_speed = m_maxSpeed;
		if (m_speed < -m_maxSpeed)
			m_speed = -m_maxSpeed;
		m_value = _fround(now + m_speed);
	} else {
		m_speed += way > 0 ? m_aimRate : -m_aimRate;
		if (m_speed > m_maxSpeed)
			m_speed = m_maxSpeed;
		if (m_speed < -m_maxSpeed)
			m_speed = -m_maxSpeed;
		m_value = _fround(now + m_speed);
	}
	m_speed *= m_damping;
	if (m_mode == 1 || m_mode == 2)
		m_value = NormalizeAngleFunc(m_value);
	if (m_value <= m_lowerLim) {
		m_value = m_lowerLim;
		m_speed = 0;
	}
	if (m_value >= m_upperLim) {
		m_value = m_upperLim;
		m_speed = 0;
	}
}

void Fudger::DoFudgeModeDrift(long now)
{
	now += m_drift;
	m_value = Normalize(now);
}

void Fudger::DoFudgeModeAlign(long now)
{
	int before = (int)m_aligned;
	m_aligned += m_alignRate;
	now += (int)m_aligned - before;
	long value = Normalize(now);
	if (++m_alignStep >= m_alignSteps)
		m_state = 0;
	m_value = value;
}

void Fudger::DoFudgeModeDecay(long now)
{
	long value = Normalize(_fround(now + m_speed));
	double before = m_speed;
	m_speed += m_speed > 0 ? -m_decay : m_decay;
	if (m_speed > 0 != before > 0)
		m_state = 0;
	m_value = value + m_drift;
}

void Fudger::DoFudgeModeSwing(long now, bool)
{
	double length = m_swingLength;
	double gravity = 10.0 / length;
	int moved = m_target - m_previousSwing;
	double angle = now * M_RAD_PER_ANG;
	double x;
	double y;
	if (moved) {
		y = sin(angle);
		y *= length;
		y += moved;
		x = cos(angle);
		x *= length;
		angle = atan2(y, x);
	}
	double push = -(sin(angle) * gravity) - m_swingDamping * m_swingSpeed;
	angle += push * 0.5 + m_swingSpeed;
	m_swingSpeed += push;
	m_value = _fround(angle * M_ANG_PER_RAD);
}

long Fudger::InternalUpdate(long now)
{
	m_previous = m_value;
	if (m_isNow) {
		m_isNow = false;
		m_value = m_target;
	} else {
		switch (m_state) {
		case 0:
		case 1:
			m_value = now;
			break;
		case 2:
			DoFudgeModeAim(now);
			break;
		case 3:
			DoFudgeModeDrift(now);
			break;
		case 4:
			DoFudgeModeAlign(now);
			break;
		case 5:
			DoFudgeModeDecay(now);
			break;
		case 6:
			DoFudgeModeSwing(now, false);
			break;
		case 7:
			DoFudgeModeSwing(now, true);
			break;
		}
	}
	if (m_value < m_lowerLim)
		m_value = m_lowerLim;
	if (m_value > m_upperLim)
		m_value = m_upperLim;
	return m_value;
}
