// The menus that the game draws itself: the one to go to another scene, the one of the paint, and a window of its own
// that behaves like a menu and can grow.
#include "PetzCommon.h"
#include "ShlGlobals.h"
#include "PetzApp.h"
#include "Oberon.h"
#include "DownloadInfo.h"
#include "Sprite_PCan.h"
#include "WinMenu.h"

static const char c_szMenuWindowClassName[] = "PF. Magic dynaSize menu";

#include "Traits.h"
#include "Affinity.h"

// the numbers of the entries
enum {
	c_MenuFirst = 3000, c_MenuLast = 3999,
	c_ColorFirst = 100, c_ColorEnd = 114,
	c_GotoFirst = 11000, c_GotoLine = 11004, c_GotoUserMenu = 11008, c_GotoHome = 11100, c_GotoHomeMore = 11498,
	c_GotoTravel = 11500, c_GotoTravelMore = 11998, c_GotoUser = 12000, c_GotoUserMore = 13998, c_GotoLast = 13999,
	c_NoUserScenes = 20116
};

WinMenu *WinMenu::s_Self = 0;

void DoGotoCustomSceneDialog(unsigned int id);

// guessed: the mouse belongs to a menu, or to the game again
inline void SetInMenu(bool isIn)
{
	g_ShlGlobals->m_4dc = isIn;
	dprintf(g_ShlGlobals->m_4dc ? "IIIIIIIIIIIIIIIIIIIIIN TO MENU" : "OOOOOOOOOOOOOOOOOOOOUT OF MENU");
	g_PetzApp.m_rightButton = false;
	g_PetzApp.m_leftButton = false;
	if (GetCapture())
		ReleaseCapture();
}

LRESULT CALLBACK MenuGetMessageHookProc(int code, WPARAM wParam, LPARAM lParam)
{
	return WinMenu::s_Self->DoMenuGetMessageHookProc(code, wParam, lParam);
}

LRESULT CALLBACK MenuKeyboardHookProc(int code, WPARAM wParam, LPARAM lParam)
{
	return WinMenu::s_Self->DoMenuKeyboardHookProc(code, wParam, lParam);
}

LRESULT CALLBACK MenuWndProc(HWND window, UINT message, WPARAM wParam, LPARAM lParam)
{
	return WinMenu::s_Self->DoMenuWndProc(window, message, wParam, lParam);
}

WinMenu::WinMenu(HINSTANCE instance) : m_back(0), m_backSelected(0), m_lampOn(0), m_lampOff(0), m_dither(0), m_arrow(0),
	m_registered(false), m_rects(0), m_items(0), m_count(0), m_first(0), m_last(0), m_width(0), m_owner(0), m_window(0),
	m_closing(0), m_selected(0), m_selectedOld(0), m_timer(0), m_gotoMenu(0), m_menu(0), m_userMenu(0), m_textHeight(0),
	m_messageHook(0), m_keyHook(0)
{
	m_back = CreateSolidBrush(GetSysColor(COLOR_MENU));
	m_backSelected = CreateSolidBrush(GetSysColor(COLOR_HIGHLIGHT));
	m_lampOn = CreateSolidBrush(PALETTERGB(240, 158, 183));
	m_lampOff = CreateSolidBrush(PALETTERGB(130, 202, 255));
	m_dither = CreateMonoDitheredMask(256, 256);
	m_arrow = LoadBitmap(instance, MAKEINTRESOURCE(507));
}

WinMenu::~WinMenu()
{
	if (m_back) {
		DeleteObject(m_back);
		m_back = 0;
	}
	if (m_backSelected) {
		DeleteObject(m_backSelected);
		m_backSelected = 0;
	}
	if (m_lampOn) {
		DeleteObject(m_lampOn);
		m_lampOn = 0;
	}
	if (m_lampOff) {
		DeleteObject(m_lampOff);
		m_lampOff = 0;
	}
	if (m_dither) {
		DeleteObject(m_dither);
		m_dither = 0;
	}
	if (m_arrow) {
		DeleteObject(m_arrow);
		m_arrow = 0;
	}
	KillMenuIfNeeded();
}

long WinMenu::DoHandleEvents(HWND window, unsigned int message, unsigned int wParam, long lParam)
{
	long result = 0;
	switch (message) {
	case WM_SYSCOLORCHANGE:
		if (m_back)
			DeleteObject(m_back);
		if (m_backSelected)
			DeleteObject(m_backSelected);
		m_back = CreateSolidBrush(GetSysColor(COLOR_MENU));
		m_backSelected = CreateSolidBrush(GetSysColor(COLOR_HIGHLIGHT));
		XDrawPort::ReCreatePalette();
		BuildGotoMenu();
		result = 1;
		break;
	case WM_MENUSELECT:
		result = DoWMMenuSelect(window, wParam, lParam);
		break;
	case WM_MEASUREITEM:
		result = DoWMMeasureItem(window, wParam, lParam);
		break;
	case WM_DRAWITEM: {
		DRAWITEMSTRUCT *item = (DRAWITEMSTRUCT *)lParam;
		if (item->itemID >= c_GotoFirst && item->itemID <= c_GotoLast)
			result = DoWMDrawItemGotoMenu(window, wParam, lParam);
		else
			result = DoWMDrawItem(window, wParam, lParam);
		break;
	}
	}
	return result;
}

long WinMenu::DoWMMenuSelect(HWND window, unsigned int wParam, long lParam)
{
	if (!(HIWORD(wParam) & MF_OWNERDRAW))
		return 1;
	SetInMenu(lParam == 0 && HIWORD(wParam) == 0xffff ? false : true);
	return 0;
}

// guessed: how large a text is in a menu
inline void MeasureText(const char *text, RECT &rect)
{
	HDC dc = GetDC(0);
	HGDIOBJ font = SelectObject(dc, GetStockObject(DEFAULT_GUI_FONT));
	rect.left = rect.top = rect.right = rect.bottom = 0;
	DrawText(dc, text, -1, &rect, DT_CALCRECT | DT_SINGLELINE);
	SelectObject(dc, font);
	ReleaseDC(0, dc);
}

