// The program itself: start, loop, messages of the main window, menus, and the end.
// Names of functions true, those of locals, parameters and fields guessed.
#include "PetzCommon.h"
#include <shellapi.h>
#include "XStruct.h"
#include "Sprites.h"
#include "Affinity.h"
#include "ShlGlobals.h"
#include "SSvGlobals.h"
#include "DlgGlobals.h"
#include "CDataFile.h"
#include "CMouseTrap.h"
#include "CustomDictionary.h"
#include "DirSpyTask.h"
#include "Import.h"
#include "Oberon.h"
#include "Area_ScreenSaver.h"
#include "PetModule.h"
#include "PetzIcons.h"
#include "PetzInfo.h"
#include "PetzMatch.h"
#include "Sprite_Adpt.h"
#include "Sprite_Case.h"
#include "Sprite_CClo.h"
#include "Sprite_PCan.h"
#include "Sprite_Pict.h"
#include "Sprite_TClo.h"
#include "VoiceRec.h"
#include "WarnErr.h"
#include "WinMenu.h"
#include "XCursor.h"
#include "XStage.h"
#include "PetzApp.h"

// Wintrfce.cpp; the class as there
class AdoptFonts {
public:
	HFONT m_text;		// 0x0
	HFONT m_pledge;		// 0x4
	bool m_8;
	bool m_isLarge;		// 0x9
};
extern AdoptFonts *g_AdoptFonts;
enum EPhotoType;
enum EIntroExitDialogMode { IntroExitStart = 0, IntroExitStop = 1, IntroExitSwap = 2, IntroExitTrial = 3, IntroExitLast = 4 };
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

LRESULT CALLBACK WndProc(HWND window, UINT message, WPARAM wParam, LPARAM lParam);

#define PETZ_CLASS_NAME "Petz 4 Shell Window Class by PF.Magic"
#define PETZ_TIMER 0x3eb
// what the program's own messages carry to be known
#define PETZ_MESSAGE 0x84a50000
#define WM_USER_DEADTHREAD 0x85e	// name by the text that is printed
#define WM_USER_DIRCHANGE 0x85f		// name by the function that handles it
#define WM_USER_BRING2FRONT 0x860	// the same

PetzApp g_PetzApp;
static HANDLE g_Petz4RunningSemaphore = 0;

// True name. What its parameter is called and that it takes the type so is guessed.
template <class To, class From> inline To DownCast(const From &from)
{
	return (To)from;
}

// True name, and that it is made from an XTRect and from a RECT. Guessed: the constructor from four numbers, shown by
// the call of Set for WM_SIZE in DoWndProc.
template <class T, class S> struct CXTRect : public XTRect<T, S> {
	CXTRect(T l, T t, T r, T b) { Set(l, t, r, b); }
	CXTRect(const RECT &r) { Set(r.left, r.top, r.right, r.bottom); }
};

// Guessed name, as in Oberon.cpp: the place without the bar of Windows may have changed.
inline void GetWorkArea(CShlGlobals &globals)
{
	RECT place;
	SystemParametersInfo(SPI_GETWORKAREA, 0, &place, 0);
	globals.m_place = CXTRect<int, long>(place);
}

// Guessed: GetClientRectGlobal stands in place in PrepareDrawFrame, so most of it costs it only a call.
inline void GetIconicRect(HWND window, RECT *rect)
{
	WINDOWPLACEMENT place;
	place.length = sizeof(place);
	GetWindowPlacement(window, &place);
	*rect = place.rcNormalPosition;
	OffsetRect(rect, GetSystemMetrics(SM_CXFRAME) + GetSystemMetrics(SM_CXBORDER), GetSystemMetrics(SM_CYFRAME) + GetSystemMetrics(SM_CYMENU) + GetSystemMetrics(SM_CYBORDER) + GetSystemMetrics(SM_CYCAPTION));
	rect->right += -(GetSystemMetrics(SM_CXFRAME) + GetSystemMetrics(SM_CXBORDER)) * 2;
	rect->bottom += -(GetSystemMetrics(SM_CYFRAME) + GetSystemMetrics(SM_CYBORDER)) * 2;
}

// Guessed name: no whole game, as m_30 is 0.
inline bool IsTrial() { return g_ShlGlobals && !g_ShlGlobals->m_30; }

int WINAPI WinMain(HINSTANCE instance, HINSTANCE, char *commandLine, int show)
{
	int result = 0;
	if (g_PetzApp.CheckPrevVersionsOfPetz(commandLine))
		return 0;
	if (g_PetzApp.IsACopyOfPetz4AlreadyRunning())
		return 0;
	try {
		if (g_PetzApp.Init(instance, commandLine, show))
			result = g_PetzApp.Run();
	}
	catch (ErrorType error) {
		g_PetzApp.m_error = error;
	}
	catch (...) {
		XApex::ClearError();
		g_PetzApp.m_error = eNoError;
	}
	g_PetzApp.Cleanup();
	return result;
}

void PetzApp::SetWantToQuit()
{
	m_wantToQuit = true;
	PostQuitMessage(0);
}

LRESULT CALLBACK WndProc(HWND window, UINT message, WPARAM wParam, LPARAM lParam)
{
	try {
		return g_PetzApp.DoWndProc(window, message, wParam, lParam);
	}
	catch (ErrorType error) {
		g_PetzApp.m_error = error;
		g_PetzApp.SetWantToQuit();
		dprintf("#### CAUGHT error %d in WndProc, attempting quit", error);
	}
	return 0;
}

PetzApp::PetzApp() : m_state(0), m_drawing(false), m_wantToQuit(false), m_error(eNoError), m_thread(0), m_petModule(0), m_leftButton(false), m_rightButton(false), m_leftDouble(false), m_rightDouble(false), m_fileMenu(0), m_playMenu(0), m_petzMenu(0), m_voiceMenu(0), m_colorMenu(0), m_spayMenu(0), m_copyMenu(0), m_returnMenu(0), m_renameMenu(0), m_profileMenu(0), m_window(0), m_accelerators(0), m_isInIntro(false)
{
}

PetzApp::~PetzApp()
{
	VoiceRec::Destroy();
	SafeDelete(WinMenu::s_Self);
	SafeDelete(g_SSvGlobals);
	SafeDelete(g_ShlGlobals);
	SafeDelete(g_DlgGlobals);
}

