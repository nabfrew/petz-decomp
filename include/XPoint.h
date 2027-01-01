// Points and rectangles. Names of the types and functions true (the marked ones and constructors guessed), fields guessed.
// Included before the constants of PetzCommon.h: c_ZeroPoint stands before them in every object
// that uses it (122 of 220).
#ifndef XPOINT_H
#define XPOINT_H

template <class T> struct XTPoint {
	T x, y;
	XTPoint &Set(T a, T b)
	{
		x = a;
		y = b;
		return *this;
	}

	XTPoint operator-(const XTPoint &p) const
	{
		XTPoint d;
		d.x = x - p.x;
		d.y = y - p.y;
		return d;
	}
	XTPoint operator+(const XTPoint &p) const	// guessed
	{
		XTPoint s;
		s.x = p.x + x;
		s.y = p.y + y;
		return s;
	}
};

static const XTPoint<int> c_ZeroPoint = { 0, 0 };

template <class T, class S> struct XTRect {
	T left, top, right, bottom;

	XTRect &operator=(const XTRect &r)
	{
		left = r.left;
		right = r.right;
		top = r.top;
		bottom = r.bottom;
		return *this;
	}
	XTRect &operator=(const RECT &r)
	{
		left = r.left; right = r.right; top = r.top; bottom = r.bottom;
		return *this;
	}
	XTRect &operator+=(const XTPoint<T> &p)
	{
		left += p.x;
		top += p.y;
		right += p.x;
		bottom += p.y;
		return *this;
	}
	// guessed name; an inline function between is shown by the place of the first += in Sprite_CClo::FixRects
	XTRect &Move(const XTPoint<T> &p) { return *this += p; }
	// guessed name, by Sprite_CClo::Draw: the middles on each other
	XTRect &CenterOn(const XTRect &r) { return *this += r.GetCenter() - GetCenter(); }
	XTRect &SetNull()
	{
		left = 0;
		top = 0;
		right = 0;
		bottom = 0;
		return *this;
	}
	// to the corner of the coordinates
	XTRect &ZeroBase()
	{
		right -= left;
		left = 0;
		bottom -= top;
		top = 0;
		return *this;
	}
	XTRect &Set(T l, T t, T r, T b)
	{
		left = l; top = t; right = r; bottom = b;
		return *this;
	}
	XTRect &Accumulate(const XTRect &r)
	{
		if (!r.IsNull())
			*this = IsNull() ? r : Union(r);
		return *this;
	}
	XTRect &Union(const XTRect &r)
	{
		left = r.left < left ? r.left : left;
		top = r.top < top ? r.top : top;
		right = r.right > right ? r.right : right;
		bottom = r.bottom > bottom ? r.bottom : bottom;
		return *this;
	}
	// guessed name and form, the twin of Isect(a, b); StateCatFightee::Execute matches only with it
	XTRect &Union(const XTRect &a, const XTRect &b)
	{
		left = a.left < b.left ? a.left : b.left;
		top = a.top < b.top ? a.top : b.top;
		right = a.right > b.right ? a.right : b.right;
		bottom = a.bottom > b.bottom ? a.bottom : b.bottom;
		return *this;
	}
	XTRect &Isect(const XTRect &a, const XTRect &b)
	{
		if (a.DoesIsect(b)) {
			left = a.left < b.left ? b.left : a.left;
			top = a.top < b.top ? b.top : a.top;
			right = a.right > b.right ? b.right : a.right;
			bottom = a.bottom > b.bottom ? b.bottom : a.bottom;
			return *this;
		}
		return SetNull();
	}
	XTRect &Isect(const XTRect &r)
	{
		if (DoesIsect(r)) {
			left = r.left > left ? r.left : left;
			top = r.top > top ? r.top : top;
			right = r.right < right ? r.right : right;
			bottom = r.bottom < bottom ? r.bottom : bottom;
			return *this;
		}
		return SetNull();
	}
	bool DoesIsect(const XTRect &r) const
	{
		return (left >= r.right || top >= r.bottom || right <= r.left || bottom <= r.top) == 0;
	}
	XTRect &Offset(T x, T y)
	{
		left += x;
		top += y;
		right += x;
		bottom += y;
		return *this;
	}
	bool operator==(const XTRect &r) const	// guessed that there is one
	{
		return left == r.left && top == r.top && right == r.right && bottom == r.bottom;
	}
	bool operator!=(const XTRect &r) const	// guessed that there is one
	{
		return left != r.left || top != r.top || right != r.right || bottom != r.bottom;
	}
	bool IsNull() const { return left == 0 && right == 0 && top == 0 && bottom == 0; }
	T GetWidth() const { return right - left; }	// guessed
	T GetHeight() const { return bottom - top; }	// guessed
	XTPoint<T> GetCenter() const
	{
		XTPoint<T> p;
		p.Set((right + left) / 2, (bottom + top) / 2);
		return p;
	}
	XTRect &SetCenter(XTPoint<T> p) { return *this += p - GetCenter(); }
	XTRect &Size(T x, T y)
	{
		left -= x;
		top -= y;
		right += x;
		bottom += y;
		return *this;
	}
	// guessed name; an inline function between is shown by the call of Size in BannerSprite::GetNewPointSize
	XTRect &Shrink(T x, T y) { return Size(-x, -y); }
	bool Contains(const XTRect &r) const
	{
		return r.left >= left && r.left <= right && r.top >= top && r.top <= bottom
			&& r.right >= left && r.right <= right && r.bottom >= top && r.bottom <= bottom;
	}
	XTPoint<T> GetTL() const
	{
		XTPoint<T> p;
		p.x = left;
		p.y = top;
		return p;
	}
	bool Contains(const XTPoint<T> &p) const
	{
		return p.x >= left && p.x < right && p.y >= top && p.y < bottom;
	}
	bool IsValid() const { return left <= right && top <= bottom; }	// guessed name
};

