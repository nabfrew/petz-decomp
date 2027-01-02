// The lines of an .lnz file: all sections in memory. Names of classes and functions true, of fields and parameters
// guessed.
#ifndef LINEZCACHE_H
#define LINEZCACHE_H

#include <stdlib.h>
#include "PfVector.h"
#include "XMemory.h"
#include "XStruct.h"

// one section: its name and its lines, which lie in the memory of the file
class CachedEntry {
public:
	CachedEntry(const char *name = 0) : m_name(name), m_lines(4), m_used(false) {}

	const char *m_name;		// 0x00
	pfvector<const char *, const char *> m_lines;	// 0x04
	bool m_used;			// 0x10
};

class LinezDict {
public:
	LinezDict() : m_entries(8) { Clear(); }
	void Clear()
	{
		m_sorted = false;
		m_current = 0;
		m_line = -1;
		m_entries.SetNull();
	}
	static int __cdecl _CachedEntry_qsort_cmp(const void *, const void *);
	static int __cdecl _CachedEntry_bsearch_cmp(const void *, const void *);
	// guessed name; that an inline function stands around bsearch is likely by the order of the arguments
	CachedEntry *BSearch(const void *name, int (__cdecl *compare)(const void *, const void *)) const
	{
		return (CachedEntry *)bsearch(name, m_entries.m_data, m_entries.m_size, sizeof(CachedEntry), compare);
	}
	void Sort();
	CachedEntry *FindFilePosition(const char *name, int start);
	bool SetFilePosition(const char *name);
	const char *GetNextLine();
	// with a name: a new section of this name; the line itself is then not used
	void AddLine(const char *line, const char *name)
	{
		if (name)
			m_entries.Append(CachedEntry(name));
		else
			m_entries[m_entries.GetSize() - 1].m_lines.Append(line);
	}

private:
	pfvector<CachedEntry, const char *> m_entries;	// 0x00
	bool m_sorted;			// 0x0c
	CachedEntry *m_current;		// 0x10
	int m_line;			// 0x14
};

class LinezCache {
public:
	LinezCache() : m_files(4), m_rands(0)
	{
		m_fileName[0] = 0;
		m_seed = 0;
		ClearCache();
	}
	~LinezCache() { ClearCache(); }
	bool SetFilePosition(const char *name)	// guessed name
	{
		LinezDict &lines = m_lines;
		return lines.SetFilePosition(name);
	}
	const char *GetNextLine() { return m_lines.GetNextLine(); }
	void ClearCache();
	LinezCache &Set(const LinezCache &other);
	char *_readFile(const char *name, const XLibraryList *libraries, const char *text);
	// guessed name: the number at this place of the row, which is drawn as far as needed
	int GetRand(int index)
	{
		while (index >= m_rands.GetSize())
			m_rands.Append(Random());
		return m_rands[index];
	}
	// guessed names. _initCache and SetupCache match only with five small inline functions behind ClearCache; which ones
	// they were is a guess
	char *GetFileName() { return m_fileName; }
	void SetFile(const char *name, unsigned int seed) { strcpy(m_fileName, name); m_seed = seed; }
	unsigned int GetSeed() const { return m_seed; }
	void SetSeed(unsigned int seed) { m_seed = seed; }
	int GetLetter(int letter) const { return m_letters[letter]; }
	void SetLetter(int letter, int number) { m_letters[letter] = number; }
	int _pickVariationSection(const char *name, int count);
	const char *_parseFile(char *text);
	char *_stripComments(char *text);
	void _initCache(const char *name, unsigned int seed);
	ErrorType SetupCache(const char *name, unsigned int seed, const XLibraryList *libraries, const char *text);
	bool LinezGetz(char *to, unsigned int size);
	bool GetAOneIntLine(int &a);
	bool GetATwoIntLine(int &a, int &b, bool);

	char m_fileName[0x104];		// 0x000
	unsigned int m_seed;		// 0x104
	int m_letters[26];		// 0x108
	pfvector<XMemory, const char *> m_files;	// 0x170
	LinezDict m_lines;		// 0x17c
	int m_next;			// 0x194
	pfvector<int, const char *> m_rands;	// 0x198
};

#endif
