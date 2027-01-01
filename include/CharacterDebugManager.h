// Lists what a character has in mind, for the authors. Names of the class and its functions true, of the field
// guessed; the name of the file is guessed.
#ifndef CHARACTERDEBUGMANAGER_H
#define CHARACTERDEBUGMANAGER_H

#include "PfVector.h"

class AlpoSprite;
class CharacterSprite;

class CharacterDebugManager {
public:
	virtual ~CharacterDebugManager() { }
	virtual void InitCharacterDebugManager(CharacterSprite *);	// 0x04
	virtual bool PauseCharacter();	// 0x08
	virtual int GetAllGoalStrings(pfvector<char *, const char *> &);	// 0x0c
	virtual int GetMyGoalStrings(pfvector<char *, const char *> &);	// 0x10
	virtual void GetAllSprites(pfvector<AlpoSprite *, const char *>);	// 0x14
	virtual void DeleteGoal(int);	// 0x18

	CharacterSprite *m_sprite;	// 0x4
};

#endif
