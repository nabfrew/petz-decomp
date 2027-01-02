// Object 50 of the original. The file's real name is not known: it stands between XLinez.cpp and
// XPhenotype.cpp.
#include "PetzCommon.h"
#include "XRotation.h"
#include "XPointRot3_16.h"
#include "XBallz.h"

static const double M_MEDIUM_ERR = 0.0001;

XRotation XRotation::_identity(1);
XIntRotation XIntRotation::_identity(1);

XRotation::XRotation(const AxisRotate &a)
{
	a.AsRotation(*this);
}

XRotation &XRotation::operator*=(double f)
{
	(*this)[0][0] *= f;
	(*this)[0][1] *= f;
	(*this)[0][2] *= f;
	(*this)[1][0] *= f;
	(*this)[1][1] *= f;
	(*this)[1][2] *= f;
	(*this)[2][0] *= f;
	(*this)[2][1] *= f;
	(*this)[2][2] *= f;
	return *this;
}

XRotation &XRotation::operator+=(const XRotation &r)
{
	m_row[0][0] += r[0][0];
	m_row[0][1] += r[0][1];
	m_row[0][2] += r[0][2];
	m_row[1][0] += r[1][0];
	m_row[1][1] += r[1][1];
	m_row[1][2] += r[1][2];
	m_row[2][0] += r[2][0];
	m_row[2][1] += r[2][1];
	m_row[2][2] += r[2][2];
	return *this;
}

XRotation &XRotation::operator-=(const XRotation &r)
{
	m_row[0][0] -= r[0][0];
	m_row[0][1] -= r[0][1];
	m_row[0][2] -= r[0][2];
	m_row[1][0] -= r[1][0];
	m_row[1][1] -= r[1][1];
	m_row[1][2] -= r[1][2];
	m_row[2][0] -= r[2][0];
	m_row[2][1] -= r[2][1];
	m_row[2][2] -= r[2][2];
	return *this;
}

// Name guessed. In the published function below each step is such a function; with this one the calls are those of the exe.
static inline void MatrixIdentify(XRotation &r) { r.SetToIdentity(); }

// Makes the matrix a true rotation again: the series of 1 / sqrt(1 + x) with x = R'R - 1.
// After "Matrix Orthogonalization" by Eric Raible, Graphics Gems (1990): the same steps and coefficients, 5 of its 10.
XRotation &XRotation::Orthogonalize(int steps)
{
	double factors[5] = { 1, -1.0 / 2, 3.0 / 8, -5.0 / 16, 35.0 / 128 };
	XRotation power(1);
	XRotation sum;
	MatrixIdentify(sum);
	XRotation x;
	TransposeTimes(*this, x);
	x -= _identity;
	steps = Min(steps, 5);
	for (int i = 1; i < steps; i++) {
		power = power * x;
		XRotation term = power;
		term *= factors[i];
		sum += term;
	}
	*this = *this * sum;
	return *this;
}

bool XRotation::isAlmostIdentity(double limit) const
{
	return fabs(m_row[0][0] - 1) <= limit && fabs(m_row[1][1] - 1) <= limit && fabs(m_row[2][2] - 1) <= limit
		&& fabs(m_row[0][1]) <= limit && fabs(m_row[0][2]) <= limit && fabs(m_row[1][0]) <= limit
		&& fabs(m_row[1][2]) <= limit && fabs(m_row[2][0]) <= limit && fabs(m_row[2][1]) <= limit;
}

bool XRotation::isRotationMatrix(double limit) const
{
	XRotation r;
	TransposeTimes(*this, r);
	return r.isAlmostIdentity(limit)
		&& fabs(m_row[0][0] * (m_row[1][1] * m_row[2][2] - m_row[1][2] * m_row[2][1])
			- m_row[0][1] * (m_row[1][0] * m_row[2][2] - m_row[1][2] * m_row[2][0])
			+ m_row[0][2] * (m_row[1][0] * m_row[2][1] - m_row[1][1] * m_row[2][0]) - 1) <= limit;
}

// guessed: 128 parts and more do not fit in a byte
inline signed char ToByte(int parts)
{
	if (parts >= 128)
		parts = -128;
	return parts;
}

// guessed: 256 parts of a circle
inline long ToAngle(double radians)
{
	radians *= M_ANG_PER_RAD;
	return _fround(radians);
}

