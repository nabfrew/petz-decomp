#include "PetzCommon.h"
#include "Area_Playpen.h"
#include "AlpoSprite.h"
#include "Area_Download.h"
#include "CDataFile.h"
#include "Oberon.h"
#include "PetzApp.h"
#include "ShlGlobals.h"

static const char c_Playpen_AreaRectKey[] = "Playpen's AreaRect";

Area_Playpen::Area_Playpen()
{
	m_loc.m_rect.SetNull();
}

Area_Playpen::~Area_Playpen()
{
	const XTRect<int, long> &rect = m_loc.m_rect;
	if (rect.left < rect.right && rect.top < rect.bottom) {
		bool iconic = m_loc.m_iconic;
		m_loc.m_iconic = false;
		g_DataFile.SetInstData(c_Playpen_AreaRectKey, &m_loc, sizeof(m_loc), REG_BINARY);
		m_loc.m_iconic = iconic;
	}
}

void Area_Playpen::RealInitArea()
{
	strcpy(m_loadInfo.m_baseName, "Playpen");
	Area::RealInitArea();
	m_loc.SetRect(DownloadArea::s_AreaLoc.m_rect);
	LoadAreaLoc(c_Playpen_AreaRectKey, m_loc);
}

void Area_Playpen::RealGoToArea()
{
	if (IsZoomed(g_ShlGlobals->m_window) && m_loc.m_zoomed) {
		WINDOWPLACEMENT placement;
		RECT rect;
		s_WMWinPosNoUpdate = true;
		placement.length = sizeof(placement);
		GetWindowPlacement(g_ShlGlobals->m_window, &placement);
		GetWindowRect(g_ShlGlobals->m_window, &rect);
		int x = placement.ptMaxPosition.x - rect.left;
		int y = placement.ptMaxPosition.y - rect.top;
		placement.rcNormalPosition.left = rect.left + x;
		placement.rcNormalPosition.top = rect.top + y;
		placement.rcNormalPosition.right = rect.right + x;
		placement.rcNormalPosition.bottom = rect.bottom + y;
		placement.showCmd = SW_SHOWNORMAL;
		SetWindowPlacement(g_ShlGlobals->m_window, &placement);
		s_WMWinPosNoUpdate = false;
	}
	Area::RealGoToArea();
}

void Area_Playpen::RealExitArea()
{
	Area::RealExitArea();
	if (IsZoomed(g_ShlGlobals->m_window)) {
		WINDOWPLACEMENT placement;
		RECT rect;
		s_WMWinPosNoUpdate = true;
		placement.length = sizeof(placement);
		GetWindowPlacement(g_ShlGlobals->m_window, &placement);
		GetWindowRect(g_ShlGlobals->m_window, &rect);
		int x = placement.ptMaxPosition.x - rect.left;
		int y = placement.ptMaxPosition.y - rect.top;
		placement.rcNormalPosition.left = rect.left + x;
		placement.rcNormalPosition.top = rect.top + y;
		placement.rcNormalPosition.right = rect.right + x;
		placement.rcNormalPosition.bottom = rect.bottom + y;
		placement.showCmd = SW_SHOWNORMAL;
		SetWindowPlacement(g_ShlGlobals->m_window, &placement);
		s_WMWinPosNoUpdate = false;
	}
}

void Area_Playpen::GetMaxWindowSize(long &width, long &height) const
{
	width = min(width, (long)g_ShlGlobals->m_place.GetWidth());
	height = min(height, (long)g_ShlGlobals->m_place.GetHeight());
}

void Area_Playpen::AdjustMaximizedOrigin(long &x, long &y, long, long) const
{
	x = g_ShlGlobals->m_place.left;
	y = g_ShlGlobals->m_place.top;
}

void Area_Playpen::AdjustNormalOrigin() const
{
	Area::AdjustNormalOrigin(m_loc);
}

void Area_Playpen::MoveMyWindow(bool show)
{
	WINDOWPLACEMENT placement;
	RECT rect;
	placement.length = sizeof(placement);
	GetWindowPlacement(g_ShlGlobals->m_window, &placement);
	GetWindowRect(g_ShlGlobals->m_window, &rect);
	int x, y;
	if (placement.showCmd == SW_SHOWMAXIMIZED) {
		x = placement.ptMaxPosition.x - rect.left;
		y = placement.ptMaxPosition.y - rect.top;
	} else {
		x = placement.rcNormalPosition.left - rect.left;
		y = placement.rcNormalPosition.top - rect.top;
	}
	placement.rcNormalPosition.left = m_loc.m_rect.left + x;
	placement.rcNormalPosition.right = m_loc.m_rect.right + x;
	placement.rcNormalPosition.top = m_loc.m_rect.top + y;
	placement.rcNormalPosition.bottom = m_loc.m_rect.bottom + y;
	if (!show)
		placement.showCmd = SW_HIDE;
	SetWindowPlacement(g_ShlGlobals->m_window, &placement);
}

void Area_Playpen::ShowMyWindow() const
{
	ShowWindow(g_ShlGlobals->m_window, m_loc.m_zoomed ? SW_SHOWMAXIMIZED : m_loc.m_iconic ? SW_MINIMIZE : SW_SHOWNORMAL);
	BringWindowToTop(g_ShlGlobals->m_window);
	ShowWindow(g_PetzApp.m_window, SW_HIDE);
}

int Area_Playpen::HandleWindozMessage(HWND window, unsigned int message, unsigned int wParam, long lParam, long &)
{
	if (message == WM_WINDOWPOSCHANGED && this == g_Oberon.m_0004 && window == g_ShlGlobals->m_window)
		RealCheckForWindowChanges(m_loc, window, message, wParam, lParam);
	return 0;
}

void Area_Playpen::DoPhysics(AlpoSprite *sprite) const
{
	sprite->Do2DPhysics();
}

char *Area_Playpen::LoadAreaAboutText(const char *, char *text, int size) const
{
	GetPetzString(0x1eb4, text, size);
	return text;
}
