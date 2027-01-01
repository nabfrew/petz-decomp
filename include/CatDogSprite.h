// The two kinds of pets, from which the breeds in their own files are derived. Names of the classes and their
// functions true, the name of the file is guessed.
#ifndef CATDOGSPRITE_H
#define CATDOGSPRITE_H

#include "PetSprite.h"

class CatSprite : public PetSprite {
public:
	CatSprite();
	virtual bool GetIsDogz() const;
	virtual bool GetIsCatz() const;
};

class DogSprite : public PetSprite {
public:
	DogSprite();
	virtual bool GetIsDogz() const;
	virtual bool GetIsCatz() const;
};

#endif
