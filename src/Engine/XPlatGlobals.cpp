// What the whole program shares: its settings, kept in the registry, its libraries and the bar that shows how far
// the start has come. And the search for files. Names of functions and classes true, of fields and variables guessed.
#include "PetzCommon.h"
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "Oberon.h"
#include "PetzMatch.h"
#include "ShlGlobals.h"
#include "SSvGlobals.h"
#include "DlgGlobals.h"
#include "CDataFile.h"
#include "CMouseTrap.h"
#include "DownloadInfo.h"
#include "FindFiles.h"
#include "PetzIcons.h"
#include "PetzInfo.h"
#include "XDrawPort.h"
#include "XSecure.h"

void GetPetzString(int id, char *text, unsigned int size);

// guessed names, true numbers
#define TEXT_WALLPAPER 0x1b5a
#define TEXT_USER_NAME 0x1c02

extern RECT theGasGuageRect;

CShlGlobals *g_ShlGlobals = 0;
CSSvGlobals *g_SSvGlobals = 0;
CDlgGlobals *g_DlgGlobals = 0;

FindFiles::FindFiles()
{
}

FindFiles::~FindFiles()
{
}

bool FindFiles::FoundFileProgress(const char *directory)
{
	return true;
}

bool FindFiles::FoundAFile(const char *path, const char *name)
{
	return true;
}

void FindFiles::Find(const char *directory, const char *pattern, int depth)
{
	strcpy(m_directory, directory);
	strcpy(m_pattern, pattern);
	StSaveCurrentDirectory saved;
	m_files.m_size = 0;
	if (!_FindFiles(directory, "", pattern, depth))
		m_files.m_size = 0;
}

void FindFiles::GetFoundFile(int i, char *text)
{
	strcpy(text, m_files[i].m_path);
	strcat(text, m_files[i].m_name);
}

void FindFiles::GetFoundFileName(int i, char *text)
{
	strcpy(text, m_files[i].m_name);
}

void FindFiles::GetFoundFileRelativePath(int i, char *text)
{
	strcpy(text, m_files[i].m_path);
}

bool FindFiles::_FindFiles(const char *directory, const char *relative, const char *pattern, int depth)
{
	WIN32_FIND_DATA data;
	char path[MAX_PATH], current[MAX_PATH], sub[MAX_PATH], fullPath[MAX_PATH];
	FoundFile file;
	const char *p;
	strcpy(path, directory);
	strcat(path, relative);
	if (path[0] == '\\' || path[0] == '/')
		p = CShlGlobals::MakeFullPath(path, fullPath);
	else
		p = path;
	if (!FoundFileProgress(p))
		return false;
	if (*p && !SetCurrentDirectory(p))
		return true;
	HANDLE find = FindFirstFile(pattern, &data);
	if (find != INVALID_HANDLE_VALUE) {
		do {
			strcpy(file.m_name, data.cFileName);
			strcpy(file.m_path, relative);
			GetCurrentDirectory(sizeof(current), current);
			if (FoundAFile(file.m_path, file.m_name))
				m_files.Append(file);
			SetCurrentDirectory(current);
		} while (FindNextFile(find, &data));
		FindClose(find);
	}
	if (depth > 0) {
		HANDLE find = FindFirstFile("*.*", &data);
		if (find != INVALID_HANDLE_VALUE) {
			do {
				if (data.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY && data.cFileName[0] != '.') {
					sprintf(sub, "%s%s\\", relative, data.cFileName);
					if (!_FindFiles(directory, sub, pattern, depth - 1)) {
						FindClose(find);
						return false;
					}
				}
			} while (FindNextFile(find, &data));
		}
		FindClose(find);
	}
	return true;
}

