// A picture as a device independent bitmap and as a bitmap of Windows made from it (Xdib.cpp), and the
// functions of WDib.h for blocks of XMemory. Names of functions true, of fields and parameters guessed.
#ifndef XDIB_H
#define XDIB_H

#include "WDib.h"

class XMemory;

// true name; the value names are guessed: what colour 0xfd, the transparent one, becomes
enum ColorTypes { eColor0xF3 = 0xf3 };

class XDib {
public:
	XDib();
	XDib(const XDib &other);
	~XDib();
	void Init(HANDLE dib, ColorTypes background);
	bool Load(ifstream &from);
	bool Write(ofstream &to);
	void Clear();
	HBITMAP GetBitmap() const;

private:
	HBITMAP m_bitmap;	// 0x00
	HANDLE m_dib;		// 0x04
};

XMemory *XOpenDIB(XMemory &file);	// -1 if it is no bitmap
XMemory *XOpenDIB(const char *name, const XLibraryList *libraries, bool mustThrow);
bool XDibInfo(XMemory *hbi, LPBITMAPINFOHEADER lpbi);
HBITMAP XBitmapFromDib(XMemory *hdib, HPALETTE hpal);
void XRemapDibColor(XMemory *hdib, BYTE from, BYTE to);
void XResizeDib(XMemory *hdib, const XTRect<int, long> &bounds);

#endif