void XRotation::ConvertTo(XPointRot3_16 &p) const
{
	Euler angles((Euler::Order)20, *this);
	p.m_turn[0] = ToByte(ToAngle(angles.m_angle[2]));
	p.m_turn[1] = ToByte(-ToAngle(angles.m_angle[0]));
	p.m_turn[2] = ToByte(ToAngle(angles.m_angle[1]));
}

// guessed
inline XIntRotation Transposed(const XIntRotation &r)
{
	XIntRotation out;
	out[0][0] = r[0][0];
	out[0][1] = r[1][0];
	out[0][2] = r[2][0];
	out[1][0] = r[0][1];
	out[1][1] = r[1][1];
	out[1][2] = r[2][1];
	out[2][0] = r[0][2];
	out[2][1] = r[1][2];
	out[2][2] = r[2][2];
	return out;
}

XIntRotation::XIntRotation(const BallState &state)
{
	SetToIdentity();
	XBallz::sRotatePoint((*this)[0], state.m_rotation);
	XBallz::sRotatePoint((*this)[1], state.m_rotation);
	XBallz::sRotatePoint((*this)[2], state.m_rotation);
	*this = Transposed(*this);
}

// guessed
inline XRotation &Assign(XRotation &to, const XIntRotation &r)
{
	XRotation exact;
	exact[0][0] = r[0][0] / 256.0;
	exact[0][1] = r[0][1] / 256.0;
	exact[0][2] = r[0][2] / 256.0;
	exact[1][0] = r[1][0] / 256.0;
	exact[1][1] = r[1][1] / 256.0;
	exact[1][2] = r[1][2] / 256.0;
	exact[2][0] = r[2][0] / 256.0;
	exact[2][1] = r[2][1] / 256.0;
	exact[2][2] = r[2][2] / 256.0;
	return to = exact.Orthogonalize(4);
}

XRotation::XRotation(const Euler &e, const XIntRotation &r)
{
	Assign(*this, r);
	XRotation turn;
	e.AsRotation(turn);
	*this = *this * turn;
}

// the axes i, j, k for each order
static int OrderAxes[32][3] = {
	{ 0, 1, 2 }, { 1, 2, 0 }, { 2, 0, 1 }, { 0, 0, 0 }, { 0, 2, 1 }, { 1, 0, 2 }, { 2, 1, 0 }, { 0, 0, 0 },
	{ 0, 1, 2 }, { 1, 2, 0 }, { 2, 0, 1 }, { 0, 0, 0 }, { 0, 2, 1 }, { 1, 0, 2 }, { 2, 1, 0 }, { 0, 0, 0 },
	{ 0, 1, 2 }, { 1, 2, 0 }, { 2, 0, 1 }, { 0, 0, 0 }, { 0, 2, 1 }, { 1, 0, 2 }, { 2, 1, 0 }, { 0, 0, 0 },
	{ 0, 1, 2 }, { 1, 2, 0 }, { 2, 0, 1 }, { 0, 0, 0 }, { 0, 2, 1 }, { 1, 0, 2 }, { 2, 1, 0 }, { 0, 0, 0 },
};

Euler::Euler(Order order, const XRotation &r)
{
	m_order = order;
	int i = OrderAxes[order][0], j = OrderAxes[order][1], k = OrderAxes[order][2];
	if (order & eRepeats) {
		double s = sqrt(r[j][i] * r[j][i] + r[k][i] * r[k][i]);
		if (s > M_MEDIUM_ERR) {
			m_angle[0] = atan2(r[j][i], r[k][i]);
			m_angle[1] = atan2(s, r[i][i]);
			m_angle[2] = atan2(r[i][j], -r[i][k]);
		} else {
			m_angle[0] = atan2(-r[k][j], r[j][j]);
			m_angle[1] = atan2(s, r[i][i]);
			m_angle[2] = 0;
		}
	} else {
		double c = sqrt(r[i][i] * r[i][i] + r[i][j] * r[i][j]);
		if (c > M_MEDIUM_ERR) {
			m_angle[0] = atan2(r[j][k], r[k][k]);
			m_angle[1] = atan2(-r[i][k], c);
			m_angle[2] = atan2(r[i][j], r[i][i]);
		} else {
			m_angle[0] = atan2(-r[k][j], r[j][j]);
			m_angle[1] = atan2(-r[i][k], c);
			m_angle[2] = 0;
		}
	}
	if (order & eOddOrder) {
		m_angle[0] = -m_angle[0];
		m_angle[1] = -m_angle[1];
		m_angle[2] = -m_angle[2];
	}
	if (order & eRotatingAxes) {
		double first = m_angle[0];
		double last = m_angle[2];
		m_angle[0] = last;
		m_angle[2] = first;
	}
}

