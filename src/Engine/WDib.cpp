// Device independent bitmaps in global memory.
//
// Derived from Microsoft's sample program SHOWDIB (DIB.C, Windows 3.1 SDK, 1992), changed for 32 bits by
// the game's authors: OpenDIB, WriteDIB, DibInfo, CreateBIPalette, CreateDibPalette, ReadDibBitmapInfo,
// DibFromBitmap, BitmapFromDib, DrawBitmap, DibBlt, StretchDibBlt, lread, lwrite. The structure and the
// names of the locals in these follow the sample; it is Microsoft's and not in this repository.
// StretchBitmap and LoadBitmapWithPalette are made after DrawBitmap and BitmapFromDib. The two with
// "Remap" are the game's own.
#include "PetzCommon.h"
#include <windowsx.h>
#include "PfVector.h"
#include "XDrawPort.h"
#include "WDib.h"

#define PALVERSION 0x300
#define MAXPALETTE 256
#define MAXREAD 32768
#define BFT_BITMAP 0x4d42	// "BM"

#define StartWait() hcurSave = SetCursor(LoadCursor(NULL, IDC_WAIT))
#define EndWait() SetCursor(hcurSave)

static HCURSOR hcurSave;

static HANDLE ReadDibBitmapInfo(FILE *fh);

HANDLE OpenDIB(const char *szFile)
{
	FILE *fh;
	BITMAPINFOHEADER bi;
	LPBITMAPINFOHEADER lpbi;
	DWORD dwLen = 0;
	DWORD dwBits;
	HANDLE hdib;
	HANDLE h;

	fh = fopen(szFile, "rb");
	if (fh == NULL)
		return NULL;

	hdib = ReadDibBitmapInfo(fh);
	if (!hdib) {
		fclose(fh);
		return NULL;
	}
	DibInfo(hdib, &bi);

	dwBits = bi.biSizeImage;
	dwLen = bi.biSize + (DWORD)PaletteSize(&bi) + dwBits;

	h = GlobalReAlloc(hdib, dwLen, GHND);
	if (!h) {
		GlobalFree(hdib);
		hdib = NULL;
	}
	else
		hdib = h;

	if (hdib) {
		lpbi = (LPBITMAPINFOHEADER)GlobalLock(hdib);
		fread((LPSTR)lpbi + (WORD)lpbi->biSize + PaletteSize(lpbi), 1, dwBits, fh);
		GlobalUnlock(hdib);
	}
	fclose(fh);

	return hdib;
}

BOOL WriteDIB(const char *szFile, HANDLE hdib)
{
	BITMAPFILEHEADER hdr;
	LPBITMAPINFOHEADER lpbi;
	FILE *fh;

	if (!hdib)
		return FALSE;

	fh = fopen(szFile, "wb");
	if (fh == NULL)
		return FALSE;

	lpbi = (LPBITMAPINFOHEADER)GlobalLock(hdib);

	hdr.bfType = BFT_BITMAP;
	hdr.bfSize = GlobalSize(hdib) + sizeof(BITMAPFILEHEADER);
	hdr.bfReserved1 = 0;
	hdr.bfReserved2 = 0;
	hdr.bfOffBits = (DWORD)sizeof(BITMAPFILEHEADER) + lpbi->biSize + PaletteSize(lpbi);

	// after an error the block stays locked
	if (fwrite(&hdr, 1, sizeof(BITMAPFILEHEADER), fh) != sizeof(BITMAPFILEHEADER)) {
		fclose(fh);
		return FALSE;
	}
	if (GlobalSize(hdib) != fwrite(lpbi, 1, GlobalSize(hdib), fh)) {
		fclose(fh);
		return FALSE;
	}

	GlobalUnlock(hdib);
	fclose(fh);
	return TRUE;
}

BOOL DibInfo(HANDLE hbi, LPBITMAPINFOHEADER lpbi)
{
	if (hbi) {
		*lpbi = *(LPBITMAPINFOHEADER)GlobalLock(hbi);

		if (lpbi->biSize != sizeof(BITMAPCOREHEADER)) {
			if (lpbi->biSizeImage == 0L)
				lpbi->biSizeImage = WIDTHBYTES(lpbi->biWidth * lpbi->biBitCount) * lpbi->biHeight;

			if (lpbi->biClrUsed == 0L)
				lpbi->biClrUsed = DibNumColors(lpbi);
		}
		GlobalUnlock(hbi);
		return TRUE;
	}
	return FALSE;
}

