#include "PetzCommon.h"
#include <stdlib.h>
#include "XStruct.h"
#include "PfVector.h"
#include "XMemory.h"
#include "XDrawPort.h"
#include "XTexture.h"

pfvector<unsigned char, const char *> XDrawPort::s_ITableRamp;
pfarray<pfvector<char, const char *>, 8> XDrawPort::sCircleDeltaOffsetMemory;
pfarray<unsigned char, 8385> XDrawPort::sCircleWidthMemory;
pfarray<unsigned char, 256> XDrawPort::sColorIndexTranslateTable;
XDrawPort *XDrawPort::theirScreenDrawPort;
unsigned char *XDrawPort::sITable;
XMemory *XDrawPort::sITableMemory;
bool XDrawPort::sStaticCirclesInited;

void XDrawPort::NilDrawPortGlobals()
{
	NilPlatformDrawPortGlobals();
}

XDrawPort::XDrawPort() : m_isScreen(false), m_rowBytes(0), m_byteCount(0), m_savedColors(0), m_a8(0)
{
	m_origin.x = 0;
	m_origin.y = 0;
	NewPlatformPort();
}

XDrawPort::~XDrawPort()
{
	if (m_isScreen && sITableMemory) {
		sITableMemory->XUnlock();
		SafeDelete(sITableMemory);
		sITable = 0;
	}
	DeletePlatformPort();
}

void XDrawPort::XInitPort(const XTRect<int, long> *bounds, int depth, bool circles, bool plain, bool hiColor)
{
	m_depth = depth;
	m_size = XTSize<int, long>(Width(*bounds), Height(*bounds));
	m_rowBytes = (m_size.x + 3) & ~3;
	m_byteCount = m_rowBytes * m_size.y;
	InitPlatformPort(circles, plain, hiColor);
	if (circles)
		_initCircleLookup();
}

void XDrawPort::XInitScreenPort()
{
	m_isScreen = true;
	SafeDelete(m_savedColors);
	InitPlatformScreenPort();
}

// Where in the texture a circle begins, and how much more a row of the texture has than one of the port.
const unsigned char *XDrawPort::_initTextureDrawing(const CircleRenderBlock &circle, int size, long &rowDifference) const
{
	XTexture &texture = *circle.m_texture;
	const unsigned char *bits = texture.GetBits();
	rowDifference = texture.GetRowBytes() - GetRowBytes();
	int full = circle.m_fuzz + size;
	XTPoint<int> place;
	place.x = (Width(texture.GetBounds()) - full) / 2;
	place.y = (Height(texture.GetBounds()) - full) / 2;
	if (circle.m_scroll && (circle.m_scroll->x != 0 || circle.m_scroll->y != 0)) {
		XTPoint<int> shift = *circle.m_scroll * full / 128;
		XTPoint<int> old = place;
		place += shift;
		while (place.x < 0)
			place.x += texture.m_tiled->m_wrapX;
		while (place.x + full > Width(texture.GetBounds()))
			place.x -= texture.m_tiled->m_wrapX;
		while (place.y < 0)
			place.y += texture.m_tiled->m_wrapY;
		while (place.y + full > Height(texture.GetBounds()))
			place.y -= texture.m_tiled->m_wrapY;
		if (place != old + shift)
			*circle.m_scroll = (place - old) * 128 / full;
	}
	return bits + texture.GetRowBytes() * place.y + place.x;
}

// guessed: SetN is called and not put in place, so it stands in an inline function
template <class T> inline void SetAllN(T *vectors, int n)
{
	for (int i = 8; i--; vectors++)
		vectors->SetN(n);
}

void XDrawPort::_initCircleTable()
{
	for (int i = 0; i < 8; i++)
		m_offsets[i].SetN(8385);
}

void XDrawPort::_initStaticCircleTables()
{
	for (int i = 0; i < 8; i++)
		sCircleDeltaOffsetMemory[i].SetN(8385);
}

void XDrawPort::_initCircleLookup()
{
	if (!sStaticCirclesInited) {
		_initStaticCircleLookup();
		sStaticCirclesInited = true;
	}
	SetAllN(m_offsets.m_data, 8385);
	int rowBytes = GetRowBytes();
	int k = 0;
	for (int size = 1; size <= 129; size++) {
		for (int row = 1; row <= size; row++, k++) {
			for (int j = 0; j < 8; j++) {
				m_offsets[j][k] = sCircleDeltaOffsetMemory[j][k];
				if (row > 1)
					m_offsets[j][k] += rowBytes - sCircleDeltaOffsetMemory[j][k - 1];
			}
		}
	}
}

static inline double _r(double x, double radius)
{
	// Written so that it costs more than 40 (docs/compiler_habits.md, the inliner): the original calls it.
	double b = x * x;
	double a = radius * radius;
	double y = sqrt(a - b);
	return y;
}

// The area under a circle's arc from 0 to x.
static inline double _g(double x, double radius)
{
	return _r(x, radius) * (x * 0.5) + asin(x / radius) * radius * radius * 0.5;
}

// guessed: something stands between the two calls of _g and the loop, for the second one is called
static inline double _a(double a, double b, double radius)
{
	return _g(b, radius) - _g(a, radius);
}

void XDrawPort::_initStaticCircleLookup()
{
	dprintf("begin InitCircleLookup");
	SetAllN(sCircleDeltaOffsetMemory.m_data, 8385);
	int k = 0;
	sCircleDeltaOffsetMemory[0][k++] = 0;
	for (int size = 2; size <= 129; size++) {
		int row = 1;
		double radius = size * 0.5;
		int half = (size + 1) / 2;
		for (; row <= half; row++) {
			double y = radius - row;
			double x = -sqrt(radius * radius - y * y);
			int start = (int)floor(x + radius);
			if (y >= 0.0)
				while (_a(x, start + 1 - radius, radius) - y < 0.5)
					x = ++start - radius;
			sCircleDeltaOffsetMemory[0][k] = start;
			k++;
		}
		int from = k - row * 2 + size + 1;
		while (row <= size) {
			row++;
			sCircleDeltaOffsetMemory[0][k] = sCircleDeltaOffsetMemory[0][from];
			k++;
			from--;
		}
	}
	k = 0;
	for (size = 1; size <= 129; size++) {
		for (int row = 1; row <= size; row++) {
			int start = sCircleDeltaOffsetMemory[0][k];
			sCircleWidthMemory[k] = size - start * 2;
			for (int j = 1; j < 8; j++) {
				int range = Min((size + 1) / 2 - 1, j);
				int offset = (rand() >> 2) % (range + 1) - range / 2;
				sCircleDeltaOffsetMemory[j][k] = start + offset;
			}
			k++;
		}
	}
	dprintf("end InitCircleLookup");
}

