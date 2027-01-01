// Where all goals, plans and states are kept. Names of the class, functions and lists true, of parameters guessed.
#ifndef SBEHAVIORREGISTRY_H
#define SBEHAVIORREGISTRY_H

#include "PfVector.h"
#include "XLibraryList.h"

class CharacterSprite;
class State;
class Goal;
class Plan;
class GoalToken;
class PlanToken;
enum PetGoalName;
enum PetPlanName;
enum PetState;

class SBehaviorRegistry {
public:
	static void Initialize();
	static void Finalize();
	static PetGoalName RegisterGoal(const Goal &goal, const XLibraryList *libraries = 0);
	static PetPlanName RegisterPlan(const Plan &plan, const XLibraryList *libraries = 0);
	static PetState RegisterState(const State &state, const XLibraryList *libraries = 0);
	static void DispatchState(CharacterSprite &sprite, bool isNew, bool isLeaving, int index);
	static void DispatchGoal(CharacterSprite &sprite, GoalToken &token, int index);
	static void DispatchPlan(CharacterSprite &sprite, PlanToken &token, int index);
	static const char *GetGoalStringName(int index);
	static const char *GetPlanStringName(int index);
	static const Goal *GetGoalByClassID(short number);
	static const Plan *GetPlanByPlanName(PetPlanName number);
	static const State *GetStateByClassID(short number);
	static Goal *ReplaceGoal(const Goal &goal, int index);
	static Plan *ReplacePlan(const Plan &plan, int index);
	static State *ReplaceState(const State &state, int index);
	static void RegisterDefaultGoals();
	static void RegisterDefaultPlans();
	static void RegisterDefaultStates();
	static Goal *GetGoal(int index)		// guessed name
	{
		return index >= 0 && index < s_registeredGoals.GetSize() ? s_registeredGoals[index] : 0;
	}

	static pfvector<Goal *, const char *> s_registeredGoals;
	static pfvector<Plan *, const char *> s_registeredPlans;
	static pfvector<State *, const char *> s_registeredStates;
};

#endif
