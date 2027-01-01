// The screen saver. True names, fields guessed.
#ifndef AREA_SCREENSAVER_H
#define AREA_SCREENSAVER_H

#include "Area_Transitory.h"
#include "AlpoSprite.h"
#include "SSvGlobals.h"

class Area_ScreenSaver : public Area_Transitory {
public:
	Area_ScreenSaver();
	virtual void RunUpdate() { Host::RunUpdate(); }
	virtual bool UsesBackground() const { return g_SSvGlobals->m_useWallpaper; }
	virtual void DoPhysics(AlpoSprite *sprite) const { sprite->Do2DPhysics(); }
	virtual bool GetMoveCase() const { return false; }
	virtual bool GetMovePetz() const { return false; }
	virtual void HidePetz() {}
	virtual bool GetShowWind() const { return false; }
	virtual EShlMode GetShlMode() const { return (EShlMode)4; }
	virtual void RealInitArea();
	virtual void SetUpMyWindow();
	virtual void AdjustNormalOrigin() const;
	virtual int HandleWindozMessage(HWND, unsigned int, unsigned int, long, long &);
	void DoWM_USER_SSVACTIVATE(HWND, unsigned int, HWND);
	static void DoIDM_FILE_ACTIVATESSV();
	static void DoIDM_OPTIONS_SCREENSAVER();
	int HandleScreenSaverMessage(HWND, unsigned int, unsigned int, long, long &);
	virtual void RealGoToArea();
	virtual void RealExitArea();
	void EndScreenSaver(HWND);
	bool DoPasswordCheck(HWND);

	bool m_askingPassword;		// 0x0694
	XTPoint<int> m_mouse;		// 0x0698  where the pointer was at the start; 2 pixels or more end the saver
	HINSTANCE m_passwordLibrary;	// 0x06a0  PASSWORD.CPL
	bool (WINAPI *m_verifyPassword)(HWND);	// 0x06a4
	HWND m_saverWindow;		// 0x06a8
	XTRect<int, long> m_lastRect;	// 0x06ac  of the game before the saver
	int m_lastFrame;		// 0x06bc  the count of pictures when it ended
	bool m_valid;			// 0x06c0  whether m_lastFrame is
	bool m_startedOverFullscreen;	// 0x06c1
};

#endif
