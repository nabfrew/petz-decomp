// The playpen: a window of its own with a picture of the player's choice. True names, fields guessed.
#ifndef AREA_PLAYPEN_H
#define AREA_PLAYPEN_H

#include "Area.h"

class Area_Playpen : public Area {
public:
	Area_Playpen();
	virtual bool UsesBackground() const { return true; }
	virtual bool GetHasClimbableWalls() const { return true; }
	virtual ~Area_Playpen();
	virtual void RealInitArea();
	virtual void RealGoToArea();
	virtual void RealExitArea();
	virtual void GetMaxWindowSize(long &, long &) const;
	virtual void AdjustMaximizedOrigin(long &, long &, long, long) const;
	virtual void AdjustNormalOrigin() const;
	virtual void MoveMyWindow(bool);
	virtual void ShowMyWindow() const;
	virtual int HandleWindozMessage(HWND, unsigned int, unsigned int, long, long &);
	virtual void DoPhysics(AlpoSprite *) const;
	virtual char *LoadAreaAboutText(const char *, char *, int) const;

	AreaLocationData m_loc;	// 0x0684
};

#endif