static inline int ITableIndex(const XRGBColor_tag &color)
{
	return color.green & 0xf0 | color.red >> 4 | (color.blue & 0xf0) << 4;
}

// The colour from first to last - 1 that is nearest to 4 bits each of red, green and blue.
static inline int FindNearest(int index, int first, int last)
{
	int red = (index & 0xf) * 16 + (index & 0xf);
	int green = (index >> 4 & 0xf) + (index & 0xf0);
	int blue = (index >> 8 & 0xf) + (index >> 4 & 0xf0);
	int nearest = -1;
	int least = 0x30000;
	for (int i = first; i < last; i++) {
		XRGBColor_tag color = GetIdealColor(i);
		int b = color.blue - blue;
		int g = color.green - green;
		int r = color.red - red;
		int distance = r * r + g * g + b * b;
		if (distance < least) {
			least = distance;
			nearest = i;
		}
	}
	return nearest;
}

// Makes the table that gives the nearest colour of the game for 4 bits each of red, green and blue.
void XDrawPort::CreateITable()
{
	if (!sITable) {
		dprintf("creating I-table");
		sITableMemory = new XMemory;
		sITableMemory->XAllocate(0x1000, 0);
		sITable = (unsigned char *)sITableMemory->XLock(false, true);
		for (int i = 0; i < 0x1000; i++)
			sITable[i] = FindNearest(i, 1, 255);
		unsigned char fixed[20] = {
			0, 1, 2, 3, 4, 5, 6, 7, 8, 9,
			238, 239, 240, 241, 242, 243, 244, 245, 246, 247
		};
		for (int j = 0; j < 20; j++)
			sITable[ITableIndex(GetIdealColor(fixed[j]))] = fixed[j];
		for (int k = 0; k < 256; k++)
			sColorIndexTranslateTable[k] = sITable[ITableIndex(GetIdealColor(k))];
		for (int n = 10; n < 150; n++)
			sColorIndexTranslateTable[n] = n;
	}
}

void XDrawPort::XRemapColor(int from, int to)
{
	int count = m_byteCount;
	unsigned char fromColor = MapColor(from);
	unsigned char toColor = MapColor(to);
	if (!m_savedColors) {
		m_savedColors = new XMemory;
		m_savedColors->XAllocate(count, 0);
		memcpy(m_savedColors->XLock(false, false), GetBits(), count);
		m_savedColors->XUnlock();
	}
	unsigned char *p = GetBits();
	while (count) {
		if (*p == fromColor)
			*p = toColor;
		p++;
		count--;
	}
	CloseBits();
}

void XDrawPort::XRestoreColors()
{
	if (m_savedColors) {
		int count = m_byteCount;
		memcpy(GetBits(), m_savedColors->XLock(false, false), count);
		m_savedColors->XUnlock();
		CloseBits();
	}
}

// These two once more; the exe shows that they are not one function with those above.
static inline int RampPlace(int r, int g, int b) { return (b & 0xf0) << 4 | g & 0xf0 | (r & 0xf0) >> 4; }
static inline int RampPlace2(int r, int g, int b) { return b << 8 | g << 4 | r; }
static inline int RampTableIndex(const XRGBColor_tag &color)
{
	return RampPlace(color.red, color.green, color.blue);
}
static inline int FindNearestRamp(int index, int first, int last)
{
	int red = (index & 0xf) * 16 + (index & 0xf);
	int green = (index >> 4 & 0xf) + (index & 0xf0);
	int blue = (index >> 8 & 0xf) + (index >> 4 & 0xf0);
	int least = 0x30000;
	int nearest = -1;
	for (int i = first; i < last; i++) {
		XRGBColor_tag color = GetIdealColor(i);
		int b = color.blue - blue;
		int g = color.green - green;
		int r = color.red - red;
		int distance = r * r + g * g + b * b;
		if (distance < least) {
			least = distance;
			nearest = i;
		}
	}
	return nearest;
}

int XDrawPort::XRGBToRampIndex(const XRGBColor_tag &color)
{
	unsigned int index = RampTableIndex(color);
	if (s_ITableRamp.GetSize() <= 0) {
		s_ITableRamp.SetN(0x1000);
		for (int i = 0; i < 0x1000; i++)
			s_ITableRamp[i] = FindNearestRamp(i, 10, 150);
	}
	return s_ITableRamp[index];
}

void XDrawPort::XFillPixel(const XTPoint<int> *place, int size, int color)
{
	int half = size / 2;
	XTRect<int, long> r;
	r.Set(place->x - half, place->y - half, place->x + half, place->y + half);
	XFillRect(r, color);
}

static inline void FillRow(unsigned char *p, int count, unsigned char color)
{
	while (count-- > 0)
		*p++ = color;
}

