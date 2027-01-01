#include "PetzCommon.h"
#include "XTexture.h"
#include "XCustomRemaping.h"
#include "XTColorRamps.h"
#include "Filmstrip.h"
#include <string.h>

unsigned char XCustomRemaping::mSingleColorLookup[10][10] = {
	{ 0, 1, 1, 2, 2, 3, 3, 4, 4, 5 },
	{ 0, 1, 1, 2, 3, 3, 4, 5, 5, 6 },
	{ 0, 1, 2, 2, 3, 4, 5, 6, 6, 7 },
	{ 0, 1, 2, 3, 4, 5, 5, 6, 7, 8 },
	{ 0, 1, 2, 3, 4, 5, 6, 7, 8, 9 },
	{ 1, 2, 3, 4, 5, 5, 6, 7, 8, 9 },
	{ 2, 3, 4, 4, 5, 6, 7, 7, 8, 9 },
	{ 3, 4, 4, 5, 6, 6, 7, 8, 8, 9 },
	{ 4, 5, 5, 6, 6, 7, 7, 8, 8, 9 },
	{ 5, 5, 6, 6, 7, 7, 8, 8, 9, 9 },
};

unsigned char XCustomRemaping::mMultiColorLookup[10][10] = {
	{ 0, 0, 0, 1, 1, 1, 2, 2, 2, 2 },
	{ 1, 1, 1, 1, 2, 2, 3, 3, 4, 4 },
	{ 2, 2, 2, 2, 2, 3, 4, 4, 5, 6 },
	{ 3, 3, 3, 3, 4, 5, 5, 6, 7, 8 },
	{ 4, 4, 4, 4, 4, 5, 6, 7, 8, 9 },
	{ 5, 6, 6, 7, 7, 8, 8, 8, 9, 9 },
	{ 5, 5, 6, 6, 7, 7, 8, 8, 9, 9 },
	{ 6, 6, 6, 7, 7, 7, 8, 8, 9, 9 },
	{ 6, 5, 5, 6, 6, 7, 7, 8, 8, 9 },
	{ 7, 7, 7, 8, 8, 8, 8, 9, 9, 9 },
};

pfvector<XTSmartPtr<XTexture::XTiled *>, const char *> XTexture::XTiled::s_XTiledTextures;

XTextureSpec::XTextureSpec(const char *name, int width, int height, bool plain, int ramp)
	: m_plain(plain), m_ramp(ramp)
{
	m_bounds = MakeRect(0, 0, width, height);
	m_rowBytes = (width + 3) & ~3;
	strcpy(m_name, name);
}

XTexture::XTiled::XTiled(const XLibraryList *libraries, const XTextureSpec &spec)
	: XTextureSpec(spec), m_unshared(false), m_bits(libraries)
{
	m_remaps.Clear();
	m_wrapX = m_wrapY = -1;
}

XTexture::XTiled::~XTiled()
{
	m_remaps._deletePointers(m_remaps.m_data, 10);
}

void XTexture::XTiled::InitAndTile(XTexture &texture)
{
	dprintf("NOW I'M ACTUALLY GETTING THE REAL BITMAP %s", m_name);
	Filmstrip *strip = 0;
	m_wrapX = m_wrapY = -1;
	try {
		strip = new Filmstrip(m_bits.GetLibraryList());
		strip->LoadBMPFilmstrip(m_name, 250, true);
		XTRect<int, long> place = strip->GetBounds();
		m_bits.XAllocate(Height(m_bounds) * m_rowBytes, 2);
		m_bits.XLock(false, false);
		while (place.top <= m_bounds.bottom) {
			while (place.left <= m_bounds.right) {
				strip->DrawFilmstripImage(0, &texture, &place, 0, -1, false);
				place.Offset(Width(place), 0);
			}
			place.Offset(-place.left, Height(place));
		}
	} catch (ErrorType) {
		SafeDelete(strip);
		m_bits.FreeMyMemory();
#line 110	// true number: the message below holds it
		PETZ_THROW(XApex::theirError);
	}
	int x = Width(m_bounds) / Width(strip->GetBounds());
	if (x >= 2 && Width(strip->GetBounds()) * x == Width(m_bounds))
		m_wrapX = x / 2 * Width(strip->GetBounds());
	else {
		dprintf("#### WARNING: %s can't tile exactly in given x bounds (%d in %d)", m_name, Width(strip->GetBounds()), Width(m_bounds));
		m_wrapX = Width(m_bounds) / 2;
	}
	int y = Height(m_bounds) / Height(strip->GetBounds());
	if (y < 2 || Height(strip->GetBounds()) * y != Height(m_bounds)) {
		dprintf("#### WARNING: %s can't tile exactly in given y bounds (%d in %d)", m_name, Height(strip->GetBounds()), Height(m_bounds));
		m_wrapY = Height(m_bounds) / 2;
	} else
		m_wrapY = y / 2 * Height(strip->GetBounds());
	SafeDelete(strip);
}

