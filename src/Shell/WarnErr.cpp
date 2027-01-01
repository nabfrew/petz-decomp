#include "PetzCommon.h"
#include "ShlGlobals.h"
#include "DlgGlobals.h"
#include "SSvGlobals.h"
#include "PetzApp.h"
#include "WarnErr.h"
#include <stdarg.h>

void InitPetzDialogPalette(HWND);

ErrorType WarnErr::s_ErrorIndex;
int WarnErr::s_ErrorCaptionID;
int WarnErr::s_ErrorPrologID;
unsigned int WarnErr::s_ErrorStyle;
bool *WarnErr::s_ShutOff;

// guessed: the first of the texts for the values of ErrorType
#define ERROR_TEXTS 0x15df

int WarnErr::DoErrorMessage(unsigned int captionID, unsigned int prologID, unsigned int style, bool clear)
{
	char caption[256];
	char format[512];
	char prolog[1024];
	char text[1024];
	if (!g_ShlGlobals || g_ShlGlobals->m_2b || (g_SSvGlobals && g_SSvGlobals->m_10))
		return -1;
	LoadString(g_ShlGlobals->m_instance, captionID, caption, sizeof(caption));
	LoadString(g_ShlGlobals->m_instance, prologID, prolog, sizeof(prolog));
	LoadString(g_ShlGlobals->m_instance, XApex::theirError + ERROR_TEXTS, format, sizeof(format));
	sprintf(text, format, XApex::theirErrorParamString1, XApex::theirErrorParamString2);
	strcat(prolog, text);
	g_ShlGlobals->m_dialogs++;
	g_PetzApp.m_leftButton = false;
	g_PetzApp.m_rightButton = false;
	if (g_DlgGlobals)
		g_DlgGlobals->m_dialogs++;
	int result = MessageBox(0, prolog, caption, style | MB_TASKMODAL);
	g_ShlGlobals->m_dialogs--;
	if (clear)
		XApex::ClearError();
	return result;
}

int WarnErr::CantRunMessage()
{
	return DoErrorMessage(0x157c, 0x157d, MB_TOPMOST | MB_ICONSTOP, true);
}

int WarnErr::EngineErrorMessage()
{
	if (s_ErrorIndex && !XApex::theirError)
		XApex::theirError = s_ErrorIndex;
	return DoErrorMessage(s_ErrorCaptionID, s_ErrorPrologID, s_ErrorStyle, true);
}

int WarnErr::WarningMessage(ErrorType error, unsigned int caption, unsigned int prolog, unsigned int style, bool clear)
{
	XApex::theirError = error;
	XApex::theirErrorParamString1[0] = 0;
	XApex::theirErrorParamString2[0] = 0;
	if (g_PetzApp.m_drawing) {
		s_ErrorCaptionID = caption;
		s_ErrorPrologID = prolog;
		if (style == WARNERR_DEFAULT_STYLE)
			style = 0;
		s_ErrorStyle = style;
		g_PetzApp.m_commands.Push(ShellRequest(6));
		s_ErrorIndex = XApex::theirError;
		return -2;
	}
	return DoErrorMessage(caption, prolog, style == WARNERR_DEFAULT_STYLE ? MB_ICONSTOP : style, clear);
}

int WarnErr::WarningMessageNumber(ErrorType error, int number, unsigned int caption, unsigned int prolog,
	unsigned int style, bool clear)
{
	XApex::theirError = error;
	sprintf(XApex::theirErrorParamString1, "%d", number);
	XApex::theirErrorParamString2[0] = 0;
	if (g_PetzApp.m_drawing) {
		s_ErrorCaptionID = caption;
		s_ErrorPrologID = prolog;
		if (style == WARNERR_DEFAULT_STYLE)
			style = 0;
		s_ErrorStyle = style;
		s_ErrorIndex = XApex::theirError;
		g_PetzApp.m_commands.Push(ShellRequest(6));
		return -2;
	}
	return DoErrorMessage(caption, prolog, style == WARNERR_DEFAULT_STYLE ? MB_ICONSTOP : style, clear);
}

int WarnErr::WarningMessageString(ErrorType error, const char *string, unsigned int caption, unsigned int prolog,
	unsigned int style, bool clear)
{
	XApex::theirError = error;
	SafeStringCopy(XApex::theirErrorParamString1, string, sizeof(XApex::theirErrorParamString1) - 1);
	XApex::theirErrorParamString2[0] = 0;
	if (g_PetzApp.m_drawing) {
		s_ErrorCaptionID = caption;
		s_ErrorPrologID = prolog;
		if (style == WARNERR_DEFAULT_STYLE)
			style = 0;
		s_ErrorStyle = style;
		g_PetzApp.m_commands.Push(ShellRequest(6));
		s_ErrorIndex = XApex::theirError;
		return -2;
	}
	return DoErrorMessage(caption, prolog, style == WARNERR_DEFAULT_STYLE ? MB_ICONSTOP : style, clear);
}

