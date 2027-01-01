// A scene out of a library of its own.
// Names of functions and types true, of fields guessed; m_xxxx: its place, use not known. The name of the
// file is guessed.
#ifndef AREA_DOWNLOAD_H
#define AREA_DOWNLOAD_H

#include "Area.h"
#include "BannerAble.h"
#include "DxSound.h"

#include "SurfaceMap.h"

class DownloadArea : public Area, public XSound, public BannerAble {
public:
	virtual bool GetIsNeeded() const { return (m_loadInfo.m_flags & 4) != 0; }
	virtual bool GetIsTravelEnv() const { return (m_loadInfo.m_flags & 0x40) != 0; }	// 0x120
	virtual ESurface GetSurfaceAt(const XTPoint<int> &place) const { return (ESurface)m_surfaces->GetSurfaceAt(place); }
	virtual int GetHorizonAt(const XTPoint<int> &place) const { return m_surfaces->GetHorizonAt(place); }
	virtual int GetLowestHorizonAt(int from, int to) const { return m_surfaces->GetLowestHorizonAt(from, to); }
	virtual int GetTheWallAt(const XTPoint<int> &place) const { return m_surfaces->GetTheWallAt(place); }
	virtual double GetBounceyAt(const XTPoint<int> &place, double speed) const { return m_surfaces->GetBounceyAt(place, speed); }
	virtual int GetSmoothHorizonAt(const XTPoint<int> &) const { return m_surfaces->GetSmoothHorizon(); }
	virtual const XLibraryList *GetAreaLibraryList() const { return m_libraries; }
	virtual void InitArea() { }
	virtual void SetHostCharacterInfo(PetSprite *) { }
	virtual const XLibraryList *GetLibraryListForBanner() const { return m_libraries; }
	virtual bool GetHoleTypeName(const XTPoint<int> &, char *) const;	// 0x124
	virtual DxSHandle PlaySoundIndex(int, bool, int, int, int) const;	// 0x128
	virtual DxSHandle PlaySoundIndexMaybe(int, bool, int, int, int) const;	// 0x12c
	virtual PetSprite *CreateHostCharacter(char *, short, char *, char *, char *, bool, short, char *, char *, char *, bool);	// 0x130
	DownloadArea();
	virtual ~DownloadArea();
	virtual void SeeAllSurfaces();
	virtual void RealInitArea();
	virtual void DoInitDownload(const LoadInfo &, XLibraryList *);
	virtual void LoadBackground();
	virtual ESurfaceAdj GetSurfaceAdjAt(const XTPoint<int> &) const;
	virtual void PlayFootstep(const XTPoint<int> &, bool, EFoot, bool) const;
	virtual Sprite_Hole *MakeHoleHere(const XTPoint<int> &) const;
	virtual Sprite_Dirt *MakeDirtHere(const XTPoint<int> &) const;
	virtual HBITMAP__ *LoadAreaIcon(const char *) const;
	virtual char *LoadAreaAboutText(const char *, char *, int) const;
	virtual int HandleWindozMessage(HWND, unsigned int, unsigned int, long, long &);
	virtual void MoveMyWindow(bool);
	virtual void ShowMyWindow() const;
	virtual void AdjustNormalOrigin() const;
	virtual void RealExitArea();
	static AreaLocationData s_AreaLoc;

	char m_background[MAX_PATH];	// 0x07c4  the picture behind it
	SurfaceMap *m_surfaces;	// 0x08c8
	int m_surfaceKinds[16];	// 0x08cc  index: what SurfaceMap says is at a place
};

// The short scene between two others.
class TransitionArea : public DownloadArea {
public:
	TransitionArea();
	virtual void LoadToyz() { }
	virtual void SaveToyz(bool) { }
	virtual bool GetPetzMenuEnabled() const { return false; }
	virtual ~TransitionArea();
	virtual void RealInitArea();
	virtual void RunUpdate();
	virtual void RealGoToArea();
	virtual void RealExitArea();

	bool m_isFirst;		// 0x090c  the next one is the first since the start
	int m_rounds;		// 0x0910  how long it is there already
	int m_firstTime;	// 0x0914  how long it stays the first time
	int m_time;		// 0x0918  and later
	int m_end;		// 0x091c  one of the two
};

#endif
