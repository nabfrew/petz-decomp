// Pets of the older games are brought into this one: Dogz 1, Catz 1 (two files of settings each), Petz II and Petz 3
// (a file for each pet). Names of functions, constants and variables true, those of locals, parameters and fields guessed.
#include "PetzCommon.h"
#include "XStruct.h"
#include "Sprites.h"
#include "Affinity.h"
#include "PetzMatch.h"
#include "PetzInfo.h"
#include "Personality.h"
#include "VeterinaryInfo.h"
#include "CommentInfo.h"
#include "Genome.h"
#include "XCursor.h"
#include "ShlGlobals.h"
#include "DlgGlobals.h"
#include "SSvGlobals.h"
#include "WarnErr.h"
#include "PetzApp.h"
#include "DownloadInfo.h"
#include "DirSpyTask.h"
#include "Oberon.h"
#include "PetSprite.h"
#include "myistrstream.h"
#include "Import.h"
#include <commdlg.h>
#include <direct.h>
#include <errno.h>
#include <limits.h>

short GetNewSessionID(short id);
void DoHelpThing(bool);
void DoGetUserNameIfNeededDialog();
int __stdcall FilterPetNameProc(HWND window, unsigned int message, unsigned int wParam, long lParam);

// Dogz 1 and Catz 1 had palettes of their own. A coat's colours are the ramps from `first` on.
struct RampInfo {
	int first;
	int size;	// colours in a ramp
	int count;	// ramps
	const XRGBColor_tag *palette;
};

static const XRGBColor_tag c_Dogz1Palette[256] = {
	{ 0x00, 0x00, 0x00 }, { 0x80, 0x00, 0x00 }, { 0x00, 0x80, 0x00 }, { 0x80, 0x80, 0x00 }, { 0x00, 0x00, 0x80 }, { 0x80, 0x00, 0x80 }, { 0x00, 0x80, 0x80 }, { 0xc0, 0xc0, 0xc0 },
	{ 0x9f, 0x60, 0x70 }, { 0xcf, 0xaf, 0xb7 }, { 0xf3, 0xf3, 0xe0 }, { 0xf9, 0xf9, 0xc1 }, { 0xfc, 0xfd, 0x9f }, { 0xfe, 0xfc, 0x90 }, { 0xf4, 0xef, 0xad }, { 0xfe, 0xff, 0x7d },
	{ 0xd8, 0xcc, 0xc4 }, { 0xc3, 0xb9, 0xb2 }, { 0xae, 0xa6, 0xa0 }, { 0x99, 0x93, 0x8e }, { 0x84, 0x80, 0x7c }, { 0x70, 0x6d, 0x6b }, { 0xcf, 0x9a, 0x29 }, { 0xc0, 0x8e, 0x26 },
	{ 0xb0, 0x83, 0x22 }, { 0xa0, 0x77, 0x1f }, { 0x90, 0x6b, 0x1c }, { 0x80, 0x60, 0x19 }, { 0xd4, 0x93, 0x44 }, { 0xca, 0x84, 0x37 }, { 0xbf, 0x75, 0x2a }, { 0xb4, 0x66, 0x1d },
	{ 0xa9, 0x56, 0x10 }, { 0x9f, 0x47, 0x03 }, { 0xe4, 0x3f, 0x09 }, { 0xd3, 0x38, 0x08 }, { 0xc3, 0x32, 0x06 }, { 0xb3, 0x2b, 0x05 }, { 0xa2, 0x25, 0x03 }, { 0x92, 0x1e, 0x02 },
	{ 0x9c, 0x4b, 0x17 }, { 0x8e, 0x44, 0x15 }, { 0x80, 0x3d, 0x12 }, { 0x71, 0x37, 0x10 }, { 0x63, 0x30, 0x0e }, { 0x55, 0x29, 0x0c }, { 0xad, 0x10, 0x02 }, { 0xa1, 0x0e, 0x02 },
	{ 0x95, 0x0d, 0x02 }, { 0x89, 0x0b, 0x02 }, { 0x7d, 0x09, 0x01 }, { 0x71, 0x08, 0x01 }, { 0x38, 0x24, 0x1a }, { 0x46, 0x2a, 0x1b }, { 0x55, 0x30, 0x1d }, { 0x64, 0x37, 0x1f },
	{ 0x73, 0x3d, 0x21 }, { 0x82, 0x44, 0x22 }, { 0x00, 0xe6, 0x00 }, { 0x00, 0xd6, 0x00 }, { 0x00, 0xc6, 0x00 }, { 0x00, 0xb5, 0x00 }, { 0x00, 0xa5, 0x00 }, { 0x00, 0x94, 0x00 },
	{ 0xa9, 0xb3, 0x63 }, { 0x9a, 0xa4, 0x59 }, { 0x8c, 0x94, 0x4f }, { 0x7d, 0x85, 0x44 }, { 0x6e, 0x76, 0x3a }, { 0x5f, 0x66, 0x30 }, { 0xe9, 0xe7, 0x08 }, { 0xdc, 0xd8, 0x0e },
	{ 0xcf, 0xc9, 0x13 }, { 0xc1, 0xba, 0x18 }, { 0xb4, 0xac, 0x1e }, { 0xa7, 0x9d, 0x23 }, { 0xff, 0x00, 0x00 }, { 0xf0, 0x00, 0x00 }, { 0xe0, 0x00, 0x00 }, { 0xd1, 0x00, 0x00 },
	{ 0xc1, 0x00, 0x00 }, { 0xb2, 0x00, 0x00 }, { 0xd9, 0x5a, 0xd0 }, { 0xc6, 0x52, 0xbe }, { 0xb2, 0x4b, 0xac }, { 0x9f, 0x43, 0x9a }, { 0x8c, 0x3b, 0x89 }, { 0x79, 0x33, 0x77 },
	{ 0x1a, 0x8f, 0xb3 }, { 0x17, 0x83, 0xa4 }, { 0x15, 0x77, 0x94 }, { 0x13, 0x6a, 0x85 }, { 0x11, 0x5e, 0x75 }, { 0x0f, 0x52, 0x66 }, { 0x6c, 0x09, 0xd7 }, { 0x5f, 0x08, 0xc0 },
	{ 0x52, 0x06, 0xaa }, { 0x46, 0x05, 0x93 }, { 0x39, 0x03, 0x7c }, { 0x2c, 0x02, 0x65 }, { 0x19, 0x16, 0x16 }, { 0x23, 0x1f, 0x1f }, { 0x2d, 0x28, 0x28 }, { 0x37, 0x31, 0x31 },
	{ 0x42, 0x3a, 0x3a }, { 0x4c, 0x43, 0x43 }, { 0xa3, 0xbe, 0x0d }, { 0xa7, 0xaa, 0x0b }, { 0xac, 0x97, 0x09 }, { 0xb0, 0x83, 0x07 }, { 0xb5, 0x6f, 0x05 }, { 0xb9, 0x5c, 0x04 },
	{ 0x10, 0x79, 0x6d }, { 0x10, 0x69, 0x73 }, { 0x11, 0x59, 0x78 }, { 0x12, 0x49, 0x7e }, { 0x13, 0x39, 0x83 }, { 0x14, 0x29, 0x89 }, { 0xff, 0x33, 0x00 }, { 0xff, 0x4b, 0x00 },
	{ 0xff, 0x64, 0x00 }, { 0xff, 0x7c, 0x00 }, { 0xff, 0x95, 0x00 }, { 0xff, 0xae, 0x00 }, { 0xd6, 0x85, 0xdb }, { 0xbe, 0x97, 0xd1 }, { 0xa5, 0xaa, 0xc7 }, { 0x8d, 0xbc, 0xbd },
	{ 0x74, 0xce, 0xb3 }, { 0x5c, 0xe0, 0xa9 }, { 0x6f, 0x10, 0x00 }, { 0x78, 0x1d, 0x03 }, { 0x81, 0x2a, 0x07 }, { 0x8a, 0x37, 0x0b }, { 0x94, 0x45, 0x0f }, { 0x9d, 0x52, 0x13 },
	{ 0xf7, 0xf7, 0xdd }, { 0xff, 0x00, 0x00 }, { 0xff, 0x00, 0x33 }, { 0xff, 0x00, 0xff }, { 0xff, 0x4d, 0xcc }, { 0xff, 0x4d, 0xff }, { 0xff, 0xb3, 0xcc }, { 0xff, 0xff, 0x00 },
	{ 0x00, 0x00, 0x22 }, { 0x00, 0x00, 0x4d }, { 0x00, 0x00, 0x80 }, { 0x00, 0x00, 0xcc }, { 0x00, 0x00, 0xff }, { 0x00, 0x33, 0x80 }, { 0x00, 0x4d, 0x00 }, { 0x00, 0x66, 0x80 },
	{ 0x00, 0x80, 0x00 }, { 0x00, 0x80, 0x80 }, { 0x00, 0xb3, 0x00 }, { 0x00, 0xff, 0x00 }, { 0x00, 0xff, 0xff }, { 0x09, 0x22, 0x22 }, { 0x0d, 0x26, 0x00 }, { 0x11, 0x6c, 0x00 },
	{ 0x11, 0xd2, 0x00 }, { 0x1a, 0x33, 0xcc }, { 0x1a, 0x33, 0xff }, { 0x1a, 0x66, 0x33 }, { 0x00, 0x00, 0x00 }, { 0x19, 0x19, 0x19 }, { 0x32, 0x32, 0x32 }, { 0x4c, 0x4c, 0x4c },
	{ 0x65, 0x65, 0x65 }, { 0x7f, 0x7f, 0x7f }, { 0x98, 0x98, 0x98 }, { 0xb2, 0xb2, 0xb2 }, { 0xff, 0xff, 0xff }, { 0xf8, 0xfb, 0xff }, { 0xf2, 0xf7, 0xff }, { 0xec, 0xf4, 0xfe },
	{ 0xe6, 0xf0, 0xff }, { 0xe0, 0xec, 0xff }, { 0xda, 0xe9, 0xff }, { 0xd4, 0xe5, 0xff }, { 0x80, 0x80, 0x00 }, { 0x84, 0x87, 0x19 }, { 0x88, 0x8f, 0x32 }, { 0x8c, 0x96, 0x4c },
	{ 0x90, 0x9e, 0x65 }, { 0x94, 0xa5, 0x7f }, { 0x99, 0xad, 0x98 }, { 0x9d, 0xb5, 0xb2 }, { 0x4d, 0x4d, 0x4d }, { 0x4d, 0x66, 0x66 }, { 0x4d, 0x66, 0x99 }, { 0x5e, 0x00, 0x00 },
	{ 0x66, 0x00, 0x33 }, { 0x66, 0x4d, 0xcc }, { 0x66, 0x4d, 0xff }, { 0x80, 0x00, 0x00 }, { 0xff, 0xff, 0xff }, { 0x80, 0x33, 0x33 }, { 0x80, 0x4d, 0x00 }, { 0x80, 0x66, 0x33 },
	{ 0x80, 0x80, 0x00 }, { 0x80, 0x80, 0x80 }, { 0x80, 0x99, 0x33 }, { 0x80, 0x99, 0x66 }, { 0x80, 0x99, 0xcc }, { 0x80, 0x99, 0xff }, { 0x80, 0xcc, 0x00 }, { 0x80, 0xcc, 0x33 },
	{ 0x80, 0xcc, 0x66 }, { 0x80, 0xcc, 0x99 }, { 0x80, 0xcc, 0xcc }, { 0x80, 0xcc, 0xff }, { 0x80, 0xff, 0x00 }, { 0x80, 0xff, 0x33 }, { 0x80, 0xff, 0x66 }, { 0x80, 0xff, 0x99 },
	{ 0x80, 0xff, 0xcc }, { 0x80, 0xff, 0xff }, { 0x8e, 0x9f, 0x9f }, { 0x99, 0x19, 0x99 }, { 0x99, 0x1a, 0x66 }, { 0xa2, 0x00, 0x00 }, { 0xb3, 0x00, 0x33 }, { 0xb3, 0x00, 0xcc },
	{ 0xb3, 0x00, 0xff }, { 0xb3, 0x33, 0xcc }, { 0xb3, 0x33, 0xff }, { 0xb3, 0x66, 0xcc }, { 0xb3, 0x66, 0xff }, { 0xc0, 0xc0, 0xc0 }, { 0xc4, 0x00, 0x00 }, { 0xcc, 0xff, 0xff },
	{ 0xd5, 0xee, 0xd5 }, { 0xe6, 0x00, 0x66 }, { 0xe6, 0x00, 0x99 }, { 0xe6, 0x33, 0x00 }, { 0xe6, 0x33, 0x33 }, { 0xe6, 0x33, 0x66 }, { 0xe6, 0x33, 0x99 }, { 0xe6, 0x66, 0x00 },
	{ 0xe6, 0x66, 0x33 }, { 0xe6, 0x66, 0x66 }, { 0xe6, 0x66, 0x99 }, { 0xe6, 0x99, 0x00 }, { 0xe6, 0x99, 0x33 }, { 0xe6, 0x99, 0x99 }, { 0xe7, 0xd8, 0xdc }, { 0xa0, 0xa0, 0xa4 },
	{ 0x80, 0x80, 0x80 }, { 0xff, 0x00, 0x00 }, { 0x00, 0xff, 0x00 }, { 0xff, 0xff, 0x00 }, { 0x00, 0x00, 0xff }, { 0xff, 0x00, 0xff }, { 0x00, 0xff, 0xff }, { 0xff, 0xff, 0xff },
};

