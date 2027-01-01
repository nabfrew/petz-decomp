// Pets of the older games: Dogz 1, Catz 1, Petz II and Petz 3. Names of functions and types true, the rest guessed.
#ifndef IMPORT_H
#define IMPORT_H

#include "FindFiles.h"

enum ELoadType;

enum EImportType { eImportDogz1, eImportCatz1, eImportPetz2, eImportPetz3 };	// value names guessed

// what the player wants
enum tag_ImportResultType { eImportSearchAll, eImportSearchLocal, eImportPickFile, eImportCancel };	// value names guessed

// Looks for the files of an older game and imports each that it finds.
class PetzFindFiles : public FindFiles {
private:
	virtual bool FoundFileProgress(const char *directory);
	virtual bool FoundAFile(const char *path, const char *name);

public:
	char m_drive[12];	// 0x218  c:\ and so on
	EImportType m_type;	// 0x224
	char m_adopted[MAX_PATH];	// 0x228  the folder of the own pets, which is left out
};

bool TranslateBreedName(ELoadType type, char *name);
tag_ImportResultType ImportAreYouSureDialog(EImportType type);
int GetNumDrives(bool *drives, bool withNetwork);
int ImportAnyPetz(EImportType type, bool pickFile);
int ResolveDuplicateName(char *name);
HWND DoImportPetzIIWaitDialog(int count);

#endif
