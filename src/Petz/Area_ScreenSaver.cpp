#include "PetzCommon.h"
#include "Traits.h"
#include "Affinity.h"
#include "Area_ScreenSaver.h"
#include "DlgGlobals.h"
#include "Oberon.h"
#include "PetzApp.h"
#include "ShlGlobals.h"
#include "Sprite_Case.h"
#include "WarnErr.h"
#include "XCursor.h"
#include "XStage.h"

// guessed names; to and from the small program PetzSSv: HIWORD of wParam says that it is meant
#define SSV_MAGIC 0x84a5
#define WM_USER_SSVACTIVATE 0x857
#define WM_USER_SSVWINDOW 0x858
#define WM_USER_SSVCREATE 0x859
#define WM_USER_SSVEND 0x85a
#define WM_USER_SSVASKSTABLE 0x85b
#define WM_USER_SSVLOADGLOBALS 0x85c

void DestroySplashScreen();

Area_ScreenSaver::Area_ScreenSaver() : m_askingPassword(false), m_passwordLibrary(0), m_verifyPassword(0),
	m_saverWindow(0), m_lastFrame(0), m_valid(false), m_startedOverFullscreen(false)
{
}

void Area_ScreenSaver::RealInitArea()
{
	strcpy(m_loadInfo.m_baseName, "Screen Saver");
	Area_Transitory::RealInitArea();
}

void Area_ScreenSaver::SetUpMyWindow()
{
	char title[0x124] = " ";
	char name[0x124];
	s_WMWinPosNoUpdate = true;
	m_valid = false;
	GetFilenameWOExtension(name, g_ShlGlobals->m_runMode == 1 ? "Dogz 4.exe" : g_ShlGlobals->m_runMode == 0 ? "Catz 4.exe" : "Petz 4.exe");
	strcat(title, name);
	m_saverWindow = CreateWindowEx(0, "Petz 4 Shell Window Class by PF.Magic", title, WS_POPUP,
		g_ShlGlobals->m_288.GetTL().x, g_ShlGlobals->m_288.GetTL().y, g_ShlGlobals->m_288.right - g_ShlGlobals->m_288.left,
		g_ShlGlobals->m_288.bottom - g_ShlGlobals->m_288.top,
		0, 0, g_ShlGlobals->m_instance, 0);
	g_SSvGlobals->m_12 = !m_startedOverFullscreen && IsIconic(g_ShlGlobals->m_window) ? true : false;
	g_ShlGlobals->m_29 = false;
	XDrawPort::CloseScreenDrawPort();
	g_ShlGlobals->m_window = m_saverWindow;
	XDrawPort::OpenScreenDrawPort();
	g_ShlGlobals->SetShlRect(g_ShlGlobals->m_288);
	g_Stage->FillStage(GetShlMode());
	SetWindowPos(g_ShlGlobals->m_window, g_ShlGlobals->m_debugScreenSaver ? HWND_NOTOPMOST : HWND_TOPMOST, 0, 0, 0, 0, SWP_NOSIZE | SWP_NOMOVE);
	ShowWindow(g_ShlGlobals->m_soundWindow, SW_HIDE);
	s_WMWinPosNoUpdate = false;
}

void Area_ScreenSaver::AdjustNormalOrigin() const
{
}

int Area_ScreenSaver::HandleWindozMessage(HWND window, unsigned int message, unsigned int wParam, long lParam, long &result)
{
	switch (message) {
	case WM_USER_SSVACTIVATE:
		if (HIWORD(wParam) == SSV_MAGIC) {
			DoWM_USER_SSVACTIVATE(window, wParam, (HWND)lParam);
			return 1;
		}
		break;
	case WM_DESTROY:
		if (window == m_saverWindow) {
			m_saverWindow = 0;
			return 1;
		}
		break;
	case WM_USER_SSVASKSTABLE:
		if (wParam == MAKELONG(0, SSV_MAGIC)) {
			cprintf(0x80, "PSSV: Got WM_USER_SSVASKSTABLE. m_Valid, m_Last, FrameCount = %s, %d, %d.", m_valid ? "T" : "F",
				m_lastFrame, g_ShlGlobals->m_360);
			result = (m_valid && m_lastFrame != g_ShlGlobals->m_360) || g_ShlGlobals->m_29;
			return 1;
		}
		break;
	case WM_USER_SSVLOADGLOBALS:
		if (wParam == MAKELONG(0, SSV_MAGIC)) {
			g_SSvGlobals->LoadGlobals();
			return 1;
		}
		break;
	}
	if (g_ShlGlobals && g_ShlGlobals->m_2b) {
		int handled = HandleScreenSaverMessage(window, message, wParam, lParam, result);
		if (handled)
			return handled;
	}
	return 0;
}