static const XRGBColor_tag c_Catz1Palette[256] = {
	{ 0x00, 0x00, 0x00 }, { 0x80, 0x00, 0x00 }, { 0x00, 0x80, 0x00 }, { 0x80, 0x80, 0x00 }, { 0x00, 0x00, 0x80 }, { 0x80, 0x00, 0x80 }, { 0x00, 0x80, 0x80 }, { 0xc0, 0xc0, 0xc0 },
	{ 0x9f, 0x60, 0x70 }, { 0xcf, 0xaf, 0xb7 }, { 0xf3, 0xf3, 0xe0 }, { 0xf9, 0xf9, 0xc1 }, { 0xfc, 0xfd, 0x9f }, { 0xfe, 0xfc, 0x90 }, { 0xf4, 0xef, 0xad }, { 0xfe, 0xff, 0x7d },
	{ 0x00, 0x00, 0xd4 }, { 0x00, 0x64, 0x11 }, { 0x02, 0xab, 0xea }, { 0x1f, 0xb7, 0x14 }, { 0x40, 0x40, 0x40 }, { 0x46, 0x00, 0xa5 }, { 0x56, 0x2c, 0x05 }, { 0x90, 0x71, 0x3a },
	{ 0xdd, 0x08, 0x06 }, { 0xf2, 0x08, 0x84 }, { 0xfc, 0xf3, 0x05 }, { 0xff, 0x64, 0x02 }, { 0x33, 0x33, 0x33 }, { 0x2f, 0x2f, 0x2f }, { 0x2c, 0x2c, 0x2c }, { 0x29, 0x29, 0x29 },
	{ 0x25, 0x25, 0x25 }, { 0x22, 0x22, 0x22 }, { 0x1f, 0x1f, 0x1f }, { 0x1b, 0x1b, 0x1b }, { 0x18, 0x18, 0x18 }, { 0x15, 0x15, 0x15 }, { 0xe1, 0xe3, 0xe1 }, { 0xdf, 0xe0, 0xdf },
	{ 0xdc, 0xde, 0xdc }, { 0xda, 0xdb, 0xda }, { 0xd8, 0xd9, 0xd8 }, { 0xd5, 0xd6, 0xd5 }, { 0xd3, 0xd4, 0xd3 }, { 0xd0, 0xd1, 0xd0 }, { 0xce, 0xcf, 0xce }, { 0xcb, 0xcc, 0xcb },
	{ 0x76, 0x76, 0x76 }, { 0x72, 0x72, 0x72 }, { 0x6e, 0x6e, 0x6e }, { 0x6a, 0x6a, 0x6a }, { 0x67, 0x67, 0x67 }, { 0x63, 0x63, 0x63 }, { 0x5f, 0x5f, 0x5f }, { 0x5b, 0x5b, 0x5b },
	{ 0x57, 0x57, 0x57 }, { 0x53, 0x53, 0x53 }, { 0x84, 0x99, 0xd0 }, { 0x7c, 0x8f, 0xc3 }, { 0x73, 0x86, 0xb7 }, { 0x6b, 0x7c, 0xaa }, { 0x63, 0x73, 0x9d }, { 0x5b, 0x69, 0x90 },
	{ 0x53, 0x60, 0x83 }, { 0x4b, 0x56, 0x76 }, { 0x42, 0x4d, 0x69 }, { 0x3a, 0x43, 0x5c }, { 0xbf, 0x92, 0x65 }, { 0xba, 0x8e, 0x62 }, { 0xb6, 0x8b, 0x60 }, { 0xb1, 0x87, 0x5d },
	{ 0xac, 0x83, 0x5b }, { 0xa7, 0x80, 0x58 }, { 0xa2, 0x7c, 0x56 }, { 0x9e, 0x78, 0x53 }, { 0x99, 0x75, 0x51 }, { 0x94, 0x71, 0x4e }, { 0x95, 0x50, 0x0b }, { 0x92, 0x4e, 0x0a },
	{ 0x8f, 0x4c, 0x0a }, { 0x8c, 0x4b, 0x0a }, { 0x89, 0x49, 0x0a }, { 0x85, 0x47, 0x09 }, { 0x82, 0x46, 0x09 }, { 0x7f, 0x44, 0x09 }, { 0x7c, 0x42, 0x09 }, { 0x79, 0x41, 0x09 },
	{ 0xff, 0xff, 0x00 }, { 0xfb, 0xfa, 0x00 }, { 0xf7, 0xf4, 0x00 }, { 0xf2, 0xee, 0x00 }, { 0xee, 0xe8, 0x01 }, { 0xe9, 0xe3, 0x01 }, { 0xe5, 0xdd, 0x01 }, { 0xe0, 0xd7, 0x01 },
	{ 0xdc, 0xd1, 0x02 }, { 0xd7, 0xcb, 0x02 }, { 0xd0, 0x70, 0x0f }, { 0xcf, 0x6f, 0x0f }, { 0xcd, 0x6e, 0x0f }, { 0xcc, 0x6d, 0x0f }, { 0xca, 0x6c, 0x0f }, { 0xc9, 0x6c, 0x0e },
	{ 0xc7, 0x6b, 0x0e }, { 0xc6, 0x6a, 0x0e }, { 0xc4, 0x69, 0x0e }, { 0xc3, 0x68, 0x0e }, { 0x8b, 0x0f, 0x0b }, { 0x87, 0x0e, 0x0a }, { 0x83, 0x0e, 0x09 }, { 0x7f, 0x0d, 0x09 },
	{ 0x7a, 0x0d, 0x08 }, { 0x76, 0x0c, 0x08 }, { 0x72, 0x0c, 0x07 }, { 0x6e, 0x0b, 0x07 }, { 0x6a, 0x0b, 0x06 }, { 0x65, 0x0a, 0x05 }, { 0xff, 0xaa, 0xc8 }, { 0xf9, 0xa1, 0xc1 },
	{ 0xf2, 0x98, 0xbb }, { 0xec, 0x8f, 0xb4 }, { 0xe5, 0x85, 0xad }, { 0xdf, 0x7c, 0xa6 }, { 0xd8, 0x73, 0x9f }, { 0xd2, 0x6a, 0x98 }, { 0xcb, 0x60, 0x91 }, { 0xc5, 0x57, 0x8a },
	{ 0xff, 0xff, 0xff }, { 0x52, 0x52, 0x52 }, { 0x8c, 0x8c, 0x8c }, { 0xa5, 0xa5, 0xa5 }, { 0xb5, 0xb5, 0xb5 }, { 0xbd, 0xbd, 0xbd }, { 0xc6, 0xc6, 0xc6 }, { 0xd6, 0xd6, 0xd6 },
	{ 0xde, 0xde, 0xde }, { 0xef, 0xef, 0xef }, { 0x7b, 0x73, 0x73 }, { 0x52, 0x4a, 0x4a }, { 0x39, 0x29, 0x29 }, { 0x29, 0x18, 0x18 }, { 0xc6, 0x42, 0x42 }, { 0x8c, 0x10, 0x10 },
	{ 0x5a, 0x00, 0x00 }, { 0x73, 0x00, 0x00 }, { 0x94, 0x00, 0x00 }, { 0xb5, 0x00, 0x00 }, { 0xc6, 0x00, 0x00 }, { 0xb5, 0x18, 0x10 }, { 0x8c, 0x39, 0x31 }, { 0x73, 0x18, 0x10 },
	{ 0xbd, 0x94, 0x84 }, { 0x5a, 0x42, 0x39 }, { 0x63, 0x39, 0x29 }, { 0x94, 0x73, 0x63 }, { 0x4a, 0x39, 0x31 }, { 0x42, 0x31, 0x29 }, { 0x5a, 0x4a, 0x42 }, { 0x52, 0x42, 0x39 },
	{ 0xc6, 0x8c, 0x6b }, { 0xb5, 0x7b, 0x5a }, { 0x31, 0x21, 0x18 }, { 0xb5, 0x8c, 0x73 }, { 0x00, 0x00, 0x00 }, { 0x19, 0x19, 0x19 }, { 0x32, 0x32, 0x32 }, { 0x4c, 0x4c, 0x4c },
	{ 0x65, 0x65, 0x65 }, { 0x7f, 0x7f, 0x7f }, { 0x98, 0x98, 0x98 }, { 0xb2, 0xb2, 0xb2 }, { 0xff, 0xff, 0xff }, { 0xf8, 0xfb, 0xff }, { 0xf2, 0xf7, 0xff }, { 0xec, 0xf4, 0xfe },
	{ 0xe6, 0xf0, 0xff }, { 0xe0, 0xec, 0xff }, { 0xda, 0xe9, 0xff }, { 0xd4, 0xe5, 0xff }, { 0x80, 0x80, 0x00 }, { 0x84, 0x87, 0x19 }, { 0x88, 0x8f, 0x32 }, { 0x8c, 0x96, 0x4c },
	{ 0x90, 0x9e, 0x65 }, { 0x94, 0xa5, 0x7f }, { 0x99, 0xad, 0x98 }, { 0x9d, 0xb5, 0xb2 }, { 0x4a, 0x73, 0x42 }, { 0x39, 0x73, 0x31 }, { 0x21, 0x29, 0x21 }, { 0x39, 0x9c, 0x42 },
	{ 0x21, 0x94, 0x39 }, { 0x10, 0x5a, 0x21 }, { 0x10, 0x94, 0x31 }, { 0x18, 0xb5, 0x42 }, { 0x18, 0xbd, 0x42 }, { 0x08, 0x73, 0x29 }, { 0x84, 0xc6, 0xff }, { 0x6b, 0xa5, 0xd6 },
	{ 0x7b, 0xbd, 0xf7 }, { 0x52, 0x84, 0xad }, { 0x42, 0x6b, 0x8c }, { 0xb5, 0xce, 0xe7 }, { 0x21, 0x29, 0x31 }, { 0x73, 0xad, 0xe7 }, { 0x31, 0x4a, 0x63 }, { 0x52, 0x84, 0xbd },
	{ 0x94, 0xb5, 0xde }, { 0x63, 0x8c, 0xbd }, { 0x21, 0x31, 0x4a }, { 0x18, 0x21, 0x31 }, { 0x00, 0x39, 0xce }, { 0x08, 0x21, 0x6b }, { 0x08, 0x39, 0xc6 }, { 0x08, 0x4a, 0xff },
	{ 0x00, 0x29, 0x9c }, { 0x00, 0x31, 0xb5 }, { 0x00, 0x42, 0xf7 }, { 0x08, 0x29, 0x94 }, { 0x21, 0x52, 0xff }, { 0x18, 0x4a, 0xf7 }, { 0x31, 0x31, 0x73 }, { 0x39, 0x39, 0x8c },
	{ 0x18, 0x18, 0x42 }, { 0x00, 0x00, 0x00 }, { 0x00, 0x00, 0x00 }, { 0x00, 0x00, 0x00 }, { 0x00, 0x00, 0x00 }, { 0x00, 0x00, 0x00 }, { 0x00, 0x00, 0x00 }, { 0x00, 0x00, 0x00 },
	{ 0x00, 0x00, 0x00 }, { 0x00, 0x00, 0x00 }, { 0x00, 0x00, 0x00 }, { 0x00, 0x00, 0x00 }, { 0x00, 0x00, 0x00 }, { 0x00, 0x00, 0x00 }, { 0x00, 0x00, 0x00 }, { 0x00, 0x00, 0x00 },
	{ 0x00, 0x00, 0x00 }, { 0x00, 0x00, 0x00 }, { 0x00, 0x00, 0x00 }, { 0x00, 0x00, 0x00 }, { 0x00, 0x00, 0x00 }, { 0x00, 0x00, 0x00 }, { 0xe7, 0xd8, 0xdc }, { 0xa0, 0xa0, 0xa4 },
	{ 0x80, 0x80, 0x80 }, { 0xff, 0x00, 0x00 }, { 0x00, 0xff, 0x00 }, { 0xff, 0xff, 0x00 }, { 0x00, 0x00, 0xff }, { 0xff, 0x00, 0xff }, { 0x00, 0xff, 0xff }, { 0xff, 0xff, 0xff },
};

