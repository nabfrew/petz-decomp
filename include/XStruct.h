// Small mathematics and helpers that much of the game uses (XStruct.cpp). The names of the functions,
// tables and templates are true, those of parameters guessed.
#ifndef XSTRUCT_H
#define XSTRUCT_H

#include "XPoint.h"

// guessed names
template <class T> inline const T &Min(const T &a, const T &b) { return a < b ? a : b; }
template <class T> inline const T &Max(const T &a, const T &b) { return a > b ? a : b; }
// guessed name; that it takes references is proven, the numbers are put on the stack (XFurInfo, XDrawPort, XBallz)
template <class T> inline const T &Clamp(const T &a, const T &low, const T &high) { return a < low ? low : a > high ? high : a; }
inline int Abs(const int &a) { return a < 0 ? -a : a; }

// sine and cosine times 256, for angles from -128 to 128: a circle has 256 parts
extern long theCosTable[257];
extern long theSinTable[257];

// guessed name: the angle of a direction, a circle has 256 parts
inline int ArcTan(int x, int y)
{
	if (x == 0 && y == 0)
		return 0;
	double angle = atan2(y, x);
	angle = angle * 256.0 / twoPi;
	return _fround(angle);
}

// guessed names: the game counts time in parts of 17 milliseconds, about 60 a second
inline DWORD GetTicks() { return timeGetTime() / 17; }
#define TICKS_PER_SECOND 60U

// Defined in XStruct.cpp, names and parameter types true. That they are declared here is supported by the
// order of loads in four functions (docs/common_header.md), not proven.
void SafeStringCopy(char *to, const char *from, unsigned int size);
FILE *Petzfopen(const char *name, const char *mode, bool mustExist);
char *ReplaceExtension(char *to, const char *from, const char *extension);
char *RemoveNewline(char *text);
char *RemoveExtension(char *name);
char *GetExtension(char *to, const char *name);
char *GetFilenameWOExtension(char *to, const char *name);
char *GetPenultimateDirectory(char *to, const char *name);
char *GetFilename(char *to, const char *name);
char *RemoveFilename(char *name);
char *StripTrailingBlanks(char *text);
void InitMath();
int DiffAngle(int from, int to);
int MinDiffAngle(int from, int to);
int Inclination(XTPoint<int> *from, XTPoint<int> *to);
void ProjectPoint(XTPoint<int> *p, int angle, long length);
int PickFrom4(int a, int b, int c, int d);
int PickFrom5(int a, int b, int c, int d, int e);
int PickFrom6(int a, int b, int c, int d, int e, int f);
int MapValue(int from, int to, int percent);
int ShortestAngle(int angle);
int randNonInclusive2(int low, int high);
long asctime(const char *text);
void Randomize();
int ReflectAngle(int angle);
void NormalizeVector(XTPoint<int> *v, long length);
int PickFrom2(int a, int b);
int PickFrom3(int a, int b, int c);
int rand2(int low, int high);
int NormalizeAngleFunc(int angle);

// guessed name
inline int AddAngles(int a, int b) { return NormalizeAngleFunc(a + b); }

// guessed name: true n times out of a hundred
inline int Random() { return rand() >> 2; }
inline int Rand(int n) { return Random() % n; }
inline bool PercentChance(int n) { return (rand() >> 2) % 100 < n; }

#endif
