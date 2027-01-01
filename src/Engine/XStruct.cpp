#include "PetzCommon.h"
#include "XStruct.h"
#include "ShlGlobals.h"
#include "CXRGBColor.h"

ErrorType XApex::theirError = eNoError;
ErrorType XApex::lastClearedError = eNoError;
char XApex::theirErrorParamString1[1024] = "<<NULL>>";
char XApex::theirErrorParamString2[1024] = "<<NULL>>";

long theSinTable[257];
long theCosTable[257];
long *theCosTablePtr;
long *theSinTablePtr;

XTimestamp::XTimestamp(int month, int day, int year)
{
	time_t now = time(0);
	tm t = *localtime(&now);
	month--;
	t.tm_sec = 0; t.tm_min = 0; t.tm_hour = 0;
	if (day > 0) t.tm_mday = day;
	if (month > 0) t.tm_mon = month;
	if (year > 0) t.tm_year = year - 1900;
	t.tm_wday = 0;
	t.tm_yday = 0;
	m_time = mktime(&t);
	if (m_time == -1) {
		t.tm_mday = 1; t.tm_mon = 0;
		m_time = mktime(&t) + (month * 30 + day - 1) * 86400;
	}
}

// Writes the last zero far behind the text if it was cut: an error of the original.
void SafeStringCopy(char *to, const char *from, unsigned int size)
{
	for (unsigned int i = 0; i < size; i++) {
		if ((*to++ = *from++) == 0)
			return;
	}
	to[size - 1] = 0;
}

FILE *Petzfopen(const char *name, const char *mode, bool mustExist)
{
	char path[300], ownMode[8];
	const char *p = name;
	path[0] = 0;
	strcpy(ownMode, mode);
	if (!((*name >= 'a' && *name <= 'z' || *name >= 'A' && *name <= 'Z') && name[1] == ':') && !(*name == '\\' && name[1] == '\\')) {
		if (*p != '/' && *p != '\\') do p++; while (*p);
		strcpy(path, g_ShlGlobals->m_rootPath);
	}
	strcat(path, name);
	FILE *file = fopen(path, ownMode);
	if (!file && mustExist) {
		SafeStringCopy(XApex::theirErrorParamString1, path, sizeof(XApex::theirErrorParamString1) - 1);
#line 164
		PETZ_THROW(6);
	}
	return file;
}

char *ReplaceExtension(char *to, const char *from, const char *extension)
{
	if (to != from)
		strcpy(to, from);
	if (strrchr(to, '.'))
		*strrchr(to, '.') = 0;
	strcat(to, extension);
	return to;
}

char *RemoveNewline(char *text)
{
	char *p = strrchr(text, '\n');
	if (p) *p = 0;
	p = strrchr(text, '\r');
	if (p) *p = 0;
	return text;
}

char *RemoveExtension(char *name)
{
	if (strrchr(name, '.'))
		*strrchr(name, '.') = 0;
	return name;
}

char *GetExtension(char *to, const char *name)
{
	const char *p = strrchr(name, '.');
	if (p)
		strcpy(to, p + 1);
	else
		*to = 0;
	return to;
}

char *GetFilenameWOExtension(char *to, const char *name)
{
	const char *p = strrchr(name, '\\');
	if (p && *++p)
		strcpy(to, p);
	else
		strcpy(to, name);
	char *dot = strrchr(to, '.');
	if (dot)
		*dot = 0;
	return to;
}

char *GetPenultimateDirectory(char *to, const char *name)
{
	char path[400];
	*to = 0;
	strcpy(path, name);
	if (strrchr(path, '\\'))
		*strrchr(path, '\\') = 0;
	if (strrchr(path, '\\'))
		strcpy(to, strrchr(path, '\\') + 1);
	else
		strcpy(to, path);
	return to;
}