long WinMenu::DoWMMeasureItem(HWND window, unsigned int wParam, long lParam) const
{
	MEASUREITEMSTRUCT *item = (MEASUREITEMSTRUCT *)lParam;
	if (item->itemID >= c_MenuFirst && item->itemID <= c_MenuLast) {
		char text[512];
		GetMenuString(g_ShlGlobals->m_popupMenu, item->itemID, text, 256, MF_BYCOMMAND);
		RECT rect;
		MeasureText(text, rect);
		int width = rect.right;
		if (wParam == 0) {
			item->itemWidth = GetSystemMetrics(SM_CXMENUCHECK) + width + 10;
			item->itemHeight = GetSystemMetrics(SM_CYMENU);
			return 1;
		}
		MENUITEMINFO info;
		memset(&info, 0, sizeof(info));
		info.cbSize = sizeof(info);
		info.fMask = MIIM_STATE | MIIM_ID | MIIM_CHECKMARKS | MIIM_TYPE;
		GetMenuItemInfo(g_ShlGlobals->m_popupMenu, item->itemID, FALSE, &info);
		if (!info.hbmpChecked) {
			item->itemWidth = GetSystemMetrics(SM_CXMENUCHECK) + width + 10;
			item->itemHeight = GetSystemMetrics(SM_CYMENU);
			return 1;
		}
		BITMAP bitmap;
		GetObject(info.hbmpChecked, sizeof(bitmap), &bitmap);
		item->itemHeight = GetSystemMetrics(SM_CYMENU) + bitmap.bmHeight;
		item->itemWidth = width > bitmap.bmWidth ? width : bitmap.bmWidth;
		item->itemWidth += GetSystemMetrics(SM_CXMENUCHECK);
	} else if (item->itemID == c_GotoLine)
		item->itemHeight = item->itemWidth = 11;
	else if (item->itemID >= c_GotoFirst && item->itemID <= c_GotoLast) {
		const char *text = s_Self->GetMenuText(item->itemID);
		RECT rect;
		MeasureText(text, rect);
		item->itemWidth = rect.right + 41;
		item->itemHeight = 29;
		s_Self->m_textHeight = rect.bottom - rect.top;
	} else if (item->itemID >= c_ColorFirst && item->itemID < c_ColorEnd) {
		item->itemWidth = 75;
		item->itemHeight = 18;
	}
	return 1;
}

// guessed; as in WDraw.cpp
inline XRGBColor_tag IdealColor(int index)
{
	XRGBColor_tag color;
	color.red = XAbstractDraw::theirIdealBitmap.bmiColors[index].rgbRed;
	color.green = XAbstractDraw::theirIdealBitmap.bmiColors[index].rgbGreen;
	color.blue = XAbstractDraw::theirIdealBitmap.bmiColors[index].rgbBlue;
	return color;
}

