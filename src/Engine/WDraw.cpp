// The part of XDrawPort that is made of Windows: bitmaps, palette, copying to the screen, rectangles, text.
#include "PetzCommon.h"
#include <windowsx.h>
#include "XDrawPort.h"
#include "ShlGlobals.h"

HPALETTE XDrawPort::theirPalette = 0;
HPALETTE XDrawPort::theirOldPalette = 0;
HDC XDrawPort::theirScreenDC = 0;
HDC XDrawPort::theirSrcWinGDC = 0;
HDC XDrawPort::theirDstWinGDC = 0;
tagBIGBITMAPHEADER XDrawPort::theirIdealBitmapCopy;
bool XDrawPort::theirNoInvertStretchBlt;

static unsigned char *theVGAITable;		// for each colour of the palette the nearest of the 20 that Windows has
static void *theHiColorTranslationTable;	// for each colour of the palette its value as the screen has it

static const int c_WindowsSysColorTable[] = {
	COLOR_ACTIVEBORDER, COLOR_ACTIVECAPTION, COLOR_APPWORKSPACE, COLOR_BACKGROUND, COLOR_BTNFACE, COLOR_BTNHIGHLIGHT,
	COLOR_BTNSHADOW, COLOR_BTNTEXT, COLOR_CAPTIONTEXT, COLOR_GRAYTEXT, COLOR_HIGHLIGHT, COLOR_HIGHLIGHTTEXT,
	COLOR_INACTIVEBORDER, COLOR_INACTIVECAPTION, COLOR_INACTIVECAPTIONTEXT, COLOR_MENU, COLOR_MENUTEXT, COLOR_SCROLLBAR,
	COLOR_WINDOW, COLOR_WINDOWFRAME, COLOR_WINDOWTEXT
};

// The names of these functions are guessed.
static inline WORD Make16Bit(unsigned char red, unsigned char green, unsigned char blue)
{
	return (red & 0xf8) << 7 | (green & 0xf8) << 2 | blue >> 3;
}
static inline int Pad4(int n) { return (n + 3) & ~3; }

static inline XRGBColor_tag IdealColor(int index)
{
	XRGBColor_tag color;
	color.red = XAbstractDraw::theirIdealBitmap.bmiColors[index].rgbRed;
	color.green = XAbstractDraw::theirIdealBitmap.bmiColors[index].rgbGreen;
	color.blue = XAbstractDraw::theirIdealBitmap.bmiColors[index].rgbBlue;
	return color;
}

// as Windows wants it: with a palette the nearest colour of it
static inline COLORREF ScreenColor(int red, int green, int blue)
{
	return g_ShlGlobals->m_screenDepth > 8 ? RGB(red, green, blue) : PALETTERGB(red, green, blue);
}

static inline void MoveToOrigin(XTRect<int, long> &r, const XDrawPort &port) { r += port.m_origin; }

// one side of a rectangle that lies outside, and the same side of the other rectangle with it
static inline void ClipLow(int &side, int &other)
{
	if (side < 0) {
		other -= side;
		side = 0;
	}
}
static inline void ClipHigh(int &side, int &other, const long &size)
{
	if (side > size) {
		other += size - side;
		side = size;
	}
}

static inline bool IsEmpty(const XTRect<int, long> &r) { return r.left >= r.right || r.top >= r.bottom; }

// the pixels are stored from below
static inline unsigned char *GetPixels(const XDrawPort *port, int x, int y)
{
	return port->m_bits + (port->m_size.y - y) * port->m_rowBytes + x;
}

static inline int Distance(int r, int g, int b, const XRGBColor_tag &c) { return (r - c.red) * (r - c.red) + (g - c.green) * (g - c.green) + (b - c.blue) * (b - c.blue); }
static inline void SafeDeleteObject(HGDIOBJ object)
{
	if (object)
		DeleteObject(object);
}

static inline void SetPortSize(XDrawPort *port, int width, int height)
{
	port->m_size = XTSize<int, long>(width, height);
	port->m_rowBytes = (port->m_size.x + 3) & ~3;
	port->m_byteCount = port->m_rowBytes * port->m_size.y;
}

void XDrawPort::NewPlatformPort()
{
	m_bitmap = 0;
	m_hiColorBitmap = 0;
	m_bits = 0;
	m_hiColorBits = 0;
	m_a4 = 0;
	m_isPlain = false;
}

void XDrawPort::NilPlatformDrawPortGlobals()
{
	theirOldPalette = 0;
	theirPalette = 0;
	theirScreenDC = 0;
	theirSrcWinGDC = theirDstWinGDC = 0;
}

void XDrawPort::DeletePlatformPort()
{
	if (m_isScreen) {
		if (theVGAITable) {
			GlobalFreePtr(theVGAITable);
			theVGAITable = 0;
		}
		if (theirPalette) {
			DeleteObject(theirPalette);
			theirPalette = 0;
		}
		if (theirSrcWinGDC) {
			DeleteDC(theirSrcWinGDC);
			theirSrcWinGDC = 0;
		}
		if (theirDstWinGDC) {
			DeleteDC(theirDstWinGDC);
			theirDstWinGDC = 0;
		}
		if (theHiColorTranslationTable) {
			delete theHiColorTranslationTable;
			theHiColorTranslationTable = 0;
		}
	} else {
		if (m_hiColorBitmap && m_hiColorBitmap != m_bitmap)
			DeleteObject(m_hiColorBitmap);
		if (m_bitmap)
			DeleteObject(m_bitmap);
		m_bitmap = 0;
		m_hiColorBitmap = 0;
	}
}

void XDrawPort::InitPlatformPort(bool, bool plain, bool hiColor)
{
	m_bitmapSize = m_size;
	m_isPlain = plain;
	theirIdealBitmap.bmiHeader.biHeight = m_bitmapSize.y;
	theirIdealBitmap.bmiHeader.biWidth = m_bitmapSize.x;
	theirIdealBitmap.bmiHeader.biBitCount = (WORD)m_depth;
	if (m_isPlain || g_ShlGlobals->m_screenDepth != 8) {
		m_bitmap = CreateDIBSection(theirSrcWinGDC, (BITMAPINFO *)&theirIdealBitmap, DIB_RGB_COLORS, (void **)&m_bits, 0, 0);
		if (!m_bitmap) {
			GetLastError();
#line 151
			SafeStringCopy(XApex::theirErrorParamString1, "CreateDIBSection", 0x3ff); PETZ_THROW(2);
		}
		if (hiColor && g_ShlGlobals->m_screenDepth != m_depth) {
			theirIdealBitmap.bmiHeader.biBitCount = (WORD)g_ShlGlobals->m_screenDepth;
			m_hiColorBitmap = CreateDIBSection(theirSrcWinGDC, (BITMAPINFO *)&theirIdealBitmap, DIB_RGB_COLORS, (void **)&m_hiColorBits, 0, 0);
			if (!m_hiColorBitmap) {
#line 171
				SafeStringCopy(XApex::theirErrorParamString1, "CreateDIBSection (Hi Color)", 0x3ff); PETZ_THROW(2);
			}
		} else if (m_depth > 8)
			m_hiColorBitmap = m_bitmap;
	} else {
		int height = m_bitmapSize.y, width = m_bitmapSize.x;
		m_bitmap = CreateCompatibleBitmap(theirScreenDC, width, height);
		m_bits = 0;
		m_hiColorBitmap = 0;
		if (!m_bitmap) {
#line 193
			SafeStringCopy(XApex::theirErrorParamString1, "CreateCompatibleBitmap", 0x3ff); PETZ_THROW(2);
		}
	}
	m_rowBytes = theirIdealBitmap.bmiHeader.biWidth;
	m_rowBytes = (m_rowBytes + 3) & ~3;
}

