// The desktop as scene. True names, fields guessed.
#ifndef AREA_FULLSCREEN_H
#define AREA_FULLSCREEN_H

#include "Area_Transitory.h"
#include "AlpoSprite.h"

class Area_Fullscreen : public Area_Transitory {
public:
	virtual void RealInitArea();
	virtual void RealGoToArea();
	virtual void KillTempAlpo();
	virtual int HandleWindozMessage(HWND, unsigned int, unsigned int, long, long &);
	virtual void AdjustNormalOrigin() const;
	virtual EShlMode GetShlMode() const { return (EShlMode)3; }
	virtual void DoPhysics(AlpoSprite *sprite) const { sprite->Do2DPhysics(); }

	bool m_deactivated;	// 0x0694  another program was in front, a new picture of the screen is needed
};

#endif