long WinMenu::DoWMDrawItem(HWND window, unsigned int wParam, long lParam) const
{
	DRAWITEMSTRUCT *item = (DRAWITEMSTRUCT *)lParam;
	HPALETTE palette = 0;
	if (XDrawPort::theirPalette) {
		palette = SelectPalette(item->hDC, XDrawPort::theirPalette, FALSE);
		RealizePalette(item->hDC);
	}
	if (item->itemID >= c_MenuFirst && item->itemID <= c_MenuLast) {
		char text[512];
		MENUITEMINFO info;
		memset(&info, 0, sizeof(info));
		info.cbSize = sizeof(info);
		info.fMask = MIIM_STATE | MIIM_ID | MIIM_CHECKMARKS | MIIM_TYPE | MIIM_DATA;
		GetMenuItemInfo(g_ShlGlobals->m_popupMenu, item->itemID, FALSE, &info);
		GetMenuString(g_ShlGlobals->m_popupMenu, item->itemID, text, 256, MF_BYCOMMAND);
		bool isOn = (info.dwItemData >> 1) & 1;
		bool hasLamp = (info.dwItemData >> 2) & 1;
		RECT rect = item->rcItem;
		if (item->itemState & ODS_SELECTED) {
			SetTextColor(item->hDC, GetSysColor(COLOR_HIGHLIGHTTEXT));
			SetBkColor(item->hDC, GetSysColor(COLOR_HIGHLIGHT));
			FillRect(item->hDC, &item->rcItem, m_backSelected);
			if (info.hbmpChecked)
				BitmapBlt(item->hDC, rect.left, rect.top + GetSystemMetrics(SM_CYMENU), info.hbmpChecked, SRCCOPY, rect.right - rect.left, false);
			rect = item->rcItem;
			rect.bottom = rect.top + GetSystemMetrics(SM_CYMENU);
			if (hasLamp) {
				RECT lamp = item->rcItem;
				lamp.top = lamp.top + (GetSystemMetrics(SM_CYMENU) - GetSystemMetrics(SM_CYMENUCHECK)) / 2 - 1;
				lamp.right = lamp.left + GetSystemMetrics(SM_CYMENUCHECK) + 1;
				lamp.bottom = lamp.top + GetSystemMetrics(SM_CXMENUCHECK) + 2;
				FillRect(item->hDC, &lamp, isOn ? m_lampOn : m_lampOff);
			}
			BitmapBlt(item->hDC, rect.left, rect.top + (GetSystemMetrics(SM_CYMENU) - GetSystemMetrics(SM_CYMENUCHECK)) / 2, info.hbmpUnchecked, SRCAND, 0, false);
			rect.left += GetSystemMetrics(SM_CXMENUCHECK) + 3;
		} else {
			SetTextColor(item->hDC, GetSysColor(COLOR_MENUTEXT));
			SetBkColor(item->hDC, GetSysColor(COLOR_MENU));
			FillRect(item->hDC, &item->rcItem, m_back);
			if (hasLamp) {
				RECT lamp = item->rcItem;
				lamp.top = lamp.top + (GetSystemMetrics(SM_CYMENU) - GetSystemMetrics(SM_CYMENUCHECK)) / 2 - 1;
				lamp.right = lamp.left + GetSystemMetrics(SM_CYMENUCHECK) + 1;
				lamp.bottom = lamp.top + GetSystemMetrics(SM_CXMENUCHECK) + 2;
				FillRect(item->hDC, &lamp, isOn ? m_lampOn : m_lampOff);
			}
			BitmapBlt(item->hDC, rect.left, rect.top + (GetSystemMetrics(SM_CYMENU) - GetSystemMetrics(SM_CYMENUCHECK)) / 2, info.hbmpUnchecked, SRCAND, 0, (item->itemState >> 1) & 1);
			rect.left += GetSystemMetrics(SM_CXMENUCHECK) + 3;
		}
		if ((item->itemState & ODS_GRAYED) && !(item->itemState & ODS_SELECTED))
			DrawState(item->hDC, 0, 0, (LPARAM)text, strlen(text), rect.left, rect.top, rect.right - rect.left, rect.bottom - rect.top, DST_TEXT | DSS_DISABLED);
		else
			DrawText(item->hDC, text, -1, &rect, DT_SINGLELINE | DT_VCENTER);
		if ((item->itemState & ODS_GRAYED) && (item->itemState & ODS_SELECTED)) {
			HDC from = CreateCompatibleDC(item->hDC);
			HGDIOBJ old = SelectObject(from, m_dither);
			SetTextColor(item->hDC, RGB(0, 0, 0));
			SetBkColor(item->hDC, RGB(255, 255, 255));
			rect = item->rcItem;
			if (rect.right - rect.left > 256)
				rect.right = rect.left + 256;
			do {
				BitBlt(item->hDC, rect.left, rect.top, rect.right - rect.left, rect.bottom - rect.top, from, 0, 0, SRCAND);
				OffsetRect(&rect, 256, 0);
			} while (rect.left < item->rcItem.right);
			SelectObject(from, old);
			DeleteDC(from);
		}
		if ((item->itemState & ODS_SELECTED) && (info.dwItemData & 1)) {
			HDC from = CreateCompatibleDC(item->hDC);
			HGDIOBJ old = SelectObject(from, m_arrow);
			BITMAP bitmap;
			GetObject(m_arrow, sizeof(bitmap), &bitmap);
			rect.left = rect.top = 0;
			rect.right = bitmap.bmWidth;
			rect.bottom = bitmap.bmHeight;
			InvertRect(from, &rect);
			SetTextColor(item->hDC, RGB(0, 0, 0));
			SetBkColor(item->hDC, RGB(255, 255, 255));
			BitBlt(item->hDC, item->rcItem.left, item->rcItem.top, item->rcItem.right - item->rcItem.left, item->rcItem.bottom - item->rcItem.top, from, 0, 0, SRCAND);
			InvertRect(from, &rect);
			SetTextColor(item->hDC, RGB(0, 0, 0));
			SetBkColor(item->hDC, RGB(255, 0, 0));
			BitBlt(item->hDC, item->rcItem.left, item->rcItem.top, item->rcItem.right - item->rcItem.left, item->rcItem.bottom - item->rcItem.top, from, 0, 0, SRCPAINT);
			SetTextColor(item->hDC, RGB(255, 0, 0));
			SetBkColor(item->hDC, RGB(255, 0, 0));
			SelectObject(from, old);
			DeleteDC(from);
		}
	} else if (item->itemID >= c_ColorFirst && item->itemID < c_ColorEnd) {
		int color = item->itemID - c_ColorFirst;
		HBRUSH back;
		if (item->itemState & ODS_SELECTED)
			back = CreateSolidBrush(GetSysColor(COLOR_HIGHLIGHT));
		else if (g_ShlGlobals->m_paintCan->GetColor() == color)
			back = CreateSolidBrush(GetSysColor(COLOR_HIGHLIGHTTEXT));
		else
			back = CreateSolidBrush(GetSysColor(COLOR_MENU));
		FillRect(item->hDC, &item->rcItem, back);
		DeleteObject(back);
		for (int i = 0; i < 10; i++) {
			XRGBColor_tag rgb = IdealColor(10 + color * 10 + i);
			HBRUSH brush = CreateSolidBrush(PALETTERGB(rgb.red, rgb.green, rgb.blue));
			RECT inner = item->rcItem;
			InflateRect(&inner, -2, -2);
			RECT part = inner;
			part.left = inner.left + (inner.right - inner.left) * i / 10;
			part.right = inner.left + (inner.right - inner.left) * (i + 1) / 10;
			FillRect(item->hDC, &part, brush);
			DeleteObject(brush);
		}
	}
	if (palette)
		SelectPalette(item->hDC, palette, FALSE);
	return 1;
}

