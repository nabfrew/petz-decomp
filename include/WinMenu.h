// The menu of the main window and those that pop up. Names of the class and its functions true, of fields guessed.
#ifndef WINMENU_H
#define WINMENU_H

#include "PfVector.h"
#include "MyString.h"

class WinMenu {
public:
	WinMenu(HINSTANCE);
	~WinMenu();
	long DoHandleEvents(HWND, unsigned int, unsigned int, long);
	long DoWMMenuSelect(HWND, unsigned int, long);
	long DoWMMeasureItem(HWND, unsigned int, long) const;
	long DoWMDrawItem(HWND, unsigned int, long) const;
	long DoWMDrawItemGotoMenu(HWND, unsigned int, long) const;
	int BitmapBlt(HDC__ *, int, int, HBITMAP__ *, unsigned long, int, bool) const;
	HBITMAP__ *CreateMonoDitheredMask(int, int) const;
	void PFEnablePopupMenu();
	int PFTrackPopupMenu(HMENU__ *, unsigned int, int, int, int, HWND, const tagRECT *);
	void EndMenu(HWND);
	void MeasureMenu(HWND);
	void GetMenuMouseLoc(tagPOINT &, HWND, unsigned int, long);
	void FlashMenu(HWND);
	void PrepareMenuPaint(HDC__ *);
	long DoMenuWndProc(HWND, unsigned int, unsigned int, long);
	long DoMenuKeyboardHookProc(int, unsigned int, long);
	long DoMenuGetMessageHookProc(int, unsigned int, long);
	void KillMenuIfNeeded();
	HMENU__ *GetGotoMenu(unsigned int);
	void BuildGotoMenu();
	const char *GetMenuText(int);
	void SetAreaByMenuText(int);
	void SetGotoMenuEnableState();
	static WinMenu * s_Self;

	HBRUSH m_back;		// 0x00  the colour of a menu
	HBRUSH m_backSelected;	// 0x04
	HBRUSH m_lampOn;	// 0x08  for the small field in front of an entry
	HBRUSH m_lampOff;	// 0x0c
	HBITMAP m_dither;	// 0x10  every second point
	HBITMAP m_arrow;	// 0x14  resource 507, drawn over the whole entry
	bool m_registered;	// 0x18  the class of the window
	RECT *m_rects;		// 0x1c  of the entries, one below the other
	MENUITEMINFO *m_items;	// 0x20
	int m_count;		// 0x24
	int m_first;		// 0x28  the first entry that is seen
	int m_last;		// 0x2c
	int m_width;		// 0x30
	HWND m_owner;		// 0x34
	HWND m_window;		// 0x38
	int m_closing;		// 0x3c
	int m_selected;		// 0x40  -1: none
	int m_selectedOld;	// 0x44
	int m_x, m_y;		// 0x48
	int m_frameX, m_frameY;	// 0x50  the window without its inner part
	UINT m_timer;		// 0x58
	HMENU m_gotoMenu;	// 0x5c
	HMENU m_menu;		// 0x60  that m_gotoMenu is a part of
	HMENU m_userMenu;	// 0x64  the scenes that the player made
	int m_textHeight;	// 0x68
	pfvector<mystring, const char *> m_texts;	// 0x6c
	HHOOK m_messageHook;	// 0x78
	HHOOK m_keyHook;	// 0x7c
	char m_80[4];		// 0x80  not known
};

#endif
