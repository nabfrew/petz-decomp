// Lists what a character has in mind, for the authors. The name of the file is guessed, from the class.
#include "PetzCommon.h"
#include "Sprites.h"
#include "Affinity.h"
#include "PetSprite.h"
#include "GoalManager.h"
#include "Goal.h"
#include "SBehaviorRegistry.h"
#include "CharacterDebugManager.h"

void CharacterDebugManager::InitCharacterDebugManager(CharacterSprite *sprite)
{
	m_sprite = sprite;
}

int CharacterDebugManager::GetAllGoalStrings(pfvector<char *, const char *> &names)
{
	for (int i = 0; i < SBehaviorRegistry::s_registeredGoals.GetSize(); i++)
		names.Append((char *)SBehaviorRegistry::GetGoalStringName(i));
	return names.GetSize();
}

// only the goals that come with the game or bear the mark of the pet itself
int CharacterDebugManager::GetMyGoalStrings(pfvector<char *, const char *> &names)
{
	for (int i = 0; i < SBehaviorRegistry::s_registeredGoals.GetSize(); i++) {
		unsigned long pack = SBehaviorRegistry::GetGoal(i)->GetPack();
		if (((PetSprite *)m_sprite)->m_internals.m_0af4 == pack || pack == 'DEF ')
			names.Append((char *)SBehaviorRegistry::GetGoalStringName(i));
	}
	return names.GetSize();
}

bool CharacterDebugManager::PauseCharacter()
{
	return true;
}

void CharacterDebugManager::GetAllSprites(pfvector<AlpoSprite *, const char *>)
{
}

void CharacterDebugManager::DeleteGoal(int index)
{
	((PetSprite *)m_sprite)->m_goalManager->DeleteGoal(index, false);
}