bool PetzApp::Init(HINSTANCE instance, char *commandLine, int show)
{
	if (!instance)
		return false;
	m_thread = GetCurrentThreadId();
	NewGlobals(instance);
	if (g_ShlGlobals->m_screenDepth < 8)
#line 178
		PETZ_THROW(0x23)
	ECMDLine command = ParseCommandLine(commandLine);
	RegisterWindowClass();
	CheckAppFileName();
	CheckLanguageLockout();
	XDrawPort::CreatePalette();
	if (g_SSvGlobals->m_10)
		g_ShlGlobals->m_6dd = true;
	CreateSplashScreen();
	ZapRegistry();
	g_ShlGlobals->BeginInitGasGuage();
	g_ShlGlobals->m_menu = LoadMenu(instance, MAKEINTRESOURCE(120));
	WinMenu::s_Self = new WinMenu(instance);
	g_ShlGlobals->LoadGlobals();
	g_SSvGlobals->LoadGlobals();
	g_DlgGlobals->LoadGlobals();
	m_state = 1;
	if (!XSystem::CheckACMAvail())
		return false;
	if (g_ShlGlobals->m_startFullscreen && command == eCMDLine_none)
		command = eCMDLine_fullscreen;
	m_accelerators = LoadAccelerators(instance, MAKEINTRESOURCE(125));
	CreateMainWindow();
	InitMenus();
	HWND window = g_ShlGlobals->m_window;
	VoiceRec::s_Self = new VoiceRec(window);
	VoiceRec::s_Self->OpenEngine();
	if (!VoiceRec::s_Self->ConnectToEngine(true)) {
		if (!g_Dictionary.ConstructDictionary()) {
			EnableMenuItem(m_voiceMenu, 0x4e48, MF_GRAYED);
			EnableMenuItem(m_voiceMenu, 0x4e49, MF_ENABLED);
			EnableMenuItem(m_voiceMenu, 0x4e4a, MF_ENABLED);
			EnableMenuItem(m_voiceMenu, 0x4e4b, MF_GRAYED);
			if (PetzInfo::s_AdoptedPetLoadInfo.GetSize() > 0)
				VoiceRec::s_Self->DefinePetNameVocabulary();
		}
		else
			VoiceRec::s_Self->DisconnectFromEngine();
	}
	XDrawPort::OpenScreenDrawPort();
	InitGlobalPetzData();
	m_petModule = new PetModule;
	m_petModule->InitPetModule();
	XDrawPort::CloseScreenDrawPort();
	DirSpyTask::CreateAllThreads();
	if (g_ShlGlobals->m_mouseTrap)
		g_ShlGlobals->m_mouseTrap->Init(0);
	g_ShlGlobals->EndInitGasGuage();
	if (!g_SSvGlobals->m_10)
		DestroySplashScreen();
	if (g_ShlGlobals->m_shellMode == 3) {
		Area_Transitory::RedrawAllWindowsNow(0);
		XDrawPort::OpenScreenDrawPort();
		g_Stage->FillStage((EShlMode)3);
		XDrawPort::CloseScreenDrawPort();
	}
	Area::s_WMWinPosNoUpdate = true;
	if (command != eCMDLine_screenSaver && (g_ShlGlobals->m_firstTimeRun || g_ShlGlobals->m_runMode != g_ShlGlobals->m_lastRunMode)) {
		ShowWindow(g_ShlGlobals->m_soundWindow, SW_MINIMIZE);
		m_isInIntro = true;
		DoIntroExitDialogs(IntroExitStop, !IsTrial(), false);
		m_isInIntro = false;
	}
	GetSerialNumber();
	SetInitArea(command);
	if (g_ShlGlobals->m_window == g_ShlGlobals->m_soundWindow) {
		ShowWindow(g_ShlGlobals->m_soundWindow, show);
		UpdateWindow(g_ShlGlobals->m_soundWindow);
		BringWindowToTop(g_ShlGlobals->m_soundWindow);
	}
	g_ShlGlobals->m_dialogs = 0;
	g_DlgGlobals->m_dialogs = 0;
	ShowWindow(g_ShlGlobals->m_window, SW_RESTORE);
	Area::s_WMWinPosNoUpdate = false;
	g_Oberon.m_0004->ShowMyWindow();
	m_state = 2;
	g_ShlGlobals->m_2c = true;
	PetzInfo::FixUpVersionIIPetz(false);
	return true;
}

void PetzApp::Cleanup()
{
	m_wantToQuit = true;
	if (XApex::theirError != m_error && XApex::theirError)
		m_error = XApex::theirError;
	dprintf("Cleanup: CurError() == %ld", m_error);
	if (g_ShlGlobals && IsWindow(g_ShlGlobals->m_soundWindow))
		KillTimer(g_ShlGlobals->m_soundWindow, PETZ_TIMER);
	if (DirSpyTask::g_MonitorDogDir)
		DirSpyTask::g_MonitorDogDir->Lock();
	if (DirSpyTask::g_MonitorCatDir)
		DirSpyTask::g_MonitorCatDir->Lock();
	if (DirSpyTask::g_MonitorToyDir)
		DirSpyTask::g_MonitorToyDir->Lock();
	if (DirSpyTask::g_MonitorCltDir)
		DirSpyTask::g_MonitorCltDir->Lock();
	if (DirSpyTask::g_MonitorPetDir)
		DirSpyTask::g_MonitorPetDir->Lock();
	if (DirSpyTask::g_MonitorAreaDir)
		DirSpyTask::g_MonitorAreaDir->Lock();
	if (DirSpyTask::s_AllThreadsShouldDie)
		SetEvent(DirSpyTask::s_AllThreadsShouldDie);
	DestroySplashScreen();
	DWORD end = GetTickCount() + 250;
	while (m_drawing && end > GetTickCount())
		dprintf("##### Waiting for re-enterant call to DoWM_TIMER to finish up");
	if (g_SSvGlobals && !m_drawing && !g_SSvGlobals->m_10) {
		if (m_state == 2) {
			if (g_ShlGlobals) {
				g_ShlGlobals->SaveGlobals();
				PetzInfo::SaveAdoptedPets();
				DontSavePetsInPetSpriteDestructor();
			}
			g_SSvGlobals->SaveGlobals();
		}
		if (g_DlgGlobals && m_state >= 1)
			g_DlgGlobals->SaveGlobals();
	}
	if (g_ShlGlobals)
		g_ShlGlobals->m_2d = true;
	SafeDelete(m_petModule);
	DeleteGlobalPetzData();
	PetzIcons::s_Self.Kill();
	PetzText::s_Self.Kill();
	if (XLibraryList::s_DLLsToFree.GetSize() > 0)
		XLibraryList::s_FreeDLLs();
	if (VoiceRec::s_Self)
		VoiceRec::s_Self->CloseEngine();
	if (m_error) {
		if (g_ShlGlobals->m_soundWindow)
			ShowWindow(g_ShlGlobals->m_soundWindow, SW_HIDE);
		InvalidateRect(0, 0, TRUE);
		WarnErr::CantRunMessage();
	}
	if (g_ShlGlobals) {
		if (g_ShlGlobals->m_soundWindow)
			ShowWindow(g_ShlGlobals->m_soundWindow, SW_HIDE);
		if (g_ShlGlobals->m_4bc) {
			DestroyIcon((HICON)g_ShlGlobals->m_4bc);
			g_ShlGlobals->m_4bc = 0;
		}
		if (g_ShlGlobals->m_menu) {
			DestroyMenu(g_ShlGlobals->m_menu);
			g_ShlGlobals->m_menu = 0;
		}
		if (g_ShlGlobals->m_soundWindow) {
			DestroyWindow(g_ShlGlobals->m_soundWindow);
			g_ShlGlobals->m_soundWindow = 0;
		}
	}
	if (m_window) {
		DestroyWindow(m_window);
		m_window = 0;
		if (g_ShlGlobals && g_ShlGlobals->m_instance)
			UnregisterClass(PETZ_CLASS_NAME, g_ShlGlobals->m_instance);
	}
	cprintf(0, "Tha... tha... tha... that's all, folks!");
}

int PetzApp::Run()
{
	MSG message;
	SetTimer(g_ShlGlobals->m_soundWindow, PETZ_TIMER, 30, 0);
	while (GetMessage(&message, 0, 0, 0)) {
		if (g_DlgGlobals->m_24 && IsDialogMessage(g_DlgGlobals->m_24, &message))
			continue;
		if (!TranslateAccelerator(g_ShlGlobals->m_soundWindow, m_accelerators, &message)) {
			TranslateMessage(&message);
			DispatchMessage(&message);
		}
	}
	return message.wParam;
}

void PetzApp::DoDrawFrame()
{
	if (!m_drawing) {
		try {
			PrepareDrawFrame(true);
			m_drawing = true;
			XDrawPort::OpenScreenDrawPort();
			m_petModule->DoDrawFrame();
			XDrawPort::CloseScreenDrawPort();
			m_drawing = false;
		}
		catch (ErrorType) {
			m_drawing = false;
			throw;
		}
	}
}

