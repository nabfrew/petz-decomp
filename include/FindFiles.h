// Looks for files in a folder and the folders in it. Names of the class and its functions true, the rest guessed.
#ifndef FINDFILES_H
#define FINDFILES_H

#include "PfVector.h"

// name true
struct PetzFindStruct {
	char m_name[MAX_PATH];
	char m_path[MAX_PATH];	// from the folder of the search, with a \ at the end
};

class FindFiles {
public:
	typedef PetzFindStruct FoundFile;	// guessed name

	FindFiles();
	~FindFiles();
	virtual bool FoundFileProgress(const char *directory);	// false: stop
	virtual bool FoundAFile(const char *path, const char *name);	// false: leave it out
	void Find(const char *directory, const char *pattern, int depth);
	void GetFoundFile(int i, char *text);
	void GetFoundFileName(int i, char *text);
	void GetFoundFileRelativePath(int i, char *text);
	bool _FindFiles(const char *directory, const char *relative, const char *pattern, int depth);

	pfvector<FoundFile, const char *> m_files;	// 0x04
	char m_directory[MAX_PATH];	// 0x010
	char m_pattern[MAX_PATH];	// 0x114
};

#endif