// The lower part of a circle under a straight line that may be tilted: eyelids.
bool XDrawPort::XFillRotatedCircle(const CircleRenderBlock *circle)
{
	int size = Width(circle->m_rect) - 1;
	unsigned char color = MapColor(circle->m_color);
	unsigned char *row;
	const unsigned char *width;
	const short *offset;
	InitCircle(*circle, size, row, width, offset);
	unsigned char *line = row;
	int rowBytes = GetRowBytes();
	int height = circle->m_cut - 1;
	if (height < 1)
		return false;
	int angle = abs(circle->m_angle);
	if (angle >= 3 && height < size) {
		if (angle > 125) {
			for (int i = 1; i <= size - height; i++, offset++, width++)
				row += *offset;
			for (; i <= size; i++, offset++, width++) {
				row += *offset;
				FillRow(row, *width, color);
			}
		} else {
			double x = NormalizeAngleFunc(circle->m_angle + 0x40) * twoPi * (1 / 256.0);
			double slope = -tan(x);
			double radius = size * 0.5;
			double middle = -(height - radius);
			double middleX = middle * sin(x);
			double middleY = -(middle * cos(x));
			double border = (middleX - radius) * slope + middleY + radius;
			if (circle->m_angle > 0 && circle->m_angle <= 0x80) {
				for (int i = 1; i <= size; i++, offset++, width++) {
					row += *offset;
					int column = _fround(border);
					if (column <= size) {
						if (column < 0)
							FillRow(row, *width, color);
						else {
							unsigned char *start = line + column;
							if (start > row) {
								int count = *width - (start - row);
								if (count > 0) {
									while (count-- > 0)
										*start++ = color;
								}
							} else
								FillRow(row, *width, color);
						}
					}
					line += rowBytes;
					border += slope;
				}
			} else {
				for (int i = 1; i <= size; i++, offset++, width++) {
					row += *offset;
					int column = _fround(border);
					if (column >= 0) {
						if (column > size)
							FillRow(row, *width, color);
						else {
							int count = column - (int)row + (int)line;
							if (count > 0)
								FillRow(row, Min((int)*width, count), color);
						}
					}
					line += rowBytes;
					border += slope;
				}
			}
		}
	} else {
		for (int i = 1; i <= height; i++, offset++, width++) {
			row += *offset;
			FillRow(row, *width, color);
		}
	}
	return true;
}

// guessed; returns the end of the row
template <class T> static inline unsigned char *CopyRow(unsigned char *to, const unsigned char *from, int count,
	const T &circle)
{
	int add = circle.m_textureAdd;
	if (circle.m_addToLowOnly) {
		while (count-- > 0) {
			if (*from < 10) {
				*to = *from + add;
				from++;
				to++;
			} else {
				*to = *from;
				from++;
				to++;
			}
		}
	} else if (add) {
		while (count-- > 0)
			*to++ = *from++ + add;
	} else {
		while (count-- > 0)
			*to++ = *from++;
	}
	return to;
}

void XDrawPort::XFillNormalCircle(const CircleRenderBlock *circle)
{
	int size = Width(circle->m_rect) - 1;
	unsigned char color = MapColor(circle->m_color);
	int rowBytes = GetRowBytes();
	unsigned char *row = GetBits() + (m_size.y - circle->m_rect.top - m_origin.y - size) * rowBytes
		+ m_origin.x + circle->m_rect.left;
	const unsigned char *width = &sCircleWidthMemory[(size - 1) * size / 2];
	const short *offset = getOffsetTable(circle->m_fuzz, size);
	if (circle->m_texture) {
		long difference;
		const unsigned char *from = _initTextureDrawing(*circle, size, difference);
		row += *offset;
		from += *offset;
		offset++;
		for (int i = 0; i < size; i++, offset++, width++) {
			CopyRow(row, from, *width, *circle);
			row += *offset;
			from += *offset + difference;
		}
		circle->m_texture->CloseBits();
	} else {
		for (int i = 0; i < size; i++, offset++, width++) {
			row += *offset;
			FillRow(row, *width, color);
		}
	}
}

// With a line on one side only.
void XDrawPort::XFillEmbossCircle(const CircleRenderBlock *circle)
{
	int size = Width(circle->m_rect) - 1;
	unsigned char color = MapColor(circle->m_color);
	unsigned char *row;
	const unsigned char *width;
	const short *offset;
	InitCircle(*circle, size, row, width, offset);
	unsigned char outline = MapColor(circle->m_outline);
	bool atStart = circle->m_type == 0;
	if (circle->m_texture) {
		long difference;
		const unsigned char *from = _initTextureDrawing(*circle, size, difference);
		row += *offset;
		from += *offset;
		offset++;
		if (atStart) {
			for (int i = 0; i < size; i++, offset++, width++) {
				*row++ = outline;
				CopyRow(row, from, *width - 1, *circle);
				row += *offset - 1;
				from += *offset + difference;
			}
		} else {
			for (int i = 0; i < size; i++, offset++, width++) {
				*CopyRow(row, from, *width - 1, *circle) = outline;
				row += *offset;
				from += *offset + difference;
			}
		}
		circle->m_texture->CloseBits();
	} else if (atStart) {
		for (int i = 0; i < size; i++, offset++, width++) {
			row += *offset;
			*row = outline;
			FillRow(row + 1, *width - 1, color);
		}
	} else {
		for (int i = 0; i < size; i++, offset++, width++) {
			row += *offset;
			FillRow(row, *width - 1, color);
			row[*width - 1] = outline;
		}
	}
}

// guessed names; the first one surely a member of XTRect
static inline XTRect<int, long> Outset(const XTRect<int, long> &r, int n)
{
	return MakeRect(r.left - n, r.top - n, r.right + n, r.bottom + n);
}
static inline void Inset(XTRect<int, long> &r, const XTPoint<int> &n)
{
	r.left -= n.x;
	r.top -= n.y;
	r.right += n.x;
	r.bottom += n.y;
}
static inline int FirstInside(int origin) { return -origin; }
static inline XTPoint<int> Center(const XTRect<int, long> &r) { return MakePoint((r.right + r.left) / 2, (r.bottom + r.top) / 2); }
static inline void MoveCenter(XTRect<int, long> &r, const XTRect<int, long> &p) { r += Center(p) - Center(r); }
static inline int EndInside(int size, int origin) { return size - origin; }
static inline const unsigned char *GetWidths(int n) { return &XDrawPort::sCircleWidthMemory[(n - 1) * n / 2]; }
static inline const char *GetDeltas(int fuzz, int n) { return &XDrawPort::sCircleDeltaOffsetMemory[fuzz][(n - 1) * n / 2]; }

