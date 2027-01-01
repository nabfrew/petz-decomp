// Filmstrips: drawn animations, and single pictures (.bmp, .jpg) that are used like one.
#include "PetzCommon.h"
#include "Filmstrip.h"
#include "Stack.h"
#include "XStruct.h"
#include "ShlGlobals.h"
#include "CXRGBColor.h"
#include "WarnErr.h"
#include "WDib.h"
#include "jpeglib.h"

class Filmstrip::Data {
public:
	static Data *Load(const XLibraryList *libraries, const char *name);
	static void MakeUnShareable(Data *&data);
	void Reload();
	unsigned char *GetBits()
	{
		if (!m_bits) {
			m_bits = new XMemory(m_info.GetLibraryList());
			m_bits->XLoadFromFile(m_name, "rb", 0, true);
		}
		return (unsigned char *)m_bits->XLock(false, false);
	}
	Data(const XLibraryList *libraries, const char *name)	// guessed, always put in place
		: m_info(libraries), m_bits(0), m_name(name)
	{
		m_ownLibraries = false;
		m_changed = false;
		m_shared = false;
		m_refs = 1;
	}
	Data(const XTRect<int, long> &bounds, const XTRect<int, long> &placement, int depth);
	~Data()
	{
		if (m_shared)
			RemShared(this);
		FreeBits();
	}
	// guessed: FreeBits, RemoveAt and the count kept in a local; only so ~Filmstrip matches and StInfoLocker is always in place
	void FreeBits() { SafeDelete(m_bits); }
	static void RemoveRef(Data *&data)
	{
		if (data) {
			int refs = --data->m_refs;
			if (refs <= 0) {
				if (refs == 0)
					delete data;
				data = 0;
			}
		}
	}
	// guessed names; Load calls SetSize only with both in place, and is then one line longer than the original (else four)
	static Data *FindShared(const char *name)
	{
		for (int i = s_SharedData.GetSize() - 1; i >= 0; i--) {
			Data *data = s_SharedData[i];
			if (!_stricmp(data->m_name, name))
				return s_SharedData[i];
		}
		return 0;
	}
	static void AddShared(Data *data) { s_SharedData.Append(data); }
	static void RemShared(Data *data)
	{
		for (int i = s_SharedData.GetSize() - 1; i >= 0; i--)
			if (s_SharedData[i] == data) {
				RemoveAt(i);
				break;
			}
		data->m_shared = false;
	}
	static void RemoveAt(int i) { s_SharedData.Remove(i); }
	// guessed names; that such calls stand in MakeUnShareable shows in what else it puts in place
	void LoadInfo(const char *file) { m_info.XLoadFromFile(file, "rb", 0, true); }
	void CloseBits() { m_bits->XUnlock(); }
	void Release() { m_refs--; }	// guessed: one inline call more stands behind the catch block of MakeUnShareable
	FilmHead *GetHead() const { return (FilmHead *)m_info.GetPointer(); }	// guessed name
	// guessed names; two such functions are there, by what is kept in registers
	void FreeOwnLibraryList()
	{
		m_info.FreeLibraryList();
		m_bits->FreeLibraryList();
		m_ownLibraries = true;
	}
	static void FreeLibraryList(Data *&data)
	{
		if (!data->m_ownLibraries) {
			MakeUnShareable(data);
			data->FreeOwnLibraryList();
		}
	}

	XMemory m_info;		// 0x00  the .flh file. A field and no base: the destructor is not virtual
	XMemory *m_bits;	// 0x20  the pictures
	mystring m_name;	// 0x24
	bool m_ownLibraries;	// 0x28  its lists of libraries are freed
	bool m_changed;		// 0x29  the colours are not those of the file
	bool m_shared;		// 0x2a  it stands in s_SharedData
	int m_refs;		// 0x2c

	static pfvector_unsafe<Data *> s_SharedData;
};

// Holds the .flh file locked.
class Filmstrip::StInfoLocker {
public:
	StInfoLocker(Data *data) : m_data(data) { m_data->m_info.XLock(false, false); }
	~StInfoLocker() { m_data->m_info.XUnlock(); }
	FilmHead *operator->() const { return m_data->GetHead(); }	// guessed
private:
	Data *m_data;
};

pfvector_unsafe<Filmstrip::Data *> Filmstrip::Data::s_SharedData(128);

Filmstrip::Data *Filmstrip::Data::Load(const XLibraryList *libraries, const char *name)
{
	char file[260];
	ReplaceExtension(file, name, ".flh");
	Data *data = FindShared(name);
	if (!data) {
		data = new Data(libraries, name);
		try {
			data->LoadInfo(file);
			data->m_shared = true;
		}
		catch (ErrorType) {
			data->m_refs = 0;
			delete data;
			throw;
		}
		AddShared(data);
	} else
		data->m_refs++;
	return data;
}

void Filmstrip::Data::MakeUnShareable(Data *&data)
{
	if (data->m_shared) {
		if (data->m_refs == 1)
			RemShared(data);
		else {
			char file[260];
			Data *own = 0;
			try {
				ReplaceExtension(file, data->m_name, ".flh");
				own = new Data(data->m_info.GetLibraryList(), data->m_name);
				own->LoadInfo(file);
			}
			catch (ErrorType) {
				if (own) {
					own->m_refs = 0;
					delete own;
				}
				throw;
			}
			data->Release();
			data = own;
		}
	}
	data->GetBits();
	data->CloseBits();
}

void Filmstrip::Data::Reload()
{
	if (m_changed) {
		SafeDelete(m_bits);
		m_changed = false;
		GetBits();
		CloseBits();
	}
}

