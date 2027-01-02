// The game's own array templates. Names of the classes and functions are true where not marked, those of
// fields, parameters and macros guessed. The second parameter of pfvector (always const char *) has no
// visible use.
//
// The bodies are bound by what the compiler puts in place in the callers ("The inliner" in
// docs/compiler_habits.md): do not add or take away a statement, a pair of braces or a PFVECTOR_CHECK
// without looking at the callers again.
#ifndef PFVECTOR_H
#define PFVECTOR_H

#include <stdlib.h>
#include <new.h>

// True name, from Sprite_CClo and Sprite_TClo, the only two that use it. It stands before the constants of XPoint.h.
static const bool pffalse = false;

// A check that is switched off. It leaves no code but costs the inliner 11 nodes, and in the eight functions
// below that is what is missing. Proven: something without code that costs this much. Excluded by trial:
// dprintf in any form, arguments such as __FILE__ and __LINE__, do ... while (0), a condition that is still
// computed. Guessed: the name, what is checked, and what is called.
#define PFVECTOR_DEBUG 0
#define PFVECTOR_CHECK(condition) if (PFVECTOR_DEBUG && !(condition)) DebugBreak()

// A second kind, 2 nodes. Copy needs 4 (2 and 6 are wrong while _copy has 11; _copy and Copy together 10 to 14)
// Allocate 2, SetN 2 to 4. Guessed: the form and what is checked.
#define PFVECTOR_ASSERT(condition) ((void)0)

// A third kind, 5 nodes, only in Append. Measured: Append 5 with AppendAllocate 6 more than "m_size++" gives; with 4 and
// 6, 5 and 5, 6 and 5, 5 and 7 functions are lost (docs/compiler_habits.md). Guessed: the form (that of VERIFY in the MFC,
// which keeps the expression) and what is checked.
#define PFVECTOR_VERIFY(expression) ((void)(expression))

// True name (?max@@YAABHABH0@Z). The macro of <windows.h> is in the way.
#undef max
#undef min
template <class T> inline const T &max(const T &a, const T &b) { return a > b ? a : b; }
template <class T> inline const T &min(const T &a, const T &b) { return a < b ? a : b; }

// Only functions, no fields: pfarray has it as a base too (proven by _construct on a pfarray in Clothing's
// constructor; pfarray::Copy matches only through _copy).
template <class T> class pfvector_base {
public:
	void _construct(T *data, int count)
	{
		PFVECTOR_CHECK(count >= 0);
		memset(data, 0, count * sizeof(T));
		for (; count--; data++)
			new (data) T;
	}
	void _destruct(T *data, int count)
	{
		PFVECTOR_CHECK(count >= 0);
		for (; count--; data++)
			data->~T();
	}
	void _copy(T *to, const T *from, int count)
	{
		PFVECTOR_CHECK(count >= 0);
		while (count-- > 0) {
			*to++ = *from++;
		}
	}
	void _set(T *data, const T &item, int count)
	{
		PFVECTOR_CHECK(count >= 0);
		while (count-- > 0)
			*data++ = item;
	}
	void _shuffle(T *data, int count)
	{
		for (int i = 0; i < count; i++) {
			int other = (rand() >> 2) % count;
			if (i != other) {
				T item = data[i];
				data[i] = data[other];
				data[other] = item;
			}
		}
	}
	void _invalidateIfDEBUG(T *data, int count)
	{
		// empty in a release build (proven: only the depth limit of the inliner ever leaves a call of it)
	}
	void _deallocate(T *&data, int count)
	{
		PFVECTOR_CHECK(count >= 0);
		_destruct(data, count);
		SafeDeleteVector((char *&)data);
	}
	T *_allocate(int count) { return (T *)new char[count * sizeof(T)]; }	// guessed name
	void _deletePointers(T *data, int count)
	{
		for (; count--; data++) {
			if (!(*data == (T)0)) {
				delete *data;
				*data = (T)0;
			}
		}
	}
	int _find(const T *data, int count, const T &item) const
	{
		for (int i = 0; i < count; i++)
			if (data[i] == item)
				return i;
		return -1;
	}
};

