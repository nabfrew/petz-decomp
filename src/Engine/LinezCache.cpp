#include "PetzCommon.h"
#include "LinezCache.h"
#include "XStruct.h"
#include "myistrstream.h"
#include <ctype.h>
#include <stdlib.h>
#include <string.h>

int LinezDict::_CachedEntry_qsort_cmp(const void *a, const void *b)
{
	return strcmp(((const CachedEntry *)a)->m_name, ((const CachedEntry *)b)->m_name);
}

int LinezDict::_CachedEntry_bsearch_cmp(const void *name, const void *entry)
{
	return strcmp((const char *)name, ((const CachedEntry *)entry)->m_name);
}

void LinezDict::Sort()
{
	m_entries.Sort(_CachedEntry_qsort_cmp);
	m_sorted = true;
}

CachedEntry *LinezDict::FindFilePosition(const char *name, int start)
{
	if (m_sorted)
		return BSearch(name, _CachedEntry_bsearch_cmp);
	for (int i = start; i < m_entries.GetSize(); i++)
		if (!strcmp(name, m_entries[i].m_name))
			return &m_entries[i];
	return 0;
}

bool LinezDict::SetFilePosition(const char *name)
{
	CachedEntry *entry = FindFilePosition(name, 0);
	if (entry) {
		m_current = entry;
		m_line = 0;
		entry->m_used = true;
		return true;
	}
	return false;
}

const char *LinezDict::GetNextLine()
{
	const char *line = 0;
	if (m_current) {
		const int index = m_line;
		line = index < m_current->m_lines.GetSize() ? m_current->m_lines[index] : 0;
		if (line && *line)
			m_line++;
		else
			line = 0;
	}
	return line;
}

void LinezCache::ClearCache()
{
	for (int i = m_files.GetSize() - 1; i >= 0; i--)
		m_files[i].XUnlock();
	m_files.SetNull();
	m_lines.Clear();
}

// Guessed: that this is a function of its own, inline, and its name. _readFile has one inline call and three source
// lines too few without it.
inline void CopyText(XMemory &memory, const char *text)
{
	int length = strlen(text) + 1;
	memory.XAllocate(length, 0);
	memcpy(memory.XLock(false, false), text, length);
	memory.XUnlock();
}

char *LinezCache::_readFile(const char *name, const XLibraryList *libraries, const char *text)
{
	XMemory &memory = m_files.AppendAllocate();
	try {
		memory.SetLibraryList(libraries);
		if (text)
			CopyText(memory, text);
		else
			memory.XLoadFromFile(name, "rt", 4, true);
		return (char *)memory.XLock(false, false);
	} catch (ErrorType) {
		m_files.Pop();
#line 158 "C:\\Petz\\Alpo\\Source\\Engine\\LinezCache.cpp"
		PETZ_THROW(XApex::theirError);
	}
}

// Which of the count sections of a name is taken: ".5" the fifth number drawn, ".a" that of the letter, else the next.
int LinezCache::_pickVariationSection(const char *name, int count)
{
	if (*name == '.') {
		name++;
		if (isdigit(*name)) {
			int index = atoi(name);
			return GetRand(index) % count + 1;
		}
		return GetLetter(tolower(*name) - 'a') % count + 1;
	}
	int number = GetRand(m_next);
	m_next++;
	return number % count + 1;
}

// guessed names; that these two are functions of their own is likely by the inliner's budget in _parseFile
inline void SkipBlanks(char *&text)
{
	do
		text++;
	while (*text && isspace(*text));
}

inline void SkipDigits(char *&text)
{
	do
		text++;
	while (*text && isdigit(*text));
}

