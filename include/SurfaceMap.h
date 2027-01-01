// What the ground of a scene is made of, in square cells. Names of functions true, of fields guessed.
#ifndef SURFACEMAP_H
#define SURFACEMAP_H

#include "ShlGlobals.h"
#include "XPoint.h"

class XLibraryList;

class SurfaceMap {
public:
	SurfaceMap();
	SurfaceMap(int height, int width, int cell, const unsigned char *kinds, const int *horizon, const int *other);
	SurfaceMap(const char *name, const XLibraryList *libraries);
	SurfaceMap(const SurfaceMap &other);
	virtual ~SurfaceMap();
	virtual void SetSurfaceMap(int height, int width, int cell, const unsigned char *kinds, const int *horizon, const int *other);
	virtual double GetBounceyAt(const XTPoint<int> &place, double speed) const;
	void SeeAllSurfaces();
	void ComputeSmoothHorizon();
	int GetLowestHorizonAt(int from, int to) const;
	// guessed name: the place, brought onto the screen
	XTPoint<int> GetPlaceOnScreen(const XTPoint<int> &place) const
	{
		XTPoint<int> p = place;
		const XTRect<int, long> &screen = g_ShlGlobals->m_screen;
		p.x = max(p.x, screen.left);
		p.x = min(p.x, screen.right);
		p.y = max(p.y, screen.top);
		p.y = min(p.y, screen.bottom);
		if (p.x == g_ShlGlobals->m_screen.right)
			p.x--;
		if (p.y == g_ShlGlobals->m_screen.bottom)
			p.y--;
		return p;
	}
	// guessed names, by the functions of DownloadArea that they stand in
	int GetSurfaceAt(const XTPoint<int> &place) const
	{
		XTPoint<int> p = GetPlaceOnScreen(place);
		return m_kinds[p.y / m_cell * m_width + p.x / m_cell];
	}
	int GetHorizonAt(const XTPoint<int> &place) const
	{
		XTPoint<int> p = place;
		const XTRect<int, long> &screen = g_ShlGlobals->m_screen;
		p.x = max(p.x, screen.left);
		p.x = min(p.x, screen.right);
		p.y = max(p.y, screen.top);
		p.y = min(p.y, screen.bottom);
		if (p.x == g_ShlGlobals->m_screen.right)
			p.x--;
		if (p.y == g_ShlGlobals->m_screen.bottom)
			p.y--;
		return m_horizon[p.x / m_cell];
	}
	int GetTheWallAt(const XTPoint<int> &place) const
	{
		XTPoint<int> p = place;
		const XTRect<int, long> &screen = g_ShlGlobals->m_screen;
		p.x = max(p.x, screen.left);
		p.x = min(p.x, screen.right);
		p.y = max(p.y, screen.top);
		p.y = min(p.y, screen.bottom);
		if (p.x == g_ShlGlobals->m_screen.right)
			p.x--;
		if (p.y == g_ShlGlobals->m_screen.bottom)
			p.y--;
		return m_wall[p.x / m_cell];
	}
	int GetSmoothHorizon()
	{
		if (m_smoothHorizon == -1)
			ComputeSmoothHorizon();
		return m_smoothHorizon;
	}

private:
	int m_smoothHorizon;		// 0x04  -1: not known
	unsigned char *m_kinds;		// 0x08  one per cell
	unsigned int m_height;		// 0x0c  cells
	unsigned int m_width;		// 0x10
	int m_cell;			// 0x14  side of a cell on the screen
	int *m_horizon;			// 0x18  one per column
	int *m_wall;			// 0x1c  one per column
};

#endif