int XDrawPort::XRGBToIndex(const XRGBColor_tag &color)
{
	return sITable[(color.blue & 0xf0) << 4 | color.green & 0xf0 | color.red >> 4];
}

void XDrawPort::CreateVGAITable()
{
	XRGBColor_tag colors[20] = {
		{ 0, 0, 0 }, { 128, 0, 0 }, { 0, 128, 0 }, { 128, 128, 0 }, { 0, 0, 128 }, { 128, 0, 128 }, { 0, 128, 128 }, { 192, 192, 192 },
		{ theirIdealBitmap.bmiColors[8].rgbRed, theirIdealBitmap.bmiColors[8].rgbGreen, theirIdealBitmap.bmiColors[8].rgbBlue },
		{ theirIdealBitmap.bmiColors[9].rgbRed, theirIdealBitmap.bmiColors[9].rgbGreen, theirIdealBitmap.bmiColors[9].rgbBlue },
		{ theirIdealBitmap.bmiColors[10].rgbRed, theirIdealBitmap.bmiColors[10].rgbGreen, theirIdealBitmap.bmiColors[10].rgbBlue },
		{ theirIdealBitmap.bmiColors[11].rgbRed, theirIdealBitmap.bmiColors[11].rgbGreen, theirIdealBitmap.bmiColors[11].rgbBlue },
		{ 128, 128, 128 }, { 255, 0, 0 }, { 0, 255, 0 }, { 255, 255, 0 }, { 0, 0, 255 }, { 255, 0, 255 }, { 0, 255, 255 }, { 255, 255, 255 }
	};
	unsigned char indices[20] = { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 246, 247, 248, 249, 250, 251, 252, 253, 254, 255 };
	if (theVGAITable)
		GlobalFreePtr(theVGAITable);
	theVGAITable = 0;
	theVGAITable = (unsigned char *)GlobalAllocPtr(GMEM_DDESHARE | GMEM_MOVEABLE, 256);
	PALETTEENTRY system[256];
	memset(system, 0, sizeof(system));
	GetSystemPaletteEntries(theirScreenDC, 0, 256, system);
	for (int i = 0; i < 256; i++) {
		int green = theirIdealBitmap.bmiColors[i].rgbGreen;
		int red = theirIdealBitmap.bmiColors[i].rgbRed;
		int blue = theirIdealBitmap.bmiColors[i].rgbBlue;
		int best = -1;
		int least = 0x30000;
		for (int j = 0; j < 20; j++) {
			int distance = Distance(red, green, blue, colors[j]);
			if (distance < least) {
				least = distance;
				best = j;
			}
		}
		theVGAITable[i] = indices[best];
	}
}

void XDrawPort::CreatePalette()
{
	if (!theirPalette)
		theirPalette = CreatePetzPalette();
}

void XDrawPort::ReCreatePalette()
{
	if (theirPalette) {
		DeleteObject(theirPalette);
		theirPalette = 0;
	}
	theirPalette = CreatePetzPalette();
}

void XDrawPort::InitPlatformScreenPort()
{
	CreatePalette();
	theirNoInvertStretchBlt = false;
	theirSrcWinGDC = CreateCompatibleDC(theirScreenDC);
	if (!theirSrcWinGDC) {
#line 350
		SafeStringCopy(XApex::theirErrorParamString1, "WinGCreateDC", 0x3ff); PETZ_THROW(2);
	}
	theirDstWinGDC = CreateCompatibleDC(theirScreenDC);
	if (!theirDstWinGDC) {
#line 353
		SafeStringCopy(XApex::theirErrorParamString1, "WinGCreateDC", 0x3ff); PETZ_THROW(2);
	}
	HDC dc = GetDC(g_ShlGlobals->m_window);
	if (!dc) {
#line 357
		SafeStringCopy(XApex::theirErrorParamString1, "GetDC", 0x3ff); PETZ_THROW(2);
	}
	m_depth = GetDeviceCaps(dc, BITSPIXEL);
	dprintf("BITSPIXES = %d, PLANES = %d", GetDeviceCaps(dc, BITSPIXEL), GetDeviceCaps(dc, PLANES));
	SetPortSize(this, Width(g_ShlGlobals->m_screen), Height(g_ShlGlobals->m_screen));
	theirIdealBitmap.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
	theirIdealBitmap.bmiHeader.biClrUsed = 0;
	theirIdealBitmap.bmiHeader.biPlanes = 1;
	theirIdealBitmap.bmiHeader.biBitCount = 8;
	theirIdealBitmap.bmiHeader.biCompression = BI_RGB;
	CreateITable();
	if (m_depth > 8) {
		switch (m_depth) {
		case 24:
		case 32: {
			theHiColorTranslationTable = new DWORD[256];
			for (int i = 0; i < 256; i++) {
				RGBQUAD color = theirIdealBitmap.bmiColors[i];
				((DWORD *)theHiColorTranslationTable)[i] = RGB(color.rgbBlue, color.rgbGreen, color.rgbRed);
			}
			break;
		}
		case 16: {
			theHiColorTranslationTable = new WORD[256];
			for (int i = 0; i < 256; i++) {
				RGBQUAD color = theirIdealBitmap.bmiColors[i];
				((WORD *)theHiColorTranslationTable)[i] = Make16Bit(color.rgbRed, color.rgbGreen, color.rgbBlue);
			}
			break;
		}
		}
	}
	ReleaseDC(g_ShlGlobals->m_window, dc);
}

// true if it did not work
bool XDrawPort::OpenScreenDrawPort()
{
	if (!IsWindow(g_ShlGlobals->m_window)) {
		dprintf("####Error:  OpenScreenDrawPort failed; g_ShlGlobals->mHwndCurrent is invalid");
		theirScreenDC = 0;
		return true;
	}
	if (theirScreenDC) {
		dprintf("####Error:  Opening already opened screen DC");
		return true;
	}
	theirScreenDC = GetDC(g_ShlGlobals->m_window);
	if (!theirScreenDC)
		return true;
	if (theirScreenDrawPort)
		theirScreenDrawPort->m_origin = g_ShlGlobals->m_2bc;
	HWND window = g_ShlGlobals->m_window;
	if (GetForegroundWindow() == window || g_ShlGlobals->m_6dd || g_ShlGlobals->m_screenDepth != 8) {
		if (theirPalette && !IsIconic(window)) {
			theirOldPalette = SelectPalette(theirScreenDC, theirPalette, FALSE);
			RealizePalette(theirScreenDC);
		}
	}
	return false;
}

