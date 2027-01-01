// States of a pet above its ordinary ones; they do nothing. Names of the class and its functions true, of the field
// guessed; the name of the file is guessed.
#ifndef GLOBALPETSTATEMACHINE_H
#define GLOBALPETSTATEMACHINE_H

#include "XStateMachine.h"
#include "XDLink.h"

class PetSprite;
enum PetGlobalState;

class GlobalPetStateMachine : public StateMachine {
public:
	virtual void Dispatch(bool, bool);
	virtual void NewState(PetGlobalState);	// 0x20
	virtual void InitPetGlobalState(PetSprite *);	// 0x24
	virtual PetGlobalState GetState();	// 0x28

	XTSmartPtr<PetSprite *> m_pet;	// 0x44
};

#endif
