// A ball of a frame as it stands in the file: place and turn. The name is true, the fields' names guessed.
#ifndef XPOINTROT3_16_H
#define XPOINTROT3_16_H

#include "XStruct.h"

class XPointRot3_16 {
public:
	XPointRot3_16() {}
	short x, y, z;			// 0x00
	signed char m_turn[3];	// 0x06  256 parts of a circle, order of the axes as in ConvertTo

	void TurnY(int angle)		// guessed name
	{
		int b = (z * theCosTable[angle + 128] - x * theSinTable[angle + 128]) >> 8;
		x = (x * theCosTable[angle + 128] + z * theSinTable[angle + 128]) >> 8;
		z = b;
	}
};

// Places of balls as vectors; the turns are left alone. Names and parameters true.
inline void VectorProject(XPointRot3_16 *balls, int base, int ball, int percent)
{
	balls[ball].x = (balls[ball].x - balls[base].x) * percent / 100 + balls[base].x;
	balls[ball].y = (balls[ball].y - balls[base].y) * percent / 100 + balls[base].y;
	balls[ball].z = (balls[ball].z - balls[base].z) * percent / 100 + balls[base].z;
}

inline void MacroVectorAdd(pfvector<XPointRot3_16, const char *> &balls, int ball, const XPointRot3_16 &v)
{
	balls[ball].x = balls[ball].x + v.x;
	balls[ball].y = balls[ball].y + v.y;
	balls[ball].z = balls[ball].z + v.z;
}

inline void MacroVectorAdd(XPointRot3_16 *balls, int ball, const XPointRot3_16 &v)
{
	balls[ball].x = balls[ball].x + v.x;
	balls[ball].y = balls[ball].y + v.y;
	balls[ball].z = balls[ball].z + v.z;
}

inline void VectorAdd(XPointRot3_16 *to, const XPointRot3_16 &a, const XPointRot3_16 &b)
{
	to->x = a.x + b.x;
	to->y = a.y + b.y;
	to->z = a.z + b.z;
}

inline void VectorSubtract(XPointRot3_16 *to, const XPointRot3_16 &a, const XPointRot3_16 &b)
{
	to->x = a.x - b.x;
	to->y = a.y - b.y;
	to->z = a.z - b.z;
}

inline void VectorDivide(XPointRot3_16 *v, int by)
{
	if (by) {
		v->x = v->x / by;
		v->y = v->y / by;
		v->z = v->z / by;
	}
}

inline void VectorAverage(XPointRot3_16 *to, const XPointRot3_16 &a, const XPointRot3_16 &b)
{
	to->x = (a.x + b.x) / 2;
	to->y = (a.y + b.y) / 2;
	to->z = (a.z + b.z) / 2;
}

inline long VectorLength(const XPointRot3_16 &v)
{
	return (long)sqrt((double)v.x * v.x + (double)v.y * v.y + (double)v.z * v.z);
}

// gives v the length to, if it has the length from
inline void VectorNormalize(XPointRot3_16 *v, long to, long from)
{
	if (from != 0) {
		v->x = (short)(v->x * to / from);
		v->y = (short)(v->y * to / from);
		v->z = (short)(v->z * to / from);
	}
}

#endif