// Guessed names. The textured, solid and clipped outlines use the same tables and left edge.
static inline void InitOutline(int size, int thick, int fuzz, const unsigned char *&width, const char *&inner, const char *&delta)
{
	width = GetWidths(size - thick * 2);
	inner = GetDeltas(fuzz, size - thick * 2);
	delta = GetDeltas(fuzz, size);
}

static inline int LeftOutlineWidth(int outerWidth, int innerWidth, int thick, int innerDelta, int delta)
{
	return Clamp(innerDelta - delta + thick, 1, outerWidth - innerWidth);
}

// With a line around it, m_type - 1 wide.
void XDrawPort::XFillOutlineCircle(const CircleRenderBlock *circle)
{
	int size = Width(circle->m_rect) - 1;
	unsigned char color = MapColor(circle->m_color);
	unsigned char *row;
	const unsigned char *width;
	const short *offset;
	InitCircle(*circle, size, row, width, offset);
	unsigned char outline = MapColor(circle->m_outline);
	int thick = circle->m_type - 1;
	int i;
	if (size <= thick * 2) {
		for (int i = 0; i < size; i++, offset++, width++) {
			row += *offset;
			FillRow(row, *width, outline);
		}
	} else if (circle->m_texture) {
		long difference;
		const unsigned char *from = _initTextureDrawing(*circle, size, difference);
		row += *offset;
		from += *offset;
		offset++;
		if (thick <= 0) {
			for (int i = 0; i < size; i++, offset++, width++) {
				*row = outline;
				*CopyRow(row + 1, from + 1, *width - 2, *circle) = outline;
				row += *offset;
				from += *offset + difference;
			}
		} else {
			const unsigned char *innerWidth;
			const char *innerDelta, *delta;
			InitOutline(size, thick, circle->m_fuzz, innerWidth, innerDelta, delta);
			for (i = size; i > 0; i--, offset++, width++, delta++) {
				int count = *width;
				if (i > thick && i <= size - thick) {
					int left = LeftOutlineWidth(count, *innerWidth, thick, *innerDelta, *delta);
					int rest = count - *innerWidth - left;
					FillRow(row, left, outline);
					CopyRow(row + left, from + left, *innerWidth, *circle);
					FillRow(row + count - rest, rest, outline);
					innerDelta++;
					innerWidth++;
				} else
					FillRow(row, count, outline);
				row += *offset;
				from += *offset + difference;
			}
		}
		circle->m_texture->CloseBits();
	} else if (thick <= 0) {
		for (int i = 0; i < size; i++, offset++, width++) {
			row += *offset;
			*row = outline;
			FillRow(row + 1, Max(0, *width - 2), color);
			row[*width - 1] = outline;
		}
	} else {
		const unsigned char *innerWidth;
		const char *innerDelta, *delta;
		InitOutline(size, thick, circle->m_fuzz, innerWidth, innerDelta, delta);
		for (i = size; i > 0; i--, offset++, width++, delta++) {
			row += *offset;
			int count = *width;
			if (i > thick && i <= size - thick) {
				int left = LeftOutlineWidth(count, *innerWidth, thick, *innerDelta, *delta);
				int rest = count - *innerWidth - left;
				FillRow(row, left, outline);
				FillRow(row + left, *innerWidth, color);
				FillRow(row + count - rest, rest, outline);
				innerDelta++;
				innerWidth++;
			} else
				FillRow(row, count, outline);
		}
	}
}

// Only what lies inside of another circle, circle.m_clip.
bool XDrawPort::XDrawClipCircle(const CircleRenderBlock &circle)
{
	int size = Width(circle.m_rect) - 1;
	unsigned char color = MapColor(circle.m_color);
	unsigned char *row;
	const unsigned char *width;
	const short *offset;
	InitCircle(circle, size, row, width, offset);
	unsigned char outline = circle.m_outline < 0 ? color : MapColor(circle.m_outline);
	int thick = circle.m_type - 1;

	int clipSize = Width(circle.m_clip->m_rect) - 1;
	unsigned char clipColor = MapColor(circle.m_clip->m_color);
	unsigned char *clipRow;
	const unsigned char *clipWidth;
	const short *clipOffset;
	InitCircle(*circle.m_clip, clipSize, clipRow, clipWidth, clipOffset);
	int first = 0;
	int last = size;
	int clipThick = Max(0, circle.m_clip->m_type - 1);
	XTRect<int, long> inside = Outset(circle.m_clip->m_rect, -clipThick);
	int above = inside.top - circle.m_rect.top;
	if (above > 0)
		first = above;
	int below = circle.m_rect.bottom - inside.bottom;
	if (below > 0)
		last = size - below;
	if (last <= first || circle.m_rect.left >= inside.right || circle.m_rect.top >= inside.bottom
		|| circle.m_rect.right <= inside.left || circle.m_rect.bottom <= inside.top)
		return false;
	int skip = circle.m_clip->m_rect.bottom - circle.m_rect.bottom - last + size;
	if (skip > 0) {
		clipWidth += skip;
		for (; skip > 0; skip--)
			clipRow += *clipOffset++;
	}
	if (circle.m_texture) {
		long difference;
		const unsigned char *from = _initTextureDrawing(circle, size, difference);
		row += *offset;
		from += *offset;
		offset++;
		for (int i = size; i > first; i--, offset++, width++) {
			if (i <= last) {
				clipRow += *clipOffset;
				int count = *width;
				int start = clipRow - row + clipThick;
				if (start > 0)
					count = Min(count - start, *clipWidth - clipThick * 2);
				else {
					count = Min(count, *clipWidth - clipThick * 2 + start);
					start = 0;
				}
				if (count > 0)
					CopyRow(row + start, from + start, count, circle);
				clipWidth++;
				clipOffset++;
			}
			row += *offset;
			from += *offset + difference;
		}
		circle.m_texture->CloseBits();
		return true;
	}
	if (size > thick * 2 && circle.m_type != -1) {
		const unsigned char *innerWidth;
		const char *innerDelta, *delta;
		InitOutline(size, thick, circle.m_fuzz, innerWidth, innerDelta, delta);
		for (int i = size; i > first; i--, offset++, width++, delta++) {
			row += *offset;
			if (i <= last) {
				clipRow += *clipOffset;
				int count = *width;
				int start = clipRow - row + clipThick;
				int left;
				if (start > 0)
					left = Min(count - start, *clipWidth - clipThick * 2);
				else {
					left = Min(count, *clipWidth - clipThick * 2 + start);
					start = 0;
				}
				if (left > 0) {
					if (i > thick && i <= size - thick) {
						int from = LeftOutlineWidth(count, *innerWidth, thick, *innerDelta, *delta);
						int to = count - *innerWidth - from;
						unsigned char *p = row + start;
						int part = from - start;
						if (part > 0) {
							part = Min(left, part);
							FillRow(p, part, outline);
							left -= part;
							p += part;
							start = 0;
						} else
							start -= from;
						if (left > 0) {
							part = count - to - from - start;
							if (part > 0) {
								part = Min(left, part);
								FillRow(p, part, color);
								p += part;
								left -= part;
							}
							if (left > 0)
								FillRow(p, Min(left, to), outline);
						}
					} else
						FillRow(row + start, left, outline);
				}
				clipWidth++;
				clipOffset++;
			}
			if (i > thick && i <= size - thick) {
				innerWidth++;
				innerDelta++;
			}
		}
		return true;
	}
	for (int i = size; i > first; i--, offset++, width++) {
		row += *offset;
		if (i <= last) {
			clipRow += *clipOffset;
			int count = *width;
			int start = clipRow - row + clipThick;
			if (start > 0)
				count = Min(count - start, *clipWidth - clipThick * 2);
			else {
				count = Min(count, *clipWidth - clipThick * 2 + start);
				start = 0;
			}
			if (count > 0)
				FillRow(row + start, count, circle.m_type == -1 ? color : outline);
			clipWidth++;
			clipOffset++;
		}
	}
	return true;
}