template <class T, class N> class pfvector : public pfvector_base<T> {
public:
	T *m_data;		// 0x0
	int m_size;		// 0x4
	int m_allocated;	// 0x8

	pfvector(int allocate = 0) : m_data(0), m_size(0), m_allocated(allocate)
	{
		PFVECTOR_ASSERT(allocate >= 0);
		m_data = _allocate(m_allocated);
	}
	pfvector(const pfvector &other) : m_data(0), m_size(other.m_size), m_allocated(other.m_size)
	{
		m_data = _allocate(m_allocated);
		_construct(m_data, m_size);
		_copy(m_data, other.m_data, m_size);
	}
	~pfvector()
	{
		_deallocate(m_data, m_size);
	}
	int GrowSize(int size) const
	{
		const int &grow = max(1, m_allocated * 2);
		return max(size, grow);
	}
	pfvector &Allocate(int size)
	{
		PFVECTOR_ASSERT(size >= 0);
		if (size > m_allocated)
		{ int grow = GrowSize(size); SetSize(grow); }
		return *this;
	}
	pfvector &SetSize(int size)
	{
		T *old = m_data;
		m_allocated = size;
		m_data = _allocate(m_allocated);
		_construct(m_data, m_size);
		_copy(m_data, old, m_size);
		_deallocate(old, m_size);
		return *this;
	}
	pfvector &SetN(int size)
	{
		PFVECTOR_ASSERT(size >= 0);
		Allocate(size);
		if (size > m_size)
			_construct(m_data + m_size, size - m_size);
		else if (size < m_size) {
			_destruct(m_data + size, m_size - size);
			_invalidateIfDEBUG(m_data + size, m_size - size);
		}
		m_size = size;
		return *this;
	}
	// guessed name: as many as there is room for; by the constructor of BallFrameEx
	pfvector &SetFull() { return SetN(m_allocated); }
	// guessed name; XFurInfo::Init matches only with this call chained to SetN
	pfvector &Set(const T &item)
	{
		_set(m_data, item, m_size);
		return *this;
	}
	pfvector &SetNull()
	{
		PFVECTOR_CHECK(m_size >= 0);
		_destruct(m_data, m_size);
		m_size = 0;
		return *this;
	}
	// everything as new, the size stays
	pfvector &Clear()
	{
		_destruct(m_data, m_size);
		_construct(m_data, m_size);
		return *this;
	}
	pfvector &Copy(const pfvector &other)
	{
		PFVECTOR_ASSERT(other.m_size >= 0);
		PFVECTOR_ASSERT(this != &other);
		SetN(other.m_size);
		_copy(m_data, other.m_data, m_size);
		return *this;
	}
	pfvector &operator=(const pfvector &other)
	{
		Copy(other);
		return *this;
	}
	// guessed name, by XBallz::GetCartesianCoordinates: never makes it smaller
	pfvector &Copy(const T *from, int count)
	{
		SetN(max(m_size, count));
		_copy(m_data, from, count);
		return *this;
	}
	// guessed name; supported by VoiceRec::GetAllVocab, which matches with this and with none of 36 ways to write
	// it out there. No second witness was found in the exe. It needs a check like those of Copy (2 nodes or more).
	pfvector &AddTail(const pfvector &other)
	{
		PFVECTOR_ASSERT(other.m_size >= 0);
		SetN(m_size + other.m_size);
		_copy(&m_data[m_size - other.m_size], other.m_data, other.m_size);
		return *this;
	}
	T &AppendAllocate()
	{
		Allocate(m_size + 1);
		m_size = m_size + 1;
		T *last = &m_data[m_size - 1];
		_construct(last, 1);
		return *last;
	}
	T &Append(const T &item)
	{
		PFVECTOR_VERIFY(&item);
		T &last = AppendAllocate();
		last = item;
		return last;
	}
	// Guessed name; by StochasticsManager, VoicePhrase and AlpoSprite::RunAlways. That it is a member: only so does
	// SetLabelString match.
	void InsertAt(int i, const T &item)
	{
		Allocate(m_size + 1);
		m_size++;
		if (i < m_size - 1)
			memmove(&m_data[i + 1], &m_data[i], (m_size - i - 1) * sizeof(T));
		_construct(m_data + i, 1);
		m_data[i] = item;
	}
	void Pop()
	{
		m_size--;
		_destruct(m_data + m_size, 1);
		_invalidateIfDEBUG(m_data + m_size, 1);
	}
	pfvector &DeletePointers()
	{
		_deletePointers(m_data, m_size);
		return *this;
	}
	pfvector &SetZero() { _construct(m_data, m_size); return *this; }	// guessed name, by Sprite_CClo
	// guessed name, by the constructor of Sprite_CClo: new memory for n, all of it in use
	pfvector &SetFull(int n) { return SetSize(n).SetFull(); }
	int Find(const T &item) const { return _find(m_data, m_size, item); }	// guessed name
	void Shuffle() { _shuffle(m_data, m_size); }	// guessed name
	void Trim()			// guessed name
	{
		PFVECTOR_CHECK(m_size >= 0);
		if (m_size < m_allocated)
			SetSize(GetSize());	// the getter is shown by DownloadInfo::LoadAll
	}
	T &operator[](int i) { return m_data[i]; }
	const T &operator[](int i) const { return m_data[i]; }
	int GetSize() const { return m_size; }	// guessed name
	int GetAllocated() const { return m_allocated; }	// guessed name; measured in RealGetAlpoList for smart pointers
	// guessed name
	void Sort(int (__cdecl *compare)(const void *, const void *))
	{
		if (m_size > 1)
			qsort(m_data, m_size, sizeof(T), compare);
	}
	// guessed: inline in ??8DramaVariableToken only. It compares as many bytes as there are elements: an oversight of the
	// original for everything larger than a byte.
	bool operator==(const pfvector &other) const
	{
		return m_size == other.m_size && memcmp(m_data, other.m_data, m_size) == 0;
	}
};

