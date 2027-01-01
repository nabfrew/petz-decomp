// The game between two pictures: which pet comes out, the loop's part for the scene. Names of the class and its
// functions true.
#ifndef PETMODULE_H
#define PETMODULE_H

#include "PfVector.h"

class PetSprite;

class PetModule {
public:
	virtual ~PetModule();	// 0x000
	PetModule();
	void ThunkInlines();
	void InitPetModule();
	void GetPetToComeOutOnStartup(int &index);
	void GetNonDependentPetsArray(pfvector<PetSprite *, const char *> &pets, bool &isOut, int &index);
	bool GetIsFreeToTakeOutPet(pfvector<PetSprite *, const char *> &pets);
	void GetPetsNotOut(pfvector<int, const char *> &notOut, int &recent, int &index, pfvector<PetSprite *, const char *> &pets);
	void GetMostNeglectedPet(pfvector<int, const char *> &notOut, int &best, int &neglect);
	void GetRandomPetToComeOut(pfvector<int, const char *> &notOut, int &index, pfvector<PetSprite *, const char *> &pets);
	void CheckForPetToComeOut();
	void DoDrawFrame();
	void HandleVoiceRec();
};

ErrorType InitGlobalPetzData();
void DeleteGlobalPetzData();

#endif