static const RampInfo c_CatzI_RampInfo = { 28, 10, 10, c_Catz1Palette };
static const RampInfo c_DogzI_RampInfo = { 16, 6, 20, c_Dogz1Palette };

static bool theInterrupt;	// the search was called off
static int theNumImportedPetz;
static HWND theImportProgressDialog;

// what ImportConfirmDlgProc is given; guessed names
struct ImportConfirm {
	const char *name;
	bool isDog;
};

// a breed of Dogz 1 or Catz 1 and what it is here; guessed names
struct ImportBreed {
	const char *linez;
	const char *breed;
	int id;
};

enum { IMPORT_COLORS = 0x41, IMPORT_LINES = 0x43 };	// guessed names

// guessed name
inline HWND GetImportWindow() { return theImportProgressDialog ? theImportProgressDialog : g_ShlGlobals->m_window; }

static bool ImportACat(const char *file, bool report);
static bool ImportADog(const char *directory, bool report);
static bool ImportAPetzII(const char *file, const char *name, bool isDog, bool report, bool check);
static bool ImportAPetz3(const char *file, const char *name, bool isDog, bool report, bool check);
static void GetCatColor(const char *linez, const char *file, PetSavedColorInfo &info);
static void GetDogColor(const char *linez, const char *file, PetSavedColorInfo &info);
static bool ReadColorFromLnz(const char *file, int &eyelidColor, pfvector<int, const char *> &colors);
static void FixupColors(pfvector<int, const char *> &colors, bool isDog);
static void CreatePet(const char *name, int age, const char *breed, int breedID, PetSavedColorInfo &colors, bool isDog, bool isFemale);
inline int _findNearestRampColor(int color, const RampInfo &ramp);
int __stdcall ImportDlgProc(HWND dialog, unsigned int message, unsigned int wParam, long lParam);
int __stdcall ImportProgressProc(HWND dialog, unsigned int message, unsigned int wParam, long lParam);
int __stdcall DupNameProc(HWND dialog, unsigned int message, unsigned int wParam, long lParam);
int __stdcall ImportConfirmDlgProc(HWND dialog, unsigned int message, unsigned int wParam, long lParam);
static int __stdcall ImportConfirmPetz3DlgProc(HWND dialog, unsigned int message, unsigned int wParam, long lParam);
int __stdcall ImportWaitDlgProc(HWND dialog, unsigned int message, unsigned int wParam, long lParam);
int __stdcall ImportPetzIIWaitDlgProc(HWND dialog, unsigned int message, unsigned int wParam, long lParam);

