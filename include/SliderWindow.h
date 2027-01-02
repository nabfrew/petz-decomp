// Two windows for the authors: one shows lines of text, one the biorhythms of a pet with sliders.
// Names of classes, functions and statics true, fields guessed.
#ifndef SLIDERWINDOW_H
#define SLIDERWINDOW_H

class CharacterSprite;

BOOL CALLBACK WatchDlgProc(HWND, UINT, WPARAM, LPARAM);
BOOL CALLBACK SliderDlgProc(HWND, UINT, WPARAM, LPARAM);

class WatchWindow {
public:
	WatchWindow();
	~WatchWindow();
	void InitWatchWindow(short number, int top);
	void SetLine(int line, const char *format, ...);
	int GetBottom() const { return m_place.top + Height(m_place); }	// guessed name; the sum is likely: only with it is the rest of InitPetSprite as in the exe

private:
	XTRect<int, long> m_place;	// 0x000
	HWND m_window;			// 0x010
	char m_placeKey[256];		// 0x014
	char m_minimizedKey[256];	// 0x114
};

class SliderWindow {
public:
	SliderWindow();
	~SliderWindow();
	void InitSliderWindow(short dialog, CharacterSprite *sprite, const char *title);
	void UpdateSliders();

	static HWND theirWindow[10];
	static int theirNumWindows;

	CharacterSprite *m_sprite;	// 0x000
	HWND m_window;			// 0x004
	int m_values[100];		// 0x008
	int m_number;			// 0x198
	char m_placeKey[256];		// 0x19c
	char m_minimizedKey[256];	// 0x29c
};

#endif
