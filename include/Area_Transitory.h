// A scene for a while, over the whole screen: the one before it comes back. True names, fields guessed.
#ifndef AREA_TRANSITORY_H
#define AREA_TRANSITORY_H

#include "Area.h"

class Area_Transitory : public Area {
public:
	virtual void SetUpMyWindow();	// 0x120
	virtual void GetMaxWindowSize(long &, long &) const;
	virtual void RealGoToArea();
	virtual void RealExitArea();
	static void RedrawAllWindowsNow(HWND);
	static void CloseNonModalDialogs();
	virtual bool GetPetzMenuEnabled() const { return false; }

	XTSmartPtr<Area *> m_lastArea;	// 0x0684
};

#endif
