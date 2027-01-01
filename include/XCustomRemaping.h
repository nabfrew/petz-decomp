// How the ten steps of a ramp change when a texture is painted in another colour: a row for each step of
// that colour. Names of the class and the tables true.
#ifndef XCUSTOMREMAPING_H
#define XCUSTOMREMAPING_H

class XCustomRemaping {
public:
	static unsigned char mSingleColorLookup[10][10];
	static unsigned char mMultiColorLookup[10][10];
};

#endif