void Area_ScreenSaver::DoWM_USER_SSVACTIVATE(HWND window, unsigned int wParam, HWND saver)
{
	m_startedOverFullscreen = false;
	if (g_ShlGlobals && !g_ShlGlobals->m_2b && g_ShlGlobals->m_2c) {
		cprintf(0x80, "PSSV: WM_USER_SSVACTIVATE, wParam = %lx, lParam = %lx", wParam, saver);
		g_SSvGlobals->m_0a = LOWORD(wParam) != 0;
		g_SSvGlobals->m_saver = saver;
		HWND which = GetWindow(window, GW_HWNDPREV);
		if (which == saver && g_Oberon.m_0004 == g_Oberon.GetArea("Fullscreen"))
			m_startedOverFullscreen = true;
		cprintf(0x80, "PSSV: WM_USER_SSVACTIVATE, whichWindow = %lx, hwnd = %lx", which, window);
		g_Oberon.m_0014 = this;
	} else if (IsWindow(saver))
		PostMessage(saver, WM_USER_SSVEND, MAKELONG(0, SSV_MAGIC), 0);
}

// guessed, both
inline bool GetFlag(AlpoSprite &s, int f) { return (s.m_loadInfo.m_flags & f) != 0; }

// guessed
inline XTPoint<int> operator-(const XTPoint<int> &p) { XTPoint<int> q; q.x = -p.x; q.y = -p.y; return q; }

void Area_ScreenSaver::DoIDM_FILE_ACTIVATESSV()
{
	char path[2 * MAX_PATH];
	char name[MAX_PATH];
	GetWindowsDirectory(path, sizeof(path));
	GetPetzString(0x1eab, name, sizeof(name));
	strcat(path, name);
	int result = (int)ShellExecute(g_ShlGlobals->m_window, "open", path, "/s", 0, SW_SHOWNORMAL);
	if (result <= 32) {
		int error = 11;
		switch (result) {
		case SE_ERR_OOM:
			error = 1;
			strcpy(path, "an unknown number of");
			break;
		case SE_ERR_FNF:
		case SE_ERR_PNF:
		case SE_ERR_DLLNOTFOUND:
			error = 6;
			strcpy(path, name);
			break;
		case SE_ERR_ACCESSDENIED:
		case SE_ERR_SHARE:
		case SE_ERR_ASSOCINCOMPLETE:
		case SE_ERR_DDETIMEOUT:
		case SE_ERR_DDEFAIL:
		case SE_ERR_DDEBUSY:
		case SE_ERR_NOASSOC:
		default:
			itoa(result, path, 10);
		}
		WarnErr::WarningMessageString((ErrorType)error, path, 0x158f, 0x1590, WARNERR_DEFAULT_STYLE, true);
	}
}

void Area_ScreenSaver::DoIDM_OPTIONS_SCREENSAVER()
{
	char path[2 * MAX_PATH];
	char name[MAX_PATH];
	HKEY key = 0;
	HWND window = FindWindow("#32770", "Display Properties");
	if (window) {
		WarnErr::WarningMessage((ErrorType)0x1a, 0x1584, 0x1589, MB_ICONINFORMATION, true);
		SetForegroundWindow(window);
		return;
	}
	GetWindowsDirectory(path, sizeof(path));
	GetPetzString(0x1eab, name, sizeof(name));
	strcat(path, name);
	WritePrivateProfileString("boot", "SCRNSAVE.EXE", path, "SYSTEM.INI");
	if (RegCreateKeyEx(HKEY_CURRENT_USER, "\\Control Panel\\desktop", 0, 0, 0, KEY_ALL_ACCESS, 0, &key, 0) == ERROR_SUCCESS) {
		RegCloseKey(key);
		key = 0;
	}
	SystemParametersInfo(SPI_SETSCREENSAVEACTIVE, TRUE, 0, SPIF_UPDATEINIFILE);
	int result = (int)ShellExecute(g_ShlGlobals->m_window, "open", "rundll32.exe", "shell32.dll,Control_RunDLL desk.cpl,@0,1", 0, SW_SHOWNORMAL);
	if (result <= 32) {
		int error = 11;
		switch (result) {
		case SE_ERR_OOM:
			error = 1;
			strcpy(path, "an unknown number of");
			break;
		case SE_ERR_FNF:
		case SE_ERR_PNF:
		case SE_ERR_DLLNOTFOUND:
			error = 6;
			strcpy(path, "rundll32.exe");
			break;
		case SE_ERR_ACCESSDENIED:
		case SE_ERR_SHARE:
		case SE_ERR_ASSOCINCOMPLETE:
		case SE_ERR_DDETIMEOUT:
		case SE_ERR_DDEFAIL:
		case SE_ERR_DDEBUSY:
		case SE_ERR_NOASSOC:
		default:
			itoa(result, path, 10);
		}
		WarnErr::WarningMessageString((ErrorType)error, path, 0x158d, 0x158e, WARNERR_DEFAULT_STYLE, true);
	}
}

