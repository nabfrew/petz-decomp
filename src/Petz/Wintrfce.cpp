#include "PetzCommon.h"
#include <stdio.h>
#include <shlobj.h>
#include <windowsx.h>
#include "XStruct.h"
#include "PfVector.h"
#include "XDrawPort.h"
#include "ShlGlobals.h"
#include "DlgGlobals.h"
#include "Sprites.h"
#include "PetzApp.h"
#include "WarnErr.h"
#include "VoiceRec.h"
#include "WinMenu.h"
#include "DxSound.h"
#include "XCursor.h"
#include "WDib.h"
#include "CommentInfo.h"
#include "CDataFile.h"
#include "VoiceRecWordToken.h"
#include "CustomDictionary.h"
#include "VeterinaryInfo.h"
#include "PetzIcons.h"
#include "XDib.h"
#include "DownloadInfo.h"
#include "XSecure.h"
#include "SSvGlobals.h"
#include "CursorSprite.h"
#include "PetSprite.h"
#include "Personality.h"
#include "Affinity.h"
#include "MouseSprite.h"
#include "Sprite_Util.h"
#include "PetzMatch.h"
#include "MiceMatch.h"
#include "Oberon.h"
#include "DirSpyTask.h"
#include "Sprite_Pict.h"
#include "XStage.h"

enum EStretchType { StretchNone, StretchFull, StretchInside };	// the names of the values are guessed
enum EAlignMode { AlignLeft, AlignCentre };	// the names of the values are guessed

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

void PaintHBITMAPToDlgItemHANDLE(HBITMAP, HWND, HDC, int, int, EStretchType);
void PaintTextToDlgItemHANDLE(HFONT, char *, HWND, HDC, int, EAlignMode, int);
HBITMAP LoadBitmapWithPalette(HINSTANCE, const char *, HPALETTE);

char s_TrialUName[256], s_TrialBName[256], s_TrialSName[256], s_TrialSerialNum[50];
static char s_MonthText[12][10] = {
	"January", "February", "March", "April", "May", "June",
	"July", "August", "September", "October", "November", "December"
};
static char s_DayType[4][3] = { "st", "nd", "rd", "th" };

enum EPhotoType { PhotoThis, PhotoNext, PhotoAll };	// the names of the values are guessed
enum EIntroExitDialogMode { IntroExitStart = 0, IntroExitStop = 1, IntroExitSwap = 2, IntroExitTrial = 3, IntroExitLast = 4 };	// the names of the values are guessed

int DoIntroExitDialogs(EIntroExitDialogMode, bool, bool);
HANDLE GetDIBHandleForBitmapResource(HINSTANCE, int, bool);
void DrawTextToDlgItemHANDLE(HFONT, char *, HWND, HDC, int, unsigned int, int);
void PaintDIBToDlgItemHANDLE(HANDLE, HWND, HDC, int, int, EStretchType);
BOOL CALLBACK PrefsDlgProc(HWND, UINT, WPARAM, LPARAM);
BOOL CALLBACK AboutDlgProc(HWND, UINT, WPARAM, LPARAM);
BOOL CALLBACK AboutAreaDlgProc(HWND, UINT, WPARAM, LPARAM);
BOOL CALLBACK NagDialogProc(HWND, UINT, WPARAM, LPARAM);
BOOL CALLBACK WebConfirmDialogProc(HWND, UINT, WPARAM, LPARAM);
BOOL CALLBACK SpayDialogProc(HWND, UINT, WPARAM, LPARAM);
BOOL CALLBACK VoiceRecPracticeDlgProc(HWND, UINT, WPARAM, LPARAM);
BOOL CALLBACK GotoCustomSceneDlgProc(HWND, UINT, WPARAM, LPARAM);
void ProfilePickPet(HWND, HWND);
LRESULT CALLBACK TreeWndProc(HWND, UINT, WPARAM, LPARAM);
BOOL CALLBACK PetProfileDlgProc(HWND, UINT, WPARAM, LPARAM);
BOOL CALLBACK BirthDlgProc(HWND, UINT, WPARAM, LPARAM);
BOOL CALLBACK AdoptPetDlgProc(HWND, UINT, WPARAM, LPARAM);
BOOL CALLBACK IntroDialogProc(HWND, UINT, WPARAM, LPARAM);
BOOL CALLBACK TravelDiaryDlgProc(HWND, UINT, WPARAM, LPARAM);
BOOL CALLBACK PhotoDlgProc(HWND, UINT, WPARAM, LPARAM);
void DoPhotoDialog(EPhotoType);
void ChangeDefaultButton(HWND, unsigned int, unsigned int);
BOOL CALLBACK ImportConfirmDlgProc(HWND, UINT, WPARAM, LPARAM);

bool s_SwapExitForDoneString, s_DisableExit;
int s_PetToRenameID, s_NumPetsPossible;
pfarray<short, 9> s_RestorePetUniqueID;
int numImages, curImageIndex, originalImageIndex;
int curPhotoEnlargeAmt;	// nothing here uses it

// A comment with the number of the pet or field that it belongs to. Names of the classes and functions true.
// Deletes what a pointer points to when it goes. Names of the class true, of the field guessed.
template <class T> class StObjectHolder {
public:
	StObjectHolder(T *&object) : m_object(&object) {}
	~StObjectHolder() { DeleteObject(*m_object); }
	static void DeleteObject(T *&object)	// guessed
	{
		if (object) {
			delete object;
			object = 0;
		}
	}

	T **m_object;
};

class TaggedCommentInfo : public CommentInfo {
public:
	TaggedCommentInfo();
	TaggedCommentInfo(int tag, const char *text, int length);
	virtual ~TaggedCommentInfo();

	int m_tag;	// 0x10
};

class AllCommentInfo : public pfvector<TaggedCommentInfo, const char *> {
public:
	TaggedCommentInfo &find(int tag);
	bool exists(int tag);
	void killAll();
};

// The pages of the diary of a journey, two to a sheet. Names of the class and functions true, of fields guessed.
class TravelDiary {
public:
	TravelDiary();
	virtual ~TravelDiary();
	void StreamOut(ostream &) const;
	void StreamIn(istream &);
	// Guessed name; in place in TravelDiaryDlgProc, where the diary is read only once for all of it
	void CountSheets()
	{
		int pages = 0;
		for (DiaryInfo *page = m_first; page->m_next; page = page->m_next)
			pages++;
		m_sheets = pages / 2 + 1;
	}

	int m_sheets;		// 0x04
	int m_8;
	bool m_c;
	DiaryInfo *m_first;	// 0x10
};

static pfvector<char *, const char *> practiceVocabList;
static HWND voiceRecPracticeDlgHwnd = 0;
static int voiceRecPracticeTries = 0;
static int voiceRecPracticeWord = 0;
char *nameList = 0;
AdoptFonts *g_AdoptFonts = 0;

// Guessed: the two that every dialog is shown between.
inline void BeginDialog()
{
	g_ShlGlobals->m_dialogs++;
	g_PetzApp.m_leftButton = false;
	g_PetzApp.m_rightButton = false;
}

// Guessed: one of them, over the main window.
inline int RunDialog(const char *name, BOOL (CALLBACK *proc)(HWND, UINT, WPARAM, LPARAM), LPARAM param)
{
	g_DlgGlobals->m_dialogs++;
	return DialogBoxParam(g_ShlGlobals->m_instance, name, g_ShlGlobals->m_window, (DLGPROC)proc, param);
}

inline HBITMAP PetzInfoPODandThumb::GetPictureHandle() const
{
	return m_picture ? m_picture->GetBitmap() : 0;
}

// Guessed: what Windows says about its last error.
inline void GetLastErrorText(char *text, int size)
{
	DWORD error = GetLastError();
	if (text) {
		*text = 0;
		if (error)
			FormatMessage(FORMAT_MESSAGE_FROM_SYSTEM, 0, error, MAKELANGID(LANG_NEUTRAL, SUBLANG_DEFAULT), text, size, 0);
	}
}

inline void EndDialogs()
{
	g_ShlGlobals->m_dialogs--;
}

// guessed
inline void ShowMissingFeature(int text, int id, HWND owner)
{
	BeginDialog();
	g_DlgGlobals->m_dialogs++;
	int result = DialogBoxParam(g_ShlGlobals->m_instance, MAKEINTRESOURCE(id), owner, (DLGPROC)NagDialogProc, text);
	EndDialogs();
	if (result == 0x419)
		DoIntroExitDialogs(IntroExitTrial, true, false);
}

void InitPetzDialogPalette(HWND dialog)
{
	PAINTSTRUCT paint;
	BeginPaint(dialog, &paint);
	if (XDrawPort::theirPalette) {
		HPALETTE old = SelectPalette(paint.hdc, XDrawPort::theirPalette, FALSE);
		RealizePalette(paint.hdc);
		SelectPalette(paint.hdc, old, FALSE);
	}
	EndPaint(dialog, &paint);
}

void DrawPaletteGrid(HDC dc, int size, int x, int y)
{
	RECT rect = { 0, 0, size, size };
	OffsetRect(&rect, x, y);
	for (int i = 0; i < 16; i++) {
		for (int j = 0; j < 16; j++) {
			HBRUSH brush = CreateSolidBrush(PALETTEINDEX(i * 16 + j));
			FillRect(dc, &rect, brush);
			DeleteObject(brush);
			OffsetRect(&rect, size, 0);
		}
		OffsetRect(&rect, -size * 16, size);
	}
}

// Written out, and not with ++ and +=: so many lines, and dear enough that PrefsDlgProc calls it.
BOOL DoScrollThing(HWND, int wParam, long lParam, int least, int most, int page, int *place)
{
	switch (LOWORD(wParam)) {
	case SB_PAGEDOWN:
		*place = *place + page;
	case SB_LINEDOWN:
		*place = *place + 1;
		if (*place >= most)
			*place = most;
		break;
	case SB_PAGEUP:
		*place = *place - page;
	case SB_LINEUP:
		*place = *place - 1;
		if (*place <= least)
			*place = least;
		break;
	case SB_THUMBTRACK:
		*place = HIWORD(wParam);
		break;
	}
	SCROLLINFO info;
	info.cbSize = sizeof(info);
	info.fMask = SIF_POS;
	info.nPos = *place;
	SetScrollInfo((HWND)lParam, SB_CTL, &info, TRUE);
	return TRUE;
}

void DoHelpThing(bool isContents)
{
	if (g_ShlGlobals && !g_ShlGlobals->m_30) {
		if (!isContents) {
			ShowMissingFeature(7079, 172, g_ShlGlobals->m_window);
		}
		return;
	}
	int id;
	switch (g_ShlGlobals->m_runMode) {
	case 0:
		id = 0x1eb1;
		break;
	case 1:
		id = 0x1eb0;
		break;
	case 2:
		id = 0x1eb2;
		break;
	default:
		id = 0x1eb2;
		break;
	}
	char name[MAX_PATH], path[MAX_PATH];
	GetPetzString(id, name, sizeof(name));
	sprintf(path, "%s%s", g_ShlGlobals->m_rootPath, name);
	if (isContents)
		WinHelp(g_ShlGlobals->m_window, path, HELP_QUIT, 0);
	else if (!WinHelp(g_ShlGlobals->m_window, path, HELP_FORCEFILE, 0))
		WinHelp(g_ShlGlobals->m_window, path, HELP_CONTENTS, 0);
}

void DoGeneralDialog()
{
	if (g_ShlGlobals->m_dialogs == 0) {
		BeginDialog();
		RunDialog(MAKEINTRESOURCE(128), PrefsDlgProc, 0);
		EndDialogs();
	}
}

void UpdatePlaypenBitmapThumnail(HDC dc, HWND dialog)
{
	char path[MAX_PATH], name[128];
	sprintf(path, "%s\\Resource\\Wallpaper\\%s", g_ShlGlobals->m_rootPath, nameList + curImageIndex * MAX_PATH);
	HANDLE dib = curImageIndex == numImages - 1 ? GetDIBHandleForBitmapResource(g_ShlGlobals->m_instance, 508, true) : OpenDIB(path);
	if (dib) {
		PaintDIBToDlgItemHANDLE(dib, dialog, dc, 1029, 1, StretchNone);
		GlobalFree(dib);
		strcpy(name, nameList + curImageIndex * MAX_PATH);
		if (strrchr(name, '.'))
			*strrchr(name, '.') = 0;
		_strlwr(name);
		name[0] = toupper(name[0]);
		SetDlgItemText(dialog, 1022, name);
	}
}

enum EShellLinkMode { ShellLinkIsThere, ShellLinkMake, ShellLinkRemove };	// the names of the values are guessed

int EnableStartupShellLink(EShellLinkMode mode)
{
	HKEY key = 0;
	DWORD type = 0;
	DWORD size = MAX_PATH;
	int result = 0;
	IShellLink *link = 0;
	IPersistFile *file = 0;
	char startup[MAX_PATH], name[MAX_PATH], path[MAX_PATH], pattern[MAX_PATH], program[MAX_PATH], target[MAX_PATH];
	WCHAR wide[MAX_PATH];
	WIN32_FIND_DATA data, targetData;
	HANDLE find;
	char number[4];
	CoInitialize(0);
	HRESULT error = CoCreateInstance(CLSID_ShellLink, 0, CLSCTX_INPROC_SERVER, IID_IShellLink, (void **)&link);
	if (SUCCEEDED(error)) {
		error = link->QueryInterface(IID_IPersistFile, (void **)&file);
		if (SUCCEEDED(error)) {
			if (RegOpenKeyEx(HKEY_CURRENT_USER, "Software\\Microsoft\\Windows\\CurrentVersion\\Explorer\\Shell Folders", 0, KEY_QUERY_VALUE, &key) == ERROR_SUCCESS) {
				RegQueryValueEx(key, "Startup", 0, &type, (BYTE *)startup, &size);
				RegCloseKey(key);
			}
			if (mode != ShellLinkRemove && mode != ShellLinkIsThere) {
				strcpy(name, startup);
				strcat(name, strrchr(g_ShlGlobals->m_programName, '\\'));
				strcpy(strrchr(name, '.'), ".LNK");
				strcpy(path, name);
				find = FindFirstFile(path, &data);
				for (int i = 2; (i < 512) & (find != INVALID_HANDLE_VALUE); i++) {
					itoa(i, number, 10);
					if (!strrchr(name, '(')) {
						if (strrchr(name, '.'))
							*strrchr(name, '.') = 0;
					} else if (strrchr(name, ' '))
						*strrchr(name, ' ') = 0;
					strcat(name, " (");
					strcat(name, number);
					strcat(name, ").LNK");
					strcpy(path, name);
					FindClose(find);
					find = FindFirstFile(path, &data);
				}
				if (FAILED(link->SetPath(g_ShlGlobals->m_programName)))
					dprintf("Failed to set path in Startup shell link.");
				MultiByteToWideChar(CP_ACP, 0, name, -1, wide, MAX_PATH);
				error = file->Save(wide, TRUE);
				if (FAILED(error))
					dprintf("Failed save Startup shell link.");
				result = SUCCEEDED(error);
			} else {
				GetShortPathName(g_ShlGlobals->m_programName, program, MAX_PATH);
				strcpy(pattern, startup);
				strcat(pattern, "\\*.LNK");
				find = FindFirstFile(pattern, &data);
				if (find != INVALID_HANDLE_VALUE) {
					do {
						strcpy(path, startup);
						strcat(path, "\\");
						strcat(path, data.cFileName);
						MultiByteToWideChar(CP_ACP, 0, path, -1, wide, MAX_PATH);
						if (SUCCEEDED(file->Load(wide, 0))) {
							error = link->Resolve(0, SLR_NO_UI | SLR_ANY_MATCH);
							if (FAILED(error)) {
								dprintf("Error resolving shell link, Error = %ld", error);
								break;
							}
							link->GetPath(target, MAX_PATH, &targetData, SLGP_SHORTPATH);
							if (strcmp(target, program) == 0) {
								if (mode == ShellLinkRemove)
									DeleteFile(path);
								else {
									result = 1;
									goto done;
								}
							}
						}
					} while (FindNextFile(find, &data));
					if (GetLastError() != ERROR_NO_MORE_FILES)
						dprintf("Failed to cleanly end searching for Shell Links, Error = %ld", GetLastError());
				}
				result = 0;
			}
done:
			if (find != INVALID_HANDLE_VALUE)
				FindClose(find);
		} else
			dprintf("Unable to get pointer to IPersistFile interface, error %ld", error);
	} else {
		dprintf("Unable to get pointer to IShellLink Interface, error %ld", error);
		result = 0;
	}
	if (file)
		file->Release();
	if (link)
		link->Release();
	CoUninitialize();
	return result;
}

int WallNameCompare(const void *a, const void *b)
{
	return _stricmp((const char *)a, (const char *)b);
}

BOOL CALLBACK PrefsDlgProc(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam)
{
	int i;
	HANDLE find;
	SCROLLINFO info;
	BITMAPINFOHEADER header;
	PAINTSTRUCT paint;
	char path[256];
	WIN32_FIND_DATA data;
	switch (message) {
	case WM_INITDIALOG: {
		nameList = 0;
		CheckDlgButton(dialog, 1019, g_ShlGlobals->m_coverMouseHole);
		CheckDlgButton(dialog, 1017, g_ShlGlobals->m_noHosts);
		CheckDlgButton(dialog, 1021, g_ShlGlobals->m_wantBannerHelp);
		CheckDlgButton(dialog, 1016, g_ShlGlobals->m_380);
		CheckDlgButton(dialog, 1025, g_ShlGlobals->m_381);
		CheckDlgButton(dialog, 1027, g_ShlGlobals->m_382);
		CheckDlgButton(dialog, 1018, g_ShlGlobals->m_autoSavePhotos);
		CheckDlgButton(dialog, 1026, g_ShlGlobals->m_photoHasBackground);
		CheckDlgButton(dialog, 1028, g_ShlGlobals->m_wantDoorLocked);
		CheckDlgButton(dialog, 1024, g_ShlGlobals->m_startFullscreen);
		CheckDlgButton(dialog, 1023, EnableStartupShellLink(ShellLinkIsThere));
		if (g_ShlGlobals && !g_ShlGlobals->m_30)
			EnableWindow(GetDlgItem(dialog, 1020), FALSE);
		if (g_ShlGlobals->m_runMode == 1) {
			EnableWindow(GetDlgItem(dialog, 1030), FALSE);
			EnableWindow(GetDlgItem(dialog, 1019), FALSE);
		}
		EnableWindow(GetDlgItem(dialog, 1027), g_ShlGlobals->m_380);
		EnableWindow(GetDlgItem(dialog, 1025), g_ShlGlobals->m_380);
		numImages = 1;
		sprintf(path, "%s\\Resource\\Wallpaper\\*.bmp", g_ShlGlobals->m_rootPath);
		find = FindFirstFile(path, &data);
		if (find != INVALID_HANDLE_VALUE) {
			do {
				numImages++;
			} while (FindNextFile(find, &data));
		}
		FindClose(find);
		nameList = (char *)GlobalAllocPtr(GHND, numImages * MAX_PATH);
		if (!nameList) {
			CleanEndDialog(dialog, 0);
			return FALSE;
		}
		curImageIndex = numImages - 1;
		int count = -1;
		find = FindFirstFile(path, &data);
		if (find != INVALID_HANDLE_VALUE) {
			do {
				count++;
				strcpy(nameList + count * MAX_PATH, data.cFileName);
			} while (FindNextFile(find, &data));
		}
		FindClose(find);
		count++;
		qsort(nameList, count, MAX_PATH, WallNameCompare);
		GetPetzString(0x1b5a, nameList + count * MAX_PATH, MAX_PATH);
		for (i = 0; i < numImages; i++) {
			if (!strcmp(g_ShlGlobals->m_wallpaper, nameList + i * MAX_PATH)) {
				curImageIndex = i;
				break;
			}
		}
		if (i == numImages)
			curImageIndex = i - 1;
		originalImageIndex = curImageIndex;
		info.cbSize = sizeof(info);
		info.fMask = SIF_RANGE | SIF_POS;
		info.nPos = curImageIndex;
		info.nMin = 0;
		info.nMax = numImages - 1;
		SetScrollInfo(GetDlgItem(dialog, 1020), SB_CTL, &info, FALSE);
		return TRUE;
	}
	case WM_PAINT:
		BeginPaint(dialog, &paint);
		UpdatePlaypenBitmapThumnail(paint.hdc, dialog);
		EndPaint(dialog, &paint);
		return FALSE;
	case WM_DESTROY:
		if (nameList)
			GlobalFreePtr(nameList);
		return FALSE;
	case WM_HSCROLL:
		if (DoScrollThing(dialog, wParam, lParam, 0, numImages - 1, 4, &curImageIndex)) {
			HDC dc = GetDC(dialog);
			UpdatePlaypenBitmapThumnail(dc, dialog);
			ReleaseDC(dialog, dc);
		}
		return FALSE;
	case WM_COMMAND:
		switch (LOWORD(wParam)) {
		case IDOK: {
			g_ShlGlobals->m_coverMouseHole = IsDlgButtonChecked(dialog, 1019) != 0;
			g_ShlGlobals->m_noHosts = IsDlgButtonChecked(dialog, 1017) != 0;
			g_ShlGlobals->m_wantBannerHelp = IsDlgButtonChecked(dialog, 1021) != 0;
			g_ShlGlobals->m_380 = IsDlgButtonChecked(dialog, 1016) != 0;
			g_ShlGlobals->m_381 = IsDlgButtonChecked(dialog, 1025) != 0;
			g_ShlGlobals->m_382 = IsDlgButtonChecked(dialog, 1027) != 0;
			g_ShlGlobals->m_autoSavePhotos = IsDlgButtonChecked(dialog, 1018) != 0;
			g_ShlGlobals->m_photoHasBackground = IsDlgButtonChecked(dialog, 1026) != 0;
			g_ShlGlobals->m_wantDoorLocked = IsDlgButtonChecked(dialog, 1028) != 0;
			g_ShlGlobals->m_startFullscreen = IsDlgButtonChecked(dialog, 1024) != 0;
			bool want = IsDlgButtonChecked(dialog, 1023) != 0;
			if (EnableStartupShellLink(ShellLinkIsThere)) {
				if (!want)
					EnableStartupShellLink(ShellLinkRemove);
			} else if (want)
				EnableStartupShellLink(ShellLinkMake);
			strcpy(g_ShlGlobals->m_wallpaper, nameList + curImageIndex * MAX_PATH);
			if (curImageIndex != originalImageIndex && curImageIndex != numImages - 1) {
				sprintf(path, "%s\\Resource\\Wallpaper\\%s", g_ShlGlobals->m_rootPath, g_ShlGlobals->m_wallpaper);
				HANDLE dib = OpenDIB(path);
				if (dib) {
					DibInfo(dib, &header);
					if (header.biBitCount != 8 || header.biPlanes != 1) {
						WarnErr::WarningMessageString((ErrorType)27, g_ShlGlobals->m_wallpaper, 0x158a, 0x1589, MB_ICONINFORMATION, true);
						strcpy(g_ShlGlobals->m_wallpaper, nameList + originalImageIndex * MAX_PATH);
					}
					GlobalFree(dib);
				}
			}
			g_ShlGlobals->SaveGlobals();
			if (curImageIndex != originalImageIndex && g_Oberon.m_0004->UsesBackground())
				g_Oberon.m_0004->LoadBackground();
			CleanEndDialog(dialog, 0);
			return FALSE;
		}
		case IDCANCEL:
			CleanEndDialog(dialog, 0);
			return FALSE;
		case 9:
			DoHelpThing(false);
			return FALSE;
		case 1016:
			EnableWindow(GetDlgItem(dialog, 1025), IsDlgButtonChecked(dialog, 1016));
			EnableWindow(GetDlgItem(dialog, 1027), IsDlgButtonChecked(dialog, 1016));
			return FALSE;
		case 1139:
			g_SSvGlobals->m_showcaseMessage = true;
			g_DlgGlobals->m_confirmWebLaunch = true;
			g_DlgGlobals->m_warnUsedNametag = true;
			g_DlgGlobals->m_warnMonitor = true;
			g_DlgGlobals->m_16c = true;
			g_DlgGlobals->m_16d = true;
			g_DlgGlobals->m_16e = true;
			g_DlgGlobals->m_16f = true;
			g_DlgGlobals->m_warnMakingPet = true;
			return FALSE;
		case 1018:
		case 1019:
		case 1021:
		case 1023:
		case 1024:
		case 1028:
			if (g_ShlGlobals && !g_ShlGlobals->m_30) {
				CheckDlgButton(dialog, wParam, !IsDlgButtonChecked(dialog, LOWORD(wParam)));
				HWND owner = dialog;
				if (!owner || !IsWindow(owner))
					owner = g_ShlGlobals->m_window;
				ShowMissingFeature(7080, 172, owner);
			}
			return FALSE;
		}
		return FALSE;
	}
	return FALSE;
}

void DoAboutDialog()
{
	if (g_ShlGlobals->m_dialogs == 0) {
		BeginDialog();
		RunDialog(MAKEINTRESOURCE(129), AboutDlgProc, 0);
		EndDialogs();
	}
}

BOOL CALLBACK AboutDlgProc(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam)
{
	char text[256], format[128];

	switch (message) {
	case WM_INITDIALOG: {
		for (short i = 0; ; i++) {
			if (LoadString(g_ShlGlobals->m_instance, 1400 + i, text, sizeof(text)))
				SendDlgItemMessage(dialog, 1079, LB_ADDSTRING, 0, (LPARAM)text);
			else if ((1400 + i) % 10 == 0)
				break;
		}
		GetDlgItemText(dialog, 165, format, sizeof(format));
		if ((GetAsyncKeyState(VK_CONTROL) & 0x8000) && (GetAsyncKeyState(VK_SHIFT) & 0x8000))
			sprintf(text, format, g_ShlGlobals->m_version);
		else {
			char version[64];
			CShlGlobals::MakeVersionString(version, g_ShlGlobals->m_34 & 0xfffffff);
			sprintf(text, format, version);
		}
		SetDlgItemText(dialog, 165, text);
		return TRUE;
	}
	case WM_PAINT:
		InitPetzDialogPalette(dialog);
		return FALSE;
	case WM_COMMAND:
		switch (LOWORD(wParam)) {
		case IDOK:
			CleanEndDialog(dialog, 0);
			break;
		}
		break;
	case WM_CLOSE:
		CleanEndDialog(dialog, 0);
		break;
	}
	return FALSE;
}