long WinMenu::DoWMDrawItemGotoMenu(HWND window, unsigned int wParam, long lParam) const
{
	DRAWITEMSTRUCT *item = (DRAWITEMSTRUCT *)lParam;
	HPALETTE palette = 0;
	if (XDrawPort::theirPalette) {
		palette = SelectPalette(item->hDC, XDrawPort::theirPalette, FALSE);
		RealizePalette(item->hDC);
	}
	MENUITEMINFO info;
	memset(&info, 0, sizeof(info));
	info.fMask = MIIM_STATE | MIIM_ID | MIIM_CHECKMARKS | MIIM_DATA;
	info.cbSize = sizeof(info);
	GetMenuItemInfo(s_Self->GetGotoMenu(item->itemID), item->itemID, FALSE, &info);
	const char *text = s_Self->GetMenuText(item->itemID);
	RECT rect = item->rcItem;
	HGDIOBJ oldPen;
	if (item->itemID == c_GotoLine) {
		FillRect(item->hDC, &rect, m_back);
		oldPen = SelectObject(item->hDC, CreatePen(PS_SOLID, 1, GetSysColor(COLOR_BTNSHADOW)));
		MoveToEx(item->hDC, rect.left + 1, rect.top + 3, 0);
		LineTo(item->hDC, rect.right - 1, rect.top + 3);
		DeleteObject(SelectObject(item->hDC, CreatePen(PS_SOLID, 1, GetSysColor(COLOR_HIGHLIGHTTEXT))));
		MoveToEx(item->hDC, rect.left + 1, rect.top + 4, 0);
		LineTo(item->hDC, rect.right - 1, rect.top + 4);
		DeleteObject(SelectObject(item->hDC, oldPen));
	} else {
		if (info.hbmpChecked) {
			rect.right = rect.left + 30;
			FillRect(item->hDC, &rect, m_back);
			BitmapBlt(item->hDC, rect.left + 3, rect.top + 2, info.hbmpChecked, SRCCOPY, 0, false);
		}
		rect = item->rcItem;
		rect.left += 30;
		if (item->itemState & ODS_SELECTED) {
			SetTextColor(item->hDC, GetSysColor(COLOR_HIGHLIGHTTEXT));
			SetBkColor(item->hDC, GetSysColor(COLOR_HIGHLIGHT));
			FillRect(item->hDC, &rect, m_backSelected);
			rect = item->rcItem;
			rect.left++;
			oldPen = SelectObject(item->hDC, CreatePen(PS_SOLID, 1, GetSysColor(COLOR_HIGHLIGHTTEXT)));
			MoveToEx(item->hDC, rect.left, rect.top, 0);
			LineTo(item->hDC, rect.left + 28, rect.top);
			MoveToEx(item->hDC, rect.left, rect.top, 0);
			LineTo(item->hDC, rect.left, rect.top + 28);
			DeleteObject(SelectObject(item->hDC, CreatePen(PS_SOLID, 1, GetSysColor(COLOR_HIGHLIGHT))));
			LineTo(item->hDC, rect.left + 28, rect.top + 28);
			LineTo(item->hDC, rect.left + 28, rect.top - 1);
			DeleteObject(SelectObject(item->hDC, oldPen));
		} else {
			SetTextColor(item->hDC, GetSysColor(COLOR_MENUTEXT));
			SetBkColor(item->hDC, GetSysColor(COLOR_MENU));
			FillRect(item->hDC, &rect, m_back);
			rect = item->rcItem;
			rect.left++;
		}
		rect.left += 32;
		if ((item->itemState & ODS_GRAYED) && !(item->itemState & ODS_SELECTED))
			DrawState(item->hDC, 0, 0, (LPARAM)text, strlen(text), rect.left, rect.top + (rect.bottom - s_Self->m_textHeight - rect.top) / 2, rect.right - rect.left, rect.bottom - rect.top, DST_TEXT | DSS_DISABLED);
		else
			DrawText(item->hDC, text, -1, &rect, DT_SINGLELINE | DT_VCENTER);
		if ((item->itemState & ODS_GRAYED) && (item->itemState & ODS_SELECTED)) {
			HDC from = CreateCompatibleDC(item->hDC);
			HGDIOBJ old = SelectObject(from, m_dither);
			SetTextColor(item->hDC, RGB(0, 0, 0));
			SetBkColor(item->hDC, RGB(255, 255, 255));
			rect = item->rcItem;
			rect.left += 29;
			if (rect.right - rect.left > 256)
				rect.right = rect.left + 256;
			do {
				BitBlt(item->hDC, rect.left, rect.top, rect.right - rect.left, rect.bottom - rect.top, from, 0, 0, SRCAND);
				OffsetRect(&rect, 256, 0);
			} while (rect.left < item->rcItem.right);
			SelectObject(from, old);
			DeleteDC(from);
		}
	}
	if (palette)
		SelectPalette(item->hDC, palette, FALSE);
	return 1;
}

int WinMenu::BitmapBlt(HDC dc, int x, int y, HBITMAP bitmap, unsigned long operation, int width, bool isDisabled) const
{
	BITMAP info;
	int offset = 0;
	int result;
	if (!GetObject(bitmap, sizeof(info), &info))
		return 0;
	if (width) {
		offset = (width - info.bmWidth) / 2;
		if (offset < 0)
			offset = 0;
	}
	if (isDisabled)
		result = DrawState(dc, m_back, 0, (LPARAM)bitmap, 0, x + offset, y, info.bmWidth, info.bmHeight, DST_BITMAP | DSS_DISABLED);
	else {
		HDC from = CreateCompatibleDC(dc);
		HGDIOBJ old = SelectObject(from, bitmap);
		result = BitBlt(dc, x + offset, y, info.bmWidth, info.bmHeight, from, 0, 0, operation);
		SelectObject(from, old);
		DeleteDC(from);
	}
	return result;
}

HBITMAP WinMenu::CreateMonoDitheredMask(int width, int height) const
{
	int rounded = width;
	if (width % 8)
		rounded = width - width % 8 + 8;
	char *bits = new char[rounded * height];
	char *row = bits;
	for (int i = 0; i < height; i++) {
		if (i % 2)
			memset(row, 0xaa, rounded / 8);
		else
			memset(row, 0x55, rounded / 8);
		row += rounded / 8;
	}
	HBITMAP bitmap = CreateBitmap(width, height, 1, 1, bits);
	SafeDeleteVector(bits);
	return bitmap;
}

void WinMenu::PFEnablePopupMenu()
{
	WNDCLASS info;
	info.style = CS_HREDRAW | CS_VREDRAW | CS_DBLCLKS;
	info.lpfnWndProc = MenuWndProc;
	info.cbClsExtra = 0;
	info.cbWndExtra = 0;
	info.hInstance = g_ShlGlobals->m_instance;
	info.hIcon = 0;
	info.hCursor = 0;
	info.hbrBackground = (HBRUSH)(COLOR_MENU + 1);
	info.lpszMenuName = 0;
	info.lpszClassName = c_szMenuWindowClassName;
	RegisterClass(&info);
	m_registered = true;
}