CShlGlobals::CShlGlobals(HINSTANCE instance) : m_00(false), m_debugToMono(false), m_fastRender(false),
	m_veryFastRender(false), m_keypressDebug(false), m_voiceTestData(false), m_profileInfo(false),
	m_debugScreenSaver(false), m_testExceptions(false), m_hyperMode(false), m_showSliderBrain(false),
	m_showGoals(false), m_showEmotions(false), m_showPaletteRamp(false), m_longevity(false), m_noPetsInSSV(false),
	m_10(false), m_noXCursor(false), m_cprintfChannels(-1), m_18(false), m_searchFilesFirst(false),
	m_searchResourcesFirst(false), m_searchDefault(true), m_firstTimeRun(true), m_conceptions(0),
	m_firstLaunched(time(0)), m_28(false), m_29(false), m_2a(false), m_2b(false), m_2c(false), m_2d(false),
	m_2e(false), m_30(1), m_34(0x44000007), m_shellMode((EShlMode)2), m_runMode((ERunMode)2),
	m_lastRunMode((ERunMode)-1), m_280(2), m_displayDC(0), m_screenDepth(0), m_2c4(false), m_2c8(0),
	m_mouseTrap(0), m_timesRun(0), m_launched(0), m_lastLaunched(0), m_isNewDay(false), m_360(0), m_364(0),
	m_368(0), m_gasGaugeOn(0), m_gasGaugeEnd(0), m_gasGaugeCount(0), m_autoSavePhotos(false),
	m_photoHasBackground(false), m_cameraMovieMode(false), m_maxMovies(210), m_380(true), m_381(true),
	m_382(false), m_coverMouseHole(false), m_noHosts(false), m_wantBannerHelp(true), m_wantDoorLocked(false),
	m_startFullscreen(false), m_494(false), m_paintCan(0), m_49c(0), m_instance(instance), m_4bc(0), m_menu(0),
	m_cursor(0), m_window(0), m_soundWindow(0), m_4d0(0), m_4d4(0), m_dialogs(0), m_4dc(false), m_6dd(false),
	m_popupMenu(0), m_savedDirectory(0)
{
	memset(m_rootPath, 0, sizeof(m_rootPath));
	memset(m_programName, 0, sizeof(m_programName));
	memset(m_userName, 0, sizeof(m_userName));
	m_displayDC = CreateIC("DISPLAY", 0, 0, 0);
	m_288.SetNull();
	m_288.right = GetDeviceCaps(m_displayDC, HORZRES);
	m_288.bottom = GetDeviceCaps(m_displayDC, VERTRES);
	RECT place;
	SystemParametersInfo(SPI_GETWORKAREA, 0, &place, 0);
	m_place = MakeRect(place.left, place.top, place.right, place.bottom);
	m_screenDepth = GetDeviceCaps(m_displayDC, BITSPIXEL);
	m_screen.SetNull();
	m_2bc.x = 0;
	m_2bc.y = 0;
	m_48c.x = 0;
	m_48c.y = 0;
	m_2d0.SetNull();
	m_2da.SetNull();
	m_2e4.SetNull();
	m_2ee.SetNull();
	m_mouse.SetNull();
	m_petsInPlaypen.SetNull();
	m_launched = time(0);
	m_lastLaunched = time(0);
	m_368 = ((rand() >> 2) % 10 + 15) * 14;
	m_wallpaper[0] = 0;
	memset(m_version, 0, sizeof(m_version));
	memset(m_5dd, 0, sizeof(m_5dd));
	m_mouseTrap = new CMouseTrap;
	GetModuleFileName(m_instance, m_rootPath, sizeof(m_rootPath));
	strcpy(m_programName, m_rootPath);
	if (strrchr(m_rootPath, '\\'))
		*strrchr(m_rootPath, '\\') = 0;
	if (m_rootPath[0])
		m_savedDirectory = new StSaveCurrentDirectory(m_rootPath);
}

CShlGlobals::~CShlGlobals()
{
	SafeDelete(m_mouseTrap);
	if (m_menu) {
		DestroyMenu(m_menu);
		m_menu = 0;
	}
	if (m_displayDC) {
		DeleteDC(m_displayDC);
		m_displayDC = 0;
	}
	if (m_popupMenu) {
		DestroyMenu(m_popupMenu);
		m_popupMenu = 0;
	}
	for (int i = 0; i < m_libraries.m_size; i++)
		if (m_libraries[i] != m_instance)
			FreeLibrary(m_libraries[i]);
	m_libraries.SetNull();
	for (i = 0; i < m_soundLibraries.m_size; i++)
		FreeLibrary(m_soundLibraries[i]);
	m_soundLibraries.SetNull();
	SafeDelete(m_savedDirectory);
}

const XTRect<int, long> &CShlGlobals::SetShlRect(const XTRect<int, long> &rect)
{
	m_screen = rect;
	m_screen.ZeroBase();
	XDrawPort *port = XDrawPort::theirScreenDrawPort;
	if (port) {
		port->m_size = XTSize<int, long>(Width(m_screen), Height(m_screen));
		port->m_rowBytes = (port->m_size.x + 3) & ~3;
		port->m_byteCount = port->m_rowBytes * port->m_size.y;
	}
	return m_screen;
}

HMENU CShlGlobals::LoadPopupMenu(int id)
{
	if (m_popupMenu)
		DestroyMenu(m_popupMenu);
	m_popupMenu = LoadMenu(m_instance, MAKEINTRESOURCE(id));
	m_popupMenu = GetSubMenu(m_popupMenu, 0);
	return m_popupMenu;
}

