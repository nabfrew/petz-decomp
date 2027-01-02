// Which sprites are meant when a host is asked for some.
// Names of the classes and functions true (Append of MaxiMatch guessed), of fields and enum values guessed.
#ifndef MATCH_H
#define MATCH_H

#include "PfVector.h"
#include "XDLink.h"

class AlpoSprite;
enum EAdj;

// of a ManyMatch: how many of its tests have to be true; of the others only eMatchNone means something
enum EMatch { eMatchAll = 0, eMatchAny = 1, eMatchNone = 2 };
enum ETest { eTestEqual = 0, eTestAtLeast = 1, eTestAtMost = 2, eTestNotEqual = 3, eTestNear = 4, eTestAbout = 5 };

class Match : public XSmartObject {
public:
	virtual AlpoSprite *ScreenAlpo(AlpoSprite *) const;	// 0x00c
	// The classes made of this set m_match once more; proven for ManyMatch, MaxiMatch and ToyzMatch.
	Match(EMatch match) { m_match = match; }
	virtual Match *Clone() const { return new Match(*this); }	// 0x010
	virtual bool Test(AlpoSprite *, int) const { return true; }	// 0x014
	int ScreenList(pfvector<AlpoSprite *, const char *> &, bool) const;
	int ScreenList(pfvector<XTSmartPtr<AlpoSprite *>, const char *> &, bool) const;
	int ScreenList(const pfvector<AlpoSprite *, const char *> &, pfvector<AlpoSprite *, const char *> &, bool) const;
	int ScreenList(const pfvector<AlpoSprite *, const char *> &, pfvector<XTSmartPtr<AlpoSprite *>, const char *> &, bool) const;
	int ScreenList(const pfvector<XTSmartPtr<AlpoSprite *>, const char *> &, pfvector<AlpoSprite *, const char *> &, bool) const;
	int ScreenList(const pfvector<XTSmartPtr<AlpoSprite *>, const char *> &, pfvector<XTSmartPtr<AlpoSprite *>, const char *> &, bool) const;
	int CountMatch(const pfvector<AlpoSprite *, const char *> &) const;
	int CountMatch(const pfvector<XTSmartPtr<AlpoSprite *>, const char *> &) const;

	// Guessed name and form. With this setter in ChrzMatch and DoorMatch the calls to ~XDLink match.
	void SetMatch(EMatch match) { m_match = match; }
	EMatch m_match;	// 0x000c
};

// several tests
class ManyMatch : public Match {
public:
	ManyMatch(EMatch match = eMatchAll) : Match(match) { m_match = match; }
	virtual AlpoSprite *ScreenAlpo(AlpoSprite *) const;
	virtual Match *Clone() const { return new ManyMatch(*this); }
	virtual bool Test(AlpoSprite *, int) const { return true; }
	virtual int GetTestSize() const { return 1; }	// 0x018
};

// several others
class MaxiMatch : public ManyMatch {
public:
	MaxiMatch(EMatch match = eMatchAll) : ManyMatch(match) { m_match = match; }
	virtual Match *Clone() const;
	virtual bool Test(AlpoSprite *sprite, int i) const { return m_matches[i]->ScreenAlpo(sprite) ? true : false; }
	virtual int GetTestSize() const { return m_matches.m_size; }
	virtual ~MaxiMatch()
	{
		m_matches.DeletePointers();
		m_matches.SetNull();
	}
	void Append(const Match &match) { m_matches.Append(match.Clone()); }

	pfvector<Match *, const char *> m_matches;	// 0x10
};

// by what AlpoSprite::GetAdjValue says
class AdjMatch : public ManyMatch {
public:
	AdjMatch(EMatch match) { m_match = match; }
	// with one test; that there is one is supported by GoalCatNap::Execute, which has such a temporary in a condition
	AdjMatch(EAdj adj, ETest test, int value, EMatch match = eMatchAll) : ManyMatch(match)
	{
		m_match = match;
		Append(adj, test, value);
	}
	void Append(EAdj adj, ETest test, int value)
	{
		m_adjs.Append(adj);
		m_tests.Append(test);
		m_values.Append(value);
	}
	virtual Match *Clone() const { return new AdjMatch(*this); }
	virtual bool Test(AlpoSprite *, int) const;
	virtual int GetTestSize() const { return m_adjs.m_size; }

	pfvector<EAdj, const char *> m_adjs;	// 0x10
	pfvector<ETest, const char *> m_tests;	// 0x1c
	pfvector<int, const char *> m_values;	// 0x28
};

// by the number that the game gave when it was loaded; only its Test is in the program, the bases are guessed
class GUIDMatch : public ManyMatch {
public:
	virtual bool Test(AlpoSprite *, int) const;

	short *m_ids;		// 0x10
};

// one pet: by its number among the adopted ones
class LiveMatch : public Match {
public:
	LiveMatch(EMatch match, int index) : Match(match), m_index(index) {}	// guessed
	virtual Match *Clone() const { return new LiveMatch(*this); }
	virtual bool Test(AlpoSprite *, int) const;

	int m_index;		// 0x10
};

#endif
