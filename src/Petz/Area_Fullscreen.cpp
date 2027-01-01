#include "PetzCommon.h"
#include "Area_Fullscreen.h"
#include "CursorSprite.h"
#include "DlgGlobals.h"
#include "Oberon.h"
#include "PetzApp.h"
#include "ShlGlobals.h"
#include "Sprite_Util.h"
#include "XStage.h"

static BOOL CALLBACK _RedrawWindowEnumProc(HWND window, LPARAM mine);

void Area_Transitory::GetMaxWindowSize(long &width, long &height) const
{
	width = min(width, (long)g_ShlGlobals->m_place.GetWidth());
	height = min(height, (long)g_ShlGlobals->m_place.GetHeight());
}

void Area_Transitory::RealGoToArea()
{
	m_lastArea = g_Oberon.m_0024;
	Area::RealGoToArea();
}

void Area_Transitory::RealExitArea()
{
	ShowWindow(g_PetzApp.m_window, SW_SHOW);
	ShowWindow(g_ShlGlobals->m_window, SW_HIDE);
	SetWindowLong(g_ShlGlobals->m_window, GWL_STYLE, WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN);
	SetMenu(g_ShlGlobals->m_window, g_ShlGlobals->m_menu);
	InvalidateRect(0, 0, TRUE);
	Area::RealExitArea();
}

void Area_Transitory::SetUpMyWindow()
{
	ShowWindow(g_PetzApp.m_window, SW_SHOW);
	ShowWindow(g_ShlGlobals->m_window, SW_HIDE);
	SetWindowLong(g_ShlGlobals->m_window, GWL_STYLE, WS_POPUP | WS_CLIPCHILDREN);
	SetMenu(g_ShlGlobals->m_window, 0);
	MoveWindow(g_ShlGlobals->m_window, g_ShlGlobals->m_place.left, g_ShlGlobals->m_place.top,
		g_ShlGlobals->m_place.GetWidth(), g_ShlGlobals->m_place.GetHeight(), TRUE);
	g_ShlGlobals->SetShlRect(g_ShlGlobals->m_place);
}

void Area_Transitory::RedrawAllWindowsNow(HWND mine)
{
	EnumWindows(_RedrawWindowEnumProc, (LPARAM)mine);
	Sleep(200);
}

static BOOL CALLBACK _RedrawWindowEnumProc(HWND window, LPARAM mine)
{
	if (window != (HWND)mine && IsWindowVisible(window) && !IsIconic(window))
		RedrawWindow(window, 0, 0, RDW_INTERNALPAINT | RDW_UPDATENOW);
	return TRUE;
}

void Area_Transitory::CloseNonModalDialogs()
{
	if (g_DlgGlobals->m_24)
		DestroyWindow(g_DlgGlobals->m_24);
}

void Area_Fullscreen::RealInitArea()
{
	strcpy(m_loadInfo.m_baseName, "Fullscreen");
	m_deactivated = false;
	Area_Transitory::RealInitArea();
}

void Area_Fullscreen::RealGoToArea()
{
	if (g_Stage->m_0008)
		g_Stage->m_0008->m_a8 = 1;
	if (g_Stage->m_000c)
		g_Stage->m_000c->m_a8 = 1;
	if (g_Stage->m_0004)
		g_Stage->m_0004->m_a8 = 1;
	m_deactivated = false;
	CloseNonModalDialogs();
	SetUpMyWindow();
	SetCursor(LoadCursor(0, IDC_WAIT));
	RedrawAllWindowsNow(g_ShlGlobals->m_window);
	g_Stage->FillStage(GetShlMode());
	Area_Transitory::RealGoToArea();
	PushEventToAllPetz((EventName)50, g_EmptySprite, g_CursorSprite, 0);
}

void Area_Fullscreen::KillTempAlpo()
{
	if (g_Stage->m_0008)
		g_Stage->m_0008->m_a8 = 0;
	if (g_Stage->m_000c)
		g_Stage->m_000c->m_a8 = 0;
	if (g_Stage->m_0004)
		g_Stage->m_0004->m_a8 = 0;
}

int Area_Fullscreen::HandleWindozMessage(HWND window, unsigned int message, unsigned int wParam, long, long &)
{
	if (this == g_Oberon.m_0004 && window == g_ShlGlobals->m_window) {
		if (message == WM_ACTIVATEAPP) {
			if (!wParam) {
				s_WMWinPosNoUpdate = true;
				ShowWindow(g_ShlGlobals->m_window, SW_SHOWMINNOACTIVE);
				m_deactivated = true;
				s_WMWinPosNoUpdate = false;
				return 0;
			}
		} else if (message == WM_WINDOWPOSCHANGING) {
			if (m_deactivated) {
				cprintf(4, "WM_WINDOWPOSCHANGING in FullScreen. Taking Screenshot.");
				m_deactivated = false;
				XDrawPort::OpenScreenDrawPort();
				g_Stage->FillStage(GetShlMode());
				XDrawPort::CloseScreenDrawPort();
			}
		}
	}
	return 0;
}

#line 197 "C:\\Petz\\Alpo\\Source\\Petz\\Area_Fullscreen.cpp"
void Area_Fullscreen::AdjustNormalOrigin() const { PETZ_THROW(0x48); }
