// A picture that a ball or a line is painted with. Names of the classes and functions true, of fields and
// parameters guessed. Home is object 68.
#ifndef XTEXTURE_H
#define XTEXTURE_H

#include "XDrawPort.h"
#include "XLibraryList.h"
#include "XMemory.h"
#include "XRefCount.h"

// Which picture, and how it is coloured.
class XTextureSpec {
public:
	XTextureSpec(const char *name, int width, int height, bool plain, int ramp);

	bool IsSame(const XTextureSpec &other) const	// guessed name
	{
		return !_stricmp(m_name, other.m_name) && m_bounds == other.m_bounds && m_plain == other.m_plain && m_ramp == other.m_ramp;
	}

	XTRect<int, long> m_bounds;	// 0x000
	int m_rowBytes;			// 0x010
	char m_name[MAX_PATH];		// 0x014
	bool m_plain;			// 0x118  one ramp of colours only
	int m_ramp;			// 0x11c  the ramp that is painted over, -1: any
};

class XTexture : public XAbstractDraw, public XTextureSpec {
public:
	// The pixels: one picture repeated until the bounds are full. Shared by all textures with the same XTextureSpec.
	class XTiled : public XRefCountSmartObject, public XTextureSpec {
	public:
		XTiled(const XLibraryList *libraries, const XTextureSpec &spec);
		virtual ~XTiled();
		void InitAndTile(XTexture &texture);
		static XTiled &FindTiled(const XTexture &texture);
		// guessed name
		unsigned char *GetBits(XTexture &texture)
		{
			if (!m_bits.m_handle || !m_bits.XLock(true, false))
				InitAndTile(texture);
			return (unsigned char *)m_bits.GetPointer();
		}

		bool m_unshared;		// 0x130  only ever set to false
		XMemory m_bits;			// 0x134
		pfarray<XMemory *, 10> m_remaps;	// 0x154  the picture in other colours, by the place in the ramp
		int m_wrapX;			// 0x17c  one picture to the side
		int m_wrapY;			// 0x180

		static pfvector<XTSmartPtr<XTiled *>, const char *> s_XTiledTextures;
	};

	void _XTexture();
	XTexture(const XLibraryList *libraries, const char *name, int width, int height, bool plain, int ramp);
	XTexture(const XTexture &other);
	virtual ~XTexture();
	bool VerifyActualLoad();
	void SetRemap(int color);
	unsigned char *GetBaseBits();
	virtual unsigned char *GetBits();
	virtual void CloseBits();
	void CloseBaseBits();
	virtual XTRect<int, long> GetBounds() const;
	virtual int GetRowBytes() const;
	void CreateRemap();
	int GetTextureOffset()
	{
		int offset = (m_remapRamp + 1) * 10;
		if (m_ramp < 0)
			offset -= 10;
		return offset;
	}

	XLibraryList *m_libraries;		// 0x124
	XTRefCountSmartPtr<XTiled *> m_tiled;	// 0x128
	bool m_remapping;			// 0x138
	int m_remapColor;			// 0x13c  place in the ramp, -1: as it is
	int m_remapRamp;			// 0x140
};

#endif
