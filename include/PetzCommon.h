// What every source file of the game includes: all 220 objects have the initialisers of these
// constants. The file's real name is not known; the names of the constants are.
//
// The order is proven by the numbers of the initialisers (_$E18, 21, ... 39) and by where inline
// functions stand among them. <dsound.h> and <shlobj.h> are likely, not proven. Some inline functions
// before M_PI are still missing: see docs/common_header.md, also for how it is measured
// (tools/header_measure.py).
#ifndef PETZCOMMON_H
#define PETZCOMMON_H

#include <windows.h>
#include <mmsystem.h>
#include <dsound.h>
#include <shlobj.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <math.h>
#include <fstream.h>
#include <strstrea.h>	// guessed: objects 1, 3, 46, 49 and 132 use it, nothing shows that all have it

// verbassert.dll
extern "C" __declspec(dllimport) void InitStackTraceLibrary();

// Guessed: something static whose initialiser is one call; the exe has no name for it. The compiler lays
// out .bss by a hash of the names, and the gap it leaves shows between which neighbours it stands: behind
// M_RAD_PER_ANG, in WarnErr.cpp behind s_ErrorIndex too, in XSound.cpp before s_pSoundNameBuffer.
// s_StackTraceInitializer fits all complete objects (so does g_InitStackTrace); s_StackTraceInit fails
// in XSound.cpp, s_InitStackTraceLibrary in another (docs/compiler_habits.md).
static struct StackTraceInit {
	StackTraceInit() { InitStackTraceLibrary(); }
} s_StackTraceInitializer;

void *operator new(unsigned int size);
void operator delete(void *p);

// Everywhere a pointer is deleted, it is tested before and zeroed after. The name is that of
// ?SafeDelete@@YAXAAPAVXLibraryList@@@Z; whether all the others are this same template is guessed.
template <class T> inline void SafeDelete(T *&p)
{
	if (p) {
		delete p;
		p = 0;
	}
}

// the same for arrays; true name
template <class T> inline void SafeDeleteVector(T *&p)
{
	if (p) {
		delete[] p;
		p = 0;
	}
}

#include "MyString.h"
#include "XDLink.h"
#include "XRefCount.h"
#include "XPoint.h"
#include "XTimestamp.h"

static const double M_PI = 3.14159265358979323846;
static const double M_PI_2 = 1.57079632679489661923;
static const double M_2PI = 6.28318530717958647692;

static const double pi = M_PI;
static const double halfpi = M_PI_2;
static const double twoPi = M_2PI;
static const double M_DEG_PER_RAD = 180.0 / M_PI;
static const double M_RAD_PER_DEG = M_PI / 180.0;
static const double M_ANG_PER_RAD = 256.0 / M_2PI;
static const double M_RAD_PER_ANG = M_2PI / 256.0;

#include "myistrstream.h"

// printing to a console, empty in the released game
inline void cprintf(unsigned long, const char *, ...) {}
inline void dprintf(const char *, ...) {}

// The last error. Here and not in XMemory.h because the JPEG library needs it (x_jerror.cpp) and otherwise
// nothing of the game: guessed.
enum ErrorType { eNoError = 0 };	// true name; the value names are guessed

class XApex {
public:
	static ErrorType theirError;
	static ErrorType lastClearedError;
	static char theirErrorParamString1[1024];	// sizes by their places
	static char theirErrorParamString2[1024];

	// guessed name
	static void ClearError()
	{
		lastClearedError = theirError;
		theirError = eNoError;
	}
};

// Guessed name. One statement in one line, by the line records of the exe.
#define PETZ_THROW(e) { XApex::theirError = (ErrorType)(e); \
	dprintf("%s(%d) : Petz Exception %d thrown", __FILE__, __LINE__, (e)); throw XApex::theirError; }

// The engine. That these stand here, behind the constants, is proven by the numbers of the initialisers: each
// static data member takes one, and all files have the same 33 (XApex 4, XDrawPort 15, XAbstractDraw,
// XLibraryList, XRotation, XIntRotation, XTexture::XTiled, XSkeleton, XSpeciesInfo 2, XSystem, XSound,
// XDownload 2, XDownloadBase, XBallzData). XBallzData is shown by objects 36, 50 and 51 together; that XCursor is not
// among them is guessed. Their order is not proven, nor whether there is a header between.
// XStruct, PfVector and XMemory have no statics; the others need them. See docs/common_header.md.
#include "XStruct.h"
#include "PfVector.h"
#include "XSystem.h"
#include "XLibraryList.h"
#include "XMemory.h"
#include "XDrawPort.h"
#include "XTexture.h"
#include "XRotation.h"
#include "xdownload.h"
#include "XSound.h"
#include "XSpeciesInfo.h"
#include "XSkeleton.h"
#include "XBallz.h"
// Likely: the inline functions of XSprite, XRegion and StateMachine stand at the very end of objects 62, 55 and 65,
// as only those of this header do. XLinez.h is supported by the order of 36, 1 and 56, which all need Linez, and
// ScriptSprite.h by that of 56, 60 and 68.
#include "XSprite.h"
#include "Filmstrip.h"
#include "XStateMachine.h"
#include "XLinez.h"
#include "ScriptSprite.h"

#endif