BOOL CALLBACK AboutAreaDlgProc(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam)
{
	char text[256], format[256], name[50];
	char about[0x7fff];

	switch (message) {
	case WM_INITDIALOG: {
		strcpy(name, g_Oberon.m_0004->m_loadInfo.m_baseName);
		g_Oberon.m_0004->LoadAreaAboutText(name, about, sizeof(about));
		SetDlgItemText(dialog, 1212, about);
		bool isTravel = ((unsigned int)g_Oberon.m_0004->m_loadInfo.m_flags >> 5) & 1;
		if (isTravel) {
			name[strlen(name) - strlen("Trn")] = 0;
			GetPetzString(0x1eb5, format, sizeof(format));
			strcat(name, format);
		}
		GetDlgItemText(dialog, 1213, format, sizeof(format));
		sprintf(text, format, name);
		SetDlgItemText(dialog, 1213, text);
		return TRUE;
	}
	case WM_PAINT: {
		PAINTSTRUCT paint;
		BeginPaint(dialog, &paint);
		PaintHBITMAPToDlgItemHANDLE(g_Oberon.LoadAreaIcon(g_Oberon.m_0004->m_loadInfo.m_baseName), dialog, paint.hdc, 1214, 0, StretchNone);
		EndPaint(dialog, &paint);
		return FALSE;
	}
	case WM_COMMAND:
		switch (LOWORD(wParam)) {
		case IDOK:
			CleanEndDialog(dialog, 0);
			break;
		}
		break;
	case WM_CLOSE:
		CleanEndDialog(dialog, 0);
		return FALSE;
	}
	return FALSE;
}

void DoAboutAreaDialog()
{
	if (g_ShlGlobals->m_dialogs == 0) {
		BeginDialog();
		RunDialog(MAKEINTRESOURCE(190), AboutAreaDlgProc, 0);
		EndDialogs();
	}
}

// That a feature is missing in this version. wParam of the message that ends it: 1049 shows how to buy it.
BOOL CALLBACK EnterSerialNumberDlgProc(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam)
{
	static ERunMode serialType;
	static int numTrys;

	switch (message) {
	case WM_INITDIALOG: {
		numTrys = 3;
		serialType = (ERunMode)lParam;
		RECT rect;
		GetWindowRect(dialog, &rect);
		OffsetRect(&rect, -rect.left, -rect.top);
		OffsetRect(&rect, (g_ShlGlobals->m_place.right - g_ShlGlobals->m_place.left - rect.right) / 2,
			(g_ShlGlobals->m_place.bottom - g_ShlGlobals->m_place.top - rect.bottom) / 2);
		MoveWindow(dialog, rect.left, rect.top, rect.right - rect.left, rect.bottom - rect.top, FALSE);
		SetDlgItemText(dialog, 1209, g_ShlGlobals->m_userName);
		return TRUE;
	}
	case WM_PAINT:
		InitPetzDialogPalette(dialog);
		return TRUE;
	case WM_COMMAND:
		switch (LOWORD(wParam)) {
		case IDOK:
			GetDlgItemText(dialog, 1046, s_TrialSerialNum, 50);
			s_TrialSerialNum[63] = 0;
			numTrys--;
			if (XSecure::ValidRetailSerialNumber(XSecure::StripToJustDigits(s_TrialSerialNum), serialType)) {
				GetDlgItemText(dialog, 1209, g_ShlGlobals->m_userName, 50);
				if (strlen(g_ShlGlobals->m_userName) == 0)
					GetPetzString(0x1c02, g_ShlGlobals->m_userName, 50);
				CleanEndDialog(dialog, 1);
				return TRUE;
			}
			WarnErr::WarningMessage((ErrorType)43, 0x1596, 0x1589, MB_ICONHAND, true);
			SetFocus(GetDlgItem(dialog, 1046));
			SendMessage(GetDlgItem(dialog, 1046), EM_SETSEL, 0, -1);
			if (numTrys == 0)
				CleanEndDialog(dialog, 2);
			return TRUE;
		case IDCANCEL:
		case 8:
			CleanEndDialog(dialog, 2);
			return TRUE;
		case 9:
			DoHelpThing(false);
			return TRUE;
		}
		break;
	case WM_CLOSE:
		CleanEndDialog(dialog, 2);
		return TRUE;
	}
	return FALSE;
}

// Guessed: the new name of the user goes to the petz that have none yet
inline void UseUserName()
{
	char none[50];
	g_DataFile.SetInstCString("Last User Name Entered", g_ShlGlobals->m_userName);
	GetPetzString(0x1c02, none, sizeof(none));
	for (int i = 0; i < PetzInfo::s_AdoptedPetLoadInfo.GetSize(); i++) {
		if (strlen(PetzInfo::s_AdoptedPetPetzInfo[i]->m_5bba8->GetText()) == 0
				|| strcmp(PetzInfo::s_AdoptedPetPetzInfo[i]->m_5bba8->GetText(), none) == 0) {
			PetzInfo::s_AdoptedPetPetzInfo[i]->m_5bba8->AdoptText(g_ShlGlobals->m_userName, -1);
			PetzInfo::s_AdoptedPetPetzInfo[i]->m_5bba4->SetAdopter(g_ShlGlobals->m_userName);
		}
	}
}

bool GetSerialNumber()
{
	strcpy(s_TrialSerialNum, "000000000001");
	g_DataFile.SetInstData("Serial Number Dogz", s_TrialSerialNum, 13, REG_BINARY);
	strcpy(s_TrialSerialNum, "000000000002");
	g_DataFile.SetInstData("Serial Number Catz", s_TrialSerialNum, 13, REG_BINARY);
	if ((!g_ShlGlobals || !g_ShlGlobals->m_2b) && g_ShlGlobals->m_30 == 1 && g_ShlGlobals->m_dialogs == 0) {
		BeginDialog();
		if (g_ShlGlobals->m_runMode != 0) {
			s_TrialSerialNum[0] = 0;
			g_DataFile.GetInstData("Serial Number Dogz", s_TrialSerialNum, 13, REG_BINARY, false);
			if (!XSecure::ValidRetailSerialNumber(s_TrialSerialNum, (ERunMode)1)) {
				switch (RunDialog(MAKEINTRESOURCE(130), EnterSerialNumberDlgProc, 1)) {
				case 1:
					g_DataFile.SetInstData("Serial Number Dogz", s_TrialSerialNum, 13, REG_BINARY);
					UseUserName();
					break;
				case 2:
					return false;
				default:
					return false;
				}
			}
		}
		if (g_ShlGlobals->m_runMode != 1) {
			s_TrialSerialNum[0] = 0;
			g_DataFile.GetInstData("Serial Number Catz", s_TrialSerialNum, 13, REG_BINARY, false);
			if (!XSecure::ValidRetailSerialNumber(s_TrialSerialNum, (ERunMode)0)) {
				switch (RunDialog(MAKEINTRESOURCE(131), EnterSerialNumberDlgProc, 0)) {
				case 1:
					g_DataFile.SetInstData("Serial Number Catz", s_TrialSerialNum, 13, REG_BINARY);
					UseUserName();
					break;
				case 2:
					return false;
				default:
					return false;
				}
			}
		}
		EndDialogs();
	}
	return true;
}

BOOL CALLBACK NagDialogProc(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam)
{
	char text[256];

	switch (message) {
	case WM_INITDIALOG:
		GetPetzString(lParam, text, sizeof(text));
		SetDlgItemText(dialog, 1101, text);
		return TRUE;
	case WM_PAINT:
		InitPetzDialogPalette(dialog);
		break;
	case WM_COMMAND:
		switch (LOWORD(wParam)) {
		case IDOK:
		case 0x419:
			CleanEndDialog(dialog, wParam);
			break;
		}
		break;
	case WM_CLOSE:
		CleanEndDialog(dialog, 1);
		return FALSE;
	}
	return FALSE;
}

void DoMissingFeature(int text, bool isBig, HWND owner)
{
	int id = isBig ? 172 : 173;
	if (!owner || !IsWindow(owner))
		owner = g_ShlGlobals->m_window;
	ShowMissingFeature(text, id, owner);
}

BOOL CALLBACK WebConfirmDialogProc(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam)
{
	switch (message) {
	case WM_INITDIALOG:
		CheckDlgButton(dialog, 1117, BST_UNCHECKED);
		return TRUE;
	case WM_PAINT:
		InitPetzDialogPalette(dialog);
		return FALSE;
	case WM_COMMAND:
		switch (LOWORD(wParam)) {
		case IDOK:
		case IDCANCEL:
			g_DlgGlobals->m_confirmWebLaunch = !IsDlgButtonChecked(dialog, 1117);
			CleanEndDialog(dialog, wParam);
			break;
		}
		break;
	case WM_CLOSE:
		g_DlgGlobals->m_confirmWebLaunch = !IsDlgButtonChecked(dialog, 1117);
		CleanEndDialog(dialog, 2);
		return FALSE;
	}
	return FALSE;
}

bool GetWebConfirmationDialog()
{
	BeginDialog();
	int result = RunDialog(MAKEINTRESOURCE(175), WebConfirmDialogProc, 0);
	EndDialogs();
	return result == IDOK;
}

void DoRestorePetColor(int place)
{
	pfvector<PetSprite *, const char *> pets;
	pfvector<MouseSprite *, const char *> mice;
	if (place >= s_NumPetsPossible)
		return;
	short id = s_RestorePetUniqueID[place];
	int i;
	if (GetAlpoList(pets, PetzMatch(eMatchAll), 0)) {
		for (i = 0; i < pets.GetSize(); i++) {
			if (pets[i] && pets[i]->m_loadInfo.m_id == id) {
				pets[i]->m_ballz->RestoreBallzColor();
				pets[i]->CreateHeadShot((ColorTypes)243);
				PetzInfo::s_AdoptedPetPetzInfo[pets[i]->GetMyAdoptedPetIndex(true)] = pets[i]->m_petzInfo;
				return;
			}
		}
	}
	if (GetAlpoList(mice, MiceMatch(eMatchAll), 0)) {
		for (i = 0; i < mice.GetSize(); i++) {
			if (mice[i] && mice[i]->m_loadInfo.m_id == id) {
				for (i = 0; i < mice.GetSize(); i++)
					mice[i]->m_ballz->RestoreBallzColor();
				return;
			}
		}
	}
}

void DoCopyPetDialog(int petID)
{
	char folder[512] = "";
	char title[50] = "Select Petz Destination";
	char filter[50] = "Petz File\0*.pet;\0\0";
	char extension[10] = "XXX";
	bool isAdopted = false;
	if (petID < PetzInfo::s_AdoptedPetLoadInfo.GetSize()) {
		BeginDialog();
		strncpy(extension, ".pet" + 1, 3);
		char name[512];
		sprintf(name, "%s.pet", PetzInfo::s_AdoptedPetLoadInfo[petID].m_file);
		sprintf(folder, "%s", g_ShlGlobals->m_rootPath);
		OPENFILENAME ask;
		memset(&ask, 0, sizeof(ask));
		ask.lStructSize = sizeof(ask);
		ask.hwndOwner = g_ShlGlobals->m_window;
		ask.lpstrFilter = filter;
		ask.lpstrFile = name;
		ask.lpstrDefExt = extension;
		ask.nMaxFile = sizeof(name);
		ask.lpstrTitle = title;
		ask.lpstrInitialDir = folder;
		ask.Flags = OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR | OFN_OVERWRITEPROMPT | OFN_HIDEREADONLY;
		g_DlgGlobals->m_dialogs++;
		if (GetSaveFileName(&ask)) {
			char source[512];
			sprintf(source, "%s\\Adopted Petz\\%s.pet", g_ShlGlobals->m_rootPath, PetzInfo::s_AdoptedPetLoadInfo[petID].m_file);
			if (_stricmp(source, name) == 0)
				WarnErr::WarningMessageString((ErrorType)13, PetzInfo::s_AdoptedPetLoadInfo[petID].m_file, 0x15a1, 0x15a2, WARNERR_DEFAULT_STYLE, true);
			else {
				strcpy(folder, name);
				char *slash = strrchr(folder, '\\');
				if (slash)
					*slash = 0;
				char adopted[MAX_PATH];
				sprintf(adopted, "%s\\Adopted Petz", g_ShlGlobals->m_rootPath);
				if (_stricmp(folder, adopted) == 0) {
					isAdopted = true;
					GetFilenameWOExtension(adopted, name);
					if (WarnErr::WarningMessageWithShutoff((ErrorType)52, 0x15a3, 0x15a4, &g_DlgGlobals->m_warnMakingPet,
							MB_ICONQUESTION | MB_YESNO, adopted, PetzInfo::s_AdoptedPetLoadInfo[petID].m_file, 0) == IDNO) {
						EndDialogs();
						return;
					}
				}
				if (DirSpyTask::g_MonitorPetDir)
					DirSpyTask::g_MonitorPetDir->Lock();
				if (!CopyFile(source, name, FALSE)) {
					sprintf(name, "%d = ", GetLastError());
					GetLastErrorText(name + strlen(name), sizeof(name) - strlen(name));
					WarnErr::WarningMessageString2((ErrorType)18, name, PetzInfo::s_AdoptedPetLoadInfo[petID].m_file, 0x15a1, 0x15a2, WARNERR_DEFAULT_STYLE, true);
				} else if (!isAdopted)
					WarnErr::WarningMessageString((ErrorType)55, PetzInfo::s_AdoptedPetLoadInfo[petID].m_type == 1 ? "Dogz 4" : "Catz 4", 0x15a5, 0x15a6, MB_ICONINFORMATION, true);
				if (DirSpyTask::g_MonitorPetDir)
					DirSpyTask::g_MonitorPetDir->Unlock(false);
			}
		}
		EndDialogs();
	}
}

BOOL CALLBACK SpayDialogProc(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam)
{
	static int petID;
	char word[50];
	PAINTSTRUCT paint;
	char act[50];
	char format[256], text[256];

	switch (message) {
	case WM_INITDIALOG:
		petID = lParam;
		GetPetzString(PetzInfo::s_AdoptedPetPetzInfo[lParam]->m_5bba0 ? 0x1bec : 0x1bed, word, sizeof(word));
		GetPetzString(PetzInfo::s_AdoptedPetPetzInfo[petID]->m_5bba0 ? 0x1bea : 0x1beb, act, sizeof(act));
		GetDlgItemText(dialog, 1190, format, sizeof(format));
		sprintf(text, format, word, PetzInfo::s_AdoptedPetLoadInfo[lParam].m_file, act);
		SetDlgItemText(dialog, 1190, text);
		GetDlgItemText(dialog, 1191, format, sizeof(format));
		sprintf(text, format, word, PetzInfo::s_AdoptedPetLoadInfo[lParam].m_file);
		SetDlgItemText(dialog, 1191, text);
		return TRUE;
	case WM_PAINT:
		BeginPaint(dialog, &paint);
		if (PetzInfo::s_AdoptedPetPetzInfo[petID]->m_picture)
			PaintHBITMAPToDlgItemHANDLE(PetzInfo::s_AdoptedPetPetzInfo[petID]->GetPictureHandle(), dialog, paint.hdc, 1189, 0, StretchNone);
		EndPaint(dialog, &paint);
		return TRUE;
	case WM_COMMAND:
		switch (LOWORD(wParam)) {
		case IDOK:
		case IDCANCEL:
			CleanEndDialog(dialog, wParam);
			break;
		}
		break;
	case WM_CLOSE:
		CleanEndDialog(dialog, 2);
		return FALSE;
	}
	return FALSE;
}

BOOL CALLBACK SpayConfirmDialogProc(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam)
{
	static int petID;
	char word[50];
	char text[256], format[256];

	switch (message) {
	case WM_INITDIALOG:
		petID = lParam;
		GetPetzString(PetzInfo::s_AdoptedPetPetzInfo[lParam]->m_5bba0 ? 0x1bec : 0x1bed, word, sizeof(word));
		GetDlgItemText(dialog, 1192, format, sizeof(format));
		sprintf(text, format, word, PetzInfo::s_AdoptedPetLoadInfo[lParam].m_file);
		SetDlgItemText(dialog, 1192, text);
		if (PetzInfo::s_AdoptedPetPetzInfo[petID]->m_5bba0) {
			GetPetzString(0x1bee, word, sizeof(word));
			SetDlgItemText(dialog, IDOK, word);
			GetPetzString(0x1bef, word, sizeof(word));
			SetDlgItemText(dialog, IDCANCEL, word);
		}
		return TRUE;
	case WM_PAINT:
		InitPetzDialogPalette(dialog);
		break;
	case WM_COMMAND:
		switch (LOWORD(wParam)) {
		case IDOK:
		case IDCANCEL:
			CleanEndDialog(dialog, wParam);
			break;
		}
		break;
	case WM_CLOSE:
		CleanEndDialog(dialog, 2);
		break;
	}
	return FALSE;
}

void DoSpayPetDialog(int petID)
{
	if (petID >= PetzInfo::s_AdoptedPetLoadInfo.GetSize())
		return;
	PetzInfo *info = PetzInfo::s_AdoptedPetPetzInfo[petID];
	if (info->m_5bb8c) {
		WarnErr::WarningMessage((ErrorType)59, 0x15ab, 0x15ac, MB_ICONINFORMATION, true);
		return;
	}
	if (info->m_5bba1) {
		char word[50];
		GetPetzString(info->m_5bba0 ? 0x1bec : 0x1bed, word, sizeof(word));
		WarnErr::WarningMessageString2((ErrorType)60, word, word, 0x15ab, 0x15ac, MB_ICONINFORMATION, true);
		return;
	}
	if (g_ShlGlobals->m_dialogs == 0) {
		BeginDialog();
		int result = RunDialog(MAKEINTRESOURCE(184), SpayDialogProc, petID);
		EndDialogs();
		switch (result) {
		case IDCANCEL:
			return;
		}
		BeginDialog();
		result = RunDialog(MAKEINTRESOURCE(185), SpayConfirmDialogProc, petID);
		EndDialogs();
		switch (result) {
		case IDCANCEL:
			return;
		}
		PetzInfo::s_AdoptedPetPetzInfo[petID]->m_5bba1 = true;
	}
}

BOOL CALLBACK ReturnDialogProc(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam)
{
	char text[256], format[256];

	switch (message) {
	case WM_INITDIALOG:
		GetDlgItemText(dialog, 1107, format, sizeof(format));
		sprintf(text, format, PetzInfo::s_AdoptedPetLoadInfo[lParam].m_file, PetzInfo::GetBreedText(lParam));
		SetDlgItemText(dialog, 1107, text);
		return TRUE;
	case WM_PAINT:
		InitPetzDialogPalette(dialog);
		break;
	case WM_COMMAND:
		switch (LOWORD(wParam)) {
		case IDOK:
		case IDCANCEL:
			CleanEndDialog(dialog, wParam);
			break;
		}
		break;
	case WM_CLOSE:
		CleanEndDialog(dialog, 2);
		break;
	}
	return FALSE;
}

inline AlpoSprite *FindSprite(const pfvector<AlpoSprite *, const char *> &sprites, short id)
{
	for (int i = 0; i < sprites.GetSize(); i++)
		if (sprites[i]->m_loadInfo.m_id == id)
			return sprites[i];
	return 0;
}

void DoReturnPetDialog(int petID)
{
	if (petID >= PetzInfo::s_AdoptedPetLoadInfo.GetSize() || PetzInfo::s_AdoptedPetPetzInfo[petID]->GetIsDependent())
		return;
	BeginDialog();
	int answer = RunDialog(MAKEINTRESOURCE(161), ReturnDialogProc, petID);
	EndDialogs();
	switch (answer) {
	case IDCANCEL:
		return;
	}
	BeginDialog();
	answer = RunDialog(MAKEINTRESOURCE(162), ReturnDialogProc, petID);
	EndDialogs();
	switch (answer) {
	case IDCANCEL:
		return;
	}
	int i;
	if (FindSprite(g_Oberon.m_sprites, PetzInfo::s_AdoptedPetLoadInfo[petID].m_id)) {
		WarnErr::WarningMessageString((ErrorType)73, PetzInfo::s_AdoptedPetLoadInfo[petID].m_file, 0x15b4, 0x15b5, MB_ICONINFORMATION, true);
		return;
	}
	char from[MAX_PATH], to[MAX_PATH];
	sprintf(from, "%s\\Returned Petz\\", g_ShlGlobals->m_rootPath);
	CreateDirectory(from, 0);
	sprintf(from, "%s\\Adopted Petz\\%s.pet", g_ShlGlobals->m_rootPath, PetzInfo::s_AdoptedPetLoadInfo[petID].m_file);
	sprintf(to, "%s\\Returned Petz\\%s.pet", g_ShlGlobals->m_rootPath, PetzInfo::s_AdoptedPetLoadInfo[petID].m_file);
	if (DirSpyTask::g_MonitorPetDir)
		DirSpyTask::g_MonitorPetDir->Lock();
	while (!MoveFile(from, to)) {
		if (GetLastError() == ERROR_ALREADY_EXISTS) {
			int number = 2;
			FILE *file;
			sprintf(to, "%s\\Returned Petz\\%s%d.pet", g_ShlGlobals->m_rootPath, PetzInfo::s_AdoptedPetLoadInfo[petID].m_file, number);
			while ((file = fopen(to, "rb")) != 0) {
				fclose(file);
				number++;
				sprintf(to, "%s\\Returned Petz\\%s%d.pet", g_ShlGlobals->m_rootPath, PetzInfo::s_AdoptedPetLoadInfo[petID].m_file, number);
			}
		} else {
			sprintf(to, "%d = ", GetLastError());
			GetLastErrorText(to + strlen(to), sizeof(to) - strlen(to));
			WarnErr::WarningMessageString2((ErrorType)17, to, PetzInfo::s_AdoptedPetLoadInfo[petID].m_file, 0x15b4, 0x15b5, WARNERR_DEFAULT_STYLE, true);
			if (DirSpyTask::g_MonitorPetDir)
				DirSpyTask::g_MonitorPetDir->Unlock(false);
			return;
		}
	}
	if (DirSpyTask::g_MonitorPetDir)
		DirSpyTask::g_MonitorPetDir->Unlock(true);
	if (PetzInfo::s_AdoptedPetPetzInfo[petID]->m_5bbf4) {
		for (i = 0; i < PetzInfo::s_AdoptedPetPetzInfo.GetSize(); i++)
			if (PetzInfo::s_AdoptedPetPetzInfo[i]->GetIsDependent()
					&& PetzInfo::s_AdoptedPetPetzInfo[i]->m_5bba4->GetMother()->m_id == PetzInfo::s_AdoptedPetLoadInfo[petID].m_guid)
				break;
		if (i < PetzInfo::s_AdoptedPetPetzInfo.GetSize()) {
			PetzInfo::s_AdoptedPetLoadInfo.Remove(i);
			PetzInfo::s_AdoptedPetPetzInfo.Remove(i);
		}
	}
	PetzInfo::s_AdoptedPetLoadInfo.Remove(petID);
	PetzInfo::s_AdoptedPetPetzInfo.Remove(petID);
	g_SSvGlobals->SetNumAdoptedPetz();
	VoiceRec::s_Self->DefinePetNameVocabulary();
}

AdoptFonts::AdoptFonts() : m_text(0), m_pledge(0), m_8(false), m_isLarge(false)
{
}

int CALLBACK AdoptFonts::CheckIfFontInSystem(ENUMLOGFONTEX *font, NEWTEXTMETRICEX *, int, LPARAM name)
{
	return strcmp((const char *)font->elfLogFont.lfFaceName, (const char *)name) != 0;
}

void AdoptFonts::ClearFonts()
{
	if (m_text) {
		DeleteObject(m_text);
		m_text = 0;
	}
	if (m_pledge) {
		DeleteObject(m_pledge);
		m_pledge = 0;
	}
}

AdoptFonts &AdoptFonts::Init()
{
	LOGFONT font;
	HGDIOBJ stock = GetStockObject(DEFAULT_GUI_FONT);
	GetObject(stock, sizeof(font), &font);
	m_isLarge = abs(font.lfHeight) > 12;
	if (m_8)
		ClearFonts();
	if (!m_text) {
		m_text = (HFONT)GetStockObject(DEFAULT_GUI_FONT);
		GetObject(m_text, sizeof(font), &font);
		font.lfHeight = -20;
		font.lfWeight = 600;
		font.lfOutPrecision = OUT_TT_ONLY_PRECIS;
		m_text = CreateFontIndirect(&font);
	}
	if (!m_pledge) {
		m_pledge = (HFONT)GetStockObject(DEFAULT_GUI_FONT);
		GetObject(m_pledge, sizeof(font), &font);
		if (m_isLarge) {
			HDC dc = GetDC(0);
			char name[50];
			strcpy(name, "Arial");
			font.lfCharSet = DEFAULT_CHARSET;
			font.lfPitchAndFamily = 0;
			strcpy(font.lfFaceName, name);
			if (EnumFontFamiliesEx(dc, &font, (FONTENUMPROC)CheckIfFontInSystem, (LPARAM)name, 0)) {
				strcpy(name, "Small Fonts");
				strcpy(font.lfFaceName, name);
				if (!EnumFontFamiliesEx(dc, &font, (FONTENUMPROC)CheckIfFontInSystem, (LPARAM)name, 0))
					strcpy(font.lfFaceName, "SmallFonts");
				else
					strcpy(name, "MS Sans Serif");
			}
			ReleaseDC(0, dc);
			GetObject(m_pledge, sizeof(font), &font);
			strcpy(font.lfFaceName, name);
		}
		font.lfHeight = -11;
		font.lfWeight = 600;
		m_pledge = CreateFontIndirect(&font);
	}
	return *this;
}

bool VerifyPetName(HWND, int petID)
{
	StripTrailingBlanks(s_TrialSName);
	int error;
	if (strlen(s_TrialSName) == 0)
		error = 28;
	else {
		for (int i = 0; i < PetzInfo::s_AdoptedPetLoadInfo.GetSize(); i++) {
			if (strlen(s_TrialSName) == strlen(PetzInfo::s_AdoptedPetLoadInfo[i].m_file)
					&& strnicmp(s_TrialSName, PetzInfo::s_AdoptedPetLoadInfo[i].m_file, strlen(s_TrialSName)) == 0 && i != petID) {
				error = 29;
				goto wrong;
			}
		}
		return true;
	}
wrong:
	WarnErr::WarningMessage((ErrorType)error, 0x158b, 0x1589, MB_ICONINFORMATION, true);
	return false;
}

