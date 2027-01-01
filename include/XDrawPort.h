// Where the game draws. Names, types and order of the functions and of the static data are true, fields guessed.
#ifndef XDRAWPORT_H
#define XDRAWPORT_H

#include "XStruct.h"
#include "PfVector.h"

class XTexture;
class XDrawPort;
class XMemory;
enum BrushType;
enum ESysColor;

// guessed fields, in the order of COLORREF
struct XRGBColor_tag {
	unsigned char red, green, blue;
};

// guessed fields
template <class T, class S> class XTSize {
public:
	T x, y;

	XTSize() { x = 0; y = 0; }
	XTSize(T width, T height) { x = width; y = height; }
};

struct tagBIGBITMAPHEADER {	// fields as in BITMAPINFO
	BITMAPINFOHEADER bmiHeader;
	RGBQUAD bmiColors[256];
};

class XAbstractDraw {
public:
	virtual ~XAbstractDraw() {}	// 0x000
	virtual unsigned char *GetBits() = 0;	// 0x004
	virtual void CloseBits() = 0;	// 0x008
	virtual XTRect<int, long> GetBounds()const  = 0;	// 0x00c
	virtual int GetRowBytes()const  = 0;	// 0x010
	virtual XTPoint<int> GetOrigin() const { return MakePoint(0, 0); }	// 0x014
	virtual void XFillRect(const XTRect<int, long> &, int);	// 0x018
	static HPALETTE__ *CreatePetzPalette();
	static tagBIGBITMAPHEADER theirIdealBitmap;
};

// The colour that an index stands for. Name guessed. Five files had it of their own: WDraw, XDrawPort, XStruct,
// Xflmstrp and winmenu. Its place in this header is open: nothing decides it (docs/common_header.md, section 3).
inline XRGBColor_tag GetIdealColor(int index)
{
	XRGBColor_tag color;
	color.red = XAbstractDraw::theirIdealBitmap.bmiColors[index].rgbRed;
	color.green = XAbstractDraw::theirIdealBitmap.bmiColors[index].rgbGreen;
	color.blue = XAbstractDraw::theirIdealBitmap.bmiColors[index].rgbBlue;
	return color;
}

// What circles and lines have in common: the first 28 bytes. Names of the class and of RenderMode true
// (??0RenderBlock@@QAE@W4RenderMode@@@Z, object 36), of the fields guessed.
enum RenderMode;

class RenderBlock {
public:
	RenderBlock() {}	// guessed: XDrawHackSpecular only fits if the circle sets the fields itself
	RenderBlock(RenderMode mode)
	{
		m_mode = mode;
		m_color = 0xf4;
		m_outline = 0xf4;
		m_fuzz = 0;
		m_texture = 0;
		m_textureAdd = 0;
		m_addToLowOnly = false;
	}

	int m_mode;			// 0x00  0: drawn here, 1 and 2: by Windows
	int m_color;			// 0x04
	int m_outline;			// 0x08
	int m_fuzz;			// 0x0c  0 to 7
	XTexture *m_texture;		// 0x10
	int m_textureAdd;		// 0x14
	bool m_addToLowOnly;		// 0x18
};

// What a circle looks like. 64 bytes; the names of the fields are guessed.
class CircleRenderBlock : public RenderBlock {
public:
	CircleRenderBlock()
	{
		m_mode = 0;
		m_color = 0xf4;
		m_outline = 0xf4;
		m_fuzz = 0;
		m_texture = 0;
		m_textureAdd = 0;
		m_addToLowOnly = false;
		m_type = -1;
		m_rect.SetNull();
		m_scroll = 0;
		m_angle = 0;
		m_cut = 0;
		m_clip = 0;
	}
	CircleRenderBlock(RenderMode mode) : RenderBlock(mode)	// proven by PaintBallInfo::Parse
	{
		m_type = -1;
		m_rect.SetNull();
		m_scroll = 0;
		m_angle = 0;
		m_cut = 0;
		m_clip = 0;
	}

	int m_type;			// 0x1c  above 0: width of the outline and 1
	XTRect<int, long> m_rect;	// 0x20
	XTPoint<int> *m_scroll;		// 0x30  in 1/128 of the size
	int m_angle;			// 0x34
	int m_cut;			// 0x38  rows and 1
	const CircleRenderBlock *m_clip;	// 0x3c  draw only inside this one
};

