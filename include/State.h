// What a pet is doing at the moment: one class per state. Names of classes and functions true, of fields guessed.
#ifndef STATE_H
#define STATE_H

#include "xdownload.h"

class CharacterSprite;

class State : public XDownloadBase {
public:
	State();
	State(short number, unsigned long pack);
	State(const State &other);
	virtual ~State() {}
	virtual void Execute(CharacterSprite &sprite, bool isNew, bool isLeaving);
	virtual State *Clone() const { return new State(*this); }
	bool operator==(const State &other) const { return m_number == other.m_number && m_pack == other.m_pack; }
	short GetNumber() const { return m_number; }			// guessed name
	void SetRegistryIndex(int index) { m_registryIndex = index; }	// guessed name

private:
	int m_registryIndex;		// 0x08
	unsigned long m_pack;		// 0x0c  'DEF ': comes with the game
	short m_number;			// 0x10
};

// The declaration that all states have in common.
#define STATE(NAME)								\
	class NAME : public State {						\
	public:									\
		NAME();								\
		NAME(const NAME &other);					\
		virtual ~NAME() {}						\
		virtual void Execute(CharacterSprite &, bool, bool);		\
		virtual State *Clone() const { return new NAME(*this); }	\
	}

#endif
