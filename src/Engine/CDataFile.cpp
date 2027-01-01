#include "PetzCommon.h"
#include <stdio.h>
#include "CDataFile.h"
#include "ShlGlobals.h"

const CDataFile g_DataFile("Software\\PF.Magic\\Petz 4", 0x4000007);

CDataFile::CDataFile(const char *company, const char *version)
{
	strcpy(m_company, company); strcpy(m_version, version);
	strcpy(m_key, m_company); strcat(m_key, "\\"); strcat(m_key, m_version);
}

CDataFile::CDataFile(const char *company, int version)
{
	char text[0x34]; CShlGlobals::MakeVersionString(text, version & 0xfffffff);
	strcpy(m_company, company); strcpy(m_version, text); strcpy(m_key, m_company); strcat(m_key, "\\"); strcat(m_key, m_version);
}

void CDataFile::ZapKeys() const
{
	RegDeleteKey(HKEY_LOCAL_MACHINE, m_company);
}

void CDataFile::SetInstData(const char *key, const void *data, unsigned long size, unsigned long type) const
{
	HKEY place = 0;
	if (!key || !data || !m_key[0])
		return;
	if (RegCreateKeyEx(HKEY_LOCAL_MACHINE, m_key, 0, 0, 0, KEY_ALL_ACCESS, 0, &place, 0) == ERROR_SUCCESS) {
		if (size > 0x800) {
			char path[MAX_PATH];
			DWORD length = sizeof(path);
			FILE *file;
			if (RegQueryValueEx(place, key, 0, 0, (BYTE *)path, &length) != ERROR_SUCCESS || (file = fopen(path, "wb")) == 0) {
				char name[MAX_PATH];
				CreateDirectory(CShlGlobals::MakeFullPath("\\Resource\\Keys", 0), 0);
				XSystem::StripTrailingBlanksAndNonLegalChars(strcpy(name, key));
				const char *full = CShlGlobals::MakeFullPath(strcat(strcat(strcpy(path, "\\Resource\\Keys\\"), name), ".lkv"), 0);
				file = fopen(full, "wb");
				if (!file || RegSetValueEx(place, key, 0, REG_SZ, (const BYTE *)full, strlen(full) + 1) != ERROR_SUCCESS)
					goto failed;
			}
			if (fwrite(data, 1, size, file) != size || fclose(file) != 0) {
failed:
				if (file)
					fclose(file);
			}
		} else
			RegSetValueEx(place, key, 0, type, (const BYTE *)data, size);
		RegCloseKey(place);
	}
	if (strcmp("Petz Root Path", key) == 0) {
		if (RegCreateKeyEx(HKEY_LOCAL_MACHINE, "SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\App Paths\\Petz 4.exe", 0, 0, 0, KEY_ALL_ACCESS, 0, &place, 0) == ERROR_SUCCESS) {
			if (RegSetValueEx(place, "Path", 0, REG_SZ, (const BYTE *)data, size) == ERROR_SUCCESS) {
				char path[MAX_PATH];
				strcpy(path, (const char *)data); strcat(path, "\\Petz 4.exe");
				RegSetValueEx(place, 0, 0, REG_SZ, (const BYTE *)path, strlen(path) + 1);
			}
			RegCloseKey(place);
		}
	}
}

bool CDataFile::GetInstData(const char *key, void *data, unsigned long size, unsigned long type, bool readOnly) const
{
	HKEY place = 0;
	if (!key || !data || !m_key[0])
		return false;
	long result = RegOpenKeyEx(HKEY_LOCAL_MACHINE, m_key, 0, readOnly ? KEY_READ : KEY_ALL_ACCESS, &place);
	if (result == ERROR_SUCCESS) {
		if (size > 0x800) {
			char path[MAX_PATH];
			DWORD length = sizeof(path);
			FILE *file;
			if (RegQueryValueEx(place, key, 0, 0, (BYTE *)path, &length) == ERROR_SUCCESS && (file = fopen(path, "rb")) != 0
				&& fread(data, 1, size, file) == size && fgetc(file) == EOF && fclose(file) == 0)
				result = ERROR_SUCCESS;
			else
				result = ERROR_CANTREAD;
		} else
			result = RegQueryValueEx(place, key, 0, 0, (BYTE *)data, &size);
		RegCloseKey(place);
	}
	return result == ERROR_SUCCESS;
}

void CDataFile::DelInstData(const char *key) const
{
	HKEY place = 0;
	if (RegOpenKeyEx(HKEY_LOCAL_MACHINE, m_key, 0, KEY_ALL_ACCESS, &place) == ERROR_SUCCESS) {
		RegDeleteValue(place, key);
		RegCloseKey(place);
	}
}

bool CDataFile::GetInstPFBool(const char *key, bool value, bool readOnly) const
{
	bool result = value;
	GetInstData(key, &result, sizeof(result), REG_BINARY, readOnly);
	return result;
}

void CDataFile::SetInstPFBool(const char *key, bool value) const
{
	SetInstData(key, &value, sizeof(value), REG_BINARY);
}

int CDataFile::GetInstPFInt(const char *key, int value, bool readOnly) const
{
	int result = value;
	GetInstData(key, &result, sizeof(result), REG_BINARY, readOnly);
	return result;
}

void CDataFile::SetInstPFInt(const char *key, int value) const
{
	SetInstData(key, &value, sizeof(value), REG_BINARY);
}

bool CDataFile::GetInstCString(const char *key, char *value, unsigned int size, bool readOnly) const
{
	return GetInstData(key, value, size, REG_SZ, readOnly);
}

void CDataFile::SetInstCString(const char *key, const char *value) const
{
	SetInstData(key, value, strlen(value) + 1, REG_SZ);
}
