// What a pet feels for somebody, and how much. Names of the class and its functions true, of fields guessed.
#ifndef EMOTIONTOKEN_H
#define EMOTIONTOKEN_H

#include "InteractionToken.h"

class EmotionToken : public InteractionToken {
public:
	EmotionToken();
	EmotionToken(int emotion, int amount, XTSmartPtr<AlpoSprite *> first, XTSmartPtr<AlpoSprite *> second);
	EmotionToken(const EmotionToken &);
	virtual ~EmotionToken() { }
	virtual void Initialize();
	EmotionToken &operator=(const EmotionToken &);

	int m_28;	// 0x0028
	int m_amount;	// 0x002c
};

#endif
