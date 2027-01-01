// The class XDib, and device independent bitmaps in blocks of XMemory.
//
// Derived from Microsoft's sample program SHOWDIB (DIB.C, Windows 3.1 SDK, 1992): PaletteSize and
// DibNumColors directly; XOpenDIB from a block, XReadDibBitmapInfo, XDibInfo and XBitmapFromDib were made
// from it by the game's authors with XMemory in place of handles. The sample is Microsoft's and not in this
// repository. XDib, XOpenDIB from a file, XRemapDibColor and XResizeDib are the game's own.
#include "PetzCommon.h"
#include "PfVector.h"
#include "XMemory.h"
#include "XDrawPort.h"
#include "Filmstrip.h"
#include "XDib.h"
#include "XStruct.h"
#include "jpeglib.h"

#define BFT_BITMAP 0x4d42	// "BM"

void jpeg_memory_src(jpeg_decompress_struct *cinfo, XMemory *memory);

static XMemory *XReadDibBitmapInfo(XMemory &file);

XDib::XDib() : m_bitmap(0), m_dib(0)
{
}

XDib::~XDib()
{
	Clear();
}

HBITMAP XDib::GetBitmap() const { return m_bitmap; }

void XDib::Clear()
{
	if (m_bitmap) {
		DeleteObject(m_bitmap);
		m_bitmap = 0;
	}
	if (m_dib) {
		GlobalFree(m_dib);
		m_dib = 0;
	}
}

XDib::XDib(const XDib &other) : m_bitmap(0), m_dib(0)
{
	if (other.m_dib) {
		DWORD size = GlobalSize(other.m_dib);
		if (size > 0) {
			HANDLE dib = GlobalAlloc(GMEM_MOVEABLE, size);
			if (dib) {
				void *to = GlobalLock(dib);
				void *from = GlobalLock(other.m_dib);
				if (to && from) {
					memcpy(to, from, size);
					m_dib = dib;
					m_bitmap = BitmapFromDibWithRemap(dib, XDrawPort::theirPalette, 0xfd, 0xf3);
				}
				GlobalUnlock(dib);
				GlobalUnlock(other.m_dib);
			}
		}
		if (!m_bitmap)
			Clear();
	}
}

void XDib::Init(HANDLE dib, ColorTypes background)
{
	Clear();
	if (dib) {
		m_dib = dib;
		m_bitmap = BitmapFromDibWithRemap(dib, XDrawPort::theirPalette, 0xfd, (BYTE)background);
	}
}

bool XDib::Load(ifstream &from)
{
	bool ok = false;
	Clear();
	int mode = from.setmode(ios::binary);
	DWORD size;
	from.read((char *)&size, sizeof(size));
	if (from.good()) {
		m_dib = GlobalAlloc(GMEM_MOVEABLE, size);
		if (m_dib) {
			void *dib = GlobalLock(m_dib);
			from.read((char *)dib, size);
			if (!from.fail() && from.gcount() == (int)size) {
				m_bitmap = BitmapFromDibWithRemap(m_dib, XDrawPort::theirPalette, 0xfd, 0xf3);
				if (m_bitmap)
					ok = true;
			}
			GlobalUnlock(m_dib);
		}
	}
	if (!ok)
		Clear();
	from.setmode(mode);
	return ok;
}

bool XDib::Write(ofstream &to)
{
	bool ok = false;
	int mode = to.setmode(ios::binary);
	if (m_dib) {
		DWORD size = GlobalSize(m_dib);
		void *dib = GlobalLock(m_dib);
		to.write((char *)&size, sizeof(size));
		to.write((char *)dib, size);
		to.flush();
		ok = !to.fail();
		GlobalUnlock(m_dib);
	}
	to.setmode(mode);
	return ok;
}

// The exe has it only inside XOpenDIB.
static XMemory *XReadDibBitmapInfo(XMemory &file)
{
	int off;
	XMemory *hbi = NULL;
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

	off = file.ftell();
	if (sizeof(bf) != file.fread(&bf, 1, sizeof(bf)))
		return NULL;

	// a resource has no file header
	if (bf.bfType != BFT_BITMAP) {
		bf.bfOffBits = 0L;
		file.fseek(off, SEEK_SET);
	}
	if (sizeof(bi) != file.fread(&bi, 1, sizeof(bi)))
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

		file.fseek((LONG)sizeof(BITMAPCOREHEADER) - sizeof(BITMAPINFOHEADER), SEEK_CUR);
		break;

	default:
		return NULL;
	}

	if (bi.biSizeImage == 0)
		bi.biSizeImage = WIDTHBYTES((DWORD)bi.biWidth * bi.biBitCount) * bi.biHeight;
	if (bi.biClrUsed == 0)
		bi.biClrUsed = DibNumColors(&bi);

	hbi = new XMemory;
	hbi->XAllocate((LONG)bi.biSize + nNumColors * sizeof(RGBQUAD), 1);
	lpbi = (LPBITMAPINFOHEADER)hbi->XLock(false, false);
	*lpbi = bi;

	pRgb = (RGBQUAD *)((LPSTR)lpbi + bi.biSize);
	if (nNumColors) {
		if (size == sizeof(BITMAPCOREHEADER)) {
			file.fread(pRgb, 1, nNumColors * sizeof(RGBTRIPLE));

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
			file.fread(pRgb, 1, nNumColors * sizeof(RGBQUAD));
	}

	if (bf.bfOffBits != 0L)
		file.fseek(off + bf.bfOffBits, SEEK_SET);

	hbi->XUnlock();
	return hbi;
}