template <class T> class pfvector_unsafe : public pfvector<T, const char *> {
public:
	// Measured: something without code that costs 7 to 9 nodes in two of these together (XStage::XStage has three
	// XRegion, XSprite::XSprite two; both match only so). What is checked is guessed.
	pfvector_unsafe(int allocate = 0) : pfvector<T, const char *>(allocate)
	{
		PFVECTOR_ASSERT(allocate >= 0);
		PFVECTOR_ASSERT(m_data);
	}
	pfvector_unsafe &ShiftIndexTo(int from, int to)
	{
		if (from != to) {
			T item = m_data[from];
			if (from < to)
				memmove(&m_data[from], &m_data[from + 1], (to - from) * sizeof(T));
			else
				memmove(&m_data[to + 1], &m_data[to], (from - to) * sizeof(T));
			m_data[to] = item;
		}
		return *this;
	}
	// Clothing::RemoveSlot demands a second check or the _invalidateIfDEBUG, VeterinaryHistory::Record one check
	// and the _invalidateIfDEBUG (then all its calls are those of the exe; registers are left)
	void Remove(int i)
	{
		PFVECTOR_CHECK(i >= 0 && i < m_size);
		_destruct(&m_data[i], 1);
		m_size--;
		if (i < m_size)
			memmove(&m_data[i], &m_data[i + 1], (m_size - i) * sizeof(T));
		_invalidateIfDEBUG(m_data + m_size, 1);
	}
};

template <class T> class pfvector_safe : public pfvector<T, const char *> {
public:
	pfvector_safe(int allocate = 0) : pfvector<T, const char *>(allocate) {}
	// guessed name, by Sprite_Prop: unlike pfvector_unsafe it copies the elements one by one into new memory
	pfvector_safe &Remove(int i)
	{
		PFVECTOR_CHECK(i >= 0 && i < m_size);
		if (i >= m_size - 1)
			Pop();
		else {
			T *old = m_data;
			m_data = _allocate(m_allocated);
			m_size--;
			_construct(m_data, m_size);
			_copy(m_data, old, i);
			_copy(&m_data[i], &old[i + 1], m_size - i);
			_deallocate(old, m_size + 1);
		}
		return *this;
	}
};

template <class T, int N> class pfarray : public pfvector_base<T> {
public:
	T m_data[N];
	T &operator[](int i) { return m_data[i]; }
	const T &operator[](int i) const { return m_data[i]; }
	pfarray &Copy(const pfarray &other, int count)
	{
		_copy(m_data, other.m_data, count);
		return *this;
	}
	pfarray &operator=(const pfarray &other) { return Copy(other, N); }
	pfarray &Clear()	// guessed name
	{
		_destruct(m_data, N);
		_construct(m_data, N);
		return *this;
	}
	pfarray &Set(const T &item)
	{
		_set(m_data, item, N);
		return *this;
	}
	pfarray &SetNull(int count = N)	// guessed name, proven call
	{
		_construct(m_data, count);
		return *this;
	}
};

#endif