XTexture::XTiled &XTexture::XTiled::FindTiled(const XTexture &texture)
{
	int empty = -1;
	for (int i = s_XTiledTextures.GetSize() - 1; i >= 0; i--) {
		if (!s_XTiledTextures[i])
			empty = i;
		else if (s_XTiledTextures[i]->IsSame(texture) && !s_XTiledTextures[i]->m_unshared)
			return *s_XTiledTextures[i];
	}
	XTiled *tiled = new XTiled(texture.m_libraries, texture);
	if (empty >= 0)
		s_XTiledTextures[empty] = tiled;
	else
		s_XTiledTextures.Append(tiled);
	return *tiled;
}

void XTexture::_XTexture()
{
	m_remapping = false;
	m_remapRamp = m_remapColor = -1;
}

XTexture::XTexture(const XLibraryList *libraries, const char *name, int width, int height, bool plain, int ramp)
	: XTextureSpec(name, width, height, plain, ramp)
{
	m_libraries = libraries ? libraries->Clone() : 0;
	m_tiled = &XTiled::FindTiled(*this);
	_XTexture();
}

XTexture::XTexture(const XTexture &other) : XTextureSpec(other)
{
	m_libraries = other.m_libraries ? other.m_libraries->Clone() : 0;
	m_tiled = (XTiled *)other.m_tiled;
	_XTexture();
}

XTexture::~XTexture()
{
	SafeDelete(m_libraries);
}

bool XTexture::VerifyActualLoad()
{
	bool ok = true;
	try {
		GetBits();
		CloseBits();
	} catch (ErrorType) {
		XApex::ClearError();
		ok = false;
	}
	return ok;
}

void XTexture::SetRemap(int color)
{
	if (!ColorRamps::IsInRamp(color)) {
		m_remapColor = -1;
		m_remapRamp = -1;
	} else {
		m_remapRamp = m_plain ? (color - 10) / 10 : 0;
		m_remapColor = (color - 10) % 10;
	}
}

unsigned char *XTexture::GetBaseBits()
{
	return m_tiled->GetBits(*this);
}

unsigned char *XTexture::GetBits()
{
	if (!m_remapping && m_remapColor >= 0 && m_remapRamp >= 0) {
		XTiled *tiled = m_tiled;
		m_remapping = true;
		try {
			if (!tiled->m_remaps[m_remapColor] || !tiled->m_remaps[m_remapColor]->XLock(true, false))
				CreateRemap();
			unsigned char *bits = (unsigned char *)tiled->m_remaps[m_remapColor]->GetPointer();
			m_remapping = false;
			return bits;
		} catch (ErrorType) {
			SafeDelete(tiled->m_remaps[m_remapColor]);
			m_remapping = false;
#line 317
			PETZ_THROW(XApex::theirError);
		}
	}
	return m_tiled->GetBits(*this);
}

void XTexture::CloseBits()
{
	if (!m_remapping && m_remapColor >= 0 && m_remapRamp >= 0)
		m_tiled->m_remaps[m_remapColor]->XUnlock();
	else
		m_tiled->m_bits.XUnlock();
}

void XTexture::CloseBaseBits()
{
	m_tiled->m_bits.XUnlock();
}

XTRect<int, long> XTexture::GetBounds() const
{
	return m_bounds;
}

int XTexture::GetRowBytes() const
{
	return m_rowBytes;
}

void XTexture::CreateRemap()
{
	int size = Height(m_bounds) * m_rowBytes;
	unsigned char *from = m_tiled->GetBits(*this);
	XTiled *tiled = m_tiled;
	if (!tiled->m_remaps[m_remapColor])
		tiled->m_remaps[m_remapColor] = new XMemory(0);
	tiled->m_remaps[m_remapColor]->XAllocate(size, 2);
	unsigned char *to = (unsigned char *)tiled->m_remaps[m_remapColor]->XLock(false, false);
	if (m_plain && m_ramp < 0) {
		for (int i = 0; i < size; i++) {
			int color = *from++;
			if (color >= 10 && color < 150)
				color = XCustomRemaping::mSingleColorLookup[m_remapColor][(color - 10) % 10] + 10;
			*to++ = color;
		}
	} else {
		for (int i = 0; i < size; i++) {
			int color = *from++;
			if (color >= 10 && color < 150) {
				int step = (color - 10) % 10;
				int ramp = (color - 10) / 10;
				color = XCustomRemaping::mMultiColorLookup[m_remapColor][step];
				if (ramp != m_ramp)
					color += (ramp + 1) * 10;
			}
			*to++ = color;
		}
	}
	CloseBaseBits();
}