// The breeds of Petz II in English, German, French and Italian; the English name comes out.
bool TranslateBreedName(ELoadType type, char *name)
{
	char names[40][50] = {
		"Bulldog", "Chihuahua", "Great Dane", "Mutt", "Scottish Terrier",
		"Boxer", "Chihuahua", "Rottweiler", "K\366ter", "Scotchterrier",
		"Bouledogue", "Chihuahua", "Danois", "Corniaud", "Scottish-terrier",
		"Bulldog", "Chihuahua", "Grande danese", "Meticcio", "Terrier Scozzese",
		"B+W Shorthair", "Calico", "Orange Shorthair", "Persian", "Siamese",
		"Schwarzweisse", "Kattunkatze", "Kurzhaarkatze", "Perserkatze", "Siamkatze",
		"N+B \340 poils ras", "Calicot", "Roux \340 poils ras", "Persan", "Siamois",
		"Pelo Corto B e N", "Calico", "Soriano Fulvo", "Persiano", "Siamese"
	};
	int first = 0;
	if (type == 0)
		first = 20;
	for (int i = first; i < first + 20; i++) {
		if (_stricmp(name, names[i]) == 0) {
			strcpy(name, names[first + i % 5]);
			return true;
		}
	}
	return false;
}

bool PetzFindFiles::FoundFileProgress(const char *directory)
{
	SetDlgItemText(theImportProgressDialog, 0x472, directory);
	UpdateWindow(theImportProgressDialog);
	MSG message;
	if (PeekMessage(&message, 0, 0, 0, PM_REMOVE)) {
		TranslateMessage(&message);
		DispatchMessage(&message);
	}
	if (theInterrupt)
		return false;
	return true;
}

// guessed name: is a pet of this kind one for the program that runs, Dogz, Catz or both?
inline bool IsForThisProgram(ELoadType type)
{
	return g_ShlGlobals->m_runMode == 2 || (g_ShlGlobals->m_runMode == 1 && type == 1) || (g_ShlGlobals->m_runMode == 0 && type == 0);
}

bool PetzFindFiles::FoundAFile(const char *path, const char *name)
{
	char file[512];
	strcpy(file, m_drive);
	strcat(file, path);
	switch (m_type) {
	case eImportDogz1:
		cprintf(4, "Found file \"%s\"", file);
		ImportADog(file, false);
		break;
	case eImportCatz1:
		strcat(file, name);
		cprintf(4, "Found file \"%s\"", file);
		ImportACat(file, false);
		break;
	case eImportPetz2:
		if (_stricmp(file, m_adopted) != 0) {
			strcat(file, name);
			ELoadType type = PetzInfo::CheckForValidV2Pet(file);
			if (type != -1 && type != 5 && IsForThisProgram(type))
				ImportAPetzII(file, name, type == 1, false, false);
		}
		break;
	case eImportPetz3:
		if (_stricmp(file, m_adopted) != 0) {
			strcat(file, name);
			ELoadType type = PetzInfo::CheckForValidV3Pet(file);
			if (type != -1 && type != 5 && IsForThisProgram(type))
				ImportAPetz3(file, name, type == 1, false, false);
		}
		break;
	}
	return false;
}

tag_ImportResultType ImportAreYouSureDialog(EImportType type)
{
	HWND owner = IsWindowVisible(g_ShlGlobals->m_window) ? g_ShlGlobals->m_window : 0;
	g_DlgGlobals->m_dialogs++;
	return (tag_ImportResultType)DialogBoxParam(g_ShlGlobals->m_instance, MAKEINTRESOURCE(168), owner, (DLGPROC)ImportDlgProc, type);
}

// Which drives from c: on have a disk; without CD-ROMs.
int GetNumDrives(bool *drives, bool withNetwork)
{
	int current = _getdrive();
	int count = 0;
	memset(drives, 0, 26);
	for (int drive = 3; drive <= 26; drive++) {
		if (_chdrive(drive) == 0) {
			int type = GetDriveType(0);
			if (type != DRIVE_CDROM && (type != DRIVE_REMOTE || withNetwork)) {
				drives[drive - 1] = true;
				count++;
			}
		}
	}
	_chdrive(current);
	return count;
}

int __stdcall ImportDlgProc(HWND dialog, unsigned int message, unsigned int wParam, long lParam)
{
	int names[4] = { 0x46f, 0x470, 0x472, 0x51e };
	char name[50];
	char format[256];
	char text[256];
	switch (message) {
	case WM_INITDIALOG:
		GetDlgItemText(dialog, names[lParam], name, sizeof(name));
		GetDlgItemText(dialog, 0x469, format, sizeof(format));
		sprintf(text, format, name);
		SetDlgItemText(dialog, 0x469, text);
		GetDlgItemText(dialog, 0x46a, format, sizeof(format));
		sprintf(text, format, name);
		SetDlgItemText(dialog, 0x46a, text);
		GetDlgItemText(dialog, 0x491, format, sizeof(format));
		sprintf(text, format, name);
		SetDlgItemText(dialog, 0x491, text);
		CheckDlgButton(dialog, 0x46e, BST_CHECKED);
		return TRUE;
	case WM_COMMAND:
		switch (LOWORD(wParam)) {
		case IDOK:
			CleanEndDialog(dialog, IsDlgButtonChecked(dialog, 0x46e) ? eImportSearchLocal : eImportSearchAll);
			break;
		case IDCANCEL:
			CleanEndDialog(dialog, eImportCancel);
			break;
		case IDHELP:
			DoHelpThing(false);
			break;
		case 0x471:
			CleanEndDialog(dialog, eImportPickFile);
			break;
		}
		break;
	}
	return FALSE;
}

int __stdcall ImportProgressProc(HWND dialog, unsigned int message, unsigned int wParam, long lParam)
{
	if (message == WM_COMMAND && LOWORD(wParam) == IDCANCEL)
		theInterrupt = true;
	return FALSE;
}

