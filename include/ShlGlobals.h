// What the whole program shares. Names of the classes and functions true, of fields guessed, many after their keys in
// the registry; m_xxx: its place, use not known.
#ifndef SHLGLOBALS_H
#define SHLGLOBALS_H

#include "PfVector.h"
#include "XStruct.h"

enum EShlMode;
enum ERunMode;

#include "XSystem.h"
#include "XTimestamp.h"

class CMouseTrap;

// Leaves the current directory as it was found. Name and destructor true, the rest guessed.
class StSaveCurrentDirectory {
public:
	StSaveCurrentDirectory(const char *path = 0)
	{
		if (!GetCurrentDirectory(sizeof(m_path), m_path))
			m_path[0] = 0;
		else if (path)
			SetCurrentDirectory(path);
	}
	~StSaveCurrentDirectory()
	{
		if (m_path[0])
			SetCurrentDirectory(m_path);
	}

	char m_path[0x124];
};

// Fields with a name in quotation marks are kept in the registry under that name.
class CShlGlobals {
public:
	CShlGlobals(HINSTANCE instance);
	~CShlGlobals();
	const XTRect<int, long> &SetShlRect(const XTRect<int, long> &rect);
	HMENU LoadPopupMenu(int id);
	static void MakeVersionString(char *, int);
	static const char *MakeFullPath(const char *, char *);
	HINSTANCE LoadAndCheckLibrary(const char *name, bool, long, long);
	void LoadGlobalsNeededForSSV();
	void LoadGlobals();
	void UpdateSearchOrder();
	void LoadResourcesAndInitMode();
	void SaveGlobals();
	void SavePetsLeftOut();
	void BeginInitGasGuage();
	void EndInitGasGuage();
	void UpdateInitGasGuage();

