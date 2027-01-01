#include "PetzCommon.h"
#include "XPolyRegion.h"
#include "ShlGlobals.h"

void XPolyRegionQuerry::Thunk_Virtual()
{
}

void XPolyRegionQuerry::Thunk()
{
}

// Names guessed. That Normalize and Union are functions of their own is supported by what the compiler puts in place
// in RealAppend: with them all its calls are those of the exe.
#define Swap(a, b) ((a) ^= (b), (b) ^= (a), (a) ^= (b))
inline void Normalize(XTRect<int, long> &r)
{
	if (r.left > r.right)
		Swap(r.left, r.right);
	if (r.top > r.bottom)
		Swap(r.top, r.bottom);
}
#define Area(r) (Height(r) * Width(r))

inline XTRect<int, long> &Union(XTRect<int, long> &to, const XTRect<int, long> &a, const XTRect<int, long> &b)
{
	to.left = a.left < b.left ? a.left : b.left;
	to.top = a.top < b.top ? a.top : b.top;
	to.right = a.right > b.right ? a.right : b.right;
	to.bottom = a.bottom > b.bottom ? a.bottom : b.bottom;
	return to;
}

// Adds a rectangle, or makes one of it and the one that fits best.
const XTRect<int, long> &XRegion::RealAppend(const XTRect<int, long> &rect)
{
	XTRect<int, long> r = rect;
	Normalize(r);
	if (r.left < r.right && r.top < r.bottom) {
		int area = Area(r);
		if (m_size == 0) {
			JustAppend(r);
			return rect;
		}
		int best = -1;
		int bestTouching = -1;
		int waste = Area(g_ShlGlobals->m_288);
		int wasteTouching = Area(g_ShlGlobals->m_288);
		for (int i = 0; i < m_size; i++) {
			if (m_data[i].Contains(r))
				return rect;
			if (r.Contains(m_data[i])) {
				Remove(i);
				m_areas.Remove(i);
				i--;
			} else {
				XTRect<int, long> both;
				Union(both, r, m_data[i]);
				XTRect<int, long> common;
				common.Isect(r, m_data[i]);
				int more = Area(both) + Area(common) - m_areas[i] - area;
				if (more < waste) {
					waste = more;
					best = i;
				}
				if (more < wasteTouching && !common.IsNull()) {
					bestTouching = i;
					wasteTouching = more;
				}
			}
		}
		if (best != -1 && (waste < m_maximum || best == bestTouching || bestTouching != -1 || m_size >= m_allocated)) {
			r.Union(m_data[best]);
			RealAppend(r);
			return rect;
		}
		JustAppend(r);
	}
	return rect;
}