static bool ImportACat(const char *file, bool report)
{
	ImportBreed breeds[] = {
		{ "Aclown.lnz", "Calico.cat", 0x20e2 },
		{ "Ahunter.lnz", "B+W Shorthair.cat", 0x7721 },
		{ "Apersian.lnz", "Persian.cat", 0x52d1 },
		{ "Asiamese.lnz", "Siamese.cat", 0x221c },
		{ "Ascaredy.lnz", "Orange Shorthair.cat", 0x432 },
	};
	char settings[MAX_PATH];
	strcpy(settings, file);
	_strlwr(settings);
	char name[256];
	GetPrivateProfileString("Catz", "petName", "", name, sizeof(name), settings);
	cprintf(4, "Petz name is %s", name);
	if (!name[0])
		goto failed;
	int age;
	age = GetPrivateProfileInt("Catz", "Age1", 1, settings);
	cprintf(4, "%s is %d old", name, age);
	char path[512];
	GetPrivateProfileString("Catz", "Cat1", "", path, sizeof(path), settings);
	if (!path[0])
		goto failed;
	char *linez;
	linez = strrchr(path, '\\');
	if (!linez)
		goto failed;
	linez++;
	int i;
	for (i = 0; i < sizeof(breeds) / sizeof(breeds[0]); i++)
		if (_stricmp(linez, breeds[i].linez) == 0)
			break;
	if (i >= sizeof(breeds) / sizeof(breeds[0])) {
failed:
		if (report)
			WarnErr::SmartMessageBox(GetImportWindow(), 0x1bc1, 0x1bbf, MB_ICONSTOP, settings);
		return false;
	}
	PetSavedColorInfo colors;
	GetCatColor(breeds[i].linez, settings, colors);
	ImportConfirm confirm;
	confirm.name = name;
	confirm.isDog = false;
	g_DlgGlobals->m_dialogs++;
	int result;
	result = DialogBoxParam(g_ShlGlobals->m_instance, MAKEINTRESOURCE(171), GetImportWindow(), (DLGPROC)ImportConfirmDlgProc, (LPARAM)&confirm);
	if (result != IDCANCEL)
		CreatePet(name, age, breeds[i].breed, breeds[i].id, colors, false, result == 7);
	return true;
}

// Colours that the breed has anyway are not kept. Guessed name.
inline void RemoveDefaults(pfvector<int, const char *> &colors, const pfvector<int, const char *> &defaults)
{
	for (int i = min(defaults.GetSize(), colors.GetSize()) - 1; i >= 0; i--)
		if (colors[i] == defaults[i])
			colors[i] = -1;
}

// Guessed name; that this stands once for cats and dogs is likely: as two copies neither function comes near the exe.
inline void ConvertColors(int &eyelidColor, pfvector<int, const char *> &colors, PetSavedColorInfo &info, bool isDog, const RampInfo &ramp)
{
	FixupColors(colors, isDog);
	if (eyelidColor >= 0)
		eyelidColor = _findNearestRampColor(eyelidColor, ramp);
	for (int i = 0; i < colors.m_size; i++)
		if (colors[i] >= 0)
			colors[i] = _findNearestRampColor(colors[i], ramp);
	info.ImportPetzIColor(eyelidColor, colors);
}

// Guessed name. Two balls of the 67 have no colour that is saved.
inline void ReadColors(istream &in, int &color, pfvector<int, const char *> &colors)
{
	for (int i = 0; i < IMPORT_LINES && !in.eof(); i++) {
		in >> ws >> color;
		if (i != IMPORT_COLORS && i != IMPORT_COLORS + 1)
			colors.Append(color);
	}
}

static void GetCatColor(const char *linez, const char *file, PetSavedColorInfo &info)
{
	char text[512];
	info.m_isSet = info.m_isChanged = false;
	if (GetPrivateProfileString("Catz", "saved Cat 256 color", "", text, sizeof(text), file) > 0) {
		pfvector<int, const char *> colors(IMPORT_COLORS);
		pfvector<int, const char *> defaults(IMPORT_COLORS);
		myistrstream in(text);
		int defaultEyelid = -1;
		int color;
		ReadColors(in, color, colors);
		int eyelidColor = GetPrivateProfileInt("Catz", "saved Cat 256 eyelid color", -1, file);
		char path[MAX_PATH];
		sprintf(path, "PTZFILES\\CAT\\RESOURCE\\%s", linez);
		if (ReadColorFromLnz(path, defaultEyelid, defaults)) {
			if (defaultEyelid == eyelidColor) {
				if (defaults.m_size == colors.m_size && memcmp(defaults.m_data, colors.m_data, defaults.m_size) == 0) {
					cprintf(4, "# NOTE: cat does not appear to be colored, using Petz II default");
					return;
				}
				eyelidColor = -1;
			}
			RemoveDefaults(colors, defaults);
		}
		ConvertColors(eyelidColor, colors, info, false, c_CatzI_RampInfo);
	}
	else
		cprintf(4, "#### WARNING: failed to load color info from %s", file);
}

// Parts that the player cannot colour.
static void FixupColors(pfvector<int, const char *> &colors, bool isDog)
{
	if (colors.m_size >= IMPORT_COLORS) {
		if (isDog) {
			colors[14] = -1;
			colors[38] = -1;
			colors[8] = -1;
			colors[32] = -1;
			colors[63] = -1;
			colors[64] = -1;
			colors[55] = -1;
		}
		else {
			colors[27] = -1;
			colors[28] = -1;
			colors[14] = -1;
			colors[15] = -1;
			colors[55] = -1;
			colors[56] = -1;
			colors[37] = -1;
			colors[57] = -1;
			colors[58] = -1;
			colors[59] = -1;
			colors[60] = -1;
			colors[61] = -1;
			colors[62] = -1;
		}
	}
}

// Takes the middle of a ramp of the old palette and looks for the ramp here. Divided is by the number of ramps, where
// their size would be right: the same for Catz, wrong for Dogz.
inline int _findNearestRampColor(int color, const RampInfo &ramp)
{
	if (color >= ramp.first && color < ramp.first + ramp.size * ramp.count)
		color = ramp.first + (color - ramp.first) / ramp.count * ramp.size + ramp.size / 2;
	int index = XDrawPort::XRGBToRampIndex(ramp.palette[color]);
	return index >= 10 && index < 150 ? (index - 10) / 10 * 10 + 10 : index;
}

static bool ReadColorFromLnz(const char *file, int &eyelidColor, pfvector<int, const char *> &colors)
{
	bool isRead = false;
	eyelidColor = -1;
	ifstream in(file, ios::in | ios::nocreate);
	if (in.is_open()) {
		char line[512];
		int found = 0;
		do {
			in.getline(line, sizeof(line));
			if (in.eof())
				break;
			if (strncmp(line, "[256 Eyelid Color]", 18) == 0) {
				found++;
				((in >> ws) >> eyelidColor).ignore(INT_MAX, '\n');
			}
			else if (strncmp(line, "[256 Ball Color]", 16) == 0) {
				found++;
				for (int i = 0; i < IMPORT_LINES && !in.eof(); i++) {
					int color;
					(in >> ws >> color).ignore(INT_MAX, '\n');
					if (in.fail())
						break;
					if (i != IMPORT_COLORS && i != IMPORT_COLORS + 1)
						colors.Append(color);
				}
			}
		} while (found < 2);
		isRead = true;
	}
	else
		cprintf(4, "#### WARNING: failed to load color info from %s", file);
	return isRead;
}

static bool ImportADog(const char *directory, bool report)
{
	ImportBreed breeds[] = {
		{ "bigdog.lnz", "Great Dane.dog", 0x7463 },
		{ "Bulldog.lnz", "Bulldog.dog", 0x2c9 },
		{ "Chiua.lnz", "Chihuahua.dog", 0x47b9 },
		{ "Scotty.lnz", "Scottie.dog", 0x64e2 },
		{ "Terrier.lnz", "Mutt.dog", 0x3cc },
	};
	char settings[MAX_PATH];
	strcpy(settings, directory);
	strcat(settings, "dogz.ini");
	_strlwr(settings);
	char saved[MAX_PATH];
	strcpy(saved, directory);
	strcat(saved, "saved.lnz");
	_strlwr(saved);
	char name[256];
	GetPrivateProfileString("Dogz", "Pet Name", "", name, sizeof(name), settings);
	cprintf(4, "Petz name is %s", name);
	if (!name[0])
		goto failed;
	int age;
	age = GetPrivateProfileInt("Dogz", "age", 1, settings);
	cprintf(4, "%s is %d old", name, age);
	char path[256];
	GetPrivateProfileString("Dogz", "Your Pet", "", path, sizeof(path), settings);
	if (!path[0])
		goto failed;
	char *linez;
	linez = strrchr(path, '\\');
	if (!linez)
		goto failed;
	linez++;
	int i;
	for (i = 0; i < sizeof(breeds) / sizeof(breeds[0]); i++)
		if (_stricmp(linez, breeds[i].linez) == 0)
			break;
	if (i >= sizeof(breeds) / sizeof(breeds[0])) {
failed:
		if (report)
			WarnErr::SmartMessageBox(GetImportWindow(), 0x1bc0, 0x1bbf, MB_ICONSTOP, settings);
		return false;
	}
	PetSavedColorInfo colors;
	GetDogColor(breeds[i].linez, saved, colors);
	ImportConfirm confirm;
	confirm.name = name;
	confirm.isDog = true;
	g_DlgGlobals->m_dialogs++;
	int result;
	result = DialogBoxParam(g_ShlGlobals->m_instance, MAKEINTRESOURCE(171), GetImportWindow(), (DLGPROC)ImportConfirmDlgProc, (LPARAM)&confirm);
	if (result != IDCANCEL)
		CreatePet(name, age, breeds[i].breed, breeds[i].id, colors, true, result == 7);
	return true;
}