// The names of the fields are guessed.
class WhiskerRenderBlock {
public:
	int m_index;			// 0x00  every sixth one trembles
	XTPoint<int> m_from;		// 0x04
	XTPoint<int> m_to;		// 0x0c
	int m_color;			// 0x14
};

// 60 bytes; the names of the fields are guessed.
class LineRenderBlock : public RenderBlock {	// m_outline: colour of the left edge
public:
	LineRenderBlock(RenderMode mode) : RenderBlock(mode) {}	// proven call, by XBallz::DoDrawLine

	XTPoint<int> m_from;		// 0x1c
	XTPoint<int> m_to;		// 0x24
	int m_fromWidth;		// 0x2c
	int m_toWidth;			// 0x30
	int m_right;			// 0x34
	int m_kind;			// 0x38
};

class XDrawPort : public XAbstractDraw {
public:
	virtual void SetOrigin(XTPoint<int> origin) { m_origin = origin; }	// 0x020
	virtual void SetOrigin(int x, int y)	// 0x01c
	{
		m_origin.x = x;
		m_origin.y = y;
	}
	virtual unsigned char *GetHiColorBits() { return m_hiColorBits; }	// 0x024
	void NewPlatformPort();
	static void NilPlatformDrawPortGlobals();
	void DeletePlatformPort();
	void InitPlatformPort(bool, bool, bool);
	static int XRGBToIndex(const XRGBColor_tag &);
	static void CreateVGAITable();
	static void CreatePalette();
	static void ReCreatePalette();
	void InitPlatformScreenPort();
	static bool OpenScreenDrawPort();
	static bool CloseScreenDrawPort();
	void Copy8BitToHiColorWithTransparency(const XTRect<int, long> &);
	void XCopyBitsTransparent(XDrawPort *, const XTRect<int, long> *, const XTRect<int, long> *, int);
	void XCopyBits(XDrawPort *, const XTRect<int, long> *, const XTRect<int, long> *, BrushType);
	void XFrameRect(const XTRect<int, long> *, int);
	void XFrameRect(const XTRect<int, long> *, int, int);
	void XFrameRect(const XTRect<int, long> *, unsigned long);
	void XFillRect(const XTRect<int, long> *, unsigned long);
	virtual void XFillRect(const XTRect<int, long> &, int);
	void XFillPoly(HRGN__ *, int);
	void XFill4SystemPoly(const XTPoint<int> *const, int, int);
	void XFillSystemCircle(const XTRect<int, long> *, int, int);
	static int MyGetDIBits(HDC__ *, HBITMAP__ *, unsigned int, unsigned int, void *, tagBITMAPINFO *, unsigned int);
	static HFONT__ *GetHFont(long, int);
	int CutTextToLength(HDC__ *, HFONT__ * *, long, char *, int);
	void XDrawText(char *, XTRect<int, long> *, int, int, long, int, int);
	XTRect<int, long> GetTextRect(const char *, long, int);
	int GetSysColorIndex(ESysColor);
	static void *MakePictureFromRect(const XTRect<int, long> &);
	void *MakePictureFromBuffer(const XTRect<int, long> &);
	void XLineTo(const XTPoint<int> *, const XTPoint<int> *, int);
	void XFillRectBRUSH(const XTRect<int, long> *, HBRUSH__ *);
	void XPolygon(const XTRect<int, long> *, int, unsigned long, tagPOINT * *, int, int, int, int);
	static void NilDrawPortGlobals();
	XDrawPort();
	virtual ~XDrawPort();
	void XInitPort(const XTRect<int, long> *, int, bool, bool, bool);
	void XInitScreenPort();
	unsigned const char *_initTextureDrawing(const CircleRenderBlock &, int, long &) const;
	void _initCircleTable();
	static void _initStaticCircleTables();
	void _initCircleLookup();
	static void _initStaticCircleLookup();
	static void CreateITable();
	void XRemapColor(int, int);
	void XRestoreColors();
	static int XRGBToRampIndex(const XRGBColor_tag &);
	void XFillPixel(const XTPoint<int> *, int, int);
	bool XFillRotatedCircle(const CircleRenderBlock *);
	long _calcInitOffset(const CircleRenderBlock &circle, int size) const
	{
		int rowBytes = GetRowBytes();
		return (m_size.y - circle.m_rect.top - m_origin.y - size) * rowBytes + circle.m_rect.left + m_origin.x;
	}
	void XFillNormalCircle(const CircleRenderBlock *);
	void XFillEmbossCircle(const CircleRenderBlock *);
	void XFillOutlineCircle(const CircleRenderBlock *);
	const short *getOffsetTable(int fuzz, int size) const
	{
		return &m_offsets.m_data[fuzz].m_data[(size - 1) * size / 2];
	}
	bool XDrawClipCircle(const CircleRenderBlock &);
	void XDrawHackSpecular(const CircleRenderBlock &);
	bool XFillCircleEx(CircleRenderBlock *);
	void XDrawLine(const XTPoint<int> &, const XTPoint<int> &, int, int);
	void XDrawLine(const XTPoint<int> &, const XTPoint<int> &, int);
	void XDrawWhiskerLine(const WhiskerRenderBlock &);
	void XDrawLine(LineRenderBlock *);
	void XDrawCurveHack(const XTPoint<int> &, const XTPoint<int> &, int);
	XTSize<int, long> GetSize() const;
	virtual XTPoint<int> GetOrigin() const { return m_origin; }
	virtual XTRect<int, long> GetBounds() const { return MakeRect(0, 0, m_size.x, m_size.y); }
	virtual int GetRowBytes() const { return m_rowBytes; }
	virtual unsigned char *GetBits() { return m_bits; }
	virtual void CloseBits() {}
	static long ColorDistance(int, int);	// inline
	static bool theirNoInvertStretchBlt;
	static tagBIGBITMAPHEADER theirIdealBitmapCopy;
	static HPALETTE__ *theirPalette;
	static HPALETTE__ *theirOldPalette;
	static HDC__ *theirScreenDC;
	static HDC__ *theirSrcWinGDC;
	static HDC__ *theirDstWinGDC;
	static pfarray<pfvector<char, const char *>, 8> sCircleDeltaOffsetMemory;
	static pfarray<unsigned char, 256> sColorIndexTranslateTable;
	static XDrawPort *theirScreenDrawPort;
	static pfvector<unsigned char, const char *> s_ITableRamp;
	static pfarray<unsigned char, 8385> sCircleWidthMemory;
	static unsigned char *sITable;
	static XMemory *sITableMemory;
	static bool sStaticCirclesInited;