// A dark ball with a highlight that is moved to the upper left.
void XDrawPort::XDrawHackSpecular(const CircleRenderBlock &circle)
{
	CircleRenderBlock block;
	int colors[7] = { 27, 20, 19, 17, 14, 12, 10 };
	block.m_rect = circle.m_rect;
	XFillCircleEx(&block);
	block.m_rect += MakePoint(Width(block.m_rect) / -10, Width(block.m_rect) / -10);
	Inset(block.m_rect, MakePoint(Width(block.m_rect) / -5, Width(block.m_rect) / -5));
	for (int i = 0; i < 7; i++) {
		block.m_rect += MakePoint(Width(block.m_rect) / -12, Width(block.m_rect) / -12);
		Inset(block.m_rect, MakePoint(Width(block.m_rect) / -6, Width(block.m_rect) / -6));
		block.m_color = colors[i];
		block.m_outline = colors[i];
		if (Height(block.m_rect) > 1)
			XFillCircleEx(&block);
	}
}

// Draws a circle and says if anything was drawn; changes what is out of range in the block.
bool XDrawPort::XFillCircleEx(CircleRenderBlock *circle)
{
	if (Width(circle->m_rect) <= 1)
		return false;
	circle->m_fuzz = Clamp(circle->m_fuzz, 0, 7);
	if (Width(circle->m_rect) + circle->m_fuzz - 1 > 127) {
		XTRect<int, long> old = circle->m_rect;
		circle->m_rect.Set(0, 0, 128 - circle->m_fuzz, 128 - circle->m_fuzz);
		MoveCenter(circle->m_rect, old);
	}
	if (!circle->m_clip && (circle->m_rect.left < FirstInside(m_origin.x) || circle->m_rect.right > EndInside(m_size.x, m_origin.x)
		|| circle->m_rect.top < FirstInside(m_origin.y) || circle->m_rect.bottom > EndInside(m_size.y, m_origin.y)))
		return false;
	if (circle->m_mode != 0) {
		switch (circle->m_mode) {
		case 1:
			XFillSystemCircle(&circle->m_rect, circle->m_color, circle->m_outline);
			return true;
		case 2:
			XFillSystemCircle(&circle->m_rect, -1, 0xf4);
			return true;
		case 3:
			return false;
		default:
			return false;
		}
	}
	bool drawn = true;
	if (circle->m_clip)
		drawn = XDrawClipCircle(*circle);
	else {
		switch (circle->m_type) {
		case -3:
			XDrawHackSpecular(*circle);
			break;
		case -4:
			circle->m_angle = NormalizeAngleFunc(128 - circle->m_angle);
			drawn = XFillRotatedCircle(circle);
			break;
		case -1:
			XFillNormalCircle(circle);
			break;
		case -2:
		case 0:
			XFillEmbossCircle(circle);
			break;
		default:
			XFillOutlineCircle(circle);
			break;
		}
	}
	CloseBits();
	return drawn;
}

// every other ten pixels in the colour 0xf5
static inline void DrawDash(unsigned char *p, int i, unsigned char color)
{
	*p = i / 10 % 2 ? color : (unsigned char)0xf5;
}