static void GetDogColor(const char *linez, const char *file, PetSavedColorInfo &info)
{
	pfvector<int, const char *> colors(IMPORT_COLORS);
	int eyelidColor = -1;
	info.m_isSet = info.m_isChanged = false;
	if (ReadColorFromLnz(file, eyelidColor, colors)) {
		pfvector<int, const char *> defaults(IMPORT_COLORS);
		int defaultEyelid = -1;
		char path[MAX_PATH];
		sprintf(path, "Data\\%s", linez);
		if (ReadColorFromLnz(path, defaultEyelid, defaults)) {
			if (defaultEyelid == eyelidColor) {
				if (defaults.m_size == colors.m_size && memcmp(defaults.m_data, colors.m_data, defaults.m_size) == 0) {
					cprintf(4, "# NOTE: dog does not appear to be colored, using Petz II default");
					return;
				}
				eyelidColor = -1;
			}
			RemoveDefaults(colors, defaults);
		}
		ConvertColors(eyelidColor, colors, info, true, c_DogzI_RampInfo);
	}
}

// guessed name and place
static void GetSystemErrorText(DWORD error, char *text, int size)
{
	if (text) {
		*text = 0;
		if (error)
			FormatMessage(FORMAT_MESSAGE_FROM_SYSTEM, 0, error, MAKELANGID(LANG_NEUTRAL, SUBLANG_DEFAULT), text, size, 0);
	}
}

// Copies the file of a pet of Petz II and notes in it whether it is a male (sex 6) or a female. If it fails, GetLastError says why.
// Guessed name.
static bool CopyPetzIIFile(const char *from, const char *to, int sex)
{
	if (XSystem::DoesFileExist(to)) {
		SetLastError(ERROR_FILE_EXISTS);
		return false;
	}
	FILE *file = fopen(from, "rb");
	if (!file) {
		SetLastError(ferror(file));
		return false;
	}
	char *data = new char[65000];
	unsigned int size = fread(data, 1, 65000, file);
	if (ferror(file)) {
		SetLastError(ferror(file));
		delete data;
		return false;
	}
	if (!feof(file)) {
		SetLastError(ERROR_BAD_LENGTH);
		delete data;
		return false;
	}
	fclose(file);
	LoadInfo_V2 *info = (LoadInfo_V2 *)data;
	info->m_31c = 0;
	info->m_flags |= sex == 7 ? 0x800 : 0x400;
	info->m_31c = PetzInfo::CheckSum(info, sizeof(LoadInfo_V2));
	file = fopen(to, "wb");
	if (!file) {
		SetLastError(ferror(file));
		delete data;
		return false;
	}
	unsigned int written = fwrite(data, 1, size, file);
	delete data;
	if (ferror(file)) {
		SetLastError(ferror(file));
		return false;
	}
	if (size != written) {
		SetLastError(ERROR_BAD_LENGTH);
		return false;
	}
	if (fclose(file)) {
		SetLastError(errno);
		DeleteFile(to);
		return false;
	}
	return true;
}

static bool ImportAPetzII(const char *file, const char *name, bool isDog, bool report, bool check)
{
	ImportConfirm confirm;
	char path[516];
	char base[256];
	if (check) {
		ELoadType type = PetzInfo::CheckForValidV2Pet(file);
		if (type == -1) {
			if (report) {
				WarnErr::SmartMessageBox(GetImportWindow(), 0x1bff, 0x1bbf, MB_ICONSTOP, file);
				return false;
			}
		}
		else if (type == 5) {
			WarnErr::SmartMessageBox(GetImportWindow(), 0x1c06, 0x1bbf, MB_ICONEXCLAMATION, file);
			return false;
		}
		else if ((g_ShlGlobals->m_runMode == 1 && type == 0) || (g_ShlGlobals->m_runMode == 0 && type == 1)) {
			WarnErr::SmartMessageBox(GetImportWindow(), 0x1c00, 0x1bbf, MB_ICONEXCLAMATION, type == 1 ? "Dogz" : "Catz",
				g_ShlGlobals->m_runMode == 1 ? "Dogz" : "Catz");
			return false;
		}
		confirm.isDog = type == 1;
	}
	else
		confirm.isDog = isDog;
	GetFilenameWOExtension(base, name);
	sprintf(path, "%s\\Adopted Petz\\%s", g_ShlGlobals->m_rootPath, name);
	confirm.name = base;
	g_DlgGlobals->m_dialogs++;
	int result = DialogBoxParam(g_ShlGlobals->m_instance, MAKEINTRESOURCE(171), GetImportWindow(), (DLGPROC)ImportConfirmDlgProc, (LPARAM)&confirm);
	if (result != IDCANCEL) {
		while (!CopyPetzIIFile(file, path, result)) {
			if (GetLastError() == ERROR_FILE_EXISTS) {
				int i = 1;
				FILE *other;
				sprintf(path, "%s\\Adopted Petz\\%s%d.pet", g_ShlGlobals->m_rootPath, base, i);
				while ((other = fopen(path, "rb")) != 0) {
					fclose(other);
					sprintf(path, "%s\\Adopted Petz\\%s%d.pet", g_ShlGlobals->m_rootPath, base, ++i);
				}
			}
			else {
				sprintf(path, "%d = ", GetLastError());
				GetSystemErrorText(GetLastError(), path + strlen(path), sizeof(path) - strlen(path));
				WarnErr::WarningMessageString2((ErrorType)0x12, path, base, 0x15a1, 0x15a2, WARNERR_DEFAULT_STYLE, true);
				return false;
			}
		}
		theNumImportedPetz++;
	}
	return true;
}

static bool ImportAPetz3(const char *file, const char *name, bool isDog, bool report, bool check)
{
	ImportConfirm confirm;
	char path[516];
	char base[256];
	if (check) {
		ELoadType type = PetzInfo::CheckForValidV3Pet(file);
		if (type == -1) {
			if (report) {
				WarnErr::SmartMessageBox(GetImportWindow(), 0x1c0b, 0x1bbf, MB_ICONSTOP, file);
				return false;
			}
		}
		else if (type == 5) {
			WarnErr::SmartMessageBox(GetImportWindow(), 0x1c06, 0x1bbf, MB_ICONEXCLAMATION, file);
			return false;
		}
		else if ((g_ShlGlobals->m_runMode == 1 && type == 0) || (g_ShlGlobals->m_runMode == 0 && type == 1)) {
			WarnErr::SmartMessageBox(GetImportWindow(), 0x1c00, 0x1bbf, MB_ICONEXCLAMATION, type == 1 ? "Dogz" : "Catz",
				g_ShlGlobals->m_runMode == 1 ? "Dogz" : "Catz");
			return false;
		}
		confirm.isDog = type == 1;
	}
	else
		confirm.isDog = isDog;
	GetFilenameWOExtension(base, name);
	sprintf(path, "%s\\Adopted Petz\\%s", g_ShlGlobals->m_rootPath, name);
	confirm.name = base;
	g_DlgGlobals->m_dialogs++;
	int result = DialogBoxParam(g_ShlGlobals->m_instance, MAKEINTRESOURCE(192), GetImportWindow(), (DLGPROC)ImportConfirmPetz3DlgProc, (LPARAM)&confirm);
	if (result != IDCANCEL) {
		while (!CopyFile(file, path, TRUE)) {
			if (GetLastError() == ERROR_FILE_EXISTS) {
				int i = 1;
				FILE *other;
				sprintf(path, "%s\\Adopted Petz\\%s%d.pet", g_ShlGlobals->m_rootPath, base, i);
				while ((other = fopen(path, "rb")) != 0) {
					fclose(other);
					sprintf(path, "%s\\Adopted Petz\\%s%d.pet", g_ShlGlobals->m_rootPath, base, ++i);
				}
			}
			else {
				sprintf(path, "%d = ", GetLastError());
				GetSystemErrorText(GetLastError(), path + strlen(path), sizeof(path) - strlen(path));
				WarnErr::WarningMessageString2((ErrorType)0x12, path, base, 0x15a1, 0x15a2, WARNERR_DEFAULT_STYLE, true);
				return false;
			}
		}
		theNumImportedPetz++;
	}
	return true;
}