char *GetFilename(char *to, const char *name)
{
	*to = 0;
	const char *p = strrchr(name, '\\');
	if (p)
		strcpy(to, p + 1);
	else
		strcpy(to, name);
	return to;
}

char *RemoveFilename(char *name)
{
	if (strrchr(name, '\\'))
		strrchr(name, '\\')[1] = 0;
	if (strrchr(name, '/'))
		strrchr(name, '/')[1] = 0;
	return name;
}

char *StripTrailingBlanks(char *text)
{
	for (int i = strlen(text) - 1; i >= 0 && text[i] == ' '; i--)
		text[i] = 0;
	return text;
}

void Randomize()
{
	srand(timeGetTime() / 17);
}

void InitMath()
{
	Randomize();
	dprintf("initing sin/cos table");
	for (int i = 0; i <= 256; i++) {
		double angle = (i - 128) * pi / 128.0;
		theCosTable[i] = _fround(cos(angle) * 256.0);
		theSinTable[i] = _fround(sin(angle) * 256.0);
	}
	theCosTablePtr = &theCosTable[128];
	theSinTablePtr = &theSinTable[128];
}

int DiffAngle(int from, int to)
{
	if (to < from)
		to += (unsigned int)(from - to + 255) / 256 * 256;
	return to - from;
}

int MinDiffAngle(int from, int to)
{
	int angle = DiffAngle(from, to);
	return angle > 128 ? angle - 256 : angle;
}

int NormalizeAngleFunc(int angle)
{
	if (angle < -128) angle += (unsigned int)(-128 - angle + 255) / 256 * 256;
	if (angle > 128) angle -= (unsigned int)(angle - 128 + 255) / 256 * 256;
	return angle;
}

int ReflectAngle(int angle)
{
	if (angle > 0)
		return 128 - angle;
	return -128 - angle;
}

int Inclination(XTPoint<int> *from, XTPoint<int> *to)
{
	int x = to->x - from->x, y = to->y - from->y;
	int angle = ArcTan(x, y);
	if (angle < 0)
		angle += 128;
	if (angle >= 64)
		angle = 128 - angle;
	return angle;
}

void ProjectPoint(XTPoint<int> *p, int angle, long length)
{
	p->x += -(theSinTable[ShortestAngle(angle) + 128] * length / 256);
	p->y += theCosTable[ShortestAngle(angle) + 128] * length / 256;
}

void NormalizeVector(XTPoint<int> *v, long length)
{
	if (v->x || v->y) {
		int angle = ArcTan(v->x, v->y);
		v->x = theCosTable[angle + 128] * length / 256;
		v->y = theSinTable[angle + 128] * length / 256;
	}
}

int PickFrom2(int a, int b)
{
	switch ((rand() >> 2) % 2) {
	case 0: return a;
	case 1: return b;
	}
	return a;
}

int PickFrom3(int a, int b, int c)
{
	switch ((rand() >> 2) % 3) {
	case 0: return a;
	case 1: return b;
	case 2: return c;
	}
	return a;
}

int PickFrom4(int a, int b, int c, int d)
{
	switch ((rand() >> 2) % 4) {
	case 0: return a;
	case 1: return b;
	case 2: return c;
	case 3: return d;
	}
	return a;
}

int PickFrom5(int a, int b, int c, int d, int e)
{
	switch ((rand() >> 2) % 5) {
	case 0: return a;
	case 1: return b;
	case 2: return c;
	case 3: return d;
	case 4: return e;
	}
	return a;
}

int PickFrom6(int a, int b, int c, int d, int e, int f)
{
	switch ((rand() >> 2) % 6) {
	case 0: return a;
	case 1: return b;
	case 2: return c;
	case 3: return d;
	case 4: return e;
	case 5: return f;
	}
	return a;
}

int MapValue(int from, int to, int percent)
{
	return from + (to - from) * percent / 100;
}

int ShortestAngle(int angle)
{
	if (angle > 128)
		return angle - 256;
	else if (angle < -128)
		return -256 - angle;
	else
		return angle;
}