Filmstrip::Data::Data(const XTRect<int, long> &bounds, const XTRect<int, long> &placement, int depth)
	: m_info(0), m_bits(0)
{
	m_ownLibraries = false;
	m_changed = false;
	m_shared = false;
	m_refs = 1;
	m_bits = new XMemory(0);
	m_bits->XAllocate(((Width(bounds) * depth / 8 + 3) & ~3) * Height(bounds), 0);
	m_info.XAllocate(sizeof(FilmHead), 1);
	FilmHead *head = (FilmHead *)m_info.XLock(false, false);
	head->count = 1;
	head->width = bounds.right - bounds.left;
	head->height = bounds.bottom - bounds.top;
	FilmFrame &frame = head->frames[0];
	frame.bounds.left = bounds.left; frame.bounds.top = bounds.top;
	frame.bounds.right = bounds.right; frame.bounds.bottom = bounds.bottom;
	frame.placement.left = placement.left; frame.placement.top = placement.top;
	frame.placement.right = placement.right; frame.placement.bottom = placement.bottom;
	frame.flags = 5;
	frame.offset = 0;
	m_info.XUnlock();
}

// guessed name. That this is a function of its own shows in where the constructor is put in place.
static inline XLibraryList *CloneList(const XLibraryList *libraries) { return libraries ? libraries->Clone() : 0; }

Filmstrip::Filmstrip(const XLibraryList *libraries)
{
	m_libraries = CloneList(libraries);
	m_data = 0; m_count = 0; m_stack = 0; m_started = false; m_index = -1; m_comment[0] = 0; m_rate = 0; m_wait = 0; m_depth = 8; m_fileDepth = -1;
}

Filmstrip::~Filmstrip()
{
	Data::RemoveRef(m_data);
	SafeDelete(m_stack);
}

bool Filmstrip::GetFilmstripLoaded() const
{
	return m_data != 0;
}

void Filmstrip::UnloadFilmstrip()
{
	Data::RemoveRef(m_data);
}

void Filmstrip::LoadFilmstrip(const char *name)
{
	UnloadFilmstrip();
	m_data = Data::Load(m_libraries, name);
	StInfoLocker info(m_data);
	m_count = info->count;
	SafeDelete(m_stack);
	m_stack = new Stack;
	m_stack->InitStack(256);
}

// guessed: in truth surely a function of XTRect itself. That the size comes as one object shows in the order its
// two halves are read in, and the rectangles are filled in place, not returned (see MakeRect)
static inline XTRect<int, long> &SetSize(XTRect<int, long> &rect, const XTSize<int, long> &size)
{
	return rect.Set(0, 0, size.x, size.y);
}

void Filmstrip::LoadEmptyFilmstrip(const XTSize<int, long> &size)
{
	UnloadFilmstrip();
	m_data = new Data(SetSize(XTRect<int, long>(), size), SetSize(XTRect<int, long>(), size), m_depth);
	StInfoLocker info(m_data);
	m_count = info->count;
}

XTRect<int, long> Filmstrip::GetBounds(short index) const
{
	StInfoLocker info(m_data);
	const FilmRect &r = info->frames[max(index, (short)0)].bounds;
	return MakeRect(r.left, r.top, r.right, r.bottom);
}

long Filmstrip::GetFlags(short index) const
{
	StInfoLocker info(m_data);
	return info->frames[max(index, (short)0)].flags;
}

XTRect<int, long> Filmstrip::GetPlacementBounds(short index) const
{
	StInfoLocker info(m_data);
	const FilmRect &r = info->frames[max(index, (short)0)].placement;
	return MakeRect(r.left, r.top, r.right, r.bottom);
}

XTRect<int, long> Filmstrip::GetMaxBounds() const
{
	StInfoLocker info(m_data);
	return MakeRect(0, 0, info->width, info->height);
}

short Filmstrip::GetCommentIndex(const char *comment) const
{
	StInfoLocker info(m_data);
	for (int i = 0; i < m_count; i++)
		if (!strcmp(comment, info->frames[i].comment))
			return i;
	return -1;
}

bool Filmstrip::GetComment(short index, char *comment) const
{
	StInfoLocker info(m_data);
	strcpy(comment, info->frames[max(index, (short)0)].comment);
	return *comment != 0;
}

int Filmstrip::GetCommentCount(short index) const
{
	StInfoLocker info(m_data);
	for (int i = index; i < m_count; i++)
		if (info->frames[i].flags & 4)
			return i - index + 1;
	return 1;
}

void Filmstrip::PushGroup(const char *comment)
{
	if (GetCommentIndex(comment) >= 0)
		PushGroup(GetCommentIndex(comment));
}

void Filmstrip::PushGroup(short index)
{
	m_stack->Compress();
	int end = GetCommentCount(index) + index;
	for (int i = index; i < end; i++)
		m_stack->Push(i);
	if (m_index == -1)
		m_index = index;
}

void Filmstrip::PushFrame(short index)
{
	m_stack->Compress();
	m_stack->Push(index);
}

void Filmstrip::Reset(bool started)
{
	m_stack->Reset();
	m_started = started;
}

void Filmstrip::JumpCut(short index)
{
	m_stack->Reset();
	m_index = index;
}

bool Filmstrip::Update(XTRect<int, long> &place)
{
	char comment[256] = "\0";
	if (m_rate > 0) {
		if (m_wait-- <= 0)
			m_wait = m_rate;
		else
			return true;
	}
	if (m_stack->GetSize() > m_stack->GetPosition()) {
		long next = m_stack->GetNext();
		if (m_started)
			MoveFrameRect(place, next, m_index);
		else
			place = GetBounds(next).SetCenter(place.GetCenter());
		m_index = next;
		m_started = true;
		GetComment(next, comment);
		if (*comment)
			strcpy(m_comment, comment);
		return true;
	}
	m_started = true;
	return false;
}

XTRect<int, long> &Filmstrip::MoveFrameRect(XTRect<int, long> &rect, short to, short from) const
{
	XTRect<int, long> a = GetBounds(from);
	XTRect<int, long> b = GetBounds(to);
	XTPoint<int> d = b.GetTL() - a.GetTL();
	rect.left += d.x; rect.top += d.y;
	rect.right = rect.left - b.left + b.right; rect.bottom = rect.top - b.top + b.bottom;
	return rect;
}

unsigned char *Filmstrip::GetBits(short index)
{
	StInfoLocker info(m_data);
	unsigned char *bits = m_data->GetBits();
	bits += info->frames[max(index, (short)0)].offset;
	return bits;
}

void Filmstrip::CloseBits() { m_data->CloseBits(); }