// A dashed line; both ends may be outside the port. The last argument is not used.
void XDrawPort::XDrawLine(const XTPoint<int> &from, const XTPoint<int> &to, int color, int)
{
	bool clip = false;
	XTPoint<int> a = from;
	XTPoint<int> b = to;
	a += m_origin;
	b += m_origin;
	a += MakePoint(1, 0);
	b += MakePoint(1, 0);
	a.y = m_size.y - a.y;
	b.y = m_size.y - b.y;
	if (a != b) {
		if (!GetBounds().Contains(a) || !GetBounds().Contains(b))
			clip = true;
		int width = b.x - a.x;
		int columns = width;
		int error = 0;
		int height = b.y - a.y;
		int rows = height;
		if (columns < 0)
			columns = -columns;
		if (rows < 0)
			rows = -rows;
		unsigned char *first = GetBits();
		unsigned char *end = first + Height(GetBounds()) * m_rowBytes;
		if (columns > rows) {
			unsigned char *p;
			int step;
			if (b.x > a.x) {
				p = GetBits() + a.y * m_rowBytes + a.x;
				step = (height << 15) / columns;
			} else {
				p = GetBits() + b.y * m_rowBytes + b.x;
				step = ((a.y - b.y) << 15) / columns;
			}
			if (step > 0) {
				for (int i = 0; i < columns; i++) {
					if (!clip || p >= first && p < end)
						DrawDash(p, i, color);
					p++;
					error += step;
					if (error >= 0x8000) {
						error -= 0x8000;
						p += m_rowBytes;
					}
				}
			} else {
				for (int i = 0; i < columns; i++) {
					if (!clip || p >= first && p < end)
						DrawDash(p, i, color);
					p++;
					error += step;
					if (error <= 0x8000) {
						error += 0x8000;
						p -= m_rowBytes;
					}
				}
			}
		} else {
			unsigned char *p;
			int step;
			if (b.y > a.y) {
				p = GetBits() + a.y * m_rowBytes + a.x;
				step = (width << 15) / rows;
			} else {
				p = GetBits() + b.y * m_rowBytes + b.x;
				step = ((a.x - b.x) << 15) / rows;
			}
			if (step > 0) {
				for (int i = 0; i < rows; i++) {
					if (!clip || p >= first && p < end)
						DrawDash(p, i, color);
					p += m_rowBytes;
					error += step;
					if (error >= 0x8000) {
						error -= 0x8000;
						p++;
					}
				}
			} else {
				for (int i = 0; i < rows; i++) {
					if (!clip || p >= first && p < end)
						DrawDash(p, i, color);
					p += m_rowBytes;
					error += step;
					if (error <= 0x8000) {
						error += 0x8000;
						p--;
					}
				}
			}
		}
	}
}

// Walks from one point to the other and calls the function object for each pixel.
// After "Digital Line Drawing" by Paul Heckbert, Graphics Gems (1990): the same steps, and a function for each point.
template <class F> inline void WalkLine(const XTPoint<int> &from, const XTPoint<int> &to, const F &f)
{
	int dx = to.x - from.x;
	int columns = (dx < 0 ? -dx : dx) * 2;
	int stepX = dx < 0 ? -1 : 1;
	int dy = to.y - from.y;
	int rows = (dy < 0 ? -dy : dy) * 2;
	int stepY = dy < 0 ? -1 : 1;
	int x = from.x;
	int y = from.y;
	if (columns > rows) {
		int d = rows - (columns >> 1);
		for (;;) {
			f(x, y);
			if (x == to.x)
				break;
			if (d >= 0) {
				y += stepY;
				d -= columns;
			}
			x += stepX;
			d += rows;
		}
	} else {
		int d = columns - (rows >> 1);
		for (;;) {
			f(x, y);
			if (y == to.y)
				break;
			if (d >= 0) {
				x += stepX;
				d -= rows;
			}
			y += stepY;
			d += columns;
		}
	}
}

class DrawPixel {
public:
	unsigned char *m_bits;
	int m_rowBytes;
	unsigned char m_color;

	DrawPixel(XDrawPort &port, int color) : m_bits(port.GetBits()), m_rowBytes(port.GetRowBytes()), m_color(color) {}
	void operator()(int x, int y) const { m_bits[y * m_rowBytes + x] = m_color; }
};

static inline int Flip(int y, int height) { return height - y - 1; }

// A line one pixel wide, if both ends are inside the port.
void XDrawPort::XDrawLine(const XTPoint<int> &from, const XTPoint<int> &to, int color)
{
	XTPoint<int> a = from;
	XTPoint<int> b = to;
	if (a.x < -m_origin.x || a.x >= m_size.x - m_origin.x || a.y < -m_origin.y || a.y >= m_size.y - m_origin.y
		|| b.x < -m_origin.x || b.x >= m_size.x - m_origin.x || b.y < -m_origin.y || b.y >= m_size.y - m_origin.y)
		return;
	a += m_origin;
	b += m_origin;
	int x1 = a.x;
	int y1 = m_size.y - a.y - 1;
	int x2 = b.x;
	int y2 = m_size.y - b.y - 1;
	a.x = x1;
	a.y = y1;
	b.x = x2;
	b.y = y2;
	WalkLine(a, b, DrawPixel(*this, color));
	CloseBits();
}

// A whisker. Every sixth one trembles: its end moves up to a pixel and a half to the side.
void XDrawPort::XDrawWhiskerLine(const WhiskerRenderBlock &whisker)
{
	XTPoint<int> to = whisker.m_to;
	XTPoint<int> from = whisker.m_from;
	if (from != to) {
		if (whisker.m_index % 6 == 0) {
			int n = (rand() >> 2) % 6 - 3;
			int dy = to.y - from.y;
			int dx = from.x - to.x;
			double length = sqrt((double)(dx * dx + dy * dy)) * 2;
			to += MakePoint(_fround(dy * n / length), _fround(dx * n / length));
		}
		XDrawLine(from, to, whisker.m_color);
	}
}

// The four corners of a thick line. The names of the class, its functions, s_vinfo, s_curheight and
// s_fuzzTables are true, those of the fields guessed.
class Vertex4List {
public:
	struct VertexInfo {	// one row
		int m_left;
		int m_right;
	};

	XTPoint<int> m_points[4];	// 0x00
	XTPoint<int> m_place;		// 0x20
	XTSize<int, long> m_size;	// 0x28
	int m_fuzz;			// 0x30