BOOL CALLBACK FilterPetNameProc(HWND edit, UINT message, WPARAM wParam, LPARAM lParam)
{
	if (message == WM_CHAR && (strchr(XSystem::s_FilterChars, wParam) || wParam == '&')) {
		MessageBeep((UINT)-1);
		return TRUE;
	}
	return CallWindowProc((WNDPROC)GetWindowLong(edit, GWL_USERDATA), edit, message, wParam, lParam);
}

BOOL CALLBACK GetPetNameDlgProc(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam)
{
	char word[50];
	char format[256], text[256];

	switch (message) {
	case WM_INITDIALOG:
		g_CursorSprite->PlayFoleySound((EFoleySound)20, (EFlavor)-1);
		SetWindowLong(GetDlgItem(dialog, 1102), GWL_USERDATA,
			SetWindowLong(GetDlgItem(dialog, 1102), GWL_WNDPROC, (LONG)FilterPetNameProc));
		GetPetzString(lParam & 2 ? 0x1be4 : 0x1be5, word, sizeof(word));
		GetDlgItemText(dialog, 1108, format, sizeof(format));
		sprintf(text, format, word, s_TrialBName);
		SetDlgItemText(dialog, 1108, text);
		SetDlgItemText(dialog, 1102, s_TrialSName);
		PushEventToAllPetz((EventName)51, g_EmptySprite, g_CursorSprite, 0);
		SetDlgItemText(dialog, 1103, s_TrialUName);
		SetWindowLong(GetDlgItem(dialog, 1103), GWL_USERDATA,
			SetWindowLong(GetDlgItem(dialog, 1103), GWL_WNDPROC, (LONG)FilterPetNameProc));
		if (lParam & 1) {
			GetDlgItemText(dialog, 1104, format, sizeof(format));
			sprintf(text, format, s_TrialBName);
			SetDlgItemText(dialog, 1104, text);
		}
		return TRUE;
	case WM_PAINT:
		InitPetzDialogPalette(dialog);
		break;
	case WM_COMMAND:
		switch (LOWORD(wParam)) {
		case IDOK:
			GetDlgItemText(dialog, 1102, s_TrialSName, 256);
			GetDlgItemText(dialog, 1103, s_TrialUName, 256);
			if (!VerifyPetName(dialog, s_PetToRenameID)) {
				SetDlgItemText(dialog, 1102, s_TrialSName);
				SetFocus(GetDlgItem(dialog, 1102));
				SendMessage(GetDlgItem(dialog, 1102), EM_SETSEL, 0, -1);
				return TRUE;
			}
			XSystem::StripTrailingBlanksAndNonLegalChars(s_TrialUName);
			if (strlen(s_TrialUName) == 0) {
				WarnErr::WarningMessage((ErrorType)28, 0x158b, 0x1589, MB_ICONINFORMATION, true);
				SetDlgItemText(dialog, 1103, s_TrialUName);
				SetFocus(GetDlgItem(dialog, 1103));
				SendMessage(GetDlgItem(dialog, 1103), EM_SETSEL, 0, -1);
				return TRUE;
			}
			SetWindowLong(GetDlgItem(dialog, 1102), GWL_WNDPROC, GetWindowLong(GetDlgItem(dialog, 1102), GWL_USERDATA));
			SetWindowLong(GetDlgItem(dialog, 1103), GWL_WNDPROC, GetWindowLong(GetDlgItem(dialog, 1103), GWL_USERDATA));
			CleanEndDialog(dialog, 1);
			return TRUE;
		case IDCANCEL:
			SetWindowLong(GetDlgItem(dialog, 1102), GWL_WNDPROC, GetWindowLong(GetDlgItem(dialog, 1102), GWL_USERDATA));
			SetWindowLong(GetDlgItem(dialog, 1103), GWL_WNDPROC, GetWindowLong(GetDlgItem(dialog, 1103), GWL_USERDATA));
			CleanEndDialog(dialog, 0);
			return TRUE;
		}
		break;
	case WM_CLOSE:
		SetWindowLong(GetDlgItem(dialog, 1102), GWL_WNDPROC, GetWindowLong(GetDlgItem(dialog, 1102), GWL_USERDATA));
		SetWindowLong(GetDlgItem(dialog, 1103), GWL_WNDPROC, GetWindowLong(GetDlgItem(dialog, 1103), GWL_USERDATA));
		CleanEndDialog(dialog, 0);
		return TRUE;
	}
	return FALSE;
}

void DisplayPetNames(HWND dialog, HFONT font, int count)
{
	RECT rect;
	GetWindowRect(GetDlgItem(dialog, 1150), &rect);
	int width = rect.right - rect.left;
	HDC dc = GetDC(dialog);
	int oldMode = SetMapMode(dc, MM_TEXT);
	HGDIOBJ oldFont = SelectObject(dc, font);
	SIZE size;
	GetTextExtentPoint32(dc, "MM...", 5, &size);
	int dots = size.cx;
	GetTextExtentPoint32(dc, "MM", 2, &size);
	dots -= size.cx;
	for (int i = 0; i < count; i++) {
		char name[256];
		strcpy(name, PetzInfo::s_AdoptedPetLoadInfo[i].m_file);
		GetTextExtentPoint32(dc, name, strlen(name), &size);
		if (size.cx > width) {
			for (int length = strlen(name) - 1; length > 0; length--) {
				GetTextExtentPoint32(dc, name, length, &size);
				if (size.cx <= width - dots) {
					name[length] = 0;
					strcat(name, "...");
					break;
				}
			}
		}
		SetDlgItemText(dialog, 1150 + i, name);
	}
	SelectObject(dc, oldFont);
	SetMapMode(dc, oldMode);
	ReleaseDC(dialog, dc);
}