void PetzApp::HandleShlRequests()
{
	CommandList commands = m_commands;
	m_commands.SetNull();
	for (int i = 0; i < commands.GetSize(); i++) {
		switch (commands[i].GetKind()) {
		case 0:
			DoHelpThing(false);
			break;
		case 1:
			GoToWeb(0x1eac);
			break;
		case 2:
			GoToWeb(0x1ead);
			break;
		case 3:
			GoToWeb(0x1eae);
			break;
		case 4:
			g_Adpt->RunAdoptCertificate();
			break;
		case 5:
			HandleShlRequest_Photo();
			break;
		case 6:
			WarnErr::EngineErrorMessage();
			break;
		case 7:
			WarnErr::EngineWarningWithShutoff(0);
			break;
		case 8:
		case 9:
			HandleTrackPopupMenu(commands[i]);
			break;
		case 10:
			DoBirthDialog(commands[i].GetId());
			break;
		case 11:
			DoOnHisOwnPetDialog(commands[i].GetId());
			break;
		case 12:
			DoLoadPictureDialog(DownCast<Sprite_Pict *>(commands[i].GetSprite()));
			break;
		}
	}
}

void PetzApp::PrepareDrawFrame(bool isNew)
{
	if (isNew) {
		for (int i = 9; i > 0; i--) {
			g_ShlGlobals->m_2da[i] = g_ShlGlobals->m_2da[i - 1];
			g_ShlGlobals->m_2d0[i] = g_ShlGlobals->m_2d0[i - 1];
			g_ShlGlobals->m_2ee[i] = g_ShlGlobals->m_2ee[i - 1];
			g_ShlGlobals->m_2e4[i] = g_ShlGlobals->m_2e4[i - 1];
			g_ShlGlobals->m_mouse[i] = g_ShlGlobals->m_mouse[i - 1];
		}
	}
	if ((g_ShlGlobals->m_28 || g_ShlGlobals->m_shellMode == 5) && !g_ShlGlobals->m_dialogs && !g_ShlGlobals->m_4dc) {
		g_ShlGlobals->m_2da[0] = m_leftButton;
		g_ShlGlobals->m_2d0[0] = m_rightButton;
		g_ShlGlobals->m_2ee[0] = m_leftDouble;
		g_ShlGlobals->m_2e4[0] = m_rightDouble;
	}
	else {
		g_ShlGlobals->m_2da[0] = false;
		g_ShlGlobals->m_2d0[0] = false;
		g_ShlGlobals->m_2ee[0] = false;
		g_ShlGlobals->m_2e4[0] = false;
	}
	if (isNew) {
		m_leftDouble = false;
		m_rightDouble = false;
	}
	POINT mouse;
	GetCursorPos(&mouse);
	HWND window = g_ShlGlobals->m_window;
	RECT rect = { 0, 0, 0, 0 };
	GetClientRectGlobal(window, &rect, false);
	g_ShlGlobals->m_mouse[0].x = mouse.x - g_ShlGlobals->m_2bc.x - rect.left;
	g_ShlGlobals->m_mouse[0].y = mouse.y - g_ShlGlobals->m_2bc.y - rect.top;
}

// Guessed: in DoWndProc the second Unlock is called, the first is not.
inline void UnlockAll()
{
	if (DirSpyTask::g_MonitorDogDir)
		DirSpyTask::g_MonitorDogDir->Unlock(false);
	if (DirSpyTask::g_MonitorCatDir)
		DirSpyTask::g_MonitorCatDir->Unlock(false);
}

long PetzApp::DoWndProc(HWND window, UINT message, UINT wParam, long lParam)
{
	long result = 0;
	if (!g_ShlGlobals)
		return TheDefWindowProc(window, message, wParam, lParam);
	if (!m_wantToQuit && g_Oberon.HandleWindozMessage(window, message, wParam, lParam, result))
		return result;
	switch (message) {
	case WM_MENUSELECT:
	case WM_MEASUREITEM:
	case WM_DRAWITEM:
	case WM_SYSCOLORCHANGE:
		if (WinMenu::s_Self)
			return WinMenu::s_Self->DoHandleEvents(window, message, wParam, lParam);
		return 0;
	case WM_KILLFOCUS:
		if (wParam && (HWND)wParam == WinMenu::s_Self->m_window)
			SetFocus(window);
		break;
	case WM_CREATE:
		DoWM_CREATE(window);
		break;
	case WM_TIMER:
		if (window == g_ShlGlobals->m_soundWindow && IsWindowVisible(g_ShlGlobals->m_window) && wParam == PETZ_TIMER) {
			DoWM_TIMER();
			return 0;
		}
		break;
	case WM_COMMAND:
		if (DoWM_COMMAND(window, LOWORD(wParam), lParam))
			return 0;
		break;
	case WM_ACTIVATEAPP:
		DoWM_ACTIVATEAPP(wParam);
		return 0;
	case WM_PAINT:
		if (DoWM_PAINT(window))
			return 0;
		break;
	case WM_ERASEBKGND:
		if (DoWM_ERASEBKGND(window, (HDC)wParam))
			return 0;
		break;
	case WM_DISPLAYCHANGE:
		DoWM_DISPLAYCHANGE(lParam);
		break;
	case WM_SIZE:
		DoWM_SIZE(window, wParam, LOWORD(lParam), HIWORD(lParam));
		break;
	case WM_MOVE:
		DoWM_MOVE(window);
		break;
	case WM_CLOSE:
		if (DoWM_CLOSE(window))
			return 0;
		break;
	case WM_DESTROY:
		DoWM_DESTROY(window);
		return 0;
	case WM_SETTINGCHANGE:
		if (wParam == SPI_SETWORKAREA) {
			cprintf(4, "Got WM_SETTINGCHANGE - wParam was SPI_SETWORKAREA");
			GetWorkArea(*g_ShlGlobals);
		}
		break;
	case WM_QUERYNEWPALETTE:
		DoWM_QUERYNEWPALETTE();
		return 1;
	case WM_PALETTECHANGED:
		DoWM_PALETTECHANGED(window, wParam);
		break;
	case WM_USER_DIRCHANGE:
		if (wParam != PETZ_MESSAGE)
			break;
		DirSpyTask::Handle_WM_USER_DIRCHANGE(lParam);
		return 0;
	case WM_USER_DEADTHREAD:
		cprintf(4, "Got WM_USER_DEADTHREAD");
		return 0;
	case WM_USER_BRING2FRONT:
		if (wParam != PETZ_MESSAGE)
			break;
		DoWM_USER_BRING2FRONT();
		return 0;
	case 0x861:
		if (wParam != PETZ_MESSAGE)
			break;
		UnlockAll();
		return 0;
	case 0x862:
		if (wParam != PETZ_MESSAGE)
			break;
		switch (lParam) {
		case 3:
			g_DlgGlobals->m_16a = false;
			WarnErr::WarningMessageWithShutoff((ErrorType)0x44, 0x1588, 0x15b2, &g_DlgGlobals->m_warnNoBreed, 0, 0, 0, 0);
			return 0;
		case 2:
			g_DlgGlobals->m_169 = false;
			WarnErr::WarningMessageWithShutoff((ErrorType)0x45, 0x1588, 0x15b2, &g_DlgGlobals->m_174, 0, 0, 0, 0);
			return 0;
		case 1:
			g_DlgGlobals->m_168 = false;
			if (XApex::lastClearedError == 0x34)
				XApex::lastClearedError = eNoError;
			else
				WarnErr::WarningMessageWithShutoff((ErrorType)0x2f, 0x159c, 0x159d, &g_DlgGlobals->m_warnMonitor, 0, 0, 0, 0);
			return 0;
		}
		break;
	case 0x863:
		if (wParam != PETZ_MESSAGE)
			break;
		return 0;
	case 0x864:
		if (wParam != PETZ_MESSAGE)
			break;
		DoBirthDialog(lParam);
		return 0;
	case 0x865:
		if (wParam != PETZ_MESSAGE)
			break;
		DoOnHisOwnPetDialog(lParam);
		return 0;
	case WM_RBUTTONDBLCLK:
		DoWM_RBUTTONDBLCLK(window);
		return 0;
	case WM_LBUTTONDBLCLK:
		DoWM_LBUTTONDBLCLK(window);
		return 0;
	case WM_LBUTTONDOWN:
		DoWM_LBUTTONDOWN(window);
		return 0;
	case WM_LBUTTONUP:
		DoWM_LBUTTONUP(window);
		return 0;
	case WM_RBUTTONDOWN:
		DoWM_RBUTTONDOWN(window);
		return 0;
	case WM_RBUTTONUP:
		DoWM_RBUTTONUP(window);
		return 0;
	case WM_KEYDOWN:
		DoWM_KEYDOWN(window, wParam, lParam);
		return 0;
	case WM_KEYUP:
		DoWM_KEYUP(window, wParam);
		return 0;
	case WM_INITMENUPOPUP:
		try {
			if (DoWM_INITMENUPOPUP((HMENU)wParam, LOWORD(lParam)))
				return 0;
		}
		catch (ErrorType) {
			XApex::ClearError();
		}
		break;
	}
	return TheDefWindowProc(window, message, wParam, lParam);
}

