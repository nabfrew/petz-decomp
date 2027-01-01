// The scenes of the game.
// Names of functions and types true, of fields guessed; m_xxxx: its place, use not known. Made by
// tools/make_header.py; so far only Host.cpp puts it to the test, with the name and MakeHoleHere.
#ifndef AREA_H
#define AREA_H

#include "AlpoSprite.h"
#include "Host.h"
#include "ShlGlobals.h"
#include "MyString.h"
#include "XPolyRegion.h"
#include <limits.h>
#include "LoadInfo.h"
#include "AlpoSprite.h"

class Ledge;
class PetSprite;
class Sprite_Lair;
class Sprite_Hole;
class Sprite_Dirt;
class XLibraryList;
struct HBITMAP__;
enum EAreaAdj;
enum ESurface;
enum ESurfaceAdj;
enum EFoot;
enum EShlMode;

// Where a scene has its window, as it is kept in the registry. Fields guessed by Area_Playpen.
struct AreaLocationData {
	bool HasPlace() const { return m_rect.left < m_rect.right && m_rect.top < m_rect.bottom; }
	void SetNull() { m_rect.SetNull(); }
	// guessed; the order is that of Area_Playpen::RealInitArea, operator= of XTRect has another
	void SetRect(const XTRect<int, long> &rect)
	{
		m_rect.left = rect.left;
		m_rect.top = rect.top;
		m_rect.right = rect.right;
		m_rect.bottom = rect.bottom;
	}

	XTRect<int, long> m_rect;	// 0x00
	bool m_iconic;			// 0x10
	bool m_zoomed;			// 0x11; size true: 0x14 bytes
};

