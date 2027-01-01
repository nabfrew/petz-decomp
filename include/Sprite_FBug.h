// Bugs that fly through: a base, the kinds are in .toy files. It turns, lands, and comes back when it has left the screen.
// Names of the class and its functions true, of fields and parameters guessed.
#ifndef SPRITE_FBUG_H
#define SPRITE_FBUG_H

#include "ToySprite.h"

class Sprite_FBug : public ToySprite {
public:
	Sprite_FBug();
	enum BugState { eNew, eFlyLeft, eFlyRight, eRightToFront, eLeftToFront, eFrontToRight, eFrontToLeft, eFlyFront, eLand, eSit, eTakeoff };
	enum SoundType { eSoundStart, eSoundTurn, eSoundBack };

	virtual ~Sprite_FBug();
	virtual void SetUsed(AlpoSprite *);
	virtual void InitToyResources();
	virtual void PlayBugSound(SoundType type) = 0;
	virtual void RunUpdate();
	void DoJiggle();
	void ComputeNewSpeed();
	void DoInitialSetup();
	void SetStripAndState(const char *group, BugState state);
	void RandomizeDirection();
	void DoStateChange();

private:
	BugState m_state;	// 0x3c70
	int m_period;	// 0x3c74  so many frames until the next speed
	int m_count;	// 0x3c78
	XTPoint<int> m_speed;	// 0x3c7c
	int m_frames;	// 0x3c84  of the group that runs
	int m_frame;	// 0x3c88
	bool m_isTouched;	// 0x3c8c
	bool m_isOnScreen;	// 0x3c8d
};

#endif