// true if it did not work
bool XDrawPort::CloseScreenDrawPort()
{
	if (!theirScreenDC) {
		if (g_ShlGlobals->m_shellMode != 3)
			dprintf("###ERROR:  Closing already closed screen DC");
		return true;
	}
	if (theirOldPalette)
		SelectPalette(theirScreenDC, theirOldPalette, FALSE);
	theirOldPalette = 0;
	ReleaseDC(g_ShlGlobals->m_window, theirScreenDC);
	theirScreenDC = 0;
	return false;
}

// Colour 253 is the transparent one.
void XDrawPort::Copy8BitToHiColorWithTransparency(const XTRect<int, long> &place)
{
	int offset = (m_size.y - place.bottom) * m_rowBytes + place.left;
	int skip = m_rowBytes - Width(place);
	unsigned char *from = m_bits + offset;
	switch (g_ShlGlobals->m_screenDepth) {
	case 32: {
		DWORD *to = (DWORD *)m_hiColorBits + offset;
		for (int y = Height(place); y > 0; y--) {
			for (int x = Width(place); x > 0; x--) {
				if (*from != 253)
					*to = ((DWORD *)theHiColorTranslationTable)[*from];
				to++;
				from++;
			}
			from += skip;
			to += skip;
		}
		break;
	}
	case 24: {
		unsigned char *to = m_hiColorBits + offset * 3;
		for (int y = Height(place); y > 0; y--) {
			for (int x = Width(place); x > 0; x--) {
				if (*from != 253) {
					unsigned char *color = (unsigned char *)&((DWORD *)theHiColorTranslationTable)[*from];
					to[0] = color[0];
					to[1] = color[1];
					to[2] = color[2];
				}
				from++;
				to += 3;
			}
			from += skip;
			to += skip * 3;
		}
		break;
	}
	case 16: {
		WORD *to = (WORD *)m_hiColorBits + offset;
		for (int y = Height(place); y > 0; y--) {
			for (int x = Width(place); x > 0; x--) {
				if (*from != 253)
					*to = ((WORD *)theHiColorTranslationTable)[*from];
				to++;
				from++;
			}
			from += skip;
			to += skip;
		}
		break;
	}
	}
}

// The last parameter is not used: 253 is what is left out.
void XDrawPort::XCopyBitsTransparent(XDrawPort *port, const XTRect<int, long> *from, const XTRect<int, long> *to, int)
{
	XTRect<int, long> source = *from;
	XTRect<int, long> target = *to;
	MoveToOrigin(source, *this);
	MoveToOrigin(target, *port);
	ClipLow(source.left, target.left);
	ClipLow(source.top, target.top);
	ClipHigh(source.right, target.right, m_size.x);
	ClipHigh(source.bottom, target.bottom, m_size.y);
	ClipLow(target.left, source.left);
	ClipLow(target.top, source.top);
	ClipHigh(target.right, source.right, port->m_size.x);
	ClipHigh(target.bottom, source.bottom, port->m_size.y);
	if (IsEmpty(source) || IsEmpty(target))
		return;
	int sourceSkip = m_rowBytes - Width(source);
	int targetSkip = port->m_rowBytes - Width(target);
	unsigned char *s = GetPixels(this, source.left, source.bottom);
	unsigned char *t = GetPixels(port, target.left, target.bottom);
	for (int y = Height(source); y; y--, s += sourceSkip, t += targetSkip)
		for (int x = Width(source); x; x--, s++, t++)
			if (*s != 253)
				*t = *s;
}

void XDrawPort::XCopyBits(XDrawPort *port, const XTRect<int, long> *from, const XTRect<int, long> *to, BrushType brush)
{
	DWORD how = SRCCOPY;
	HGDIOBJ oldSource, oldTarget;
	XTRect<int, long> source = *from;
	XTRect<int, long> target = *to;
	switch (brush) {
	case 0:
		how = SRCCOPY;
		break;
	case 1:
		how = SRCPAINT;
		break;
	}
	MoveToOrigin(source, *this);
	MoveToOrigin(target, *port);
	ClipLow(source.left, target.left);
	ClipLow(source.top, target.top);
	ClipHigh(source.right, target.right, m_size.x);
	ClipHigh(source.bottom, target.bottom, m_size.y);
	ClipLow(target.left, source.left);
	ClipLow(target.top, source.top);
	ClipHigh(target.right, source.right, port->m_size.x);
	ClipHigh(target.bottom, source.bottom, port->m_size.y);
	if (IsEmpty(source) || IsEmpty(target))
		return;
	if (!m_isScreen && !port->m_isScreen) {
		if (port == this) {
			oldTarget = SelectObject(theirDstWinGDC, m_bitmap);
			StretchBlt(theirDstWinGDC, target.left, target.top, Width(target), Height(target), theirDstWinGDC, source.left, source.top, Width(source), Height(source), how);
			SelectObject(theirDstWinGDC, oldTarget);
		} else if (m_hiColorBitmap && port->m_hiColorBitmap && m_a8 && port->m_a8) {
			XTRect<int, long> r = target;
			HBRUSH empty = CreateSolidBrush(RGB(theirIdealBitmap.bmiColors[253].rgbRed, theirIdealBitmap.bmiColors[253].rgbGreen, theirIdealBitmap.bmiColors[253].rgbBlue));
			oldTarget = SelectObject(theirDstWinGDC, port->m_bitmap);
			FillRect(theirDstWinGDC, (RECT *)&r, empty);
			DeleteObject(empty);
			SelectObject(theirDstWinGDC, oldTarget);
			oldSource = SelectObject(theirSrcWinGDC, m_hiColorBitmap);
			oldTarget = SelectObject(theirDstWinGDC, port->m_hiColorBitmap);
			StretchBlt(theirDstWinGDC, target.left, target.top, Width(target), Height(target), theirSrcWinGDC, source.left, source.top, Width(source), Height(source), how);
			SelectObject(theirDstWinGDC, oldTarget);
			SelectObject(theirSrcWinGDC, oldSource);
			port->m_a4++;
		} else {
			oldSource = SelectObject(theirSrcWinGDC, m_bitmap);
			oldTarget = SelectObject(theirDstWinGDC, port->m_bitmap);
			StretchBlt(theirDstWinGDC, target.left, target.top, Width(target), Height(target), theirSrcWinGDC, source.left, source.top, Width(source), Height(source), how);
			SelectObject(theirDstWinGDC, oldTarget);
			SelectObject(theirSrcWinGDC, oldSource);
		}
	} else if (m_isScreen && port->m_isScreen)
		StretchBlt(theirScreenDC, target.left, target.top, Width(target), Height(target), theirScreenDC, source.left, source.top, Width(source), Height(source), how);
	else if (port->m_isScreen) {
		if (m_hiColorBitmap && m_a8 && m_a4) {
			Copy8BitToHiColorWithTransparency(source);
			oldSource = SelectObject(theirSrcWinGDC, m_bitmap);
			oldTarget = SelectObject(theirDstWinGDC, m_hiColorBitmap);
			StretchBlt(theirScreenDC, target.left, target.top, Width(target), Height(target), theirDstWinGDC, source.left, source.top, Width(source), Height(source), SRCCOPY);
			SelectObject(theirDstWinGDC, oldTarget);
			SelectObject(theirSrcWinGDC, oldSource);
		} else {
			oldSource = SelectObject(theirSrcWinGDC, m_bitmap);
			StretchBlt(theirScreenDC, target.left, target.top, Width(target), Height(target), theirSrcWinGDC, source.left, source.top, Width(source), Height(source), SRCCOPY);
			SelectObject(theirSrcWinGDC, oldSource);
		}
	} else {
		if (port->m_hiColorBitmap && port->m_a8) {
			XTRect<int, long> r = target;
			HBRUSH empty = CreateSolidBrush(RGB(theirIdealBitmap.bmiColors[253].rgbRed, theirIdealBitmap.bmiColors[253].rgbGreen, theirIdealBitmap.bmiColors[253].rgbBlue));
			oldTarget = SelectObject(theirDstWinGDC, port->m_bitmap);
			FillRect(theirDstWinGDC, (RECT *)&r, empty);
			DeleteObject(empty);
			SelectObject(theirDstWinGDC, oldTarget);
			oldSource = SelectObject(theirSrcWinGDC, port->m_hiColorBitmap);
		} else
			oldSource = SelectObject(theirSrcWinGDC, port->m_bitmap);
		HDC screen = GetDC(0);
		StretchBlt(theirSrcWinGDC, target.left, target.top, Width(target), Height(target), screen, source.left, source.top, Width(source), Height(source), SRCCOPY);
		ReleaseDC(0, screen);
		SelectObject(theirSrcWinGDC, oldSource);
	}
}

