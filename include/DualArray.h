// Numbers of scripts, those of the game and those of downloaded files behind them.
// Names of the templates true, of fields guessed.
#ifndef DUALARRAY_H
#define DUALARRAY_H

#include "PfVector.h"

struct ActionInfo {	// name and size true
	int m_00;
	int m_variants;		// 0x04  how many scripts, one is taken by chance
	int m_startNeutral;	// 0x08  the pose it begins with
	int m_endNeutral;	// 0x0c  and ends with
	short m_glueBall;	// 0x10  what it is held by, -1: the one of the .lnz file
	short m_12;
	short m_isTransition;	// 0x14  may be taken to come from one pose to another
	short m_16;
	short m_dialogElements;	// 0x18
	short m_isDownloaded;	// 0x1a  its script stands with those of the downloaded files
	int m_script;		// 0x1c  where in the memory of the scripts
};

template <class T, int N> class DualArray {
public:
	T &operator()(long i) { return i < m_00.m_size ? m_00[i] : m_0c[i - N]; }
	// guessed names
	void SetN(int size) { m_00.SetN(size); m_18.SetNull(); }
	void SetSecondN(int size) { m_0c.SetN(size); }
	void Copy(const T *from, int count)
	{
		pfvector<T, const char *> &to = m_00.m_size > 0 ? m_00 : m_0c;
		to.Copy(from, count);
	}
	void Save() { m_18 = m_00; }
	void Restore() { m_00.Copy(m_18); m_0c.SetNull(); }

	pfvector<T, const char *> m_00;		// 0x00
	pfvector<T, const char *> m_0c;		// 0x0c
	pfvector<T, const char *> m_18;		// 0x18
};

template <class T, int N> class DualArray2D {
public:
	DualArray2D() { m_24 = 0; m_28 = 0; }
	// guessed names
	void SetN(int size)
	{
		m_00.SetN(size * size);
		m_00.Clear();
		m_24 = size;
		m_28 = 0;
	}
	void SetSecondN(int size)
	{
		m_0c.SetN(m_24 * size);
		m_18.SetN((m_24 + size) * size);
		m_0c.Clear();
		m_18.Clear();
		m_28 = size;
	}
	T &operator()(long i, long j)
	{
		if (i < m_24) {
			if (j < m_24)
				return m_00[i * m_24 + j];
			return m_0c[i * m_28 + (j - N)];
		}
		return m_18[(m_28 + m_24) * (i - N) + (j < m_24 ? j : m_24 + (j - N))];
	}

	pfvector<T, const char *> m_00;		// 0x00
	pfvector<T, const char *> m_0c;		// 0x0c
	pfvector<T, const char *> m_18;		// 0x18
	int m_24;		// 0x24
	int m_28;		// 0x28
};

#endif
