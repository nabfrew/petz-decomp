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

#endif