	int GetWidth() const { return m_size.x; }	// these four names are guessed; the exe loads before the call what comes from a function
	int GetHeight() const { return m_size.y; }
	int GetLeft() const { return m_place.x; }
	int GetTop() const { return m_place.y; }
	Vertex4List(const XTPoint<int> &from, const XTPoint<int> &to, int fuzz)
	{
		m_points[0] = from;
		m_points[1] = from;
		m_points[2] = to;
		m_points[3] = to;
		m_fuzz = fuzz;
		m_place.x = 0;
		m_place.y = 0;
		m_size.x = 0;
		m_size.y = 0;
	}
	bool CalcBounds();
	void Normalize();
	void CalcOffsetTable();

protected:
	static pfvector<VertexInfo, const char *> s_vinfo;
	static int s_curheight;
	static pfarray<pfvector<int, const char *>, 8> s_fuzzTables;
	friend class CalcPixelOffset;
	friend class XDrawPort;
};

class CalcPixelOffset {
public:
	void operator()(int x, int y) const;
};

pfvector<Vertex4List::VertexInfo, const char *> Vertex4List::s_vinfo(0x80);
int Vertex4List::s_curheight;
pfarray<pfvector<int, const char *>, 8> Vertex4List::s_fuzzTables;

// Finds the smallest rectangle around the corners; says if it has any size.
bool Vertex4List::CalcBounds()
{
	XTRect<int, long> r;
	r.Set(m_points[0].x, m_points[0].y, m_points[0].x, m_points[0].y);
	for (int i = 1; i < 4; i++) {
		if (m_points[i].x < r.left)
			r.left = m_points[i].x;
		if (m_points[i].x > r.right)
			r.right = m_points[i].x;
		if (m_points[i].y < r.top)
			r.top = m_points[i].y;
		if (m_points[i].y > r.bottom)
			r.bottom = m_points[i].y;
	}
	m_size.x = Width(r) + m_fuzz + 1;
	m_size.y = Height(r) + 1;
	m_place.x = r.left - m_fuzz / 2;
	m_place.y = r.top;
	return Width(r) > 0 || Height(r) > 0;
}

static inline void Shift(XTPoint<int> &p, int x, int y)
{
	p.x += x;
	p.y += y;
}

void Vertex4List::Normalize()
{
	for (int i = 0; i < 4; i++)
		Shift(m_points[i], -m_place.x, -m_place.y);
}

// guessed name: a number from -n / 2 to n / 2
static inline int RandomAround(int n)
{
	return (rand() >> 2) % (n + 1) - n / 2;
}

// Finds the first and the last column of each row.
void Vertex4List::CalcOffsetTable()
{
	if (s_vinfo.GetSize() < GetHeight())
		s_vinfo.SetN(max<int>(GetHeight(), s_vinfo.GetSize() * 2));
	for (int i = GetHeight() - 1; i >= 0; i--) {
		s_vinfo[i].m_left = 0x7fff;
		s_vinfo[i].m_right = -0x8000;
	}
	s_curheight = GetHeight();
	for (int j = 3; j >= 0; j--)
		WalkLine(m_points[j], m_points[j > 0 ? j - 1 : 3], CalcPixelOffset());
	if (m_fuzz > 0) {
		pfvector<int, const char *> &fuzz = s_fuzzTables[m_fuzz];
		int old = fuzz.GetSize();
		if (old < GetHeight()) {
			fuzz.SetN(s_vinfo.GetSize());
			for (int k = old; k < fuzz.GetSize(); k++) {
				int offset = RandomAround(m_fuzz);
				fuzz[k] = offset;
			}
		}
		for (int k = GetHeight() - 1; k >= 0; k--) {
			s_vinfo[k].m_left += fuzz[k];
			s_vinfo[k].m_right += fuzz[k];
		}
	}
}

inline void CalcPixelOffset::operator()(int x, int y) const
{
	if (x < Vertex4List::s_vinfo[y].m_left)
		Vertex4List::s_vinfo[y].m_left = x;
	if (x > Vertex4List::s_vinfo[y].m_right)
		Vertex4List::s_vinfo[y].m_right = x;
}

// guessed names: from the middle of a line's end to its two corners
static inline int Nearest(const double &x) { return _fround(x); }
static inline int GetSide(int d, const int &width, const double &length) { return Nearest(d * (width - 1) / length); }
static inline XTPoint<int> GetSides(int dx, int dy, const int &width, const double &length)
{
	int y = GetSide(dx, width, length);
	int x = GetSide(dy, width, length);
	return MakePoint(x, y);
}
static inline void Widen(XTPoint<int> &a, XTPoint<int> &b, int dx, int dy, const int &width, const double &length)
{
	XTPoint<int> side = GetSides(dx, dy, width, length);
	a -= side;
	b += side;
}

// guessed names: where the texture of a line begins, and the turning of a row: the port has the lowest row first
static inline const unsigned char *StartOfTexture(XTexture *texture, int width, int height, int &difference)
{
	const unsigned char *bits = texture->GetBits();
	difference = texture->GetRowBytes();
	int x = (Width(texture->GetBounds()) - width) / 2;
	int y = (Height(texture->GetBounds()) - height) / 2;
	return texture->GetRowBytes() * y + x + bits;
}
static inline void FlipRow(XTPoint<int> &p, int height) { p.y = height - p.y - 1; }

