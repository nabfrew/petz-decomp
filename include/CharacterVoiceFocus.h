// Which pet the player is talking to, for ten seconds. Names of the class and its functions true, of fields guessed.
#ifndef CHARACTERVOICEFOCUS_H
#define CHARACTERVOICEFOCUS_H

#include "CharacterSprite.h"

class CharacterVoiceFocus {
public:
	CharacterVoiceFocus();
	CharacterVoiceFocus(const CharacterVoiceFocus &);
	virtual ~CharacterVoiceFocus() { }
	CharacterVoiceFocus &operator=(const CharacterVoiceFocus &);
	bool operator==(const CharacterVoiceFocus &) const;
	void Clear();
	void Update();

	XTSmartPtr<CharacterSprite *> m_sprite;	// 0x04
	int m_frame;				// 0x14  when it was spoken to
};

extern CharacterVoiceFocus g_CharacterVoiceFocus;

#endif