// 0x44000007 is 4.00.00g 7
void CShlGlobals::MakeVersionString(char *text, int version)
{
	unsigned int major = HIBYTE(HIWORD(version));
	sprintf(text, "%d.%02d.%02d", major & 0xf, LOBYTE(HIWORD(version)), HIBYTE(LOWORD(version)));
	unsigned int stage = HIBYTE(HIWORD(version)) >> 4;
	if (stage) {
		char build[12];
		sprintf(build, " %d", LOBYTE(LOWORD(version)));
		switch (stage) {
		case 1: build[0] = 'd'; break;
		case 2: build[0] = 'a'; break;
		case 3: build[0] = 'b'; break;
		case 4: build[0] = 'g'; break;
		default: build[0] = '?'; break;
		}
		strcat(text, build);
	}
}

const char *CShlGlobals::MakeFullPath(const char *path, char *fullPath)
{
	static char _buf[MAX_PATH];
	if (!fullPath)
		fullPath = _buf;
	strcpy(fullPath, g_ShlGlobals && g_ShlGlobals->m_rootPath[0] ? g_ShlGlobals->m_rootPath : ".");
	if (path[0] == '.')
		strcat(fullPath, path + 1);
	else if (path[0] == '\\') {
		if (path[1] == '\\')
			strcpy(fullPath, path);
		else
			strcat(fullPath, path);
	} else if (path[0] && path[1] == ':')
		strcpy(fullPath, path);
	else {
		strcat(fullPath, "\\");
		strcat(fullPath, path);
	}
	return fullPath;
}

// The last two are not used any more: guessed the range of versions that is taken.
HINSTANCE CShlGlobals::LoadAndCheckLibrary(const char *name, bool dataOnly, long, long)
{
	if (g_ShlGlobals)
		g_ShlGlobals->UpdateInitGasGuage();
	char path[MAX_PATH];
	MakeFullPath(name, path);
	HINSTANCE library;
	if (dataOnly)
		library = LoadLibraryEx(path, 0, LOAD_LIBRARY_AS_DATAFILE);
	else
		library = LoadLibrary(path);
	if (library && !dataOnly) {
		FARPROC getVersion = GetProcAddress(library, "GetDLLVersion");
		if (!getVersion) {
			FreeLibrary(library);
			SafeStringCopy(XApex::theirErrorParamString1, name, 1023);
#line 0x24e
			PETZ_THROW(10);
		}
	}
	return library;
}

void CShlGlobals::LoadGlobalsNeededForSSV()
{
	MakeVersionString(m_version, m_34);
	GetPetzString(TEXT_WALLPAPER, m_wallpaper, sizeof(m_wallpaper));
	g_DataFile.GetInstCString("Playpen Wallpaper", m_wallpaper, sizeof(m_wallpaper), false);
	g_DataFile.SetInstCString("Petz Root Path", m_rootPath);
	g_DataFile.SetInstCString("Petz Full Program Name", m_programName);
}

// Guessed name, as in WinMain32.cpp. The same test starts both groups of settings and the dialog settings.
inline bool IsTrial() { return g_ShlGlobals && !g_ShlGlobals->m_30; }

// Guessed, as for XTimestamp in VeterinaryInfo.cpp.
static inline int DayOfYear(const time_t &time) { return localtime(&time)->tm_yday; }