int WinMenu::PFTrackPopupMenu(HMENU menu, unsigned int flags, int x, int y, int reserved, HWND owner, const RECT *rect)
{
	if (!m_window && GetMenuItemCount(menu) > 0) {
		m_closing = 0;
		m_selectedOld = m_selected = -1;
		m_x = x;
		m_y = y;
		m_owner = owner;
		if (!m_registered)
			PFEnablePopupMenu();
		ReleaseCapture();
		m_count = GetMenuItemCount(menu);
		m_rects = new RECT[m_count];
		m_items = new MENUITEMINFO[m_count];
		memset(m_items, 0, m_count * sizeof(MENUITEMINFO));
		for (int i = 0; i < m_count; i++) {
			m_items[i].cbSize = sizeof(MENUITEMINFO);
			m_items[i].fMask = MIIM_STATE | MIIM_ID | MIIM_CHECKMARKS | MIIM_TYPE | MIIM_DATA;
			GetMenuItemInfo(menu, i, TRUE, &m_items[i]);
		}
		m_window = CreateWindowEx(WS_EX_TOPMOST | WS_EX_WINDOWEDGE, c_szMenuWindowClassName, "PF Magical Expandable Menu",
			WS_POPUP | WS_THICKFRAME, x, y, 200, 200, owner, 0, g_ShlGlobals->m_instance, 0);
		m_timer = SetTimer(m_window, 0x107e, 300, 0);
		SetCapture(m_window);
		RECT inner;
		GetClientRect(m_window, &inner);
		m_frameX = 200 - inner.right;
		m_frameY = 200 - inner.bottom;
		m_width = 0;
		m_first = 0;
		MeasureMenu(m_window);
		DWORD thread = GetCurrentThreadId();
		m_messageHook = SetWindowsHookEx(WH_GETMESSAGE, MenuGetMessageHookProc, 0, thread);
		m_keyHook = SetWindowsHookEx(WH_KEYBOARD, MenuKeyboardHookProc, 0, thread);
		ShowWindow(m_window, SW_SHOWNOACTIVATE);
		UpdateWindow(m_window);
	}
	return 1;
}

void WinMenu::EndMenu(HWND window)
{
	if (!m_closing) {
		m_closing = 1;
		int selected = m_selected;
		int id = selected >= 0 ? m_items[selected].wID : -1;
		SetInMenu(false);
		KillTimer(window, m_timer);
		FlashMenu(window);
		ShowWindow(window, SW_HIDE);
		UpdateWindow(window);
		DestroyWindow(window);
		m_window = 0;
		if (selected >= 0)
			SendMessage(m_owner, WM_COMMAND, id, 0);
		else
			SendMessage(m_owner, 0x861, 0x84a50000, 0);
	}
}

void WinMenu::MeasureMenu(HWND window)
{
	InvalidateRect(window, 0, FALSE);
	m_last = 0;
	int i;
	for (i = 0; i < m_count; i++) {
		MEASUREITEMSTRUCT item;
		item.itemID = m_items[i].wID;
		item.itemWidth = item.itemHeight = 0;
		DoWMMeasureItem(m_owner, m_selected == i, (long)&item);
		if (item.itemWidth > m_width)
			m_width = item.itemWidth;
		m_rects[i].left = 0;
		m_rects[i].right = item.itemWidth;
		m_rects[i].top = i ? m_rects[i - 1].bottom : 0;
		m_rects[i].bottom = m_rects[i].top + item.itemHeight;
		if (!m_last && i > m_first && m_rects[i].bottom - m_rects[m_first].top >= g_ShlGlobals->m_place.GetHeight())
			m_last = i;
	}
	if (!m_last)
		m_last = m_count - 1;
	for (i = 0; i < m_count; i++)
		m_rects[i].right = m_width;
	int width = m_frameX + m_width;
	int height = m_frameY + m_rects[m_last].bottom - m_rects[m_first].top;
	if (width + m_x > g_ShlGlobals->m_place.right)
		m_x = g_ShlGlobals->m_place.right - width;
	if (m_y + height > g_ShlGlobals->m_place.bottom)
		m_y = g_ShlGlobals->m_place.bottom - height;
	if (m_x < 0)
		m_x = 0;
	if (m_y < -(m_frameY / 2))
		m_y = -(m_frameY / 2);
	MoveWindow(window, m_x, m_y, width, height, TRUE);
	RECT inner;
	GetClientRect(window, &inner);
}

void WinMenu::GetMenuMouseLoc(POINT &point, HWND window, unsigned int message, long lParam)
{
	if (message == WM_MOUSEMOVE) {
		point.x = LOWORD(lParam);
		point.y = HIWORD(lParam);
	} else {
		GetCursorPos(&point);
		ScreenToClient(window, &point);
	}
}

void WinMenu::FlashMenu(HWND window)
{
	if (m_selected >= 0) {
		HDC dc = GetDC(window);
		HGDIOBJ font = SelectObject(dc, GetStockObject(DEFAULT_GUI_FONT));
		SetTextColor(dc, GetSysColor(COLOR_MENUTEXT));
		SetBkColor(dc, GetSysColor(COLOR_MENU));
		DRAWITEMSTRUCT item;
		item.CtlType = ODT_MENU;
		item.CtlID = 0;
		item.itemID = m_items[m_selected].wID;
		item.itemAction = ODA_DRAWENTIRE;
		item.itemState = ODS_SELECTED;
		item.hwndItem = 0;
		item.hDC = dc;
		item.rcItem = m_rects[m_selected];
		OffsetRect(&item.rcItem, -m_rects[m_first].left, -m_rects[m_first].top);
		item.itemData = 0;
		item.itemState = ODS_SELECTED | ODS_GRAYED;
		DoHandleEvents(m_owner, WM_DRAWITEM, 0, (long)&item);
		DWORD end = GetTickCount() + 140;
		while (GetTickCount() < end)
			;
		item.itemState = ODS_SELECTED;
		DoHandleEvents(m_owner, WM_DRAWITEM, 0, (long)&item);
		SelectObject(dc, font);
		ReleaseDC(window, dc);
	}
}

void WinMenu::PrepareMenuPaint(HDC dc)
{
	HDC to = CreateCompatibleDC(dc);
	HBITMAP bitmap = CreateCompatibleBitmap(dc, m_width, m_rects[m_last].bottom - m_rects[m_first].top);
	HGDIOBJ old = SelectObject(to, bitmap);
	HGDIOBJ font = SelectObject(to, GetStockObject(DEFAULT_GUI_FONT));
	SetTextColor(to, GetSysColor(COLOR_MENUTEXT));
	SetBkColor(to, GetSysColor(COLOR_MENU));
	for (int i = m_first; i <= m_last; i++) {
		DRAWITEMSTRUCT item;
		item.CtlType = ODT_MENU;
		item.CtlID = 0;
		item.itemID = m_items[i].wID;
		item.itemAction = ODA_DRAWENTIRE;
		item.itemState = i == m_selected ? ODS_SELECTED : 0;
		item.hwndItem = 0;
		item.hDC = to;
		item.rcItem = m_rects[i];
		OffsetRect(&item.rcItem, -m_rects[m_first].left, -m_rects[m_first].top);
		item.itemData = 0;
		if (m_items[i].fState & MFS_DISABLED)
			item.itemState |= ODS_GRAYED;
		DoHandleEvents(m_owner, WM_DRAWITEM, 0, (long)&item);
	}
	BitBlt(dc, 0, 0, m_width, m_rects[m_last].bottom - m_rects[m_first].top, to, 0, 0, SRCCOPY);
	SelectObject(to, font);
	SelectObject(to, old);
	DeleteDC(to);
	DeleteObject(bitmap);
}

