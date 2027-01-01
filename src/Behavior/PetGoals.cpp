// Which goal a pet follows, and the pause between two. The name of the file is guessed.
#include "PetzCommon.h"
#include "XStruct.h"
#include "Sprites.h"
#include "Affinity.h"
#include "ShlGlobals.h"
#include "GoalManager.h"
#include "Goal.h"
#include "PetSprite.h"
#include "CursorSprite.h"
#include "SBehaviorRegistry.h"

// Goal::m_15 is protected; to go when Goal.h has a function for it. Guessed: that no pause follows such a goal.
#define HasNoPause(GOAL) (((const bool *)(GOAL))[0x15])

const char *PetSprite::GetGoalStringName(int goal) const
{
	static char buf[25];
	sprintf(buf, "%d", goal);
	return buf;
}

void PetSprite::DispatchGoals(int goal, GoalToken &token)
{
	SBehaviorRegistry::DispatchGoal(*this, token, MapGoal((PetGoalName)goal));
}

PetGoalName PetSprite::MapGoal(PetGoalName goal) const
{
	return goal;
}

bool PetSprite::MaybeAddPauseGoal(int goal)
{
	if (goal != 69 && goal != 52 && !GetIsNewborn() && (!GetActiveGoal() || !GetActiveGoal()->IsBusy())) {
		int ball = m_3310;
		if (ball != MapFromUBall((UBall)3))
			DetachSprites(-1, 666);
		GoalToken *token = m_goalManager->GetActiveGoalToken();
		AlpoSprite *grabbed = s_UserGrab;
		bool isNearHand = token->m_first == g_CursorSprite || token->m_second == g_CursorSprite || grabbed && GetDistanceToSprite1(grabbed) < m_internals.m_0000 * 2;
		if (token->m_38 < 98 && (token->m_index == -1 || !HasNoPause(SBehaviorRegistry::GetGoal(token->m_index))) && token->m_index != 37 && token->m_index != 82 && token->m_index != 99 && token->m_index != 104 && token->m_index != 97 && (!isNearHand || !percentChance(90))) {
			if (percentChance(20))
				m_goalManager->AddGoal(GoalToken(52, 75, g_EmptySprite, g_EmptySprite, -1, -1, -1));
			else
				m_goalManager->AddGoal(GoalToken(69, 99, g_EmptySprite, g_EmptySprite, -1, -1, -1));
			return true;
		}
	}
	return false;
}

void PetSprite::CleanUpAfterPreviousGoal()
{
	SetDepth(0, 0);
	m_internals.m_00f4 = 0;
	if (m_internals.m_carrying && m_internals.m_dependentID == -1 && m_internals.m_0018 < 140)
		DetachSprites(-1, 666);
}
