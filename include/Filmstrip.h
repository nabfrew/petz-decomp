// A drawn animation: pictures of 8 bits a pixel in one file (.flm), what is known of each in another (.flh).
// Names of the classes and functions are true, those of fields, parameters and of the three structs guessed.
#ifndef FILMSTRIP_H
#define FILMSTRIP_H

#include "MyString.h"
#include "XDrawPort.h"
#include "XMemory.h"

#include "xdownload.h"

#include "Stack.h"

// The .flh file: a head and one FilmFrame for each picture.
struct FilmRect {
	short left, top, right, bottom;
};

struct FilmFrame {
	FilmRect bounds;	// 0x00
	FilmRect placement;	// 0x08
	char comment[16];	// 0x10
	long flags;		// 0x20  4: last of its group
	long offset;		// 0x24  of the picture in the .flm file
};

struct FilmHead {
	long m_00;		// not used here
	short count;		// 0x04
	short width;		// 0x06
	short height;		// 0x08
	short m_0a;		// not used here
	FilmFrame frames[1];	// 0x0c
};

class Filmstrip : public XDownload, public XAbstractDraw {
public:
	// Both bodies stand in Xflmstrp.cpp, the one file that uses them. With them here Xtexture.cpp (68) gets one
	// static object too many.
	class Data;
	class StInfoLocker;

	Filmstrip(const XLibraryList *libraries);
	virtual ~Filmstrip();
	virtual unsigned char *GetBits() { return GetBits((short)0); }
	virtual void CloseBits();
	virtual XTRect<int, long> GetBounds() const { return GetBounds((short)0); }
	virtual int GetRowBytes() const { return (Width(GetBounds((short)0)) + 3) & ~3; }
	bool GetFilmstripLoaded() const;
	void UnloadFilmstrip();
	void LoadFilmstrip(const char *name);
	void LoadEmptyFilmstrip(const XTSize<int, long> &size);
	XTRect<int, long> GetBounds(short index) const;
	long GetFlags(short index) const;
	XTRect<int, long> GetPlacementBounds(short index) const;
	XTRect<int, long> GetMaxBounds() const;
	short GetCommentIndex(const char *comment) const;
	bool GetComment(short index, char *comment) const;
	int GetCommentCount(short index) const;
	void PushGroup(const char *comment);
	void PushGroup(short index);
	void PushFrame(short index);
	void Reset(bool started);
	void JumpCut(short index);
	short GetIndex() const { return m_index; }	// guessed name
	void SetIndex(short index) { m_index = index; }	// guessed name
	const char *GetLastComment() const { return m_comment; }	// guessed name
	// guessed names, by Sprite_Prop::Start: to the group with this comment, if there is one
	void JumpCut(const char *comment)
	{
		if (GetCommentIndex(comment) >= 0)
			JumpCut(GetCommentIndex(comment));
	}
	int GetCommentCount(const char *comment) const { return GetCommentCount(GetCommentIndex(comment)); }
	XTRect<int, long> GetBounds(const char *comment) const { return GetBounds(GetCommentIndex(comment)); }
	bool Update(XTRect<int, long> &place);
	XTRect<int, long> &MoveFrameRect(XTRect<int, long> &rect, short to, short from) const;
	unsigned char *GetBits(short index);
	void FreeLibraryList();
	void DrawFilmstripImage(short index, XAbstractDraw *port, const XTRect<int, long> *place, const XTRect<int, long> *clip,
		int color, bool mirror);
	void DrawFilmstripImageScaled(XAbstractDraw &, const XTRect<int, long> &, short, int);
	bool GetBitmapInfoHeader(const char *name, BITMAPFILEHEADER &file, BITMAPINFOHEADER &info) const;
	static ErrorType Check8BitBMPNormal(const char *name, bool, bool);
	void LoadBMPFilmstrip(const char *name, int, bool);
	void LoadBMPFilmstrip(XMemory *memory, int, bool);
	void LoadResourceFilmstrip(int, int, bool);
	void InternalLoadNonPetzPalettePix(XMemory *memory);
	void InternalLoadPicture(XMemory *memory, int, bool);
	void RestoreColor();
	void RemapColor(int, int, int);
	static void *MakePetzPix(const char *, short, int, int, bool);
	static void *MakePetzPix(const char *, const char *, int, int, bool);
	void *MakePetzPix(short, int, int, bool);
	XTRect<int, long> GetScaledRect(const XTRect<int, long> &rect, short index) const;
	void LoadJPGFilmstrip(const char *name);
	void LoadJPGFilmstrip(XMemory *memory);
	static bool IsJPG(const char *name);
	static bool IsBMP(const char *name);
	// guessed name, shown to be an inline by Sprite_Prop::RunUpdate (registers)
	Stack *GetStack() const { return m_stack; }
	// guessed name: nothing left on the stack of pictures
	bool GetStackDone() const { return m_stack->IsDone(); }

private:
	Data *m_data;		// 0x0c
	int m_count;		// 0x10  of pictures
	Stack *m_stack;		// 0x14  the pictures still to come
	bool m_started;		// 0x18  a picture was shown
	short m_index;		// 0x1a  the picture shown, -1: none
	char m_comment[256];	// 0x1c  of the last picture that had one
	int m_rate;		// 0x11c  rounds that a picture stays
	int m_wait;		// 0x120
	int m_depth;		// 0x124  bits a pixel
	int m_fileDepth;	// 0x128  bits a pixel in the picture loaded, -1: none
};

#endif