long PetzApp::TheDefWindowProc(HWND window, UINT message, UINT wParam, long lParam)
{
	return DefWindowProc(window, message, wParam, lParam);
}

void PetzApp::DoWM_TIMER()
{
	if (g_ShlGlobals->m_29) {
		g_Oberon.RunTransitions();
		return;
	}
	if (m_wantToQuit)
		return;
	if (g_DlgGlobals->m_dialogs) {
		if (g_DlgGlobals->m_dialogs > 0) {
			cprintf(4, "Skipping WM_TIMER: m_SkipTimerMsg = %d", g_DlgGlobals->m_dialogs);
			g_DlgGlobals->m_dialogs--;
		}
		return;
	}
	if (m_drawing)
		return;
	if (g_DlgGlobals->m_29) {
		if (!g_DlgGlobals->m_28)
			DoPhotoDialog((EPhotoType)g_DlgGlobals->m_38);
		if (!g_ShlGlobals->m_cameraMovieMode)
			g_DlgGlobals->m_29 = false;
	}
	DoDrawFrame();
	for (int i = 0; i < m_timerClients.GetSize(); i++)
		m_timerClients[i]->DoTimer();
	if (m_commands.GetSize() > 0)
		HandleShlRequests();
	if (g_ShlGlobals && g_ShlGlobals->m_hyperMode) {
		MSG message;
		if (!PeekMessage(&message, 0, 0, 0, PM_NOREMOVE))
			PostMessage(g_ShlGlobals->m_soundWindow, WM_TIMER, PETZ_TIMER, 0);
	}
}

void PetzApp::DoWM_CREATE(HWND)
{
	g_DlgGlobals->m_dialogs = 0;
}

void PetzApp::DoWM_USER_BRING2FRONT()
{
	if (IsIconic(g_ShlGlobals->m_window))
		ShowWindow(g_ShlGlobals->m_window, SW_RESTORE);
	else
		SetForegroundWindow(g_ShlGlobals->m_window);
}

void PetzApp::DoWM_QUERYNEWPALETTE()
{
	dprintf("&&&&&&&&&&\t\tQUERRIENG NEW PALETTE");
	HDC dc = GetDC(g_ShlGlobals->m_window);
	SelectPalette(dc, XDrawPort::theirPalette, FALSE);
	RealizePalette(dc);
	ReleaseDC(g_ShlGlobals->m_window, dc);
}

void PetzApp::DoWM_PALETTECHANGED(HWND, UINT wParam)
{
	g_ShlGlobals->m_6dd = m_thread == GetWindowThreadProcessId((HWND)wParam, 0);
	if (g_Stage)
		g_Stage->m_0011 = true;
}

void PetzApp::DoWM_ACTIVATEAPP(UINT isActive)
{
	if (g_ShlGlobals->m_mouseTrap) {
		if (isActive == 1)
			g_ShlGlobals->m_mouseTrap->On();
		else
			g_ShlGlobals->m_mouseTrap->Off();
	}
	g_ShlGlobals->m_28 = isActive != 0;
	if (g_ShlGlobals->m_382)
		XSound::XSoundMuteAll(!g_ShlGlobals->m_28);
	if (g_ShlGlobals->m_28 && XCursor::theirCursor)
		XCursor::theirCursor->JumpCutToCursor((CursorType)0, false);
	if (isActive) {
		if (g_DlgGlobals->m_168) {
			g_DlgGlobals->m_168 = false;
			WarnErr::WarningMessageWithShutoff((ErrorType)0x2f, 0x159c, 0x159d, &g_DlgGlobals->m_warnMonitor, 0, 0, 0, 0);
		}
		if (g_DlgGlobals->m_169) {
			g_DlgGlobals->m_169 = false;
			WarnErr::WarningMessageWithShutoff((ErrorType)0x45, 0x1588, 0x15b2, &g_DlgGlobals->m_174, 0, 0, 0, 0);
		}
		if (g_DlgGlobals->m_16a) {
			g_DlgGlobals->m_16a = false;
			WarnErr::WarningMessageWithShutoff((ErrorType)0x44, 0x1588, 0x15b2, &g_DlgGlobals->m_warnNoBreed, 0, 0, 0, 0);
		}
	}
}

bool PetzApp::DoWM_INITMENUPOPUP(HMENU menu, UINT)
{
	UINT state = g_Oberon.m_0004->GetPetzMenuEnabled() ? MF_ENABLED : MF_GRAYED;
	if (menu == m_playMenu) {
		EnableMenuItem(m_playMenu, 0x4e2e, state);
		EnableMenuItem(m_playMenu, 0x4e4d, g_Oberon.IsHere("Toy Closet") ? MF_ENABLED : MF_GRAYED);
		EnableMenuItem(m_playMenu, 0x4e4e, g_Oberon.IsHere("Clothes Closet") ? MF_ENABLED : MF_GRAYED);
		EnableMenuItem(m_playMenu, 0x4e2d, g_Oberon.IsHere("Toy Closet") ? MF_ENABLED : MF_GRAYED);
		return true;
	}
	if (menu == m_petzMenu) {
		EnableMenuItem(m_petzMenu, 5, state | MF_BYPOSITION);
		EnableMenuItem(m_petzMenu, 0x4e43, g_Oberon.IsHere("Adoption Center") ? MF_ENABLED : MF_GRAYED);
		EnableMenuItem(m_petzMenu, 0x4e45, g_ShlGlobals->m_runMode != 1 ? state : MF_GRAYED);
		EnableMenuItem(m_petzMenu, 0x4e44, g_ShlGlobals->m_runMode != 0 ? state : MF_GRAYED);
		EnableMenuItem(m_petzMenu, 0x4e46, state);
		return true;
	}
	if (menu == m_colorMenu) {
		PreparePopupMenuOnStage(m_colorMenu, 0x6784);
		return true;
	}
	if (menu == m_profileMenu) {
		PreparePopupMenu(m_profileMenu, 0x6d60, true);
		return true;
	}
	if (menu == m_renameMenu) {
		PreparePopupMenu(m_renameMenu, 0x55f0, false);
		return true;
	}
	if (menu == m_returnMenu) {
		PreparePopupMenu(m_returnMenu, 0x5bcc, false);
		return true;
	}
	if (menu == m_copyMenu) {
		PreparePopupMenu(m_copyMenu, 0x61a8, false);
		return true;
	}
	if (menu == m_spayMenu) {
		PreparePopupMenu(m_spayMenu, 0x733c, false);
		return true;
	}
	return false;
}