	// guessed names from here on
	static unsigned char MapColor(int color)
	{
		if (color == 0xff)
			color = 0xf4;
		else if (color == 0)
			color = 0xf5;
		else if (color == 8)
			color = 7;
		else if (color == 9)
			color = 0xf8;
		return sColorIndexTranslateTable[color];
	}

	// Two levels like these must exist: with them, and with none of the others tried, _calcInitOffset and
	// getOffsetTable are put in place or called as in the exe, in all six functions (docs/compiler_habits.md).
	unsigned char *GetRow(const CircleRenderBlock &circle, int size) { return GetBits() + _calcInitOffset(circle, size); }
	void InitCircle(const CircleRenderBlock &circle, int size, unsigned char *&row,
		const unsigned char *&width, const short *&offset)
	{
		row = GetRow(circle, size);
		width = sCircleWidthMemory.m_data + (size - 1) * size / 2;
		offset = getOffsetTable(circle.m_fuzz, size);
	}

	bool m_isScreen;		// 0x04
	int m_depth;			// 0x08  bits per pixel
	XTPoint<int> m_origin;		// 0x0c
	XTSize<int, long> m_size;	// 0x14
	int m_rowBytes;			// 0x1c
	int m_byteCount;		// 0x20
	bool m_isPlain;			// 0x24
	XMemory *m_savedColors;		// 0x28  the picture before XRemapColor
	pfarray<pfvector<short, const char *>, 8> m_offsets;	// 0x2c  from row to row of a circle, for each fuzz
	XTSize<int, long> m_bitmapSize;	// 0x8c
	unsigned char *m_bits;		// 0x94
	unsigned char *m_hiColorBits;	// 0x98
	HBITMAP m_bitmap;		// 0x9c
	HBITMAP m_hiColorBitmap;	// 0xa0
	int m_a4;			// 0xa4
	int m_a8;			// 0xa8
};

#endif