HPALETTE CreateBIPalette(LPBITMAPINFOHEADER lpbi)
{
	struct {
		WORD palVersion;
		WORD palNumEntries;
		PALETTEENTRY palPalEntry[MAXPALETTE];
	} pal = { PALVERSION, MAXPALETTE };
	LOGPALETTE *pPal;
	HPALETTE hpal = NULL;
	WORD nNumColors;
	BYTE red;
	BYTE green;
	BYTE blue;
	WORD i;
	RGBQUAD *pRgb;

	if (!lpbi)
		return NULL;

	if (lpbi->biSize != sizeof(BITMAPINFOHEADER))
		return NULL;

	pRgb = (RGBQUAD *)((LPSTR)lpbi + (WORD)lpbi->biSize);
	nNumColors = DibNumColors(lpbi);

	if (nNumColors) {
		pal.palNumEntries = nNumColors;
		pal.palVersion = PALVERSION;

		for (i = 0; i < nNumColors; i++) {
			pal.palPalEntry[i].peRed = pRgb[i].rgbRed;
			pal.palPalEntry[i].peGreen = pRgb[i].rgbGreen;
			pal.palPalEntry[i].peBlue = pRgb[i].rgbBlue;
			pal.palPalEntry[i].peFlags = (BYTE)0;
		}
		hpal = CreatePalette((LOGPALETTE *)&pal);
	}
	else if (lpbi->biBitCount == 24) {
		nNumColors = MAXPALETTE;
		pPal = (LOGPALETTE *)GlobalAllocPtr(GHND, sizeof(LOGPALETTE) + nNumColors * sizeof(PALETTEENTRY));
		if (!pPal)
			return NULL;

		pPal->palNumEntries = nNumColors;
		pPal->palVersion = PALVERSION;

		red = green = blue = 0;

		// 8 * 8 * 4 mixtures
		for (i = 0; i < pPal->palNumEntries; i++) {
			pPal->palPalEntry[i].peRed = red;
			pPal->palPalEntry[i].peGreen = green;
			pPal->palPalEntry[i].peBlue = blue;
			pPal->palPalEntry[i].peFlags = (BYTE)0;

			if (!(red += 32))
				if (!(green += 32))
					blue += 64;
		}
		hpal = CreatePalette(pPal);
		GlobalFreePtr(pPal);
	}
	return hpal;
}

HPALETTE CreateDibPalette(HANDLE hbi)
{
	HPALETTE hpal;

	if (!hbi)
		return NULL;
	hpal = CreateBIPalette((LPBITMAPINFOHEADER)GlobalLock(hbi));
	GlobalUnlock(hbi);
	return hpal;
}