void XDrawPort::XFrameRect(const XTRect<int, long> *place, int color)
{
	XRGBColor_tag c = IdealColor(color);
	if (m_isScreen) {
		HBRUSH brush = CreateSolidBrush(RGB(c.red, c.green, c.blue));
		RECT r = { place->left, place->top, place->right, place->bottom };
		OffsetRect(&r, m_origin.x, m_origin.y);
		FrameRect(theirScreenDC, &r, brush);
		DeleteObject(brush);
	} else {
		HGDIOBJ oldBitmap = SelectObject(theirDstWinGDC, m_bitmap);
		HBRUSH brush = CreateSolidBrush(RGB(c.red, c.green, c.blue));
		RECT r = { place->left, place->top, place->right, place->bottom };
		OffsetRect(&r, m_origin.x, m_origin.y);
		FrameRect(theirDstWinGDC, &r, brush);
		DeleteObject(brush);
		SelectObject(theirDstWinGDC, oldBitmap);
	}
}

void XDrawPort::XFrameRect(const XTRect<int, long> *place, int color, int width)
{
	XRGBColor_tag c = IdealColor(color);
	HPEN pen = CreatePen(PS_SOLID, width, ScreenColor(c.red, c.green, c.blue));
	if (!pen) {
#line 855
		SafeStringCopy(XApex::theirErrorParamString1, "CreatePen", 0x3ff); PETZ_THROW(2);
	}
	if (m_isScreen) {
		HGDIOBJ oldBrush = SelectObject(theirScreenDC, GetStockObject(HOLLOW_BRUSH));
		HGDIOBJ oldPen = SelectObject(theirScreenDC, pen);
		Rectangle(theirScreenDC, place->left + m_origin.x + 1, place->top + m_origin.y + 1,
			place->right - width + m_origin.x + 2, place->bottom - width + m_origin.y + 2);
		SelectObject(theirScreenDC, oldPen);
		SelectObject(theirScreenDC, oldBrush);
	} else {
		HGDIOBJ oldBitmap = SelectObject(theirDstWinGDC, m_bitmap);
		HGDIOBJ oldBrush = SelectObject(theirDstWinGDC, GetStockObject(HOLLOW_BRUSH));
		HGDIOBJ oldPen = SelectObject(theirDstWinGDC, pen);
		Rectangle(theirDstWinGDC, place->left + width / 2 + m_origin.x, place->top + width / 2 + m_origin.y,
			place->right - width / 2 + m_origin.x + 1, place->bottom - width / 2 + m_origin.y + 1);
		SelectObject(theirDstWinGDC, oldPen);
		SelectObject(theirDstWinGDC, oldBrush);
		SelectObject(theirDstWinGDC, oldBitmap);
	}
	DeleteObject(pen);
}

void XDrawPort::XFrameRect(const XTRect<int, long> *place, unsigned long color)
{
	if (m_isScreen) {
		HBRUSH brush = CreateSolidBrush(color);
		RECT r = { place->left, place->top, place->right, place->bottom };
		OffsetRect(&r, m_origin.x, m_origin.y);
		FrameRect(theirScreenDC, &r, brush);
		DeleteObject(brush);
	} else {
		HGDIOBJ oldBitmap = SelectObject(theirDstWinGDC, m_bitmap);
		HBRUSH brush = CreateSolidBrush(color);
		RECT r = { place->left, place->top, place->right, place->bottom };
		OffsetRect(&r, m_origin.x, m_origin.y);
		FrameRect(theirDstWinGDC, &r, brush);
		DeleteObject(brush);
		SelectObject(theirDstWinGDC, oldBitmap);
	}
}

void XDrawPort::XFillRect(const XTRect<int, long> *place, unsigned long color)
{
	HBRUSH brush = CreateSolidBrush(color);
	if (!brush) {
#line 938
		SafeStringCopy(XApex::theirErrorParamString1, "CreateSolidBrush", 0x3ff); PETZ_THROW(2);
	}
	if (m_isScreen) {
		HGDIOBJ oldBrush = SelectObject(theirScreenDC, brush);
		HGDIOBJ oldPen = SelectObject(theirScreenDC, GetStockObject(NULL_PEN));
		Rectangle(theirScreenDC, place->left + m_origin.x, place->top + m_origin.y, place->right + m_origin.x + 1, place->bottom + m_origin.y + 1);
		SelectObject(theirScreenDC, oldPen);
		SelectObject(theirScreenDC, oldBrush);
	} else {
		HGDIOBJ oldBitmap = SelectObject(theirDstWinGDC, m_bitmap);
		HGDIOBJ oldBrush = SelectObject(theirDstWinGDC, brush);
		HGDIOBJ oldPen = SelectObject(theirDstWinGDC, GetStockObject(NULL_PEN));
		Rectangle(theirDstWinGDC, place->left + m_origin.x, place->top + m_origin.y, place->right + m_origin.x + 1, place->bottom + m_origin.y + 1);
		SelectObject(theirDstWinGDC, oldPen);
		SelectObject(theirDstWinGDC, oldBrush);
		SelectObject(theirDstWinGDC, oldBitmap);
	}
	DeleteObject(brush);
}

