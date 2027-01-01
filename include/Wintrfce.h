// The dialogs of the program and what they share. Names of functions, classes and enums true, unless said otherwise.
#ifndef WINTRFCE_H
#define WINTRFCE_H

#include "XDLink.h"

class Sprite_Pict;

// The two fonts of the papers of adoption. Names of the class and its functions true, of fields guessed.
class AdoptFonts {
public:
	AdoptFonts();
	~AdoptFonts() { ClearFonts(); }	// guessed
	static int CALLBACK CheckIfFontInSystem(ENUMLOGFONTEX *, NEWTEXTMETRICEX *, int, LPARAM);
	void ClearFonts();
	AdoptFonts &Init();

	HFONT m_text;		// 0x0
	HFONT m_pledge;		// 0x4
	bool m_8;
	bool m_isLarge;		// 0x9  the font of Windows is
};
extern AdoptFonts *g_AdoptFonts;

enum EPhotoType { PhotoThis, PhotoNext, PhotoAll };	// the names of the values are guessed
enum EIntroExitDialogMode { IntroExitStart = 0, IntroExitStop = 1, IntroExitSwap = 2, IntroExitTrial = 3, IntroExitLast = 4 };	// the names of the values are guessed

int DoIntroExitDialogs(EIntroExitDialogMode, bool, bool);
void DoHelpThing(bool isContents);
void DoGeneralDialog();
void DoAboutDialog();
void DoAboutAreaDialog();
bool GetSerialNumber();
bool GetWebConfirmationDialog();
void DoRestorePetColor(int place);
void DoCopyPetDialog(int petID);
void DoSpayPetDialog(int petID);
void DoReturnPetDialog(int petID);
void DoRenamePetDialog(int petID);
void DoVoiceRecPracticeDialog();
void DoOnHisOwnPetDialog(int petID);
void DoBirthDialog(int petID);
void DoPetProfileDialog(int petID);
void DoTravelDiaryDialog();
void DoLoadPictureDialog(XTSmartPtr<Sprite_Pict *> picture);
void DoPhotoDialog(EPhotoType type);
void CreateSplashScreen();
void DestroySplashScreen();
void PreparePopupMenu(HMENU menu, unsigned int id, bool isAll);
void PreparePopupMenuOnStage(HMENU menu, unsigned int id);

// True name, and that it is made from an XTRect and from a RECT. Guessed: the constructor from four numbers, shown by
// the call of Set for WM_SIZE in DoWndProc.
template <class T, class S> struct CXTRect : public XTRect<T, S> {
	CXTRect(T l, T t, T r, T b) { Set(l, t, r, b); }
	CXTRect(const RECT &r) { Set(r.left, r.top, r.right, r.bottom); }
};

// True name. What its parameter is called and that it takes the type so is guessed.
template <class To, class From> inline To DownCast(const From &from)
{
	return (To)from;
}

#endif
