// All states of the game, in the order of the exe, by the object that holds most of them. Names of the classes true,
// that they share a header is guessed. Made by tools/make_behaviour.py: change it there.
#ifndef STATES_H
#define STATES_H

#include "State.h"

// object 76
STATE(StatePreStalking);
STATE(StateCatStalking);
STATE(StatePouncing);
STATE(StateSnagPouncing);
STATE(StateSnagHanging);

// object 78
STATE(StateJumpIntoBasket);
STATE(StateDroppedInBasket);
STATE(StatePeekFromBasket);
STATE(StateEndPeekFromBasket);
STATE(StateJumpOutOfBasket);

// object 79
STATE(StateCatFighter);
STATE(StateCatFightee);
STATE(StateCatFightEnd);

// object 81
STATE(StateMounter);
STATE(StateSniffer);
STATE(StateContactee);
STATE(StateTosser);
STATE(StateTossee);
STATE(StateTosseeCatch);

// object 82
STATE(StateBlendDock);
STATE(StateBounceDock);
STATE(StateBounceContactDock);
STATE(StateCarryPetDock);
STATE(StateSkidorJumpDock);
STATE(StateBounceToRotation);
STATE(StatePickUpSprite);
STATE(StateDropSprite);
STATE(StateThrowSprite);
STATE(StateRegrabSprite);
STATE(StateJumpOnAndRideSprite);
STATE(StateLeanOnLedge);

// object 83
STATE(StateEatCapturedSprite);
STATE(StateEatDrinkFromBowl);
STATE(StateEatFromHand);

// object 86
STATE(StateMetascript);
STATE(StateMaltoscript);
STATE(StateFailSafeState);
STATE(StatePreExitPetDoor);
STATE(StateWaitBehindPetDoor);
STATE(StateExitPetDoor);
STATE(StateEnterPetDoor);
STATE(StateHeld);
STATE(StateDropped);
STATE(StateGimmeSpace);
STATE(StateCatMoment);
STATE(StateLookAroundAtToys);

// object 91
STATE(StatePrepareForJump);
STATE(StateJumpToEdge);
STATE(StateCrawlUpEdge);
STATE(StateCrawlAlongCeiling);
STATE(StateJumpToLedge);
STATE(StateBeOnLedge);
STATE(StateDroppedOntoLedge);

// object 92
STATE(StateLocomote);
STATE(StatePerformLocomote);
STATE(StateNewbornCrawl);
STATE(StateSpinOnAFoot);
STATE(StateTripAndSkid);
STATE(StateWaitBelowHorizon);
STATE(StateSleepWalk);

// object 93
STATE(StateConceive);

// object 96
STATE(StateNipper);
STATE(StateNippee);
STATE(StateNipToWrestle);

// object 107
STATE(StateCatJumpToCeiling);
STATE(StateSprayed);
STATE(StatePainted);
STATE(StatePotatoBug);

// object 110
STATE(StateSucklingStand);
STATE(StateSucklingOnBack);

// object 111
STATE(StateSwatting);
STATE(StateMayEndSwatting);

// object 113
STATE(StateTugger);
STATE(StateTuggee);
STATE(StateTugEnd);
STATE(StateTuggingToSnagging);
STATE(StateStealToyAttempt);
STATE(StateUserTugToyTugging);

// object 116
STATE(StateWrestler);
STATE(StateWrestlee);
STATE(StateWrestleSwitch);

// object 140
STATE(StatePetting);
STATE(StateMayEndPetting);
STATE(StateAfterPetting);
STATE(StateUpsetPetting);

#endif
