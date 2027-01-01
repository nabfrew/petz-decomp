// What a pet feels for whom. The name of the file is guessed, from the class.
#include "PetzCommon.h"
#include "Sprites.h"
#include "Affinity.h"
#include "PetSprite.h"
#include "EmotionToken.h"
#include "EmotionManager.h"
#include "SliderWindow.h"

// how many there is room for; guessed: that it has a name
static const int cMaxEmotions = 30;

EmotionToken::EmotionToken() : m_28(0), m_amount(0)
{
}

EmotionToken::EmotionToken(int emotion, int amount, XTSmartPtr<AlpoSprite *> first, XTSmartPtr<AlpoSprite *> second)
	: InteractionToken(emotion, first, second), m_28(0), m_amount(amount)
{
}

EmotionToken::EmotionToken(const EmotionToken &other) : InteractionToken(other), m_28(other.m_28), m_amount(other.m_amount)
{
}

void EmotionToken::Initialize()
{
	InteractionToken::Initialize();
	m_28 = 0;
	m_amount = 0;
}

EmotionToken &EmotionToken::operator=(const EmotionToken &other)
{
	InteractionToken::operator=(other);
	m_28 = other.m_28;
	m_amount = other.m_amount;
	return *this;
}

EmotionManager::EmotionManager() : m_emotions(cMaxEmotions)
{
	m_emotions.SetN(cMaxEmotions);
}

EmotionManager::~EmotionManager()
{
}

void EmotionManager::InitEmotions(CharacterSprite *pet)
{
	m_pet = pet;
	m_10 = 28;
	m_emotions.Clear();
	PrintOutEmotions();
}

void EmotionManager::UpdateEmotions()
{
	m_10--;
	if (m_10 > 0)
		return;
	m_10 = 14;
	for (int i = 0; i < cMaxEmotions; i++) {
		if (m_emotions[i].m_index == -1)
			break;
		if (m_emotions[i].m_amount <= 0)
			DeleteEmotion(i);
		else
			m_pet->DispatchEmotions(m_emotions[i]);
	}
	PrintOutEmotions();
}

void EmotionManager::ClearEmotion(int i)
{
	m_emotions[i].Initialize();
}

void EmotionManager::CopyEmotion(int from, int to)
{
	m_emotions[to] = m_emotions[from];
}

void EmotionManager::AddEmotion(const EmotionToken &emotion)
{
	if (!emotion.m_first || !emotion.m_second)
		return;
	int i;
	for (i = 0; i < cMaxEmotions; i++) {
		if (m_emotions[i].m_index == -1)
			break;
		if (m_emotions[i].m_index == emotion.m_index && m_emotions[i].m_first == emotion.m_first && m_emotions[i].m_second == emotion.m_second) {
			if (m_emotions[i].m_amount < emotion.m_amount)
				m_emotions[i].m_amount = emotion.m_amount;
			return;
		}
	}
	if (i == cMaxEmotions) {
		dprintf("## WARNING: Cannot add emotion %s, list is full!!", m_pet->GetEmotionStringName(emotion.m_index));
		return;
	}
	PetSprite &pet = dynamic_cast<PetSprite &>(*m_pet);
	if (pet.GetPetCurrentState1(&pet) == 48)
		return;
	m_emotions[i] = emotion;
	m_emotions[i].m_28 = 0;
	PrintOutEmotions();
}

void EmotionManager::DeleteEmotion(int i)
{
	for (int j = i; j < cMaxEmotions - 1; j++)
		CopyEmotion(j + 1, j);
	ClearEmotion(cMaxEmotions - 1);
	PrintOutEmotions();
}

int EmotionManager::GetEmotionValueTowardsSprite(int emotion, AlpoSprite *sprite)
{
	for (int i = 0; i < cMaxEmotions; i++) {
		if (m_emotions[i].m_index == -1)
			break;
		if (m_emotions[i].m_index == emotion && m_emotions[i].m_first == sprite)
			return m_emotions[i].m_amount;
	}
	return 0;
}

void EmotionManager::PrintOutEmotions()
{
	if (m_pet->m_watchWindow2) {
		m_pet->m_watchWindow2->SetLine(0, "%s: %s %d", m_pet->m_loadInfo.m_file, ((PetSprite *)m_pet)->m_petzInfo->m_5bba0 ? "female" : "male", m_pet->m_loadInfo.m_id);
		for (int i = 0; i < cMaxEmotions; i++) {
			if (m_emotions[i].m_index != -1)
				m_pet->m_watchWindow2->SetLine(i + 1, "%d: %s of %d of %s from %s", i, m_pet->GetEmotionStringName(m_emotions[i].m_index), m_emotions[i].m_amount, m_emotions[i].m_first->m_loadInfo.m_file, m_emotions[i].m_second->m_loadInfo.m_file);
			else
				m_pet->m_watchWindow2->SetLine(i + 1, "                                         ");
		}
	}
}

void EmotionManager::DeleteAllEmotionsWithSprite(AlpoSprite *sprite)
{
	for (int i = 0; i < cMaxEmotions; i++) {
		if (m_emotions[i].m_index == -1)
			break;
		if (m_emotions[i].m_first == sprite || m_emotions[i].m_second == sprite) {
			DeleteEmotion(i);
			i = -1;
		}
	}
}