int WarnErr::WarningMessageString2(ErrorType error, const char *string1, const char *string2, unsigned int caption,
	unsigned int prolog, unsigned int style, bool clear)
{
	XApex::theirError = error;
	SafeStringCopy(XApex::theirErrorParamString1, string1, sizeof(XApex::theirErrorParamString1) - 1);
	SafeStringCopy(XApex::theirErrorParamString2, string2, sizeof(XApex::theirErrorParamString2) - 1);
	if (g_PetzApp.m_drawing) {
		s_ErrorCaptionID = caption;
		s_ErrorPrologID = prolog;
		if (style == WARNERR_DEFAULT_STYLE)
			style = 0;
		s_ErrorStyle = style;
		g_PetzApp.m_commands.Push(ShellRequest(6));
		s_ErrorIndex = XApex::theirError;
		return -2;
	}
	return DoErrorMessage(caption, prolog, style == WARNERR_DEFAULT_STYLE ? MB_ICONSTOP : style, clear);
}

// the controls of dialog 176 beside OK, Yes and No; names guessed
#define DO_NOT_SHOW_AGAIN 0x451
#define MESSAGE_TEXT 0x452

// guessed: which of Windows' styles the dialog was asked for
#define STYLE_YESNO 1
#define STYLE_OKCANCEL 2
#define STYLE_RETRYCANCEL 4
#define STYLE_TOPMOST 8

int __stdcall WarningMessageWithShutoffProc(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam)
{
	static UINT style;
	static HFONT dialogFont;
	RECT rect, place;
	int buttons[4] = { IDYES, IDOK, IDNO, DO_NOT_SHOW_AGAIN };

	switch (message) {
	case WM_INITDIALOG: {
		style = 0;
		if ((lParam & MB_YESNO) == MB_YESNO)
			style |= STYLE_YESNO;
		if ((lParam & MB_OKCANCEL) == MB_OKCANCEL)
			style |= STYLE_OKCANCEL;
		if ((lParam & MB_RETRYCANCEL) == MB_RETRYCANCEL)
			style |= STYLE_RETRYCANCEL;
		if ((lParam & MB_TOPMOST) == MB_TOPMOST)
			style |= STYLE_TOPMOST;
		CheckDlgButton(dialog, DO_NOT_SHOW_AGAIN, BST_UNCHECKED);
		SetDlgItemText(dialog, MESSAGE_TEXT, XApex::theirErrorParamString1);
		SetWindowText(dialog, XApex::theirErrorParamString2);
		if (style & STYLE_TOPMOST)
			SetWindowPos(dialog, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOACTIVATE | SWP_NOMOVE | SWP_NOSIZE);
		if (style & (STYLE_YESNO | STYLE_OKCANCEL | STYLE_RETRYCANCEL))
			ShowWindow(GetDlgItem(dialog, IDOK), SW_HIDE);
		else {
			ShowWindow(GetDlgItem(dialog, IDYES), SW_HIDE);
			ShowWindow(GetDlgItem(dialog, IDNO), SW_HIDE);
		}
		if (style & STYLE_OKCANCEL) {
			SetWindowText(GetDlgItem(dialog, IDYES), "OK");
			SetWindowText(GetDlgItem(dialog, IDNO), "Cancel");
		}
		else if (style & STYLE_RETRYCANCEL) {
			SetWindowText(GetDlgItem(dialog, IDYES), "Retry");
			SetWindowText(GetDlgItem(dialog, IDNO), "Cancel");
		}
		GetClientRect(GetDlgItem(dialog, MESSAGE_TEXT), &rect);
		int height = rect.bottom;
		int width = rect.right;
		HDC dc = GetDC(dialog);
		int mode = SetMapMode(dc, MM_TEXT);
		HGDIOBJ old = SelectObject(dc, dialogFont);
		int needed = DrawText(dc, XApex::theirErrorParamString1, strlen(XApex::theirErrorParamString1), &rect,
			DT_CALCRECT | DT_WORDBREAK);
		SelectObject(dc, old);
		SetMapMode(dc, mode);
		ReleaseDC(dialog, dc);
		rect.right = width;
		rect.bottom += 4;
		int less = height - needed - 4;
		SetWindowPos(GetDlgItem(dialog, MESSAGE_TEXT), 0, 0, 0, rect.right, rect.bottom,
			SWP_NOACTIVATE | SWP_NOZORDER | SWP_NOMOVE);
		GetWindowRect(dialog, &rect);
		SetWindowPos(dialog, 0, 0, 0, rect.right - rect.left, rect.bottom - rect.top - less,
			SWP_NOACTIVATE | SWP_NOZORDER | SWP_NOMOVE);
		for (int i = 0; i < 4; i++) {
			GetWindowRect(GetDlgItem(dialog, buttons[i]), &place);
			ScreenToClient(dialog, (POINT *)&place);
			SetWindowPos(GetDlgItem(dialog, buttons[i]), 0, place.left, place.top - less, 0, 0,
				SWP_NOACTIVATE | SWP_NOZORDER | SWP_NOSIZE);
		}
		return TRUE;
	}
	case WM_SETFONT:
		dialogFont = (HFONT)wParam;
		return FALSE;
	case WM_PAINT:
		InitPetzDialogPalette(dialog);
		return FALSE;
	case WM_COMMAND:
		switch (LOWORD(wParam)) {
		case IDYES:
			if (style & STYLE_RETRYCANCEL)
				wParam = IDRETRY;
			if (style & STYLE_OKCANCEL)
				wParam = IDOK;
		case IDNO:
			if (wParam == IDNO && (style & (STYLE_OKCANCEL | STYLE_RETRYCANCEL)))
				wParam = IDCANCEL;
		case IDOK:
			*WarnErr::s_ShutOff = IsDlgButtonChecked(dialog, DO_NOT_SHOW_AGAIN) == 0;
			CleanEndDialog(dialog, wParam);
			break;
		default:
			return FALSE;
		}
		break;
	case WM_CLOSE:
		*WarnErr::s_ShutOff = IsDlgButtonChecked(dialog, DO_NOT_SHOW_AGAIN) == 0;
		if (style & STYLE_YESNO)
			CleanEndDialog(dialog, IDNO);
		else
			CleanEndDialog(dialog, IDCANCEL);
		return FALSE;
	}
	return FALSE;
}

