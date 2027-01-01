// Everything in a scene that can be taken into the hand, and what is like it.
// Names of functions and types true, of fields guessed; m_xxxx: its place, use not known.
#ifndef ALPOSPRITE_H
#define ALPOSPRITE_H

#include "ScriptSprite.h"
#include "Host.h"
#include "BannerAble.h"
#include "LoadInfo.h"
#include "Ledge.h"

class PetSprite;
class StochasticsManager;
enum CursorType;
enum E3DToyAttach;
enum EAdj;
enum ECleanUpOrder;
enum EDrop;
enum EFlavor;
enum EFoleySound;
enum EType;
enum WordConceptIndex;

class AlpoSprite : public ScriptSprite, public Host, public BannerAble {
public:
	virtual bool GetIsAlpo() const { return true; }
	virtual bool GetIsDependent() const { return false; }	// 0x138
	virtual bool GetIsBehindPetDoor() const { return false; }	// 0x13c
	virtual bool GetBaskable() const { return m_baskable; }	// 0x140
	virtual bool GetCaseable() const { return m_caseable; }	// 0x144
	virtual bool SetCaseable(bool b) { return m_caseable = b; }	// 0x148
	virtual bool GetHoleable() const { return m_holeable; }	// 0x14c
	virtual bool GetPCanable() const { return m_pCanable; }	// 0x150
	virtual bool GetPresable() const { return m_presable; }	// 0x154
	virtual bool GetSBoxable() const { return m_sBoxable; }	// 0x158
	virtual bool GetTBoxable() const { return m_tBoxable; }	// 0x15c
	virtual bool GetClipable() const { return m_clipable; }	// 0x160
	virtual bool SetClipable(bool b) { return m_clipable = b; }	// 0x164
	virtual bool GetPhotable() const { return m_photable; }	// 0x168
	virtual bool SetPhotable(bool b) { return m_photable = b; }	// 0x16c
	virtual bool GetPhysical() const { return m_physical; }	// 0x170
	virtual bool SetPhysical(bool b) { return m_physical = b; }	// 0x174
	virtual bool GetSaveable() const { return m_saveable; }	// 0x178
	virtual bool SetSaveable(bool b) { return m_saveable = b; }	// 0x17c
	virtual CursorType GetGrabCurs() const { return m_grabCurs; }	// 0x180
	virtual CursorType SetGrabCurs(CursorType type) { return m_grabCurs = type; }	// 0x184
	virtual short GetClassID() const = 0;	// 0x188
	virtual int GetAdjValue(EAdj adj) const { return m_adj[adj]; }	// 0x18c
	virtual int SetAdjValue(EAdj adj, int value) { return m_adj[adj] = value; }	// 0x190
	virtual WordConceptIndex const GetWordConceptIndex() const { return m_wordConceptIndex; }	// 0x194
	virtual void RunClicksClicked();	// 0x198
	virtual void RunClicksGrabbed(const char *);	// 0x19c
	virtual void RunClicksDropped(const char *, const char *);	// 0x1a0
	virtual void RunUpdateGrabbed();	// 0x1a4
	virtual EDrop GetDropTest(const AlpoSprite &) const;	// 0x1a8
	virtual bool GetMoreRoom() const { return false; }	// 0x1ac
	virtual void FixRects(bool) { }	// 0x1b0
	virtual void FixSound() { }	// 0x1b4
	virtual bool GetIsBefore(const XSprite &, bool) const;	// 0x1b8
	virtual bool GetIsBehind(const XSprite &, bool) const;	// 0x1bc
	virtual bool GetIsInside(const AlpoSprite &) const;	// 0x1c0
	virtual bool GetIsInHere() const;	// 0x1c4
	virtual ECleanUpOrder GetCleanUpOrder() const { return m_cleanUpOrder; }	// 0x1c8
	virtual ECleanUpOrder SetCleanUpOrder(ECleanUpOrder order) { return m_cleanUpOrder = order; }	// 0x1cc
	virtual void PutStuffInShelf() { }	// 0x1d0
	virtual bool GetGrabbed() const { return GetGrabbing() && !m_grabbingOld; }	// 0x1d4
	virtual bool GetDropped() const { return !GetGrabbing() && m_grabbingOld; }	// 0x1d8
	virtual bool GetBounced() const { return m_bounced; }	// 0x1dc
	virtual bool SetBounced(bool b) { return m_bounced = b; }	// 0x1e0
	virtual bool GetFalling() const { return m_falling; }	// 0x1e4
	virtual bool GetActive() const { return false; }	// 0x1e8
	virtual void FixLedgeMove(const Ledge &) { }	// 0x1ec
	virtual bool PatchDownloadedScripts(PetSprite *, const char *, bool) { return false; }	// 0x1f0
	virtual const XTRect<int, long> &SetDirty(const XTRect<int, long> &rect, bool dirty)
	{
		if (GetHostSprite())
			return GetHostSprite()->SetDirty(rect, dirty);
		return XSprite::SetDirty(rect, dirty);
	}
	virtual const XRegion &SetDirty(const XRegion &region, bool dirty)
	{
		if (GetHostSprite())
			return GetHostSprite()->SetDirty(region, dirty);
		return XSprite::SetDirty(region, dirty);
	}
	virtual const XLibraryList *GetLibraryListForBanner() const { return m_libraries; }
	virtual void SpurtFromShelf(int, int);	// 0x1f4
	virtual void InitAlpoSprite(const LoadInfo &, EType);	// 0x1f8
	virtual void UpdateFilmstripAndRect();	// 0x1fc
	virtual void AddInHostExtraCode(Host &);	// 0x200
	virtual void RemInHostExtraCode(Host &, const char *, const char *);	// 0x204
	virtual XTPoint<int> GetHoldMagic() const
	{
		XTPoint<int> p = { 128, 90 };
		return p;
	}
	virtual void ClipToPlaypen();	// 0x20c
	virtual void AddExtras() { }	// 0x210
	virtual bool GetContainsPet() const;	// 0x214
	virtual bool GetGrabable() const { return m_grabable; }	// 0x218
	virtual bool SetGrabable(bool b) { return m_grabable = b; }	// 0x21c
	virtual AlpoSprite *GetGrabbing() const { return m_grabbing; }	// 0x220
	virtual AlpoSprite *SetGrabbing(AlpoSprite *, AlpoSprite *);	// 0x224
	virtual void AttachedToGrabbing();	// 0x228
	virtual const XTRect<int, long> &GetGrabRect() const { return m_grabRect.IsNull() ? GetDrawRect() : m_grabRect; }	// 0x22c
	virtual const XTRect<int, long> &SetGrabRect(const XTRect<int, long> &rect) { return m_grabRect = rect; }	// 0x230
	virtual XTPoint<int> GetGrabPoint() const { return m_grabRect.GetCenter(); }	// 0x234
	virtual XTPoint<int> SetGrabPoint(XTPoint<int> &p)
	{
		m_grabRect.SetCenter(p);
		return p;
	}
	virtual bool GetMoved() const { return m_moved; }	// 0x23c
	virtual bool SetMoved(bool b) { return m_moved = b; }	// 0x240
	virtual bool IsBasketLike() { return false; }	// 0x244
	virtual bool CanBeBasketLike() { return false; }	// 0x248
	virtual XTPoint<int> GetInBasketPoint() { return c_ZeroPoint; }	// 0x24c
	virtual XTPoint<int> GetCenterLipPoint() { return c_ZeroPoint; }	// 0x250
	virtual int GetEatenSize() { return 0; }	// 0x254
	virtual bool Eat() { return false; }	// 0x258
	virtual XTPoint<int> GetEatOffset(int)
	{
		XTPoint<int> p = { 0, 0 };
		return p;
	}
	virtual int GetFullyEatenSize() { return 0; }	// 0x260
	virtual bool GetRooted() { return false; }	// 0x264
	virtual bool GetNonGrabbableFlyingSprite() { return false; }	// 0x268
	virtual bool GetLove() { return false; }	// 0x26c
	virtual bool IsThisAPet(XSprite *sprite) const { return sprite ? sprite->GetIsPetz() : false; }	// 0x270
	virtual bool IsThisAMouse(XSprite *sprite) const { return sprite ? sprite->GetIsMice() : false; }	// 0x274
	virtual void SetUsed(AlpoSprite *);	// 0x278
	virtual void SetMagicked(AlpoSprite *);	// 0x27c
	virtual double GetSpeed() { return m_speed; }	// 0x280
	virtual double SetSpeed(double speed) { return m_speed = speed; }	// 0x284
	virtual double GetAngle() { return m_angle; }	// 0x288
	virtual double SetAngle(double angle) { return m_angle = angle; }	// 0x28c
	virtual XTPoint<double> GetVelocity();	// 0x290
	virtual XTPoint<double> SetVelocity(XTPoint<int>);	// 0x29c
	virtual XTPoint<double> SetVelocity(XTPoint<double>);	// 0x298
	virtual XTPoint<double> SetVelocity(double, double);	// 0x294
	virtual XTPoint<double> AddVelocity(XTPoint<double>);	// 0x2a4
	virtual XTPoint<double> AddVelocity(double, double);	// 0x2a0
	virtual DxSHandle PlaySoundIndex(int, bool, int, int, int) const;	// 0x2a8
	virtual void PlayFoleySound(EFoleySound, EFlavor);	// 0x2ac
	virtual void PlaySurfaceContactSound();	// 0x2b0
	virtual void GetFreeBallToAttachTo(E3DToyAttach, int, int *, int *) { }	// 0x2b4
	virtual bool percentChance(int n) const { return (rand() >> 2) % 100 < n; }	// 0x2bc
	virtual bool percentChance(int, const char *) const;	// 0x2b8
	virtual void DoPhysics();	// 0x2c0
	virtual void DoDefaultPhysics(bool);	// 0x2c4
	virtual void Do2DPhysics();	// 0x2c8
	virtual void SmoothPolarOffset(double, double);	// 0x2cc
	virtual void MoveAwayFrameTo(int, XTRect<int, long> &, XTPoint<int> &) { }	// 0x2d0
	virtual void MoreAwayFrameTo(short, XTRect<int, long> &, XTPoint<int> &) { }	// 0x2d4
	virtual void DrawAwayFrameTo(XDrawPort *) { }	// 0x2d8
	AlpoSprite();
	virtual ~AlpoSprite();
	const char *GetInHostName() const;
	// guessed
	bool IsHost() const { return m_0008 && GetHostSize(0); }
	void SetZOrdinal(int i) { m_3b98 = i; }	// guessed name, shown by Oberon::SetZOrdinals (registers)
	virtual void DoInitDownload(const LoadInfo &, XLibraryList *);
	const LoadInfo &SetLoadInfo(const LoadInfo &);
	short FixSessionID();
	virtual void RunClicks();
	virtual void RunAlways();
	virtual void RunUpdate();
	const Ledge *SetLedge(Ledge *);
	virtual bool SetDirty(bool);
	virtual void AddAlpoExtraCode(AlpoSprite &);
	virtual void RemAlpoExtraCode(AlpoSprite &);
	virtual const XTRect<int, long> &SetDrawRect(const XTRect<int, long> &);
	virtual XTPoint<int> SetDrawPoint(XTPoint<int>);
	virtual XTPoint<int> GetHoldPoint() const;
	virtual XTPoint<int> SetHoldPoint(XTPoint<int>);
	virtual bool SetShouldIBeDeleted(bool);
	int GetAddH();
	void SetGrabbingOldNull();
	bool IsLevitatingOverCase(const XTRect<int, long> &) const;
	virtual void Draw(XTRect<int, long> *, XTRect<int, long> *, XDrawPort *, EStackDraw);
	bool WasClicked();
	static XSound s_Sound;
	static XTSmartPtr<AlpoSprite *> s_UserGrab;
	static XTSmartPtr<AlpoSprite *> s_UserStop;
	static bool s_SoundInit;
	// guessed: the sprite that this one lies in, if it is one
	short GetID() const { return m_loadInfo.m_id; }	// guessed name; that it is a call is proven by GetNewSessionID
	AlpoSprite *GetHostSprite() const { return m_host ? dynamic_cast<AlpoSprite *>((Host *)m_host) : 0; }
	// guessed name: puts this one in front of or behind the other one in depth
	void SetDepth(AlpoSprite *other, int order)
	{
		m_3b80 = other;
		m_3b90 = other ? order : -1;
	}

