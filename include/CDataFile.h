// The game's settings, kept in the registry. Names of functions and types are true, of parameters guessed.
#ifndef CDATAFILE_H
#define CDATAFILE_H

class CDataFile {
public:
	CDataFile(const char *, const char *);
	CDataFile(const char *, int);
	void ZapKeys() const;
	void SetInstData(const char *key, const void *data, unsigned long size, unsigned long type) const;
	bool GetInstData(const char *key, void *data, unsigned long size, unsigned long type, bool) const;
	void DelInstData(const char *key) const;
	bool GetInstPFBool(const char *key, bool, bool) const;
	void SetInstPFBool(const char *key, bool value) const;
	int GetInstPFInt(const char *key, int, bool) const;
	void SetInstPFInt(const char *key, int value) const;
	bool GetInstCString(const char *key, char *value, unsigned int size, bool) const;
	void SetInstCString(const char *key, const char *value) const;

private:				// guessed names; sizes of the first two by their places
	char m_company[0x1000];
	char m_version[0x1000];
	char m_key[0x1000];		// 0x2000  size by the place of what stands behind g_DataFile
};

extern const CDataFile g_DataFile;

#endif