void CShlGlobals::LoadGlobals()
{
	LoadGlobalsNeededForSSV();
	m_28 = true;
	m_shellMode = (EShlMode)2;
	LoadResourcesAndInitMode();
	PetzIcons::s_Self.Init();
	PetzText::s_Self.Init();
	g_DataFile.GetInstData("First Time Run", &m_firstTimeRun, sizeof(m_firstTimeRun), REG_BINARY, false);
	g_DataFile.GetInstData("Number Conceptions", &m_conceptions, sizeof(m_conceptions), REG_BINARY, false);
	g_DataFile.GetInstData("Time First Launched", &m_firstLaunched, sizeof(m_firstLaunched), REG_BINARY, false);
	g_DataFile.GetInstData("Number Times Run", &m_timesRun, sizeof(m_timesRun), REG_BINARY, false);
	if (m_firstTimeRun)
		m_368 = 14;
	if (!IsTrial()) {
		g_DataFile.GetInstData("Auto Save Photos", &m_autoSavePhotos, sizeof(m_autoSavePhotos), REG_BINARY, false);
		g_DataFile.GetInstData("Photo Has Background", &m_photoHasBackground, sizeof(m_photoHasBackground), REG_BINARY, false);
		g_DataFile.GetInstData("Camera Movie Mode", &m_cameraMovieMode, sizeof(m_cameraMovieMode), REG_BINARY, false);
		g_DataFile.GetInstData("Max Number Movies", &m_maxMovies, sizeof(m_maxMovies), REG_BINARY, false);
		g_DataFile.GetInstData("Play Sound Effects", &m_380, sizeof(m_380), REG_BINARY, false);
		g_DataFile.GetInstData("Play Area Sounds", &m_381, sizeof(m_381), REG_BINARY, false);
		g_DataFile.GetInstData("Only Sound in Front", &m_382, sizeof(m_382), REG_BINARY, false);
		g_DataFile.GetInstData("Cover Mouse Hole", &m_coverMouseHole, sizeof(m_coverMouseHole), REG_BINARY, false);
		g_DataFile.GetInstData("No Hosts in Scene", &m_noHosts, sizeof(m_noHosts), REG_BINARY, false);
		g_DataFile.GetInstData("Want Banner Help", &m_wantBannerHelp, sizeof(m_wantBannerHelp), REG_BINARY, false);
		g_DataFile.GetInstData("Want Door Locked", &m_wantDoorLocked, sizeof(m_wantDoorLocked), REG_BINARY, false);
		g_DataFile.GetInstData("Start in Fullscreen", &m_startFullscreen, sizeof(m_startFullscreen), REG_BINARY, false);
		g_DataFile.GetInstData("Pets in Playpen", m_petsInPlaypen.m_data, sizeof(m_petsInPlaypen), REG_BINARY, false);
		GetPetzString(TEXT_USER_NAME, m_userName, sizeof(m_userName));
		g_DataFile.GetInstCString("Last User Name Entered", m_userName, sizeof(m_userName), false);
		g_DataFile.SetInstData("Run Mode", &m_runMode, sizeof(m_runMode), REG_BINARY);
		g_DataFile.GetInstData("Last Run Mode", &m_lastRunMode, sizeof(m_lastRunMode), REG_BINARY, false);
	}
	m_debugToMono = g_DataFile.GetInstPFBool("Debug To Mono", true, true);
	m_keypressDebug = g_DataFile.GetInstPFBool("Keypress Debug Stuff", false, true);
	m_fastRender = g_DataFile.GetInstPFBool("Fast Render", false, true);
	m_veryFastRender = g_DataFile.GetInstPFBool("Very Fast Render", false, true);
	m_voiceTestData = g_DataFile.GetInstPFBool("VRec Test Data", false, true);
	m_profileInfo = g_DataFile.GetInstPFBool("Profile Info", false, true);
	m_debugScreenSaver = g_DataFile.GetInstPFBool("Debug Screen Saver", false, true);
	m_testExceptions = g_DataFile.GetInstPFBool("Test Exceptions", false, true);
	m_hyperMode = g_DataFile.GetInstPFBool("Hyper Mode", false, true);
	m_showSliderBrain = g_DataFile.GetInstPFBool("Show Slider Brain", false, true);
	m_showGoals = g_DataFile.GetInstPFBool("Show Goals", false, true);
	m_showEmotions = g_DataFile.GetInstPFBool("Show Emotions", false, true);
	m_showPaletteRamp = g_DataFile.GetInstPFBool("Show Palette Ramp", false, true);
	m_longevity = g_DataFile.GetInstPFBool("Longevity", false, true);
	m_noPetsInSSV = g_DataFile.GetInstPFBool("No Pets in SSV", false, true);
	m_noXCursor = g_DataFile.GetInstPFBool("No XCursor", false, true);
	m_searchFilesFirst = g_DataFile.GetInstPFBool("Search Files First", false, true);
	m_searchResourcesFirst = g_DataFile.GetInstPFBool("Search Resources First", false, true);
	m_searchDefault = g_DataFile.GetInstPFBool("Search Default", true, true);
	m_cprintfChannels = -1;
	g_DataFile.GetInstData("Cprintf Channels", &m_cprintfChannels, sizeof(m_cprintfChannels), REG_BINARY, false);
	m_10 = false;
	DownloadInfo::LoadAll();
	if (!IsTrial()) {
		g_DataFile.GetInstData("Time Last Launched", &m_lastLaunched, sizeof(m_lastLaunched), REG_BINARY, false);
		m_isNewDay = DayOfYear(m_launched) != DayOfYear(m_lastLaunched);
		PetzInfo::LoadAdoptedPets();
		g_DataFile.SetInstData("Time Last Launched", &m_launched, sizeof(m_launched), REG_BINARY);
	}
	UpdateSearchOrder();
}

// exactly one of the three is to be set
void CShlGlobals::UpdateSearchOrder()
{
	if ((m_searchFilesFirst != false) + (m_searchDefault != false) + (m_searchResourcesFirst != false) != 1) {
		m_searchFilesFirst = false;
		m_searchResourcesFirst = false;
		m_searchDefault = true;
	}
	if (m_searchFilesFirst)
		m_18 = true;
	else if (m_searchResourcesFirst)
		m_18 = false;
	else
		m_18 = false;
}