long WinMenu::DoMenuWndProc(HWND window, unsigned int message, unsigned int wParam, long lParam)
{
	static int supressNextMouseMove = 0;
	static int firstTime = 1;
	static POINT originalPt;

	switch (message) {
	case WM_CREATE:
		m_selectedOld = m_selected = -1;
		firstTime = 1;
		break;
	case WM_PAINT:
		if (!m_closing) {
			PAINTSTRUCT paint;
			BeginPaint(window, &paint);
			PrepareMenuPaint(paint.hdc);
			EndPaint(window, &paint);
		}
		break;
	case WM_ACTIVATEAPP:
		m_selected = -1;
		EndMenu(window);
		return 0;
	case WM_NCHITTEST: {
		long result = DefWindowProc(window, message, wParam, lParam);
		if (result >= HTLEFT && result <= HTBORDER)
			return HTBORDER;
		return result;
	}
	case WM_DESTROY:
		dprintf("CLOSING menu hWnd");
		ReleaseCapture();
		SafeDeleteVector(m_rects);
		SafeDeleteVector(m_items);
		if (m_messageHook) {
			UnhookWindowsHookEx(m_messageHook);
			m_messageHook = 0;
		}
		if (m_keyHook) {
			UnhookWindowsHookEx(m_keyHook);
			m_keyHook = 0;
		}
		break;
	case WM_LBUTTONDOWN:
	case WM_LBUTTONUP:
	case WM_RBUTTONDOWN:
	case WM_RBUTTONUP:
		if (originalPt.x != LOWORD(lParam) || originalPt.y != HIWORD(lParam)) {
			if (m_selected >= 0 && (m_items[m_selected].fState & MFS_DISABLED))
				MessageBeep((UINT)-1);
			else
				EndMenu(window);
		}
		return 0;
	case WM_KEYDOWN:
		switch (wParam) {
		case VK_MENU:
		case VK_ESCAPE:
			m_selected = -1;
			EndMenu(window);
			return 0;
		case VK_DOWN:
			m_selectedOld = m_selected;
			m_selected++;
			if (m_selected >= m_count)
				m_selected = 0;
			if (m_selected < m_first) {
				m_last += m_selected - m_first;
				m_first = m_selected;
			}
			if (m_selected > m_last) {
				m_first += m_selected - m_last;
				m_last = m_selected;
			}
			supressNextMouseMove = 1;
			MeasureMenu(window);
			break;
		case VK_UP:
			m_selectedOld = m_selected;
			m_selected--;
			if (m_selected < 0)
				m_selected = m_count - 1;
			if (m_selected < m_first) {
				m_last += m_selected - m_first;
				m_first = m_selected;
			}
			if (m_selected > m_last) {
				m_first += m_selected - m_last;
				m_last = m_selected;
			}
			supressNextMouseMove = 1;
			MeasureMenu(window);
			break;
		}
		break;
	case WM_CHAR:
		if (wParam == VK_RETURN) {
			if (m_selected >= 0 && (m_items[m_selected].fState & MFS_DISABLED)) {
				MessageBeep((UINT)-1);
				return 0;
			}
			EndMenu(window);
			return 0;
		}
		break;
	case WM_TIMER:
		if (wParam != 0x107e)
			break;
	case WM_MOUSEMOVE:
		if (firstTime) {
			if (message != WM_TIMER) {
				firstTime = 0;
				originalPt.x = LOWORD(lParam);
				originalPt.y = HIWORD(lParam);
			}
			break;
		}
		if (supressNextMouseMove) {
			supressNextMouseMove = 0;
			break;
		}
		if (!m_closing) {
			int selected = -1;
			POINT point;
			GetMenuMouseLoc(point, window, message, lParam);
			bool isOnlyTime = false;
			if (message == WM_TIMER)
				isOnlyTime = true;
			if (m_first > 0) {
				RECT edge = m_rects[m_first];
				edge.top = g_ShlGlobals->m_place.top;
				edge.bottom = edge.top + 12;
				if (PtInRect(&edge, point)) {
					m_first--;
					m_last--;
					dprintf("scrolling menu UP");
					GetMenuMouseLoc(point, window, message, lParam);
					isOnlyTime = false;
				}
			}
			if (m_last < m_count - 1) {
				RECT edge = m_rects[m_last];
				edge.bottom = g_ShlGlobals->m_place.bottom;
				edge.top = edge.bottom - 12;
				if (PtInRect(&edge, point)) {
					m_first++;
					m_last++;
					dprintf("scrolling menu DOWN");
					GetMenuMouseLoc(point, window, message, lParam);
					isOnlyTime = false;
				}
			}
			if (!isOnlyTime) {
				point.y += m_rects[m_first].top;
				for (int i = m_first; i <= m_last; i++)
					if (PtInRect(&m_rects[i], point)) {
						selected = i;
						break;
					}
				if (selected != m_selected) {
					m_selectedOld = m_selected;
					m_selected = selected;
					MeasureMenu(window);
				}
			}
		}
		break;
	}
	return DefWindowProc(window, message, wParam, lParam);
}

long WinMenu::DoMenuKeyboardHookProc(int code, unsigned int wParam, long lParam)
{
	if (code < 0)
		return CallNextHookEx(m_keyHook, code, wParam, lParam);
	if (!(lParam & 0x80000000)) {
		if (wParam == VK_RETURN) {
			SendMessage(m_window, WM_CHAR, wParam, 0);
			return 1;
		}
		SendMessage(m_window, WM_KEYDOWN, wParam, lParam);
		return 1;
	}
	return 0;
}