void Filmstrip::FreeLibraryList()
{
	Data::FreeLibraryList(m_data);
	SafeDelete(m_libraries);
}

void jpeg_memory_src(j_decompress_ptr cinfo, XMemory *memory);

// guessed names
static inline int Pad4(int n)
{
	if (n % 4)
		n += 4 - n % 4;
	return n;
}
static inline XRGBColor_tag GetIdealColor(int index)	// the same in WDraw.cpp, XDrawPort.cpp and XStruct.cpp
{
	XRGBColor_tag color;
	color.red = XAbstractDraw::theirIdealBitmap.bmiColors[index].rgbRed;
	color.green = XAbstractDraw::theirIdealBitmap.bmiColors[index].rgbGreen;
	color.blue = XAbstractDraw::theirIdealBitmap.bmiColors[index].rgbBlue;
	return color;
}
static inline int RampPlace(int r, int g, int b) { return (b & 0xf0) << 4 | g & 0xf0 | (r & 0xf0) >> 4; }

void Filmstrip::DrawFilmstripImage(short index, XAbstractDraw *port, const XTRect<int, long> *place, const XTRect<int, long> *clip, int color, bool mirror)
{
	XTRect<int, long> bounds = GetBounds(index);
	int width = Width(bounds), height = Height(bounds);
	XTRect<int, long> r = *place;
	XTPoint<int> skip = MakePoint(0, 0);
	if (width < Width(r))
		r.right = r.left + width;
	if (height < Height(r))
		r.bottom += height - Height(r);
	if (clip && clip != place) {
		if (r.left < clip->left)
			skip.x = clip->left - r.left;
		if (r.top < clip->top)
			skip.y = clip->top - r.top;
		r.Isect(r, *clip);
		if (r.left >= r.right || r.top >= r.bottom)
			return;
	}
	if (port->GetOrigin().x + r.left < 0) {
		skip.x -= port->GetOrigin().x + r.left;
		r.left = -port->GetOrigin().x;
	}
	if (port->GetOrigin().y + r.top < 0) {
		skip.y -= port->GetOrigin().y + r.top;
		r.top = -port->GetOrigin().y;
	}
	if (Width(port->GetBounds()) < port->GetOrigin().x + r.right)
		r.right = Width(port->GetBounds()) - port->GetOrigin().x;
	if (Height(port->GetBounds()) < port->GetOrigin().y + r.bottom)
		r.bottom = Height(port->GetBounds()) - port->GetOrigin().y;
	if (r.left >= r.right || r.top >= r.bottom)
		return;
	if (skip.x < 0 || skip.x >= width || skip.y < 0 || skip.y >= height)
		return;

	XDrawPort *draw;
	if (m_depth > 8 && (draw = dynamic_cast<XDrawPort *>(port))->GetHiColorBits()) {
		draw->m_a4++;
		int bytes = m_depth / 8;
		int fromRow = (Width(GetBounds()) * bytes + 3) & ~3;
		int toRow = (Width(port->GetBounds()) * bytes + 3) & ~3;
		unsigned char *to = draw->GetHiColorBits() + (Height(port->GetBounds()) - port->GetOrigin().y - r.bottom) * toRow
			+ (port->GetOrigin().x + r.left) * bytes;
		int across = Width(r);
		unsigned char *from = GetBits(index) + (height - Height(r) - skip.y) * fromRow + skip.x * bytes;
		int count = across * bytes;
		if (color == -1) {
			HBRUSH brush = CreateSolidBrush(RGB(255, 0, 255));
			HDC dc = CreateCompatibleDC(0);
			HGDIOBJ oldBitmap = SelectObject(dc, draw->m_bitmap);
			HGDIOBJ oldBrush = SelectObject(dc, brush);
			HGDIOBJ oldPen = SelectObject(dc, GetStockObject(NULL_PEN));
			Rectangle(dc, port->GetOrigin().x + r.left, port->GetOrigin().y + r.top, port->GetOrigin().x + r.right + 1, port->GetOrigin().y + r.bottom + 1);
			SelectObject(dc, oldPen);
			SelectObject(dc, oldBrush);
			SelectObject(dc, oldBitmap);
			DeleteDC(dc);
			for (int y = 0; y < Height(r); y++) {
				memcpy(to, from, count);
				from += fromRow;
				to += toRow;
			}
		} else {
			unsigned char *mark = port->GetBits();
			int markSkip = port->GetRowBytes() - across;
			mark += (Height(port->GetBounds()) - port->GetOrigin().y - r.bottom) * port->GetRowBytes() + port->GetOrigin().x + r.left;
			if (color >= 0 && color < 256)
				color = CXRGBColor(color);
			if (m_depth == 16) {
				short key;
				if (color == -2)
					key = *(short *)(GetBits() + (height - 1) * fromRow) & 0x7fff;
				else
					key = CXRGBColor(color).Make16BitIndex();
				for (int y = 0; y < Height(r); y++) {
					short *s = (short *)from, *d = (short *)to;
					for (int x = across; x > 0; x--) {
						if (*s == key) {
							s++;
							d++;
						} else {
							*d++ = *s++;
							*mark = 0xfd;
						}
						mark++;
					}
					from += fromRow;
					to += toRow;
					mark += markSkip;
				}
			} else if (m_depth == 24) {
				if (color == -2)
					color = *(int *)(GetBits() + (height - 1) * fromRow);
				color &= 0xffffff;
				if (m_fileDepth == 16)
					color &= 0xf8f8f8;
				for (int y = 0; y < Height(r); y++) {
					unsigned char *s = from, *d = to;
					for (int x = across; x > 0; x--) {
						if ((*(int *)s & 0xffffff) == color) {
							s += 3;
							d += 3;
						} else {
							*d++ = *s++;
							*d++ = *s++;
							*d++ = *s++;
							*mark = 0xfd;
						}
						mark++;
					}
					from += fromRow;
					to += toRow;
					mark += markSkip;
				}
			} else if (m_depth == 32) {
				if (color == -2)
					color = *(int *)(GetBits() + (height - 1) * fromRow);
				color &= 0xffffff;
				if (m_fileDepth == 16)
					color &= 0xf8f8f8;
				for (int y = 0; y < Height(r); y++) {
					int *s = (int *)from, *d = (int *)to;
					for (int x = across; x > 0; x--) {
						if (*s == color) {
							s++;
							d++;
						} else {
							*d++ = *s++;
							*mark = 0xfd;
						}
						mark++;
					}
					from += fromRow;
					to += toRow;
					mark += markSkip;
				}
			}
		}
		CloseBits();
		return;
	}

	int toRow = port->GetRowBytes();
	int offset = (Height(port->GetBounds()) - port->GetOrigin().y - r.bottom) * toRow + port->GetOrigin().x + r.left;
	int fromRow = (Width(GetBounds(index)) + 3) & ~3;
	unsigned char *to = port->GetBits() + offset;
	int down = Height(r), across = Width(r);
	int toSkip = port->GetRowBytes() - across;
	unsigned char *from = GetBits(index);
	if (color < -2)
		color = CXRGBColor(color).GetPaletteIndex();
	unsigned char key = color < 0 ? 0 : XDrawPort::MapColor(color);
	if (color == -2)
		key = from[(down - 1) * fromRow];
	if (color < 0 && color != -2) {
		if (mirror) {
			unsigned char *s = from + across - 1;
			for (int y = down; y > 0; y--) {
				for (int x = across; x > 0; x--)
					*to++ = *s--;
				to += toSkip;
				s += fromRow + across;
			}
		} else {
			unsigned char *s = from + (height - down - skip.y) * fromRow + skip.x;
			for (int y = down; y > 0; y--) {
				for (int x = across; x > 0; x--)
					*to++ = *s++;
				to += toSkip;
				s += fromRow - across;
			}
		}
	} else if (mirror) {
		unsigned char *s = from + across - 1;
		for (int y = down; y > 0; y--) {
			for (int x = across; x > 0; x--) {
				if (*s != key)
					*to = *s;
				to++;
				s--;
			}
			to += toSkip;
			s += fromRow + across;
		}
	} else {
		unsigned char *s = from + (height - down - skip.y) * fromRow + skip.x;
		for (int y = down; y > 0; y--) {
			for (int x = across; x > 0; x--) {
				if (*s != key)
					*to = *s;
				to++;
				s++;
			}
			to += toSkip;
			s += fromRow - across;
		}
	}
	port->CloseBits();
	CloseBits();
}