// The exe has it only inside OpenDIB.
static HANDLE ReadDibBitmapInfo(FILE *fh)
{
	long off;
	HANDLE hbi = NULL;
	int size;
	int i;
	WORD nNumColors;

	RGBQUAD *pRgb;
	BITMAPINFOHEADER bi;
	BITMAPCOREHEADER bc;
	LPBITMAPINFOHEADER lpbi;
	BITMAPFILEHEADER bf;
	DWORD dwWidth = 0;
	DWORD dwHeight = 0;
	WORD wPlanes, wBitCount;

	off = ftell(fh);
	if (off < 0)
		return NULL;
	if (sizeof(bf) != fread(&bf, 1, sizeof(bf), fh))
		return NULL;

	// a resource has no file header
	if (bf.bfType != BFT_BITMAP) {
		bf.bfOffBits = 0L;
		fseek(fh, off, SEEK_SET);
	}
	if (sizeof(bi) != fread(&bi, 1, sizeof(bi), fh))
		return NULL;

	nNumColors = DibNumColors(&bi);

	switch (size = (int)bi.biSize) {
	case sizeof(BITMAPINFOHEADER):
		break;

	case sizeof(BITMAPCOREHEADER):
		bc = *(BITMAPCOREHEADER *)&bi;

		dwWidth = (DWORD)bc.bcWidth;
		dwHeight = (DWORD)bc.bcHeight;
		wPlanes = bc.bcPlanes;
		wBitCount = bc.bcBitCount;

		bi.biSize = sizeof(BITMAPINFOHEADER);
		bi.biWidth = dwWidth;
		bi.biHeight = dwHeight;
		bi.biPlanes = wPlanes;
		bi.biBitCount = wBitCount;

		bi.biCompression = BI_RGB;
		bi.biSizeImage = 0;
		bi.biXPelsPerMeter = 0;
		bi.biYPelsPerMeter = 0;
		bi.biClrUsed = nNumColors;
		bi.biClrImportant = nNumColors;

		fseek(fh, (LONG)sizeof(BITMAPCOREHEADER) - sizeof(BITMAPINFOHEADER), SEEK_CUR);
		break;

	default:
		return NULL;
	}

	if (bi.biSizeImage == 0)
		bi.biSizeImage = WIDTHBYTES((DWORD)bi.biWidth * bi.biBitCount) * bi.biHeight;
	if (bi.biClrUsed == 0)
		bi.biClrUsed = DibNumColors(&bi);

	hbi = GlobalAlloc(GHND, (LONG)bi.biSize + nNumColors * sizeof(RGBQUAD));
	if (!hbi)
		return NULL;
	lpbi = (LPBITMAPINFOHEADER)GlobalLock(hbi);
	*lpbi = bi;

	pRgb = (RGBQUAD *)((LPSTR)lpbi + bi.biSize);
	if (nNumColors) {
		if (size == sizeof(BITMAPCOREHEADER)) {
			fread(pRgb, 1, nNumColors * sizeof(RGBTRIPLE), fh);

			// three bytes for each colour to four, in place
			for (i = nNumColors - 1; i >= 0; i--) {
				RGBQUAD rgb;

				rgb.rgbRed = ((RGBTRIPLE *)pRgb)[i].rgbtRed;
				rgb.rgbBlue = ((RGBTRIPLE *)pRgb)[i].rgbtBlue;
				rgb.rgbGreen = ((RGBTRIPLE *)pRgb)[i].rgbtGreen;
				rgb.rgbReserved = (BYTE)0;

				pRgb[i] = rgb;
			}
		}
		else
			fread(pRgb, 1, nNumColors * sizeof(RGBQUAD), fh);
	}

	if (bf.bfOffBits != 0L)
		fseek(fh, off + bf.bfOffBits, SEEK_SET);

	GlobalUnlock(hbi);
	return hbi;
}

HANDLE DibFromBitmap(HBITMAP hbm, DWORD biStyle, WORD biBits, HPALETTE hpal)
{
	BITMAP bm;
	BITMAPINFOHEADER bi;
	LPBITMAPINFOHEADER lpbi;
	DWORD dwLen;
	HANDLE hdib;
	HANDLE h;
	HDC hdc;

	if (!hbm)
		return NULL;

	if (hpal == NULL)
		hpal = (HPALETTE)GetStockObject(DEFAULT_PALETTE);

	GetObject(hbm, sizeof(bm), (LPSTR)&bm);

	if (biBits == 0)
		biBits = bm.bmPlanes * bm.bmBitsPixel;

	bi.biSize = sizeof(BITMAPINFOHEADER);
	bi.biWidth = bm.bmWidth;
	bi.biHeight = bm.bmHeight;
	bi.biPlanes = 1;
	bi.biBitCount = biBits;
	bi.biCompression = biStyle;
	bi.biSizeImage = 0;
	bi.biXPelsPerMeter = 0;
	bi.biYPelsPerMeter = 0;
	bi.biClrUsed = 0;
	bi.biClrImportant = 0;

	dwLen = bi.biSize + PaletteSize(&bi);

	hdc = GetDC(NULL);
	hpal = SelectPalette(hdc, hpal, FALSE);
	RealizePalette(hdc);

	hdib = GlobalAlloc(GHND, dwLen);

	if (!hdib) {
		SelectPalette(hdc, hpal, FALSE);
		ReleaseDC(NULL, hdc);
		return NULL;
	}

	lpbi = (LPBITMAPINFOHEADER)GlobalLock(hdib);

	*lpbi = bi;

	// without a place for the bits it only fills in biSizeImage
	GetDIBits(hdc, hbm, 0, (WORD)bi.biHeight, NULL, (LPBITMAPINFO)lpbi, DIB_RGB_COLORS);

	bi = *lpbi;
	GlobalUnlock(hdib);

	if (bi.biSizeImage == 0) {
		bi.biSizeImage = WIDTHBYTES((DWORD)bm.bmWidth * biBits) * bm.bmHeight;

		if (biStyle != BI_RGB)
			bi.biSizeImage = (bi.biSizeImage * 3) / 2;
	}

	dwLen = bi.biSize + PaletteSize(&bi) + bi.biSizeImage;
	if (h = GlobalReAlloc(hdib, dwLen, 0))
		hdib = h;
	else {
		GlobalFree(hdib);
		hdib = NULL;

		SelectPalette(hdc, hpal, FALSE);
		ReleaseDC(NULL, hdc);
		return hdib;
	}

	lpbi = (LPBITMAPINFOHEADER)GlobalLock(hdib);

	if (GetDIBits(hdc, hbm, 0, (WORD)bi.biHeight, (LPSTR)lpbi + (WORD)lpbi->biSize + PaletteSize(lpbi),
	              (LPBITMAPINFO)lpbi, DIB_RGB_COLORS) == 0) {
		GlobalUnlock(hdib);
		hdib = NULL;
		SelectPalette(hdc, hpal, FALSE);
		ReleaseDC(NULL, hdc);
		return NULL;
	}

	bi = *lpbi;
	GlobalUnlock(hdib);

	SelectPalette(hdc, hpal, FALSE);
	ReleaseDC(NULL, hdc);
	return hdib;
}

