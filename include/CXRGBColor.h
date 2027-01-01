// One colour of three bytes with its conversions. Names of the class and its functions true, of the
// fields guessed. The two operators = have no return type in the source: they return "int" by their
// names but no value, which the compiler lets pass only where the type is left out.
#ifndef CXRGBCOLOR_H
#define CXRGBCOLOR_H

#include "XDrawPort.h"

#pragma warning(disable : 4183)	// missing return type

class CXRGBColor {
public:
	CXRGBColor();
	CXRGBColor(unsigned char red, unsigned char green, unsigned char blue);
	CXRGBColor(int color);		// an index of the palette, or -1 and 0x80rrggbb
	CXRGBColor(const XRGBColor_tag &color);

	operator int();
	operator XRGBColor_tag();
	operator=(XRGBColor_tag color);
	operator=(CXRGBColor color);

	short Make16BitIndex();
	int GetPaletteIndex();

private:
	unsigned char m_red, m_green, m_blue;
};

#endif