bool PetzApp::DoWM_COMMAND(HWND, int id, long lParam)
{
	if (id >= 0x6784 && id < 0x6b6c) {
		DoRestorePetColor(id - 0x6784);
		return true;
	}
	if (id >= 0x6d60 && id < 0x7148) {
		DoPetProfileDialog(id - 0x6d60);
		return true;
	}
	if (id >= 0x55f0 && id < 0x59d8) {
		DoRenamePetDialog(id - 0x55f0);
		return true;
	}
	if (id >= 0x5bcc && id < 0x5fb4) {
		DoReturnPetDialog(id - 0x5bcc);
		return true;
	}
	if (id >= 0x61a8 && id < 0x6590) {
		DoCopyPetDialog(id - 0x61a8);
		return true;
	}
	if (id >= 0x733c && id < 0x7724) {
		DoSpayPetDialog(id - 0x733c);
		return true;
	}
	if (id >= 0x2b5c && id <= 0x36af) {
		WinMenu::s_Self->SetAreaByMenuText(id);
		return true;
	}
	if (id >= 100 && id < 114) {
		g_ShlGlobals->m_paintCan->SetColor(id - 100);
		g_ShlGlobals->m_paintCan = 0;
		return true;
	}
	switch (id) {
	case 999:
		VoiceRec::s_Self->VRecDoDispatch(lParam);
		break;
	case 0x2af8:
		g_Oberon.SetHere("Adoption Center");
		break;
	case 0x2af9:
		g_Oberon.SetHere("Clothes Closet");
		break;
	case 0x2afa:
		g_Oberon.SetHere("Toy Closet");
		break;
	case 0x2afb:
		g_Oberon.SetHere("Editor");
		break;
	case 0x2b01:
		g_Oberon.SetHere("Beach");
		break;
	case 0x2b02:
		g_Oberon.SetHere("Back Yard");
		break;
	case 0x2b03:
		g_Oberon.SetHere("Kitchen");
		break;
	case 0x2b04:
		g_Oberon.SetHere("Family Room");
		break;
	case 0x2b05:
		g_Oberon.SetHere("Wild West");
		break;
	case 0x2b06:
		g_Oberon.SetHere("Arabia");
		break;
	case 0x2b07:
		g_Oberon.SetHere("South Seas Island");
		break;
	case 0x2b08:
		g_Oberon.SetHere("Snow Scene");
		break;
	case 0x2b0a:
		g_Oberon.SetHere("Playpen");
		break;
	case 0x2b0b:
		g_Oberon.SetHere("Fullscreen");
		break;
	case 0x2b09:
		g_Oberon.SetHere("Gypsy Circus");
		break;
	case 0x4e21:
		Area_ScreenSaver::DoIDM_FILE_ACTIVATESSV();
		break;
	case 0x2b0d:
	case 0x4e23:
		PostMessage(g_ShlGlobals->m_window, WM_CLOSE, 0, 0);
		break;
	case 0x4e2a:
		DoGeneralDialog();
		break;
	case 0x4e2c:
		Area_ScreenSaver::DoIDM_OPTIONS_SCREENSAVER();
		break;
	case 0x4e2d:
		g_Case->DestroyAllToys();
		break;
	case 0x4e2e:
		g_Case->CleanUpPlaypen(true);
		break;
	case 0x4e4d:
		g_TClo->NukeToyz();
		break;
	case 0x4e4e:
		g_CClo->NukeClot();
		break;
	case 0x4e42:
		DoTravelDiaryDialog();
		break;
	case 0x4e43:
		if (g_ShlGlobals->m_shellMode == 0)
			g_DlgGlobals->m_60 = true;
		break;
	case 0x4e44:
		if (ImportAnyPetz(eImportDogz1, false))
			VoiceRec::s_Self->DefinePetNameVocabulary();
		break;
	case 0x4e45:
		if (ImportAnyPetz(eImportCatz1, false))
			VoiceRec::s_Self->DefinePetNameVocabulary();
		break;
	case 0x4e46: {
		if (DirSpyTask::g_MonitorPetDir)
			DirSpyTask::g_MonitorPetDir->Lock();
		int count = ImportAnyPetz(eImportPetz2, false);
		if (count > 0) {
			HWND dialog = DoImportPetzIIWaitDialog(count);
			DirSpyTask::g_MonitorPetDir->UpdateAdoptedPets("\\Adopted Petz");
			g_DlgGlobals->m_168 = false;
			if (DirSpyTask::g_MonitorPetDir)
				DirSpyTask::g_MonitorPetDir->Unlock(true);
			MSG message;
			PeekMessage(&message, g_ShlGlobals->m_window, 0x862, 0x862, PM_REMOVE);
			XCursor::theirCursor->JumpCutToCursor((CursorType)0, true);
			DestroyWindow(dialog);
		}
		else if (DirSpyTask::g_MonitorPetDir)
			DirSpyTask::g_MonitorPetDir->Unlock(false);
		break;
	}
	case 0x4e47: {
		if (DirSpyTask::g_MonitorPetDir)
			DirSpyTask::g_MonitorPetDir->Lock();
		int count = ImportAnyPetz(eImportPetz3, false);
		if (count > 0) {
			HWND dialog = DoImportPetzIIWaitDialog(count);
			DirSpyTask::g_MonitorPetDir->UpdateAdoptedPets("\\Adopted Petz");
			g_DlgGlobals->m_168 = false;
			if (DirSpyTask::g_MonitorPetDir)
				DirSpyTask::g_MonitorPetDir->Unlock(true);
			MSG message;
			PeekMessage(&message, g_ShlGlobals->m_window, 0x862, 0x862, PM_REMOVE);
			XCursor::theirCursor->JumpCutToCursor((CursorType)0, true);
			DestroyWindow(dialog);
		}
		else if (DirSpyTask::g_MonitorPetDir)
			DirSpyTask::g_MonitorPetDir->Unlock(false);
		break;
	}
	case 0x2b0e:
	case 0x4e4c:
		DoIDM_WEB_PUBLISHER();
		break;
	case 0x4e4f:
		DoIDM_WEB_FUNPACK();
		break;
	case 0x4e34:
		DoHelpThing(false);
		break;
	case 0x4e35:
		DoIntroExitDialogs(IntroExitTrial, true, false);
		break;
	case 0x4e36:
		DoIntroExitDialogs(IntroExitSwap, true, false);
		break;
	case 0x4e38:
		DoAboutDialog();
		break;
	case 0x4e39:
		DoAboutAreaDialog();
		break;
	case 0x4e48:
		if (!VoiceRec::s_Self->ConnectToEngine(true)) {
			EnableMenuItem(m_voiceMenu, 0x4e48, MF_GRAYED);
			EnableMenuItem(m_voiceMenu, 0x4e49, MF_ENABLED);
			EnableMenuItem(m_voiceMenu, 0x4e4a, MF_ENABLED);
			EnableMenuItem(m_voiceMenu, 0x4e4b, MF_GRAYED);
			if (PetzInfo::s_AdoptedPetLoadInfo.GetSize() > 0)
				VoiceRec::s_Self->DefinePetNameVocabulary();
		}
		break;
	case 0x4e49:
		if (!VoiceRec::s_Self->DisconnectFromEngine()) {
			EnableMenuItem(m_voiceMenu, 0x4e48, MF_ENABLED);
			EnableMenuItem(m_voiceMenu, 0x4e49, MF_GRAYED);
			EnableMenuItem(m_voiceMenu, 0x4e4a, MF_GRAYED);
			EnableMenuItem(m_voiceMenu, 0x4e4b, MF_GRAYED);
		}
		break;
	case 0x4e4a:
		if (!VoiceRec::s_Self->TurnMicOn()) {
			EnableMenuItem(m_voiceMenu, 0x4e4a, MF_GRAYED);
			EnableMenuItem(m_voiceMenu, 0x4e4b, MF_ENABLED);
		}
		break;
	case 0x4e4b:
		if (!VoiceRec::s_Self->TurnMicOff()) {
			EnableMenuItem(m_voiceMenu, 0x4e4a, MF_ENABLED);
			EnableMenuItem(m_voiceMenu, 0x4e4b, MF_GRAYED);
		}
		break;
	case 0x4e5f:
		DoVoiceRec(0x4e5f);
		break;
	case 0x4e61:
		DoVoiceRec(0x4e61);
		break;
	case 0x4e62:
		DoVoiceRec(0x4e62);
		break;
	case 0x4e63:
		DoVoiceRecPracticeDialog();
		break;
	case 0x2b0c:
	case 0x4e50:
		GoToWeb(0x1eaf);
		break;
	default:
		return false;
	}
	return true;
}