void CShlGlobals::LoadResourcesAndInitMode()
{
	struct { const char *name; HINSTANCE library; } resources[3] = {
		{ "\\Resource\\Petz 4 Rez.dll", 0 },
		{ "\\Resource\\Dogz 4 Rez.dll", 0 },
		{ "\\Resource\\Catz 4 Rez.dll", 0 },
	};
	const char *sounds[3] = {
		"\\Resource\\Petz 4 Snd.dll",
		"\\Resource\\Dogz 4 Snd.dll",
		"\\Resource\\Catz 4 Snd.dll",
	};
	for (int i = 0; i < 3; i++) {
		HINSTANCE library = LoadAndCheckLibrary(resources[i].name, true, -1, -1);
		if (library)
			m_libraries.Append(library);
		resources[i].library = library;
	}
	if (!resources[0].library) {
		SafeStringCopy(XApex::theirErrorParamString1, resources[0].name, 1023);
#line 0x346
		PETZ_THROW(6);
	}
	if (!resources[1].library && !resources[2].library) {
		SafeStringCopy(XApex::theirErrorParamString1, resources[rand() & 4 ? 1 : 2].name, 1023);
#line 0x34a
		PETZ_THROW(6);
	}
	if (resources[1].library && resources[2].library)
		m_runMode = (ERunMode)2;
	else if (resources[1].library)
		m_runMode = (ERunMode)1;
	else
		m_runMode = (ERunMode)0;
	for (i = 0; i < 3; i++) {
		HINSTANCE library = LoadAndCheckLibrary(sounds[i], true, -1, -1);
		if (library)
			m_soundLibraries.Append(library);
	}
	m_libraries.Trim();
	m_soundLibraries.Trim();
}

void CShlGlobals::SaveGlobals()
{
	bool isValid = true;
	g_DataFile.SetInstCString("Petz Root Path", m_rootPath);
	g_DataFile.SetInstCString("Petz Full Program Name", m_programName);
	if (m_firstTimeRun) {
		char serial[13];
		if (g_ShlGlobals->m_runMode != 0) {
			serial[0] = 0;
			g_DataFile.GetInstData("Serial Number Dogz", serial, sizeof(serial), REG_BINARY, false);
			isValid = isValid && XSecure::ValidRetailSerialNumber(serial, (ERunMode)1);
		}
		if (g_ShlGlobals->m_runMode != 1) {
			serial[0] = 0;
			g_DataFile.GetInstData("Serial Number Catz", serial, sizeof(serial), REG_BINARY, false);
			isValid = isValid && XSecure::ValidRetailSerialNumber(serial, (ERunMode)0);
		}
		if (isValid) {
			m_firstTimeRun = false;
			g_DataFile.SetInstData("First Time Run", &m_firstTimeRun, sizeof(m_firstTimeRun), REG_BINARY);
		}
	}
	g_DataFile.SetInstData("Number Conceptions", &m_conceptions, sizeof(m_conceptions), REG_BINARY);
	g_DataFile.SetInstData("Time First Launched", &m_firstLaunched, sizeof(m_firstLaunched), REG_BINARY);
	g_DataFile.SetInstData("Number Times Run", &m_timesRun, sizeof(m_timesRun), REG_BINARY);
	if (g_ShlGlobals && g_ShlGlobals->m_30 && g_ShlGlobals->m_2c) {
		g_DataFile.SetInstData("Auto Save Photos", &m_autoSavePhotos, sizeof(m_autoSavePhotos), REG_BINARY);
		g_DataFile.SetInstData("Photo Has Background", &m_photoHasBackground, sizeof(m_photoHasBackground), REG_BINARY);
		g_DataFile.SetInstData("Camera Movie Mode", &m_cameraMovieMode, sizeof(m_cameraMovieMode), REG_BINARY);
		g_DataFile.SetInstData("Max Number Movies", &m_maxMovies, sizeof(m_maxMovies), REG_BINARY);
		g_DataFile.SetInstData("Play Sound Effects", &m_380, sizeof(m_380), REG_BINARY);
		g_DataFile.SetInstData("Play Area Sounds", &m_381, sizeof(m_381), REG_BINARY);
		g_DataFile.SetInstData("Only Sound in Front", &m_382, sizeof(m_382), REG_BINARY);
		g_DataFile.SetInstData("Cover Mouse Hole", &m_coverMouseHole, sizeof(m_coverMouseHole), REG_BINARY);
		g_DataFile.SetInstData("No Hosts in Scene", &m_noHosts, sizeof(m_noHosts), REG_BINARY);
		g_DataFile.SetInstData("Want Banner Help", &m_wantBannerHelp, sizeof(m_wantBannerHelp), REG_BINARY);
		g_DataFile.SetInstData("Want Door Locked", &m_wantDoorLocked, sizeof(m_wantDoorLocked), REG_BINARY);
		g_DataFile.SetInstData("Start in Fullscreen", &m_startFullscreen, sizeof(m_startFullscreen), REG_BINARY);
		g_DataFile.SetInstCString("Playpen Wallpaper", m_wallpaper);
		g_DataFile.SetInstCString("Last User Name Entered", m_userName);
		g_DataFile.SetInstData("Last Run Mode", &m_runMode, sizeof(m_runMode), REG_BINARY);
		SavePetsLeftOut();
	}
}

