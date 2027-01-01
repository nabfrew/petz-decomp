// Device independent bitmaps in global memory (WDib.cpp). The name of the header is guessed.
#ifndef WDIB_H
#define WDIB_H

HANDLE OpenDIB(const char *szFile);
BOOL WriteDIB(const char *szFile, HANDLE hdib);
BOOL DibInfo(HANDLE hbi, LPBITMAPINFOHEADER lpbi);
HPALETTE CreateBIPalette(LPBITMAPINFOHEADER lpbi);
HPALETTE CreateDibPalette(HANDLE hbi);
HANDLE DibFromBitmap(HBITMAP hbm, DWORD biStyle, WORD biBits, HPALETTE hpal);
void RemapDibColor(HANDLE hdib, BYTE from, BYTE to);
HBITMAP BitmapFromDibWithRemap(HANDLE hdib, HPALETTE hpal, BYTE from, BYTE to);
HBITMAP LoadBitmapWithPalette(HINSTANCE instance, const char *name, HPALETTE hpal);
HBITMAP BitmapFromDib(HANDLE hdib, HPALETTE hpal);
BOOL DrawBitmap(HDC hdc, int x, int y, HBITMAP hbm, DWORD rop);
BOOL StretchBitmap(HDC hdc, int x, int y, int dx, int dy, HBITMAP hbm, DWORD rop);
BOOL DibBlt(HDC hdc, int x0, int y0, int dx, int dy, HANDLE hdib, int x1, int y1, LONG rop);
BOOL StretchDibBlt(HDC hdc, int x, int y, int dx, int dy, HANDLE hdib, int x0, int y0, int dx0, int dy0, LONG rop);
DWORD PASCAL lread(int fh, void *pv, DWORD ul);
DWORD PASCAL lwrite(int fh, void *pv, DWORD ul);

// in Xdib.cpp
WORD PaletteSize(const void *pv);
WORD DibNumColors(const void *pv);

// bytes in a row of so many bits: rows end at a multiple of 32 bits
#define WIDTHBYTES(i) ((i + 31) / 32 * 4)

#endif