int Area_ScreenSaver::HandleScreenSaverMessage(HWND window, unsigned int message, unsigned int wParam, long, long &)
{
	static bool initedSSV = false;
	int handled = 0;
	POINT mouse;
	switch (message) {
	case WM_PAINT:
		if (m_askingPassword) {
			PAINTSTRUCT paint;
			BeginPaint(window, &paint);
			XTRect<int, long> rect = g_ShlGlobals->m_288;
			rect += -g_ShlGlobals->m_2bc;
			XDrawPort::OpenScreenDrawPort();
			g_Stage->CopySavePort(*XDrawPort::theirScreenDrawPort, rect);
			XDrawPort::CloseScreenDrawPort();
			EndPaint(window, &paint);
			cprintf(0x80, "Erased Background in WM_PAINT for password checking");
			handled = 1;
		}
		break;
	case WM_SYSCOMMAND:
		if (wParam == SC_SCREENSAVE)
			handled = 1;
		break;
	case WM_MOUSEMOVE:
		GetCursorPos(&mouse);
		if (abs(m_mouse.x - mouse.x) >= 2 || abs(m_mouse.y - mouse.y) >= 2)
			EndScreenSaver(window);
		handled = 1;
		break;
	case WM_KEYDOWN:
	case WM_SYSKEYDOWN:
	case WM_LBUTTONDOWN:
	case WM_RBUTTONDOWN:
	case WM_MBUTTONDOWN:
		cprintf(0x80, "PSSV: Got %s", message < WM_MOUSEFIRST ? "KEYDOWN" : "BUTTONDOWN");
		EndScreenSaver(window);
		handled = 1;
		break;
	case WM_USER_SSVCREATE:
		if (wParam == MAKELONG(0, SSV_MAGIC)) {
			cprintf(0x80, "PSSV: Got Screen Saver WM_USER_SSVCREATE");
			initedSSV = true;
			SetForegroundWindow(window);
			handled = 1;
		}
		break;
	}
	return handled;
}

// guessed names
inline void HideMouse()
{
	if (!g_ShlGlobals->m_debugScreenSaver) {
		while (ShowCursor(FALSE) >= 0)
			;
		cprintf(0x80, "PSSV: HideCursor");
	}
}

inline void ShowMouse()
{
	if (!g_ShlGlobals->m_debugScreenSaver) {
		while (ShowCursor(TRUE) < 0)
			;
		cprintf(0x80, "PSSV: ShowCursor");
	}
}

void Area_ScreenSaver::RealGoToArea()
{
	HideMouse();
	GetCursorPos((POINT *)&m_mouse);
	if (g_SSvGlobals->m_0a) {
		if (!m_verifyPassword) {
			m_passwordLibrary = LoadLibrary("PASSWORD.CPL");
			if (m_passwordLibrary)
				m_verifyPassword = (bool (WINAPI *)(HWND))GetProcAddress(m_passwordLibrary, "VerifyScreenSavePwd");
		}
	} else
		m_verifyPassword = 0;
	m_lastRect = g_ShlGlobals->m_screen;
	SetUpMyWindow();
	g_Stage->m_00b4 = !g_SSvGlobals->m_useWallpaper;
	XCursor::theirCursor->JumpCutToCursor((CursorType)-100, true);
	Area_Transitory::RealGoToArea();
	g_ShlGlobals->m_2b = true;
	g_ShlGlobals->m_368 = 0;
	s_WMWinPosNoUpdate = true;
	ShowMyWindow();
	if (g_SSvGlobals->m_10)
		DestroySplashScreen();
	PostMessage(g_ShlGlobals->m_window, WM_USER_SSVCREATE, MAKELONG(0, SSV_MAGIC), 0);
	PostMessage(g_SSvGlobals->m_saver, WM_USER_SSVWINDOW, MAKELONG(0, SSV_MAGIC), (LPARAM)g_ShlGlobals->m_window);
}