int ImportAnyPetz(EImportType type, bool pickFile)
{
	PetzFindFiles find;
	int notNow[4] = { 0x1bca, 0x1bcb, 0x1bfb, 0x1bfb };	// texts, by the type
	int patterns[4] = { 0x1bf7, 0x1bf8, 0x1bfc, 0x1bfc };
	int filters[4] = { 0x1bf9, 0x1bfa, 0x1bfd, 0x1c09 };
	int noneFound[4] = { 0x1bc7, 0x1bc8, 0x1bfe, 0x1c0a };
	bool withNetwork = false;
	char text[256];
	theNumImportedPetz = 0;
	theInterrupt = false;
	strcpy(find.m_adopted, g_ShlGlobals->m_rootPath);
	strcat(find.m_adopted, "\\Adopted Petz\\");
	if (g_Oberon.m_0004->GetHostSize(PetzMatch((EMatch)0), 2)) {
		WarnErr::SmartMessageBox(g_ShlGlobals->m_window, notNow[type], 0x1bcc, MB_ICONEXCLAMATION);
		return 0;
	}
	DoGetUserNameIfNeededDialog();
	g_ShlGlobals->m_dialogs++;
	g_PetzApp.m_leftButton = false;
	g_PetzApp.m_rightButton = false;
	tag_ImportResultType result = pickFile ? eImportPickFile : ImportAreYouSureDialog(type);
	switch (result) {
	case eImportSearchAll:
		withNetwork = true;
		break;
	case eImportSearchLocal:
		withNetwork = false;
		break;
	case eImportPickFile: {
		OPENFILENAME open;
		char file[512];
		char directory[512];
		memset(&open, 0, sizeof(open));
		GetPetzString(patterns[type], file, sizeof(file));
		GetPetzString(filters[type], text, sizeof(text));
		int length = strlen(text);
		for (int i = 0; i < length; i++)
			if (text[i] == '@')
				text[i] = 0;
		open.lStructSize = sizeof(open);
		open.hwndOwner = g_ShlGlobals->m_window;
		open.hInstance = g_ShlGlobals->m_instance;
		open.lpstrFilter = text;
		open.lpstrCustomFilter = 0;
		open.nMaxCustFilter = 0;
		open.nFilterIndex = 0;
		open.lpstrFile = file;
		open.nMaxFile = sizeof(file);
		open.lpstrFileTitle = directory;
		open.nMaxFileTitle = sizeof(directory);
		open.lpstrInitialDir = 0;
		open.lpstrTitle = 0;
		open.Flags = OFN_FILEMUSTEXIST;
		open.nFileOffset = 0;
		open.lpfnHook = 0;
		open.lpTemplateName = 0;
		if (GetOpenFileName(&open)) {
			switch (type) {
			case eImportDogz1:
				strcpy(directory, file);
				if (strrchr(directory, '\\'))
					*(strrchr(directory, '\\') + 1) = 0;
				ImportADog(directory, true);
				break;
			case eImportCatz1:
				ImportACat(file, true);
				break;
			case eImportPetz2:
				ImportAPetzII(file, directory, false, true, true);
				break;
			case eImportPetz3:
				ImportAPetz3(file, directory, false, true, true);
				break;
			}
		}
		g_ShlGlobals->m_dialogs--;
		return theNumImportedPetz;
	}
	case eImportCancel:
		g_ShlGlobals->m_dialogs--;
		return theNumImportedPetz;
	}
	bool drives[26];
	GetNumDrives(drives, withNetwork);
	theImportProgressDialog = CreateDialogParam(g_ShlGlobals->m_instance, MAKEINTRESOURCE(169), g_ShlGlobals->m_window, (DLGPROC)ImportProgressProc, 0);
	ShowWindow(theImportProgressDialog, SW_SHOW);
	UpdateWindow(theImportProgressDialog);
	find.m_type = type;
	GetPetzString(patterns[type], text, sizeof(text));
	for (int i = 0; i < 26; i++) {
		if (drives[i]) {
			strcpy(find.m_drive, "*:\\");
			find.m_drive[0] = 'a' + i;
			find.Find(find.m_drive, text, 99);
		}
	}
	DestroyWindow(theImportProgressDialog);
	theImportProgressDialog = 0;
	g_ShlGlobals->m_dialogs--;
	if (theNumImportedPetz == 0 && result != eImportPickFile) {
		if (WarnErr::SmartMessageBox(g_ShlGlobals->m_window, noneFound[type], 0x1bc6, MB_YESNO) == IDYES)
			ImportAnyPetz(type, true);
	}
	return theNumImportedPetz;
}

// A pet of this name is here already: the player gives another or calls it off.
int ResolveDuplicateName(char *name)
{
	g_DlgGlobals->m_dialogs++;
	if (DialogBoxParam(g_ShlGlobals->m_instance, MAKEINTRESOURCE(170), GetImportWindow(), (DLGPROC)DupNameProc, (LPARAM)name) == IDCANCEL)
		return FALSE;
	return TRUE;
}

int __stdcall DupNameProc(HWND dialog, unsigned int message, unsigned int wParam, long lParam)
{
	static char *buffer;
	char format[512];
	char text[512];
	switch (message) {
	case WM_INITDIALOG:
		buffer = (char *)lParam;
		GetDlgItemText(dialog, 0x467, format, 256);
		sprintf(text, format, buffer);
		SetDlgItemText(dialog, 0x467, text);
		SetDlgItemText(dialog, 0x468, buffer);
		SetWindowLong(GetDlgItem(dialog, 0x468), GWL_USERDATA, SetWindowLong(GetDlgItem(dialog, 0x468), GWL_WNDPROC, (LONG)FilterPetNameProc));
		SetFocus(GetDlgItem(dialog, 0x468));
		return TRUE;
	case WM_COMMAND:
		switch (LOWORD(wParam)) {
		case IDOK:
			GetDlgItemText(dialog, 0x468, buffer, 256);
			SetWindowLong(GetDlgItem(dialog, 0x468), GWL_WNDPROC, GetWindowLong(GetDlgItem(dialog, 0x468), GWL_USERDATA));
			CleanEndDialog(dialog, IDOK);
			break;
		case IDCANCEL:
			SetWindowLong(GetDlgItem(dialog, 0x468), GWL_WNDPROC, GetWindowLong(GetDlgItem(dialog, 0x468), GWL_USERDATA));
			CleanEndDialog(dialog, IDCANCEL);
			break;
		case IDHELP:
			DoHelpThing(false);
			break;
		}
		break;
	}
	return FALSE;
}

// Is the pet to be taken, and is it a male or a female? Ends with 6, 7 or IDCANCEL.
int __stdcall ImportConfirmDlgProc(HWND dialog, unsigned int message, unsigned int wParam, long lParam)
{
	int texts[3] = { 0x46b, 0x46c, 0x46d };
	char format[512];
	char text[512];
	switch (message) {
	case WM_INITDIALOG: {
		ImportConfirm *confirm = (ImportConfirm *)lParam;
		GetDlgItemText(dialog, 0x46b, format, sizeof(format));
		sprintf(text, format, confirm->isDog ? "Dogz" : "Catz", confirm->name, confirm->name, confirm->isDog ? "Dogz" : "Catz");
		SetDlgItemText(dialog, 0x46b, text);
		for (int i = 1; i < 3; i++) {
			GetDlgItemText(dialog, texts[i], format, sizeof(format));
			sprintf(text, format, confirm->name, confirm->name, confirm->name);
			SetDlgItemText(dialog, texts[i], text);
		}
		return TRUE;
	}
	case WM_COMMAND:
		switch (LOWORD(wParam)) {
		case IDOK:
			if (!IsDlgButtonChecked(dialog, 0x4b6) && !IsDlgButtonChecked(dialog, 0x4b7) && !IsDlgButtonChecked(dialog, 0x4b8)) {
				WarnErr::WarningMessage((ErrorType)0x3d, 0x1588, 0x1589, WARNERR_DEFAULT_STYLE, true);
				return FALSE;
			}
			if (IsDlgButtonChecked(dialog, 0x4b8))
				CleanEndDialog(dialog, PercentChance(50) ? 6 : 7);
			else
				CleanEndDialog(dialog, IsDlgButtonChecked(dialog, 0x4b6) ? 6 : 7);
			break;
		case IDCANCEL:
			CleanEndDialog(dialog, IDCANCEL);
			break;
		case IDHELP:
			DoHelpThing(false);
			break;
		}
		break;
	}
	return FALSE;
}

static int __stdcall ImportConfirmPetz3DlgProc(HWND dialog, unsigned int message, unsigned int wParam, long lParam)
{
	char format[512];
	char text[512];
	switch (message) {
	case WM_INITDIALOG: {
		ImportConfirm *confirm = (ImportConfirm *)lParam;
		GetDlgItemText(dialog, 0x46b, format, sizeof(format));
		sprintf(text, format, confirm->isDog ? "Dogz" : "Catz", confirm->name, confirm->name, confirm->isDog ? "Dogz" : "Catz");
		SetDlgItemText(dialog, 0x46b, text);
		GetDlgItemText(dialog, 0x46d, format, sizeof(format));
		sprintf(text, format, confirm->name, confirm->name, confirm->name);
		SetDlgItemText(dialog, 0x46d, text);
		return TRUE;
	}
	case WM_COMMAND:
		switch (LOWORD(wParam)) {
		case IDOK:
			CleanEndDialog(dialog, IDOK);
			break;
		case IDCANCEL:
			CleanEndDialog(dialog, IDCANCEL);
			break;
		case IDHELP:
			DoHelpThing(false);
			break;
		}
		break;
	}
	return FALSE;
}

