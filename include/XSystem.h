// Questions to Windows. Names of the class, functions and s_FilterChars true, of parameters guessed.
#ifndef XSYSTEM_H
#define XSYSTEM_H

struct _stat;

class XSystem {
public:
	static bool Stat(const char *path, struct _stat &info);
	static bool DoesDirectoryExist(const char *path);
	static bool DoesFileExist(const char *path);
	static bool NonTestingKeyIsPressed(int key);
	static char *StripTrailingBlanksAndNonLegalChars(char *text);
	static mystring basename(const char *path, int end);
	static bool CheckACMAvail();
	static const char s_FilterChars[];
};

// at home in WSystem.cpp and called from twelve other objects; that it is declared here is guessed
void GetPetzString(int id, char *text, unsigned int size);

#endif