long WinMenu::DoMenuGetMessageHookProc(int code, unsigned int wParam, long lParam)
{
	if (code < 0)
		return CallNextHookEx(m_messageHook, code, wParam, lParam);
	MSG *message = (MSG *)lParam;
	if (message->hwnd != m_window) {
		switch (message->message) {
		case WM_LBUTTONDOWN:
		case WM_RBUTTONDOWN:
		case WM_NCLBUTTONDOWN:
		case WM_NCRBUTTONDOWN:
			if (message->hwnd == m_owner) {
				m_selected = -1;
				EndMenu(m_window);
			}
			break;
		}
	}
	return 0;
}

// guessed
inline BOOL GetItem(HMENU menu, int i, MENUITEMINFO &info, UINT mask)
{
	info.fMask = mask;
	info.cbSize = sizeof(info);
	return GetMenuItemInfo(menu, i, TRUE, &info);
}

void WinMenu::KillMenuIfNeeded()
{
	HMENU menus[2] = { m_gotoMenu, m_userMenu };
	m_texts.SetNull();
	for (int i = 0; i < 2; i++) {
		HMENU menu = menus[i];
		if (menu) {
			MENUITEMINFO info;
			memset(&info, 0, sizeof(info));
			for (int j = 0; GetItem(menu, j, info, MIIM_CHECKMARKS); j++) {
				if (info.hbmpChecked)
					DeleteObject(info.hbmpChecked);
				if (info.hbmpUnchecked)
					DeleteObject(info.hbmpUnchecked);
			}
			DestroyMenu(menu);
		}
	}
	m_gotoMenu = 0;
	m_userMenu = 0;
	if (m_menu) {
		DestroyMenu(m_menu);
		m_menu = 0;
	}
}

HMENU WinMenu::GetGotoMenu(unsigned int id)
{
	if (id >= c_GotoUser && id <= c_GotoLast)
		return m_userMenu;
	return m_gotoMenu;
}

inline BOOL GetItemText(HMENU menu, int i, MENUITEMINFO &info, UINT mask, char *text, int size)
{
	info.fMask = mask;
	info.cbSize = sizeof(info);
	info.dwTypeData = text;
	info.cch = size;
	return GetMenuItemInfo(menu, i, TRUE, &info);
}