class Area : public Host {
public:
	virtual void InitArea() { RealInitArea(); }	// 0x030
	virtual Area *CreateSiblingArea(const char *) { return 0; }	// 0x034
	virtual bool GetIsNeeded() const { return true; }	// 0x038
	virtual bool GetIsIndoor() const { return true; }	// 0x03c
	virtual bool UsesBackground() const { return false; }	// 0x040
	virtual void LoadBackground();	// 0x044
	virtual const XRegion &GetAdjRegion(EAreaAdj adj) const { return m_065c[adj]; }	// 0x048
	virtual void SetAdjRegion() { }	// 0x04c
	virtual void GetLedgeList(pfvector<XTSmartPtr<Ledge *>, const char *> &, bool, bool) const;	// 0x050
	virtual const pfvector_safe<Sprite_Lair *> &GetLairList() const { return m_lairs; }	// 0x054
	virtual void SeeAdjRegion();	// 0x058
	virtual void SeeAllLedges();	// 0x05c
	virtual void SeeAllSurfaces() { }	// 0x060
	virtual ESurface GetSurfaceAt(const XTPoint<int> &) const { return (ESurface)0; }	// 0x064
	virtual ESurfaceAdj GetSurfaceAdjAt(const XTPoint<int> &) const { return (ESurfaceAdj)3; }	// 0x068
	virtual int GetHorizonAt(const XTPoint<int> &) const { return 0; }	// 0x06c
	virtual int GetLowestHorizonAt(int, int) const { return 0; }	// 0x070
	virtual int GetSmoothHorizonAt(const XTPoint<int> &) const { return 0; }	// 0x074
	virtual int GetTheWallAt(const XTPoint<int> &) const { return 0; }	// 0x078
	virtual double GetBounceyAt(const XTPoint<int> &, double) const { return 0; }	// 0x07c
	virtual void PlayFootstep(const XTPoint<int> &, bool, EFoot, bool) const { }	// 0x080
	virtual Sprite_Hole *MakeHoleHere(const XTPoint<int> &) const { return 0; }	// 0x084
	virtual Sprite_Dirt *MakeDirtHere(const XTPoint<int> &) const { return 0; }	// 0x088
	virtual bool GetPetzMenuEnabled() const { return true; }	// 0x08c
	virtual void ShowMyWindow() const;	// 0x090
	virtual int GetLoveMood() const { return m_loveMood; }	// 0x094
	virtual bool GetHasCockroaches() const { return false; }	// 0x098
	virtual bool GetHasMice() const { return false; }	// 0x09c
	virtual bool GetHasClimbableWalls() const { return false; }	// 0x0a0
	virtual void GetWorldBoundary(XTRect<int, long> &) const;	// 0x0a4
	virtual bool PatchDownloadedScripts(PetSprite *, const char *, bool) { return false; }	// 0x0a8
	virtual void DoPhysics(AlpoSprite *sprite) const { sprite->DoDefaultPhysics(false); }	// 0x0ac
	virtual void AdjustNormalOrigin() const = 0;	// 0x0b4
	virtual void AdjustNormalOrigin(const AreaLocationData &) const;	// 0x0b0
	virtual char *LoadAreaAboutText(const char *, char *, int) const;	// 0x0b8
	virtual void SetHostCharacterInfo(PetSprite *) { }	// 0x0bc
	virtual const XLibraryList *GetAreaLibraryList() const { return 0; }	// 0x0c0
	virtual void RealInitArea() = 0;	// 0x0c4
	virtual bool GetMoveCase() const { return true; }	// 0x0c8
	virtual bool GetMovePetz() const { return true; }	// 0x0cc
	virtual bool GetShowWind() const { return g_ShlGlobals && g_ShlGlobals->m_2c; }	// 0x0d0
	virtual void MoveMyWindow(bool) { }	// 0x0d4
	virtual void MoveMice();	// 0x0d8
	virtual AreaLocationData &LoadAreaLoc(const char *, AreaLocationData &);	// 0x0dc
	virtual bool RealCheckForWindowChanges(AreaLocationData &, HWND, unsigned int, unsigned int, long);	// 0x0e0
	virtual EShlMode GetShlMode() const { return (EShlMode)2; }	// 0x0e4
	virtual void GetMinWindowSize(long &, long &) const;	// 0x0e8
	virtual void GetMaxWindowSize(long &, long &) const;	// 0x0ec
	virtual void AdjustMaximizedOrigin(long &, long &, long, long) const;	// 0x0f0
	virtual void GetMinWindowSizeAbsolute(long &width, long &height) const	// 0x0f4
	{
		width = 560;
		height = 440;
	}
	virtual void GoToArea() { RealGoToArea(); }	// 0x0f8
	virtual void ExitArea() { RealExitArea(); }	// 0x0fc
	virtual void RealGoToArea();	// 0x100
	virtual void RealExitArea();	// 0x104
	virtual void HidePetz();	// 0x108
	virtual void MovePetz();	// 0x10c
	virtual void InitTempAlpo() { }	// 0x110
	virtual void KillTempAlpo() { }	// 0x114
	virtual HBITMAP__ *LoadAreaIcon(const char *) const;	// 0x118
	virtual int HandleWindozMessage(HWND, unsigned int, unsigned int, long, long &) { return 0; }	// 0x11c
	// guessed names: RealGoToArea compares two such calls for each side, and the order of the places is that of these
	int GetMinWidth() const
	{
		long width = INT_MAX, height = INT_MAX;
		GetMinWindowSize(width, height);
		int result = width; return result;
	}
	int GetMinHeight() const
	{
		long width = INT_MAX, height = INT_MAX;
		GetMinWindowSize(width, height);
		int result = height; return result;
	}
	int GetMinWidthAbsolute() const
	{
		long width = INT_MAX, height = INT_MAX;
		GetMinWindowSizeAbsolute(width, height);
		int result = width; return result;
	}
	int GetMinHeightAbsolute() const
	{
		long width = INT_MAX, height = INT_MAX;
		GetMinWindowSizeAbsolute(width, height);
		int result = height; return result;
	}
	Area();
	virtual ~Area();
	virtual void RunUpdate();
	void AddLedge(Ledge *);
	void RemoveLedge(Ledge *);
	int YProjectionToGround(int, int) const;
	int ZProjectionToGround(int, int) const;
	virtual void RemAlpoExtraCode(AlpoSprite &);
	static pfvector<XTSmartPtr<AlpoSprite *>, const char *> s_PetzList;
	static pfvector<XTSmartPtr<AlpoSprite *>, const char *> s_IconList;
	static bool s_WMWinPosNoUpdate;

	mystring m_021c;	// 0x021c
	LoadInfo m_loadInfo;	// 0x0220
	pfvector<Ledge *, const char *> m_ledges;	// 0x0650
	pfvector<XRegion, const char *> m_065c;	// 0x065c
	int m_loveMood;	// 0x0668
	int m_066c;	// 0x066c
	int m_0670;	// 0x0670
	pfvector_safe<Sprite_Lair *> m_lairs;	// 0x0674
	bool m_0680;	// 0x0680  ?
};

// guessed name: the scene that a sprite lies in, if it lies in one. That it is a function in place is proven by
// Sprite_Ball::RunUpdate, where the host is loaded through a pointer to the sprite.
inline Area *GetHostArea(const AlpoSprite &sprite)
{
	return sprite.m_host ? dynamic_cast<Area *>((Host *)sprite.m_host) : 0;
}

#endif