void XDrawPort::XFillRect(const XTRect<int, long> &place, int color)
{
	XRGBColor_tag c = IdealColor(color);
	HBRUSH brush = CreateSolidBrush(ScreenColor(c.red, c.green, c.blue));
	if (!brush) {
#line 984
		SafeStringCopy(XApex::theirErrorParamString1, "CreateSolidBrush", 0x3ff); PETZ_THROW(2);
	}
	if (m_isScreen) {
		HGDIOBJ oldBrush = SelectObject(theirScreenDC, brush);
		HGDIOBJ oldPen = SelectObject(theirScreenDC, GetStockObject(NULL_PEN));
		Rectangle(theirScreenDC, place.left + m_origin.x, place.top + m_origin.y, place.right + m_origin.x + 1, place.bottom + m_origin.y + 1);
		SelectObject(theirScreenDC, oldPen);
		SelectObject(theirScreenDC, oldBrush);
	} else {
		HGDIOBJ oldBitmap = SelectObject(theirDstWinGDC, m_bitmap);
		HGDIOBJ oldBrush = SelectObject(theirDstWinGDC, brush);
		HGDIOBJ oldPen = SelectObject(theirDstWinGDC, GetStockObject(NULL_PEN));
		Rectangle(theirDstWinGDC, place.left + m_origin.x, place.top + m_origin.y, place.right + m_origin.x + 1, place.bottom + m_origin.y + 1);
		SelectObject(theirDstWinGDC, oldPen);
		SelectObject(theirDstWinGDC, oldBrush);
		SelectObject(theirDstWinGDC, oldBitmap);
		if (m_hiColorBitmap && m_a8) {
			oldBitmap = SelectObject(theirDstWinGDC, m_hiColorBitmap);
			oldBrush = SelectObject(theirDstWinGDC, brush);
			oldPen = SelectObject(theirDstWinGDC, GetStockObject(NULL_PEN));
			Rectangle(theirDstWinGDC, place.left + m_origin.x, place.top + m_origin.y, place.right + m_origin.x + 1, place.bottom + m_origin.y + 1);
			SelectObject(theirDstWinGDC, oldPen);
			SelectObject(theirDstWinGDC, oldBrush);
			SelectObject(theirDstWinGDC, oldBitmap);
		}
	}
	DeleteObject(brush);
}

void XDrawPort::XFillPoly(HRGN region, int color)
{
	XRGBColor_tag c = IdealColor(color);
	HBRUSH brush = CreateSolidBrush(ScreenColor(c.red, c.green, c.blue));
	if (!brush) {
#line 1045
		SafeStringCopy(XApex::theirErrorParamString1, "CreateSolidBrush", 0x3ff); PETZ_THROW(2);
	}
	if (m_isScreen)
		FillRgn(theirScreenDC, region, brush);
	else {
		HGDIOBJ oldBitmap = SelectObject(theirDstWinGDC, m_bitmap);
		FillRgn(theirDstWinGDC, region, brush);
		SelectObject(theirDstWinGDC, oldBitmap);
	}
	DeleteObject(brush);
}

// a colour below 0: not filled, or without a line
void XDrawPort::XFill4SystemPoly(const XTPoint<int> *const points, int color, int outline)
{
	HBRUSH brush = 0;
	HPEN pen = 0;
	HGDIOBJ oldBitmap = 0;
	HDC dc = m_isScreen ? theirScreenDC : theirDstWinGDC;
	if (!m_isScreen)
		oldBitmap = SelectObject(theirDstWinGDC, m_bitmap);
	HGDIOBJ oldBrush, oldPen;
	if (color >= 0) {
		XRGBColor_tag c = IdealColor(color);
		brush = CreateSolidBrush(RGB(c.red, c.green, c.blue));
		if (!brush) {
#line 1081
			SafeStringCopy(XApex::theirErrorParamString1, "CreateSolidBrush", 0x3ff); PETZ_THROW(2);
		}
		oldBrush = SelectObject(dc, brush);
	} else
		oldBrush = SelectObject(dc, GetStockObject(HOLLOW_BRUSH));
	if (outline >= 0) {
		XRGBColor_tag c = IdealColor(outline);
		pen = CreatePen(PS_SOLID, 1, RGB(c.red, c.green, c.blue));
		if (!pen) {
#line 1095
			SafeStringCopy(XApex::theirErrorParamString1, "CreatePen", 0x3ff); PETZ_THROW(2);
		}
		oldPen = SelectObject(dc, pen);
	} else
		oldPen = SelectObject(dc, GetStockObject(NULL_PEN));
	POINT p[4];
	for (int i = 0; i < 4; i++) {
		p[i].x = m_origin.x + points[i].x;
		p[i].y = m_origin.y + points[i].y;
	}
	Polygon(dc, p, 4);
	SelectObject(dc, oldPen);
	SelectObject(dc, oldBrush);
	if (oldBitmap)
		SelectObject(dc, oldBitmap);
	if (brush)
		DeleteObject(brush);
	if (pen)
		DeleteObject(pen);
}

void XDrawPort::XFillSystemCircle(const XTRect<int, long> *place, int color, int outline)
{
	HBRUSH brush = 0;
	HPEN pen = 0;
	HGDIOBJ oldBitmap = 0;
	HDC dc = m_isScreen ? theirScreenDC : theirDstWinGDC;
	if (!m_isScreen)
		oldBitmap = SelectObject(theirDstWinGDC, m_bitmap);
	HGDIOBJ oldBrush, oldPen;
	if (color >= 0) {
		XRGBColor_tag c = IdealColor(color);
		brush = CreateSolidBrush(RGB(c.red, c.green, c.blue));
		if (!brush) {
#line 1142
			SafeStringCopy(XApex::theirErrorParamString1, "CreateSolidBrush", 0x3ff); PETZ_THROW(2);
		}
		oldBrush = SelectObject(dc, brush);
	} else
		oldBrush = SelectObject(dc, GetStockObject(HOLLOW_BRUSH));
	if (outline >= 0) {
		XRGBColor_tag c = IdealColor(outline);
		pen = CreatePen(PS_SOLID, 1, RGB(c.red, c.green, c.blue));
		if (!pen) {
#line 1156
			SafeStringCopy(XApex::theirErrorParamString1, "CreatePen", 0x3ff); PETZ_THROW(2);
		}
		oldPen = SelectObject(dc, pen);
	} else
		oldPen = SelectObject(dc, GetStockObject(NULL_PEN));
	Ellipse(dc, place->left + m_origin.x, place->top + m_origin.y, place->right + m_origin.x + 1, place->bottom + m_origin.y + 1);
	SelectObject(dc, oldPen);
	SelectObject(dc, oldBrush);
	if (oldBitmap)
		SelectObject(dc, oldBitmap);
	if (brush)
		DeleteObject(brush);
	if (pen)
		DeleteObject(pen);
}

