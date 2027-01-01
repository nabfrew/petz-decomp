// The palette of the game, and filling a rectangle of whatever can be drawn on.
#include "PetzCommon.h"
#include "XMemory.h"
#include "XDrawPort.h"
#include "ShlGlobals.h"

tagBIGBITMAPHEADER XAbstractDraw::theirIdealBitmap;

// Guessed name; the numbers of source lines and the code ask for a function.
static inline void SetIdealColor(int index, int red, int green, int blue)
{
	XAbstractDraw::theirIdealBitmap.bmiColors[index].rgbRed = red;
	XAbstractDraw::theirIdealBitmap.bmiColors[index].rgbGreen = green;
	XAbstractDraw::theirIdealBitmap.bmiColors[index].rgbBlue = blue;
}

// The colours of the game, from the file, with those of Windows at both ends. 0: the screen has no palette
HPALETTE XAbstractDraw::CreatePetzPalette()
{
	HDC screen = CreateIC("DISPLAY", 0, 0, 0);
	g_ShlGlobals->m_screenDepth = GetDeviceCaps(screen, BITSPIXEL);
	XMemory *file = new XMemory(0);
	if (!file->XLoadFromFile("\\Art\\palette.bmp", "rb", 0, false)) {
		file->XLock(false, false);
		memcpy(theirIdealBitmap.bmiColors, (char *)file->GetPointer() + sizeof(BITMAPFILEHEADER) + sizeof(BITMAPINFOHEADER), sizeof(theirIdealBitmap.bmiColors));
	} else {
		file->XLoadFromFile("\\Art\\pal.out", "rt", 0, true);
		file->XLock(false, false);
		char line[256];
		file->rewind();
		file->fgets(line, sizeof(line));
		file->fgets(line, sizeof(line));
		file->fgets(line, sizeof(line));
		for (int i = 0; i < 256; i++) {
			int red, green, blue;
			file->fgets(line, sizeof(line));
			sscanf(line + 3, "%x%x%x", &red, &green, &blue);
			theirIdealBitmap.bmiColors[i].rgbRed = red;
			theirIdealBitmap.bmiColors[i].rgbGreen = green;
			theirIdealBitmap.bmiColors[i].rgbBlue = blue;
		}
	}
	file->XUnlock();
	delete file;
	PALETTEENTRY system[256];
	GetSystemPaletteEntries(screen, 0, 256, system);
	int i;
	for (i = 8; i <= 9; i++) {
		theirIdealBitmap.bmiColors[i].rgbRed = system[i].peRed; theirIdealBitmap.bmiColors[i].rgbBlue = system[i].peBlue; theirIdealBitmap.bmiColors[i].rgbGreen = system[i].peGreen;
	}
	for (i = 246; i <= 247; i++) {
		theirIdealBitmap.bmiColors[i].rgbRed = system[i].peRed; theirIdealBitmap.bmiColors[i].rgbBlue = system[i].peBlue; theirIdealBitmap.bmiColors[i].rgbGreen = system[i].peGreen;
	}
	SetIdealColor(0, 0, 0, 0);
	SetIdealColor(255, 255, 255, 255);
	if (g_ShlGlobals->m_screenDepth > 8) {
		// where the colours of Windows, COLOR_SCROLLBAR and on, have their places
		int places[20] = { 8, 9, 229, 230, 231, 232, 233, 234, 235, 236, 237, 238, 239, 240, 241, 242, 243, 246, 247, 255 };
		for (i = 0; i < 20; i++) {
			COLORREF color = GetSysColor(i);
			SetIdealColor(places[i], GetRValue(color), GetGValue(color), GetBValue(color));
		}
	}
	COLORREF color = GetSysColor(COLOR_HIGHLIGHT);
	SetIdealColor(243, GetRValue(color), GetGValue(color), GetBValue(color));
	color = GetSysColor(COLOR_MENU);
	SetIdealColor(231, GetRValue(color), GetGValue(color), GetBValue(color));
	DeleteDC(screen);

	// an identity palette; the steps are those of CreateIdentityPalette in Microsoft's articles on WinG
	struct {
		WORD m_version;
		WORD m_count;
		PALETTEENTRY m_entries[256];
	} palette = { 0x300, 256 };
	HDC dc = GetDC(0);
	switch (GetSystemPaletteUse(dc)) {
	case SYSPAL_NOSTATIC:
		for (i = 0; i < 256; i++) {
			palette.m_entries[i].peRed = theirIdealBitmap.bmiColors[i].rgbRed;
			palette.m_entries[i].peGreen = theirIdealBitmap.bmiColors[i].rgbGreen;
			palette.m_entries[i].peBlue = theirIdealBitmap.bmiColors[i].rgbBlue;
			palette.m_entries[i].peFlags = PC_RESERVED;
		}
		palette.m_entries[255].peRed = 255;
		palette.m_entries[255].peGreen = 255;
		palette.m_entries[255].peBlue = 255;
		palette.m_entries[255].peFlags = 0;
		palette.m_entries[0].peRed = 0;
		palette.m_entries[0].peGreen = 0;
		palette.m_entries[0].peBlue = 0;
		palette.m_entries[0].peFlags = 0;
		break;
	case SYSPAL_STATIC: {
		int fixed = GetDeviceCaps(dc, NUMCOLORS);
		GetSystemPaletteEntries(dc, 0, 256, palette.m_entries);
		fixed = fixed / 2;
		for (i = 0; i < fixed; i++)
			palette.m_entries[i].peFlags = 0;
		int usable = 256 - fixed;
		for (; i < usable; i++) {
			palette.m_entries[i].peRed = theirIdealBitmap.bmiColors[i].rgbRed;
			palette.m_entries[i].peGreen = theirIdealBitmap.bmiColors[i].rgbGreen;
			palette.m_entries[i].peBlue = theirIdealBitmap.bmiColors[i].rgbBlue;
			palette.m_entries[i].peFlags = PC_RESERVED;
		}
		for (; i < 256 - fixed; i++)	// never anything left
			palette.m_entries[i].peFlags = PC_RESERVED;
		for (i = 256 - fixed; i < 256; i++)
			palette.m_entries[i].peFlags = 0;
		break;
	}
	case SYSPAL_ERROR:
		dprintf("#### WARNING: GetSystemPaletteUse returned %d", GetLastError());
	default:
		ReleaseDC(0, dc);
		return 0;
	}
	ReleaseDC(0, dc);
	return CreatePalette((LOGPALETTE *)&palette);
}

// Guessed names, as in WDraw.cpp and XDrawPort.cpp. That there are two inline functions more than one sees in the code
// shows in that Isect calls SetNull here: with exactly one of them it is put in place.
static inline bool IsEmpty(const XTRect<int, long> &r) { return r.left >= r.right || r.top >= r.bottom; }
static inline void FillRow(unsigned char *row, int width, unsigned char color) { memset(row, color, width); }

void XAbstractDraw::XFillRect(const XTRect<int, long> &rect, int color)
{
	XTRect<int, long> bounds = GetBounds();
	XTRect<int, long> part = rect;
	part.Isect(bounds);
	if (!IsEmpty(part)) {
		int rowBytes = GetRowBytes();
		int start = (Height(bounds) - GetOrigin().y - part.bottom) * rowBytes + GetOrigin().x + part.left;
		unsigned char *row = GetBits() + start;
		int width = Width(part);
		unsigned char index = XDrawPort::MapColor(color);
		int height = Height(part);
		for (int y = 0; y < height; y++) {
			FillRow(row, width, index);
			row += rowBytes;
		}
		CloseBits();
	}
}