void CShlGlobals::SavePetsLeftOut()
{
	pfvector<AlpoSprite *, const char *> pets;
	if (m_2d || !g_ShlGlobals || !g_ShlGlobals->m_30 || !g_ShlGlobals->m_2c)
		return;
	PetzMatch(eMatchAll).ScreenList(g_Oberon.m_sprites, pets, false);
	int n = 0;
	for (int i = 0; i < pets.GetSize(); i++)
		if (!pets[i]->GetIsDependent() && !pets[i]->GetIsBehindPetDoor()) {
			m_petsInPlaypen[n++] = pets[i]->GetID();
		}
	for (i = n; i < 4; i++)
		m_petsInPlaypen[i] = 0;
	g_DataFile.SetInstData("Pets in Playpen", m_petsInPlaypen.m_data, sizeof(m_petsInPlaypen), REG_BINARY);
}

CSSvGlobals::CSSvGlobals() : m_mode(0), m_slideDelay(20), m_08(true), m_useWallpaper(false), m_0a(false), m_saver(0),
	m_10(false), m_showcaseMessage(true), m_12(false), m_adopted(0)
{
}

CSSvGlobals::~CSSvGlobals()
{
}

void CSSvGlobals::LoadGlobals()
{
	g_DataFile.GetInstData("SSV Mode", &m_mode, sizeof(m_mode), REG_BINARY, false);
	g_DataFile.GetInstData("SSV Slide Delay", &m_slideDelay, sizeof(m_slideDelay), REG_BINARY, false);
	g_DataFile.GetInstData("SSV Play Sound", &m_08, sizeof(m_08), REG_BINARY, false);
	g_DataFile.GetInstData("SSV Use Wallpaper", &m_useWallpaper, sizeof(m_useWallpaper), REG_BINARY, false);
	g_DataFile.GetInstData("SSV Showcase Msg", &m_showcaseMessage, sizeof(m_showcaseMessage), REG_BINARY, false);
	g_SSvGlobals->SetNumAdoptedPetz();
}

void CSSvGlobals::SaveGlobals()
{
	g_DataFile.SetInstData("SSV Num Adopted", &m_adopted, sizeof(m_adopted), REG_BINARY);
	g_DataFile.SetInstData("SSV Showcase Msg", &m_showcaseMessage, sizeof(m_showcaseMessage), REG_BINARY);
}

int CSSvGlobals::SetNumAdoptedPetz()
{
	int n = PetzInfo::s_AdoptedPetPetzInfo.m_size;
	for (int i = 0; i < PetzInfo::s_AdoptedPetPetzInfo.m_size; i++) {
		if (PetzInfo::s_AdoptedPetPetzInfo[i]->GetIsDependent())
			n -= 2;
		if (PetzInfo::s_AdoptedPetPetzInfo[i]->m_5bb8c)
			n--;
	}
	if (n < 0)
		n = 0;
	g_DataFile.SetInstData("SSV Num Adopted", &n, sizeof(n), REG_BINARY);
	m_adopted = n;
	return n;
}

CDlgGlobals::CDlgGlobals() : m_gasGaugeWindow(0), m_24(0), m_28(false), m_29(false), m_maxAutoSavePhotos(256),
	m_30(false), m_dialogs(0), m_38(0), m_intro(0), m_60(false), m_61(false), m_confirmWebLaunch(true),
	m_warnUsedNametag(true), m_168(false), m_169(false), m_16a(false), m_warnMonitor(true), m_16c(true),
	m_16d(true), m_16e(true), m_16f(true), m_warnMakingPet(true), m_warnPerformance(true), m_warnWorkspace(true),
	m_warnNoBreed(true), m_174(true), m_175(true), m_176(true)
{
	m_splash.left = 0;
	m_splash.top = 0;
	m_splash.right = 0;
	m_splash.bottom = 0;
	m_familyTree.left = 100;
	m_familyTree.top = 100;
	m_familyTree.right = 600;
	m_familyTree.bottom = 600;
	m_photoDialog.SetNull();
	m_makeStarter.SetNull();
}

CDlgGlobals::~CDlgGlobals()
{
	if (m_intro) {
		FreeLibrary(m_intro);
		m_intro = 0;
	}
}

