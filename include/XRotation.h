// Rotations: as a matrix (XRotation, XIntRotation), as three angles (Euler), as an axis with an angle
// (AxisRotate). Names of classes, functions, OrderAxes and M_MEDIUM_ERR are true, of fields guessed.
#ifndef XROTATION_H
#define XROTATION_H

#include "XStruct.h"

template <class T, class U> class XTVector3 {
public:
	T x, y, z;
	XTVector3() {}
	XTVector3(T a, T b, T c) : x(a), y(b), z(c) {}
	T &operator[](int i) { return (&x)[i]; }
	T operator[](int i) const { return (&x)[i]; }
	XTVector3 &operator*=(int f)
	{
		x *= f;
		y *= f;
		z *= f;
		return *this;
	}
	XTVector3 &operator/=(int f)
	{
		x /= f;
		y /= f;
		z /= f;
		return *this;
	}
};

template <class T> inline void CopyArray2(T *d, const T *s, int n) { while (n-- > 0) { *d = *s; d++; s++; } }
class Euler;
class AxisRotate;
class XIntRotation;
class XPointRot3_16;
class BallState;

class XRotation {
public:
	XTVector3<double, double> m_row[3];



	XRotation(const AxisRotate &a);
	XRotation(const Euler &e, const XIntRotation &r);

	XRotation &operator*=(double f);
	XRotation &operator+=(const XRotation &r);
	XRotation &operator-=(const XRotation &r);
	XRotation &Orthogonalize(int steps);
	bool isAlmostIdentity(double limit) const;
	bool isRotationMatrix(double limit) const;
	void ConvertTo(XPointRot3_16 &p) const;

	XTVector3<double, double> &operator[](int i) { return m_row[i]; }
	const XTVector3<double, double> &operator[](int i) const { return m_row[i]; }


	XRotation &operator=(const XRotation &r)
	{
		CopyArray2(m_row, r.m_row, 3);
		return *this;
	}
	void SetToIdentity()
	{
		(*this)[0] = XTVector3<double, double>(1, 0, 0);
		(*this)[1] = XTVector3<double, double>(0, 1, 0);
		(*this)[2] = XTVector3<double, double>(0, 0, 1);
	}
	XRotation operator*(const XRotation &r) const
	{
		XRotation out;
		out[0][0] = m_row[0][0] * r[0][0] + m_row[0][1] * r[1][0] + m_row[0][2] * r[2][0];
		out[0][1] = m_row[0][0] * r[0][1] + m_row[0][1] * r[1][1] + m_row[0][2] * r[2][1];
		out[0][2] = m_row[0][0] * r[0][2] + m_row[0][1] * r[1][2] + m_row[0][2] * r[2][2];
		out[1][0] = m_row[1][0] * r[0][0] + m_row[1][1] * r[1][0] + m_row[1][2] * r[2][0];
		out[1][1] = m_row[1][0] * r[0][1] + m_row[1][1] * r[1][1] + m_row[1][2] * r[2][1];
		out[1][2] = m_row[1][0] * r[0][2] + m_row[1][1] * r[1][2] + m_row[1][2] * r[2][2];
		out[2][0] = m_row[2][0] * r[0][0] + m_row[2][1] * r[1][0] + m_row[2][2] * r[2][0];
		out[2][1] = m_row[2][0] * r[0][1] + m_row[2][1] * r[1][1] + m_row[2][2] * r[2][1];
		out[2][2] = m_row[2][0] * r[0][2] + m_row[2][1] * r[1][2] + m_row[2][2] * r[2][2];
		return out;
	}
	XRotation &TransposeTimes(const XRotation &r, XRotation &out) const
	{
		out[0][0] = m_row[0][0] * r[0][0] + m_row[1][0] * r[1][0] + m_row[2][0] * r[2][0];
		out[0][1] = m_row[0][0] * r[0][1] + m_row[1][0] * r[1][1] + m_row[2][0] * r[2][1];
		out[0][2] = m_row[0][0] * r[0][2] + m_row[1][0] * r[1][2] + m_row[2][0] * r[2][2];
		out[1][0] = m_row[0][1] * r[0][0] + m_row[1][1] * r[1][0] + m_row[2][1] * r[2][0];
		out[1][1] = m_row[0][1] * r[0][1] + m_row[1][1] * r[1][1] + m_row[2][1] * r[2][1];
		out[1][2] = m_row[0][1] * r[0][2] + m_row[1][1] * r[1][2] + m_row[2][1] * r[2][2];
		out[2][0] = m_row[0][2] * r[0][0] + m_row[1][2] * r[1][0] + m_row[2][2] * r[2][0];
		out[2][1] = m_row[0][2] * r[0][1] + m_row[1][2] * r[1][1] + m_row[2][2] * r[2][1];
		out[2][2] = m_row[0][2] * r[0][2] + m_row[1][2] * r[1][2] + m_row[2][2] * r[2][2];
		return out;
	}

