#include "PetzCommon.h"
#include <stdio.h>
#include "XStruct.h"
#include "XBrain.h"
#include "Sprites.h"
#include "CDataFile.h"
#include "ShlGlobals.h"
#include "SliderWindow.h"

HWND SliderWindow::theirWindow[10];
int SliderWindow::theirNumWindows;

WatchWindow::WatchWindow()
{
	m_window = 0;
}

WatchWindow::~WatchWindow()
{
	if (m_window) {
		int minimized = IsIconic(m_window);
		WINDOWPLACEMENT placement;
		placement.length = sizeof(placement);
		GetWindowPlacement(m_window, &placement);
		g_DataFile.SetInstData(m_placeKey, &placement.rcNormalPosition, sizeof(RECT), REG_BINARY);
		g_DataFile.SetInstData(m_minimizedKey, &minimized, sizeof(minimized), REG_BINARY);
		DestroyWindow(m_window);
	}
	m_window = 0;
}

void WatchWindow::InitWatchWindow(short number, int top)
{
	RECT place = { 0, 0, 0, 0 };
	int minimized = 0;
	sprintf(m_placeKey, "Watch Window %d Location", number);
	sprintf(m_minimizedKey, "Watch Window %d Minimized", number);
	m_window = CreateDialogParamA(g_ShlGlobals->m_instance, MAKEINTRESOURCE(112), 0, (DLGPROC)WatchDlgProc, 0);
	g_DataFile.GetInstData(m_placeKey, &place, sizeof(place), REG_BINARY, false);
	g_DataFile.GetInstData(m_minimizedKey, &minimized, sizeof(minimized), REG_BINARY, false);
	if (top != -1) {
		place.bottom += top - place.top;
		place.top = top;
	}
	m_place = place;
	if (place.right != place.left)
		MoveWindow(m_window, place.left, place.top, place.right - place.left, place.bottom - place.top, FALSE);
	ShowWindow(m_window, minimized ? SW_SHOWMINIMIZED : SW_SHOWNOACTIVATE);
}

void WatchWindow::SetLine(int line, const char *format, ...)
{
	if (line < 11) {
		char text[4096] = "\0";
		va_list list;
		va_start(list, format);
		vsprintf(text, format, list);
		text[4095] = 0;
		SetDlgItemTextA(m_window, line + 1000, text);
	}
}

BOOL CALLBACK WatchDlgProc(HWND, UINT, WPARAM, LPARAM)
{
	return FALSE;
}

SliderWindow::SliderWindow()
{
	m_window = 0;
	for (int i = 0; i < 100; i++)
		m_values[i] = -1;
}

SliderWindow::~SliderWindow()
{
	if (m_window) {
		int minimized = IsIconic(m_window);
		WINDOWPLACEMENT placement;
		placement.length = sizeof(placement);
		GetWindowPlacement(m_window, &placement);
		g_DataFile.SetInstData(m_placeKey, &placement.rcNormalPosition, sizeof(RECT), REG_BINARY);
		g_DataFile.SetInstData(m_minimizedKey, &minimized, sizeof(minimized), REG_BINARY);
		DestroyWindow(m_window);
		theirNumWindows--;
	}
}

void SliderWindow::InitSliderWindow(short dialog, CharacterSprite *sprite, const char *title)
{
	XTRect<int, long> place = { 0, 0, 0, 0 };
	int minimized = 0;
	if (g_ShlGlobals && g_ShlGlobals->m_2b)
		return;
	sprintf(m_placeKey, "Watch Window %d Location", dialog);
	sprintf(m_minimizedKey, "Watch Window %d Minimized", dialog);
	m_sprite = sprite;
	m_window = CreateDialogParamA(g_ShlGlobals->m_instance, MAKEINTRESOURCE(dialog), 0, (DLGPROC)SliderDlgProc, (LPARAM)this);
	if (title)
		SetWindowTextA(m_window, title);
	m_number = theirNumWindows;
	g_DataFile.GetInstData(m_placeKey, &place, sizeof(place), REG_BINARY, false);
	g_DataFile.GetInstData(m_minimizedKey, &minimized, sizeof(minimized), REG_BINARY, false);
	if (place.right != place.left)
		MoveWindow(m_window, place.left, place.top, place.right - place.left, place.bottom - place.top, FALSE);
	ShowWindow(m_window, minimized ? SW_SHOWMINIMIZED : SW_SHOWNOACTIVATE);
	SetWindowLongA(m_window, DWL_USER, (LONG)this);
}

int DoScrollThing(HWND dialog, int code, long control, int low, int high, int *value)
{
	int changed = 0;
	switch (LOWORD(code)) {
	case SB_PAGEDOWN:
		*value += 9;
	case SB_LINEDOWN:
		if (*value >= high) {
			*value = high;
			MessageBeep(-1);
			break;
		}
		(*value)++;
		changed = 1;
		break;
	case SB_PAGEUP:
		*value -= 9;
	case SB_LINEUP:
		if (*value <= low) {
			*value = low;
			MessageBeep(-1);
			break;
		}
		(*value)--;
		changed = 1;
		break;
	case SB_THUMBTRACK:
		*value = HIWORD(code);
		changed = 1;
		break;
	}
	if (changed)
		SetScrollPos((HWND)control, SB_CTL, *value, changed);
	return changed;
}

BOOL CALLBACK SliderDlgProc(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam)
{
	int count = 0;
	BOOL ok;
	SliderWindow *window = (SliderWindow *)GetWindowLongA(dialog, DWL_USER);
	if (!window && message == WM_INITDIALOG)
		window = (SliderWindow *)lParam;
	if (window)
		count = window->m_sprite->GetBiorhythms().GetSize();
	switch (message) {
	case WM_INITDIALOG: {
		for (int i = 0; i < count; i++) {
			SetScrollRange(GetDlgItem(dialog, 100 + i), SB_CTL, 0, 100, FALSE);
			SetScrollPos(GetDlgItem(dialog, 100 + i), SB_CTL, 50, FALSE);
			SetDlgItemInt(dialog, 200 + i, -1, TRUE);
		}
		break;
	}
	case WM_HSCROLL: {
		for (int i = 0; i < count; i++)
			if ((HWND)lParam == GetDlgItem(dialog, 100 + i)) {
				int value = GetDlgItemInt(dialog, 200 + i, &ok, TRUE);
				if (DoScrollThing(dialog, wParam, lParam, 0, 100, &value)) {
					SetDlgItemInt(dialog, 200 + i, value, TRUE);
					window->m_sprite->GetBiorhythms()[i].SetVal(value);
				}
			}
		break;
	}
	}
	return FALSE;
}

void SliderWindow::UpdateSliders()
{
	if (m_window)
		for (int i = 0; i < m_sprite->GetBiorhythms().GetSize(); i++) {
			int value = m_sprite->GetBiorhythms()[i].GetVal();
			if (m_values[i] != value) {
				SetScrollPos(GetDlgItem(m_window, 100 + i), SB_CTL, value, TRUE);
				SetDlgItemInt(m_window, 200 + i, value, TRUE);
				m_values[i] = value;
			}
		}
}
