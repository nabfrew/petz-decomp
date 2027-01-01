// The king of the sprites: what is in the scene, in which order, and which scene it is.
// Names of functions and types true, of fields guessed; m_xxxx: its place, use not known.
#ifndef OBERON_H
#define OBERON_H

#include "PetSprite.h"
#include "Area.h"

class Area;
struct HBITMAP__;

class Oberon {
public:
	virtual ~Oberon();	// 0x000
	virtual void KillOberon();	// 0x004
	Oberon();
	void InitOberon();
	Area &AddArea(Area &);
	Area &RemArea(Area &);
	Area &RemArea(const char *);
	bool RunTransitions();
	void SetZOrdinals();
	void Run();
	AlpoSprite &AddAlpo(AlpoSprite &);
	AlpoSprite &RemAlpo(AlpoSprite &);
	AlpoSprite &MoveAlpoToHere(AlpoSprite &, int) const;
	AlpoSprite &MoveAlpoToHost(AlpoSprite &, Host &, int) const;
	// guessed name: shown by Area::RunUpdate and RealExitArea, which load the sprite before they look for the scene
	AlpoSprite &MoveAlpoToCrib(AlpoSprite &sprite) const { return MoveAlpoToHost(sprite, *GetArea("Crib"), -1); }
	void MoveCase();
	void FixShouldIBeDeleted();
	void FixUglyAlpoUserGrab();
	void FixSpritesOffscreen();
	int HandleWindozMessage(HWND, unsigned int, unsigned int, long, long &);
	HBITMAP__ *LoadAreaIcon(const char *) const;
	void LoadArea();
	Area *SetHere(const char *);
	void PickArea(XTPoint<int>);
	Area *NewArea(const char *);
	Area *GetArea(const char *) const;
	Host &SeeHost(Host &) const;
	// guessed name; it stands in place where it is used
	PetSprite *FindPet(short id) const
	{
		for (int i = 0; i < m_sprites.m_size; i++)
			if (m_sprites.m_data[i]->GetID() == id)
				return (PetSprite *)m_sprites.m_data[i];
		return 0;
	}

	// guessed name: shown by the call of GetArea in HandleWindozMessage
	bool IsHere(const char *name) const { return m_0004 == GetArea(name); }
	XTSmartPtr<Area *> m_0004;	// 0x0004
	XTSmartPtr<Area *> m_0014;	// 0x0014
	XTSmartPtr<Area *> m_0024;	// 0x0024
	pfvector_safe<XTSmartPtr<Area *> > m_0034;	// 0x0034
	pfvector_safe<Area *> m_0040;	// 0x0040
	pfvector_unsafe<AlpoSprite *> m_sprites;	// 0x004c
	pfvector_unsafe<AlpoSprite *> m_0058;	// 0x0058
};

extern Oberon g_Oberon;

// The sprites of the scene. True name, proven by the exe, which has two copies of this form, in the objects 86 and 94.
template <class T> inline int GetAlpoList(pfvector<T, const char *> &list, const Match &match, int flags)
{
	const Match &m = match;	// that one local variable stands here is shown by three callers (86, 124), which one is guessed
	return RealGetAlpoList(*g_Oberon.m_0004, list, m, flags, T());
}

template <class T> inline int GetAlpoList(pfvector<T, const char *> &list, int flags)
{
	return RealGetAlpoList(*g_Oberon.m_0004, list, Match(eMatchAll), flags, T());
}

void PushEventToAllPetz(EventName, AlpoSprite *, AlpoSprite *, AlpoSprite *);

#endif