	XRotation() {}
	XRotation(int) { SetToIdentity(); }

	static XRotation _identity;
};

// The same in whole numbers, 256 for 1. The body of TransposeTimes is used by XBallz.cpp only.
class XIntRotation {
public:
	XTVector3<long, long> m_row[3];

	XIntRotation() {}
	XIntRotation(int) { SetToIdentity(); }
	XIntRotation(const BallState &state);

	XTVector3<long, long> &operator[](int i) { return m_row[i]; }
	const XTVector3<long, long> &operator[](int i) const { return m_row[i]; }
	void SetToIdentity()
	{
		(*this)[0] = XTVector3<long, long>(256, 0, 0);
		(*this)[1] = XTVector3<long, long>(0, 256, 0);
		(*this)[2] = XTVector3<long, long>(0, 0, 256);
	}
	XIntRotation &TransposeTimes(const XIntRotation &r, XIntRotation &out) const
	{
		out[0][0] = (m_row[0][0] * r[0][0] + m_row[1][0] * r[1][0] + m_row[2][0] * r[2][0]) / 256;
		out[0][1] = (m_row[0][0] * r[0][1] + m_row[1][0] * r[1][1] + m_row[2][0] * r[2][1]) / 256;
		out[0][2] = (m_row[0][0] * r[0][2] + m_row[1][0] * r[1][2] + m_row[2][0] * r[2][2]) / 256;
		out[1][0] = (m_row[0][1] * r[0][0] + m_row[1][1] * r[1][0] + m_row[2][1] * r[2][0]) / 256;
		out[1][1] = (m_row[0][1] * r[0][1] + m_row[1][1] * r[1][1] + m_row[2][1] * r[2][1]) / 256;
		out[1][2] = (m_row[0][1] * r[0][2] + m_row[1][1] * r[1][2] + m_row[2][1] * r[2][2]) / 256;
		out[2][0] = (m_row[0][2] * r[0][0] + m_row[1][2] * r[1][0] + m_row[2][2] * r[2][0]) / 256;
		out[2][1] = (m_row[0][2] * r[0][1] + m_row[1][2] * r[1][1] + m_row[2][2] * r[2][1]) / 256;
		out[2][2] = (m_row[0][2] * r[0][2] + m_row[1][2] * r[1][2] + m_row[2][2] * r[2][2]) / 256;
		return out;
	}

	static XIntRotation _identity;
};

// Three angles, each about an axis; the order of the axes is packed into a number.
class Euler {
public:
	// guessed names; the numbers: 16 rotating axes, 8 first axis again at the end, 4 odd order
	enum Order { eOddOrder = 4, eRepeats = 8, eRotatingAxes = 16 };
	Euler(Order order, const XRotation &r);
	void AsRotation(XRotation &r) const;

	Order m_order;			// 0x00
	double m_angle[3];		// 0x08
};

class AxisRotate {
public:
	AxisRotate(const XTVector3<double, double> &axis, double angle);
	AxisRotate(const XRotation &r);
	void AsRotation(XRotation &r) const;

	XTVector3<double, double> m_axis;	// 0x00
	double m_angle;			// 0x18
};

// Names and form guessed. The same text serves XLinez.cpp and Clothing.cpp, whose functions match with it, so it is
// likely one pair in a header; that it is this one, where XTVector3 stands, is likely too, not proven.
template <class T> inline T Average(T from, T to, int percent)
{
	T average = from + (to - from) * percent / 100;
	return average;
}
template <class T, class U> inline XTVector3<T, U> AverageV(const XTVector3<T, U> &from, const XTVector3<T, U> &to, int percent)
{
	XTVector3<T, U> v;
	v[0] = ::Average(from[0], to[0], percent);
	v[1] = ::Average(from[1], to[1], percent);
	v[2] = ::Average(from[2], to[2], percent);
	return v;
}

#endif