void Filmstrip::DrawFilmstripImageScaled(XAbstractDraw &port, const XTRect<int, long> &place, short number, int color)
{
	short index = number < 0 ? m_index : number;
	XTRect<int, long> bounds = GetBounds(index);
	int width = Width(bounds), height = Height(bounds);
	XTRect<int, long> r = GetScaledRect(place, index);
	XDrawPort *draw = dynamic_cast<XDrawPort *>(&port);
	int bytes = m_depth > 8 ? m_depth / 8 : 1;
	int fromRow = (width * bytes + 3) & ~3;
	int toRow = port.GetRowBytes();
	int offset = (Height(port.GetBounds()) - port.GetOrigin().y - r.bottom) * toRow + port.GetOrigin().x + r.left;
	unsigned char *to = (m_depth > 8 ? draw->GetHiColorBits() : port.GetBits()) + offset * bytes;
	unsigned char *from = GetBits(index);
	int across = Width(r), down = Height(r);
	int skip = ((Width(port.GetBounds()) * bytes + 3) & ~3) - across * bytes;
	if (m_depth > 8) {
		switch (m_depth) {
		case 32: {
			for (int y = 0; y < down; y++) {
				unsigned char *row = from + y * height / down * fromRow;
				for (int x = 0; x < across; x++) {
					unsigned char *s = row + x * width / across * bytes;
					*to++ = *s++;
					*to++ = *s++;
					*to++ = *s++;
					*to++ = *s++;
				}
				to += skip;
			}
			break;
		}
		case 24: {
			for (int y = 0; y < down; y++) {
				unsigned char *row = from + y * height / down * fromRow;
				for (int x = 0; x < across; x++) {
					unsigned char *s = row + x * width / across * bytes;
					*to++ = *s++;
					*to++ = *s++;
					*to++ = *s++;
				}
				to += skip;
			}
			break;
		}
		case 16: {
			for (int y = 0; y < down; y++) {
				unsigned char *row = from + y * height / down * fromRow;
				for (int x = 0; x < across; x++) {
					unsigned char *s = row + x * width / across * bytes;
					*to++ = *s++;
					*to++ = *s++;
				}
				to += skip;
			}
			break;
		}
		}
	} else if (color == -1) {
		for (int y = 0; y < down; y++) {
			unsigned char *row = from + y * height / down * fromRow;
			for (int x = 0; x < across; x++)
				*to++ = row[x * width / across];
			to += skip;
		}
	} else {
		unsigned char key = color < 0 ? 0 : XDrawPort::MapColor(color);
		for (int y = 0; y < down; y++) {
			unsigned char *row = from + y * height / down * fromRow;
			for (int x = 0; x < across; x++) {
				unsigned char *s = row + x * width / across;
				if (*s != key)
					*to = *s;
				to++;
			}
			to += skip;
		}
	}
	port.CloseBits();
	CloseBits();
}

bool Filmstrip::GetBitmapInfoHeader(const char *name, BITMAPFILEHEADER &file, BITMAPINFOHEADER &info) const
{
	XMemory memory(m_libraries);
	if (memory.XLoadFromFile(name, "rb", 0, false))
		return false;
	unsigned char *p = (unsigned char *)memory.XLock(false, false);
	if (memory.GetSize() < sizeof(BITMAPFILEHEADER) + sizeof(BITMAPINFOHEADER)) {
		memset(&file, 0, sizeof(file));
		memset(&info, 0, sizeof(info));
		memory.XUnlock();
		return false;
	}
	file = *(BITMAPFILEHEADER *)p;
	info = *(BITMAPINFOHEADER *)(p + sizeof(BITMAPFILEHEADER));
	memory.XUnlock();
	return file.bfType == 0x4d42;
}