int __stdcall ImportWaitDlgProc(HWND dialog, unsigned int message, unsigned int wParam, long lParam)
{
	char format[512];
	char text[512];
	switch (message) {
	case WM_INITDIALOG:
		GetDlgItemText(dialog, 0x490, format, 256);
		sprintf(text, format, lParam);
		SetDlgItemText(dialog, 0x490, text);
		return TRUE;
	}
	return FALSE;
}

int __stdcall ImportPetzIIWaitDlgProc(HWND dialog, unsigned int message, unsigned int wParam, long lParam)
{
	char format[256];
	char text[256];
	switch (message) {
	case WM_INITDIALOG:
		GetPetzString(lParam > 1 ? 0x1c04 : 0x1c03, format, sizeof(format));
		if (lParam > 1)
			sprintf(text, format, lParam);
		else
			strcpy(text, format);
		SetDlgItemText(dialog, 0x490, text);
		return TRUE;
	}
	return FALSE;
}

HWND DoImportPetzIIWaitDialog(int count)
{
	g_DlgGlobals->m_dialogs++;
	HWND dialog = CreateDialogParam(g_ShlGlobals->m_instance, MAKEINTRESOURCE(178), g_ShlGlobals->m_window, (DLGPROC)ImportPetzIIWaitDlgProc, count);
	ShowWindow(dialog, SW_SHOW);
	UpdateWindow(dialog);
	return dialog;
}

// Makes a pet of a breed with the old name, age and colours. All else is new.
static void CreatePet(const char *name, int age, const char *breed, int breedID, PetSavedColorInfo &colors, bool isDog, bool isFemale)
{
	cprintf(4, "==+==>> creating pet with name \"%s\", age = %d, dllName = \"%s\"", name, age, breed);
	LoadInfo info;
	PetzInfo petzInfo;
	char petName[MAX_PATH];
	char file[MAX_PATH];
	int ageNow = Clamp(PetzInfo::GetJuvenileAge() + age, 1, 99);
	CreateDirectory(CShlGlobals::MakeFullPath("\\Adopted Petz\\", 0), 0);
	strcpy(petName, name);
	XSystem::StripTrailingBlanksAndNonLegalChars(petName);
	if (strcmp(petName, name) != 0)
		WarnErr::SmartMessageBox(GetImportWindow(), 0x1bce, 0x1bcf, 0, name, petName);
	FILE *other;
	do {
		strcpy(file, "\\Adopted Petz\\");
		strcat(file, petName);
		strcat(file, ".pet");
		cprintf(4, "created pet name is '%s'", file);
		other = Petzfopen(file, "rb", false);
		if (other) {
			fclose(other);
			if (!ResolveDuplicateName(petName))
				return;
		}
	} while (other);
	XCursor::theirCursor->JumpCutToCursor((CursorType)-99, false);
	info.m_id = GetNewSessionID(3000);
	info.m_count = 0;
	strcpy(info.m_displayName, isDog ? "\\Resource\\Dogz\\" : "\\Resource\\Catz\\");
	strcat(info.m_displayName, breed);
	strcpy(info.m_file, petName);
	info.m_flags = 1;
	info.m_type = isDog ? 1 : 0;
	info.m_guid.MakeGUID();
	g_DlgGlobals->m_dialogs++;
	HWND wait = CreateDialogParam(g_ShlGlobals->m_instance, MAKEINTRESOURCE(178), GetImportWindow(), (DLGPROC)ImportWaitDlgProc, (LPARAM)petName);
	ShowWindow(wait, SW_SHOW);
	UpdateWindow(wait);
	PetSprite *pet = dynamic_cast<PetSprite *>(XDownload::DLLNew((ELoadType)0, info.m_displayName, info.m_count));
	if (!pet) {
		WarnErr::SmartMessageBox(GetImportWindow(), 0x1bc9, 0x1bbf, MB_ICONSTOP, petName, info.m_displayName);
		XCursor::theirCursor->JumpCutToCursor((CursorType)0, true);
		DestroyWindow(wait);
		return;
	}
	LoadString(*(pet->m_libraries ? pet->m_libraries->GetInstanceList() : &XDownload::s_NullLibInstance), 1001, info.m_baseName, sizeof(info.m_baseName));
	strcpy(info.m_name, DownloadInfo::GetVisualBreedFromBreedName(info.m_baseName, (ELoadType)info.m_type));
	EShlMode mode = g_ShlGlobals->m_shellMode;
	g_ShlGlobals->m_shellMode = (EShlMode)0;
	try {
		pet->m_petzInfo->m_5bba8 = new TextInfo(g_ShlGlobals->m_userName, -1);
		pet->m_petzInfo->m_biorhythms[8].SetVal(ageNow);
		pet->m_internals.m_000c = breedID;
		pet->InitBreedSprite(info, true);
		pet->m_petzInfo->m_colors = colors;
		pet->m_ballz->LoadChangedColors(colors);
		pet->m_petzInfo->m_biorhythms[8].SetVal(ageNow);
		pet->UpdateLinezFileStuff();
		pet->CreateHeadShot((ColorTypes)0xf3);
		LARGE_INTEGER counter;
		QueryPerformanceCounter(&counter);
		pet->m_petzInfo->m_9bc = counter.LowPart;
		pet->m_petzInfo->m_5bb78 = new VeterinaryHistory;
		pet->m_petzInfo->m_5bb7c = new AssociationMatrix;
		pet->m_petzInfo->m_5bb88 = new Genome;
		pet->CreateGenome(*pet->m_petzInfo->m_5bb88);
		pet->m_petzInfo->m_5bb80 = pet->m_petzInfo->m_5bb88->CreateSpriteAttitudes();
		pet->m_petzInfo->m_5bb84 = pet->m_petzInfo->m_5bb88->CreateBehaviorAttitudes();
		pet->m_petzInfo->m_5bb94 = 0;
		pet->m_petzInfo->m_5bb98 = false;
		pet->m_petzInfo->m_5bba0 = isFemale;
		pet->m_petzInfo->m_5bba1 = false;
		pet->m_petzInfo->m_isDependent = false;
		AncestryInfo *ancestry = new AncestryInfo(isFemale, true);
		ancestry->m_id = info.m_guid;
		ancestry->m_adopted = XTimestamp();
		ancestry->SetName(info.m_file);
		ancestry->SetBreed(info.m_baseName);
		ancestry->SetAdopter(g_ShlGlobals->m_userName);
		pet->m_petzInfo->m_5bba4 = ancestry;
		pet->m_petzInfo->m_5bbac = new CommentInfo;
		pet->m_petzInfo->m_5bbbc = rand2(100000, 999999);
		pet->m_petzInfo->m_5bbc0 = 0;
		pet->m_petzInfo->m_5bbc4 = 0;
		pet->m_petzInfo->m_5bbc8 = false;
		pet->m_petzInfo->m_5bbf0 = pet->ComputeMatchmakerID();
		pet->LoadPetBiorhythms();
		pet->m_petzInfo->m_biorhythms[8].SetVal(ageNow);
		PetzInfo::s_AdoptedPetLoadInfo.Append(info);
		PetzInfo::s_AdoptedPetPetzInfo.Append(pet->m_petzInfo);
		g_SSvGlobals->SetNumAdoptedPetz();
		pet->SavePetzInfo(true);
		if (DirSpyTask::g_MonitorPetDir)
			DirSpyTask::g_MonitorPetDir->Lock();
		PetzInfo::SaveAnAdoptedPet(info, *pet->m_petzInfo, true);
		if (DirSpyTask::g_MonitorPetDir)
			DirSpyTask::g_MonitorPetDir->Unlock(true);
		g_ShlGlobals->m_shellMode = mode;
		SafeDelete(pet);
		if (theImportProgressDialog)
			ShowWindow(theImportProgressDialog, SW_SHOW);
		DestroyWindow(wait);
		XCursor::theirCursor->JumpCutToCursor((CursorType)0, true);
		WarnErr::SmartMessageBox(GetImportWindow(), isDog ? 0x1bbd : 0x1bbe, 0x1bbc, 0, petName, petName);
		theNumImportedPetz++;
	}
	catch (ErrorType) {
		g_ShlGlobals->m_shellMode = mode;
		delete pet;
		DestroyWindow(wait);
		XCursor::theirCursor->JumpCutToCursor((CursorType)0, true);
#line 1675
		PETZ_THROW(XApex::theirError);
	}
}