// Guessed that these are functions of their own and not members: with members XDrawPort::XDrawHackSpecular does not
// match. That they stand in this header is supported by object 18, which comes out in the order of the exe only with
// so many units of inline code before the constants as these, Distance, Center and the last two functions of
// XTimestamp.h make together (docs/common_header.md). Names guessed.
inline int Width(const XTRect<int, long> &r) { return r.right - r.left; }
inline int Height(const XTRect<int, long> &r) { return r.bottom - r.top; }

inline XTPoint<int> MakePoint(int x, int y)
{
	XTPoint<int> p;
	p.x = x;
	p.y = y;
	return p;
}
// guessed: XTRect has no constructor (proven by SetN of a pfvector of them)
inline XTRect<int, long> MakeRect(int l, int t, int r, int b)
{
	XTRect<int, long> rect;
	rect.Set(l, t, r, b);
	return rect;
}
inline XTPoint<int> operator*(const XTPoint<int> &a, int n) { return MakePoint(a.x * n, a.y * n); }
inline XTPoint<int> operator/(const XTPoint<int> &a, int n) { return MakePoint(a.x / n, a.y / n); }
inline XTPoint<int> &operator+=(XTPoint<int> &a, const XTPoint<int> &b)
{
	a.x += b.x;
	a.y += b.y;
	return a;
}
inline XTPoint<int> &operator-=(XTPoint<int> &a, const XTPoint<int> &b)
{
	a.x -= b.x;
	a.y -= b.y;
	return a;
}
inline bool operator!=(const XTPoint<int> &a, const XTPoint<int> &b) { return a.x != b.x || a.y != b.y; }

// To the nearest whole number, halves away from zero. True name. A template: DrawEyeball (36) compares with a 0.0f,
// so x is a float there, and 36 has it among the templates at the end.
template <class T> inline long _fround(T x)
{
	if (x > 0) {
		int i = (int)x;
		if (x - i < 0.5)
			return i;
		return i + 1;
	}
	if (x < 0) {
		int i = (int)x;
		if (i - x < 0.5)
			return i;
		return i - 1;
	}
	return 0;
}

// How far two points are from each other. Name guessed. Thirteen files use it; object 18 supports the place.
inline int Distance(const XTPoint<int> &a, const XTPoint<int> &b)
{
	int x = a.x - b.x;
	int y = a.y - b.y;
	double distance = sqrt((double)(y * y + x * x));
	return _fround(distance);
}

// One rectangle into the middle of another. Name guessed. Three files use it; object 18 supports the place.
inline void Center(XTRect<int, long> &rect, const XTRect<int, long> &in) { rect.Move(in.GetCenter() - rect.GetCenter()); }

#endif