void PetzApp::DoVoiceRec(int id)
{
	char path[MAX_PATH], program[MAX_PATH];
	DWORD size = sizeof(path);
	HKEY key = 0;
	LONG failed = RegOpenKeyEx(HKEY_LOCAL_MACHINE, "Software\\IBM\\VoiceType\\Engine\\Directories", 0, KEY_READ, &key);
	if (failed == ERROR_SUCCESS)
		failed = RegQueryValueEx(key, "Bin", 0, 0, (BYTE *)path, &size);
	if (failed != ERROR_SUCCESS) {
		WarnErr::WarningMessage((ErrorType)0x4b, 0x15b9, 0x15a4, WARNERR_DEFAULT_STYLE, true);
		return;
	}
	const char *parameters = 0, *directory = path;
	switch (id) {
	case 0x4e5f:
		sprintf(program, "%s\\smart.exe", path);
		break;
	case 0x4e61:
		sprintf(program, "rundll32.exe");
		parameters = "shell32.dll,Control_RunDLL setnote.cpl,@0,2";
		directory = 0;
		break;
	case 0x4e62:
		sprintf(program, "%s\\enroll.exe", path);
		break;
	}
	ShellExecute(g_ShlGlobals->m_window, "open", program, parameters, directory, SW_SHOWNORMAL);
	Sleep(100);
}

void PetzApp::DoIDM_WEB_PUBLISHER()
{
	char path[0x208], text[MAX_PATH];
	GetPetzString(0x1e78, path, sizeof(path));
	GetPetzString(0x1e79, text, sizeof(text));
	HWND window = FindWindow(0, text);
	if (window) {
		SetForegroundWindow(window);
		return;
	}
	strcpy(path, g_ShlGlobals->m_rootPath);
	GetPetzString(0x1eb3, text, sizeof(text));
	strcat(path, text);
	int result = (int)ShellExecute(g_ShlGlobals->m_window, "open", path, 0, g_ShlGlobals->m_rootPath, SW_SHOWNORMAL);
	if (result <= 32) {
		int error = 11;
		switch (result) {
		case SE_ERR_OOM:
			error = 1;
			strcpy(text, "an unknown number of");
			break;
		case SE_ERR_FNF:
		case SE_ERR_PNF:
			error = 6;
			break;
		case SE_ERR_ACCESSDENIED:
		case SE_ERR_SHARE:
		case SE_ERR_ASSOCINCOMPLETE:
		case SE_ERR_DDETIMEOUT:
		case SE_ERR_DDEFAIL:
		case SE_ERR_DDEBUSY:
		case SE_ERR_NOASSOC:
		case SE_ERR_DLLNOTFOUND:
		default:
			itoa(result, text, 10);
		}
		WarnErr::WarningMessageString((ErrorType)error, text, 0x15a9, 0x15aa, WARNERR_DEFAULT_STYLE, true);
	}
}

void PetzApp::DoIDM_WEB_FUNPACK()
{
	char path[0x208], text[0x208];
	HKEY key = 0;
	LONG failed = RegCreateKeyEx(HKEY_LOCAL_MACHINE, "\\SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\App Paths\\Petz 4 Fun Pack", 0, 0, 0, KEY_ALL_ACCESS, 0, &key, 0);
	if (failed == ERROR_SUCCESS) {
		DWORD size = sizeof(path);
		failed = RegQueryValueEx(key, "", 0, 0, (BYTE *)path, &size);
		RegCloseKey(key);
		key = 0;
	}
	if (failed != ERROR_SUCCESS) {
		WarnErr::WarningMessage((ErrorType)0x3e, 0x15af, 0x15b0, WARNERR_DEFAULT_STYLE, true);
		return;
	}
	strcpy(text, path);
	RemoveFilename(text);
	int result = (int)ShellExecute(g_ShlGlobals->m_window, "open", path, 0, text, SW_SHOWNORMAL);
	if (result <= 32) {
		int error = 11;
		switch (result) {
		case SE_ERR_OOM:
			error = 1;
			strcpy(text, "an unknown number of");
			break;
		case SE_ERR_FNF:
		case SE_ERR_PNF:
			error = 6;
			break;
		case SE_ERR_ACCESSDENIED:
		case SE_ERR_SHARE:
		case SE_ERR_ASSOCINCOMPLETE:
		case SE_ERR_DDETIMEOUT:
		case SE_ERR_DDEFAIL:
		case SE_ERR_DDEBUSY:
		case SE_ERR_NOASSOC:
		case SE_ERR_DLLNOTFOUND:
		default:
			itoa(result, text, 10);
		}
		WarnErr::WarningMessageString((ErrorType)error, text, 0x15af, 0x15b0, WARNERR_DEFAULT_STYLE, true);
	}
}

bool PetzApp::DoWM_PAINT(HWND window)
{
	if (g_Stage && !m_wantToQuit) {
		PAINTSTRUCT paint;
		BeginPaint(window, &paint);
		XTRect<int, long> rect;
		rect = paint.rcPaint;
		rect.Offset(-g_ShlGlobals->m_2bc.x, -g_ShlGlobals->m_2bc.y);
		g_Stage->SetDirty(rect, false);
		EndPaint(window, &paint);
		return true;
	}
	return false;
}

bool PetzApp::DoWM_ERASEBKGND(HWND window, HDC dc)
{
	if (window == m_window) {
		RECT rect;
		GetClientRect(window, &rect);
		FillRect(dc, &rect, (HBRUSH)GetStockObject(BLACK_BRUSH));
		return true;
	}
	if (m_state == 2)
		return true;
	return false;
}

void PetzApp::DoWM_DISPLAYCHANGE(long size)
{
	g_ShlGlobals->m_288.right = g_ShlGlobals->m_288.left + LOWORD(size);
	g_ShlGlobals->m_288.bottom = g_ShlGlobals->m_288.bottom + HIWORD(size);
	GetWorkArea(*g_ShlGlobals);
	g_Stage->RedoStage();
	if (g_AdoptFonts)
		g_AdoptFonts->m_8 = true;
	WinMenu::s_Self->BuildGotoMenu();
	if (g_ShlGlobals && g_ShlGlobals->m_2c)
		g_Oberon.m_0004->AdjustNormalOrigin();
}

bool PetzApp::DoWM_CLOSE(HWND window)
{
	bool isTravel = ((unsigned int)g_Oberon.m_0004->m_loadInfo.m_flags >> 5) & 1;	// as in Wintrfce.cpp
	if (isTravel)
		return true;
	if (window == g_ShlGlobals->m_soundWindow) {
		ShowWindow(window, SW_HIDE);
		UpdateWindow(window);
		SetWantToQuit();
		DestroyWindow(window);
		return true;
	}
	return false;
}

void PetzApp::DoWM_DESTROY(HWND window)
{
	if (g_ShlGlobals && window == g_ShlGlobals->m_soundWindow) {
		if (g_ShlGlobals->m_4bc) {
			DestroyIcon((HICON)g_ShlGlobals->m_4bc);
			g_ShlGlobals->m_4bc = 0;
		}
		if (g_ShlGlobals->m_menu) {
			DestroyMenu(g_ShlGlobals->m_menu);
			g_ShlGlobals->m_menu = 0;
		}
		if (g_ShlGlobals->m_soundWindow)
			g_ShlGlobals->m_soundWindow = 0;
	}
	PostQuitMessage(0);
}