ErrorType Filmstrip::Check8BitBMPNormal(const char *name, bool warn, bool raise)
{
	Filmstrip film(0);
	XMemory memory(0);
	ErrorType error;
	try {
		error = memory.XLoadFromFile(name, "rb", 0, raise);
	}
	catch (ErrorType) {
		if (warn)
			WarnErr::WarningMessageString(XApex::theirError, name, 0x15ad, 0x1589, WARNERR_DEFAULT_STYLE, false);
#line 1421
		PETZ_THROW(XApex::theirError);
	}
	if (error) {
		if (warn)
			WarnErr::WarningMessageString(error, name, 0x15ad, 0x1589, WARNERR_DEFAULT_STYLE, true);
		return error;
	}
	if (IsJPG(name)) {
		try {
			jpeg_decompress_struct cinfo;
			jpeg_error_mgr err;
			cinfo.err = jpeg_std_error(&err);
			jpeg_create_decompress(&cinfo);
			memory.XLock(false, false);
			jpeg_memory_src(&cinfo, &memory);
			jpeg_read_header(&cinfo, TRUE);
			return eNoError;
		}
		catch (ErrorType) {
			if (warn)
				WarnErr::WarningMessageString((ErrorType)0x41, name, 0x15ad, 0x1589, WARNERR_DEFAULT_STYLE, true);
			XApex::ClearError();
			if (raise) {
				SafeStringCopy(XApex::theirErrorParamString1, name, 0x3ff);
#line 1453
				PETZ_THROW(0x41);
			}
			return (ErrorType)0x41;
		}
	}
	unsigned char *p = (unsigned char *)memory.XLock(false, false);
	if (memory.GetSize() < sizeof(BITMAPFILEHEADER) + sizeof(BITMAPINFOHEADER)) {
		memory.XUnlock();
		if (warn)
			WarnErr::WarningMessageString((ErrorType)0x41, name, 0x15ad, 0x1589, WARNERR_DEFAULT_STYLE, true);
		return (ErrorType)0x41;
	}
	BITMAPFILEHEADER file = *(BITMAPFILEHEADER *)p;
	BITMAPINFOHEADER info = *(BITMAPINFOHEADER *)(p + sizeof(BITMAPFILEHEADER));
	memory.XUnlock();
	if (file.bfType != 0x4d42) {
		if (warn)
			WarnErr::WarningMessageString((ErrorType)0x41, name, 0x15ad, 0x1589, WARNERR_DEFAULT_STYLE, true);
		error = (ErrorType)0x41;
	} else if (info.biCompression != BI_RGB) {
		if (warn)
			WarnErr::WarningMessageString((ErrorType)0x40, name, 0x15ad, 0x1589, WARNERR_DEFAULT_STYLE, true);
		error = (ErrorType)0x40;
	} else if (info.biPlanes != 1 || info.biBitCount < 8) {
		if (warn)
			WarnErr::WarningMessageString((ErrorType)0x3f, name, 0x15ad, 0x1589, WARNERR_DEFAULT_STYLE, true);
		error = (ErrorType)0x3f;
	}
	if (raise && error) {
		SafeStringCopy(XApex::theirErrorParamString1, name, 0x3ff);
#line 1503
		PETZ_THROW(error);
	}
	return error;
}

void Filmstrip::LoadBMPFilmstrip(const char *name, int color, bool any)
{
	if (IsJPG(name))
		LoadJPGFilmstrip(name);
	else {
		UnloadFilmstrip();
		XMemory memory(m_libraries);
		memory.XLoadFromFile(name, "rb", 0, true);
		InternalLoadPicture(&memory, color, any);
	}
}

void Filmstrip::LoadBMPFilmstrip(XMemory *memory, int color, bool any)
{
	char *p = (char *)memory->XLock(false, false);
	if (p[0] == 'B' && p[1] == 'M') {
		memory->XUnlock();
		UnloadFilmstrip();
		InternalLoadPicture(memory, color, any);
	} else {
		memory->XUnlock();
		LoadJPGFilmstrip(memory);
	}
}

void Filmstrip::LoadResourceFilmstrip(int id, int color, bool any)
{
	XMemory memory(0);
	HGLOBAL resource = 0;
	UnloadFilmstrip();
	try {
		HRSRC place = FindResource(g_ShlGlobals->m_instance, MAKEINTRESOURCE(id), RT_BITMAP);
		if (!place) {
			sprintf(XApex::theirErrorParamString1, "%ld", id);
#line 1558
			PETZ_THROW(4);
		}
		resource = LoadResource(g_ShlGlobals->m_instance, place);
#line 1561
		if (!resource) { sprintf(XApex::theirErrorParamString1, "%ld", id); PETZ_THROW(5); }
		DWORD size = SizeofResource(g_ShlGlobals->m_instance, place);
		memory.XAllocate(size + sizeof(BITMAPFILEHEADER), 0);
		char *to = (char *)memory.XLock(false, false);
		memcpy(to + sizeof(BITMAPFILEHEADER), LockResource(resource), size);
		memory.XUnlock();
		FreeResource(resource);
		InternalLoadPicture(&memory, color, any);
	}
	catch (ErrorType) {
		if (resource)
			FreeResource(resource);
#line 1580
		PETZ_THROW(XApex::theirError);
	}
}

