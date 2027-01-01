// Which plan a pet follows. The name of the file is guessed.
#include "PetzCommon.h"
#include "Sprites.h"
#include "Affinity.h"
#include "PetSprite.h"
#include "BehaviorToken.h"
#include "SBehaviorRegistry.h"

const char *PetSprite::GetPlanStringName(int plan) const
{
	static char buf[25];
	sprintf(buf, "%d", plan);
	return buf;
}

void PetSprite::DispatchPlans(PlanToken &token)
{
	SBehaviorRegistry::DispatchPlan(*this, token, MapPlan((PetPlanName)token.m_index));
}

PetPlanName PetSprite::MapPlan(PetPlanName plan) const
{
	return plan;
}