void PetzApp::DoWM_SIZE(HWND window, UINT type, int width, int height)
{
	if (g_ShlGlobals->m_2d)
		return;
	if (g_ShlGlobals->m_window == window && width > 0 && height > 0) {
		g_ShlGlobals->SetShlRect(CXTRect<int, long>(0, 0, width, height));
	}
	g_ShlGlobals->m_29 = type == SIZE_MINIMIZED;
	XSound::XSoundPauseAll(g_ShlGlobals->m_29);
	if (!g_ShlGlobals->m_29 && g_ShlGlobals->m_window == window && m_state == 2)
		g_Oberon.FixSpritesOffscreen();
}

void PetzApp::DoWM_MOVE(HWND)
{
}

void PetzApp::DoWM_LBUTTONDBLCLK(HWND)
{
	if (!g_ShlGlobals->m_dialogs && !g_ShlGlobals->m_4dc) {
		m_leftDouble = true;
		m_leftButton = false;
	}
}

void PetzApp::DoWM_RBUTTONDBLCLK(HWND)
{
	if (!g_ShlGlobals->m_dialogs && !g_ShlGlobals->m_4dc) {
		m_rightDouble = true;
		m_rightButton = false;
	}
}

void PetzApp::DoWM_LBUTTONDOWN(HWND window)
{
	if (!g_ShlGlobals->m_dialogs && !g_ShlGlobals->m_4dc) {
		if (m_leftButton) {
			cprintf(0x100, "... never got WM_LBUTTONUP message");
			m_leftButton = false;
			DoDrawFrame();
		}
		m_leftButton = true;
		SetCapture(window);
	}
}

void PetzApp::DoWM_RBUTTONDOWN(HWND window)
{
	if (!g_ShlGlobals->m_dialogs && !g_ShlGlobals->m_4dc) {
		if (m_rightButton) {
			cprintf(0x100, "... never got WM_RBUTTONUP message");
			m_rightButton = false;
			DoDrawFrame();
		}
		m_rightButton = true;
		SetCapture(window);
	}
}

void PetzApp::DoWM_LBUTTONUP(HWND)
{
	if (!g_ShlGlobals->m_dialogs && !g_ShlGlobals->m_4dc) {
		m_leftButton = false;
		if (!m_rightButton)
			ReleaseCapture();
	}
}

void PetzApp::DoWM_RBUTTONUP(HWND)
{
	if (!g_ShlGlobals->m_dialogs && !g_ShlGlobals->m_4dc) {
		m_rightButton = false;
		if (!m_leftButton)
			ReleaseCapture();
	}
}

void PetzApp::DoWM_KEYDOWN(HWND window, UINT key, long)
{
	if (key == VK_SPACE && g_ShlGlobals->m_shellMode != 5 && g_DlgGlobals && !g_DlgGlobals->m_30) {
		if (g_DlgGlobals->m_28 && window == GetForegroundWindow() && g_DlgGlobals->m_24) {
			SetForegroundWindow(g_DlgGlobals->m_24);
			DWORD button = SendMessage(g_DlgGlobals->m_24, DM_GETDEFID, 0, 0);
			if (HIWORD(button) == DC_HASDEFID)
				PostMessage(g_DlgGlobals->m_24, WM_COMMAND, LOWORD(button), 0);
		}
		else
			g_DlgGlobals->m_29 = true;
	}
}

void PetzApp::DoWM_KEYUP(HWND, UINT key)
{
	if (key == VK_SPACE)
		g_DlgGlobals->m_29 = false;
}

void PetzApp::GetClientRectGlobal(HWND window, RECT *rect, int isNormal) const
{
	POINT corner = { 0, 0 };
	if (isNormal && IsIconic(window)) {
		GetIconicRect(window, rect);
	}
	else {
		ClientToScreen(window, &corner);
		GetClientRect(window, rect);
		OffsetRect(rect, corner.x, corner.y);
	}
}

// Somebody has double-clicked a pet of Catz 1: that game is started in our place.
bool PetzApp::CheckPrevVersionsOfPetz(char *commandLine) const
{
	char file[0x200], path[0x200];
	int length = strlen(commandLine);
	if (length >= 2 && commandLine[0] == '"' && commandLine[length - 1] == '"') {
		strcpy(file, commandLine + 1);
		file[length - 2] = 0;
		char *end = strrchr(file, '.');
		if (end && strlen(end) == 4 && !_stricmp(end, ".CAT")) {
			dprintf("launched a .CAT file");
			GetPrivateProfileString("Catz", "Cat1", "", path, sizeof(path), file);
			if (path[0]) {
				strcpy(path, file);
				end = strrchr(path, '\\');
				if (end) {
					*end = 0;
					strcat(end, "\\catz.exe ");
					strcat(end, file);
					WinExec(path, SW_SHOW);
					return true;
				}
			}
		}
	}
	return false;
}

bool PetzApp::IsACopyOfPetz4AlreadyRunning() const
{
	HWND window;
	for (int i = 0; i < 50; i++) {
		g_Petz4RunningSemaphore = CreateSemaphore(0, 1, 0x7fff, "PFM_Petz4_RunningSemaphore");
		if (!GetLastError())
			return false;
		CloseHandle(g_Petz4RunningSemaphore);
		g_Petz4RunningSemaphore = 0;
		window = FindWindow(PETZ_CLASS_NAME, 0);
		if (window)
			break;
		Sleep(100);
	}
	cprintf(1, "hello there");
	cprintf(1, "####&&&&##### IsACopyOfPetz4AlreadyRunning detected running petz, we will not run");
	if (window)
		PostMessage(window, WM_USER_BRING2FRONT, PETZ_MESSAGE, 0);
	return true;
}

void PetzApp::DontSavePetsInPetSpriteDestructor() const
{
	pfvector<AlpoSprite *, const char *> pets;
	PetzMatch(eMatchAll).ScreenList(g_Oberon.m_sprites, pets, false);
	for (int i = 0; i < pets.GetSize(); i++)
		pets[i]->m_loadInfo.m_flags = pets[i]->m_loadInfo.m_flags | 0x200;
}

void PetzApp::GoToWeb(int id)
{
	if (g_DlgGlobals->m_confirmWebLaunch && !GetWebConfirmationDialog())
		return;
	char path[MAX_PATH], name[MAX_PATH];
	GetPetzString(id, name, sizeof(name));
	strcpy(path, g_ShlGlobals->m_rootPath);
	strcat(path, name);
	int result = (int)ShellExecute(g_ShlGlobals->m_window, "open", path, 0, 0, SW_SHOWNORMAL);
	if (result <= 32) {
		int error;
		switch (result) {
		case SE_ERR_ASSOCINCOMPLETE:
		case SE_ERR_NOASSOC:
			error = 0x15;
			break;
		case SE_ERR_OOM:
			error = 0x16;
			break;
		case SE_ERR_FNF:
		case SE_ERR_PNF:
			error = 0x17;
			break;
		default:
			error = 0x18;
			break;
		}
		if (error == 0x17)
			WarnErr::WarningMessageString((ErrorType)error, path, 0x1582, 0x1581, WARNERR_DEFAULT_STYLE, true);
		else
			WarnErr::WarningMessage((ErrorType)error, 0x1582, 0x1581, WARNERR_DEFAULT_STYLE, true);
	}
}