// GetDIBits, but always in the colours of the game's palette. The first line asked for is not used.
int XDrawPort::MyGetDIBits(HDC dc, HBITMAP bitmap, UINT, UINT lines, void *bits, BITMAPINFO *info, UINT usage)
{
	if (theirScreenDrawPort->m_depth <= 8) {
		if (GetVersion() < 0x80000000) {	// Windows NT
			SelectPalette(theirScreenDC, theirPalette, FALSE);
			RealizePalette(theirScreenDC);
			GetDIBits(dc, bitmap, 0, lines, bits, info, DIB_PAL_COLORS);
		} else
			GetDIBits(dc, bitmap, 0, lines, bits, info, usage);
	} else {
		theirIdealBitmapCopy.bmiHeader.biBitCount = 24;
		int width = info->bmiHeader.biWidth;
		int row = width;
		if (width % 4)
			row = width - width % 4 + 4;
		int size = row * lines * 3;
		unsigned char *colors = (unsigned char *)GlobalAllocPtr(GMEM_MOVEABLE, size);
		if (!colors) {
			sprintf(XApex::theirErrorParamString1, "%ld", size);
#line 1216
			PETZ_THROW(1);
		}
		GetDIBits(dc, bitmap, 0, lines, colors, info, usage);
		unsigned char *to = (unsigned char *)bits;
		int fromRow = width * 3;
		if (fromRow % 4)
			fromRow += 4 - fromRow % 4;
		for (int y = 0; y < (int)lines; y++) {
			unsigned char *s = colors + y * fromRow;
			for (int x = row; x; x--) {
				int place = (*s++ & 0xf0) << 4;
				place |= *s++ & 0xf0;
				place |= *s++ >> 4;
				*to++ = sITable[place];
			}
		}
		GlobalFreePtr(colors);
	}
	return 0;
}

// size: 0 to 3 one of the four below, or below 0 the height itself. style: 1 bold, 2 italic
HFONT XDrawPort::GetHFont(long style, int size)
{
	struct {	// one object, by the places on the stack; form guessed
		int heights[4];
		const char *names[4];
	} fonts = { { 12, 10, 15, 28 }, { "SmallFonts", "MS Sans Serif", "MS Sans Serif", "Times New Roman" } };
	int height;
	const char *name;
	if (size < 0) {
		height = -size;
		size = height > 16 ? 3 : 1;
		name = fonts.names[size];
	} else {
		height = fonts.heights[size];
		name = fonts.names[size];
	}
	return CreateFont(height, 0, 0, 0, style & 1 ? FW_BOLD : FW_NORMAL, style & 2, 0, 0, 0, 0, 0, 0, 0, name);
}

// Makes a text fit: first with the smallest font, then by cutting it off and ending it with two points. The result is
// how much lower it is to be drawn.
int XDrawPort::CutTextToLength(HDC dc, HFONT *font, long style, char *text, int length)
{
	int oldMode = SetMapMode(dc, MM_TEXT);
	SIZE size;
	GetTextExtentPoint32(dc, text, strlen(text), &size);
	if (size.cx <= length) {
		SetMapMode(dc, oldMode);
		return 0;
	}
	HFONT plain = GetHFont(style, 0);
	if (!plain) {
#line 1320
		SafeStringCopy(XApex::theirErrorParamString1, "CreateFont", 0x3ff); PETZ_THROW(2);
	}
	SelectObject(dc, plain);
	DeleteObject(*font);
	*font = plain;
	GetTextExtentPoint32(dc, text, strlen(text), &size);
	if (size.cx <= length) {
		SetMapMode(dc, oldMode);
		return 2;
	}
	GetTextExtentPoint32(dc, "MM..", 4, &size);
	int points = size.cx;
	GetTextExtentPoint32(dc, "MM", 2, &size);
	points -= size.cx;
	for (int i = strlen(text) - 1; i > 0; i--) {
		GetTextExtentPoint32(dc, text, i, &size);
		if (size.cx <= length - points) {
			text[i] = 0;
			break;
		}
	}
	strcat(text, "..");
	SetMapMode(dc, oldMode);
	return 2;
}

// back: below 0 none. style: as for GetHFont, and 8 in the middle, 16 to the right. length: if not 0, cut off there
void XDrawPort::XDrawText(char *text, XTRect<int, long> *place, int color, int back, long style, int size, int length)
{
	XRGBColor_tag b = { 0, 0, 0 };
	int format = 0;
	int oldMode = 0;
	XRGBColor_tag c = IdealColor(color);
	if (back >= 0)
		b = IdealColor(back);
	RECT r;
	r.left = place->left;
	r.top = place->top;
	r.bottom = place->bottom;
	r.right = place->right;
	OffsetRect(&r, m_origin.x, m_origin.y);
	HFONT font = GetHFont(style, size);
	if (!font) {
#line 1384
		SafeStringCopy(XApex::theirErrorParamString1, "CreateFont", 0x3ff); PETZ_THROW(2);
	}
	if (style & 8)
		format = DT_CENTER;
	if (style & 0x10)
		format |= DT_RIGHT;
	if (m_isScreen) {
		HGDIOBJ oldFont = SelectObject(theirScreenDC, font);
		SetTextColor(theirScreenDC, ScreenColor(c.red, c.green, c.blue));
		if (back >= 0)
			SetBkColor(theirScreenDC, ScreenColor(b.red, b.green, b.blue));
		else {
			oldMode = GetBkMode(theirScreenDC);
			SetBkMode(theirScreenDC, TRANSPARENT);
		}
		if (length)
			OffsetRect(&r, 0, CutTextToLength(theirScreenDC, &font, style, text, length));
		DrawText(theirScreenDC, text, -1, &r, format);
		if (back < 0)
			SetBkMode(theirScreenDC, oldMode);
		SetTextColor(theirScreenDC, ScreenColor(255, 255, 255));
		SetBkColor(theirScreenDC, ScreenColor(0, 0, 0));
		SelectObject(theirScreenDC, oldFont);
	} else {
		HGDIOBJ oldBitmap = SelectObject(theirDstWinGDC, m_bitmap);
		HGDIOBJ oldFont = SelectObject(theirDstWinGDC, font);
		SetTextColor(theirDstWinGDC, ScreenColor(c.red, c.green, c.blue));
		if (back >= 0)
			SetBkColor(theirDstWinGDC, ScreenColor(b.red, b.green, b.blue));
		else {
			oldMode = GetBkMode(theirDstWinGDC);
			SetBkMode(theirDstWinGDC, TRANSPARENT);
		}
		if (length)
			OffsetRect(&r, 0, CutTextToLength(theirDstWinGDC, &font, style, text, length));
		DrawText(theirDstWinGDC, text, -1, &r, format);
		if (back < 0)
			SetBkMode(theirDstWinGDC, oldMode);
		SetTextColor(theirDstWinGDC, ScreenColor(255, 255, 255));
		SetBkColor(theirDstWinGDC, ScreenColor(0, 0, 0));
		SelectObject(theirDstWinGDC, oldFont);
		SelectObject(theirDstWinGDC, oldBitmap);
	}
	DeleteObject(font);
}

