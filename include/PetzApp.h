// The program itself. Names of classes, functions and of the variable true, of fields and parameters guessed.
#ifndef PETZAPP_H
#define PETZAPP_H

#include "PfVector.h"

class PetModule;
class AlpoSprite;

// something the shell is to do between two pictures
class ShellRequest {
public:
	ShellRequest(int kind = -1) { m_kind = kind; }

	// Names guessed. Proven that the fields are read through functions: HandleShlRequests and HandleTrackPopupMenu.
	int GetKind() const { return m_kind; }
	HMENU GetMenu() const { return (HMENU)m_4; }
	int GetId() const { return m_8; }
	AlpoSprite *GetSprite() const { return (AlpoSprite *)m_c; }

	int m_kind;			// 0x0
	int m_4, m_8, m_c;		// size of the class true
};

// Called with every tick of the timer. Name of the class true, of the function guessed; nothing in the exe is one.
class WMTimerClient {
public:
	virtual void DoTimer() = 0;
};

class PetzApp {
public:
	class CommandList : public pfvector<ShellRequest, const char *> {
	public:
		CommandList() : pfvector<ShellRequest, const char *>(1) {}
		void Push(const ShellRequest &);
	};
	enum ECMDLine { eCMDLine_none, eCMDLine_screenSaver, eCMDLine_fullscreen };	// names of the values guessed

	PetzApp();
	~PetzApp();
	void SetWantToQuit();
	bool Init(HINSTANCE instance, char *commandLine, int show);
	void Cleanup();
	int Run();
	void DoDrawFrame();
	void HandleShlRequests();
	void PrepareDrawFrame(bool isNew);
	long DoWndProc(HWND window, UINT message, UINT wParam, long lParam);
	long TheDefWindowProc(HWND window, UINT message, UINT wParam, long lParam);
	void DoWM_TIMER();
	void DoWM_CREATE(HWND window);
	void DoWM_USER_BRING2FRONT();
	void DoWM_QUERYNEWPALETTE();
	void DoWM_PALETTECHANGED(HWND window, UINT wParam);
	void DoWM_ACTIVATEAPP(UINT isActive);
	bool DoWM_INITMENUPOPUP(HMENU menu, UINT place);
	bool DoWM_COMMAND(HWND window, int id, long lParam);
	void DoVoiceRec(int id);
	void DoIDM_WEB_PUBLISHER();
	void DoIDM_WEB_FUNPACK();
	bool DoWM_PAINT(HWND window);
	bool DoWM_ERASEBKGND(HWND window, HDC dc);
	void DoWM_DISPLAYCHANGE(long size);
	bool DoWM_CLOSE(HWND window);
	void DoWM_DESTROY(HWND window);
	void DoWM_SIZE(HWND window, UINT type, int width, int height);
	void DoWM_MOVE(HWND window);
	void DoWM_LBUTTONDBLCLK(HWND window);
	void DoWM_RBUTTONDBLCLK(HWND window);
	void DoWM_LBUTTONDOWN(HWND window);
	void DoWM_RBUTTONDOWN(HWND window);
	void DoWM_LBUTTONUP(HWND window);
	void DoWM_RBUTTONUP(HWND window);
	void DoWM_KEYDOWN(HWND window, UINT key, long lParam);
	void DoWM_KEYUP(HWND window, UINT key);
	void GetClientRectGlobal(HWND window, RECT *rect, int isNormal) const;
	bool CheckPrevVersionsOfPetz(char *commandLine) const;
	bool IsACopyOfPetz4AlreadyRunning() const;
	void DontSavePetsInPetSpriteDestructor() const;
	void GoToWeb(int id);
	void HandleShlRequest_Photo();
	void HandleTrackPopupMenu(const ShellRequest &request);
	void CheckLanguageLockout() const;
	void CheckAppFileName() const;
	ECMDLine ParseCommandLine(char *commandLine) const;
	bool ZapRegistry() const;
	void RegisterWindowClass();
	void CreateMainWindow();
	void InitMenus();
	void SetInitArea(ECMDLine) const;

	pfvector_safe<WMTimerClient *> m_timerClients;	// 0x00
	int m_state;			// 0x0c  1: settings loaded, 2: running
	bool m_drawing;			// 0x10  while the picture is made
	bool m_wantToQuit;		// 0x11
	ErrorType m_error;		// 0x14  that ended the program
	DWORD m_thread;			// 0x18
	PetModule *m_petModule;		// 0x1c
	CommandList m_commands;		// 0x20
	bool m_leftButton;		// 0x2c  left mouse button down
	bool m_rightButton;		// 0x2d
	bool m_leftDouble;		// 0x2e  double click
	bool m_rightDouble;		// 0x2f
	HMENU m_fileMenu;		// 0x30  first menu of the bar
	HMENU m_playMenu;		// 0x34  the second
	HMENU m_petzMenu;		// 0x38  the third; the next but one are its parts
	HMENU m_voiceMenu;		// 0x3c  the sixth
	HMENU m_colorMenu;		// 0x40
	HMENU m_spayMenu;		// 0x44
	HMENU m_copyMenu;		// 0x48
	HMENU m_returnMenu;		// 0x4c
	HMENU m_renameMenu;		// 0x50
	HMENU m_profileMenu;		// 0x54
	HWND m_window;			// 0x58  out of sight, the title in the bar of Windows
	HACCEL m_accelerators;		// 0x5c
	bool m_isInIntro;		// 0x60  while the dialog at the start is shown
};

extern PetzApp g_PetzApp;

#endif
