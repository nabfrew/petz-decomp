// A balloon, blown up by a machine.
// Names of the class and its functions true, of fields and parameters guessed.
#ifndef SPRITE_BALLOON_H
#define SPRITE_BALLOON_H

#include "ToySprite.h"

class BalloonInterface;

// What blows a balloon up; the class itself is in a .toy file only. The name of its function is guessed.
class BalloonMachineInterface {
public:
	virtual void BalloonDetached(BalloonInterface *balloon, int why) = 0;	// 0x000  2: burst, 3: taken off, 4: gone
};

class BalloonInterface {
public:
	virtual void DoInflate() = 0;	// 0x000
	virtual void AttachToMachineAt(const XTPoint<int> &place, BalloonMachineInterface *machine) = 0;	// 0x004
	virtual void MachineDetached() = 0;	// 0x008
};

class Sprite_Balloon : public ToySprite, public BalloonInterface {
public:
	Sprite_Balloon();
	virtual ~Sprite_Balloon();
	virtual XTPoint<int> GetHoldMagic() const;
	virtual void InitToyResources();
	virtual void RunUpdate();
	bool IsFloating();
	virtual void RunClicksDropped(const char *, const char *);
	virtual void PlayFoleySound(EFoleySound, EFlavor);
	virtual void DoInflate();
	virtual void RunClicksGrabbed(const char *);
	virtual void AttachToMachineAt(const XTPoint<int> &, BalloonMachineInterface *);
	virtual void MachineDetached();

private:
	int m_state;	// 0x3c74  1: empty, 2: being blown up, 3: full, 4: in the air, 5: burst, 6: on the ground
	BalloonMachineInterface *m_machine;	// 0x3c78
};

#endif