int WarnErr::EngineWarningWithShutoff(unsigned int style)
{
	if (!MessagesAreOff()) {
		g_ShlGlobals->m_dialogs++;
		g_PetzApp.m_leftButton = false;
		g_PetzApp.m_rightButton = false;
		g_DlgGlobals->m_dialogs++;
		int result = DialogBoxParam(g_ShlGlobals->m_instance, MAKEINTRESOURCE(176), g_ShlGlobals->m_window,
			(DLGPROC)WarningMessageWithShutoffProc, style);
		g_ShlGlobals->m_dialogs--;
		XApex::ClearError();
		return result;
	}
	return -1;
}

int WarnErr::WarningMessageWithShutoff(ErrorType error, unsigned int caption, unsigned int prologID, bool *show,
	unsigned int style, const char *string1, const char *string2, int number)
{
	char text[1024];
	char format[1024];
	char prolog[1024];
	if (!MessagesAreOff()) {
		s_ShutOff = show;
		XApex::theirError = error;
		if (!*show) {
			XApex::ClearError();
			return -1;
		}
		LoadString(g_ShlGlobals->m_instance, prologID, prolog, sizeof(prolog));
		LoadString(g_ShlGlobals->m_instance, XApex::theirError + ERROR_TEXTS, format, sizeof(format));
		if (!string1 && !string2) {
			sprintf(XApex::theirErrorParamString1, "%d", number);
			sprintf(text, format, XApex::theirErrorParamString1);
		}
		else
			sprintf(text, format, string1, string2);
		strcat(prolog, text);
		strcpy(XApex::theirErrorParamString1, prolog);
		LoadString(g_ShlGlobals->m_instance, caption, text, sizeof(text));
		strcpy(XApex::theirErrorParamString2, text);
		if (g_PetzApp.m_drawing) {
			g_PetzApp.m_commands.Push(ShellRequest(7));
			s_ErrorIndex = XApex::theirError;
			return -2;
		}
		return EngineWarningWithShutoff(style);
	}
	return -1;
}

int WarnErr::SmartMessageBox(HWND owner, int textID, int captionID, unsigned int style, ...)
{
	char caption[256];
	char format[512];
	char text[512];
	if (!MessagesAreOff()) {
		if (g_PetzApp.m_drawing)
			return -2;
		LoadString(g_ShlGlobals->m_instance, captionID, caption, sizeof(caption));
		LoadString(g_ShlGlobals->m_instance, textID, format, sizeof(format));
		va_list list;
		va_start(list, style);
		vsprintf(text, format, list);
		va_end(list);
		g_DlgGlobals->m_dialogs++;
		return MessageBox(owner, text, caption, style);
	}
	return -1;
}

int CleanEndDialog(HWND dialog, int result)
{
	RECT rect;
	GetWindowRect(dialog, &rect);
	POINT point;
	point.x = rect.left;
	point.y = rect.top;
	ScreenToClient(g_ShlGlobals->m_window, &point);
	rect.left = point.x;
	rect.top = point.y;
	point.x = rect.right;
	point.y = rect.bottom;
	ScreenToClient(g_ShlGlobals->m_window, &point);
	rect.right = point.x;
	rect.bottom = point.y;
	InvalidateRect(g_ShlGlobals->m_window, &rect, FALSE);
	return EndDialog(dialog, result);
}