XMemory *XOpenDIB(XMemory &file)
{
	BITMAPINFOHEADER bi;
	LPBITMAPINFOHEADER lpbi;
	DWORD dwLen = 0;
	DWORD dwBits;
	XMemory *hdib;
	XMemory *h;

	hdib = XReadDibBitmapInfo(file);
	if (!hdib)
		return (XMemory *)-1;
	XDibInfo(hdib, &bi);

	dwBits = bi.biSizeImage;
	dwLen = bi.biSize + (DWORD)PaletteSize(&bi) + dwBits;

	h = new XMemory;
	h->XAllocate(dwLen, 1);
	memcpy(h->XLock(false, false), hdib->XLock(false, false), hdib->GetSize());
	h->XUnlock();
	hdib->XUnlock();
	delete hdib;
	hdib = h;

	if (hdib) {
		lpbi = (LPBITMAPINFOHEADER)hdib->XLock(false, false);
		file.fread((LPSTR)lpbi + (WORD)lpbi->biSize + PaletteSize(lpbi), dwBits, 1);
		hdib->XUnlock();
	}
	return hdib;
}

XMemory *XOpenDIB(const char *name, const XLibraryList *libraries, bool mustThrow)
{
	XMemory file(libraries);
	file.XLoadFromFile(name, "rb", 0, mustThrow);
	if (Filmstrip::IsJPG(name)) {
		jpeg_decompress_struct cinfo;
		jpeg_error_mgr jerr;
		cinfo.err = jpeg_std_error(&jerr);
		jpeg_create_decompress(&cinfo);
		file.XLock(false, false);
		jpeg_memory_src(&cinfo, &file);
		jpeg_read_header(&cinfo, TRUE);

		BITMAPINFOHEADER bi;
		memset(&bi, 0, sizeof(bi));
		bi.biSize = sizeof(bi);
		bi.biWidth = cinfo.image_width;
		bi.biHeight = cinfo.image_height;
		bi.biPlanes = 1;
		bi.biBitCount = 24;
		int row = (bi.biWidth * 3 + 3) & ~3;
		int size = row * bi.biHeight + sizeof(bi);

		XMemory *hdib = new XMemory(libraries);
		hdib->XAllocate(size, 0);
		*(LPBITMAPINFOHEADER)hdib->XLock(false, false) = bi;

		jpeg_start_decompress(&cinfo);
		int length = cinfo.output_width * cinfo.output_components + 10;
		JSAMPARRAY buffer = (*cinfo.mem->alloc_sarray)((j_common_ptr)&cinfo, JPOOL_IMAGE, length, 1);
		while (cinfo.output_scanline < cinfo.output_height) {
			jpeg_read_scanlines(&cinfo, buffer, 1);
			BYTE *to = (BYTE *)hdib->GetPointer() + sizeof(bi) + (cinfo.output_height - cinfo.output_scanline) * row;
			BYTE *from = buffer[0];
			for (unsigned int x = 0; x < cinfo.image_width; x++) {
				*to++ = from[2];
				*to++ = from[1];
				*to++ = from[0];
				from += 3;
			}
		}
		jpeg_finish_decompress(&cinfo);
		jpeg_destroy_decompress(&cinfo);
		hdib->XUnlock();
		file.XUnlock();
		return hdib;
	}
	XMemory *hdib = XOpenDIB(file);
	if (hdib == (XMemory *)-1) {
		SafeStringCopy(XApex::theirErrorParamString1, name, sizeof(XApex::theirErrorParamString1) - 1);
#line 311
		PETZ_THROW(8);
	}
	return hdib;
}

bool XDibInfo(XMemory *hbi, LPBITMAPINFOHEADER lpbi)
{
	if (hbi) {
		*lpbi = *(LPBITMAPINFOHEADER)hbi->XLock(false, false);

		if (lpbi->biSize != sizeof(BITMAPCOREHEADER)) {
			if (lpbi->biSizeImage == 0L)
				lpbi->biSizeImage = WIDTHBYTES(lpbi->biWidth * lpbi->biBitCount) * lpbi->biHeight;

			if (lpbi->biClrUsed == 0L)
				lpbi->biClrUsed = DibNumColors(lpbi);
		}
		hbi->XUnlock();
		return true;
	}
	return false;
}

