// States of the mouse above its ordinary ones. Names of the class, its functions and the enum true, of its values
// and the field guessed; the name of the file is guessed.
#ifndef GLOBALMOUSESTATEMACHINE_H
#define GLOBALMOUSESTATEMACHINE_H

#include "XStateMachine.h"

class MouseSprite;
enum MouseGlobalState { eMouseInHole = 1, eMouseExplore = 2, eMouseFlee = 3 };

class GlobalMouseStateMachine : public StateMachine {
public:
	virtual void Dispatch(bool, bool);
	virtual void NewState(MouseGlobalState);	// 0x20
	virtual void InitMouseGlobalState(MouseSprite *);	// 0x24
	virtual MouseGlobalState GetState();	// 0x28

	MouseSprite *m_mouse;	// 0x44
};

#endif