void Filmstrip::InternalLoadNonPetzPalettePix(XMemory *memory)
{
	unsigned char *file = (unsigned char *)memory->XLock(false, false);
	BITMAPINFOHEADER *info = (BITMAPINFOHEADER *)(file + sizeof(BITMAPFILEHEADER));
	XTRect<int, long> bounds;
	bounds.left = 0;
	bounds.top = 0;
	bounds.right = info->biWidth;
	bounds.bottom = info->biHeight;
	XMemory colors(0);
	int height = info->biHeight, width = info->biWidth;
	m_fileDepth = info->biBitCount;
	m_depth = g_ShlGlobals->m_screenDepth;
	m_data = new Data(bounds, bounds, m_depth);
	int fromRow = (info->biBitCount * width / 8 + 3) & ~3;
	int toRow = (m_depth * width / 8 + 3) & ~3;
	if (m_depth == 8) {
		unsigned char *from = (unsigned char *)memory->GetPointer() + sizeof(BITMAPFILEHEADER) + sizeof(BITMAPINFOHEADER);
		unsigned char *to = GetBits();
		switch (info->biBitCount) {
		case 32: {
			for (int y = height; y > 0; y--) {
				unsigned char *s = from, *d = to;
				for (int x = width; x > 0; x--) {
					int place = (*s++ & 0xf0) << 4;
					place |= *s++ & 0xf0;
					place |= *s++ >> 4;
					s++;
					*d++ = XDrawPort::sITable[place];
				}
				from += fromRow;
				to += toRow;
			}
			break;
		}
		case 24: {
			for (int y = height; y > 0; y--) {
				unsigned char *s = from, *d = to;
				for (int x = width; x > 0; x--) {
					int place = (*s++ & 0xf0) << 4;
					place |= *s++ & 0xf0;
					place |= *s++ >> 4;
					*d++ = XDrawPort::sITable[place];
				}
				from += fromRow;
				to += toRow;
			}
			break;
		}
		case 16: {
			for (int y = height; y > 0; y--) {
				short *s = (short *)from;
				unsigned char *d = to;
				for (int x = width; x > 0; x--) {
					short c = *s++;
					short rg = c >> 9 & 0x3c | c & 0x3c0;
					rg >>= 2;
					*d++ = XDrawPort::sITable[rg | (c & 0x1e) << 7];
				}
				from += fromRow;
				to += toRow;
			}
			break;
		}
		}
	} else if (g_ShlGlobals->m_screenDepth == info->biBitCount) {
		int size = fromRow * height;
		memcpy(GetBits(), (unsigned char *)memory->GetPointer() + sizeof(BITMAPFILEHEADER) + sizeof(BITMAPINFOHEADER), size);
		switch (info->biBitCount) {
		case 32: {
			int n = width * height;
			int *p = (int *)GetBits();
			for (; n > 0; n--)
				*p++ &= 0xffffff;
			break;
		}
		case 16: {
			int n = ((width * 2 + 3) & ~3) / 2 * height;
			short *p = (short *)GetBits();
			for (; n > 0; n--)
				*p++ &= 0x7fff;
			break;
		}
		}
	} else {
		int midRow = (width * 3 * 8 / 8 + 3) & ~3;
		int size = midRow * height;
		colors.XAllocate(size, 0);
		unsigned char *to = (unsigned char *)colors.XLock(false, false);
		unsigned char *from;
		switch (info->biBitCount) {
		case 8: {
			int count = info->biClrUsed;
			if (!count)
				count = 256;
			unsigned char *p = (unsigned char *)memory->GetPointer();
			from = p + count * 4 + sizeof(BITMAPFILEHEADER) + sizeof(BITMAPINFOHEADER);
			for (int y = height; y > 0; y--) {
				unsigned char *s = from, *d = to;
				for (int x = width; x > 0; x--) {
					*d++ = p[*s * 4 + 0x36];
					*d++ = p[*s * 4 + 0x37];
					*d++ = p[*s * 4 + 0x38];
					s++;
				}
				from += fromRow;
				to += midRow;
			}
			break;
		}
		case 16: {
			from = (unsigned char *)memory->GetPointer() + sizeof(BITMAPFILEHEADER) + sizeof(BITMAPINFOHEADER);
			for (int y = height; y > 0; y--) {
				short *s = (short *)from;
				unsigned char *d = to;
				for (int x = width; x > 0; x--) {
					short c = *s++;
					*d++ = c << 3;
					*d++ = c >> 2 & 0xf8;
					*d++ = c >> 7 & 0xf8;
				}
				from += fromRow;
				to += midRow;
			}
			break;
		}
		case 24:
			memcpy(to, (unsigned char *)memory->GetPointer() + sizeof(BITMAPFILEHEADER) + sizeof(BITMAPINFOHEADER), size);
			break;
		case 32: {
			from = (unsigned char *)memory->GetPointer() + sizeof(BITMAPFILEHEADER) + sizeof(BITMAPINFOHEADER);
			for (int y = height; y > 0; y--) {
				unsigned char *s = from, *d = to;
				for (int x = width; x > 0; x--) {
					*d++ = *s++;
					*d++ = *s++;
					*d++ = *s++;
					s++;
				}
				from += fromRow;
				to += midRow;
			}
			break;
		}
		}
		from = (unsigned char *)colors.GetPointer();
		to = GetBits();
		fromRow = midRow;
		toRow = (m_depth * width / 8 + 3) & ~3;
		switch (g_ShlGlobals->m_screenDepth) {
		case 32: {
			for (int y = height; y > 0; y--) {
				unsigned char *s = from, *d = to;
				for (int x = width; x > 0; x--) {
					*d++ = *s++;
					*d++ = *s++;
					*d++ = *s++;
					*d++ = 0;
				}
				from += fromRow;
				to += toRow;
			}
			break;
		}
		case 24:
			memcpy(to, from, size);
			break;
		case 16: {
			for (int y = height; y > 0; y--) {
				unsigned char *s = from;
				short *d = (short *)to;
				for (int x = width; x > 0; x--) {
					int c = *(int *)s & 0xffffff;
					s += 3;
					*d++ = (c >> 6 & 0x3e0) + (c >> 3 & 0x1f) + (c >> 9 & 0x7c00);
				}
				from += fromRow;
				to += toRow;
			}
			break;
		}
		}
	}
}