// The font is made but not selected: the size is that of the font the context has.
XTRect<int, long> XDrawPort::GetTextRect(const char *text, long style, int fontSize)
{
	XTRect<int, long> r;
	r.SetNull();
	SIZE size;
	HFONT font = GetHFont(style, fontSize);
	if (!font) {
#line 1472
		SafeStringCopy(XApex::theirErrorParamString1, "CreateFont", 0x3ff); PETZ_THROW(2);
	}
	if (m_isScreen) {
		HGDIOBJ old = SelectObject(theirScreenDC, font);
		GetTextExtentPoint32(theirScreenDC, text, lstrlen(text), &size);
		SelectObject(theirScreenDC, old);
	} else {
		HGDIOBJ old = SelectObject(theirDstWinGDC, font);
		GetTextExtentPoint32(theirDstWinGDC, text, lstrlen(text), &size);
		SelectObject(theirDstWinGDC, old);
	}
	r.right = size.cx;
	r.bottom = size.cy;
	DeleteObject(font);
	return r;
}

int XDrawPort::GetSysColorIndex(ESysColor which)
{
	COLORREF color = GetSysColor(c_WindowsSysColorTable[which]);
	XRGBColor_tag c;
	c.red = (BYTE)color;
	c.green = (BYTE)(color >> 8);
	c.blue = (BYTE)(color >> 16);
	return XRGBToIndex(c);
}

// A picture of the screen as a bitmap in global memory. An empty rectangle is made one wide or high.
void *XDrawPort::MakePictureFromRect(const XTRect<int, long> &place)
{
	XTRect<int, long> old = theirScreenDrawPort->GetBounds();
	XTRect<int, long> r = place;
	if (Width(r) == 0) {
		if (r.right == 0)
			r.right++;
		else
			r.left--;
	}
	if (Height(r) == 0) {
		if (r.bottom == 0)
			r.bottom++;
		else
			r.top--;
	}
	int row = (Width(r) + 3) & ~3;
	XDrawPort *port = 0;
	HGLOBAL picture = 0;
	try {
		port = new XDrawPort;
		XTRect<int, long> bounds = MakeRect(0, 0, Width(r), Height(r));
		port->XInitPort(&bounds, 8, false, true, false);
		port->SetOrigin(-r.left, -r.top);
		old = theirScreenDrawPort->GetBounds();
		SetPortSize(theirScreenDrawPort, Width(g_ShlGlobals->m_288), Height(g_ShlGlobals->m_288));
		theirScreenDrawPort->XCopyBits(port, &r, &r, (BrushType)0);
		SetPortSize(theirScreenDrawPort, Width(old), Height(old));
		long size = Height(r) * row + sizeof(tagBIGBITMAPHEADER) + 4000;
		picture = GlobalAlloc(GHND, size);
		if (!picture) {
			sprintf(XApex::theirErrorParamString1, "%ld", size);
#line 1645
			PETZ_THROW(1);
		}
		tagBIGBITMAPHEADER *to = (tagBIGBITMAPHEADER *)GlobalLock(picture);
		BITMAPINFOHEADER info;
		memset(&info, 0, sizeof(info));
		info.biSize = sizeof(info);
		info.biWidth = Width(r);
		info.biHeight = Height(r);
		info.biPlanes = 1;
		info.biBitCount = 8;
		info.biCompression = BI_RGB;
		info.biSizeImage = Height(r) * row;
		info.biXPelsPerMeter = 0;
		info.biYPelsPerMeter = 0;
		info.biClrUsed = 0;
		info.biClrImportant = 0;
		to->bmiHeader = info;
		memcpy(to->bmiColors, theirIdealBitmap.bmiColors, sizeof(to->bmiColors));
		memcpy(to + 1, port->m_bits, Height(r) * row);
	}
	catch (ErrorType) {
		XApex::ClearError();
		dprintf("that didn't work");
	}
	delete port;
	GlobalUnlock(picture);
	return picture;
}

void *XDrawPort::MakePictureFromBuffer(const XTRect<int, long> &r)
{
	int row = (Width(r) + 3) & ~3;
	XDrawPort *port = 0;
	HGLOBAL picture = 0;
	try {
		port = new XDrawPort;
		XTRect<int, long> bounds = MakeRect(0, 0, Width(r), Height(r));
		port->XInitPort(&bounds, 8, false, true, false);
		port->SetOrigin(-r.left, -r.top);
		XCopyBits(port, &r, &r, (BrushType)0);
		long size = Height(r) * row + sizeof(tagBIGBITMAPHEADER) + 4000;
		picture = GlobalAlloc(GHND, size);
		if (!picture) {
			sprintf(XApex::theirErrorParamString1, "%ld", size);
#line 1734
			PETZ_THROW(1);
		}
		tagBIGBITMAPHEADER *to = (tagBIGBITMAPHEADER *)GlobalLock(picture);
		BITMAPINFOHEADER info;
		memset(&info, 0, sizeof(info));
		info.biSize = sizeof(info);
		info.biWidth = Width(r);
		info.biHeight = Height(r);
		info.biPlanes = 1;
		info.biBitCount = 8;
		info.biCompression = BI_RGB;
		info.biSizeImage = Height(r) * row;
		info.biXPelsPerMeter = 0;
		info.biYPelsPerMeter = 0;
		info.biClrUsed = 0;
		info.biClrImportant = 0;
		to->bmiHeader = info;
		memcpy(to->bmiColors, theirIdealBitmap.bmiColors, sizeof(to->bmiColors));
		memcpy(to + 1, port->m_bits, Height(r) * row);
	}
	catch (ErrorType) {
		XApex::ClearError();
		dprintf("that didn't work");
	}
	delete port;
	GlobalUnlock(picture);
	return picture;
}

void XDrawPort::XLineTo(const XTPoint<int> *to, const XTPoint<int> *from, int color)
{
	HGDIOBJ oldBitmap = SelectObject(theirDstWinGDC, m_bitmap);
	XRGBColor_tag c = IdealColor(color);
	HPEN pen = CreatePen(PS_SOLID, 1, ScreenColor(c.red, c.green, c.blue));
	if (!pen) {
#line 1792
		SafeStringCopy(XApex::theirErrorParamString1, "CreatePen", 0x3ff); PETZ_THROW(2);
	}
	HGDIOBJ oldPen = SelectObject(theirDstWinGDC, pen);
	MoveToEx(theirDstWinGDC, from->x + m_origin.x, from->y + m_origin.y, 0);
	LineTo(theirDstWinGDC, to->x + m_origin.x, to->y + m_origin.y);
	SelectObject(theirDstWinGDC, oldPen);
	SelectObject(theirDstWinGDC, oldBitmap);
	DeleteObject(pen);
}