void CDlgGlobals::LoadGlobals()
{
	g_DataFile.GetInstData("Max Auto Save Photos", &m_maxAutoSavePhotos, sizeof(m_maxAutoSavePhotos), REG_BINARY, false);
	g_DataFile.GetInstData("Photo Dialog Position", &m_photoDialog, sizeof(m_photoDialog), REG_BINARY, false);
	g_DataFile.GetInstData("Make Starter Position", &m_makeStarter, sizeof(m_makeStarter), REG_BINARY, false);
	g_DataFile.GetInstData("Family Tree Position", &m_familyTree, sizeof(m_familyTree), REG_BINARY, false);
	g_DataFile.GetInstData("Confirm Web Launch", &m_confirmWebLaunch, sizeof(m_confirmWebLaunch), REG_BINARY, false);
	g_DataFile.GetInstData("Warn Used Nametag", &m_warnUsedNametag, sizeof(m_warnUsedNametag), REG_BINARY, false);
	g_DataFile.GetInstData("Warn About Monitor", &m_warnMonitor, sizeof(m_warnMonitor), REG_BINARY, false);
	g_DataFile.GetInstData("Warn About Sound Init", &m_16c, sizeof(m_16c), REG_BINARY, false);
	g_DataFile.GetInstData("Warn About No ACM", &m_16d, sizeof(m_16d), REG_BINARY, false);
	g_DataFile.GetInstData("Warn About Bad ACM", &m_16e, sizeof(m_16e), REG_BINARY, false);
	g_DataFile.GetInstData("Warn About 8Bit Sound", &m_16f, sizeof(m_16f), REG_BINARY, false);
	g_DataFile.GetInstData("Warn About Making Pet", &m_warnMakingPet, sizeof(m_warnMakingPet), REG_BINARY, false);
	g_DataFile.GetInstData("Warn About Performance", &m_warnPerformance, sizeof(m_warnPerformance), REG_BINARY, false);
	g_DataFile.GetInstData("Warn About Workspace", &m_warnWorkspace, sizeof(m_warnWorkspace), REG_BINARY, false);
	g_DataFile.GetInstData("Warn About No Breed", &m_warnNoBreed, sizeof(m_warnNoBreed), REG_BINARY, false);
	g_DataFile.GetInstData("Warn About No Breed", &m_174, sizeof(m_174), REG_BINARY, false);
	g_DataFile.GetInstData("Warn About No Voice Rec", &m_175, sizeof(m_175), REG_BINARY, false);
	g_DataFile.GetInstData("Warn About No Family Model", &m_176, sizeof(m_176), REG_BINARY, false);
	if (!IsTrial()) {
		m_intro = g_ShlGlobals->LoadAndCheckLibrary("\\Resource\\Intro Retail.dll", false, -1, 0x4000000);
		if (!m_intro) {
			SafeStringCopy(XApex::theirErrorParamString1, "\\Resource\\Intro Retail.dll", 1023);
#line 0x53e
			PETZ_THROW(6);
		}
	}
	strcpy(m_photoPath, g_ShlGlobals->m_rootPath);
	strcat(m_photoPath, "\\PetzPix\\");
}

void CDlgGlobals::SaveGlobals()
{
	g_DataFile.SetInstData("Max Auto Save Photos", &m_maxAutoSavePhotos, sizeof(m_maxAutoSavePhotos), REG_BINARY);
	g_DataFile.SetInstData("Photo Dialog Position", &m_photoDialog, sizeof(m_photoDialog), REG_BINARY);
	g_DataFile.SetInstData("Make Starter Position", &m_makeStarter, sizeof(m_makeStarter), REG_BINARY);
	g_DataFile.SetInstData("Family Tree Position", &m_familyTree, sizeof(m_familyTree), REG_BINARY);
	g_DataFile.SetInstData("Confirm Web Launch", &m_confirmWebLaunch, sizeof(m_confirmWebLaunch), REG_BINARY);
	g_DataFile.SetInstData("Warn Used Nametag", &m_warnUsedNametag, sizeof(m_warnUsedNametag), REG_BINARY);
	g_DataFile.SetInstData("Warn About Monitor", &m_warnMonitor, sizeof(m_warnMonitor), REG_BINARY);
	g_DataFile.SetInstData("Warn About Sound Init", &m_16c, sizeof(m_16c), REG_BINARY);
	g_DataFile.SetInstData("Warn About No ACM", &m_16d, sizeof(m_16d), REG_BINARY);
	g_DataFile.SetInstData("Warn About Bad ACM", &m_16e, sizeof(m_16e), REG_BINARY);
	g_DataFile.SetInstData("Warn About 8Bit Sound", &m_16f, sizeof(m_16f), REG_BINARY);
	g_DataFile.SetInstData("Warn About Making Pet", &m_warnMakingPet, sizeof(m_warnMakingPet), REG_BINARY);
	g_DataFile.SetInstData("Warn About Performance", &m_warnPerformance, sizeof(m_warnPerformance), REG_BINARY);
	g_DataFile.SetInstData("Warn About Workspace", &m_warnWorkspace, sizeof(m_warnWorkspace), REG_BINARY);
	g_DataFile.SetInstData("Warn About No Breed", &m_warnNoBreed, sizeof(m_warnNoBreed), REG_BINARY);
	g_DataFile.SetInstData("Warn About No Breed", &m_174, sizeof(m_174), REG_BINARY);
	g_DataFile.SetInstData("Warn About No Voice Rec", &m_175, sizeof(m_175), REG_BINARY);
	g_DataFile.SetInstData("Warn About No Family Model", &m_176, sizeof(m_176), REG_BINARY);
}