void WinMenu::BuildGotoMenu()
{
	int travelAt = 0, homeAt = 0;
	int rows = (g_ShlGlobals->m_place.GetHeight() - 350) / 30;
	int homeRows = rows / 2;
	int travelRows = rows - homeRows;
	bool isMoreHome = false, isMoreTravel = false;
	char indent[50];
	char text[256];
	GetPetzString(0x1c08, indent, sizeof(indent));
	KillMenuIfNeeded();
	m_menu = LoadMenu(g_ShlGlobals->m_instance, MAKEINTRESOURCE(122));
	m_gotoMenu = GetSubMenu(m_menu, 0);
	m_userMenu = CreateMenu();
	if (!m_gotoMenu || !m_userMenu) {
		sprintf(XApex::theirErrorParamString1, "%ld", 122);
#line 1603
		PETZ_THROW(5);
	}
	MENUITEMINFO info;
	int i;
	memset(&info, 0, sizeof(info));
	for (i = 0; GetItemText(m_gotoMenu, i, info, MIIM_ID | MIIM_TYPE, text, sizeof(text)); i++) {
		if (info.fType & MFT_SEPARATOR) {
			info.wID = c_GotoLine;
			info.fMask = MIIM_STATE | MIIM_ID;
			info.fState = MFS_DISABLED;
			if (homeAt == 0) {
				homeAt = i + 1;
				travelAt = i + 2;
			}
		} else {
			m_texts.Append(mystring(text));
			info.fMask = MIIM_CHECKMARKS | MIIM_TYPE | MIIM_DATA;
			info.hbmpChecked = g_Oberon.LoadAreaIcon(text);
			info.hbmpUnchecked = 0;
			info.dwItemData = m_texts.GetSize() - 1;
			info.fType = MFT_OWNERDRAW;
			info.cch = 0;
			if (info.wID == c_GotoUserMenu) {
				info.hSubMenu = m_userMenu;
				info.fMask |= MIIM_SUBMENU;
			}
		}
		info.cbSize = sizeof(info);
		SetMenuItemInfo(m_gotoMenu, i, TRUE, &info);
	}
	int home = 0, travel = 0;
	for (i = 0; i < DownloadInfo::s_DownloadedArea.GetSize(); i++) {
		const LoadInfo &scene = DownloadInfo::s_DownloadedArea[i];
		if (!g_Oberon.GetArea(scene.m_baseName)->GetIsNeeded() || strcmp(scene.m_baseName, "Family Room") == 0) {
			if (!(scene.m_flags & 0x20)) {
				if (!(scene.m_flags & 0x40))
					home++;
				else
					travel++;
			}
		}
	}
	if (home <= homeRows) {
		if (travel > rows - home) {
			travel = rows - home;
			isMoreTravel = true;
		}
	} else if (travel <= travelRows) {
		if (home > rows - travel) {
			home = rows - travel;
			isMoreHome = true;
		}
	} else {
		home = homeRows;
		travel = travelRows;
		isMoreHome = true;
		isMoreTravel = true;
	}
	for (i = 0; i < DownloadInfo::s_DownloadedArea.GetSize(); i++) {
		const LoadInfo &scene = DownloadInfo::s_DownloadedArea[i];
		if (!g_Oberon.GetArea(scene.m_baseName)->GetIsNeeded() || strcmp(scene.m_baseName, "Family Room") == 0) {
			if (!(scene.m_flags & 0x20)) {
				m_texts.Append(mystring(scene.m_baseName));
				info.fMask = MIIM_STATE | MIIM_ID | MIIM_CHECKMARKS | MIIM_TYPE | MIIM_DATA;
				info.fType = MFT_OWNERDRAW;
				info.fState = 0;
				info.hbmpChecked = g_Oberon.LoadAreaIcon(scene.m_baseName);
				info.hbmpUnchecked = 0;
				info.dwItemData = m_texts.GetSize() - 1;
				info.cch = 0;
				info.cbSize = sizeof(info);
				if (!(scene.m_flags & 0x40)) {
					if (home) {
						info.wID = c_GotoHome + homeAt;
						InsertMenuItem(m_gotoMenu, homeAt, TRUE, &info);
						home--;
						homeAt++;
						travelAt++;
					}
				} else if (travel) {
					info.wID = c_GotoTravel + travelAt;
					InsertMenuItem(m_gotoMenu, travelAt, TRUE, &info);
					travel--;
					travelAt++;
				}
			}
		}
	}
	if (isMoreHome) {
		homeAt--;
		GetItem(m_gotoMenu, homeAt, info, MIIM_ID | MIIM_DATA);
		sprintf(text, "%s%s", indent, "Home Scenes...");
		m_texts[info.dwItemData] = text;
		memset(&info, 0, sizeof(info));
		info.fMask = MIIM_ID | MIIM_CHECKMARKS;
		info.wID = c_GotoHomeMore;
		info.hbmpChecked = g_Oberon.LoadAreaIcon("Home Scenes");
		info.hbmpUnchecked = 0;
		info.cbSize = sizeof(info);
		SetMenuItemInfo(m_gotoMenu, homeAt, TRUE, &info);
	}
	if (isMoreTravel) {
		travelAt--;
		GetItem(m_gotoMenu, travelAt, info, MIIM_ID | MIIM_DATA);
		sprintf(text, "%s%s", indent, "Travel Scenes...");
		m_texts[info.dwItemData] = text;
		memset(&info, 0, sizeof(info));
		info.fMask = MIIM_ID | MIIM_CHECKMARKS;
		info.wID = c_GotoTravelMore;
		info.hbmpChecked = g_Oberon.LoadAreaIcon("Travel Scenes");
		info.hbmpUnchecked = 0;
		info.cbSize = sizeof(info);
		SetMenuItemInfo(m_gotoMenu, travelAt, TRUE, &info);
	}
	if (DownloadInfo::s_DownloadedUserArea.m_files.GetSize() > 0) {
		for (i = 0; i < min(rows, DownloadInfo::s_DownloadedUserArea.m_files.GetSize()); i++) {
			mystring name = DownloadInfo::s_DownloadedUserArea.GetUserAreaName(i);
			m_texts.Append(name);
			info.fMask = MIIM_STATE | MIIM_ID | MIIM_CHECKMARKS | MIIM_TYPE | MIIM_DATA;
			info.fType = MFT_OWNERDRAW;
			info.wID = c_GotoUser + i;
			info.fState = 0;
			info.hbmpChecked = g_Oberon.LoadAreaIcon(name);
			info.hbmpUnchecked = 0;
			info.dwItemData = m_texts.GetSize() - 1;
			info.cch = 0;
			info.cbSize = sizeof(info);
			InsertMenuItem(m_userMenu, i, TRUE, &info);
		}
		if (DownloadInfo::s_DownloadedUserArea.m_files.GetSize() > rows) {
			GetItem(m_userMenu, rows - 1, info, MIIM_ID | MIIM_DATA);
			sprintf(text, "%s%s", indent, "Custom Scenes...");
			m_texts[info.dwItemData] = text;
			memset(&info, 0, sizeof(info));
			info.fMask = MIIM_ID | MIIM_CHECKMARKS;
			info.wID = c_GotoUserMore;
			info.fState = 0;
			info.hbmpChecked = g_Oberon.LoadAreaIcon("Custom Scenes");
			info.hbmpUnchecked = 0;
			info.cbSize = sizeof(info);
			SetMenuItemInfo(m_userMenu, rows - 1, TRUE, &info);
		}
	} else {
		GetPetzString(0x1c0c, text, sizeof(text));
		info.fMask = MIIM_STATE | MIIM_ID | MIIM_TYPE | MIIM_DATA;
		info.wID = c_NoUserScenes;
		info.fType = MFT_STRING;
		info.fState = MFS_DISABLED;
		info.dwTypeData = text;
		info.cch = strlen(text);
		info.cbSize = sizeof(info);
		InsertMenuItem(m_userMenu, 0, TRUE, &info);
	}
}

const char *WinMenu::GetMenuText(int id)
{
	MENUITEMINFO info;
	info.fMask = MIIM_ID | MIIM_DATA;
	info.cbSize = sizeof(info);
	GetMenuItemInfo(GetGotoMenu(id), id, FALSE, &info);
	return m_texts[info.dwItemData];
}

void WinMenu::SetAreaByMenuText(int id)
{
	if (id != c_GotoHomeMore && id != c_GotoTravelMore && id != c_GotoUserMore) {
		char name[256];
		strcpy(name, GetMenuText(id));
		int length = strlen(name);
		strcat(name, "Trn");
		if (!g_Oberon.GetArea(name))
			name[length] = 0;
		g_Oberon.SetHere(name);
	} else
		DoGotoCustomSceneDialog(id);
}

void WinMenu::SetGotoMenuEnableState()
{
	HMENU menus[2] = { m_gotoMenu, m_userMenu };
	const char *here = g_Oberon.m_0004->m_loadInfo.m_baseName;
	if (strcmp(here, "Fullscreen") == 0 || strcmp(here, "Active Background") == 0)
		here = "Desktop";
	MENUITEMINFO info;
	memset(&info, 0, sizeof(info));
	for (int i = 0; i < 2; i++) {
		HMENU menu = menus[i];
		for (int j = 0; GetItem(menu, j, info, MIIM_STATE | MIIM_ID | MIIM_DATA); j++) {
			int differs = strcmp(m_texts[info.dwItemData], here);
			if (differs == 0 || (info.fState & MFS_DISABLED) && info.wID != c_NoUserScenes) {
				info.fMask = MIIM_STATE;
				info.cbSize = sizeof(info);
				info.fState = differs == 0 ? MFS_DISABLED : MFS_ENABLED;
				SetMenuItemInfo(menu, j, TRUE, &info);
			}
		}
	}
}