void Area_ScreenSaver::RealExitArea()
{
	pfvector<AlpoSprite *, const char *> sprites;
	GetAlpoList(sprites, 0);
	int i;
	for (i = 0; i < sprites.GetSize(); i++) {
		if (sprites[i]->GetIsPetz() || sprites[i]->GetIsMice()) {
			((CharacterSprite *)sprites[i])->DetachSprites(-1, 666);
			if (!sprites[i]->GetIsPetz() || GetFlag(*sprites[i], 0x200)) {
				dprintf("SS Deleting %s", sprites[i]->m_loadInfo.m_file);
				sprites[i]->SetShouldIBeDeleted(true);
			}
		}
	}
	for (i = 0; i < sprites.GetSize(); i++) {
		if (sprites[i]->GetIsToyz()) {
			dprintf("SS Deleting %s", sprites[i]->m_loadInfo.m_file);
			sprites[i]->SetShouldIBeDeleted(true);
		}
	}
	if (g_SSvGlobals->m_useWallpaper) {
		HDC dc = GetDC(g_ShlGlobals->m_window);
		if (dc) {
			RECT rect;
			GetWindowRect(g_ShlGlobals->m_window, &rect);
			FillRect(dc, &rect, (HBRUSH)GetStockObject(WHITE_BRUSH));
			ReleaseDC(g_ShlGlobals->m_window, dc);
		}
	}
	g_ShlGlobals->SetShlRect(m_lastRect);
	XDrawPort::CloseScreenDrawPort();
	g_ShlGlobals->m_window = g_ShlGlobals->m_soundWindow;
	XDrawPort::OpenScreenDrawPort();
	g_Stage->m_00b4 = false;
	DestroyWindow(m_saverWindow);
	m_saverWindow = 0;
	g_ShlGlobals->m_2b = false;
	Area_Transitory::RealExitArea();
	if (g_SSvGlobals->m_12) {
		g_ShlGlobals->m_29 = true;
		if (g_Case)
			g_Case->XSoundStopAll();
	}
	cprintf(0x80, "PSSV: RealExitArea - m_SSvStartedOverFullScreen = %s.", m_startedOverFullscreen ? "T" : "F");
	if (m_startedOverFullscreen) {
		ShowWindow(g_ShlGlobals->m_window, SW_RESTORE);
		m_startedOverFullscreen = false;
		g_ShlGlobals->m_29 = false;
	}
	m_lastFrame = g_ShlGlobals->m_360;
	m_valid = true;
	s_WMWinPosNoUpdate = false;
}

void Area_ScreenSaver::EndScreenSaver(HWND window)
{
	cprintf(0x80, "PSSV: Arrived at EndScreenSaver");
	if (!IsSaverOn()) {
		cprintf(0x80, "PSSV: Trying to End Screen saver, but it's already off");
		return;
	}
	if (g_SSvGlobals->m_0a) {
		cprintf(0x80, "PSSV: EndScreenSaver - Going to ask for Password");
		ShowMouse();
		if (!DoPasswordCheck(window)) {
			HideMouse();
			GetCursorPos((POINT *)&m_mouse);
			return;
		}
	}
	g_ShlGlobals->m_2b = false;
	ShowMouse();
	XCursor::theirCursor->JumpCutToCursor((CursorType)0, true);
	if (g_SSvGlobals->m_10) {
		cprintf(0x80, "PSSV: Launched as SSv, now going away");
		g_PetzApp.SetWantToQuit();
	} else {
		PostMessage(g_SSvGlobals->m_saver, WM_USER_SSVWINDOW, MAKELONG(0, SSV_MAGIC), (LPARAM)g_ShlGlobals->m_soundWindow);
		PostMessage(g_SSvGlobals->m_saver, WM_USER_SSVEND, MAKELONG(0, SSV_MAGIC), 0);
		if (m_lastArea && m_lastArea != this)
			g_Oberon.m_0014 = m_lastArea;
		else
			g_Oberon.SetHere("Family Room");
	}
}

bool Area_ScreenSaver::DoPasswordCheck(HWND window)
{
	static unsigned int lastcheck = 0;
	bool result = false;
	if (!m_askingPassword) {
		if (m_verifyPassword) {
		unsigned int now = GetTickCount();
		if (!lastcheck || now - lastcheck >= 200) {
			MSG message;
			XTRect<int, long> rect;
			m_askingPassword = true;
			g_DlgGlobals->m_dialogs = -1;
			PeekMessage(&message, window, WM_TIMER, WM_TIMER, PM_REMOVE);
			rect = g_ShlGlobals->m_288;
			rect += -g_ShlGlobals->m_2bc;
			XDrawPort::OpenScreenDrawPort();
			g_Stage->CopySavePort(*XDrawPort::theirScreenDrawPort, rect);
			XDrawPort::CloseScreenDrawPort();
			result = m_verifyPassword(window);
			g_DlgGlobals->m_dialogs = 0;
			cprintf(0x80, "PSSV: %s%s", "GetPassword Routine returned", result ? " True" : " False");
			m_askingPassword = false;
			lastcheck = GetTickCount();
		}
		} else
			return true;
	}
	return result;
}