void Filmstrip::InternalLoadPicture(XMemory *file, int color, bool any)
{
	XMemory memory(m_libraries);
	m_count = 1;
	BITMAPINFOHEADER info = *(BITMAPINFOHEADER *)((char *)file->XLock(false, false) + sizeof(BITMAPFILEHEADER));
	XTRect<int, long> bounds = MakeRect(0, 0, info.biWidth, info.biHeight);
	file->XUnlock();
	if (info.biBitCount > 8) {
		InternalLoadNonPetzPalettePix(file);
		return;
	}
	if (!any && g_ShlGlobals->m_screenDepth > 8) {
		int count = info.biClrUsed;
		if (count == 0 || count > 228)
			count = 228;
		BITMAPINFO *picture = (BITMAPINFO *)((char *)file->XLock(false, false) + sizeof(BITMAPFILEHEADER));
		for (int i = 10; i < count; i++) {
			int j;
			for (j = 0; j < 256; j++)
				if (picture->bmiColors[i].rgbRed == theirIdealBitmap.bmiColors[j].rgbRed && picture->bmiColors[i].rgbGreen == theirIdealBitmap.bmiColors[j].rgbGreen
					&& picture->bmiColors[i].rgbBlue == theirIdealBitmap.bmiColors[j].rgbBlue)
					break;
			if (j == 256) {
				InternalLoadNonPetzPalettePix(file);
				return;
			}
		}
	}
	int row = Pad4(bounds.right);
	int size = bounds.bottom * row;
	memory.XAllocate(size + 10, 0);
	unsigned char *bits = (unsigned char *)memory.XLock(false, false);
	BITMAPINFOHEADER *dib = (BITMAPINFOHEADER *)((char *)file->XLock(false, false) + sizeof(BITMAPFILEHEADER));
	if (dib->biPlanes == 1 && dib->biBitCount == 8) {
		RGBQUAD *colors = (RGBQUAD *)(dib + 1);
		unsigned char *to = bits;
		unsigned char *from = (unsigned char *)dib + PaletteSize(dib) + dib->biSize;
		int width = dib->biWidth;
		int fromRow = Pad4(width), count = Pad4(width);
		for (int y = dib->biHeight; y > 0; y--) {
			unsigned char *s = from;
			for (int x = count; x; x--) {
				unsigned char c = *s;
				XRGBColor_tag ideal = GetIdealColor(c);
				if (c != 0 && c != 255 && colors[c].rgbRed == ideal.red && colors[c].rgbGreen == ideal.green && colors[c].rgbBlue == ideal.blue) {
					*to++ = c;
					s++;
				} else {
					s++;
					*to++ = XDrawPort::sITable[RampPlace(colors[c].rgbRed, colors[c].rgbGreen, colors[c].rgbBlue)];
				}
			}
			from += fromRow;
		}
		file->XUnlock();
		XTRect<int, long> r = bounds;
		if (color < 0 || color > 255) {
			m_data = new Data(r, bounds, m_depth);
			memcpy(GetBits(), bits, size);
			CloseBits();
			memory.XUnlock();
		} else {
			unsigned char empty = XDrawPort::MapColor(color);
			if (row != bounds.right) {
				int pad = row - bounds.right;
				unsigned char *p = bits + bounds.right;
				for (int y = bounds.bottom; y; y--) {
					for (int x = 0; x < pad; x++)
						*p++ = empty;
					p += row - pad;
				}
			}
			bits[bounds.bottom * row + 2] = empty + 1;
			int n = 0;
			unsigned char *p = bits;
			while (*p++ == empty)
				n++;
			r.bottom = bounds.bottom - n / row;
			if (n >= bounds.bottom * row)
				r.Set(0, 0, 0, 0);
			else {
				n = 0;
				p = bits + (bounds.bottom - bounds.top) * row - 1;
				while (*p-- == empty)
					n++;
				r.top = bounds.top + n / row;
				int down = r.bottom - r.top;
				int x;
				for (x = 0; x < row; x++) {
					p = bits + (bounds.bottom - r.bottom) * row + x;
					for (int y = down; y; y--) {
						if (*p != empty) {
							r.left = x;
							x = row;
							break;
						}
						p += row;
					}
				}
				for (x = row - 1; x >= 0; x--) {
					p = bits + (bounds.bottom - r.bottom) * row + x;
					for (int y = down; y; y--) {
						if (*p != empty) {
							r.right = x + 1;
							x = -1;
							break;
						}
						p += row;
					}
				}
			}
			int width = Width(r);
			if (width % 4)
				width += 4 - width % 4;
			m_data = new Data(r, bounds, m_depth);
			unsigned char *place = GetBits();
			for (int y = Height(r) - 1; y >= 0; y--)
				memcpy(place + y * width, bits + (y - r.bottom + bounds.bottom) * row + r.left, width);
			CloseBits();
			memory.XUnlock();
		}
	} else {
		file->XUnlock();
#line 2086
		SafeStringCopy(XApex::theirErrorParamString1, "(Not 8 bit art)", 0x3ff); PETZ_THROW(9);
	}
}

void Filmstrip::RestoreColor()
{
	m_data->Reload();
}

void Filmstrip::RemapColor(int from, int to, int count)
{
	m_data->Reload();
	Data::MakeUnShareable(m_data);
	unsigned char *bits = GetBits();
	long size = m_data->m_bits->GetSize();
	m_data->m_changed = true;
	for (int i = 0; i < count; i++) {
		unsigned char old = XDrawPort::MapColor(from + i);
		unsigned char color = XDrawPort::MapColor(to + i);
		for (unsigned char *p = bits + size - 1; p >= bits; p--)
			if (*p == old)
				*p = color;
	}
	CloseBits();
}

void *Filmstrip::MakePetzPix(const char *name, short index, int back, int color, bool mirror)
{
	Filmstrip film(0);
	void *picture = 0;
	if (*name) {
		try {
			film.LoadFilmstrip(name);
			picture = film.MakePetzPix(index, back, color, mirror);
		}
		catch (ErrorType) {
			picture = 0;
			XApex::ClearError();
		}
	}
	return picture;
}

void *Filmstrip::MakePetzPix(const char *name, const char *comment, int back, int color, bool mirror)
{
	Filmstrip film(0);
	void *picture = 0;
	if (*name) {
		try {
			film.LoadFilmstrip(name);
			picture = film.MakePetzPix(film.GetCommentIndex(comment), back, color, mirror);
		}
		catch (ErrorType) {
			picture = 0;
			XApex::ClearError();
		}
	}
	return picture;
}

void *Filmstrip::MakePetzPix(short index, int back, int color, bool mirror)
{
	XDrawPort port;
	XTRect<int, long> bounds = GetBounds(index);
	bounds.ZeroBase();
	port.XInitPort(&bounds, 8, false, true, false);
	if (back >= 0)
		port.XFillRect(bounds, back);
	DrawFilmstripImage(index, &port, &bounds, 0, color, mirror);
	return port.MakePictureFromBuffer(bounds);
}

