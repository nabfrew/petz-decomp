// What the dialogs share. Names of the class and of the variable true, of fields guessed, many
// after their keys in the registry.
#ifndef DLGGLOBALS_H
#define DLGGLOBALS_H

#include "XPoint.h"

// So many generations the family tree shows. The name is true; that it stands in this header is guessed: it is in one
// that Wintrfce.cpp includes before Sprites.h (order of the symbols of object 73).
static const int c_MaxTreeGenShown = 8;

class CDlgGlobals {
public:
	CDlgGlobals();
	~CDlgGlobals();
	void LoadGlobals();
	void SaveGlobals();

	HWND m_gasGaugeWindow;		// 0x00
	XTRect<int, long> m_splash;	// 0x04  where the picture stands that is shown while the game starts; CreateSplashScreen
	XTRect<int, long> m_familyTree;	// 0x14  "Family Tree Position"
	HWND m_24;			// 0x24  told when the pet that plays the host has left the picture
	bool m_28;			// 0x28
	bool m_29;			// 0x29
	int m_maxAutoSavePhotos;	// 0x2c  "Max Auto Save Photos"
	bool m_30;			// 0x30
	int m_dialogs;			// 0x34  counts the boxes and dialogs shown
	int m_38;			// 0x38
	XTRect<int, long> m_photoDialog;	// 0x3c  "Photo Dialog Position"
	XTRect<int, long> m_makeStarter;	// 0x4c  "Make Starter Position"
	HINSTANCE m_intro;		// 0x5c  Intro Retail.dll
	bool m_60;			// 0x60
	bool m_61;			// 0x61
	char m_photoPath[MAX_PATH];	// 0x62  the folder PetzPix
	bool m_confirmWebLaunch;	// 0x166  "Confirm Web Launch"
	bool m_warnUsedNametag;		// 0x167  "Warn Used Nametag"
	bool m_168;			// 0x168
	bool m_169;			// 0x169
	bool m_16a;			// 0x16a
	bool m_warnMonitor;		// 0x16b  "Warn About Monitor"
	bool m_16c;			// 0x16c  show the message that there is no sound; "Warn About Sound Init"
	bool m_16d;			// 0x16d  that sounds need the audio compression of Windows; "Warn About No ACM"
	bool m_16e;			// 0x16e  about another error of it; "Warn About Bad ACM"
	bool m_16f;			// 0x16f  that sounds have only 8 bits; "Warn About 8Bit Sound"
	bool m_warnMakingPet;		// 0x170  "Warn About Making Pet"
	bool m_warnPerformance;		// 0x171  "Warn About Performance"
	bool m_warnWorkspace;		// 0x172  "Warn About Workspace"
	bool m_warnNoBreed;		// 0x173  "Warn About No Breed"
	bool m_174;			// 0x174  "Warn About No Breed" as well: the original's mistake
	bool m_175;			// 0x175  that speech recognition does not start; "Warn About No Voice Rec"
	bool m_176;			// 0x176  that nobody has trained it; "Warn About No Family Model"; size true: 0x178 bytes
};

extern CDlgGlobals *g_DlgGlobals;

#endif
