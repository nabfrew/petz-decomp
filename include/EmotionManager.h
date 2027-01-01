// What a pet feels. Names of the class and its functions true, fields guessed.
#ifndef EMOTIONMANAGER_H
#define EMOTIONMANAGER_H

#include "PfVector.h"

class AlpoSprite;
class CharacterSprite;
class EmotionToken;

class EmotionManager {
public:
	virtual ~EmotionManager();
	virtual void InitEmotions(CharacterSprite *);	// 0x004
	virtual void UpdateEmotions();	// 0x008
	virtual void ClearEmotion(int);	// 0x00c
	virtual void CopyEmotion(int, int);	// 0x010
	virtual void AddEmotion(const EmotionToken &);	// 0x014
	virtual void DeleteEmotion(int);	// 0x018
	virtual int GetEmotionValueTowardsSprite(int, AlpoSprite *);	// 0x01c
	virtual void PrintOutEmotions();	// 0x020
	virtual void DeleteAllEmotionsWithSprite(AlpoSprite *);	// 0x024
	EmotionManager();

	pfvector<EmotionToken, const char *> m_emotions;	// 0x04
	int m_10;			// 0x10
	CharacterSprite *m_pet;		// 0x14
};

#endif