// A thick line, whose ends may have different widths: a leg, a tail or an ear.
void XDrawPort::XDrawLine(LineRenderBlock *line)
{
	line->m_fuzz = Clamp(line->m_fuzz, 0, 7);
	Vertex4List corners = Vertex4List(line->m_from, line->m_to, line->m_fuzz);
	int dy = line->m_to.y - line->m_from.y;
	int dx = line->m_from.x - line->m_to.x;
	double length = sqrt((double)(dx * dx + dy * dy)) * 2;
	XTPoint<int> side = GetSides(dx, dy, line->m_fromWidth, length);
	corners.m_points[0] -= side;
	corners.m_points[1] += side;
	side = GetSides(dx, dy, line->m_toWidth, length);
	corners.m_points[2] += side;
	corners.m_points[3] -= side;
	for (int i = 0; i < 4; i++) {
		int end = m_size.x - m_origin.x;
		XTPoint<int> &p = corners.m_points[i];
		int fuzz = line->m_fuzz;
		p.x = Clamp<int>(p.x, line->m_fuzz / 2 - m_origin.x, fuzz / 2 - fuzz + end - 1);
		p.y = Clamp<int>(p.y, -m_origin.y, m_size.y - m_origin.y - 1);
	}
	if (!corners.CalcBounds())
		return;
	if (line->m_mode != 0) {
		switch (line->m_mode) {
		case 1:
			XFill4SystemPoly(corners.m_points, line->m_color, line->m_outline);
			return;
		case 2:
			XFill4SystemPoly(corners.m_points, -1, 0xf4);
			return;
		default:
			return;
		}
	}
	corners.Normalize();
	if (line->m_texture && (corners.GetWidth() > Width(line->m_texture->GetBounds())
		|| corners.GetHeight() > Height(line->m_texture->GetBounds()))) {
		dprintf("Polygon too big for given texture");
		return;
	}
	corners.CalcOffsetTable();
	int step = GetRowBytes();
	int offset = (m_size.y - corners.GetTop() - corners.GetHeight() - m_origin.y) * step + m_origin.x + corners.GetLeft();
	unsigned char *to = GetBits() + offset;
	unsigned char color = MapColor(line->m_color);
	unsigned char left = line->m_outline >= 0 ? MapColor(line->m_outline) : color;
	unsigned char right = line->m_right >= 0 ? MapColor(line->m_right) : color;
	int rowBytes = GetRowBytes();
	Vertex4List::VertexInfo *row = &Vertex4List::s_vinfo[corners.GetHeight() - 1];
	XTexture *texture = line->m_texture;
	if (texture) {
		int difference;
		const unsigned char *from = StartOfTexture(texture, corners.GetWidth(), corners.GetHeight(), difference);
		switch (line->m_kind) {
		case 0: {
			for (int i = corners.GetHeight(); i > 0; i--, row--, to += rowBytes) {
				int count = row->m_right - row->m_left + 1;
				if (count > 2) {
					to[row->m_left] = left;
					*CopyRow(to + row->m_left + 1, from + row->m_left + 1, count - 2, *line) = right;
				} else
					FillRow(to + row->m_left, count, left);
				from += difference;
			}
			break;
		}
		case -1:
		case 1: {
			for (int i = corners.GetHeight(); i > 0; i--, row--, to += rowBytes) {
				CopyRow(to + row->m_left, from + row->m_left, row->m_right - row->m_left + 1, *line);
				from += difference;
			}
			break;
		}
		}
		line->m_texture->CloseBits();
	} else {
		switch (line->m_kind) {
		case 0: {
			for (int i = corners.GetHeight(); i > 0; i--, row--, to += rowBytes) {
				int count = row->m_right - row->m_left + 1;
				if (count > 2) {
					to[row->m_left] = left;
					FillRow(to + row->m_left + 1, count - 2, color);
					to[row->m_left + count - 1] = right;
				} else
					FillRow(to + row->m_left, count, left);
			}
			break;
		}
		case -1:
		case 1: {
			for (int i = corners.GetHeight(); i > 0; i--, row--, to += rowBytes) {
				FillRow(to + row->m_left, row->m_right - row->m_left + 1, color);
			}
			break;
		}
		}
	}
	if (line->m_kind == 1) {
		for (int i = 0; i < 4; i++) {
			corners.m_points[i] += m_origin;
			corners.m_points[i] += corners.m_place;
			FlipRow(corners.m_points[i], m_size.y);
		}
		WalkLine(corners.m_points[0], corners.m_points[3], DrawPixel(*this, left));
		WalkLine(corners.m_points[1], corners.m_points[2], DrawPixel(*this, right));
	}
	CloseBits();
}

static inline void DrawDot(unsigned char *bits, int offset, int rowBytes, unsigned char color)
{
	bits[offset] = color;
	bits[offset + 1] = color;
	bits += rowBytes;
	bits[offset] = color;
	bits[offset + 1] = color;
}

// A quarter of an ellipse as a dotted line, every fourth point 2 by 2 pixels.
void XDrawPort::XDrawCurveHack(const XTPoint<int> &from, const XTPoint<int> &to, int colorIndex)
{
	int count = 0;
	unsigned char color = MapColor(colorIndex);
	unsigned char *bits = GetBits();
	int height = Height(GetBounds());
	int rowBytes = GetRowBytes();
	int end = (height - 1) * rowBytes - 1;
	int toX = to.x;
	int fromY = from.y;
	bool toRight = from.x < toX;
	int a = toRight ? toX - from.x : from.x - toX;
	int b = fromY - to.y;
	int a2 = a * a;
	int b2 = b * b;
	int x = 0;
	int y = b;
	double d = b2 - a2 * b + a2 / 4;
	while (a2 * (y - 0.5) > b2 * (x + 1)) {
		if (d < 0)
			d += b2 * (2 * x + 3);
		else {
			d += b2 * (2 * x + 3) + a2 * (2 - 2 * y);
			y--;
		}
		x++;
		count++;
		if (count % 4 == 0) {
			int offset = (y - m_origin.y - fromY + height) * rowBytes + m_origin.x + (toRight ? toX - x : toX + x);
			if (offset >= 0 && offset < end) {
				DrawDot(bits, offset, rowBytes, color);
			}
		}
	}
	double middle = x + 0.5;
	d = b2 * middle * middle;
	d = d + a2 * (y - 1) * (y - 1) - a2 * b2;
	while (y > 0) {
		if (d < 0) {
			d += b2 * (2 * x + 2) + a2 * (3 - 2 * y);
			x++;
		} else
			d += a2 * (3 - 2 * y);
		y--;
		count++;
		if (count % 4 == 0) {
			int offset = (y - m_origin.y - fromY + height) * rowBytes + m_origin.x + (toRight ? toX - x : toX + x);
			if (offset >= 0 && offset < end) {
				DrawDot(bits, offset, rowBytes, color);
			}
		}
	}
	CloseBits();
}

XTSize<int, long> XDrawPort::GetSize() const
{
	return m_size;
}
