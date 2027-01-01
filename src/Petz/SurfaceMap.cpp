#include "PetzCommon.h"
#include "XStruct.h"
#include "XMemory.h"
#include "ShlGlobals.h"
#include "XDrawPort.h"
#include "SurfaceMap.h"

SurfaceMap::SurfaceMap()
	: m_smoothHorizon(-1), m_kinds(0), m_height(0), m_width(0), m_cell(0), m_horizon(0), m_wall(0) {}

SurfaceMap::SurfaceMap(int height, int width, int cell, const unsigned char *kinds, const int *horizon, const int *other)
	: m_smoothHorizon(-1), m_kinds(0), m_height(0), m_width(0), m_cell(0), m_horizon(0), m_wall(0)
{
	unsigned char *newKinds = 0;
	int *newHorizon = 0, *newOther;
	if (!kinds) {
		newKinds = new unsigned char[height * width];
		memset(newKinds, 0, height * width);
	}
	if (!horizon) {
		newHorizon = new int[width];
		memset(newHorizon, 0, width * sizeof(int));
	}
	if (!other) {
		newOther = new int[width];
		memset(newOther, 0, width * sizeof(int));
	}
	SetSurfaceMap(height, width, cell, kinds ? kinds : newKinds, horizon ? horizon : newHorizon, other ? other : newOther);
}

SurfaceMap::SurfaceMap(const char *name, const XLibraryList *libraries)
	: m_smoothHorizon(-1), m_kinds(0), m_height(0), m_width(0), m_cell(0), m_horizon(0), m_wall(0)
{
	XMemory file(libraries);
	if (file.XLoadFromFile(name, "rb", 0, true) == eNoError) {
		file.fread(&m_cell, sizeof(m_cell), 1);
		file.fread(&m_height, sizeof(m_height), 1);
		file.fread(&m_width, sizeof(m_width), 1);
		m_kinds = new unsigned char[m_width * m_height];
		file.fread(m_kinds, 1, m_width * m_height);
		m_horizon = new int[m_width];
		file.fread(m_horizon, sizeof(int), m_width);
		m_wall = new int[m_width];
		file.fread(m_wall, sizeof(int), m_width);
	}
}

SurfaceMap::SurfaceMap(const SurfaceMap &other)
	: m_smoothHorizon(-1), m_kinds(0), m_height(other.m_height), m_width(other.m_width), m_cell(other.m_cell), m_horizon(0), m_wall(0)
{
	if (other.m_kinds) {
		unsigned int size = m_width * m_height;
		m_kinds = new unsigned char[size];
		memcpy(m_kinds, other.m_kinds, size);
	}
	if (other.m_horizon) {
		m_horizon = new int[m_width];
		memcpy(m_horizon, other.m_horizon, m_width * sizeof(int));
	}
	if (other.m_wall) {
		m_wall = new int[m_width];
		memcpy(m_wall, other.m_wall, m_width * sizeof(int));
	}
}

SurfaceMap::~SurfaceMap()
{
	if (m_kinds)
		delete m_kinds;
	if (m_horizon)
		delete m_horizon;
	if (m_wall)
		delete m_wall;
}

void SurfaceMap::SetSurfaceMap(int height, int width, int cell, const unsigned char *kinds, const int *horizon, const int *other)
{
	if (cell > 0)
		m_cell = cell;
	if (height > 0)
		m_height = height;
	if (width > 0)
		m_width = width;
	if (kinds) {
		if (m_kinds)
			delete m_kinds;
		m_kinds = new unsigned char[m_width * m_height];
		memcpy(m_kinds, kinds, m_width * m_height);
	}
	if (horizon) {
		m_smoothHorizon = -1;
		if (m_horizon)
			delete m_horizon;
		m_horizon = new int[m_width];
		memcpy(m_horizon, horizon, m_width * sizeof(int));
	}
	if (other) {
		if (m_wall)
			delete m_wall;
		m_wall = new int[m_width];
		memcpy(m_wall, other, m_width * sizeof(int));
	}
}

void SurfaceMap::SeeAllSurfaces()
{
	int colors[256];
	for (unsigned int i = 0; i < 256; i++)
		colors[i] = i;
	colors[1] = 1;
	colors[2] = 2;
	colors[3] = 3;
	colors[5] = 5;
	colors[6] = 6;
	colors[8] = 244;
	colors[11] = 249;
	colors[12] = 250;
	colors[13] = 251;
	colors[14] = 252;
	XTRect<int, long> cell = { 0, 0, m_cell, m_cell };
	unsigned int at = 0;
	for (unsigned int y = 0; y < m_height; y++) {
		for (unsigned int x = 0; x < m_width; x++) {
			XDrawPort::theirScreenDrawPort->XFillRect(cell, colors[m_kinds[at++]]);
			cell.Offset(m_cell, 0);
		}
		cell.Offset(-cell.left, m_cell);
	}
}

double SurfaceMap::GetBounceyAt(const XTPoint<int> &place, double speed) const
{
	XTPoint<int> p = place;
	const XTRect<int, long> &screen = g_ShlGlobals->m_screen;
	p.x = Max(p.x, screen.left);
	p.x = Min(p.x, screen.right);
	p.y = Max(p.y, screen.top);
	p.y = Min(p.y, screen.bottom);
	if (p.x == g_ShlGlobals->m_screen.right)
		p.x--;
	if (p.y == g_ShlGlobals->m_screen.bottom)
		p.y--;
	switch (m_kinds[p.y / m_cell * m_width + p.x / m_cell]) {
	case 3:
	case 8:
		return speed * 0.01;
	case 1:
	case 2:
	case 5:
		return speed * 0.005;
	default:
		return 0;
	}
}

void SurfaceMap::ComputeSmoothHorizon()
{
	unsigned int sum = 0;
	for (unsigned int i = 0; i < m_width; i++)
		sum += m_horizon[i];
	m_smoothHorizon = sum / m_width;
}

int SurfaceMap::GetLowestHorizonAt(int from, int to) const
{
	int lowest = -1;
	XTRect<int, long> screen = g_ShlGlobals->m_screen;
	if (from < screen.left)
		from = screen.left;
	if (from >= screen.right)
		from = screen.right - 1;
	if (to < screen.left)
		to = screen.left;
	if (to >= screen.right)
		to = screen.right - 1;
	int last = to / m_cell;
	for (int i = from / m_cell; i <= last; i++)
		if (m_horizon[i] > lowest)
			lowest = m_horizon[i];
	return lowest;
}