	bool m_baskable;	// 0x365c
	bool m_caseable;	// 0x365d
	bool m_holeable;	// 0x365e
	bool m_pCanable;	// 0x365f
	bool m_presable;	// 0x3660
	bool m_sBoxable;	// 0x3661
	bool m_tBoxable;	// 0x3662
	bool m_3663;	// 0x3663
	bool m_3664;	// 0x3664
	bool m_clipable;	// 0x3665
	bool m_3666;	// 0x3666
	bool m_grabable;	// 0x3667
	bool m_photable;	// 0x3668
	bool m_physical;	// 0x3669
	bool m_saveable;	// 0x366a
	CursorType m_grabCurs;	// 0x366c
	int m_3670;	// 0x3670
	int m_3674;	// 0x3674
	Ledge *m_ledge;	// 0x3678
	Ledge *m_otherLedge;	// 0x367c
	XTRect<int, long> m_3680;	// 0x3680
	WordConceptIndex m_wordConceptIndex;	// 0x3690
	bool m_3694;	// 0x3694
	short m_classID;	// 0x3696
	LoadInfo m_loadInfo;	// 0x3698
	pfarray<int, 37> m_adj;	// 0x3ac8  index: EAdj
	XTSmartPtr<Host *> m_host;	// 0x3b5c
	bool m_isFullyInitialized;	// 0x3b6c
	int m_3b70;	// 0x3b70  added to the order in depth
	int m_3b74;	// 0x3b74
	int m_3b78;	// 0x3b78  ?
	bool m_3b7c;	// 0x3b7c
	XTSmartPtr<AlpoSprite *> m_3b80;	// 0x3b80  in front of or behind this one
	int m_3b90;	// 0x3b90
	bool m_3b94;	// 0x3b94
	int m_3b98;	// 0x3b98
	ECleanUpOrder m_cleanUpOrder;	// 0x3b9c
	bool m_bounced;	// 0x3ba0
	bool m_3ba1;	// 0x3ba1
	bool m_falling;	// 0x3ba2
	pfvector_unsafe<XTRect<int, long> > m_3ba4;	// 0x3ba4
	bool m_3bb0;	// 0x3bb0
	XTRect<int, long> m_grabRect;	// 0x3bb4
	bool m_3bc4;	// 0x3bc4
	XTPoint<int> m_3bc8;	// 0x3bc8
	bool m_moved;	// 0x3bd0
	double m_speed;	// 0x3bd8
	double m_angle;	// 0x3be0
	XTPoint<double> m_3be8;	// 0x3be8  the part of a pixel that was not walked yet
	double m_3bf8;	// 0x3bf8
	double m_3c00;	// 0x3c00
	XTRect<int, long> m_3c08;	// 0x3c08  where it is over the floor, apart from its height
	int m_3c18;	// 0x3c18
	bool m_3c1c;	// 0x3c1c
	pfvector_unsafe<XTRect<int, long> > m_3c20;	// 0x3c20
	Filmstrip *m_filmstrip;	// 0x3c2c
	StochasticsManager *m_3c30;	// 0x3c30
	XTSmartPtr<AlpoSprite *> m_grabbing;	// 0x3c34
	XTSmartPtr<AlpoSprite *> m_grabbingOld;	// 0x3c44
	XTSmartPtr<AlpoSprite *> m_3c54;	// 0x3c54
	char m_3c64[0x4];	// 0x3c64  not known
};

#endif