// Cuts the text of a file into sections and lines. Returns the first line of [Default Linez File], the name of a file
// that is to be read after this one.
const char *LinezCache::_parseFile(char *text)
{
	srand(m_seed);
	m_rands.SetNull();
	m_next = 0;
	const char *defaultFile = 0;
	bool inSection = false;
	bool isDefault = false;
	bool skip = false;
	int choice = 0;
	int variation = 0;
	while (true) {
		while (*text && *text != '\n' && isspace(*text))
			text++;
		if (!*text)
			break;
		char *next = strchr(text, '\n');
		if (!next)
			next = text + strlen(text);
		else
			*next++ = 0;
		char *line = text;
		text = next;
		if (*line == ';' || (*line == '/' && line[1] == '/'))
			continue;
		if (inSection && (!*line || *line == '[')) {
			if (!skip)
				m_lines.AddLine("", 0);
			isDefault = false;
			skip = false;
			inSection = false;
		}
		if (*line == '[') {
			strchr(line, ']')[1] = 0;
			inSection = true;
			skip = m_lines.FindFilePosition(line, 0) != 0;
			isDefault = !strcmp(line, "[Default Linez File]");
			if (isDefault)
				skip = true;
			else if (!skip)
				m_lines.AddLine(line, line);
		} else if (*line) {
			if (inSection) {
				if (*line == '#') {
					SkipBlanks(line);
					if (*line == '#') {
						variation = 0;
						choice = 0;
					} else {
						int number = atoi(line);
						SkipDigits(line);
						if (variation <= 0)
							choice = _pickVariationSection(line, number);
						variation = number;
					}
				} else if (variation <= 0 || variation == choice) {
					if (isDefault) {
						if (!defaultFile)
							defaultFile = line;
					} else if (!skip)
						m_lines.AddLine(_stripComments(line), 0);
				}
			} else
				dprintf("#### WARNING: line in lnz file not inside section: %s", line);
		}
	}
	if (inSection && !skip)
		m_lines.AddLine("", 0);
	return defaultFile;
}

char *LinezCache::_stripComments(char *text)
{
	char *slash = strchr(text, '/');
	while (slash && slash[1] && slash[1] != '/')
		slash = strchr(slash + 2, '/');
	if (slash && slash[1] != '/')
		slash = 0;
	char *semicolon = strchr(text, ';');
	if (slash || semicolon) {
		char *end = slash && semicolon ? Min(slash, semicolon) : slash ? slash : semicolon;
		*end-- = 0;
		while (end >= text && isspace(*end))
			*end-- = 0;
	}
	return text;
}

void LinezCache::_initCache(const char *name, unsigned int seed)
{
	ClearCache();
	strcpy(GetFileName(), name);
	SetSeed(seed);
	srand(GetSeed() + 1);
	for (int i = 25; i >= 0; i--)
		SetLetter(i, Random());
}

ErrorType LinezCache::SetupCache(const char *name, unsigned int seed, const XLibraryList *libraries, const char *text)
{
	const char *file = name;
	try {
		_initCache(name, seed);
		if (text)
			_parseFile(_readFile(file, libraries, text));
		else
			do
				file = _parseFile(_readFile(file, libraries, 0));
			while (file);
	} catch (ErrorType) {
		Randomize();
#line 427 "C:\\Petz\\Alpo\\Source\\Engine\\LinezCache.cpp"
		PETZ_THROW(XApex::theirError);
	}
	Randomize();
	m_lines.Sort();
	return eNoError;
}

bool LinezCache::LinezGetz(char *to, unsigned int size)
{
	const char *line = m_lines.GetNextLine();
	if (line)
		SafeStringCopy(to, line, size);
	else
		*to = 0;
	return *to != 0;
}

bool LinezCache::GetAOneIntLine(int &a)
{
	const char *line = m_lines.GetNextLine();
	if (!line)
		return false;
	a = atoi(line);
	return true;
}

// the last parameter is not looked at
bool LinezCache::GetATwoIntLine(int &a, int &b, bool)
{
	const char *line = m_lines.GetNextLine();
	if (line) {
		myistrstream in(line);
		in >> a >> commaOptional;
		in >> b;
		return true;
	}
	return false;
}
