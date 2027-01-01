// A part of the screen as a list of rectangles, and the question to a true polygon.
// Names of the file, the classes and functions true (Clear guessed), of fields guessed.
#ifndef XPOLYREGION_H
#define XPOLYREGION_H

#include "PfVector.h"
#include "XPoint.h"

// guessed name
inline int GetSize2D(const XTRect<int, long> &r) { return (r.bottom - r.top) * (r.right - r.left); }

class XPolyRegionQuerry {
public:
	virtual bool Contains(int, const XTPoint<int> &) const { return false; }	// 0x004
	virtual bool Contains(int, const XTRect<int, long> &) const { return false; }	// 0x000
	virtual int GetN(int) const { return 0; }	// 0x008
	virtual XTRect<int, long> &GetRandomContainedRect(int) { return m_rect; }	// 0x010
	virtual const XTRect<int, long> &GetRandomContainedRect(int) const { return m_rect; }	// 0x00c
	virtual void Thunk_Virtual();	// 0x014
	void Thunk();

	XTRect<int, long> m_rect;	// 0x0004
};

class XRegion : public pfvector_unsafe<XTRect<int, long> > {
public:
	XRegion(XPolyRegionQuerry *query = 0, int number = -1)
		: pfvector_unsafe<XTRect<int, long> >(50), m_areas(50), m_maximum(2000), m_query(query),
		m_number(number) {}
	// by Area::Area, which makes regions without room for an area
	XRegion(int maximum)
		: pfvector_unsafe<XTRect<int, long> >(50), m_areas(50), m_maximum(maximum), m_query(0),
		m_number(-1) {}
	const XTRect<int, long> &RealAppend(const XTRect<int, long> &);
	void RealAppend(const XRegion &region)	// guessed overload
	{
		for (int i = 0; i < region.GetN(); i++)
			RealAppend(region[i]);
	}
	const XTRect<int, long> &JustAppend(const XTRect<int, long> &rect)
	{
		pfvector<XTRect<int, long>, const char *>::Append(rect);
		m_areas.Append((rect.right - rect.left) * (rect.bottom - rect.top));
		m_bounds.Accumulate(rect);
		return rect;
	}
	int GetN() const
	{
		if (m_query)
			return m_query->GetN(m_number);
		return m_size;
	}
	const XTRect<int, long> &operator[](int i) const
	{
		if (m_query)
			return m_query->GetRandomContainedRect(m_number);
		return m_data[i];
	}
	bool Contains(const XTPoint<int> &p) const	// guessed name
	{
		if (m_query)
			return m_query->Contains(m_number, p);
		if (m_bounds.Contains(p))
			for (int i = 0; i < m_size; i++)
				if (m_data[i].Contains(p))
					return true;
		return false;
	}
	bool Contains(const XTRect<int, long> &rect) const	// guessed name
	{
		if (m_query)
			return m_query->Contains(m_number, rect);
		if (m_bounds.Contains(rect)) {
			int covered = 0;
			int size = GetSize2D(rect);
			for (int i = 0; i < m_size; i++) {
				XTRect<int, long> part;
				covered += GetSize2D(part.Isect(rect, m_data[i]));
				if (covered >= size)
					return true;
			}
		}
		return false;
	}
	// Name guessed. One vanished check (proven: about 11 nodes without code, from FixStage, XSprite() and XStage());
	// what it checks is guessed.
	void Clear()
	{
		PFVECTOR_CHECK(m_size >= 0);
		pfvector<XTRect<int, long>, const char *>::SetNull();
		m_areas.SetNull();
		m_bounds.SetNull();
	}

	pfvector_unsafe<long> m_areas;	// 0x000c
	int m_maximum;		// 0x0018
	XTRect<int, long> m_bounds;	// 0x001c
	XPolyRegionQuerry *m_query;	// 0x002c
	int m_number;		// 0x0030
};

#endif