void RemapDibColor(HANDLE hdib, BYTE from, BYTE to)
{
	LPBITMAPINFOHEADER lpbi = (LPBITMAPINFOHEADER)GlobalLock(hdib);
	int size = lpbi->biSizeImage;
	RGBQUAD *pRgb = (RGBQUAD *)((LPSTR)lpbi + lpbi->biSize);
	pRgb[to] = XAbstractDraw::theirIdealBitmap.bmiColors[to];

	BYTE *bits = (BYTE *)lpbi + lpbi->biSize + PaletteSize(lpbi);
	for (int i = 0; i < size; i++) {
		if (*bits == from)
			*bits = to;
		bits++;
	}
	GlobalUnlock(hdib);
}

HBITMAP BitmapFromDibWithRemap(HANDLE hdib, HPALETTE hpal, BYTE from, BYTE to)
{
	DWORD size = GlobalSize(hdib);
	HANDLE copy = GlobalAlloc(GMEM_MOVEABLE, size);
	void *dest = GlobalLock(copy);
	void *source = GlobalLock(hdib);
	memcpy(dest, source, size);
	GlobalUnlock(hdib);
	GlobalUnlock(copy);
	RemapDibColor(copy, from, to);
	HBITMAP hbm = BitmapFromDib(copy, hpal);
	GlobalFree(copy);
	return hbm;
}

HBITMAP LoadBitmapWithPalette(HINSTANCE instance, const char *name, HPALETTE hpal)
{
	LPBITMAPINFOHEADER lpbi;
	HPALETTE hpalT = NULL;
	HDC hdc;
	HBITMAP hbm;

	HRSRC resource = FindResource(instance, name, RT_BITMAP);
	if (!resource)
		return NULL;
	HGLOBAL hdib = LoadResource(instance, resource);
	if (!hdib)
		return NULL;

	StartWait();

	lpbi = (LPBITMAPINFOHEADER)LockResource(hdib);
	if (!lpbi)
		return NULL;

	hdc = GetDC(NULL);

	if (hpal) {
		hpalT = SelectPalette(hdc, hpal, FALSE);
		RealizePalette(hdc);
	}

	hbm = CreateDIBitmap(hdc, lpbi, (LONG)CBM_INIT, (LPSTR)lpbi + lpbi->biSize + PaletteSize(lpbi),
	                     (LPBITMAPINFO)lpbi, DIB_RGB_COLORS);

	if (hpalT)
		SelectPalette(hdc, hpalT, FALSE);

	ReleaseDC(NULL, hdc);
	FreeResource(hdib);

	EndWait();

	return hbm;
}

HBITMAP BitmapFromDib(HANDLE hdib, HPALETTE hpal)
{
	LPBITMAPINFOHEADER lpbi;
	HPALETTE hpalT = NULL;
	HDC hdc;
	HBITMAP hbm;

	StartWait();

	if (!hdib)
		return NULL;

	lpbi = (LPBITMAPINFOHEADER)GlobalLock(hdib);

	if (!lpbi)
		return NULL;

	hdc = GetDC(NULL);

	if (hpal) {
		hpalT = SelectPalette(hdc, hpal, FALSE);
		RealizePalette(hdc);
	}

	hbm = CreateDIBitmap(hdc, lpbi, (LONG)CBM_INIT, (LPSTR)lpbi + lpbi->biSize + PaletteSize(lpbi),
	                     (LPBITMAPINFO)lpbi, DIB_RGB_COLORS);

	if (hpalT)
		SelectPalette(hdc, hpalT, FALSE);

	ReleaseDC(NULL, hdc);
	GlobalUnlock(hdib);

	EndWait();

	return hbm;
}