XTRect<int, long> Filmstrip::GetScaledRect(const XTRect<int, long> &place, short index) const
{
	XTRect<int, long> rect = place;
	if (index < 0)
		index = m_index;
	XTRect<int, long> bounds = GetBounds(index);
	int width = Width(bounds), height = Height(bounds);
	if (Height(rect) * width > Width(rect) * height) {
		int size = Width(rect) * height / width;
		rect.top = (rect.bottom + rect.top) / 2 - size / 2;
		rect.bottom = rect.top + size;
	} else {
		int size = Height(rect) * width / height;
		rect.left = (rect.right + rect.left) / 2 - size / 2;
		rect.right = rect.left + size;
	}
	return rect;
}

// After the file source of the JPEG library (jdatasrc.c); the names of the struct and its fields are guessed.
struct MemorySource {
	jpeg_source_mgr pub;
	XMemory *memory;	// 0x1c: the whole file
	long position;		// 0x20
	boolean start_of_file;	// 0x24: set, never read
};

static void init_source(j_decompress_ptr cinfo)
{
	((MemorySource *)cinfo->src)->start_of_file = TRUE;
}

static boolean fill_input_buffer(j_decompress_ptr cinfo)
{
	MemorySource *src = (MemorySource *)cinfo->src;
	src->pub.next_input_byte = (JOCTET *)src->memory->GetPointer();
	src->pub.bytes_in_buffer = src->memory->GetSize();
	src->start_of_file = FALSE;
	return TRUE;
}

static void skip_input_data(j_decompress_ptr cinfo, long count)
{
	MemorySource *src = (MemorySource *)cinfo->src;
	src->position += count;
	src->pub.next_input_byte += count;
	src->pub.bytes_in_buffer -= count;
}

static void term_source(j_decompress_ptr)
{
}

void jpeg_memory_src(j_decompress_ptr cinfo, XMemory *memory)
{
	if (!cinfo->src)
		cinfo->src = (jpeg_source_mgr *)(*cinfo->mem->alloc_small)((j_common_ptr)cinfo, JPOOL_PERMANENT, sizeof(MemorySource));
	MemorySource *src = (MemorySource *)cinfo->src;
	src->pub.init_source = init_source;
	src->pub.fill_input_buffer = fill_input_buffer;
	src->pub.skip_input_data = skip_input_data;
	src->pub.resync_to_restart = jpeg_resync_to_restart;
	src->pub.term_source = term_source;
	src->pub.bytes_in_buffer = 0;
	src->pub.next_input_byte = NULL;
	src->memory = memory;
	src->position = 0;
}

void Filmstrip::LoadJPGFilmstrip(const char *name)
{
	XMemory memory(0);
	memory.XLoadFromFile(name, "rb", 0, true);
	LoadJPGFilmstrip(&memory);
}

// guessed, as in WDraw.cpp. That two inline calls stand behind `new Data` in LoadJPGFilmstrip is shown by the inliner's
// count (only so RemShared is called); that they are SetSize and this one is not
static inline int PadRow(int n) { return (n + 3) & ~3; }

void Filmstrip::LoadJPGFilmstrip(XMemory *memory)
{
	jpeg_decompress_struct cinfo;
	jpeg_error_mgr err;
	UnloadFilmstrip();
	m_count = 1;
	cinfo.err = jpeg_std_error(&err);
	jpeg_create_decompress(&cinfo);
	memory->XLock(false, false);
	jpeg_memory_src(&cinfo, memory);
	jpeg_read_header(&cinfo, TRUE);
	m_depth = g_ShlGlobals->m_screenDepth;
	m_fileDepth = 24;
	XTRect<int, long> bounds;
	SetSize(bounds, XTSize<int, long>(cinfo.image_width, cinfo.image_height));
	m_data = new Data(bounds, bounds, m_depth);
	jpeg_start_decompress(&cinfo);
	JSAMPARRAY rows = (*cinfo.mem->alloc_sarray)((j_common_ptr)&cinfo, JPOOL_IMAGE, cinfo.output_width * cinfo.output_components + 10, 1);
	while (cinfo.output_scanline < cinfo.output_height) {
		int row = m_depth * cinfo.output_width / 8;
		jpeg_read_scanlines(&cinfo, rows, 1);
		unsigned char *to = GetBits();
		to += (cinfo.output_height - cinfo.output_scanline) * PadRow(row);
		unsigned char *from = rows[0];
		switch (m_depth) {
		case 8: {
			for (JDIMENSION x = 0; x < cinfo.image_width; x++) {
				int place = *from++ >> 4;
				place |= *from++ & 0xf0;
				place |= (*from++ & 0xf0) << 4;
				*to++ = XDrawPort::sITable[place];
			}
			break;
		}
		case 16: {
			for (JDIMENSION x = 0; x < cinfo.image_width; x++) {
				int c = *(int *)from & 0xffffff;
				*(short *)to = (c >> 6 & 0x3e0) + (c >> 19 & 0x1f) + ((c & 0xf8) << 7);
				to += 2;
				from += 3;
			}
			break;
		}
		case 24: {
			for (JDIMENSION x = 0; x < cinfo.image_width; x++) {
				*to++ = from[2];
				*to++ = from[1];
				*to++ = from[0];
				from += 3;
			}
			break;
		}
		case 32: {
			for (JDIMENSION x = 0; x < cinfo.image_width; x++) {
				*to++ = from[2];
				*to++ = from[1];
				*to++ = from[0];
				to++;
				from += 3;
			}
			break;
		}
		}
	}
	jpeg_finish_decompress(&cinfo);
	jpeg_destroy_decompress(&cinfo);
}


bool Filmstrip::IsJPG(const char *name)
{
	const char *dot = strrchr(name, '.');
	return dot && (!strnicmp(dot, ".jpg", 4) || !strnicmp(dot, ".jpeg", 5));
}

bool Filmstrip::IsBMP(const char *name)
{
	const char *dot = strrchr(name, '.');
	return dot && !strnicmp(dot, ".bmp", 4);
}