void XDrawPort::XFillRectBRUSH(const XTRect<int, long> *place, HBRUSH brush)
{
	if (m_isScreen) {
		HGDIOBJ oldBrush = SelectObject(theirScreenDC, brush);
		HGDIOBJ oldPen = SelectObject(theirScreenDC, GetStockObject(NULL_PEN));
		Rectangle(theirScreenDC, place->left + m_origin.x, place->top + m_origin.y, place->right + m_origin.x + 1, place->bottom + m_origin.y + 1);
		SelectObject(theirScreenDC, oldPen);
		SelectObject(theirScreenDC, oldBrush);
	} else {
		HGDIOBJ oldBitmap = SelectObject(theirDstWinGDC, m_bitmap);
		HGDIOBJ oldBrush = SelectObject(theirDstWinGDC, brush);
		HGDIOBJ oldPen = SelectObject(theirDstWinGDC, GetStockObject(NULL_PEN));
		Rectangle(theirDstWinGDC, place->left + m_origin.x, place->top + m_origin.y, place->right + m_origin.x + 1, place->bottom + m_origin.y + 1);
		SelectObject(theirDstWinGDC, oldPen);
		SelectObject(theirDstWinGDC, oldBrush);
		SelectObject(theirDstWinGDC, oldBitmap);
	}
}

// Fills a rectangle and draws one of several polygons in it, whose corners are given in hundredths of its size; with
// a shadow so many pixels to the right and below, if one is wanted. The second parameter is not used.
void XDrawPort::XPolygon(const XTRect<int, long> *place, int, unsigned long color, POINT **polygons, int count, int which, int shadow, int offset)
{
	POINT *p = new POINT[count];
	int width = Width(*place), height = Height(*place);
	HBRUSH face = CreateSolidBrush(GetSysColor(COLOR_WINDOW));
	HBRUSH back = CreateSolidBrush(color);
	if (!face) {
#line 1860
		SafeStringCopy(XApex::theirErrorParamString1, "CreateSolidBrush", 0x3ff); PETZ_THROW(2);
	}
	if (!back) {
#line 1864
		SafeStringCopy(XApex::theirErrorParamString1, "CreateSolidBrush", 0x3ff); PETZ_THROW(2);
	}
	if (m_isScreen) {
		HGDIOBJ oldBrush = SelectObject(theirScreenDC, back);
		HGDIOBJ oldPen = SelectObject(theirScreenDC, GetStockObject(NULL_PEN));
		Rectangle(theirScreenDC, m_origin.x + place->left, m_origin.y + place->top, m_origin.x + place->right + 1, m_origin.y + place->bottom + 1);
		SelectObject(theirScreenDC, oldPen);
		SelectObject(theirScreenDC, oldBrush);
		if (shadow) {
			HBRUSH brush = CreateSolidBrush(GetSysColor(COLOR_WINDOWFRAME));
			HPEN pen = CreatePen(PS_SOLID, 0, GetSysColor(COLOR_WINDOWFRAME));
			oldBrush = SelectObject(theirScreenDC, brush);
			oldPen = SelectObject(theirScreenDC, pen);
			for (int i = 0; i < count; i++) {
				p[i].x = m_origin.x - (int)(-0.01 * (width - offset) * polygons[which][i].x) + place->left + offset;
				p[i].y = m_origin.y - (int)(-0.01 * (height - offset) * polygons[which][i].y) + place->top + offset;
			}
			Polygon(theirScreenDC, p, count);
			SelectObject(theirScreenDC, oldPen);
			SelectObject(theirScreenDC, oldBrush);
			SafeDeleteObject(brush);
			SafeDeleteObject(pen);
		}
		oldBrush = SelectObject(theirScreenDC, face);
		HPEN pen = CreatePen(PS_SOLID, 0, GetSysColor(COLOR_WINDOWFRAME));
		oldPen = SelectObject(theirScreenDC, pen);
		for (int i = 0; i < count; i++) {
			p[i].x = m_origin.x - (int)(-0.01 * (width - offset) * polygons[which][i].x) + place->left;
			p[i].y = m_origin.y - (int)(-0.01 * (height - offset) * polygons[which][i].y) + place->top;
		}
		Polygon(theirScreenDC, p, count);
		SelectObject(theirScreenDC, oldPen);
		SelectObject(theirScreenDC, oldBrush);
		SafeDeleteObject(pen);
	} else {
		HGDIOBJ oldBitmap = SelectObject(theirDstWinGDC, m_bitmap);
		HGDIOBJ oldBrush = SelectObject(theirDstWinGDC, back);
		HGDIOBJ oldPen = SelectObject(theirDstWinGDC, GetStockObject(NULL_PEN));
		Rectangle(theirDstWinGDC, m_origin.x + place->left, m_origin.y + place->top, m_origin.x + place->right + 1, m_origin.y + place->bottom + 1);
		SelectObject(theirDstWinGDC, oldPen);
		SelectObject(theirDstWinGDC, oldBrush);
		if (shadow) {
			HBRUSH brush = CreateSolidBrush(GetSysColor(COLOR_WINDOWFRAME));
			HPEN pen = CreatePen(PS_SOLID, 0, GetSysColor(COLOR_WINDOWFRAME));
			oldBrush = SelectObject(theirDstWinGDC, brush);
			oldPen = SelectObject(theirDstWinGDC, pen);
			for (int i = 0; i < count; i++) {
				p[i].x = m_origin.x - (int)(-0.01 * (width - offset) * polygons[which][i].x) + place->left + offset;
				p[i].y = m_origin.y - (int)(-0.01 * (height - offset) * polygons[which][i].y) + place->top + offset;
			}
			Polygon(theirDstWinGDC, p, count);
			SelectObject(theirDstWinGDC, oldPen);
			SelectObject(theirDstWinGDC, oldBrush);
			SafeDeleteObject(brush);
			SafeDeleteObject(pen);
		}
		HPEN pen = CreatePen(PS_SOLID, 0, GetSysColor(COLOR_WINDOWFRAME));
		oldBrush = SelectObject(theirDstWinGDC, face);
		oldPen = SelectObject(theirDstWinGDC, pen);
		for (int i = 0; i < count; i++) {
			p[i].x = m_origin.x - (int)(-0.01 * (width - offset) * polygons[which][i].x) + place->left;
			p[i].y = m_origin.y - (int)(-0.01 * (height - offset) * polygons[which][i].y) + place->top;
		}
		Polygon(theirDstWinGDC, p, count);
		SelectObject(theirDstWinGDC, oldPen);
		SelectObject(theirDstWinGDC, oldBrush);
		SafeDeleteObject(pen);
		SelectObject(theirDstWinGDC, oldBitmap);
	}
	DeleteObject(face);
	DeleteObject(back);
	delete[] p;
}