WORD PaletteSize(const void *pv)
{
	LPBITMAPINFOHEADER lpbi;
	WORD NumColors;

	lpbi = (LPBITMAPINFOHEADER)pv;
	NumColors = DibNumColors(lpbi);

	if (lpbi->biSize == sizeof(BITMAPCOREHEADER))
		return NumColors * sizeof(RGBTRIPLE);
	else
		return NumColors * sizeof(RGBQUAD);
}

WORD DibNumColors(const void *pv)
{
	int bits;
	LPBITMAPINFOHEADER lpbi;
	LPBITMAPCOREHEADER lpbc;

	lpbi = ((LPBITMAPINFOHEADER)pv);
	lpbc = ((LPBITMAPCOREHEADER)pv);

	if (lpbi->biSize != sizeof(BITMAPCOREHEADER)) {
		if (lpbi->biClrUsed != 0)
			return (WORD)lpbi->biClrUsed;
		bits = lpbi->biBitCount;
	}
	else
		bits = lpbc->bcBitCount;

	switch (bits) {
	case 1:
		return 2;
	case 4:
		return 16;
	case 8:
		return 256;
	default:
		return 0;
	}
}

HBITMAP XBitmapFromDib(XMemory *hdib, HPALETTE hpal)
{
	LPBITMAPINFOHEADER lpbi;
	HPALETTE hpalT = NULL;
	HDC hdc;
	HBITMAP hbm;

	lpbi = (LPBITMAPINFOHEADER)hdib->XLock(false, false);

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
	hdib->XUnlock();

	return hbm;
}

void XRemapDibColor(XMemory *hdib, BYTE from, BYTE to)
{
	LPBITMAPINFOHEADER lpbi = (LPBITMAPINFOHEADER)hdib->XLock(false, false);
	int size = lpbi->biSizeImage;
	RGBQUAD *pRgb = (RGBQUAD *)((LPSTR)lpbi + lpbi->biSize);
	pRgb[to] = XAbstractDraw::theirIdealBitmap.bmiColors[to];

	BYTE *bits = (BYTE *)hdib->GetPointer() + lpbi->biSize + PaletteSize(lpbi);
	for (int i = 0; i < size; i++) {
		if (*bits == from)
			*bits = to;
		bits++;
	}
	hdib->XUnlock();
}

void XResizeDib(XMemory *hdib, const XTRect<int, long> &bounds)
{
	LPBITMAPINFOHEADER lpbi = (LPBITMAPINFOHEADER)hdib->XLock(false, false);
	int oldWidth = lpbi->biWidth;
	int width = bounds.right - bounds.left;
	int oldHeight = lpbi->biHeight;
	int height = bounds.bottom - bounds.top;
	int bytes = lpbi->biBitCount / 8;
	BITMAPINFOHEADER bi = *lpbi;
	int row = (bytes * width + 3) & ~3;
	int oldRow = (bytes * oldWidth + 3) & ~3;
	bi.biWidth = width;
	bi.biHeight = height;
	bi.biSizeImage = row * height;
	int start = lpbi->biSize + PaletteSize(lpbi);
	BYTE *oldBits = (BYTE *)hdib->GetPointer() + start;
	BYTE *bits = new BYTE[bi.biSizeImage];
	BYTE *to = bits;
	for (int y = 0; y < height; y++) {
		BYTE *line = oldBits + y * oldHeight / height * oldRow;
		for (int x = 0; x < width; x++) {
			BYTE *from = line + x * oldWidth / width * bytes;
			switch (lpbi->biBitCount) {
			case 32:
				*to++ = *from++;
				*to++ = *from++;
				*to++ = *from++;
				*to++ = *from++;
				break;
			case 24:
				*to++ = *from++;
				*to++ = *from++;
				*to++ = *from++;
				break;
			case 16:
				*to++ = *from++;
				*to++ = *from++;
				break;
			case 8:
				*to++ = *from++;
				break;
			}
		}
		to += row - bytes * width;
	}
	BYTE *head = new BYTE[start];
	memcpy(head, hdib->GetPointer(), start);
	hdib->XUnlock();
	hdib->XAllocate(start + bi.biSizeImage, 0);
	hdib->XLock(false, false);
	memcpy(hdib->GetPointer(), &bi, bi.biSize);
	memcpy((BYTE *)hdib->GetPointer() + bi.biSize, head + bi.biSize, PaletteSize(head));
	memcpy((BYTE *)hdib->GetPointer() + start, bits, bi.biSizeImage);
	delete[] head;
	delete[] bits;
	hdib->XUnlock();
}