void Euler::AsRotation(XRotation &r) const
{
	double a, b, c;
	if (m_order & eRotatingAxes) {
		a = m_angle[2]; b = m_angle[1]; c = m_angle[0];
	} else {
		a = m_angle[0]; b = m_angle[1]; c = m_angle[2];
	}
	if (m_order & eOddOrder) {
		a = -a; b = -b; c = -c;
	}
	int i = OrderAxes[m_order][0], j = OrderAxes[m_order][1], k = OrderAxes[m_order][2];
	double ca = cos(a), cb = cos(b), cc = cos(c);
	double sa = sin(a), sb = sin(b), sc = sin(c);
	double cacc = ca * cc, casc = ca * sc, sacc = sa * cc, sasc = sa * sc;
	if (m_order & eRepeats) {
		r[i][i] = cb;		r[j][i] = sb * sa;		r[k][i] = sb * ca;
		r[i][j] = sb * sc;	r[j][j] = -cb * sasc + cacc;	r[k][j] = -cb * casc - sacc;
		r[i][k] = -sb * cc;	r[j][k] = cb * sacc + casc;	r[k][k] = cb * cacc - sasc;
	} else {
		r[i][i] = cb * cc;	r[j][i] = sb * sacc - casc;	r[k][i] = sb * cacc + sasc;
		r[i][j] = cb * sc;	r[j][j] = sb * sasc + cacc;	r[k][j] = sb * casc - sacc;
		r[i][k] = -sb;		r[j][k] = cb * sa;		r[k][k] = cb * ca;
	}
}

AxisRotate::AxisRotate(const XTVector3<double, double> &axis, double angle)
{
	m_axis = axis;
	m_angle = angle;
	double length = sqrt(m_axis.x * m_axis.x + m_axis.y * m_axis.y + m_axis.z * m_axis.z);
	if (length >= M_MEDIUM_ERR && fabs(angle) >= M_MEDIUM_ERR) {
		double factor = 1.0 / length;
		m_axis.x *= factor;
		m_axis.y *= factor;
		m_axis.z *= factor;
	} else {
		m_angle = 0;
		m_axis = XTVector3<double, double>(1, 0, 0);
	}
}

AxisRotate::AxisRotate(const XRotation &r)
{
	double c = (r[0][0] + r[1][1] + r[2][2] - 1) * 0.5;
	c = Max(Min(c, 1.0), -1.0);
	m_angle = acos(c);
	double s = sin(m_angle);
	if (s > M_MEDIUM_ERR) {
		m_axis = XTVector3<double, double>(r[1][2] - r[2][1], r[2][0] - r[0][2], r[0][1] - r[1][0]);
		double factor = 1.0 / (2 * s);
		m_axis.x *= factor;
		m_axis.y *= factor;
		m_axis.z *= factor;
		if (m_axis.x * m_axis.x + m_axis.y * m_axis.y + m_axis.z * m_axis.z < 1 - 2 * M_MEDIUM_ERR) {
			m_angle = 0;
			m_axis = XTVector3<double, double>(1, 0, 0);
		}
	} else {
		m_angle = 0;
		m_axis = XTVector3<double, double>(1, 0, 0);
	}
}

void AxisRotate::AsRotation(XRotation &r) const
{
	if (m_angle != 0) {
		double s = sin(m_angle);
		double c = cos(m_angle);
		double v = 1 - c;
		r[0][0] = m_axis.x * m_axis.x * v + c;
		r[0][1] = m_axis.x * m_axis.y * v + m_axis.z * s;
		r[0][2] = m_axis.x * m_axis.z * v - m_axis.y * s;
		r[1][0] = m_axis.x * m_axis.y * v - m_axis.z * s;
		r[1][1] = m_axis.y * m_axis.y * v + c;
		r[1][2] = m_axis.z * m_axis[1] * v + m_axis.x * s;
		r[2][0] = m_axis.x * m_axis.z * v + m_axis.y * s;
		r[2][1] = m_axis.z * m_axis[1] * v - m_axis.x * s;
		r[2][2] = m_axis.z * m_axis.z * v + c;
	} else
		r.SetToIdentity();
}