	bool m_00;			// 0x000
	bool m_debugToMono;		// 0x001  "Debug To Mono"
	bool m_fastRender;		// 0x002  "Fast Render"
	bool m_veryFastRender;		// 0x003  "Very Fast Render"
	bool m_keypressDebug;		// 0x004  "Keypress Debug Stuff"
	bool m_voiceTestData;		// 0x005  "VRec Test Data"
	bool m_profileInfo;		// 0x006  "Profile Info"
	bool m_debugScreenSaver;	// 0x007  "Debug Screen Saver"
	bool m_testExceptions;		// 0x008  "Test Exceptions"
	bool m_hyperMode;		// 0x009  "Hyper Mode"
	bool m_showSliderBrain;		// 0x00a  "Show Slider Brain"
	bool m_showGoals;		// 0x00b  "Show Goals"
	bool m_showEmotions;		// 0x00c  "Show Emotions"
	bool m_showPaletteRamp;		// 0x00d  "Show Palette Ramp"
	bool m_longevity;		// 0x00e  "Longevity"
	bool m_noPetsInSSV;		// 0x00f  "No Pets in SSV"
	bool m_10;			// 0x010
	bool m_noXCursor;		// 0x011  "No XCursor"
	int m_cprintfChannels;		// 0x014  "Cprintf Channels"
	bool m_18;			// 0x018  look for files before resources
	bool m_searchFilesFirst;	// 0x019  "Search Files First"
	bool m_searchResourcesFirst;	// 0x01a  "Search Resources First"
	bool m_searchDefault;		// 0x01b  "Search Default"
	bool m_firstTimeRun;		// 0x01c  "First Time Run"
	int m_conceptions;		// 0x020  "Number Conceptions"
	XTimestamp m_firstLaunched;		// 0x024  "Time First Launched"
	bool m_28;			// 0x028
	bool m_29;			// 0x029  minimized
	bool m_2a;			// 0x02a
	bool m_2b;			// 0x02b  no debug windows if set
	bool m_2c;			// 0x02c
	bool m_2d;			// 0x02d
	bool m_2e;			// 0x02e
	int m_30;			// 0x030
	int m_34;			// 0x034  the version, 0x44000007
	char m_rootPath[MAX_PATH];	// 0x038  "Petz Root Path"
	char m_programName[MAX_PATH];	// 0x13c  "Petz Full Program Name"
	char m_userName[50];		// 0x240  "Last User Name Entered"
	EShlMode m_shellMode;		// 0x274
	ERunMode m_runMode;		// 0x278  "Run Mode"
	ERunMode m_lastRunMode;		// 0x27c  "Last Run Mode"
	int m_280;			// 0x280  0, 1 or 2; decides how long the gauge is by default
	HDC m_displayDC;		// 0x284
	// The whole screen. Its area is the largest waste XRegion::RealAppend allows; its size is that of the screen while
	// a picture of it is made (XDrawPort::MakePictureFromRect).
	XTRect<int, long> m_288;	// 0x288
	int m_screenDepth;		// 0x298  bits a pixel
	XTRect<int, long> m_place;	// 0x29c  the screen without the bar of Windows; a dialog is put in its middle
	XTRect<int, long> m_screen;	// 0x2ac
	XTPoint<int> m_2bc;		// 0x2bc  added to a place that the mouse is moved to
	bool m_2c4;			// 0x2c4
	class CharacterSprite *m_2c8;	// 0x2c8  the pet whose turn it is?
	CMouseTrap *m_mouseTrap;	// 0x2cc
	pfarray<char, 10> m_2d0;			// 0x2d0
	pfarray<char, 10> m_2da;			// 0x2da
	pfarray<char, 10> m_2e4;			// 0x2e4
	pfarray<char, 10> m_2ee;			// 0x2ee
	pfarray<XTPoint<int>, 10> m_mouse;	// 0x2f8  where the mouse is and where it was before, the newest first
	pfarray<short, 4> m_petsInPlaypen;	// 0x348  "Pets in Playpen", their numbers
	int m_timesRun;			// 0x350  "Number Times Run"
	time_t m_launched;		// 0x354
	time_t m_lastLaunched;		// 0x358  "Time Last Launched"
	bool m_isNewDay;		// 0x35c
	long m_360;			// 0x360
	int m_364;			// 0x364
	int m_368;			// 0x368  14 on the first run, otherwise 14 times 15 to 24
	int m_gasGaugeOn;		// 0x36c
	int m_gasGaugeEnd;		// 0x370
	int m_gasGaugeCount;		// 0x374
	bool m_autoSavePhotos;		// 0x378  "Auto Save Photos"
	bool m_photoHasBackground;	// 0x379  "Photo Has Background"
	bool m_cameraMovieMode;		// 0x37a  "Camera Movie Mode"
	int m_maxMovies;		// 0x37c  "Max Number Movies"
	bool m_380;			// 0x380  "Play Sound Effects"
	bool m_381;			// 0x381  "Play Area Sounds"
	bool m_382;			// 0x382  "Only Sound in Front"
	bool m_coverMouseHole;		// 0x383  "Cover Mouse Hole"
	bool m_noHosts;			// 0x384  "No Hosts in Scene"
	bool m_wantBannerHelp;		// 0x385  "Want Banner Help"
	bool m_wantDoorLocked;		// 0x386  "Want Door Locked"
	bool m_startFullscreen;		// 0x387  "Start in Fullscreen"
	char m_wallpaper[MAX_PATH];	// 0x388  "Playpen Wallpaper"
	XTPoint<int> m_48c;		// 0x48c
	bool m_494;			// 0x494
	class Sprite_PCan *m_paintCan;	// 0x498  whose colours the menu shows
	int m_49c;			// 0x49c
	HINSTANCE m_instance;		// 0x4a0
	// further places for resources and for sounds; the type is proven by the destructor
	pfvector<HINSTANCE, const char *> m_libraries;		// 0x4a4
	pfvector<HINSTANCE, const char *> m_soundLibraries;	// 0x4b0
	int m_4bc;			// 0x4bc
	HMENU m_menu;			// 0x4c0  of the main window
	HCURSOR m_cursor;		// 0x4c4  the pointer that is shown
	HWND m_window;			// 0x4c8  the main window
	HWND m_soundWindow;		// 0x4cc  given to DirectSound
	int m_4d0;			// 0x4d0
	int m_4d4;			// 0x4d4
	int m_dialogs;			// 0x4d8  counts the boxes and dialogs open now
	bool m_4dc;			// 0x4dc
	char m_version[0x100];		// 0x4dd  m_34 as text
	char m_5dd[0x100];		// 0x5dd
	bool m_6dd;			// 0x6dd
	HMENU m_popupMenu;		// 0x6e0
	StSaveCurrentDirectory *m_savedDirectory;	// 0x6e4; size true: 0x6e8 bytes

	// Guessed name and place. That it is a function in place is shown by four files, each on its own: Sprite_PBru,
	// Sprite_Adpt, Wintrfce and Sprite_Case, where g_ShlGlobals is read once for all of it
	HMENU NewPopupMenu()
	{
		if (m_popupMenu)
			DestroyMenu(m_popupMenu);
		return m_popupMenu = CreatePopupMenu();
	}
	// Guessed name. At least five small calls are shown to stand where InitializeThrowRequest reads m_mouse.
	const XTPoint<int> &GetMouse(int i) const { return m_mouse[i]; }
};

extern CShlGlobals *g_ShlGlobals;

// Guessed names. That both are functions in place is proven by functions that match with them and not with the expression
// written out: PlanGoToOpenArea::Execute and PlanTrickSlideOnWall::Execute for the first, XBallz::SetIndivBallIndex and
// Area_ScreenSaver::EndScreenSaver for the second
// (the screen saver is running: no debug windows, and the pets come in from outside).
inline const XTRect<int, long> &GetScreen() { return g_ShlGlobals->m_screen; }
inline bool IsSaverOn() { return g_ShlGlobals && g_ShlGlobals->m_2b; }

void NewGlobals(HINSTANCE instance);

#endif
