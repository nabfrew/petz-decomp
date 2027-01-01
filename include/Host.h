// What toys can lie in: the case, the shelf, a scene, a pet.
// Names of functions and types true, of fields guessed; m_xxxx: its place, use not known.
#ifndef HOST_H
#define HOST_H

#include "PfVector.h"
#include "XPoint.h"
#include "XDLink.h"
#include "Match.h"
#include "DlgGlobals.h"

class ToySprite;
enum EOpen;
enum ERunMode;

class Host : public virtual XSmartObject {
public:
	virtual void RunClicks();	// 0x000
	virtual void RunAlways();	// 0x004
	virtual void RunUpdate();	// 0x008
	virtual void LoadToyz();	// 0x00c
	virtual void SaveToyz(bool);	// 0x010
	virtual bool MoveAlpoInside(AlpoSprite &, AlpoSprite *);	// 0x014
	virtual void InitFillOnce();	// 0x018
	virtual void RealFillOnce(ERunMode, bool) { }	// 0x01c
	virtual ToySprite *InitFillToyz(const char *, int, int);	// 0x024
	virtual ToySprite *InitFillToyz(const char *, int, const XTPoint<int> &);	// 0x020
	virtual void AddAlpoExtraCode(AlpoSprite &) { }	// 0x028
	virtual void RemAlpoExtraCode(AlpoSprite &) { }	// 0x02c
	// guessed: the same lines stand in four toys, each time with the address of the Host part
	void SetOpen(EOpen open)
	{
		HWND window = g_DlgGlobals->m_24;
		if (window && m_open != open)
			PostMessageA(window, 0x85d, 0x84a50000, 0);
		m_open = open;
	}
	int GetHostSize(int flags) const { return GetHostSize(Match(eMatchAll), flags); }
	// guessed: nothing of it is left but that Match::Match is called in FixZOrder, as happens only inside of an
	// inline function
	int GetHostList(pfvector<AlpoSprite *, const char *> &list, int flags) const { return GetHostList(list, Match(eMatchAll), flags); }
	int GetHostList(pfvector<XTSmartPtr<AlpoSprite *>, const char *> &list, int flags) const { return GetWholeHostList(list, flags); }
	// guessed, with the one above: that there are two is shown by the calls in Oberon::SeeHost
	int GetWholeHostList(pfvector<XTSmartPtr<AlpoSprite *>, const char *> &list, int flags) const { return GetHostList(list, Match(eMatchAll), flags); }
	Host();
	virtual ~Host();
	void InitHost(EOpen, bool, int);
	int GetHostList(pfvector<AlpoSprite *, const char *> &, const Match &, int) const;
	int GetHostList(pfvector<XTSmartPtr<AlpoSprite *>, const char *> &, const Match &, int) const;
	int GetHostSize(const Match &, int) const;
	const char *GetHostTabs();
	bool GetSpotOkay(int) const;
	void FixZOrder(bool);
	AlpoSprite &AddAlpo(AlpoSprite &, int);
	AlpoSprite &RemAlpo(AlpoSprite &);
	void FixZFixes(int, pfvector_unsafe<AlpoSprite *> &);
	static int s_HostNest;

	const char *GetHostName() const { return m_name; }
	bool m_0008;	// 0x0008
	char m_name[0x100];	// 0x0009
	bool m_0109;	// 0x0109
	bool m_010a;	// 0x010a
	EOpen m_open;	// 0x010c
	pfvector<AlpoSprite *, const char *> m_sprites;	// 0x0110
	char m_tabs[0x100];	// 0x011c
};

// The sprites of a host that a test lets through, added to a list of a kind that the caller knows them to be.
template <class T> int RealGetAlpoList(const Host &host, pfvector<T, const char *> &list, const Match &match, int flags, AlpoSprite *)
{
	pfvector<AlpoSprite *, const char *> all;
	if (flags & 0x10) {
		flags ^= 0x10;
		list.SetNull();
	}
	int before = list.GetSize();
	host.GetHostList(all, match, flags);
	if (all.GetSize()) {
		int size = max(list.GetSize() * 2, all.GetSize() + list.GetSize());
		if (size > list.m_allocated)
			list.SetSize(size);
		for (int i = 0; i < all.GetSize(); i++) {
			T sprite = (T)all[i];
			list.Append(sprite);
		}
	}
	return list.GetSize() - before;
}

// The same for a list whose entries are told when a sprite goes; the last argument only chooses between the two.
template <class T, class U> int RealGetAlpoList(const Host &host, pfvector<T, const char *> &list, const Match &match, int flags, const XTSmartPtr<U> &)
{
	pfvector<AlpoSprite *, const char *> all;
	if (flags & 0x10) {
		flags ^= 0x10;
		list.SetNull();
	}
	int before = list.GetSize();
	host.GetHostList(all, match, flags);
	if (all.GetSize()) {
		int size = max(list.GetSize() * 2, all.GetSize() + list.GetSize());
		if (size > list.m_allocated)
			list.SetSize(size);
		for (int i = 0; i < all.GetSize(); i++) {
			T sprite = (U)all[i];
			list.AppendAllocate() = sprite;
		}
	}
	return list.GetSize() - before;
}

// guessed: no trace but that RealGetAlpoList is never put in place, as happens only inside of an inline function
template <class T> inline int GetAlpoList(const Host &host, pfvector<T, const char *> &list, const Match &match, int flags)
{
	return RealGetAlpoList(host, list, match, flags, T());
}

#endif