int rand2(int low, int high)
{
	int range = high - low;
	if (range <= 0)
		return low;
	return (rand() >> 2) % (range + 1) + low;
}

int randNonInclusive2(int low, int high)
{
	int range = high - low;
	if (range <= 1)
		return low;
	return (rand() >> 2) % (range - 1) + low + 1;
}

// The time from a text as asctime of the C library makes it: "Thu Sep 09 22:47:40 1999".
long asctime(const char *text)
{
	char second[3], minute[3], hour[3], day[3], month[4], weekday[4], year[5];
	tm t;
	strncpy(weekday, text, 3); weekday[3] = 0;
	strncpy(month, text + 4, 3); month[3] = 0;
	strncpy(day, text + 8, 2); day[2] = 0;
	strncpy(hour, text + 11, 2); hour[2] = 0;
	strncpy(minute, text + 14, 2); minute[2] = 0;
	strncpy(second, text + 17, 2); second[2] = 0;
	strncpy(year, text + 20, 4); year[4] = 0;
	int monthNumber = 12 - strspn(strstr("JanFebMarAprMayJunJulAugSepOctNovDec", month), "JanFebMarAprMayJunJulAugSepOctNovDec") / 3;
	int weekdayNumber = 7 - strspn(strstr("SunMonTueWedThuFriSat", weekday), "SunMonTueWedThuFriSat") / 3;
	t.tm_sec = atoi(second); t.tm_min = atoi(minute); t.tm_hour = atoi(hour); t.tm_mday = atoi(day);
	t.tm_mon = monthNumber; t.tm_year = atoi(year) - 1900; t.tm_wday = weekdayNumber; t.tm_yday = 0; t.tm_isdst = 1;
	return mktime(&t);
}

CXRGBColor::CXRGBColor()
{
	m_red = 0;
	m_green = 0;
	m_blue = 0;
}

CXRGBColor::CXRGBColor(unsigned char red, unsigned char green, unsigned char blue)
{
	m_red = red; m_green = green; m_blue = blue;
}

// guessed name; XDrawPort.cpp has the same
static inline XRGBColor_tag GetIdealColor(int index)
{
	XRGBColor_tag color;
	color.red = XAbstractDraw::theirIdealBitmap.bmiColors[index].rgbRed;
	color.green = XAbstractDraw::theirIdealBitmap.bmiColors[index].rgbGreen;
	color.blue = XAbstractDraw::theirIdealBitmap.bmiColors[index].rgbBlue;
	return color;
}

CXRGBColor::CXRGBColor(int color)
{
	if (color >= 0) {
		if (color < 256)
			*this = GetIdealColor(color);
	} else {
		m_red = color >> 16; m_green = color >> 8; m_blue = color;
	}
}

CXRGBColor::CXRGBColor(const XRGBColor_tag &color)
{
	m_red = color.red;
	m_blue = color.blue;
	m_green = color.green;
}

CXRGBColor::operator int()
{
	return 0x80000000 | m_red << 16 | m_green << 8 | m_blue;
}

CXRGBColor::operator XRGBColor_tag()
{
	XRGBColor_tag color;
	color.red = m_red;
	color.green = m_green;
	color.blue = m_blue;
	return color;
}

CXRGBColor::operator=(XRGBColor_tag color)
{
	m_red = color.red;
	m_blue = color.blue;
	m_green = color.green;
}

CXRGBColor::operator=(CXRGBColor color)
{
	m_red = color.m_red;
	m_blue = color.m_blue;
	m_green = color.m_green;
}

short CXRGBColor::Make16BitIndex()
{
	return (m_red & 0xf8) << 7 | (m_green & 0xf8) << 2 | m_blue >> 3;
}

int CXRGBColor::GetPaletteIndex()
{
	return XDrawPort::XRGBToIndex(*this);
}