void AdjustHaveYouHuggedDialog(HWND dialog, int shown, int most)
{
	int ids[9] = { 1163, IDOK, IDCANCEL, 1166, 1167, 1161, 1162, 1164, 1165 };
	RECT unit = { 0, 0, 0, 67 };
	MapDialogRect(dialog, &unit);
	int less = (most - shown) / 3 * unit.bottom;
	if (less) {
		RECT whole;
		GetWindowRect(dialog, &whole);
		int i;
		for (i = 0; i < 9; i++) {
			RECT rect;
			GetWindowRect(GetDlgItem(dialog, ids[i]), &rect);
			ScreenToClient(dialog, (POINT *)&rect);
			SetWindowPos(GetDlgItem(dialog, ids[i]), 0, rect.left, rect.top - less, 0, 0, SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
		}
		for (i = shown; i < most; i++) {
			ShowWindow(GetDlgItem(dialog, 1140 + i), SW_HIDE);
			ShowWindow(GetDlgItem(dialog, 1150 + i), SW_HIDE);
		}
		GetWindowRect(dialog, &unit);
		SetWindowPos(dialog, 0, 0, 0, unit.right - unit.left, unit.bottom - unit.top - less, SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE);
	}
}

BOOL CALLBACK HaveYouHuggedDlgProc(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam)
{
	static int numPetz;
	static int numPetzToShow;
	static HFONT dialogFont;

	switch (message) {
	case WM_SETFONT:
		dialogFont = (HFONT)wParam;
		break;
	case WM_INITDIALOG: {
		g_CursorSprite->PlayFoleySound((EFoleySound)19, (EFlavor)-1);
		numPetz = PetzInfo::s_AdoptedPetLoadInfo.GetSize();
		int most = 9;
		if (g_ShlGlobals->m_place.GetHeight() < 750) {
			if (g_AdoptFonts->m_isLarge)
				most = 6;
			if (g_ShlGlobals->m_place.GetHeight() < 580)
				most -= 3;
		}
		numPetzToShow = min(numPetz, most);
		DisplayPetNames(dialog, dialogFont, numPetzToShow);
		AdjustHaveYouHuggedDialog(dialog, numPetzToShow, 9);
		char format[256], text[256];
		int first, second;
		if (numPetz > most) {
			GetPetzString(0x1bcd, format, sizeof(format));
			first = 1161;
			second = 1166;
		} else {
			GetDlgItemText(dialog, 1160, format, sizeof(format));
			first = 1162;
			second = 1167;
			ShowWindow(GetDlgItem(dialog, 1163), SW_HIDE);
		}
		ShowWindow(GetDlgItem(dialog, first), SW_HIDE);
		ShowWindow(GetDlgItem(dialog, second), SW_HIDE);
		sprintf(text, format, numPetz);
		SetDlgItemText(dialog, 1160, text);
		return TRUE;
	}
	case WM_PAINT: {
		PAINTSTRUCT paint;
		BeginPaint(dialog, &paint);
		for (int i = 0; i < numPetzToShow; i++) {
			if (PetzInfo::s_AdoptedPetPetzInfo[i]->m_picture)
				PaintHBITMAPToDlgItemHANDLE(PetzInfo::s_AdoptedPetPetzInfo[i]->GetPictureHandle(), dialog, paint.hdc, 1140 + i, 0, StretchNone);
		}
		EndPaint(dialog, &paint);
		return TRUE;
	}
	case WM_COMMAND:
		switch (LOWORD(wParam)) {
		case IDOK:
			CleanEndDialog(dialog, 1);
			return TRUE;
		case IDCANCEL:
			CleanEndDialog(dialog, 0);
			return TRUE;
		}
		break;
	case WM_CLOSE:
		CleanEndDialog(dialog, 0);
		return TRUE;
	}
	return FALSE;
}

BOOL CALLBACK AdoptPetDlgProc(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam)
{
	static HBITMAP petzThumbNail = 0;
	static const int pledgeIDs[5] = { 1118, 1119, 1120, 1121, 1122 };
	static const int textIDs[3] = { 1123, 1204, 1124 };
	static const int otherIDs[4] = { 1, 2, 1205, 1125 };
	static const RECT pledgeData[5] = {
		{ 11, 80, 539, 16 },
		{ 11, 107, 539, 16 },
		{ 11, 133, 539, 16 },
		{ 11, 159, 539, 16 },
		{ 11, 185, 539, 16 },
	};
	static const RECT textData[3] = {
		{ 17, 320, 528, 20 },
		{ 17, 346, 530, 20 },
		{ 17, 372, 530, 20 },
	};
	static const RECT otherData[4] = {
		{ 150, 401, 105, 23 },
		{ 304, 401, 105, 23 },
		{ 0, 0, 561, 444 },
		{ 224, 226, 116, 89 },
	};
	static HFONT dialogFont;
	static HBITMAP background;
	int i;
	long widest = 0;
	char text[512], line[512];

	switch (message) {
	case WM_INITDIALOG: {
		g_CursorSprite->PlayFoleySound((EFoleySound)21, (EFlavor)-1);
		petzThumbNail = (HBITMAP)lParam;
		RECT rect;
		GetWindowRect(dialog, &rect);
		if (rect.right - rect.left > 571) {
			for (i = 0; i < 5; i++)
				MoveWindow(GetDlgItem(dialog, pledgeIDs[i]), pledgeData[i].left, pledgeData[i].top, pledgeData[i].right, pledgeData[i].bottom, FALSE);
			for (i = 0; i < 3; i++)
				MoveWindow(GetDlgItem(dialog, textIDs[i]), textData[i].left, textData[i].top, textData[i].right, textData[i].bottom, FALSE);
			for (i = 0; i < 4; i++)
				MoveWindow(GetDlgItem(dialog, otherIDs[i]), otherData[i].left, otherData[i].top, otherData[i].right, otherData[i].bottom, FALSE);
			MoveWindow(dialog, (g_ShlGlobals->m_place.right - g_ShlGlobals->m_place.left - 571) / 2,
				(g_ShlGlobals->m_place.bottom - g_ShlGlobals->m_place.top - 454) / 2, 571, 454, FALSE);
		}
		HDC dc = GetDC(dialog);
		int mode = SetMapMode(dc, MM_TEXT);
		HFONT pledgeFont = g_AdoptFonts->m_pledge;
		HGDIOBJ font = SelectObject(dc, pledgeFont);
		SIZE size;
		for (i = 0; i < 5; i++) {
			GetDlgItemText(dialog, pledgeIDs[i], text, sizeof(text));
			if (i == 0)
				sprintf(line, text, "", s_TrialUName);
			else
				sprintf(line, text, "", s_TrialSName, s_TrialBName);
			GetTextExtentPoint32(dc, line, strlen(line), &size);
			widest = max(widest, size.cx);
		}
		GetWindowRect(GetDlgItem(dialog, 1118), &rect);
		int margin = (rect.right - rect.left - widest) / 2 + 1;
		GetTextExtentPoint32(dc, "  M", 3, &size);
		int width = size.cx;
		GetTextExtentPoint32(dc, "   M", 4, &size);
		size.cx -= width;
		int blanks = margin / size.cx + 1;
		char indent[256];
		if (blanks < 0)
			blanks = 0;
		else if (blanks >= sizeof(indent))
			blanks = sizeof(indent) - 1;
		memset(indent, ' ', sizeof(indent));
		indent[blanks] = 0;
		SetMapMode(dc, mode);
		SelectObject(dc, font);
		ReleaseDC(dialog, dc);
		for (i = 0; i < 5; i++) {
			GetDlgItemText(dialog, pledgeIDs[i], text, sizeof(text));
			if (i == 0)
				sprintf(line, text, indent, s_TrialUName);
			else
				sprintf(line, text, indent, s_TrialSName, s_TrialBName);
			SetDlgItemText(dialog, pledgeIDs[i], line);
		}
		GetDlgItemText(dialog, 1123, text, sizeof(text));
		sprintf(line, text, s_TrialSName, s_TrialBName);
		SetDlgItemText(dialog, 1123, line);
		SYSTEMTIME now;
		GetLocalTime(&now);
		int type;
		switch (now.wDay) {
		case 1:
		case 21:
		case 31:
			type = 0;
			break;
		case 2:
		case 22:
			type = 1;
			break;
		case 3:
		case 23:
			type = 2;
			break;
		default:
			type = 3;
			break;
		}
		GetDlgItemText(dialog, 1124, text, sizeof(text));
		sprintf(line, text, now.wDay, s_DayType[type], s_MonthText[now.wMonth - 1], now.wYear);
		SetDlgItemText(dialog, 1124, line);
		background = LoadBitmapWithPalette(g_ShlGlobals->m_instance, (const char *)511, XDrawPort::theirPalette);
		return TRUE;
	}
	case WM_SETFONT:
		dialogFont = (HFONT)wParam;
		return FALSE;
	case WM_PAINT: {
		PAINTSTRUCT paint;
		BeginPaint(dialog, &paint);
		if (background)
			PaintHBITMAPToDlgItemHANDLE(background, dialog, paint.hdc, 1205, 0, (EStretchType)0);
		if (petzThumbNail)
			PaintHBITMAPToDlgItemHANDLE(petzThumbNail, dialog, paint.hdc, 1125, 0, (EStretchType)0);
		for (i = 0; i < 5; i++) {
			GetDlgItemText(dialog, pledgeIDs[i], text, sizeof(text));
			PaintTextToDlgItemHANDLE(g_AdoptFonts->m_pledge, text, dialog, paint.hdc, pledgeIDs[i], (EAlignMode)0, 1);
		}
		for (i = 0; i < 3; i++) {
			GetDlgItemText(dialog, textIDs[i], text, sizeof(text));
			PaintTextToDlgItemHANDLE(dialogFont, text, dialog, paint.hdc, textIDs[i], (EAlignMode)1, 1);
		}
		EndPaint(dialog, &paint);
		return TRUE;
	}
	case WM_COMMAND:
		switch (LOWORD(wParam)) {
		case IDOK:
			if (background) {
				DeleteObject(background);
				background = 0;
			}
			CleanEndDialog(dialog, 1);
			return TRUE;
		case IDCANCEL:
			if (background) {
				DeleteObject(background);
				background = 0;
			}
			CleanEndDialog(dialog, 0);
			return TRUE;
		}
		break;
	case WM_CLOSE:
		if (background) {
			DeleteObject(background);
			background = 0;
		}
		CleanEndDialog(dialog, 0);
		return TRUE;
	}
	return FALSE;
}

void DoRenamePetDialog(int petID)
{
	if (g_ShlGlobals->m_dialogs == 0 && petID < PetzInfo::s_AdoptedPetLoadInfo.GetSize()) {
		s_PetToRenameID = petID;
		BeginDialog();
		strcpy(s_TrialSName, PetzInfo::s_AdoptedPetLoadInfo[petID].m_file);
		strcpy(s_TrialBName, PetzInfo::GetBreedText(petID));
		strcpy(s_TrialUName, PetzInfo::s_AdoptedPetPetzInfo[petID]->m_5bba8->GetText());
		if (strlen(s_TrialUName) == 0)
			strcpy(s_TrialUName, g_ShlGlobals->m_userName);
		if (RunDialog(MAKEINTRESOURCE(160), GetPetNameDlgProc, PetzInfo::s_AdoptedPetPetzInfo[petID]->m_5bba0 ? 2 : 0)) {
			char name[256];
			sprintf(name, "%s\\Adopted Petz\\%s.pet", g_ShlGlobals->m_rootPath, PetzInfo::s_AdoptedPetLoadInfo[petID].m_file);
			strcpy(PetzInfo::s_AdoptedPetLoadInfo[petID].m_file, s_TrialSName);
			PetzInfo::s_AdoptedPetPetzInfo[petID]->m_5bba8->AdoptText(s_TrialUName, -1);
			PetzInfo::s_AdoptedPetPetzInfo[petID]->m_5bba4->SetName(s_TrialSName);
			PetzInfo::s_AdoptedPetPetzInfo[petID]->m_5bba4->SetAdopter(s_TrialUName);
			strcpy(g_ShlGlobals->m_userName, s_TrialUName);
			if (DirSpyTask::g_MonitorPetDir)
				DirSpyTask::g_MonitorPetDir->Lock();
			DeleteFile(name);
			PetzInfo::SaveAnAdoptedPet(PetzInfo::s_AdoptedPetLoadInfo[petID], *PetzInfo::s_AdoptedPetPetzInfo[petID], true);
			if (DirSpyTask::g_MonitorPetDir)
				DirSpyTask::g_MonitorPetDir->Unlock(true);
		}
		EndDialogs();
	}
}

bool DoNameAndAdoptPetDialog(LoadInfo *info, PetzInfo *pet, bool &isAdopted)
{
	if (pet && g_ShlGlobals->m_dialogs == 0) {
		BeginDialog();
		StObjectHolder<AdoptFonts> holder(g_AdoptFonts);
		g_AdoptFonts = new AdoptFonts;
		g_AdoptFonts->Init();
		if (PetzInfo::s_AdoptedPetLoadInfo.GetSize() > 2) {
			g_DlgGlobals->m_dialogs++;
			if (!RunDialog(MAKEINTRESOURCE(177), HaveYouHuggedDlgProc, 0)) {
				EndDialogs();
				return false;
			}
		}
		s_PetToRenameID = -1;
		strcpy(s_TrialSName, info->m_file);
		strcpy(s_TrialBName, info->m_name);
		if (pet->m_5bba8) {
			strcpy(s_TrialUName, pet->m_5bba8->GetText());
			if (strlen(s_TrialUName) == 0)
				strcpy(s_TrialUName, g_ShlGlobals->m_userName);
		} else
			strcpy(s_TrialUName, g_ShlGlobals->m_userName);
		if (RunDialog(MAKEINTRESOURCE(163), GetPetNameDlgProc, (pet->m_5bba0 ? 2 : 0) + 1)) {
			strcpy(info->m_file, s_TrialSName);
			if (!pet->m_5bba8)
				pet->m_5bba8 = new TextInfo;
			pet->m_5bba8->AdoptText(s_TrialUName, -1);
			pet->m_5bba4->SetName(s_TrialSName);
			pet->m_5bba4->SetAdopter(s_TrialUName);
			strcpy(g_ShlGlobals->m_userName, s_TrialUName);
			pfvector<AlpoSprite *, const char *> pets;
			PetzMatch(eMatchAll).ScreenList(g_Oberon.m_sprites, pets, false);
			int i;
			for (i = 0; i < pets.GetSize(); i++)
				if (pets[i]->m_loadInfo.m_id == info->m_id)
					break;
			((PetSprite *)pets[i])->CreateHeadShot((ColorTypes)243);
			if (!isAdopted) {
				isAdopted = true;
				g_CursorSprite->PlayFoleySound((EFoleySound)16, (EFlavor)-1);
			}
			g_DlgGlobals->m_dialogs++;
			int answer = DialogBoxParam(g_ShlGlobals->m_instance, MAKEINTRESOURCE(164), g_ShlGlobals->m_window, (DLGPROC)AdoptPetDlgProc,
				(LPARAM)((PetSprite *)pets[i])->m_petzInfo->GetPictureHandle());
			EndDialogs();
			return answer != 0;
		}
		EndDialogs();
	}
	return false;
}


BOOL CALLBACK VoiceRecPracticeDlgProc(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam)
{
	switch (message) {
	case WM_INITDIALOG:
		practiceVocabList.SetNull();
		VoiceRec::s_Self->GetAllVocab(practiceVocabList);
		voiceRecPracticeTries = 0;
		voiceRecPracticeDlgHwnd = dialog;
		VoiceRecPracticeDlgProc(dialog, WM_COMMAND, 1266, 0);
		return TRUE;
	case WM_PAINT:
		InitPetzDialogPalette(dialog);
		break;
	case WM_COMMAND:
		switch (LOWORD(wParam)) {
		case 1266: {
			int old = voiceRecPracticeWord;
			voiceRecPracticeWord = (rand() >> 2) % practiceVocabList.GetSize();
			while (old == voiceRecPracticeWord && practiceVocabList.GetSize() >= 2)
				voiceRecPracticeWord = (rand() >> 2) % practiceVocabList.GetSize();
			SetDlgItemText(dialog, 1267, practiceVocabList[voiceRecPracticeWord]);
			break;
		}
		case IDCANCEL:
			CleanEndDialog(dialog, 0);
			return TRUE;
		case IDOK:
			voiceRecPracticeDlgHwnd = 0;
			practiceVocabList.SetNull();
			CleanEndDialog(dialog, 1);
			return TRUE;
		}
		break;
	case WM_CLOSE:
		voiceRecPracticeDlgHwnd = 0;
		practiceVocabList.SetNull();
		CleanEndDialog(dialog, 0);
		return TRUE;
	}
	return FALSE;
}

void UpdateVoiceRecPracticeDialog()
{
	if (voiceRecPracticeDlgHwnd) {
		char text[256];
		int word = VoiceRec::s_Self->m_word;
		if (word != -2) {
			if (word != -1) {
				VoiceRecWordToken token;
				token = g_Dictionary.GetVoiceRecWord((VoiceRecWordIndex)word);
				if (strcmp(token.m_word, practiceVocabList[voiceRecPracticeWord]) == 0) {
					sprintf(text, "Try %d: Recognized %s!  Now let's try another word.", voiceRecPracticeTries, token.m_word);
					SetDlgItemText(voiceRecPracticeDlgHwnd, 1268, text);
					VoiceRecPracticeDlgProc(voiceRecPracticeDlgHwnd, WM_COMMAND, 1266, 0);
				} else {
					sprintf(text, "Try %d: Recognized %s!", voiceRecPracticeTries, token.m_word);
					SetDlgItemText(voiceRecPracticeDlgHwnd, 1268, text);
				}
			}
		} else {
			sprintf(text, "Try %d: Failed to recognize anything.", voiceRecPracticeTries);
			SetDlgItemText(voiceRecPracticeDlgHwnd, 1268, text);
		}
		voiceRecPracticeTries++;
	}
}

void DoVoiceRecPracticeDialog()
{
	if (g_ShlGlobals->m_dialogs)
		return;
	if (!VoiceRec::s_Self->m_connected) {
		WarnErr::WarningMessage((ErrorType)76, 0x15b9, 0x15a4, WARNERR_DEFAULT_STYLE, true);
		return;
	}
	if (!VoiceRec::s_Self->m_listening) {
		WarnErr::WarningMessage((ErrorType)77, 0x15b9, 0x15a4, WARNERR_DEFAULT_STYLE, true);
		return;
	}
	BeginDialog();
	RunDialog(MAKEINTRESOURCE(242), VoiceRecPracticeDlgProc, 0);
	EndDialogs();
}

HBRUSH backgroundBrush = 0, selectedBrush = 0;

BOOL CALLBACK GotoCustomSceneDlgProc(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam)
{
	int i;
	char text[512];

	switch (message) {
	case WM_INITDIALOG: {
		char scenes[50];
		GetPetzString(0x1c08, scenes, sizeof(scenes));
		backgroundBrush = CreateSolidBrush(GetSysColor(COLOR_WINDOW));
		selectedBrush = CreateSolidBrush(GetSysColor(COLOR_HIGHLIGHT));
		switch (lParam) {
		case 13998:
			for (i = 0; i < DownloadInfo::s_DownloadedUserArea.m_files.GetSize(); i++) {
				mystring name = DownloadInfo::s_DownloadedUserArea.GetUserAreaName(i);
				SendDlgItemMessage(dialog, 1256, LB_ADDSTRING, 0, (LPARAM)(const char *)name);
			}
			sprintf(text, "%s%s", scenes, "Custom Scenes");
			break;
		case 11998:
			for (i = 0; i < DownloadInfo::s_DownloadedArea.GetSize(); i++) {
				LoadInfo &info = DownloadInfo::s_DownloadedArea[i];
				if ((!g_Oberon.GetArea(info.m_baseName)->GetIsNeeded() || strcmp(info.m_baseName, "Family Room") == 0) && !(info.m_flags & 0x20) && (info.m_flags & 0x40))
					SendDlgItemMessage(dialog, 1256, LB_ADDSTRING, 0, (LPARAM)info.m_baseName);
			}
			sprintf(text, "%s%s", scenes, "Travel Scenes");
			break;
		case 11498:
			for (i = 0; i < DownloadInfo::s_DownloadedArea.GetSize(); i++) {
				LoadInfo &info = DownloadInfo::s_DownloadedArea[i];
				if ((!g_Oberon.GetArea(info.m_baseName)->GetIsNeeded() || strcmp(info.m_baseName, "Family Room") == 0) && !(info.m_flags & 0x60))
					SendDlgItemMessage(dialog, 1256, LB_ADDSTRING, 0, (LPARAM)info.m_baseName);
			}
			sprintf(text, "%s%s", scenes, "Home Scenes");
			break;
		}
		SetWindowText(dialog, text);
		return TRUE;
	}
	case WM_MEASUREITEM:
		if (wParam == 1256) {
			MEASUREITEMSTRUCT *item = (MEASUREITEMSTRUCT *)lParam;
			UINT id = item->itemID;
			item->itemID = 11000;
			WinMenu::s_Self->DoWMMeasureItem(dialog, 1256, lParam);
			item->itemID = id;
			return TRUE;
		}
		break;
	case WM_DRAWITEM:
		if (wParam == 1256) {
			DRAWITEMSTRUCT *item = (DRAWITEMSTRUCT *)lParam;
			HPALETTE oldPalette = 0;
			SendDlgItemMessage(dialog, 1256, LB_GETTEXT, item->itemID, (LPARAM)text);
			HBITMAP icon = g_Oberon.LoadAreaIcon(text);
			if (XDrawPort::theirPalette) {
				oldPalette = SelectPalette(item->hDC, XDrawPort::theirPalette, FALSE);
				RealizePalette(item->hDC);
			}
			RECT rect;
			rect = item->rcItem;
			if (icon) {
				rect.right = rect.left + 30;
				FillRect(item->hDC, &rect, backgroundBrush);
				WinMenu::s_Self->BitmapBlt(item->hDC, rect.left + 3, rect.top + 2, icon, SRCCOPY, 0, false);
			}
			rect = item->rcItem;
			rect.left += 30;
			if (item->itemState & ODS_SELECTED) {
				SetTextColor(item->hDC, GetSysColor(COLOR_HIGHLIGHTTEXT));
				SetBkColor(item->hDC, GetSysColor(COLOR_HIGHLIGHT));
				FillRect(item->hDC, &rect, selectedBrush);
				rect = item->rcItem;
				rect.left++;
				HGDIOBJ oldPen = SelectObject(item->hDC, CreatePen(PS_SOLID, 1, GetSysColor(COLOR_HIGHLIGHTTEXT)));
				MoveToEx(item->hDC, rect.left, rect.top, 0);
				LineTo(item->hDC, rect.left + 28, rect.top);
				MoveToEx(item->hDC, rect.left, rect.top, 0);
				LineTo(item->hDC, rect.left, rect.top + 28);
				DeleteObject(SelectObject(item->hDC, CreatePen(PS_SOLID, 1, GetSysColor(COLOR_HIGHLIGHT))));
				LineTo(item->hDC, rect.left + 28, rect.top + 28);
				LineTo(item->hDC, rect.left + 28, rect.top - 1);
				DeleteObject(SelectObject(item->hDC, oldPen));
			} else {
				SetTextColor(item->hDC, GetSysColor(COLOR_WINDOWTEXT));
				SetBkColor(item->hDC, GetSysColor(COLOR_WINDOW));
				FillRect(item->hDC, &rect, backgroundBrush);
				rect = item->rcItem;
				rect.left++;
			}
			rect.left += 32;
			if ((item->itemState & ODS_GRAYED) && !(item->itemState & ODS_SELECTED))
				DrawState(item->hDC, 0, 0, (LPARAM)text, strlen(text), rect.left, rect.top + (rect.bottom - WinMenu::s_Self->m_textHeight - rect.top) / 2,
					rect.right - rect.left, rect.bottom - rect.top, DST_TEXT | DSS_DISABLED);
			else
				DrawText(item->hDC, text, -1, &rect, DT_VCENTER | DT_SINGLELINE);
			if ((item->itemState & ODS_GRAYED) && (item->itemState & ODS_SELECTED)) {
				HDC memory = CreateCompatibleDC(item->hDC);
				HGDIOBJ old = SelectObject(memory, WinMenu::s_Self->m_dither);
				SetTextColor(item->hDC, RGB(0, 0, 0));
				SetBkColor(item->hDC, RGB(255, 255, 255));
				rect = item->rcItem;
				rect.left += 29;
				if (rect.right - rect.left > 256)
					rect.right = rect.left + 256;
				do {
					BitBlt(item->hDC, rect.left, rect.top, rect.right - rect.left, rect.bottom - rect.top, memory, 0, 0, SRCAND);
					OffsetRect(&rect, 256, 0);
				} while (rect.left < item->rcItem.right);
				SelectObject(memory, old);
				DeleteDC(memory);
			}
			if (oldPalette)
				SelectPalette(item->hDC, oldPalette, FALSE);
			return TRUE;
		}
		break;
	case WM_PAINT:
		InitPetzDialogPalette(dialog);
		break;
	case WM_COMMAND:
		switch (LOWORD(wParam)) {
		case IDOK: {
			int chosen = SendDlgItemMessage(dialog, 1256, LB_GETCURSEL, 0, 0);
			if (chosen == LB_ERR)
				return FALSE;
			if (SendDlgItemMessage(dialog, 1256, LB_GETTEXT, chosen, (LPARAM)text) == LB_ERR)
				return FALSE;
			int length = strlen(text);
			strcat(text, "Trn");
			if (!g_Oberon.GetArea(text))
				text[length] = 0;
			g_Oberon.SetHere(text);
			if (backgroundBrush)
				DeleteObject(backgroundBrush);
			if (selectedBrush)
				DeleteObject(selectedBrush);
			CleanEndDialog(dialog, 1);
			return TRUE;
		}
		case IDCANCEL:
			if (backgroundBrush)
				DeleteObject(backgroundBrush);
			if (selectedBrush)
				DeleteObject(selectedBrush);
			CleanEndDialog(dialog, 0);
			return TRUE;
		case 1256:
			switch (HIWORD(wParam)) {
			case LBN_DBLCLK:
				GotoCustomSceneDlgProc(dialog, WM_COMMAND, IDOK, 0);
				return TRUE;
			}
			break;
		}
		break;
	case WM_CLOSE:
		if (backgroundBrush)
			DeleteObject(backgroundBrush);
		if (selectedBrush)
			DeleteObject(selectedBrush);
		CleanEndDialog(dialog, 0);
		return TRUE;
	}
	return FALSE;
}

void DoGotoCustomSceneDialog(unsigned int id)
{
	if (g_ShlGlobals->m_dialogs == 0) {
		BeginDialog();
		RunDialog(MAKEINTRESOURCE(215), GotoCustomSceneDlgProc, id);
		EndDialogs();
	}
}

BOOL CALLBACK GetUserNameDlgProc(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam)
{
	switch (message) {
	case WM_INITDIALOG:
		SetWindowLong(GetDlgItem(dialog, 1211), GWL_USERDATA,
			SetWindowLong(GetDlgItem(dialog, 1211), GWL_WNDPROC, (LONG)FilterPetNameProc));
		SetDlgItemText(dialog, 1211, s_TrialUName);
		return TRUE;
	case WM_PAINT:
		InitPetzDialogPalette(dialog);
		break;
	case WM_COMMAND:
		switch (LOWORD(wParam)) {
		case IDOK:
			GetDlgItemText(dialog, 1211, s_TrialUName, 256);
			XSystem::StripTrailingBlanksAndNonLegalChars(s_TrialUName);
			if (strlen(s_TrialUName) == 0) {
				WarnErr::WarningMessage((ErrorType)28, 0x158b, 0x1589, MB_ICONINFORMATION, true);
				SetDlgItemText(dialog, 1211, s_TrialUName);
				SetFocus(GetDlgItem(dialog, 1211));
				SendMessage(GetDlgItem(dialog, 1211), EM_SETSEL, 0, -1);
				return TRUE;
			}
			SetWindowLong(GetDlgItem(dialog, 1211), GWL_WNDPROC, GetWindowLong(GetDlgItem(dialog, 1211), GWL_USERDATA));
			CleanEndDialog(dialog, 1);
			return TRUE;
		case IDCANCEL:
			SetWindowLong(GetDlgItem(dialog, 1211), GWL_WNDPROC, GetWindowLong(GetDlgItem(dialog, 1211), GWL_USERDATA));
			CleanEndDialog(dialog, 0);
			return TRUE;
		}
		break;
	case WM_CLOSE:
		SetWindowLong(GetDlgItem(dialog, 1211), GWL_WNDPROC, GetWindowLong(GetDlgItem(dialog, 1211), GWL_USERDATA));
		CleanEndDialog(dialog, 0);
		return TRUE;
	}
	return FALSE;
}

void DoGetUserNameIfNeededDialog()
{
	char text[50];
	GetPetzString(0x1c02, text, sizeof(text));
	if ((strlen(g_ShlGlobals->m_userName) == 0 || strcmp(g_ShlGlobals->m_userName, text) == 0) && g_ShlGlobals->m_dialogs == 0) {
		BeginDialog();
		strcpy(s_TrialUName, g_ShlGlobals->m_userName);
		if (RunDialog(MAKEINTRESOURCE(189), GetUserNameDlgProc, 0))
			strcpy(g_ShlGlobals->m_userName, s_TrialUName);
		EndDialogs();
	}
}

BOOL CALLBACK OnHisOwnDialogProc(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam)
{
	static int petID;
	static bool needsName;
	PAINTSTRUCT paint;
	char format[256], text[256];

	switch (message) {
	case WM_INITDIALOG:
		needsName = HIWORD(lParam) != 0;
		petID = LOWORD(lParam);
		GetDlgItemText(dialog, 1194, format, sizeof(format));
		sprintf(text, format, PetzInfo::s_AdoptedPetLoadInfo[petID].m_file, PetzInfo::s_AdoptedPetLoadInfo[petID].m_file);
		SetDlgItemText(dialog, 1194, text);
		if (needsName) {
			SetWindowLong(GetDlgItem(dialog, 1196), GWL_USERDATA,
				SetWindowLong(GetDlgItem(dialog, 1196), GWL_WNDPROC, (LONG)FilterPetNameProc));
			GetDlgItemText(dialog, 1195, format, sizeof(format));
			sprintf(text, format, PetzInfo::s_AdoptedPetLoadInfo[petID].m_file, PetzInfo::s_AdoptedPetLoadInfo[petID].m_file);
			SetDlgItemText(dialog, 1195, text);
			SetDlgItemText(dialog, 1196, PetzInfo::s_AdoptedPetLoadInfo[petID].m_file);
			SetFocus(GetDlgItem(dialog, 1196));
			SendMessage(GetDlgItem(dialog, 1196), EM_SETSEL, 0, -1);
		}
		return TRUE;
	case WM_PAINT:
		BeginPaint(dialog, &paint);
		if (PetzInfo::s_AdoptedPetPetzInfo[petID]->m_picture)
			PaintHBITMAPToDlgItemHANDLE(PetzInfo::s_AdoptedPetPetzInfo[petID]->GetPictureHandle(), dialog, paint.hdc, 1193, 0, StretchNone);
		EndPaint(dialog, &paint);
		return TRUE;
	case WM_COMMAND:
		switch (LOWORD(wParam)) {
		case IDOK:
			GetDlgItemText(dialog, 1196, s_TrialSName, 256);
			if (needsName && !VerifyPetName(dialog, petID)) {
				SetDlgItemText(dialog, 1196, s_TrialSName);
				SetFocus(GetDlgItem(dialog, 1196));
				SendMessage(GetDlgItem(dialog, 1196), EM_SETSEL, 0, -1);
				return TRUE;
			}
			SetWindowLong(GetDlgItem(dialog, 1196), GWL_WNDPROC, GetWindowLong(GetDlgItem(dialog, 1196), GWL_USERDATA));
			CleanEndDialog(dialog, wParam);
			break;
		case IDCANCEL:
			CleanEndDialog(dialog, wParam);
			break;
		}
		break;
	case WM_CLOSE:
		CleanEndDialog(dialog, 2);
		break;
	}
	return FALSE;
}

// Names guessed. That both are set through functions in place is likely: with them DoBirthDialog matches, and with
// as many calls elsewhere in it the registers stay wrong. Their place would be PetSprite.h.
static inline void SetFlag000b(PetSprite *pet, bool value) { pet->m_recentFlags.m_000b = value; }
static inline void SetFlag0c(PetSprite *pet, bool value) { pet->m_recentFlags.m_0c = value; }

void DoOnHisOwnPetDialog(int petID)
{
	if (petID < PetzInfo::s_AdoptedPetLoadInfo.GetSize() && g_ShlGlobals->m_dialogs == 0) {
		int i;
		for (i = 0; i < PetzInfo::s_AdoptedPetLoadInfo.GetSize(); i++)
			if (i != petID && _stricmp(PetzInfo::s_AdoptedPetLoadInfo[petID].m_file, PetzInfo::s_AdoptedPetLoadInfo[i].m_file) == 0)
				break;
		bool needsName = i < PetzInfo::s_AdoptedPetLoadInfo.GetSize();
		int param = (needsName << 16) + petID;
		BeginDialog();
		RunDialog(needsName ? MAKEINTRESOURCE(187) : MAKEINTRESOURCE(186), OnHisOwnDialogProc, param);
		EndDialogs();
		if (needsName) {
			PetzInfo::s_AdoptedPetPetzInfo[petID]->m_5bba4->SetName(s_TrialSName);
			strcpy(PetzInfo::s_AdoptedPetLoadInfo[petID].m_file, s_TrialSName);
		}
		if (DirSpyTask::g_MonitorPetDir)
			DirSpyTask::g_MonitorPetDir->Lock();
		PetzInfo::SaveAnAdoptedPet(PetzInfo::s_AdoptedPetLoadInfo[petID], *PetzInfo::s_AdoptedPetPetzInfo[petID], true);
		if (DirSpyTask::g_MonitorPetDir)
			DirSpyTask::g_MonitorPetDir->Unlock(true);
		pfvector<AlpoSprite *, const char *> pets;
		PetzMatch(eMatchAll).ScreenList(g_Oberon.m_sprites, pets, false);
		for (i = 0; i < pets.GetSize(); i++)
			if (pets[i]->m_loadInfo.m_id == PetzInfo::s_AdoptedPetLoadInfo[petID].m_id)
				break;
		SetFlag000b((PetSprite *)pets[i], false);
		SetFlag0c((PetSprite *)pets[i], true);
	}
}

BOOL CALLBACK BirthDlgProc(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam)
{
	static const int moveIDs[9] = { 1, 1197, 1198, 1199, 1201, 1202, 1200, 1210, 1203 };
	static const RECT moveData[9] = {
		{ 420, 372, 80, 23 },
		{ 218, 349, 132, 23 },
		{ 218, 385, 132, 23 },
		{ 228, 231, 113, 86 },
		{ 34, 353, 180, 23 },
		{ 34, 388, 180, 23 },
		{ 71, 94, 426, 99 },
		{ 71, 192, 426, 29 },
		{ 0, 0, 570, 452 },
	};
	static HFONT dialogFont;
	static HBITMAP background;
	static int petID;
	static char miscText[4][50];
	static int speciesIndex;
	static int sexIndex;
	RECT rect;
	PAINTSTRUCT paint;
	char text[256], parents[256], born[256], kind[256], pledge[256];

	switch (message) {
	case WM_INITDIALOG:
		petID = lParam;
		SetWindowLong(GetDlgItem(dialog, 1197), GWL_USERDATA,
			SetWindowLong(GetDlgItem(dialog, 1197), GWL_WNDPROC, (LONG)FilterPetNameProc));
		SetWindowLong(GetDlgItem(dialog, 1198), GWL_USERDATA,
			SetWindowLong(GetDlgItem(dialog, 1198), GWL_WNDPROC, (LONG)FilterPetNameProc));
		SetDlgItemText(dialog, 1198, g_ShlGlobals->m_userName);
		speciesIndex = PetzInfo::s_AdoptedPetLoadInfo[petID].m_type == 0;
		sexIndex = PetzInfo::s_AdoptedPetPetzInfo[petID]->m_5bba0 ? 3 : 2;
		GetPetzString(0x1bf4, text, sizeof(text));
		sscanf(text, "%s %s %s %s", miscText[0], miscText[1], miscText[2], miscText[3]);
		background = LoadBitmapWithPalette(g_ShlGlobals->m_instance, (const char *)510, XDrawPort::theirPalette);
		SetFocus(GetDlgItem(dialog, 1197));
		SendMessage(GetDlgItem(dialog, 1197), EM_SETSEL, 0, -1);
		GetWindowRect(dialog, &rect);
		if (rect.right - rect.left > 576) {
			for (int i = 0; i < 9; i++)
				MoveWindow(GetDlgItem(dialog, moveIDs[i]), moveData[i].left, moveData[i].top, moveData[i].right, moveData[i].bottom, FALSE);
			MoveWindow(dialog, (g_ShlGlobals->m_place.right - g_ShlGlobals->m_place.left - 576) / 2,
				(g_ShlGlobals->m_place.bottom - g_ShlGlobals->m_place.top - 458) / 2, 576, 458, FALSE);
		}
		return TRUE;
	case WM_SETFONT:
		dialogFont = (HFONT)wParam;
		return FALSE;
	case WM_PAINT:
		GetPetzString(0x1bf0, text, sizeof(text));
		sprintf(parents, text, PetzInfo::s_AdoptedPetPetzInfo[petID]->m_5bba4->m_mother->m_name,
			PetzInfo::s_AdoptedPetPetzInfo[petID]->m_5bba4->m_father->m_name, miscText[speciesIndex]);
		GetPetzString(0x1bf1, text, sizeof(text));
		sprintf(kind, text, miscText[speciesIndex], miscText[sexIndex]);
		GetPetzString(0x1bf2, text, sizeof(text));
		sprintf(born, text, miscText[speciesIndex]);
		GetPetzString(0x1bf3, pledge, sizeof(pledge));
		BeginPaint(dialog, &paint);
		PaintHBITMAPToDlgItemHANDLE(background, dialog, paint.hdc, 1203, 0, StretchNone);
		PaintHBITMAPToDlgItemHANDLE(PetzInfo::s_AdoptedPetPetzInfo[petID]->GetPictureHandle(), dialog, paint.hdc, 1199, 0, StretchNone);
		DrawTextToDlgItemHANDLE(g_AdoptFonts->m_text, parents, dialog, paint.hdc, 1200, DT_CENTER | DT_WORDBREAK, TRANSPARENT);
		DrawTextToDlgItemHANDLE(g_AdoptFonts->m_text, kind, dialog, paint.hdc, 1210, DT_CENTER, TRANSPARENT);
		DrawTextToDlgItemHANDLE(g_AdoptFonts->m_pledge, born, dialog, paint.hdc, 1201, DT_RIGHT | DT_BOTTOM, TRANSPARENT);
		DrawTextToDlgItemHANDLE(g_AdoptFonts->m_pledge, pledge, dialog, paint.hdc, 1202, DT_RIGHT | DT_BOTTOM, TRANSPARENT);
		EndPaint(dialog, &paint);
		return TRUE;
	case WM_COMMAND:
		switch (LOWORD(wParam)) {
		case IDOK:
			GetDlgItemText(dialog, 1197, s_TrialSName, 256);
			GetDlgItemText(dialog, 1198, g_ShlGlobals->m_userName, sizeof(g_ShlGlobals->m_userName));
			if (!VerifyPetName(dialog, petID)) {
				SetDlgItemText(dialog, 1197, s_TrialSName);
				SetFocus(GetDlgItem(dialog, 1197));
				SendMessage(GetDlgItem(dialog, 1197), EM_SETSEL, 0, -1);
				return TRUE;
			}
			XSystem::StripTrailingBlanksAndNonLegalChars(g_ShlGlobals->m_userName);
			if (!strlen(g_ShlGlobals->m_userName)) {
				WarnErr::WarningMessage((ErrorType)28, 0x158b, 0x1589, MB_ICONINFORMATION, true);
				SetDlgItemText(dialog, 1198, g_ShlGlobals->m_userName);
				SetFocus(GetDlgItem(dialog, 1198));
				SendMessage(GetDlgItem(dialog, 1198), EM_SETSEL, 0, -1);
				return TRUE;
			}
			SetWindowLong(GetDlgItem(dialog, 1197), GWL_WNDPROC, GetWindowLong(GetDlgItem(dialog, 1197), GWL_USERDATA));
			SetWindowLong(GetDlgItem(dialog, 1198), GWL_WNDPROC, GetWindowLong(GetDlgItem(dialog, 1198), GWL_USERDATA));
			if (background) {
				DeleteObject(background);
				background = 0;
			}
			CleanEndDialog(dialog, 1);
			return TRUE;
		case IDCANCEL:
			if (background) {
				DeleteObject(background);
				background = 0;
			}
			CleanEndDialog(dialog, 0);
			return TRUE;
		}
		break;
	case WM_CLOSE:
		if (background) {
			DeleteObject(background);
			background = 0;
		}
		CleanEndDialog(dialog, 0);
		return TRUE;
	}
	return FALSE;
}

void DoBirthDialog(int petID)
{
	if (g_ShlGlobals->m_dialogs == 0) {
		StObjectHolder<AdoptFonts> holder(g_AdoptFonts);
		g_AdoptFonts = new AdoptFonts;
		g_AdoptFonts->Init();
		BeginDialog();
		g_CursorSprite->PlayFoleySound((EFoleySound)18, (EFlavor)-1);
		RunDialog(MAKEINTRESOURCE(188), BirthDlgProc, petID);
		EndDialogs();
		PetzInfo::s_AdoptedPetPetzInfo[petID]->m_5bba4->SetName(s_TrialSName);
		strcpy(PetzInfo::s_AdoptedPetLoadInfo[petID].m_file, s_TrialSName);
		PetzInfo::s_AdoptedPetPetzInfo[petID]->m_5bba8->AdoptText(g_ShlGlobals->m_userName, -1);
		PetzInfo::s_AdoptedPetPetzInfo[petID]->m_5bba4->SetAdopter(g_ShlGlobals->m_userName);
		pfvector<AlpoSprite *, const char *> pets;
		PetzMatch(eMatchAll).ScreenList(g_Oberon.m_sprites, pets, false);
		int i;
		for (i = 0; i < pets.GetSize(); i++)
			if (pets[i]->m_loadInfo.m_id == PetzInfo::s_AdoptedPetLoadInfo[petID].m_id)
				break;
		SetFlag000b((PetSprite *)pets[i], false);
		SetFlag0c((PetSprite *)pets[i], true);
	}
}

TaggedCommentInfo::TaggedCommentInfo()
{
	m_tag = -1;
}

TaggedCommentInfo::TaggedCommentInfo(int tag, const char *text, int length) : CommentInfo(text, length)
{
	m_tag = tag;
}

TaggedCommentInfo::~TaggedCommentInfo()
{
}

TaggedCommentInfo &AllCommentInfo::find(int tag)
{
	for (int i = 0; i < m_size; i++)
		if (m_data[i].m_tag == tag)
			return m_data[i];
	return Append(TaggedCommentInfo(tag, 0, -1));
}

bool AllCommentInfo::exists(int tag)
{
	for (int i = 0; i < GetSize(); i++)
		if (m_data[i].m_tag == tag)
			return true;
	return false;
}

void AllCommentInfo::killAll()
{
	SetNull();
	Trim();
}

void ProfilePickPet(HWND dialog, HWND button)
{
	HMENU menu = g_ShlGlobals->NewPopupMenu();
	MENUITEMINFO info;
	memset(&info, 0, sizeof(info));
	char format[50];
	GetPetzString(0x1b59, format, sizeof(format));
	for (int i = 0; i < PetzInfo::s_AdoptedPetLoadInfo.GetSize(); i++) {
		char text[256];
		sprintf(text, format, PetzInfo::s_AdoptedPetLoadInfo[i].m_file, PetzInfo::GetBreedText(i));
		info.cbSize = sizeof(info);
		info.fMask = MIIM_STATE | MIIM_ID | MIIM_CHECKMARKS | MIIM_TYPE | MIIM_DATA;
		info.fType = MFT_STRING;
		info.fState = 0;
		info.wID = PetzInfo::s_AdoptedPetLoadInfo[i].m_id;
		info.hSubMenu = 0;
		info.hbmpChecked = PetzInfo::s_AdoptedPetPetzInfo[i]->GetPictureHandle();
		info.hbmpUnchecked = PetzIcons::s_Self.GetIcon(PetzInfo::s_AdoptedPetLoadInfo[i]);
		info.dwTypeData = text;
		info.cch = strlen(text);
		info.dwItemData = (PetzInfo::s_AdoptedPetPetzInfo[i]->GetIsRunaway() ? 1 : 0) + (PetzInfo::s_AdoptedPetPetzInfo[i]->m_5bba0 ? 2 : 0) + 4;
		InsertMenuItem(menu, i, TRUE, &info);
	}
	RECT rect;
	GetWindowRect(button, &rect);
	XTPoint<int> at;
	at.x = rect.right;
	at.y = rect.top;
	g_ShlGlobals->m_48c = at;
}


void ProfilePickGenerations(HWND dialog, HWND button, int petID)
{
	HMENU menu = g_ShlGlobals->NewPopupMenu();
	MENUITEMINFO info;
	memset(&info, 0, sizeof(info));
	char text[256];
	char format[50];
	GetPetzString(0x1b5c, text, sizeof(text));
	GetPetzString(0x1b5d, format, sizeof(format));
	int count = min(c_MaxTreeGenShown, (int)PetzInfo::s_AdoptedPetPetzInfo[petID]->m_5bba4->GetGenerations());
	for (int i = 0; i < count; i++) {
		info.cbSize = sizeof(info);
		info.fMask = MIIM_STATE | MIIM_ID | MIIM_CHECKMARKS | MIIM_TYPE | MIIM_DATA;
		info.fType = MFT_STRING;
		info.fState = i == 0 ? MFS_DISABLED : 0;
		info.wID = i + 22000;
		info.hSubMenu = 0;
		info.hbmpChecked = 0;
		info.hbmpUnchecked = 0;
		info.dwItemData = 0;
		info.dwTypeData = text;
		info.cch = strlen(text);
		InsertMenuItem(menu, i, TRUE, &info);
		sprintf(text, format, i + 2);
	}
	if (count > 1)
		RemoveMenu(menu, 0, MF_BYPOSITION);
	RECT rect;
	GetWindowRect(button, &rect);
	XTPoint<int> at;
	at.x = rect.right;
	at.y = rect.top;
	g_ShlGlobals->m_48c = at;
}

static WNDPROC s_ButtonProc;

BOOL CALLBACK SelectButtonProc(HWND button, UINT message, WPARAM wParam, LPARAM lParam)
{
	if (message == WM_LBUTTONDOWN) {
		HWND dialog = GetParent(button);
		ProfilePickPet(dialog, button);
		WinMenu::s_Self->PFTrackPopupMenu(g_ShlGlobals->m_popupMenu, 0, g_ShlGlobals->m_48c.x + g_ShlGlobals->m_2bc.x, g_ShlGlobals->m_48c.y + g_ShlGlobals->m_2bc.y, 0, dialog, 0);
	}
	return CallWindowProc(s_ButtonProc, button, message, wParam, lParam);
}

static HWND s_TreeHwnd = 0;
static int c_TextAreaY = 50;
static int c_HalfGenY = (c_TextAreaY + 90) / 2;

void DrawPetzInfo(int petID, PAINTSTRUCT &paint, POINT at, char *text, bool isFemale, HBITMAP picture)
{
	XTRect<int, long> area;
	area = paint.rcPaint;
	XTPoint<int> origin;
	GetWindowOrgEx(paint.hdc, (POINT *)&origin);
	area += origin;
	int top = at.y - 40;
	int left = at.x - 54;
	int y = top - 5;
	int x = left - 5;
	XTRect<int, long> own;
	own.Set(x, y, x + 118, y + c_HalfGenY * 2);
	if (own.DoesIsect(area)) {
		HBITMAP bitmap = petID >= 0 ? PetzInfo::s_AdoptedPetPetzInfo[petID]->GetPictureHandle() : picture;
		if (bitmap) {
			BITMAP info;
			GetObject(bitmap, sizeof(info), &info);
			WinMenu::s_Self->BitmapBlt(paint.hdc, left, top, bitmap, SRCCOPY, 0, false);
		}
		HGDIOBJ old = SelectObject(paint.hdc, CreatePen(PS_SOLID, 2, isFemale ? PALETTERGB(240, 158, 183) : PALETTERGB(130, 202, 255)));
		MoveToEx(paint.hdc, x, y, 0);
		LineTo(paint.hdc, x + 118, y);
		LineTo(paint.hdc, x + 118, y + 90);
		LineTo(paint.hdc, x, y + 90);
		LineTo(paint.hdc, x, y);
		DeleteObject(SelectObject(paint.hdc, old));
		RECT place;
		place.left = at.x - 500;
		place.right = at.x + 500;
		place.top = y + 95;
		place.bottom = place.top + 200;
		DrawText(paint.hdc, text, strlen(text), &place, DT_CENTER);
	}
}

void DrawPetzGrid(PAINTSTRUCT &paint, POINT at, int generations)
{
	int x = at.x + 59;
	int half = 1 << (generations - 1);
	XTRect<int, long> area;
	area = paint.rcPaint;
	XTPoint<int> origin;
	GetWindowOrgEx(paint.hdc, (POINT *)&origin);
	area += origin;
	int y = at.y;
	XTRect<int, long> own;
	own.Set(x, y - c_HalfGenY * half, x + 90, y + c_HalfGenY * half);
	int right = x + 90;
	if (own.DoesIsect(area)) {
		HGDIOBJ old = SelectObject(paint.hdc, CreatePen(PS_SOLID, 3, RGB(0, 0, 0)));
		MoveToEx(paint.hdc, x, y, 0);
		int middle = x + 45;
		LineTo(paint.hdc, middle, y);
		LineTo(paint.hdc, middle, y - c_HalfGenY * half);
		LineTo(paint.hdc, right, y - c_HalfGenY * half);
		MoveToEx(paint.hdc, middle, y, 0);
		LineTo(paint.hdc, middle, y + c_HalfGenY * half);
		LineTo(paint.hdc, right, y + c_HalfGenY * half);
		DeleteObject(SelectObject(paint.hdc, old));
	}
}

void DrawNextNode(AncestryInfo *node, PAINTSTRUCT &paint, POINT at, int generations, char *format, HBITMAP picture)
{
	int petID;
	for (petID = 0; petID < PetzInfo::s_AdoptedPetLoadInfo.GetSize(); petID++)
		if (node->m_id == PetzInfo::s_AdoptedPetLoadInfo[petID].m_guid)
			break;
	time_t time = node->m_0014.m_time;
	if (!time)
		time = node->m_adopted.m_time;
	char date[50];
	strftime(date, sizeof(date), "%B %#d, %#Y", localtime(&time));
	char text[512];
	if (petID != PetzInfo::s_AdoptedPetLoadInfo.GetSize())
		sprintf(text, format, PetzInfo::s_AdoptedPetLoadInfo[petID].m_file, PetzInfo::GetBreedText(petID), date, PetzInfo::s_AdoptedPetPetzInfo[petID]->m_5bba8->GetText());
	else {
		sprintf(text, format, node->GetName(), DownloadInfo::GetVisualBreedFromBreedName(node->GetBreed(), (ELoadType)-1), date, node->GetAdopter());
		petID = -1;
	}
	DrawPetzInfo(petID, paint, at, text, node->m_female, picture);
	if (node->m_mother && generations > 0) {
		DrawPetzGrid(paint, at, generations);
		POINT next;
		next.x = at.x + 209;
		next.y = at.y - (1 << (generations - 1)) * c_HalfGenY;
		DrawNextNode(node->m_mother, paint, next, generations - 1, format, picture);
		next.y = at.y + (1 << (generations - 1)) * c_HalfGenY;
		DrawNextNode(node->m_father, paint, next, generations - 1, format, picture);
	}
}


LRESULT CALLBACK TreeWndProc(HWND window, UINT message, WPARAM wParam, LPARAM lParam)
{
	try {
		static int petID, numGens;
		static int totalX, totalY, pageX, pageY, maxX, maxY;
		static int currentX, currentY, oldX, oldY;
		static char pattern[50];
		static HBITMAP noPicture = 0;
		RECT rect;
		SCROLLINFO info;
		PAINTSTRUCT paint;
		char text[256];

		switch (message) {
		case WM_CREATE: {
			petID = LOWORD(*(long *)((CREATESTRUCT *)lParam)->lpCreateParams);
			numGens = min((int)HIWORD(*(long *)((CREATESTRUCT *)lParam)->lpCreateParams),
				(int)PetzInfo::s_AdoptedPetPetzInfo[petID]->m_5bba4->GetGenerations());
			GetPetzString(0x1b5b, pattern, sizeof(pattern));
			HDC dc = GetDC(window);
			sprintf(text, pattern, "Calc", "The", "Height", "Now");
			rect.left = 0;
			rect.top = 0;
			rect.right = 1000;
			rect.bottom = 1000;
			c_TextAreaY = DrawText(dc, text, strlen(text), &rect, DT_CALCRECT | DT_CENTER) + 20;
			c_HalfGenY = (c_TextAreaY + 90) / 2;
			noPicture = LoadBitmapWithPalette(g_ShlGlobals->m_instance, (const char *)509, XDrawPort::theirPalette);
			totalX = numGens * 209 - 21;
			totalY = (1 << (numGens - 1)) * c_HalfGenY * 2 + 120;
			currentX = -1;
			ReleaseDC(window, dc);
			break;
		}
		case WM_SIZE:
			pageX = LOWORD(lParam);
			pageY = HIWORD(lParam);
			maxX = totalX - pageX;
			maxY = totalY - pageY;
			if (currentX == -1) {
				currentX = 0;
				currentY = maxY / 2;
			}
			info.cbSize = sizeof(info);
			info.fMask = SIF_ALL | SIF_DISABLENOSCROLL;
			info.nMin = 0;
			info.nMax = totalX;
			info.nPage = pageX;
			info.nPos = currentX;
			SetScrollInfo(window, SB_HORZ, &info, TRUE);
			info.nMax = totalY;
			info.nPage = pageY;
			info.nPos = currentY;
			SetScrollInfo(window, SB_VERT, &info, TRUE);
			if (!IsIconic(window))
				GetWindowRect(window, (RECT *)&g_DlgGlobals->m_familyTree);
			break;
		case WM_MOVE:
			if (!IsIconic(window))
				GetWindowRect(window, (RECT *)&g_DlgGlobals->m_familyTree);
			break;
		case WM_DESTROY:
			if (noPicture)
				DeleteObject(noPicture);
			PostQuitMessage(0);
			break;
		case WM_PAINT: {
			HPALETTE old = 0;
			BeginPaint(window, &paint);
			if (XDrawPort::theirPalette) {
				old = SelectPalette(paint.hdc, XDrawPort::theirPalette, FALSE);
				RealizePalette(paint.hdc);
			}
			POINT at;
			at.x = 94;
			at.y = totalY / 2 - 40;
			if (paint.fErase)
				FillRect(paint.hdc, &paint.rcPaint, (HBRUSH)GetStockObject(WHITE_BRUSH));
			SetWindowOrgEx(paint.hdc, currentX, currentY, 0);
			DrawNextNode(PetzInfo::s_AdoptedPetPetzInfo[petID]->m_5bba4, paint, at, numGens - 1, pattern, noPicture);
			if (old)
				SelectPalette(paint.hdc, old, FALSE);
			EndPaint(window, &paint);
			return 0;
		}
		case WM_CLOSE:
			if (noPicture)
				DeleteObject(noPicture);
			ShowWindow(window, SW_HIDE);
			UpdateWindow(window);
			PostQuitMessage(0);
			return 0;
		case WM_ERASEBKGND:
			return 0;
		case WM_HSCROLL:
			oldX = currentX;
			switch (LOWORD(wParam)) {
			case SB_LINELEFT:
				currentX -= 3;
				break;
			case SB_LINERIGHT:
				currentX += 3;
				break;
			case SB_PAGELEFT:
				currentX -= pageX;
				break;
			case SB_PAGERIGHT:
				currentX += pageX;
				break;
			case SB_LEFT:
				currentX = 0;
				break;
			case SB_RIGHT:
				currentX = maxX;
				break;
			case SB_THUMBPOSITION:
			case SB_THUMBTRACK:
				currentX = HIWORD(wParam);
				break;
			}
			currentX = max(0, min(currentX, maxX));
			if (currentX != oldX) {
				SetScrollPos(window, SB_HORZ, currentX, TRUE);
				GetClientRect(window, &rect);
				ScrollWindowEx(window, oldX - currentX, 0, 0, &rect, 0, 0, SW_INVALIDATE);
			}
			return 0;
		case WM_VSCROLL:
			oldY = currentY;
			switch (LOWORD(wParam)) {
			case SB_LINEUP:
				currentY -= 3;
				break;
			case SB_LINEDOWN:
				currentY += 3;
				break;
			case SB_PAGEUP:
				currentY -= pageY;
				break;
			case SB_PAGEDOWN:
				currentY += pageY;
				break;
			case SB_TOP:
				currentY = 0;
				break;
			case SB_BOTTOM:
				currentY = maxY;
				break;
			case SB_THUMBPOSITION:
			case SB_THUMBTRACK:
				currentY = HIWORD(wParam);
				break;
			}
			currentY = max(0, min(currentY, maxY));
			if (currentY != oldY) {
				SetScrollPos(window, SB_VERT, currentY, TRUE);
				GetClientRect(window, &rect);
				ScrollWindowEx(window, 0, oldY - currentY, 0, &rect, 0, 0, SW_INVALIDATE);
			}
			return 0;
		}
		return DefWindowProc(window, message, wParam, lParam);
	}
	catch (...) {
		PostQuitMessage(0);
	}
	return 0;
}

int DoFamilyTree(int petID, HWND, int generations)
{
	char name[] = "Petz 4 Shell Window Class by PF.Magictree";
	long param = (generations << 16) + petID;
	MSG message;
	WNDCLASS wc;
	HBRUSH brush = (HBRUSH)GetStockObject(WHITE_BRUSH);
	HCURSOR cursor = LoadCursor(0, IDC_ARROW);
	wc.style = CS_HREDRAW | CS_VREDRAW | CS_DBLCLKS;
	wc.lpfnWndProc = TreeWndProc;
	wc.cbClsExtra = 0;
	wc.cbWndExtra = 0;
	wc.hInstance = g_ShlGlobals->m_instance;
	wc.hIcon = (HICON)g_ShlGlobals->m_4bc;
	wc.hCursor = cursor;
	wc.hbrBackground = brush;
	wc.lpszMenuName = 0;
	wc.lpszClassName = name;
	RegisterClass(&wc);
	s_TreeHwnd = CreateWindowEx(0, name, "Family Tree", WS_OVERLAPPEDWINDOW | WS_HSCROLL | WS_VSCROLL,
		g_DlgGlobals->m_familyTree.left, g_DlgGlobals->m_familyTree.top, g_DlgGlobals->m_familyTree.right - g_DlgGlobals->m_familyTree.left,
		g_DlgGlobals->m_familyTree.bottom - g_DlgGlobals->m_familyTree.top, 0, 0, g_ShlGlobals->m_instance, &param);
	ShowWindow(s_TreeHwnd, SW_SHOWNORMAL);
	UpdateWindow(s_TreeHwnd);
	while (GetMessage(&message, 0, 0, 0)) {
		TranslateMessage(&message);
		DispatchMessage(&message);
	}
	UnregisterClass(name, g_ShlGlobals->m_instance);
	s_TreeHwnd = 0;
	g_DataFile.SetInstData("Family Tree Position", &g_DlgGlobals->m_familyTree, sizeof(g_DlgGlobals->m_familyTree), REG_BINARY);
	return 0;
}

static const char c_TextSet[] = "123456789ABCDEFGHJKLMNPQRSTUVWXYZ";

char GetAscii(int digit)
{
	return c_TextSet[digit];
}

int GetNum(char letter)
{
	return strchr(c_TextSet, letter) - c_TextSet;
}

long DecodeIDText(char *text)
{
	int places[5] = { 1, 5, 8, 12, 99 };
	int key[4];
	int digits[10];
	int i;
	for (i = 0; i < 4; i++)
		key[i] = GetNum(text[places[i]]);
	int to = key[3] % 8 + 2;
	int *next;
	for (i = 0, next = places; i < 14; i++) {
		if (i == *next)
			next++;
		else if (i != 4 && i != 9) {
			digits[to++] = GetNum(text[i]);
			if (to >= 10)
				to = 2;
		}
	}
	for (digits[2] -= key[0] + key[3]; digits[2] < 0; digits[2] += 33) ;
	for (digits[3] -= key[1] + key[2]; digits[3] < 0; digits[3] += 33) ;
	for (digits[6] -= key[0] + key[2]; digits[6] < 0; digits[6] += 33) ;
	for (digits[8] -= key[1] + key[3]; digits[8] < 0; digits[8] += 33) ;
	digits[1] = digits[0] = 0;
	if (digits[3] > 1) {
		digits[3] -= 2;
		digits[1] = 1;
	}
	if (digits[2] > 1) {
		digits[2] -= 2;
		digits[0] = 1;
	}
	long id = 0;
	for (i = 0; i < 10; i++)
		id = id * 10 + digits[i];
	return id;
}

char *FormatMatchmakerID(long id, char *text)
{
	int digits[10];
	int key[4];
	int i;
	for (i = 9; i >= 0; i--) {
		digits[i] = id % 10;
		id /= 10;
	}
	for (i = 0; i < 4; i++)
		key[i] = (rand() >> 2) % 33;
	if (digits[1] > 0)
		digits[3] += 2;
	if (digits[0] > 0)
		digits[2] += 2;
	digits[2] = (digits[2] + key[0] + key[3]) % 33;
	digits[3] = (digits[3] + key[1] + key[2]) % 33;
	digits[6] = (digits[6] + key[0] + key[2]) % 33;
	digits[8] = (digits[8] + key[1] + key[3]) % 33;
	int from = key[3] % 8 + 2;
	int to = 0;
	int *next;
	for (i = 0, next = key; i < 8; i++) {
		text[to++] = GetAscii(digits[from++]);
		if (from >= 10)
			from = 2;
		if (i == 2)
			text[to++] = '-';
		if (i % 2 == 0)
			text[to++] = GetAscii(*next++);
		if (i == 4)
			text[to++] = '-';
	}
	text[to] = 0;
	return text;
}

// what ImportConfirmDlgProc is given; guessed names, as in Import.cpp
struct ImportConfirm {
	const char *name;
	bool isDog;
};

BOOL CALLBACK PetProfileDlgProc(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam)
{
	static int petID;
	int age = 2;
	static AllCommentInfo petComments;
	static bool commentChanged = false;
	int i;
	time_t born;
	ImportConfirm confirm;
	PAINTSTRUCT paint;
	char words[9][50];
	char text[256], line[256], comment[0x8000];

	switch (message) {
	case WM_INITDIALOG: {
		s_ButtonProc = (WNDPROC)SetWindowLong(GetDlgItem(dialog, 1186), GWL_WNDPROC, (LONG)SelectButtonProc);
		SetWindowLong(GetDlgItem(dialog, 1186), GWL_WNDPROC, (LONG)s_ButtonProc);
		if (commentChanged) {
			TaggedCommentInfo &info = petComments.find(petID);
			GetDlgItemText(dialog, 1184, comment, sizeof(comment) - 1);
			info.AdoptText(comment, -1);
			commentChanged = false;
		}
		petID = lParam;
		GetPetzString(0x1b59, text, sizeof(text));
		sprintf(line, text, PetzInfo::s_AdoptedPetLoadInfo[petID].m_file, PetzInfo::GetBreedText(petID));
		SetDlgItemText(dialog, 1183, line);
		if (petComments.exists(petID))
			SetDlgItemText(dialog, 1184, petComments.find(petID).GetText());
		else
			SetDlgItemText(dialog, 1184, PetzInfo::s_AdoptedPetPetzInfo[petID]->m_5bbac->GetText());
		const char *names = PetzText::s_Self.GetText((EPetzTextType)!PetzInfo::s_AdoptedPetPetzInfo[petID]->IsAdopted(), PetzInfo::s_AdoptedPetLoadInfo[petID]);
		sscanf(names, "%s %s %s %s", words[0], words[1], words[2], words[3]);
		if (PetzInfo::s_AdoptedPetPetzInfo[petID]->GetIsNewborn())
			age = 0;
		else if (PetzInfo::s_AdoptedPetPetzInfo[petID]->GetIsInfant())
			age = 1;
		else if (PetzInfo::s_AdoptedPetPetzInfo[petID]->GetIsReallyJuvenile())
			age = 2;
		else if (PetzInfo::s_AdoptedPetPetzInfo[petID]->GetIsReallyAdult())
			age = 3;
		strcpy(words[4], words[age]);
		if (PetzInfo::s_AdoptedPetPetzInfo[petID]->m_5bba4->m_purebred)
			strcpy(words[0], PetzInfo::s_AdoptedPetLoadInfo[petID].m_name);
		else
			GetPetzString(0x1be3, words[0], sizeof(words[0]));
		GetPetzString(PetzInfo::s_AdoptedPetPetzInfo[petID]->m_5bba0 ? 0x1be4 : 0x1be5, words[1], sizeof(words[1]));
		GetPetzString(PetzInfo::s_AdoptedPetPetzInfo[petID]->IsAdopted() ? 0x1bdf : 0x1be0, words[2], sizeof(words[2]));
		GetPetzString(PetzInfo::s_AdoptedPetPetzInfo[petID]->m_5bba0 ? 0x1be1 : 0x1be2, words[5], sizeof(words[5]));
		GetPetzString(PetzInfo::s_AdoptedPetPetzInfo[petID]->m_5bba1 ? 0x1be6 : 0x1be7, words[6], sizeof(words[6]));
		if (PetzInfo::s_AdoptedPetPetzInfo[petID]->m_5bba0 && !(bool)(((unsigned int)PetzInfo::s_AdoptedPetLoadInfo[petID].m_flags >> 3) & 1)) {
			GetPetzString(0x1be8, words[7], sizeof(words[7]));
			GetPetzString(PetzInfo::s_AdoptedPetPetzInfo[petID]->m_5bb8c ? 0x1be6 : 0x1be7, words[8], sizeof(words[8]));
		} else {
			strcpy(words[7], " ");
			strcpy(words[8], " ");
		}
		born = PetzInfo::s_AdoptedPetPetzInfo[petID]->m_5bba4->m_0014.m_time;
		if (!born)
			born = PetzInfo::s_AdoptedPetPetzInfo[petID]->m_5bba4->m_adopted.m_time;
		strftime(words[3], sizeof(words[3]), "%B %#d, %#Y", localtime(&born));
		FormatMatchmakerID(PetzInfo::s_AdoptedPetPetzInfo[petID]->m_5bbf0, line);
		GetPetzString(0x1bdd, text, sizeof(text));
		sprintf(comment, text, PetzInfo::s_AdoptedPetPetzInfo[petID]->m_5bba8->GetText(), words[0], words[1], words[2], words[3],
			words[4], words[5], words[6], line, words[7], words[8]);
		GetPetzString(0x1be9, text, sizeof(text));
		for (i = 0; i < PetzInfo::s_AdoptedPetPetzInfo[petID]->m_5bbb0.GetSize(); i++) {
			CommentInfo *&item = PetzInfo::s_AdoptedPetPetzInfo[petID]->m_5bbb0[i];
			if (strlen(item->GetText()) + strlen(text) + strlen(comment) < sizeof(comment) - 1)
				strcat(comment, PetzInfo::s_AdoptedPetPetzInfo[petID]->m_5bbb0[i]->GetText());
			else
				strcat(comment, text);
		}
		SetDlgItemText(dialog, 1185, comment);
		SetFocus(GetDlgItem(dialog, 1));
		return FALSE;
	}
	case WM_PAINT:
		BeginPaint(dialog, &paint);
		if (PetzInfo::s_AdoptedPetPetzInfo[petID]->m_picture)
			PaintHBITMAPToDlgItemHANDLE(PetzInfo::s_AdoptedPetPetzInfo[petID]->GetPictureHandle(), dialog, paint.hdc, 1182, 0, StretchNone);
		EndPaint(dialog, &paint);
		return TRUE;
	case WM_COMMAND: {
		int id = LOWORD(wParam);
		if (id >= 3000 && id <= 3999) {
			for (i = 0; i < PetzInfo::s_AdoptedPetLoadInfo.GetSize(); i++)
				if (id == PetzInfo::s_AdoptedPetLoadInfo[i].m_id)
					break;
			if (PetzInfo::s_AdoptedPetLoadInfo[i].m_flags & 0xc00) {
				confirm.name = PetzInfo::s_AdoptedPetLoadInfo[i].m_file;
				confirm.isDog = PetzInfo::s_AdoptedPetLoadInfo[i].m_type == 1;
				g_DlgGlobals->m_dialogs++;
				int answer = DialogBoxParam(g_ShlGlobals->m_instance, MAKEINTRESOURCE(167), dialog, (DLGPROC)ImportConfirmDlgProc, (LPARAM)&confirm);
				PetzInfo::s_AdoptedPetPetzInfo[i]->m_5bba0 = answer == IDNO;
				PetzInfo::s_AdoptedPetLoadInfo[i].m_flags &= ~0xc00;
				PetzInfo::s_AdoptedPetPetzInfo[i]->m_5bba4->m_female = PetzInfo::s_AdoptedPetPetzInfo[i]->m_5bba0;
			}
			SendMessage(dialog, WM_INITDIALOG, 0, i);
			InvalidateRect(dialog, 0, FALSE);
			return TRUE;
		}
		if (id >= 22000 && id < 23000) {
			DoFamilyTree(petID, dialog, id - 21999);
			return FALSE;
		}
		switch (id) {
		case IDOK:
			SetWindowLong(GetDlgItem(dialog, 1186), GWL_WNDPROC, (LONG)s_ButtonProc);
			if (commentChanged) {
				TaggedCommentInfo &info = petComments.find(petID);
				GetDlgItemText(dialog, 1184, comment, sizeof(comment) - 1);
				info.AdoptText(comment, -1);
			}
			for (i = 0; i < PetzInfo::s_AdoptedPetLoadInfo.GetSize(); i++)
				if (petComments.exists(i)) {
					TaggedCommentInfo &info = petComments.find(i);
					PetzInfo::s_AdoptedPetPetzInfo[i]->m_5bbac->AdoptText(info.GetText(), -1);
				}
			commentChanged = false;
			petComments.killAll();
			if (s_TreeHwnd)
				DestroyWindow(s_TreeHwnd);
			CleanEndDialog(dialog, 1);
			return TRUE;
		case IDCANCEL:
			SetWindowLong(GetDlgItem(dialog, 1186), GWL_WNDPROC, (LONG)s_ButtonProc);
			commentChanged = false;
			petComments.killAll();
			if (s_TreeHwnd)
				DestroyWindow(s_TreeHwnd);
			CleanEndDialog(dialog, 0);
			return TRUE;
		case 9:
			DoHelpThing(false);
			return FALSE;
		case 1184:
			if (HIWORD(wParam) == EN_CHANGE)
				commentChanged = true;
			return TRUE;
		case 1186:
			if (SendMessage(GetDlgItem(dialog, 1186), BM_GETSTATE, 0, 0)) {
				if (s_TreeHwnd)
					DestroyWindow(s_TreeHwnd);
				ProfilePickPet(dialog, (HWND)lParam);
				WinMenu::s_Self->PFTrackPopupMenu(g_ShlGlobals->m_popupMenu, 0, g_ShlGlobals->m_48c.x + g_ShlGlobals->m_2bc.x, g_ShlGlobals->m_48c.y + g_ShlGlobals->m_2bc.y, 0, dialog, 0);
			}
			return TRUE;
		case 1187:
			if (s_TreeHwnd) {
				ShowWindow(s_TreeHwnd, SW_SHOWNORMAL);
				SetForegroundWindow(s_TreeHwnd);
				return TRUE;
			}
			if (SendMessage(GetDlgItem(dialog, 1187), BM_GETSTATE, 0, 0)) {
				ProfilePickGenerations(dialog, (HWND)lParam, petID);
				TrackPopupMenu(g_ShlGlobals->m_popupMenu, 0, g_ShlGlobals->m_48c.x + g_ShlGlobals->m_2bc.x, g_ShlGlobals->m_48c.y + g_ShlGlobals->m_2bc.y, 0, dialog, 0);
			}
			return TRUE;
		}
		break;
	}
	case WM_CLOSE:
		SetWindowLong(GetDlgItem(dialog, 1186), GWL_WNDPROC, (LONG)s_ButtonProc);
		commentChanged = false;
		petComments.killAll();
		if (s_TreeHwnd)
			DestroyWindow(s_TreeHwnd);
		CleanEndDialog(dialog, 0);
		return TRUE;
	}
	return FALSE;
}

void DoPetProfileDialog(int petID)
{
	if (petID >= PetzInfo::s_AdoptedPetLoadInfo.GetSize())
		return;
	if (g_ShlGlobals->m_dialogs == 0) {
		BeginDialog();
		if (PetzInfo::s_AdoptedPetLoadInfo[petID].m_flags & 0xc00) {
			ImportConfirm confirm;
			confirm.name = PetzInfo::s_AdoptedPetLoadInfo[petID].m_file;
			confirm.isDog = PetzInfo::s_AdoptedPetLoadInfo[petID].m_type == 1;
			PetzInfo::s_AdoptedPetPetzInfo[petID]->m_5bba0 = RunDialog(MAKEINTRESOURCE(167), ImportConfirmDlgProc, (LPARAM)&confirm) == IDNO;
			PetzInfo::s_AdoptedPetLoadInfo[petID].m_flags &= ~0xc00;
			PetzInfo::s_AdoptedPetPetzInfo[petID]->m_5bba4->m_female = PetzInfo::s_AdoptedPetPetzInfo[petID]->m_5bba0;
		}
		RunDialog(MAKEINTRESOURCE(183), PetProfileDlgProc, petID);
		EndDialogs();
	}
}

TravelDiary::TravelDiary() : m_sheets(0), m_8(0), m_c(false), m_first(0)
{
}

TravelDiary::~TravelDiary()
{
	DiaryInfo *page = m_first;
	while (page) {
		DiaryInfo *old = page;
		page = page->m_next;
		delete old;
	}
	m_first = 0;
}

void TravelDiary::StreamOut(ostream &to) const
{
	int none = 0;
	DiaryInfo *page = m_first;
	to.write((const char *)&m_sheets, sizeof(m_sheets));
	for (int i = 0; i < m_sheets * 2; i++) {
		if (!page) {
			to.write((const char *)&none, sizeof(none));
			to.write((const char *)&none, sizeof(none));
		} else {
			page->StreamOut(to);
			page = page->m_next;
		}
	}
}

void TravelDiary::StreamIn(istream &from)
{
	from.read((char *)&m_sheets, sizeof(m_sheets));
	DiaryInfo *right = 0;
	for (int i = 0; i < m_sheets; i++) {
		DiaryInfo *left = new DiaryInfo;
		if (right)
			right->m_next = left;
		if (!m_first)
			m_first = left;
		left->StreamIn(from);
		left->m_last = right;
		right = new DiaryInfo;
		left->m_next = right;
		right->StreamIn(from);
		right->m_last = left;
	}
}

void DrawDiaryBitmap(HDC dc, HWND dialog, int id, const char *name)
{
	HANDLE dib;
	if (strlen(name) == 0)
		dib = GetDIBHandleForBitmapResource(g_ShlGlobals->m_instance, 514, true);
	else {
		dib = OpenDIB(name);
		if (!dib)
			dib = GetDIBHandleForBitmapResource(g_ShlGlobals->m_instance, 513, true);
	}
	if (dib) {
		BITMAPINFOHEADER info;
		DibInfo(dib, &info);
		RECT rect;
		GetWindowRect(GetDlgItem(dialog, id), &rect);
		PaintDIBToDlgItemHANDLE(dib, dialog, dc, id, 0,
			info.biWidth > rect.right - rect.left || info.biHeight > rect.bottom - rect.top ? (EStretchType)2 : StretchNone);
		GlobalFree(dib);
	}
}

void ChoosePicture(HWND dialog, DiaryInfo *page)
{
	static char lastPictPath[MAX_PATH] = "";
	char name[512] = "";
	char folder[512] = "";
	char title[50] = "Select a Picture";
	char filter[50] = "Picture files (*.BMP)\0*.bmp;\0\0";
	char extension[10] = "XXX";
	strncpy(extension, ".bmp" + 1, 3);
	TextInfo &file = page->m_0c;
	if (strlen(file.GetText())) {
		strcpy(folder, file.GetText());
		GetFilename(name, folder);
	} else
		strcpy(folder, g_DlgGlobals->m_photoPath);
	RemoveFilename(folder);
	OPENFILENAME ask;
	memset(&ask, 0, sizeof(ask));
	ask.lStructSize = sizeof(ask);
	ask.hwndOwner = dialog;
	ask.lpstrFilter = filter;
	ask.lpstrFile = name;
	ask.lpstrDefExt = extension;
	ask.nMaxFile = sizeof(name);
	ask.lpstrTitle = title;
	ask.lpstrInitialDir = folder;
	ask.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR | OFN_OVERWRITEPROMPT | OFN_HIDEREADONLY;
	g_DlgGlobals->m_dialogs++;
	if (GetOpenFileName(&ask)) {
		strcpy(g_DlgGlobals->m_photoPath, name);
		RemoveFilename(g_DlgGlobals->m_photoPath);
		file.AdoptText(name, -1);
		page->m_20 = true;
		InvalidateRect(dialog, 0, TRUE);
	}
}

BOOL CALLBACK TravelDiaryDlgProc(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam)
{
	static TravelDiary *travelDiary = 0;
	static const int boxIDs[5] = { 1223, 1225, 1224, 1226, 1230 };
	static const int textIDs[4] = { 1227, 1277, 1228, 1229 };
	static const int buttonIDs[5] = { 1, 2, 9, 10001, 10000 };
	static const RECT boxData[5] = {
		{ 35, 36, 260, 231 },
		{ 311, 36, 536, 231 },
		{ 35, 262, 260, 425 },
		{ 311, 262, 536, 425 },
		{ 0, 0, 570, 504 },
	};
	static const RECT textData[4] = {
		{ 35, 3, 278, 19 },
		{ 297, 3, 536, 19 },
		{ 35, 245, 127, 258 },
		{ 311, 245, 403, 258 },
	};
	static const RECT buttonData[5] = {
		{ 152, 466, 220, 489 },
		{ 251, 466, 319, 489 },
		{ 350, 466, 418, 489 },
		{ 477, 466, 545, 489 },
		{ 23, 466, 91, 489 },
	};
	static const EAlignMode textAlign[4] = { (EAlignMode)0, (EAlignMode)2, (EAlignMode)0, (EAlignMode)0 };
	static HBITMAP background;
	static DiaryInfo *leftSide;
	static DiaryInfo *rightSide;
	static bool leftPicked;
	static HFONT dialogFont;
	int i;
	DiaryInfo *added, *picked, *next;
	POINT at;
	RECT rect, left, right;
	PAINTSTRUCT paint;
	char text[256], line[256], page[0x8000];

	switch (message) {
	case WM_INITDIALOG:
		if (!travelDiary) {
			travelDiary = (TravelDiary *)lParam;
			GetWindowRect(dialog, &rect);
			if (rect.right - rect.left > 576) {
				for (i = 0; i < 5; i++)
					MoveWindow(GetDlgItem(dialog, boxIDs[i]), boxData[i].left, boxData[i].top, boxData[i].right, boxData[i].bottom, FALSE);
				for (i = 0; i < 4; i++)
					MoveWindow(GetDlgItem(dialog, textIDs[i]), textData[i].left, textData[i].top, textData[i].right, textData[i].bottom, FALSE);
				for (i = 0; i < 5; i++)
					MoveWindow(GetDlgItem(dialog, buttonIDs[i]), buttonData[i].left, buttonData[i].top, buttonData[i].right, buttonData[i].bottom, FALSE);
				MoveWindow(dialog, (g_ShlGlobals->m_place.right - g_ShlGlobals->m_place.left - 576) / 2,
					(g_ShlGlobals->m_place.bottom - g_ShlGlobals->m_place.top - 529) / 2, 576, 529, FALSE);
			}
			background = LoadBitmapWithPalette(g_ShlGlobals->m_instance, (const char *)512, XDrawPort::theirPalette);
		}
		GetPetzString(0x1b60, text, sizeof(text));
		sprintf(line, text, travelDiary->m_8 * 2 + 1, travelDiary->m_sheets * 2);
		SetDlgItemText(dialog, 1227, line);
		sprintf(line, text, travelDiary->m_8 * 2 + 2, travelDiary->m_sheets * 2);
		SetDlgItemText(dialog, 1277, line);
		leftSide = travelDiary->m_first;
		rightSide = leftSide->m_next;
		for (i = 0; i < travelDiary->m_8; i++) {
			leftSide = rightSide->m_next;
			rightSide = leftSide->m_next;
		}
		SetDlgItemText(dialog, 1224, leftSide->GetText());
		SetDlgItemText(dialog, 1226, rightSide->GetText());
		EnableWindow(GetDlgItem(dialog, 10000), travelDiary->m_8 > 0);
		EnableWindow(GetDlgItem(dialog, 10001), travelDiary->m_8 + 1 < travelDiary->m_sheets);
		SetFocus(GetDlgItem(dialog, 1));
		break;
	case WM_SETFONT:
		dialogFont = (HFONT)wParam;
		break;
	case WM_PAINT:
		BeginPaint(dialog, &paint);
		if (background)
			PaintHBITMAPToDlgItemHANDLE(background, dialog, paint.hdc, 1230, 0, StretchNone);
		for (i = 0; i < 4; i++) {
			GetDlgItemText(dialog, textIDs[i], text, sizeof(text));
			PaintTextToDlgItemHANDLE(dialogFont, text, dialog, paint.hdc, textIDs[i], textAlign[i], TRANSPARENT);
		}
		DrawDiaryBitmap(paint.hdc, dialog, 1223, leftSide->m_0c.GetText());
		DrawDiaryBitmap(paint.hdc, dialog, 1225, rightSide->m_0c.GetText());
		EndPaint(dialog, &paint);
		return TRUE;
	case WM_RBUTTONDOWN:
		g_ShlGlobals->LoadPopupMenu(20081);
		at.x = LOWORD(lParam);
		at.y = HIWORD(lParam);
		ClientToScreen(dialog, &at);
		GetWindowRect(GetDlgItem(dialog, 1223), &left);
		GetWindowRect(GetDlgItem(dialog, 1225), &right);
		leftPicked = PtInRect(&left, at) == TRUE;
		if (PtInRect(&left, at) || PtInRect(&right, at)) {
			EnableMenuItem(g_ShlGlobals->m_popupMenu, 20082, MF_ENABLED);
			EnableMenuItem(g_ShlGlobals->m_popupMenu, 20083, MF_ENABLED);
			EnableMenuItem(g_ShlGlobals->m_popupMenu, 20084, MF_ENABLED);
		}
		TrackPopupMenu(g_ShlGlobals->m_popupMenu, 0, at.x, at.y, 0, dialog, 0);
		return TRUE;
	case WM_COMMAND:
		switch (LOWORD(wParam)) {
		case 1224:
			if (HIWORD(wParam) == EN_CHANGE)
				leftSide->m_21 = true;
			return TRUE;
		case 1226:
			if (HIWORD(wParam) == EN_CHANGE)
				rightSide->m_21 = true;
			return TRUE;
		case 20082:
			ChoosePicture(dialog, leftPicked ? leftSide : rightSide);
			return TRUE;
		case 20083: {
			if (leftSide->m_21) {
				GetDlgItemText(dialog, 1224, page, sizeof(page) - 1);
				leftSide->AdoptText(page, -1);
			}
			if (rightSide->m_21) {
				GetDlgItemText(dialog, 1226, page, sizeof(page) - 1);
				rightSide->AdoptText(page, -1);
			}
			added = new DiaryInfo;
			picked = leftPicked ? leftSide : rightSide;
			if (!picked->m_last)
				travelDiary->m_first = added;
			else
				picked->m_last->m_next = added;
			added->m_last = picked->m_last;
			added->m_next = picked;
			picked->m_last = added;
			travelDiary->CountSheets();
			travelDiary->m_c = true;
			SendMessage(dialog, WM_INITDIALOG, 0, 0);
			InvalidateRect(dialog, 0, TRUE);
			return TRUE;
		}
		case 20084: {
			if (leftSide->m_21) {
				GetDlgItemText(dialog, 1224, page, sizeof(page) - 1);
				leftSide->AdoptText(page, -1);
			}
			if (rightSide->m_21) {
				GetDlgItemText(dialog, 1226, page, sizeof(page) - 1);
				rightSide->AdoptText(page, -1);
			}
			picked = leftPicked ? leftSide : rightSide;
			next = picked->m_next;
			if (!picked->m_last) {
				DiaryInfo *last = picked->m_last;
				travelDiary->m_first = next;
				next->m_last = last;
				delete picked;
			} else if (!next) {
				picked->AdoptText("", -1);
				picked->m_0c.AdoptText("", -1);
			} else {
				picked->m_last->m_next = next;
				next->m_last = picked->m_last;
				delete picked;
			}
			if (next && leftPicked && !next->m_next) {
				next->m_next = new DiaryInfo;
				next->m_next->m_last = next;
			}
			travelDiary->CountSheets();
			travelDiary->m_c = true;
			SendMessage(dialog, WM_INITDIALOG, 0, 0);
			InvalidateRect(dialog, 0, TRUE);
			return TRUE;
		}
		case 20085: {
			if (leftSide->m_21) {
				GetDlgItemText(dialog, 1224, page, sizeof(page) - 1);
				leftSide->AdoptText(page, -1);
			}
			if (rightSide->m_21) {
				GetDlgItemText(dialog, 1226, page, sizeof(page) - 1);
				rightSide->AdoptText(page, -1);
			}
			added = new DiaryInfo;
			if (!leftSide->m_last)
				travelDiary->m_first = added;
			else {
				leftSide->m_last->m_next = added;
				added->m_last = leftSide->m_last;
			}
			added->m_next = new DiaryInfo;
			added->m_next->m_next = leftSide;
			added->m_next->m_last = added;
			leftSide->m_last = added->m_next;
			travelDiary->m_sheets++;
			travelDiary->m_c = true;
			SendMessage(dialog, WM_INITDIALOG, 0, 0);
			InvalidateRect(dialog, 0, TRUE);
			return TRUE;
		}
		case 20086:
			if (travelDiary->m_sheets == 1) {
				leftSide->AdoptText("", -1);
				leftSide->m_0c.AdoptText("", -1);
				rightSide->AdoptText("", -1);
				rightSide->m_0c.AdoptText("", -1);
			} else {
				if (travelDiary->m_8 == 0) {
					travelDiary->m_first = rightSide->m_next;
					rightSide->m_next->m_last = 0;
					delete leftSide;
					delete rightSide;
				} else if (travelDiary->m_8 + 1 == travelDiary->m_sheets) {
					leftSide->m_last->m_next = 0;
					delete leftSide;
					delete rightSide;
					travelDiary->m_8--;
				} else {
					leftSide->m_last->m_next = rightSide->m_next;
					rightSide->m_next->m_last = leftSide->m_last;
					if (!rightSide->m_next->m_next) {
						rightSide->m_next->m_next = new DiaryInfo;
						rightSide->m_next->m_next->m_last = rightSide->m_next;
					}
					delete leftSide;
					delete rightSide;
				}
				travelDiary->m_sheets--;
			}
			travelDiary->m_c = true;
			SendMessage(dialog, WM_INITDIALOG, 0, 0);
			InvalidateRect(dialog, 0, TRUE);
			return TRUE;
		case 20087: {
			if (leftSide->m_21) {
				GetDlgItemText(dialog, 1224, page, sizeof(page) - 1);
				leftSide->AdoptText(page, -1);
			}
			if (rightSide->m_21) {
				GetDlgItemText(dialog, 1226, page, sizeof(page) - 1);
				rightSide->AdoptText(page, -1);
			}
			DiaryInfo *last = travelDiary->m_first;
			int pages = 0;
			while (last->m_next) {
				last = last->m_next;
				pages++;
			}
			pages = (pages & 1) | 2;
			for (i = 0; i < pages; i++) {
				last->m_next = new DiaryInfo;
				last->m_next->m_last = last;
				last = last->m_next;
			}
			travelDiary->m_sheets++;
			travelDiary->m_c = true;
			SendMessage(dialog, WM_INITDIALOG, 0, 0);
			InvalidateRect(dialog, 0, TRUE);
			return TRUE;
		}
		case IDOK:
			if (leftSide->m_21) {
				GetDlgItemText(dialog, 1224, page, sizeof(page) - 1);
				leftSide->AdoptText(page, -1);
			}
			if (rightSide->m_21) {
				GetDlgItemText(dialog, 1226, page, sizeof(page) - 1);
				rightSide->AdoptText(page, -1);
			}
			CleanEndDialog(dialog, 1);
			return TRUE;
		case IDCANCEL:
			if (travelDiary->m_c) {
				GetPetzString(0x1c07, text, sizeof(text));
				GetPetzString(0x15b8, line, sizeof(line));
				if (MessageBox(dialog, text, line, MB_TASKMODAL | MB_ICONEXCLAMATION | MB_YESNO) == IDYES) {
					if (leftSide->m_21) {
						GetDlgItemText(dialog, 1224, page, sizeof(page) - 1);
						leftSide->AdoptText(page, -1);
					}
					if (rightSide->m_21) {
						GetDlgItemText(dialog, 1226, page, sizeof(page) - 1);
						rightSide->AdoptText(page, -1);
					}
					CleanEndDialog(dialog, 1);
					return TRUE;
				}
			}
			CleanEndDialog(dialog, 0);
			return TRUE;
		case 9:
			DoHelpThing(false);
			return TRUE;
		case 10000:
			if (leftSide->m_21) {
				GetDlgItemText(dialog, 1224, page, sizeof(page) - 1);
				leftSide->AdoptText(page, -1);
				travelDiary->m_c = true;
			}
			if (rightSide->m_21) {
				GetDlgItemText(dialog, 1226, page, sizeof(page) - 1);
				rightSide->AdoptText(page, -1);
				travelDiary->m_c = true;
			}
			if (leftSide->m_20 || rightSide->m_20)
				travelDiary->m_c = true;
			travelDiary->m_8--;
			rightSide = leftSide->m_last;
			leftSide = rightSide->m_last;
			SendMessage(dialog, WM_INITDIALOG, 0, 0);
			InvalidateRect(dialog, 0, TRUE);
			return TRUE;
		case 10001:
			if (leftSide->m_21) {
				GetDlgItemText(dialog, 1224, page, sizeof(page) - 1);
				leftSide->AdoptText(page, -1);
				travelDiary->m_c = true;
			}
			if (rightSide->m_21) {
				GetDlgItemText(dialog, 1226, page, sizeof(page) - 1);
				rightSide->AdoptText(page, -1);
				travelDiary->m_c = true;
			}
			if (leftSide->m_20 || rightSide->m_20)
				travelDiary->m_c = true;
			travelDiary->m_8++;
			leftSide = rightSide->m_next;
			rightSide = leftSide->m_next;
			if (!rightSide) {
				rightSide = new DiaryInfo;
				leftSide->m_next = rightSide;
				rightSide->m_last = leftSide;
			}
			SendMessage(dialog, WM_INITDIALOG, 0, 0);
			InvalidateRect(dialog, 0, TRUE);
			return TRUE;
		}
		break;
	case WM_CLOSE:
		if (travelDiary->m_c) {
			GetPetzString(0x1c07, text, sizeof(text));
			GetPetzString(0x15b8, line, sizeof(line));
			if (MessageBox(dialog, text, line, MB_TASKMODAL | MB_ICONEXCLAMATION | MB_YESNO) == IDYES) {
				if (leftSide->m_21) {
					GetDlgItemText(dialog, 1224, page, sizeof(page) - 1);
					leftSide->AdoptText(page, -1);
				}
				if (rightSide->m_21) {
					GetDlgItemText(dialog, 1226, page, sizeof(page) - 1);
					rightSide->AdoptText(page, -1);
				}
				CleanEndDialog(dialog, 1);
				return TRUE;
			}
		}
		CleanEndDialog(dialog, 0);
		return TRUE;
	}
	return FALSE;
}

void DoTravelDiaryDialog()
{
	if (g_ShlGlobals->m_dialogs == 0) {
		TravelDiary *diary = new TravelDiary;
		if (!diary) {
			WarnErr::WarningMessageNumber((ErrorType)1, sizeof(TravelDiary), 0x15b6, 0x15b7, WARNERR_DEFAULT_STYLE, true);
			return;
		}
		BeginDialog();
		ifstream from(CShlGlobals::MakeFullPath("Travel Diary.dat", 0), ios::in | ios::nocreate | ios::binary);
		if (from.is_open()) {
			diary->StreamIn(from);
			from.close();
		} else {
			diary->m_sheets = 1;
			diary->m_first = new DiaryInfo;
			diary->m_first->m_next = new DiaryInfo;
			diary->m_first->m_next->m_last = diary->m_first;
		}
		if (RunDialog(MAKEINTRESOURCE(191), TravelDiaryDlgProc, (LPARAM)diary)) {
			ofstream to(CShlGlobals::MakeFullPath("Travel Diary.dat", 0), ios::out | ios::binary);
			if (to.is_open()) {
				cprintf(4, "Writing Travel Diary to Disk.");
				diary->StreamOut(to);
				to.close();
			}
		}
		EndDialogs();
	}
}

BOOL CALLBACK RunawayDlgProc(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam)
{
	char text[512], format[512];

	switch (message) {
	case WM_INITDIALOG:
		GetDlgItemText(dialog, 1170, format, sizeof(format));
		sprintf(text, format, PetzInfo::s_AdoptedPetLoadInfo[lParam].m_file, PetzInfo::GetBreedText(lParam),
			PetzInfo::s_AdoptedPetLoadInfo[lParam].m_file, PetzInfo::s_AdoptedPetLoadInfo[lParam].m_file);
		SetDlgItemText(dialog, 1170, text);
		return TRUE;
	case WM_PAINT:
		InitPetzDialogPalette(dialog);
		break;
	case WM_COMMAND:
		switch (LOWORD(wParam)) {
		case IDOK:
			CleanEndDialog(dialog, 0);
			break;
		}
		break;
	case WM_CLOSE:
		CleanEndDialog(dialog, 0);
		break;
	}
	return FALSE;
}

bool ThisPetIsStillHere(short id)
{
	int i;
	for (i = 0; i < PetzInfo::s_AdoptedPetLoadInfo.GetSize(); i++)
		if (id == PetzInfo::s_AdoptedPetLoadInfo[i].m_id)
			break;
	if (i >= PetzInfo::s_AdoptedPetLoadInfo.GetSize())
		return true;
	if (!PetzInfo::s_AdoptedPetPetzInfo[i]->GetIsRunaway())
		return true;
	if (g_ShlGlobals->m_dialogs == 0) {
		BeginDialog();
		RunDialog(MAKEINTRESOURCE(180), RunawayDlgProc, i);
		EndDialogs();
	}
	char from[MAX_PATH], to[MAX_PATH];
	sprintf(from, "%s\\RunAway Petz\\", g_ShlGlobals->m_rootPath);
	CreateDirectory(from, 0);
	sprintf(from, "%s\\Adopted Petz\\%s.pet", g_ShlGlobals->m_rootPath, PetzInfo::s_AdoptedPetLoadInfo[i].m_file);
	sprintf(to, "%s\\RunAway Petz\\%s.pet", g_ShlGlobals->m_rootPath, PetzInfo::s_AdoptedPetLoadInfo[i].m_file);
	while (!MoveFile(from, to)) {
		if (GetLastError() == ERROR_ALREADY_EXISTS) {
			int number = 2;
			FILE *file;
			sprintf(to, "%s\\RunAway Petz\\%s%d.pet", g_ShlGlobals->m_rootPath, PetzInfo::s_AdoptedPetLoadInfo[i].m_file, number);
			while ((file = fopen(to, "rb")) != 0) {
				fclose(file);
				number++;
				sprintf(to, "%s\\RunAway Petz\\%s%d.pet", g_ShlGlobals->m_rootPath, PetzInfo::s_AdoptedPetLoadInfo[i].m_file, number);
			}
		} else {
			sprintf(to, "%d = ", GetLastError());
			GetLastErrorText(to + strlen(to), sizeof(to) - strlen(to));
			WarnErr::WarningMessageString2((ErrorType)40, to, PetzInfo::s_AdoptedPetLoadInfo[i].m_file, 0x1594, 0x1595, WARNERR_DEFAULT_STYLE, true);
			return false;
		}
	}
	PetzInfo::s_AdoptedPetLoadInfo.Remove(i);
	PetzInfo::s_AdoptedPetPetzInfo.Remove(i);
	g_SSvGlobals->SetNumAdoptedPetz();
	VoiceRec::self().DefinePetNameVocabulary();
	return false;
}

void DoLoadPictureDialog(XTSmartPtr<Sprite_Pict *> picture)
{
	static char lastPictPath[MAX_PATH] = "";
	char name[512] = "";
	char folder[512] = "";
	char title[50] = "Select a Picture";
	char filter[50] = "Picture files (*.BMP)\0*.bmp;\0\0";
	char extension[10] = "XXX";
	if (g_ShlGlobals->m_dialogs)
		return;
	BeginDialog();
	strncpy(extension, ".bmp" + 1, 3);
	sprintf(folder, "%s", strlen(lastPictPath) ? lastPictPath : g_ShlGlobals->m_rootPath);
	if (picture && *picture->GetPictName()) {
		GetFilename(name, picture->GetPictName());
		strcpy(folder, picture->GetPictName());
		RemoveFilename(folder);
	}
	OPENFILENAME ask;
	memset(&ask, 0, sizeof(ask));
	ask.lStructSize = sizeof(ask);
	ask.hwndOwner = g_ShlGlobals->m_window;
	ask.lpstrFilter = filter;
	ask.lpstrFile = name;
	ask.lpstrDefExt = extension;
	ask.nMaxFile = sizeof(name);
	ask.lpstrTitle = title;
	ask.lpstrInitialDir = folder;
	ask.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR | OFN_OVERWRITEPROMPT | OFN_HIDEREADONLY;
	g_DlgGlobals->m_dialogs++;
	bool isChosen = GetOpenFileName(&ask) != 0;
	EndDialogs();
	if (isChosen) {
		strcpy(lastPictPath, name);
		RemoveFilename(lastPictPath);
		if (picture)
			picture->LoadPicture(name, true);
	}
}

static HDC theSplashMixDC;
RECT theGasGuageRect;
static char theSplashText[512];
static int theSplashWidth, theSplashHeight;
BOOL CALLBACK SplashDlgProc(HWND, UINT, WPARAM, LPARAM);
static HBITMAP theSplashMixBitmap;
static HBITMAP theOldSplashMixBitmap;
static HPALETTE theOrgSplashMixPalette;
static HBITMAP theSplashBitmap;

void CreateSplashScreen()
{
	int which = 0;
	char *dlls[2] = { "\\Resource\\Catz 4 Rez.dll", "\\Resource\\Dogz 4 Rez.dll" };
	int ids[3] = { 503, 502, 501 };
	char *names[3] = { "petzsplash.txt", "catzsplash.txt", "dogzsplash.txt" };
	HFONT font = 0;
	RECT rects[3] = {
		{ 21, 372, 380, 385 },
		{ 21, 372, 380, 385 },
		{ 21, 372, 380, 385 },
	};
	char path[MAX_PATH], line[256], name[MAX_PATH], title[256];
	BITMAP bitmap;
	LOGFONT log;
	RECT rect;
	int i;
	GetModuleFileName(g_ShlGlobals->m_instance, path, MAX_PATH);
	if (strrchr(path, '\\'))
		*strrchr(path, '\\') = 0;
	for (i = 0; i < 2; i++) {
		sprintf(name, "%s%s", path, dlls[i]);
		FILE *file = fopen(name, "rb");
		if (file) {
			which |= i + 1;
			fclose(file);
		}
	}
	if (which == 3)
		which = 0;
	switch (which) {
	case 0:
		g_ShlGlobals->m_280 = 2;
		break;
	case 1:
		g_ShlGlobals->m_280 = 0;
		break;
	case 2:
		g_ShlGlobals->m_280 = 1;
		break;
	}
	theSplashBitmap = LoadBitmapWithPalette(g_ShlGlobals->m_instance, MAKEINTRESOURCE(ids[which]), XDrawPort::theirPalette);
	if (theSplashBitmap) {
		theGasGuageRect = rects[which];
		GetObject(theSplashBitmap, sizeof(bitmap), &bitmap);
		theSplashWidth = bitmap.bmWidth;
		theSplashHeight = bitmap.bmHeight;
		HDC dc = GetDC(0);
		theSplashMixDC = CreateCompatibleDC(dc);
		ReleaseDC(0, dc);
		theOrgSplashMixPalette = 0;
		if (XDrawPort::theirPalette) {
			theOrgSplashMixPalette = SelectPalette(theSplashMixDC, XDrawPort::theirPalette, FALSE);
			RealizePalette(theSplashMixDC);
		}
		theSplashMixBitmap = CreateBitmap(theSplashWidth, theSplashHeight, 1, g_ShlGlobals->m_screenDepth, 0);
		theOldSplashMixBitmap = (HBITMAP)SelectObject(theSplashMixDC, theSplashMixBitmap);
		DrawBitmap(theSplashMixDC, 0, 0, theSplashBitmap, SRCCOPY);
		sprintf(name, "%s\\resource\\%s", path, names[which]);
		FILE *file = fopen(name, "rt");
		if (file) {
			fgets(line, sizeof(line), file);
			sscanf(line, "%d", &i);
			dprintf("there are %d splashscreen strings", i);
			if (i > 0) {
				int at = g_DataFile.GetInstPFInt("Splash Screen Text Count", 0, false);
				if (at >= 0 && at < i) {
					i = at;
					g_DataFile.SetInstPFInt("Splash Screen Text Count", at + 1);
				} else if (at >= i) {
					i = GetTickCount() % i;
					g_DataFile.SetInstPFInt("Splash Screen Text Count", -1);
				} else
					i = GetTickCount() % i;
				do {
					fgets(line, sizeof(line), file);
				} while (--i >= 0);
				strcpy(theSplashText, line);
				if (theSplashText[0])
					theSplashText[strlen(theSplashText) - 1] = 0;
			}
			fclose(file);
		}
		int height = theGasGuageRect.bottom - theGasGuageRect.top - 1;
		log.lfHeight = -height;
		log.lfWidth = 0;
		log.lfEscapement = 0;
		log.lfOrientation = 0;
		log.lfWeight = FW_NORMAL;
		log.lfItalic = 0;
		log.lfUnderline = 0;
		log.lfStrikeOut = 0;
		log.lfCharSet = ANSI_CHARSET;
		log.lfOutPrecision = OUT_DEFAULT_PRECIS;
		log.lfClipPrecision = CLIP_DEFAULT_PRECIS;
		log.lfQuality = DEFAULT_QUALITY;
		log.lfPitchAndFamily = FF_SWISS;
		strcpy(log.lfFaceName, "MS Sans Serif");
		do {
			if (font) {
				SelectObject(theSplashMixDC, GetStockObject(DEFAULT_GUI_FONT));
				DeleteObject(font);
			}
			font = CreateFontIndirect(&log);
			SelectObject(theSplashMixDC, font);
			rect.top = rect.bottom = rect.right = rect.left = 0;
			DrawText(theSplashMixDC, theSplashText, -1, &rect, DT_CALCRECT | DT_SINGLELINE | DT_VCENTER | DT_CENTER);
			height--;
			log.lfHeight = -height;
			log.lfWidth = 0;
			log.lfEscapement = 0;
			log.lfOrientation = 0;
			log.lfWeight = FW_NORMAL;
			log.lfItalic = 0;
			log.lfUnderline = 0;
			log.lfStrikeOut = 0;
			log.lfCharSet = ANSI_CHARSET;
			log.lfOutPrecision = OUT_DEFAULT_PRECIS;
			log.lfClipPrecision = CLIP_DEFAULT_PRECIS;
			log.lfQuality = DEFAULT_QUALITY;
			log.lfPitchAndFamily = FF_SWISS;
			strcpy(log.lfFaceName, "SmallFonts");
		// that the left side is a function in place is shown by the order in which the four are read
		} while (((XTRect<int, long> &)theGasGuageRect).GetWidth() < rect.right - rect.left && height > 3);
		g_DlgGlobals->m_gasGaugeWindow = CreateDialogParam(g_ShlGlobals->m_instance, MAKEINTRESOURCE(174), 0, (DLGPROC)SplashDlgProc, ids[which]);
		HWND after;
		RECT place;
		if (g_SSvGlobals->m_10) {
			g_DlgGlobals->m_splash.left = (g_ShlGlobals->m_288.GetWidth() - bitmap.bmWidth) / 2;
			g_DlgGlobals->m_splash.top = (WORD)((g_ShlGlobals->m_288.GetHeight() - bitmap.bmHeight) * 0.3);
			g_DlgGlobals->m_splash.right = g_DlgGlobals->m_splash.left + bitmap.bmWidth;
			g_DlgGlobals->m_splash.bottom = g_DlgGlobals->m_splash.top + bitmap.bmHeight;
			place.left = g_ShlGlobals->m_288.left;
			place.top = g_ShlGlobals->m_288.top;
			place.right = g_ShlGlobals->m_288.right;
			place.bottom = g_ShlGlobals->m_288.bottom;
			after = g_ShlGlobals->m_debugScreenSaver ? HWND_NOTOPMOST : HWND_TOPMOST;
		} else {
			g_DlgGlobals->m_splash.left = (g_ShlGlobals->m_place.GetWidth() - bitmap.bmWidth) / 2;
			g_DlgGlobals->m_splash.top = (WORD)((g_ShlGlobals->m_place.GetHeight() - bitmap.bmHeight) * 0.3);
			g_DlgGlobals->m_splash.right = g_DlgGlobals->m_splash.left + bitmap.bmWidth;
			g_DlgGlobals->m_splash.bottom = g_DlgGlobals->m_splash.top + bitmap.bmHeight;
			after = HWND_NOTOPMOST;
			place = (RECT &)g_DlgGlobals->m_splash;
		}
		SetCursor(LoadCursor(0, IDC_WAIT));
		SetWindowPos(g_DlgGlobals->m_gasGaugeWindow, after, place.left, place.top, place.right - place.left, place.bottom - place.top, 0);
		GetFilenameWOExtension(title, which == 2 ? "Dogz 4.exe" : which == 1 ? "Catz 4.exe" : "Petz 4.exe");
		SetWindowText(g_DlgGlobals->m_gasGaugeWindow, title);
		ShowWindow(g_DlgGlobals->m_gasGaugeWindow, SW_SHOW);
		BringWindowToTop(g_DlgGlobals->m_gasGaugeWindow);
		UpdateWindow(g_DlgGlobals->m_gasGaugeWindow);
	}
}

void DestroySplashScreen()
{
	if (g_DlgGlobals && g_DlgGlobals->m_gasGaugeWindow) {
		if (theSplashMixDC && theSplashMixBitmap && theSplashBitmap) {
			DeleteObject(SelectObject(theSplashMixDC, GetStockObject(SYSTEM_FONT)));
			SelectObject(theSplashMixDC, theOldSplashMixBitmap);
			if (theOrgSplashMixPalette)
				SelectPalette(theSplashMixDC, theOrgSplashMixPalette, FALSE);
			DeleteObject(theSplashMixBitmap);
			DeleteDC(theSplashMixDC);
			DeleteObject(theSplashBitmap);
			theSplashMixDC = 0;
			theSplashMixBitmap = 0;
			theOldSplashMixBitmap = 0;
			theSplashBitmap = 0;
		}
		DestroyWindow(g_DlgGlobals->m_gasGaugeWindow);
		g_DlgGlobals->m_gasGaugeWindow = 0;
	}
}


BOOL CALLBACK SplashDlgProc(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam)
{
	static int splashID;
	PAINTSTRUCT paint;
	RECT rect, part;

	switch (message) {
	case WM_INITDIALOG:
		splashID = lParam;
		break;
	case WM_ERASEBKGND:
		if (g_SSvGlobals && g_SSvGlobals->m_10) {
			RECT whole;
			GetWindowRect(dialog, &whole);
			FillRect((HDC)wParam, &whole, (HBRUSH)GetStockObject(BLACK_BRUSH));
			return TRUE;
		}
		break;
	case WM_PAINT:
		if (g_ShlGlobals) {
			BeginPaint(dialog, &paint);
			if (XDrawPort::theirPalette) {
				SelectPalette(paint.hdc, XDrawPort::theirPalette, FALSE);
				RealizePalette(paint.hdc);
			}
			HBRUSH brush = CreateSolidBrush(RGB(255, 255, 0));
			if (g_ShlGlobals->m_gasGaugeEnd) {
				rect = theGasGuageRect;
				FillRect(theSplashMixDC, &rect, (HBRUSH)GetStockObject(WHITE_BRUSH));
				rect.right = (rect.right - rect.left) * g_ShlGlobals->m_gasGaugeCount / g_ShlGlobals->m_gasGaugeEnd + rect.left;
				FillRect(theSplashMixDC, &rect, brush);
				if (rect.right > rect.left) {
					part = rect;
					part.top++;
					part.bottom--;
					part.right = theGasGuageRect.left;
					part.left = part.right - 1;
					FillRect(theSplashMixDC, &part, brush);
				}
				if (rect.right >= theGasGuageRect.right) {
					part = rect;
					part.top++;
					part.bottom--;
					part.right++;
					part.left = part.right - 1;
					FillRect(theSplashMixDC, &part, brush);
				}
				if (theSplashText[0]) {
					SetBkMode(theSplashMixDC, TRANSPARENT);
					rect = theGasGuageRect;
					DrawText(theSplashMixDC, theSplashText, -1, &rect, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
				}
			}
			DeleteObject(brush);
			if (g_SSvGlobals->m_10)
				BitBlt(paint.hdc, g_DlgGlobals->m_splash.left, g_DlgGlobals->m_splash.top, theSplashWidth, theSplashHeight, theSplashMixDC, 0, 0, SRCCOPY);
			else
				BitBlt(paint.hdc, 0, 0, theSplashWidth, theSplashHeight, theSplashMixDC, 0, 0, SRCCOPY);
			EndPaint(dialog, &paint);
		}
		break;
	}
	return FALSE;
}

void InvalidateDlgItem(HWND dialog, int id, BOOL mustErase)
{
	RECT whole, rect;
	g_PetzApp.GetClientRectGlobal(dialog, &whole, 0);
	g_PetzApp.GetClientRectGlobal(GetDlgItem(dialog, id), &rect, 0);
	OffsetRect(&rect, -whole.left, -whole.top);
	rect.top++;
	rect.left++;
	rect.bottom--;
	rect.right--;
	InvalidateRect(dialog, &rect, mustErase);
}

HANDLE s_PhotoHandle = 0;

void DoPhotoError(ErrorType error, unsigned int style, const char *name)
{
	if (g_ShlGlobals->m_dialogs == 0) {
		if (name)
			WarnErr::WarningMessageString(error, name, 0x158c, 0x1589, style, true);
		else
			WarnErr::WarningMessage(error, 0x158c, 0x1589, style, true);
	}
}

void SavePhoto(char *name, void *dib)
{
	DWORD room, bytes, sectors, all;
	char text[256];
	strcpy(text, name);
	char *slash = strchr(text, '\\');
	if (slash)
		slash[1] = 0;
	UINT type = GetDriveType(text);
	if (type == 0 || type == 3 || type == 4) {
		GetDiskFreeSpace(text, &sectors, &bytes, &room, &all);
		if (room < 512) {
			sectors *= bytes;
			bytes = sectors >> 10;
			room *= bytes;
		}
	} else
		room = 512;
	if (room < 512) {
		sprintf(text, "%d", room);
		DoPhotoError((ErrorType)80, MB_ICONHAND, text);
	} else {
		if (!WriteDIB(name, dib)) {
			sprintf(text, "%d = ", GetLastError());
			GetLastErrorText(text + strlen(text), sizeof(text) - strlen(text));
			DoPhotoError((ErrorType)31, MB_ICONHAND, text);
		}
	}
}

bool GetUniquePhotoName(char *name)
{
	char folder[256];
	sprintf(folder, "%s\\PetzPix\\.", g_ShlGlobals->m_rootPath);
	CreateDirectory(folder, 0);
	short i = 0;
	sprintf(name, "%s\\PetzPix\\petz%d.bmp", g_ShlGlobals->m_rootPath, i);
	FILE *file;
	while ((file = fopen(name, "rb")) != 0) {
		fclose(file);
		if (i == g_DlgGlobals->m_maxAutoSavePhotos + 50)
			break;
		i++;
		sprintf(name, "%s\\PetzPix\\petz%d.bmp", g_ShlGlobals->m_rootPath, i);
	}
	return i < g_DlgGlobals->m_maxAutoSavePhotos;
}

// The text with the number of the dialog can name another one.
int MyGetSaveFileName(char *name, HWND owner)
{
	char folder[512] = "";
	char title[256] = "Select Photo Destination";
	char filter[256] = "Windows Bitmap\0*.bmp;\0\0";
	char extension[10] = "XXX";
	char photos[256];
	sprintf(photos, "%s\\PetzPix\\.", g_ShlGlobals->m_rootPath);
	CreateDirectory(photos, 0);
	short number = 0;
	FILE *file;
	sprintf(folder, "%s\\PetzPix\\petz%d.bmp", g_ShlGlobals->m_rootPath, number);
	while ((file = fopen(folder, "rb")) != 0) {
		fclose(file);
		if (number == g_DlgGlobals->m_maxAutoSavePhotos + 50)
			break;
		number++;
		sprintf(folder, "%s\\PetzPix\\petz%d.bmp", g_ShlGlobals->m_rootPath, number);
	}
	strncpy(extension, ".bmp" + 1, 3);
	strcpy(name, strrchr(folder, '\\') ? strrchr(folder, '\\') + 1 : folder);
	sprintf(folder, "%s\\PetzPix\\.", g_ShlGlobals->m_rootPath);
	OPENFILENAME ask;
	memset(&ask, 0, sizeof(ask));
	ask.lStructSize = sizeof(ask);
	ask.hwndOwner = owner;
	ask.lpstrFilter = filter;
	ask.lpstrFile = name;
	ask.lpstrDefExt = extension;
	ask.nMaxFile = 256;
	ask.lpstrTitle = title;
	ask.lpstrInitialDir = folder;
	ask.Flags = OFN_NOCHANGEDIR | OFN_OVERWRITEPROMPT | OFN_HIDEREADONLY;
	return GetSaveFileName(&ask);
}

BOOL CALLBACK PhotoDlgProc(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam)
{
	char name[256], text[256];
	RECT rect;
	PAINTSTRUCT paint;

	switch (message) {
	case WM_INITDIALOG: {
		g_DlgGlobals->m_28 = true;
		GetWindowRect(dialog, &rect);
		XTRect<int, long> place;
		place = g_DlgGlobals->m_photoDialog;
		if (place.GetWidth() && place.left >= 0 && place.top >= 0
				&& place.left < g_ShlGlobals->m_place.right - 40 && place.top < g_ShlGlobals->m_place.bottom - 40)
			MoveWindow(dialog, place.left, place.top, rect.right - rect.left, rect.bottom - rect.top, FALSE);
		CheckDlgButton(dialog, 1051, g_ShlGlobals->m_autoSavePhotos);
		CheckDlgButton(dialog, 1055, g_ShlGlobals->m_photoHasBackground);
		GetPetzString(0x1b5e, name, sizeof(name));
		sprintf(text, name, GlobalSize(s_PhotoHandle) / 1000);
		SetDlgItemText(dialog, 1109, text);
		EnableWindow(GetDlgItem(dialog, 1052), lParam > 0);
		EnableWindow(GetDlgItem(dialog, 1053), lParam > 1);
		EnableWindow(GetDlgItem(dialog, 1054), lParam > 1);
		return TRUE;
	}
	case WM_PAINT:
		if (s_PhotoHandle) {
			BITMAPINFOHEADER info;
			DibInfo(s_PhotoHandle, &info);
			GetWindowRect(GetDlgItem(dialog, 1110), &rect);
			EStretchType stretch = info.biWidth > rect.right - rect.left || info.biHeight > rect.bottom - rect.top ? StretchInside : StretchNone;
			BeginPaint(dialog, &paint);
			PaintDIBToDlgItemHANDLE(s_PhotoHandle, dialog, paint.hdc, 1110, 0, stretch);
			EndPaint(dialog, &paint);
		}
		break;
	case WM_ACTIVATEAPP:
		InvalidateRect(dialog, 0, FALSE);
		break;
	case 2141:	// the pets in the scene are others; wParam tells it from any other message
		if (wParam == 0x84a50000) {
			pfvector<PetSprite *, const char *> pets(0);
			GetAlpoList(pets, PetzMatch(eMatchAll), 8);
			int count = pets.GetSize();
			int i;
			for (i = 0; i < pets.GetSize(); i++)
				if (pets[i] == g_ShlGlobals->m_2c8)
					break;
			if (i >= pets.GetSize()) {
				if (pets.GetSize())
					g_ShlGlobals->m_2c8 = pets[0];
				else
					g_ShlGlobals->m_2c8 = 0;
			}
			EnableWindow(GetDlgItem(dialog, 1052), count >= 0);
			EnableWindow(GetDlgItem(dialog, 1053), count > 1);
			EnableWindow(GetDlgItem(dialog, 1054), count > 1);
		}
		break;
	case WM_COMMAND:
		switch (LOWORD(wParam)) {
		case IDOK:
			g_ShlGlobals->m_autoSavePhotos = IsDlgButtonChecked(dialog, 1051) != 0;
			g_ShlGlobals->m_photoHasBackground = IsDlgButtonChecked(dialog, 1055) != 0;
			g_DataFile.SetInstData("Auto Save Photos", &g_ShlGlobals->m_autoSavePhotos, sizeof(bool), REG_BINARY);
			g_DataFile.SetInstData("Photo Has Background", &g_ShlGlobals->m_photoHasBackground, sizeof(bool), REG_BINARY);
			if (MyGetSaveFileName(name, dialog))
				SavePhoto(name, s_PhotoHandle);
			DestroyWindow(dialog);
			break;
		case IDCANCEL:
			DestroyWindow(dialog);
			break;
		case IDHELP:
			DoHelpThing(false);
			break;
		case 1052:
			g_ShlGlobals->m_photoHasBackground = IsDlgButtonChecked(dialog, 1055) != 0;
			g_DataFile.SetInstData("Photo Has Background", &g_ShlGlobals->m_photoHasBackground, sizeof(bool), REG_BINARY);
			g_DlgGlobals->m_38 = 0;
			SendMessage(dialog, DM_SETDEFID, 1052, 0);
			DoPhotoDialog(PhotoThis);
			GetPetzString(0x1b5e, name, sizeof(name));
			sprintf(text, name, GlobalSize(s_PhotoHandle) / 1000);
			SetDlgItemText(dialog, 1109, text);
			break;
		case 1053:
			g_ShlGlobals->m_photoHasBackground = IsDlgButtonChecked(dialog, 1055) != 0;
			g_DataFile.SetInstData("Photo Has Background", &g_ShlGlobals->m_photoHasBackground, sizeof(bool), REG_BINARY);
			g_DlgGlobals->m_38 = 0;
			SendMessage(dialog, DM_SETDEFID, 1053, 0);
			DoPhotoDialog(PhotoNext);
			GetPetzString(0x1b5e, name, sizeof(name));
			sprintf(text, name, GlobalSize(s_PhotoHandle) / 1000);
			SetDlgItemText(dialog, 1109, text);
			break;
		case 1054:
			g_ShlGlobals->m_photoHasBackground = IsDlgButtonChecked(dialog, 1055) != 0;
			g_DataFile.SetInstData("Photo Has Background", &g_ShlGlobals->m_photoHasBackground, sizeof(bool), REG_BINARY);
			g_DlgGlobals->m_38 = 2;
			SendMessage(dialog, DM_SETDEFID, 1054, 0);
			DoPhotoDialog(PhotoAll);
			GetPetzString(0x1b5e, name, sizeof(name));
			sprintf(text, name, GlobalSize(s_PhotoHandle) / 1000);
			SetDlgItemText(dialog, 1109, text);
			break;
		}
		break;
	case WM_DESTROY:
		GetWindowRect(dialog, &rect);
		g_DlgGlobals->m_photoDialog = *(XTRect<int, long> *)&rect;
		g_DataFile.SetInstData("Photo Dialog Position", &g_DlgGlobals->m_photoDialog, sizeof(g_DlgGlobals->m_photoDialog), REG_BINARY);
		g_DlgGlobals->m_28 = false;
		g_DlgGlobals->m_24 = 0;
		if (s_PhotoHandle) {
			GlobalFree(s_PhotoHandle);
			s_PhotoHandle = 0;
		}
		break;
	}
	return FALSE;
}

void GetPhotoRectAndList(ScriptSprite *sprite, XTRect<int, long> &rect, pfvector<AlpoSprite *, const char *> &list)
{
	pfvector<AlpoSprite *, const char *> sprites;
	XTRect<int, long> photo;
	photo = rect;
	XTRect<int, long> place;
	if (sprite)
		rect.Union(sprite->GetDrawRect());
	GetAlpoList(sprites, 0);
	for (int i = 0; i < sprites.GetSize(); i++) {
		if (sprites[i]->GetPhotable()) {
			place = sprites[i]->GetDrawRect();
			place.Accumulate(sprites[i]->m_dirty.m_bounds);
			if (photo.DoesIsect(place)) {
				list.Append(sprites[i]);
				rect.Union(place);
			}
		}
	}
	if (rect.right % 4)
		rect.right = rect.right / 4 * 4 + 4;
}

void DoPhotoDialog(EPhotoType type)
{
	pfvector<PetSprite *, const char *> pets(0);
	pfvector<AlpoSprite *, const char *> sprites(0);
	if (g_ShlGlobals && !g_ShlGlobals->m_30) {
		ShowMissingFeature(0x1ba3, 172, g_ShlGlobals->m_window);
		return;
	}
	GetAlpoList(pets, PetzMatch(eMatchAll), 8);
	g_DlgGlobals->m_dialogs++;
	int i;
	if (!g_ShlGlobals->m_2c8) {
		if (pets.GetSize())
			g_ShlGlobals->m_2c8 = pets[0];
		else {
			DoPhotoError((ErrorType)(g_Oberon.m_0004->GetHostSize(PetzMatch(eMatchAll), 2) ? 71 : 32), MB_ICONINFORMATION, 0);
			return;
		}
	} else {
		for (i = 0; i < pets.GetSize(); i++)
			if (pets[i] == g_ShlGlobals->m_2c8)
				break;
		if (i >= pets.GetSize()) {
			if (pets.GetSize())
				g_ShlGlobals->m_2c8 = pets[0];
			else {
				DoPhotoError((ErrorType)(g_Oberon.m_0004->GetHostSize(PetzMatch(eMatchAll), 2) ? 71 : 32), MB_ICONINFORMATION, 0);
				return;
			}
		}
	}
	if (g_Oberon.m_0004 == g_Oberon.GetArea("Adoption Center")) {
		DoPhotoError((ErrorType)38, MB_ICONINFORMATION, 0);
		return;
	}
	g_DlgGlobals->m_dialogs = -1;
	if (type == PhotoNext && pets.GetSize() > 1) {
		int order[4];
		int count = 0;
		for (int j = 0; j < PetzInfo::s_AdoptedPetLoadInfo.GetSize(); j++) {
			for (i = 0; i < pets.GetSize(); i++) {
				if (pets[i]->m_loadInfo.m_id == PetzInfo::s_AdoptedPetLoadInfo[j].m_id) {
					order[count++] = i;
					break;
				}
			}
		}
		for (i = 0; i < pets.GetSize(); i++) {
			if (pets[i]->AmIHostChar()) {
				order[count] = i;
				break;
			}
		}
		for (i = 0; i < pets.GetSize(); i++)
			if (pets[order[i]] == g_ShlGlobals->m_2c8)
				break;
		i++;
		if (i >= pets.GetSize())
			i = 0;
		g_ShlGlobals->m_2c8 = pets[order[i]];
	}
	g_CursorSprite->PlayFoleySound((EFoleySound)15, (EFlavor)-1);
	XTRect<int, long> rect;
	rect = g_ShlGlobals->m_2c8->GetDrawRect();
	if (type == PhotoAll)
		for (i = 0; i < pets.GetSize(); i++)
			rect.Union(pets[i]->GetDrawRect());
	GetPhotoRectAndList(g_ShlGlobals->m_2c8->GetControlSprite(), rect, sprites);
	if (s_PhotoHandle) {
		GlobalFree(s_PhotoHandle);
		s_PhotoHandle = 0;
	}
	XDrawPort::OpenScreenDrawPort();
	s_PhotoHandle = g_Stage->DrawPicture(sprites, rect, g_ShlGlobals->m_photoHasBackground);
	XDrawPort::CloseScreenDrawPort();
	g_DlgGlobals->m_dialogs = 0;
	PushEventToAllPetz((EventName)48, g_EmptySprite, g_CursorSprite, 0);
	if (!s_PhotoHandle) {
		DoPhotoError((ErrorType)30, MB_ICONHAND, 0);
		return;
	}
	bool isSaved = false;
	if (g_ShlGlobals->m_autoSavePhotos && !(g_ShlGlobals && !g_ShlGlobals->m_30)) {
		char name[256];
		if (GetUniquePhotoName(name)) {
			SavePhoto(name, s_PhotoHandle);
			if (s_PhotoHandle) {
				GlobalFree(s_PhotoHandle);
				s_PhotoHandle = 0;
			}
			isSaved = true;
		} else {
			bool isOpen = g_DlgGlobals->m_28;
		g_DlgGlobals->m_28 = true;
		WarnErr::WarningMessageNumber((ErrorType)33, g_DlgGlobals->m_maxAutoSavePhotos + 1, 0x158c, 0x1589, MB_ICONINFORMATION, true);
		g_DlgGlobals->m_28 = isOpen;
		}
	}
	if (!isSaved) {
		if (g_DlgGlobals->m_28) {
		BringWindowToTop(g_DlgGlobals->m_24);
		InvalidateDlgItem(g_DlgGlobals->m_24, 1110, TRUE);
	} else
		g_DlgGlobals->m_24 = CreateDialogParam(g_ShlGlobals->m_instance, MAKEINTRESOURCE(135), g_ShlGlobals->m_window, (DLGPROC)PhotoDlgProc, pets.m_size);
	}
}

BOOL IEDialogBoxParam(HINSTANCE instance, int id, HWND owner, DLGPROC proc, LPARAM param)
{
	g_DlgGlobals->m_dialogs++;
	int result = DialogBoxParam(instance, MAKEINTRESOURCE(id), owner, proc, param);
	if (result == -1) {
		char text[256];
		int other;
		if (LoadString(instance, id, text, sizeof(text)) && sscanf(text, "%d", &other) == 1) {
			g_DlgGlobals->m_dialogs++;
			result = DialogBoxParam(instance, MAKEINTRESOURCE(other), owner, proc, param);
		}
	}
	return result;
}

static char s_DogzIIProductID[21] = "";
static char s_CatzIIProductID[21] = "";

// guessed: both files are read by the same lines
inline void ReadProductID(const char *name, char *to)
{
	FILE *file = Petzfopen(name, "rt", false);
	if (file) {
		char id[256];
		fread(id, 1, 20, file);
		if (!ferror(file)) {
			id[20] = 0;
			id[strcspn(id, "@\n\0")] = 0;
			strcpy(to, id);
		}
		fclose(file);
	}
}

// what lParam says: 1 there is no page behind this one, 2 none before it, 4 the title is that of the trial, 8 it is the last
BOOL CALLBACK IntroDialogProc(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam)
{
	char text[256], line[256];
	BOOL isNumber;
	PAINTSTRUCT paint;
	RECT rect;

	switch (message) {
	case WM_INITDIALOG: {
		SetCursor(LoadCursor(0, IDC_ARROW));
		GetWindowRect(dialog, &rect);
		OffsetRect(&rect, -rect.left, -rect.top);
		OffsetRect(&rect, (g_ShlGlobals->m_place.GetWidth() - rect.right) / 2, (g_ShlGlobals->m_place.GetHeight() - rect.bottom) / 2);
		MoveWindow(dialog, rect.left, rect.top, rect.right - rect.left, rect.bottom - rect.top, FALSE);
		if (lParam & 4) {
			int title;
			if (g_ShlGlobals->m_runMode)
				title = 1051;
			else
				title = 1052;
			LoadString(g_DlgGlobals->m_intro, title, text, sizeof(text));
			SetWindowText(dialog, text);
		}
		if (lParam & 2)
			EnableWindow(GetDlgItem(dialog, 10000), FALSE);
		if (s_DisableExit)
			EnableWindow(GetDlgItem(dialog, 10002), FALSE);
		if (s_SwapExitForDoneString) {
			char exit[32], done[32];
			LoadString(g_DlgGlobals->m_intro, 1001, exit, sizeof(exit));
			LoadString(g_DlgGlobals->m_intro, 1002, done, sizeof(done));
			if (GetDlgItemText(dialog, 10002, text, sizeof(text)) && strcmp(text, exit) == 0)
				SetDlgItemText(dialog, 10002, done);
		}
		if (lParam & 8) {
			if (strlen(s_DogzIIProductID) == 0) {
				LoadString(g_DlgGlobals->m_intro, 1053, s_DogzIIProductID, sizeof(s_DogzIIProductID));
				strcpy(s_CatzIIProductID, s_DogzIIProductID);
				if (g_ShlGlobals->m_runMode != 0)
					ReadProductID("\\Adoption Kit\\Dogz\\Product.ID", s_DogzIIProductID);
				if (g_ShlGlobals->m_runMode != 1)
					ReadProductID("\\Adoption Kit\\Catz\\Product.ID", s_CatzIIProductID);
			}
			int hidden = 1502;
			int shown = 1501;
			if (g_ShlGlobals->m_runMode == 2) {
				GetDlgItemText(dialog, shown, text, sizeof(text));
				sprintf(line, text, s_DogzIIProductID, s_CatzIIProductID);
			} else {
				shown = 1502;
				hidden = 1501;
				GetDlgItemText(dialog, shown, text, sizeof(text));
				if (g_ShlGlobals->m_runMode == 1)
					sprintf(line, text, "Dogz", s_DogzIIProductID);
				else
					sprintf(line, text, "Catz", s_CatzIIProductID);
			}
			ShowWindow(GetDlgItem(dialog, hidden), SW_HIDE);
			SetDlgItemText(dialog, shown, line);
		}
		if (lParam & 1) {
			EnableWindow(GetDlgItem(dialog, 10001), FALSE);
			ChangeDefaultButton(dialog, 10002, 10001);
			return FALSE;
		}
		return TRUE;
	}
	case WM_PAINT: {
		BeginPaint(dialog, &paint);
		if (XDrawPort::theirPalette) {
			HPALETTE old = SelectPalette(paint.hdc, XDrawPort::theirPalette, FALSE);
			RealizePalette(paint.hdc);
			SelectPalette(paint.hdc, old, FALSE);
		}
		for (int item = 0, id = GetDlgItemInt(dialog, 6000, &isNumber, FALSE); isNumber && id; item++, id = GetDlgItemInt(dialog, 6000 + item, &isNumber, FALSE)) {
			HANDLE dib = GetDIBHandleForBitmapResource(g_DlgGlobals->m_intro, id, false);
			if (!dib)
				dib = GetDIBHandleForBitmapResource(g_ShlGlobals->m_instance, id, false);
			if (!dib)
				break;
			PaintDIBToDlgItemHANDLE(dib, dialog, paint.hdc, 6000 + item, 0, StretchNone);
			GlobalFree(dib);
		}
		EndPaint(dialog, &paint);
		break;
	}
	case WM_COMMAND:
		switch (LOWORD(wParam)) {
		case IDHELP:
			DoHelpThing(false);
			break;
		case IDOK:
		case IDCANCEL:
		case 10000:
		case 10001:
		case 10002:
			CleanEndDialog(dialog, wParam);
			break;
		default:
			IEDialogBoxParam(g_DlgGlobals->m_intro, wParam, dialog, (DLGPROC)IntroDialogProc, 10);
			break;
		}
		break;
	case WM_CLOSE:
		CleanEndDialog(dialog, 10001);
		break;
	}
	return FALSE;
}

int DoIntroExitDialogs(EIntroExitDialogMode mode, bool mustSwap, bool isDisabled)
{
	int result = 10001;
	int step = 0;
	int flags = 0;
	if (g_DlgGlobals && g_DlgGlobals->m_intro) {
		int ids[10];
		memset(ids, -1, sizeof(ids));
		char text[256];
		int last;
		LoadString(g_DlgGlobals->m_intro, 1004, text, sizeof(text));
		sscanf(text, "%d", &last);
		int list;
		switch (g_ShlGlobals->m_runMode) {
		case 0:
			list = 1006;
			break;
		case 1:
			list = 1005;
			break;
		case 2:
			list = 1007;
			break;
		default:
			list = 1007;
			break;
		}
		switch (mode) {
		case IntroExitSwap:
			list += 3;
		case IntroExitStart:
			list += 3;
		case IntroExitStop:
			LoadString(g_DlgGlobals->m_intro, list, text, sizeof(text));
			sscanf(text, "%d %d %d %d %d %d %d %d %d %d", &ids[0], &ids[1], &ids[2], &ids[3], &ids[4],
				&ids[5], &ids[6], &ids[7], &ids[8], &ids[9]);
			break;
		case IntroExitLast:
			flags = 4;
		case IntroExitTrial:
			ids[0] = last;
			break;
		}
		SetCursor(LoadCursor(0, IDC_ARROW));
		s_SwapExitForDoneString = mustSwap;
		s_DisableExit = isDisabled;
		LoadString(g_DlgGlobals->m_intro, 1000, text, sizeof(text));
		if (strcmp(text, "(c) 1999 The Learning Company Inc") != 0)
			return 10001;
		BeginDialog();
		for (;;) {
			int state = flags;
			if (step == 0)
				state |= 2;
			if (!FindResource(g_DlgGlobals->m_intro, MAKEINTRESOURCE(ids[step + 1]), RT_DIALOG)
					&& !LoadString(g_DlgGlobals->m_intro, ids[step + 1], text, sizeof(text)) && ids[step] != last)
				state |= 1;
			if (ids[step] == last)
				state |= 8;
			int answer = IEDialogBoxParam(g_DlgGlobals->m_intro, ids[step], g_ShlGlobals->m_window, (DLGPROC)IntroDialogProc, state);
			if (answer == -1)
				break;
			result = answer;
			if (answer == 10002)
				break;
			switch (answer) {
			case 1:
			case 2:
			case 10001:
				step++;
				break;
			case 10000:
				step--;
				break;
			}
		}
		EndDialogs();
		return result;
	}
	return 1;
}

#line 7128
HANDLE GetDIBHandleForBitmapResource(HINSTANCE instance, int id, bool mustBe)
{
	HRSRC resource = FindResource(instance, MAKEINTRESOURCE(id), RT_BITMAP);
	if (!resource) {
		if (mustBe) { sprintf(XApex::theirErrorParamString1, "%ld", id); PETZ_THROW(4); }
		else
			return 0;
	}
	HGLOBAL loaded = LoadResource(instance, resource);
	if (!loaded) {
		if (mustBe) { sprintf(XApex::theirErrorParamString1, "%ld", id); PETZ_THROW(5); }
		else
			return 0;
	}
	DWORD size = SizeofResource(instance, resource);
	HANDLE dib = GlobalAlloc(GMEM_MOVEABLE, size);
	if (!dib) { sprintf(XApex::theirErrorParamString1, "%ld", size); PETZ_THROW(1); }
	void *from = LockResource(loaded);
	if (!from) PETZ_THROW(3);
	void *to = GlobalLock(dib);
	if (!to) PETZ_THROW(3);
	memcpy(to, from, size);
	GlobalUnlock(dib);
	FreeResource(loaded);
	return dib;
}

void PaintTextToDlgItemHANDLE(HFONT font, char *text, HWND dialog, HDC dc, int id, EAlignMode align, int mode)
{
	if (font) {
		HGDIOBJ oldFont = SelectObject(dc, font);
		int oldMode = SetBkMode(dc, mode);
		SIZE size;
		GetTextExtentPoint32(dc, text, strlen(text), &size);
		RECT extent;
		extent.left = extent.top = 0;
		extent.right = size.cx;
		extent.bottom = size.cy;
		RECT rect;
		GetWindowRect(GetDlgItem(dialog, id), &rect);
		POINT origin;
		origin.x = origin.y = 0;
		ClientToScreen(dialog, &origin);
		OffsetRect(&rect, -origin.x, -origin.y);
		RECT to = rect;
		switch (align) {
		case 1:
			if (extent.right < rect.right - rect.left) {
				int room = (rect.right - rect.left - extent.right) / 2;
				to.left += room;
				to.right += room;
			}
		case 0:
			if (extent.bottom < rect.bottom - rect.top)
				to.top += (rect.bottom - rect.top - extent.bottom) / 2;
			break;
		case 2:
			if (extent.right < rect.right - rect.left)
				to.left += rect.right - rect.left - extent.right;
			if (extent.bottom < rect.bottom - rect.top)
				to.top += (rect.bottom - rect.top - extent.bottom) / 2;
			break;
		}
		TextOut(dc, to.left, to.top, text, strlen(text));
		SelectObject(dc, oldFont);
		SetBkMode(dc, oldMode);
	}
}

void DrawTextToDlgItemHANDLE(HFONT font, char *text, HWND dialog, HDC dc, int id, unsigned int format, int mode)
{
	if (font) {
		HGDIOBJ oldFont = SelectObject(dc, font);
		int oldMode = SetBkMode(dc, mode);
		RECT rect, inner;
		GetWindowRect(GetDlgItem(dialog, id), &rect);
		POINT origin;
		origin.x = origin.y = 0;
		ClientToScreen(dialog, &origin);
		OffsetRect(&rect, -origin.x, -origin.y);
		GetClientRect(GetDlgItem(dialog, id), &inner);
		DrawText(dc, text, strlen(text), &rect, format);
		SelectObject(dc, oldFont);
		SetBkMode(dc, oldMode);
	}
}

void PaintHBITMAPToDlgItemHANDLE(HBITMAP bitmap, HWND dialog, HDC dc, int id, int isFilled, EStretchType stretch)
{
	HPALETTE oldPalette = 0;
	if (bitmap) {
		BITMAP info;
		GetObject(bitmap, sizeof(info), &info);
		XTRect<int, long> whole;
		whole.Set(0, 0, (short)info.bmWidth, (short)info.bmHeight);
		RECT rect;
		GetWindowRect(GetDlgItem(dialog, id), &rect);
		POINT origin = { 0, 0 };
		ClientToScreen(dialog, &origin);
		OffsetRect(&rect, -origin.x, -origin.y);
		InflateRect(&rect, -2, -2);
		if (isFilled)
			FillRect(dc, &rect, (HBRUSH)GetStockObject(WHITE_BRUSH));
		XTRect<int, long> from = whole;
		RECT to = rect;
		int half;
		switch (stretch) {
		case StretchNone:
			if ((whole.right) < rect.right - rect.left) {
				half = (rect.right - rect.left - (whole.right)) / 2;
				to.left = rect.left + half;
				to.right = rect.right + half;
			}
			if ((whole.right) > to.right - to.left)
				from.left = ((whole.right) - (to.right - to.left)) / 2;
			if ((whole.bottom) < rect.bottom - rect.top) {
				half = (rect.bottom - rect.top - (whole.bottom)) / 2;
				to.top = rect.top + half;
				to.bottom = rect.bottom + half;
			}
			if ((whole.bottom) > to.bottom - to.top)
				from.top = ((whole.bottom) - (to.bottom - to.top)) / 2;
			break;
		case StretchInside:
			if ((rect.bottom - rect.top) * 1000 / (whole.bottom) < (rect.right - rect.left) * 1000 / (whole.right)) {
				half = ((whole.right) * (rect.bottom - rect.top) / (whole.bottom) - (rect.right - rect.left) + 1) / 2;
				to.left = rect.left - half;
				to.right = rect.right + half;
			} else {
				half = ((rect.right - rect.left) * (whole.bottom) / (whole.right) - (rect.bottom - rect.top) + 1) / 2;
				to.top = rect.top - half;
				to.bottom = rect.bottom + half;
			}
			break;
		}
		if (XDrawPort::theirPalette) {
			oldPalette = SelectPalette(dc, XDrawPort::theirPalette, FALSE);
			RealizePalette(dc);
		}
		HDC memory = CreateCompatibleDC(dc);
		HGDIOBJ old = SelectObject(memory, bitmap);
		if (stretch != StretchNone)
			StretchBlt(dc, to.left, to.top, to.right - to.left, to.bottom - to.top, memory, 0, 0, from.right - from.left, from.bottom - from.top, SRCCOPY);
		else
			BitBlt(dc, to.left, to.top, to.right - to.left, to.bottom - to.top, memory, from.left, from.top, SRCCOPY);
		SelectObject(memory, old);
		DeleteDC(memory);
		if (oldPalette)
			SelectPalette(dc, oldPalette, FALSE);
	}
}

void PaintDIBToDlgItemHANDLE(HANDLE dib, HWND dialog, HDC dc, int id, int isFilled, EStretchType stretch)
{
	HPALETTE oldPalette = 0;
	if (dib) {
		BITMAPINFOHEADER info;
		DibInfo(dib, &info);
		XTRect<int, long> whole;
		whole.Set(0, 0, (short)info.biWidth, (short)info.biHeight);
		RECT rect;
		GetWindowRect(GetDlgItem(dialog, id), &rect);
		POINT origin = { 0, 0 };
		ClientToScreen(dialog, &origin);
		OffsetRect(&rect, -origin.x, -origin.y);
		InflateRect(&rect, -2, -2);
		if (isFilled)
			FillRect(dc, &rect, (HBRUSH)GetStockObject(WHITE_BRUSH));
		XTRect<int, long> from = whole;
		RECT to = rect;
		int half;
		switch (stretch) {
		case StretchNone:
			if ((whole.right) < rect.right - rect.left) {
				half = (rect.right - rect.left - (whole.right)) / 2;
				to.left = rect.left + half;
				to.right = rect.right + half;
			}
			if ((whole.right) > to.right - to.left)
				from.left = ((whole.right) - (to.right - to.left)) / 2;
			if ((whole.bottom) < rect.bottom - rect.top) {
				half = (rect.bottom - rect.top - (whole.bottom)) / 2;
				to.top = rect.top + half;
				to.bottom = rect.bottom + half;
			}
			if ((whole.bottom) > to.bottom - to.top)
				from.top = ((whole.bottom) - (to.bottom - to.top)) / 2;
			break;
		case StretchInside:
			if ((rect.bottom - rect.top) * 1000 / (whole.bottom) < (rect.right - rect.left) * 1000 / (whole.right)) {
				half = ((whole.right) * (rect.bottom - rect.top) / (whole.bottom) - (rect.right - rect.left) + 1) / 2;
				to.left = rect.left - half;
				to.right = rect.right + half;
			} else {
				half = ((rect.right - rect.left) * (whole.bottom) / (whole.right) - (rect.bottom - rect.top) + 1) / 2;
				to.top = rect.top - half;
				to.bottom = rect.bottom + half;
			}
			break;
		}
		if (XDrawPort::theirPalette) {
			oldPalette = SelectPalette(dc, XDrawPort::theirPalette, FALSE);
			RealizePalette(dc);
		}
		HDC memory = CreateCompatibleDC(dc);
		HBITMAP bitmap = BitmapFromDib(dib, XDrawPort::theirPalette);
		HGDIOBJ old = SelectObject(memory, bitmap);
		if (stretch != StretchNone)
			StretchBlt(dc, to.left, to.top, to.right - to.left, to.bottom - to.top, memory, 0, 0, from.right - from.left, from.bottom - from.top, SRCCOPY);
		else
			BitBlt(dc, to.left, to.top, to.right - to.left, to.bottom - to.top, memory, from.left, from.top, SRCCOPY);
		SelectObject(memory, old);
		DeleteObject(bitmap);
		DeleteDC(memory);
		if (oldPalette)
			SelectPalette(dc, oldPalette, FALSE);
	}
}

void PaintDIBToDlgItem(char *name, HWND dialog, HDC dc, int id, int border, EStretchType stretch)
{
	HANDLE dib = OpenDIB(name);
	if (dib) {
		PaintDIBToDlgItemHANDLE(dib, dialog, dc, id, border, stretch);
		GlobalFree(dib);
	}
}

void PreparePopupMenu(HMENU menu, unsigned int id, bool isAll)
{
	bool isOn = true;
	pfvector<AlpoSprite *, const char *> pets(4);
	int old = GetMenuItemCount(menu);
	int count = PetzMatch(eMatchAll).ScreenList(g_Oberon.m_sprites, pets, false);
	int height = GetSystemMetrics(SM_CYMENU) + 1;
	if (GetSystemMetrics(SM_CYMENUCHECK) == 13)
		height -= 3;
	int rows = (g_ShlGlobals->m_288.bottom - g_ShlGlobals->m_288.top) / height;
	char format[50];
	GetPetzString(0x1b59, format, sizeof(format));
	int place = 0;
	unsigned int flags = 0;
	for (int i = 0; i < PetzInfo::s_AdoptedPetLoadInfo.GetSize(); i++) {
		if (!isAll) {
			if (PetzInfo::s_AdoptedPetPetzInfo[i]->GetIsDependent())
				isOn = false;
			else {
				isOn = true;
				for (int j = 0; j < count; j++) {
					if (pets[j] && pets[j]->m_loadInfo.m_id == PetzInfo::s_AdoptedPetLoadInfo[i].m_id) {
						isOn = false;
						break;
					}
				}
			}
		}
		char text[256];
		sprintf(text, format, PetzInfo::s_AdoptedPetLoadInfo[i].m_file, PetzInfo::GetBreedText(i));
		if (place < old) {
#line 7573
			if (!ModifyMenu(menu, id + place, flags | (isOn ? 0 : MF_GRAYED | MF_DISABLED), id + place, text)) { sprintf(XApex::theirErrorParamString1, "%ld", GetLastError()); PETZ_THROW(34); }

			if (!SetMenuItemBitmaps(menu, id + place, MF_BYCOMMAND, PetzIcons::s_Self.GetIcon(PetzInfo::s_AdoptedPetLoadInfo[i]), 0)) { sprintf(XApex::theirErrorParamString1, "%ld", GetLastError()); PETZ_THROW(34); }
		} else {
#line 7581
			if (!AppendMenu(menu, flags | (isOn ? 0 : MF_GRAYED | MF_DISABLED), id + place, text)) { sprintf(XApex::theirErrorParamString1, "%ld", GetLastError()); PETZ_THROW(34); }

			if (!SetMenuItemBitmaps(menu, id + place, MF_BYCOMMAND, PetzIcons::s_Self.GetIcon(PetzInfo::s_AdoptedPetLoadInfo[i]), 0)) { sprintf(XApex::theirErrorParamString1, "%ld", GetLastError()); PETZ_THROW(34); }
		}
		place++;
		flags = place % rows ? 0 : MF_MENUBARBREAK;
	}
	for (; place < old; place++)
		RemoveMenu(menu, id + place, MF_BYCOMMAND);
}

void PreparePopupMenuOnStage(HMENU menu, unsigned int id)
{
	pfvector<PetSprite *, const char *> pets(4);
	pfvector<MouseSprite *, const char *> mice(5);
	int old = GetMenuItemCount(menu);
	int count = GetAlpoList(pets, PetzMatch(eMatchAll), 2);
	char format[50];
	char text[256];
	GetPetzString(0x1b59, format, sizeof(format));
	int place = 0;
	int i;
	for (i = 0; i < count; i++) {
		if (!pets[i]->AmIHostChar()) {
			int j;
			for (j = 0; j < PetzInfo::s_AdoptedPetLoadInfo.GetSize(); j++) {
				if (pets[i] && pets[i]->m_loadInfo.m_id == PetzInfo::s_AdoptedPetLoadInfo[j].m_id) {
					s_RestorePetUniqueID[i] = pets[i]->m_loadInfo.m_id;
					break;
				}
			}
			sprintf(text, format, PetzInfo::s_AdoptedPetLoadInfo[j].m_file, PetzInfo::GetBreedText(j));
			if (place < old) {
#line 7638
				if (!ModifyMenu(menu, id + i, 0, id + i, text)) { sprintf(XApex::theirErrorParamString1, "%ld", GetLastError()); PETZ_THROW(34); }

				if (!SetMenuItemBitmaps(menu, id + i, MF_BYCOMMAND, PetzIcons::s_Self.GetIcon(PetzInfo::s_AdoptedPetLoadInfo[j]), 0)) { sprintf(XApex::theirErrorParamString1, "%ld", GetLastError()); PETZ_THROW(34); }
			} else {
#line 7645
				if (!AppendMenu(menu, 0, id + i, text)) { sprintf(XApex::theirErrorParamString1, "%ld", GetLastError()); PETZ_THROW(34); }

				if (!SetMenuItemBitmaps(menu, id + i, MF_BYCOMMAND, PetzIcons::s_Self.GetIcon(PetzInfo::s_AdoptedPetLoadInfo[j]), 0)) { sprintf(XApex::theirErrorParamString1, "%ld", GetLastError()); PETZ_THROW(34); }
			}
			place++;
		}
	}
	for (int k = place; k < old; k++)
		RemoveMenu(menu, id + k, MF_BYCOMMAND);
	count = GetAlpoList(mice, MiceMatch(eMatchAll), 0);
	int shown = count;
	int m;
	for (m = 0; m < count; m++)
		if (!mice[m]->m_isCockroach)
			shown--;
	if (shown > 0) {
		strcpy(text, shown == 1 ? "Mouse" : "Both Mice");
#line 7667
		if (!AppendMenu(menu, 0, id + place, text)) { sprintf(XApex::theirErrorParamString1, "%ld", GetLastError()); PETZ_THROW(34); }

		if (!SetMenuItemBitmaps(menu, id + place, MF_BYCOMMAND, PetzIcons::s_Self.m_8, PetzIcons::s_Self.m_8)) { sprintf(XApex::theirErrorParamString1, "%ld", GetLastError()); PETZ_THROW(34); }
	}
	for (m = 0; m < count; m++)
		if (mice[m]->m_isCockroach)
			s_RestorePetUniqueID[i++] = mice[m]->m_loadInfo.m_id;
	s_NumPetsPossible = i;
}

void ChangeDefaultButton(HWND dialog, unsigned int id, unsigned int old)
{
	SendDlgItemMessage(dialog, old, BM_SETSTYLE, BS_PUSHBUTTON, TRUE);
	SendMessage(dialog, DM_SETDEFID, id, 0);
	SendDlgItemMessage(dialog, id, BM_SETSTYLE, BS_DEFPUSHBUTTON, TRUE);
	SetFocus(GetDlgItem(dialog, id));
}