void NewGlobals(HINSTANCE instance)
{
	g_ShlGlobals = new CShlGlobals(instance);
	g_SSvGlobals = new CSSvGlobals;
	g_DlgGlobals = new CDlgGlobals;
}

void CShlGlobals::BeginInitGasGuage()
{
	g_ShlGlobals->m_gasGaugeOn = 1;
	g_ShlGlobals->m_gasGaugeCount = 0;
	int end;
	switch (g_ShlGlobals->m_280) {
	case 0:
		end = 506;
		break;
	case 1:
		end = 506;
		break;
	case 2:
		end = 578;
		break;
	default:
		end = 578;
		break;
	}
	dprintf("default chosen value is %d", end);
	g_ShlGlobals->m_gasGaugeEnd = g_DataFile.GetInstPFInt("Num Inits", end, false);
	if (g_SSvGlobals->m_10) {
		MSG message;
		while (PeekMessage(&message, 0, WM_KEYFIRST, WM_KEYLAST, PM_REMOVE)) {}
		while (PeekMessage(&message, 0, WM_MOUSEFIRST, WM_MOUSELAST, PM_REMOVE)) {}
	}
}

void CShlGlobals::EndInitGasGuage()
{
	dprintf("gas gauge count is %d", g_ShlGlobals->m_gasGaugeCount);
	g_DataFile.SetInstPFInt("Num Inits", g_ShlGlobals->m_gasGaugeCount);
	g_ShlGlobals->m_gasGaugeOn = 0;
}

void CShlGlobals::UpdateInitGasGuage()
{
	static POINT orgCursorPos = { -1, -1 };
	static RECT thePrevGasGuageRect;
	if (!g_ShlGlobals || !g_ShlGlobals->m_gasGaugeOn)
		return;
	if (orgCursorPos.x < 0 && orgCursorPos.y < 0)
		GetCursorPos(&orgCursorPos);
	g_ShlGlobals->m_gasGaugeCount++;
	if (g_ShlGlobals->m_gasGaugeEnd <= 0)
		return;
	if (g_SSvGlobals->m_10) {
		MSG message;
		if (PeekMessage(&message, 0, WM_KEYFIRST, WM_KEYLAST, PM_REMOVE) ||
			PeekMessage(&message, 0, WM_LBUTTONDOWN, WM_MOUSELAST, PM_REMOVE)) {
			cprintf(4, "### Early abort: from key or mouse down");
			throw eSSEarlyAbort;
		}
		if (PeekMessage(&message, 0, WM_MOUSEMOVE, WM_MOUSEMOVE, PM_REMOVE)) {
			POINT place;
			GetCursorPos(&place);
			if (abs(orgCursorPos.x - place.x) >= 2 || abs(orgCursorPos.y - place.y) >= 2) {
				cprintf(4, "### Early abort: from WM_MOUSEMOVE");
				throw eSSEarlyAbort;
			}
		}
	}
	RECT rect;
	GetClientRect(g_DlgGlobals->m_gasGaugeWindow, &rect);
	rect = theGasGuageRect;
	rect.right = rect.left + (rect.right - rect.left) * g_ShlGlobals->m_gasGaugeCount / g_ShlGlobals->m_gasGaugeEnd;
	if (rect.right != thePrevGasGuageRect.right) {
		thePrevGasGuageRect = rect;
		rect = theGasGuageRect;
		rect.left--;
		rect.right++;
		if (g_SSvGlobals->m_10)
			OffsetRect(&rect, g_DlgGlobals->m_splash.left, g_DlgGlobals->m_splash.top);
		InvalidateRect(g_DlgGlobals->m_gasGaugeWindow, &rect, FALSE);
		UpdateWindow(g_DlgGlobals->m_gasGaugeWindow);
	}
}