BOOL DrawBitmap(HDC hdc, int x, int y, HBITMAP hbm, DWORD rop)
{
	HDC hdcBits;
	BITMAP bm;
	BOOL f;

	if (!hdc || !hbm)
		return FALSE;

	hdcBits = CreateCompatibleDC(hdc);
	GetObject(hbm, sizeof(BITMAP), (LPSTR)&bm);
	HGDIOBJ old = SelectObject(hdcBits, hbm);
	f = BitBlt(hdc, x, y, bm.bmWidth, bm.bmHeight, hdcBits, 0, 0, rop);
	SelectObject(hdcBits, old);
	DeleteDC(hdcBits);

	return f;
}

BOOL StretchBitmap(HDC hdc, int x, int y, int dx, int dy, HBITMAP hbm, DWORD rop)
{
	HDC hdcBits;
	BITMAP bm;
	BOOL f;

	if (!hdc || !hbm)
		return FALSE;

	hdcBits = CreateCompatibleDC(hdc);
	GetObject(hbm, sizeof(BITMAP), (LPSTR)&bm);
	HGDIOBJ old = SelectObject(hdcBits, hbm);
	SetStretchBltMode(hdc, COLORONCOLOR);
	SetStretchBltMode(hdcBits, COLORONCOLOR);
	f = StretchBlt(hdc, x, y, dx, dy, hdcBits, 0, 0, bm.bmWidth, bm.bmHeight, rop);
	SelectObject(hdcBits, old);
	DeleteDC(hdcBits);

	return f;
}

BOOL DibBlt(HDC hdc, int x0, int y0, int dx, int dy, HANDLE hdib, int x1, int y1, LONG rop)
{
	LPBITMAPINFOHEADER lpbi;
	LPSTR pBuf;

	if (!hdib)
		return PatBlt(hdc, x0, y0, dx, dy, rop);

	lpbi = (LPBITMAPINFOHEADER)GlobalLock(hdib);

	if (!lpbi)
		return FALSE;

	pBuf = (LPSTR)lpbi + (WORD)lpbi->biSize + PaletteSize(lpbi);
	SetDIBitsToDevice(hdc, x0, y0, dx, dy, x1, y1, x1, dy, pBuf, (LPBITMAPINFO)lpbi, DIB_RGB_COLORS);

	GlobalUnlock(hdib);
	return TRUE;
}

BOOL StretchDibBlt(HDC hdc, int x, int y, int dx, int dy, HANDLE hdib, int x0, int y0, int dx0, int dy0, LONG rop)
{
	LPBITMAPINFOHEADER lpbi;
	LPSTR pBuf;
	BOOL f;

	if (!hdib)
		return PatBlt(hdc, x, y, dx, dy, rop);

	lpbi = (LPBITMAPINFOHEADER)GlobalLock(hdib);

	if (!lpbi)
		return FALSE;

	pBuf = (LPSTR)lpbi + (WORD)lpbi->biSize + PaletteSize(lpbi);

	f = StretchDIBits(hdc, x, y, dx, dy, x0, y0, dx0, dy0, pBuf, (LPBITMAPINFO)lpbi, DIB_RGB_COLORS, rop);

	GlobalUnlock(hdib);
	return f;
}

DWORD PASCAL lread(int fh, void *pv, DWORD ul)
{
	DWORD ulT = ul;
	BYTE *hp = (BYTE *)pv;

	while (ul > (DWORD)MAXREAD) {
		if (_lread(fh, (LPSTR)hp, (WORD)MAXREAD) != MAXREAD)
			return 0;
		ul -= MAXREAD;
		hp += MAXREAD;
	}
	if (_lread(fh, (LPSTR)hp, (WORD)ul) != (WORD)ul)
		return 0;
	return ulT;
}

DWORD PASCAL lwrite(int fh, void *pv, DWORD ul)
{
	DWORD ulT = ul;
	BYTE *hp = (BYTE *)pv;

	while (ul > MAXREAD) {
		if (_lwrite(fh, (LPSTR)hp, (WORD)MAXREAD) != MAXREAD)
			return 0;
		ul -= MAXREAD;
		hp += MAXREAD;
	}
	if (_lwrite(fh, (LPSTR)hp, (WORD)ul) != (WORD)ul)
		return 0;
	return ulT;
}