void PetzApp::HandleShlRequest_Photo()
{
	if (g_DlgGlobals && !g_DlgGlobals->m_30) {
		if (g_DlgGlobals->m_24 && g_DlgGlobals->m_28 && g_ShlGlobals->m_window == GetForegroundWindow()) {
			SetForegroundWindow(g_DlgGlobals->m_24);
			DWORD button = SendMessage(g_DlgGlobals->m_24, DM_GETDEFID, 0, 0);
			if (HIWORD(button) == DC_HASDEFID)
				PostMessage(g_DlgGlobals->m_24, WM_COMMAND, LOWORD(button), 0);
		}
		else
			g_DlgGlobals->m_29 = true;
	}
}

void PetzApp::HandleTrackPopupMenu(const ShellRequest &request)
{
	g_ShlGlobals->m_4dc = true;
	if (request.GetKind() == 8)
		TrackPopupMenu(GetSubMenu(request.GetMenu(), 0), 0, g_ShlGlobals->m_48c.x + g_ShlGlobals->m_2bc.x, g_ShlGlobals->m_48c.y + g_ShlGlobals->m_2bc.y, 0, g_ShlGlobals->m_window, 0);
	else if (g_ShlGlobals->m_494 && g_ShlGlobals->m_shellMode != 5)
		WinMenu::s_Self->PFTrackPopupMenu((HMENU)request.m_4, 0, g_ShlGlobals->m_48c.x + g_ShlGlobals->m_2bc.x, g_ShlGlobals->m_48c.y + g_ShlGlobals->m_2bc.y, 0, g_ShlGlobals->m_window, 0);
	else
		TrackPopupMenu((HMENU)request.m_4, 0, g_ShlGlobals->m_48c.x + g_ShlGlobals->m_2bc.x, g_ShlGlobals->m_48c.y + g_ShlGlobals->m_2bc.y, 0, g_ShlGlobals->m_window, 0);
	g_ShlGlobals->m_48c.x = 0;
	g_ShlGlobals->m_48c.y = 0;
	g_ShlGlobals->m_494 = false;
}

void PetzApp::CheckLanguageLockout() const
{
}

void PetzApp::CheckAppFileName() const
{
	char name[MAX_PATH];
	GetFilename(name, g_ShlGlobals->m_programName);
	if (_stricmp(name, "Petz 4.exe"))
#line 2200
		{ SafeStringCopy(XApex::theirErrorParamString1, g_ShlGlobals->m_programName, 0x3ff); PETZ_THROW(0x35) }
}

PetzApp::ECMDLine PetzApp::ParseCommandLine(char *commandLine) const
{
	dprintf("Command Line is %s", strlen(commandLine) ? commandLine : "Empty");
	if (commandLine[0] == '/' || commandLine[0] == '-') {
		int letter = tolower(commandLine[1]);
		if (letter == 's') {
			if (strlen(commandLine) > 3 && !strchr(commandLine, ' ')) {
				g_SSvGlobals->m_10 = true;
				g_SSvGlobals->m_0a = strncmp("/sp", commandLine, 3) == 0;
				g_SSvGlobals->m_saver = (HWND)atol(commandLine + 3);
				return eCMDLine_screenSaver;
			}
		}
		else if (letter == 'k') {
			if (g_ShlGlobals)
				g_ShlGlobals->m_2e = true;
		}
		else if (letter == 'f')
			return eCMDLine_fullscreen;
		else if (letter == 'a')
			return eCMDLine_fullscreen;
	}
	return eCMDLine_none;
}

// with Ctrl and Shift held at the start
bool PetzApp::ZapRegistry() const
{
	if (GetAsyncKeyState(VK_CONTROL) & 0x8000 && GetAsyncKeyState(VK_SHIFT) & 0x8000) {
		char text[0x100], caption[0x100];
		LoadString(g_ShlGlobals->m_instance, 0x1591, text, sizeof(text));
		LoadString(g_ShlGlobals->m_instance, 0x1592, caption, sizeof(caption));
		if (MessageBox(0, caption, text, MB_OKCANCEL | MB_ICONEXCLAMATION | MB_DEFBUTTON2 | MB_TASKMODAL) == IDOK) {
			g_DataFile.ZapKeys();
			return true;
		}
	}
	return false;
}

void PetzApp::RegisterWindowClass()
{
	g_ShlGlobals->m_4bc = (int)LoadIcon(g_ShlGlobals->m_instance, MAKEINTRESOURCE(100));
	WNDCLASS wc = { CS_DBLCLKS | CS_HREDRAW | CS_VREDRAW, WndProc, 0, 0, g_ShlGlobals->m_instance, (HICON)g_ShlGlobals->m_4bc, LoadCursor(0, IDC_ARROW), (HBRUSH)(COLOR_BTNFACE + 1), 0, PETZ_CLASS_NAME };
	RegisterClass(&wc);
	m_window = CreateWindow(PETZ_CLASS_NAME, " FOO", WS_POPUP, -100, -100, 80, 80, 0, 0, g_ShlGlobals->m_instance, 0);
}

void PetzApp::CreateMainWindow()
{
	char title[0x124] = " ", name[0x124];
	GetFilenameWOExtension(name, g_ShlGlobals->m_runMode == 1 ? "Dogz 4.exe" : g_ShlGlobals->m_runMode == 0 ? "Catz 4.exe" : "Petz 4.exe");
	g_ShlGlobals->m_soundWindow = CreateWindow(PETZ_CLASS_NAME, name, WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN, 0, 0, 375, 300, 0, g_ShlGlobals->m_menu, g_ShlGlobals->m_instance, 0);
	g_ShlGlobals->m_window = g_ShlGlobals->m_soundWindow;
	SetWindowLong(g_ShlGlobals->m_soundWindow, GWL_USERDATA, 0x3acbbca3);
	g_ShlGlobals->SetShlRect(g_ShlGlobals->m_place);
	strcat(title, name);
	SetWindowText(m_window, title);
}

void PetzApp::InitMenus()
{
	m_fileMenu = GetSubMenu(g_ShlGlobals->m_menu, 0);
	m_playMenu = GetSubMenu(g_ShlGlobals->m_menu, 1);
	m_petzMenu = GetSubMenu(g_ShlGlobals->m_menu, 2);
	m_voiceMenu = GetSubMenu(g_ShlGlobals->m_menu, 5);
	m_colorMenu = GetSubMenu(m_petzMenu, 5);
	m_spayMenu = GetSubMenu(m_petzMenu, 4);
	m_copyMenu = GetSubMenu(m_petzMenu, 3);
	m_returnMenu = GetSubMenu(m_petzMenu, 2);
	m_renameMenu = GetSubMenu(m_petzMenu, 1);
	m_profileMenu = GetSubMenu(m_petzMenu, 0);
	if (g_ShlGlobals->m_runMode != 2) {
		char format[50], text[50];
		GetPetzString(0x1c01, format, sizeof(format));
		sprintf(text, format, g_ShlGlobals->m_runMode == 1 ? "Dogz" : "Catz");
		ModifyMenu(m_petzMenu, 0x4e46, MF_BYCOMMAND | MF_STRING, 0x4e46, text);
	}
	DeleteMenu(m_voiceMenu, 0x4e48, MF_BYCOMMAND);
	DeleteMenu(m_voiceMenu, 0x4e49, MF_BYCOMMAND);
}

void PetzApp::SetInitArea(ECMDLine command) const
{
	g_ShlGlobals->m_timesRun++;
	switch (command) {
	case eCMDLine_none:
		if (PetzInfo::s_AdoptedPetLoadInfo.GetSize() == 0)
			g_Oberon.SetHere("Adoption Center");
		break;
	case eCMDLine_screenSaver:
		g_ShlGlobals->m_timesRun--;
		g_Oberon.SetHere("Screen Saver");
		break;
	case eCMDLine_fullscreen:
		g_Oberon.SetHere("Fullscreen");
		break;
	}
}

void PetzApp::CommandList::Push(const ShellRequest &request)
{
	if (m_size == 0) {
		ShellRequest &last = AppendAllocate();
		last = request;
	}
	else
		(*this)[0] = request;
}
