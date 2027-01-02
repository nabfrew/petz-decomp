// What a pet has in mind, and how it stands with others.
// Names of functions and types true, of fields guessed; m_xxxx: its place, use not known.
#ifndef PETZINTERNALS_H
#define PETZINTERNALS_H

#include "PfVector.h"
#include "InteractionToken.h"
#include "XPoint.h"
#include "XTimestamp.h"
#include "Sprite_Util.h"

enum UAction;

// Guessed name: when a sprite was last noticed.
struct NoticedSprite {
	short m_id;	// 0x0  0: free
	int m_frame;	// 0x4
};

class SocialAwareness {
public:
	SocialAwareness &Init();
	SocialAwareness() { Init(); }

	int m_0000;	// 0x0000  how far it sees pets
	int m_0004;	// 0x0004  how far it turns to them, and sees toys
	int m_0008;	// 0x0008
	int m_000c;	// 0x000c  frames before it notices the same one again
	int m_0010;	// 0x0010  frames that it looks at it
	pfarray<NoticedSprite, 300> m_noticed;	// 0x0014
	int m_0974;	// 0x0974  when the user last picked up m_0978
	XTSmartPtr<AlpoSprite *> m_0978;	// 0x0978  what the user has in the hand
	XTSmartPtr<AlpoSprite *> m_0988;	// 0x0988  what this pet looks at meanwhile
	XTSmartPtr<AlpoSprite *> m_0998;	// 0x0998  what it looked at before
};

class PetzInternals {
public:
	PetzInternals &Init();

	// Guessed, only likely: Init matches with these three and with no fewer. PetSprite() sets the pack directly.
	void SetPack(unsigned long pack) { m_pack = m_0af4 = pack; }
	void SetDependentID(short id) { m_dependentID = id; }
	void SetMotherID(short id) { m_0afe = id; }

	PetzInternals()
	{
		m_event = EventToken(-1, g_EmptySprite, g_EmptySprite);
		Init();
	}

	int m_0000;	// 0x0000
	int m_0004;	// 0x0004
	bool m_isBehindPetDoor;	// 0x0008
	int m_000c;	// 0x000c
	bool m_isHostChar;	// 0x0010
	short m_0012;	// 0x0012
	int m_0014;	// 0x0014
	int m_0018;	// 0x0018
	int m_001c;	// 0x001c
	int m_0020;	// 0x0020
	int m_trickToDo;	// 0x0024
	int m_0028;	// 0x0028
	int m_002c;	// 0x002c
	bool m_0030;	// 0x0030
	bool m_0031;	// 0x0031
	int m_0034;	// 0x0034
	int m_0038;	// 0x0038
	int m_003c;	// 0x003c
	int m_0040;	// 0x0040
	int m_0044;	// 0x0044
	pfarray<long, 10> m_0048;	// 0x0048
	int m_0070;	// 0x0070
	UAction m_0074;	// 0x0074
	UAction m_0078;	// 0x0078
	int m_007c;	// 0x007c  while it is held: 0 awake, from 50 tired, 100 its eyes close (guessed)
	int GetHeldTiredness() const { return m_007c; }	// guessed name; that it is a call is supported by StateHeld and StateDropped
	int m_0080;	// 0x0080
	int m_0084;	// 0x0084
	int m_0088;	// 0x0088
	int m_008c;	// 0x008c
	int m_0090;	// 0x0090
	int m_0094;	// 0x0094
	int m_purring;	// 0x0098
	bool m_009c;	// 0x009c
	bool m_009d;	// 0x009d
	EventToken m_event;	// 0x00a0
	XTimestamp m_00c8;	// 0x00c8
	int m_00cc;	// 0x00cc
	bool m_00d0;	// 0x00d0
	bool m_00d1;	// 0x00d1
	XTSmartPtr<PetSprite *> m_carriedBy;	// 0x00d4
	XTSmartPtr<PetSprite *> m_carrying;	// 0x00e4
	XTSmartPtr<AlpoSprite *> m_00f4;	// 0x00f4
	XTSmartPtr<AlpoSprite *> m_0104;	// 0x0104
	XTSmartPtr<AlpoSprite *> m_0114;	// 0x0114
	XTSmartPtr<AlpoSprite *> m_0124;	// 0x0124
	SocialAwareness m_0134;	// 0x0134
	pfvector<XTSmartPtr<AlpoSprite *>, const char *> m_0adc;	// 0x0adc
	pfvector<XTSmartPtr<AlpoSprite *>, const char *> m_0ae8;	// 0x0ae8
	int m_0af4;	// 0x0af4
	unsigned long m_pack;	// 0x0af8  'DEF ': comes with the game
	short m_dependentID;	// 0x0afc
	short m_0afe;	// 0x0afe  the pet that is asked for help
	XTPoint<int> m_0b00;	// 0x0b00
};

#endif
