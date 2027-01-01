// What a pet has in mind: tokens, goals, plans and what chooses among them. The name of the file is not known.
#include "PetzCommon.h"
#include <stdlib.h>
#include "XStruct.h"
#include "Sprites.h"
#include "Affinity.h"
#include "NullString.h"
#include "Personality.h"
#include "Goal.h"
#include "Plan.h"
#include "SBehaviorRegistry.h"
#include "GoalManager.h"
#include "SliderWindow.h"

InteractionToken::InteractionToken()
{
	m_index = -1;
	m_first = 0;
	m_second = 0;
}

InteractionToken::InteractionToken(int index, XTSmartPtr<AlpoSprite *> first, XTSmartPtr<AlpoSprite *> second)
	: m_index(index), m_first(first), m_second(second)
{
}

InteractionToken::InteractionToken(const InteractionToken &other)
	: m_index(other.m_index), m_first(other.m_first), m_second(other.m_second)
{
}

void InteractionToken::Initialize()
{
	m_index = -1;
	m_first = 0;
	m_second = 0;
}

InteractionToken &InteractionToken::operator=(const InteractionToken &other)
{
	m_index = other.m_index;
	m_first = other.m_first;
	m_second = other.m_second;
	return *this;
}

bool InteractionToken::operator==(const InteractionToken &other) const
{
	return m_index == other.m_index && m_first == other.m_first && m_second == other.m_second;
}

BehaviorToken::BehaviorToken()
{
	m_30 = m_2c = m_28 = -1;
}

BehaviorToken::BehaviorToken(int index, XTSmartPtr<AlpoSprite *> first, XTSmartPtr<AlpoSprite *> second, int a, int b, int c)
	: InteractionToken(index, first, second)
{
	m_28 = a;
	m_2c = b;
	m_30 = c;
}

BehaviorToken::BehaviorToken(const BehaviorToken &other)
	: InteractionToken(other), m_28(other.m_28), m_2c(other.m_2c), m_30(other.m_30)
{
}

void BehaviorToken::Initialize()
{
	InteractionToken::Initialize();
	m_28 = -1;
	m_2c = -1;
	m_30 = -1;
}

BehaviorToken &BehaviorToken::operator=(const BehaviorToken &other)
{
	InteractionToken::operator=(other);
	m_28 = other.m_28;
	m_2c = other.m_2c;
	m_30 = other.m_30;
	return *this;
}

PlanToken::PlanToken()
{
	InternalInitialize();
}

PlanToken::PlanToken(int index, XTSmartPtr<AlpoSprite *> first, XTSmartPtr<AlpoSprite *> second, int a, int b, int c)
	: BehaviorToken(index, first, second, a, b, c)
{
	InternalInitialize();
}

PlanToken::PlanToken(const PlanToken &other)
	: BehaviorToken(other), m_state(other.m_state), m_step(other.m_step), m_3c(other.m_3c), m_40(other.m_40),
	m_44(other.m_44), m_48(other.m_48), m_4c(other.m_4c), m_vars(other.m_vars)
{
}

void PlanToken::InternalInitialize()
{
	m_state = 0;
	m_step = -1;
	m_3c = 0; m_40 = 0; m_44 = 0; m_48 = 0;
	m_4c = -1;
	m_vars.m_50 = 0; m_vars.m_54 = 0; m_vars.m_tries = 0; m_vars.m_5c = 0; m_vars.m_60 = 0; m_vars.m_64 = 0; m_vars.m_68 = 0;
	m_vars.m_6c = false; m_vars.m_6d = false; m_vars.m_6e = false;
	m_vars.m_70.x = 0; m_vars.m_70.y = 0; m_vars.m_78.x = 0; m_vars.m_78.y = 0; m_vars.m_80.x = 0; m_vars.m_80.y = 0; m_vars.m_88.x = 0; m_vars.m_88.y = 0;
	m_vars.m_90.SetNull(); m_vars.m_place.SetNull();
	m_vars.m_b0 = 0; m_vars.m_b4 = 0; m_vars.m_b8 = 0; m_vars.m_edge = (EdgeName)0;
	m_vars.m_c0 = XTSmartPtr<Ledge *>(); m_vars.m_d0 = XTSmartPtr<Ledge *>(); m_vars.m_e0 = -1; m_vars.m_e4 = 0;
}

void PlanToken::Initialize()
{
	BehaviorToken::Initialize();
	InternalInitialize();
}

// The two ledges are not copied: so in the original.
PlanToken &PlanToken::operator=(const PlanToken &other)
{
	BehaviorToken::operator=(other);
	m_state = other.m_state;
	m_step = other.m_step;
	m_3c = other.m_3c;
	m_40 = other.m_40;
	m_44 = other.m_44;
	m_48 = other.m_48;
	m_4c = other.m_4c;
	m_vars.m_50 = other.m_vars.m_50;
	m_vars.m_54 = other.m_vars.m_54;
	m_vars.m_tries = other.m_vars.m_tries;
	m_vars.m_5c = other.m_vars.m_5c;
	m_vars.m_60 = other.m_vars.m_60;
	m_vars.m_64 = other.m_vars.m_64;
	m_vars.m_68 = other.m_vars.m_68;
	m_vars.m_6c = other.m_vars.m_6c;
	m_vars.m_6d = other.m_vars.m_6d;
	m_vars.m_6e = other.m_vars.m_6e;
	m_vars.m_70 = other.m_vars.m_70;
	m_vars.m_78 = other.m_vars.m_78;
	m_vars.m_80 = other.m_vars.m_80;
	m_vars.m_88 = other.m_vars.m_88;
	m_vars.m_90 = other.m_vars.m_90;
	m_vars.m_place = other.m_vars.m_place;
	m_vars.m_b0 = other.m_vars.m_b0;
	m_vars.m_b4 = other.m_vars.m_b4;
	m_vars.m_b8 = other.m_vars.m_b8;
	m_vars.m_edge = other.m_vars.m_edge;
	m_vars.m_e0 = other.m_vars.m_e0;
	m_vars.m_e4 = other.m_vars.m_e4;
	return *this;
}

GoalToken::GoalToken()
{
	InternalInitialize();
}

GoalToken::GoalToken(int a, int b, XTSmartPtr<AlpoSprite *> first, XTSmartPtr<AlpoSprite *> second, int c, int d, int e)
	: BehaviorToken(a, first, second, c, d, e)
{
	InternalInitialize();
	m_38 = b;
}

GoalToken::GoalToken(const GoalRequestToken &request) : BehaviorToken(request)
{
	InternalInitialize();
	m_38 = request.m_priority;
}

GoalToken::GoalToken(const GoalToken &other)
	: BehaviorToken(other), m_34(other.m_34), m_38(other.m_38), m_3c(other.m_3c), m_plan(other.m_plan),
	m_134(other.m_134), m_138(other.m_138), m_13c(other.m_13c)
{
}

void GoalToken::Initialize()
{
	BehaviorToken::Initialize();
	InternalInitialize();
}

void GoalToken::InternalInitialize()
{
	m_38 = 0;
	m_34 = 0;
	m_3c = 0;
	m_134 = 0;
	m_138 = false;
	m_13c = 0;
	m_plan.Initialize();
}

// m_139 is not copied, here and in the copy constructor: so in the original.
GoalToken &GoalToken::operator=(const GoalToken &other)
{
	BehaviorToken::operator=(other);
	m_34 = other.m_34;
	m_38 = other.m_38;
	m_3c = other.m_3c;
	m_plan = other.m_plan;
	m_134 = other.m_134;
	m_138 = other.m_138;
	m_13c = other.m_13c;
	return *this;
}

GoalRequestToken::GoalRequestToken()
{
	InternalInitialize();
}

GoalRequestToken::GoalRequestToken(int weight, int index, int priority, XTSmartPtr<AlpoSprite *> first, XTSmartPtr<AlpoSprite *> second, int a, int b, int c)
	: BehaviorToken(index, first, second, a, b, c)
{
	m_priority = priority;
	m_weight = weight;
}

GoalRequestToken::GoalRequestToken(const GoalRequestToken &other)
	: BehaviorToken(other), m_weight(other.m_weight), m_priority(other.m_priority)
{
}

void GoalRequestToken::Initialize()
{
	InternalInitialize();
}

void GoalRequestToken::InternalInitialize()
{
	m_priority = 0;
	m_weight = -1;
}

GoalRequestToken &GoalRequestToken::operator=(const GoalRequestToken &other)
{
	BehaviorToken::operator=(other);
	m_priority = other.m_priority;
	m_weight = other.m_weight;
	return *this;
}

Goal::Goal()
	: m_08(-1), m_0c(-1), m_10(-1), m_14(false), m_15(false), m_16(true), m_17(false), m_18(false), m_19(false),
	m_forNewborn(false), m_forInfant(false), m_name("NOTAGOALNAME"), m_registryIndex(-1), m_pack('DEF '), m_number(20000)
{
}

Goal::Goal(short number, const char *name, bool flag, unsigned long pack)
	: m_08(-1), m_0c(-1), m_10(-1), m_14(false), m_15(false), m_16(flag), m_17(false), m_18(false), m_19(false),
	m_forNewborn(false), m_forInfant(false), m_name(name), m_registryIndex(-1), m_pack(pack), m_number(number)
{
}

Goal::Goal(const Goal &other)
	: XDownloadBase(other), m_08(other.m_08), m_0c(other.m_0c), m_10(other.m_10), m_14(other.m_14), m_15(other.m_15),
	m_16(other.m_16), m_17(other.m_17), m_18(other.m_18), m_19(other.m_19), m_forNewborn(other.m_forNewborn),
	m_forInfant(other.m_forInfant), m_name(other.m_name), m_registryIndex(other.m_registryIndex), m_pack(other.m_pack),
	m_number(other.m_number)
{
}

Goal::~Goal()
{
}

Goal *Goal::Clone() const
{
	return new Goal(*this);
}

int Goal::Filter(CharacterSprite &, GoalSearchContext, EventName, int &, XTSmartPtr<AlpoSprite *> &, XTSmartPtr<AlpoSprite *> &, int &, int &, int &)
{
	return 0;
}

void Goal::Execute(CharacterSprite &, GoalToken &)
{
}

Plan::Plan()
	: m_name("NOTAPLANNAME"), m_registryIndex(-1), m_pack('DEF '), m_number((PetPlanName)-1)
{
}

Plan::Plan(PetPlanName number, const char *name, unsigned long pack)
	: m_name(name), m_registryIndex(-1), m_pack(pack), m_number(number)
{
}

Plan::Plan(const Plan &other)
	: XDownloadBase(other), m_name(other.m_name), m_registryIndex(other.m_registryIndex), m_pack(other.m_pack), m_number(other.m_number)
{
}

Plan::~Plan()
{
}

Plan *Plan::Clone() const
{
	return new Plan(*this);
}

void Plan::Execute(CharacterSprite &, PlanToken &)
{
}

GoalHistoryToken::GoalHistoryToken()
{
	m_goal = -1;
	m_time = XTimestamp();
}

GoalHistoryToken::GoalHistoryToken(int goal, XTimestamp time) : m_goal(goal), m_time(time)
{
}

GoalManager::GoalManager() : m_goals(10)
{
	m_goals.SetN(10);
	m_toDoList.SetN(0);
	m_processing = false;
}

GoalManager::~GoalManager()
{
}

void GoalManager::InitGoalManager(CharacterSprite *pet)
{
	m_pet = pet;
	PrintOutGoals();
}

void GoalManager::UpdateGoals()
{
	if (!m_processing)
		return;
	if (m_goals[0].m_index == -1)
		m_pet->GenerateNewGoal();
	else if (m_goals[0].m_38 == 60 || m_goals[0].m_38 == 50)
		m_goals[0].m_38 = 75;
	if (m_goals[0].m_index != -1 && m_pet->m_338c > 0 && m_goals[0].m_index != m_pet->m_3ce8
		&& !m_pet->GetHasRemoveDownloadActionReqest()) {
		m_pet->RequestRemoveDownloadAction();
		m_pet->m_3ce8 = -1;
	}
	switch (m_goals[0].m_34) {
	case 0: {
		m_goals[0].m_plan.Initialize();
		m_goals[0].m_plan.m_first = m_goals[0].m_first;
		m_goals[0].m_plan.m_second = m_goals[0].m_second;
		XTimestamp now;
		SetGoalHistory(m_goals[0].m_index, now);
		break;
	}
	case 2:
		m_goals[0].m_34 = 1;
		if (m_goals[0].m_plan.m_4c != -1)
			m_goals[0].m_plan.m_step = m_goals[0].m_plan.m_4c;
		m_goals[0].m_plan.m_state = 2;
		break;
	}
	if (m_goals[0].m_34 != 1) {
		m_pet->DispatchGoals(m_goals[0].m_index, m_goals[0]);
		PrintOutGoals();
	}
	if (m_goals[0].m_34 == 0)
		m_goals[0].m_34 = 1;
	if (m_goals[0].m_34 == 5) {
		int index = m_goals[0].m_index;
		DeleteGoal(0, true);
		m_pet->MaybeAddPauseGoal(index);
		UpdateGoals();
	} else if (m_goals[0].m_34 == 1)
		UpdatePlan(m_goals[0].m_plan);
}

void GoalManager::ClearGoal(int i)
{
	m_goals[i].Initialize();
}

void GoalManager::CopyGoal(int from, int to)
{
	m_goals[to] = m_goals[from];
}

void GoalManager::AddGoal(const GoalToken &goal)
{
	bool pause = false;
	if (m_pet->AreWeAsleep() && goal.m_38 != 100)
		return;
	if (goal.m_38 == 0)
		return;
	int i;
	for (i = 0; i < 10; i++) {
		if (m_goals[i].m_index == goal.m_index && m_goals[i].m_first == goal.m_first && m_goals[i].m_38 >= goal.m_38)
			return;
	}
	int priority = goal.m_38;
	m_pet->FilterGoal(goal.m_index, &priority, goal.m_first, goal.m_second);
	for (i = 0; i < 10; i++) {
		if (m_goals[i].m_index == goal.m_index && m_goals[i].m_first == goal.m_first && m_goals[i].m_index != 10) {
			if (m_goals[i].m_38 >= priority)
				return;
			DeleteGoal(i, false);
		}
	}
	for (i = 0; i < 10; i++) {
		if (priority >= 98 && priority >= m_goals[i].m_38 || priority > m_goals[i].m_38)
			break;
	}
	if (i >= 10) {
		dprintf("## WARNING: Cannot add goal %d, all other goals are of higher priority", goal.m_index);
		return;
	}
	int place = i;
	if (m_goals[place].m_34 == 1) {
		m_goals[place].m_34 = 2;
		if (SBehaviorRegistry::GetGoal(m_goals[place].m_index)->IsResumed()) {
			m_interrupted = m_goals[place];
			m_interruptedTime = XTimestamp();
		}
	}
	if (place == 0 && m_goals[0].m_138)
		pause = true;
	else {
		for (i = 8; i >= place; i--)
			CopyGoal(i, i + 1);
	}
	ClearGoal(place);
	m_goals[place].m_index = goal.m_index;
	m_goals[place].m_38 = priority;
	m_goals[place].m_first = goal.m_first;
	m_goals[place].m_second = goal.m_second;
	m_goals[place].m_28 = goal.m_28;
	m_goals[place].m_2c = goal.m_2c;
	m_goals[place].m_30 = goal.m_30;
	TrimGoals(50, 2);
	TrimGoals(25, 2);
	PrintOutGoals();
	if (place == 0) {
		m_pet->CleanUpAfterPreviousGoal();
		if (!pause || !m_pet->MaybeAddPauseGoal(m_goals[0].m_index))
			UpdateGoals();
	}
}

void GoalManager::DeleteGoal(int i, bool print)
{
	for (int j = i; j < 9; j++)
		CopyGoal(j + 1, j);
	ClearGoal(9);
	if (print)
		PrintOutGoals();
}

void GoalManager::SetPlanStepStatus(PlanStatus status)
{
	m_goals[0].m_plan.m_state = status;
	UpdateGoals();
}

void GoalManager::PlanSuccess()
{
	m_pet->CleanUpAfterPreviousGoal();
	m_goals[0].m_34 = 3;
	UpdateGoals();
}

void GoalManager::PlanFailure()
{
	m_pet->CleanUpAfterPreviousGoal();
	m_goals[0].m_34 = 4;
	UpdateGoals();
}

GoalToken *GoalManager::GetCurrentGoalOf(int index, AlpoSprite *first, AlpoSprite *second, int priority)
{
	if (index == -1 && priority == 0 && (first == 0 || first == g_EmptySprite) && (second == 0 || second == g_EmptySprite))
		return 0;
	for (int i = 0; i < 10; i++) {
		if ((m_goals[i].m_first == first || first == 0 || first == g_EmptySprite)
			&& (m_goals[i].m_second == second || second == 0 || second == g_EmptySprite)
			&& (m_goals[i].m_index == index || index == -1) && m_goals[i].m_38 >= priority)
			return &m_goals[i];
	}
	return 0;
}

GoalToken *GoalManager::GetActiveGoalToken()
{
	return &m_goals[0];
}

void GoalManager::SetActiveGoalStatus(GoalStatus status)
{
	m_goals[0].m_34 = status;
}

void GoalManager::PrintOutGoals()
{
	if (!m_pet->m_watchWindow)
		return;
	const GoalToken &goal = m_goals[0];
	short id = m_pet->m_loadInfo.m_id;
	const char *name = m_pet->m_loadInfo.m_file;
	m_pet->m_watchWindow->SetLine(0, "%s: %d: %s step %d", name, id,
		m_pet->GetPlanStringName(goal.m_plan.m_index), goal.m_plan.m_step / 4 + 1);
	for (int i = 0; i < 10; i++) {
		if (m_goals[i].m_index != -1) {
			if (m_goals[i].m_first == g_EmptySprite && m_goals[i].m_second == g_EmptySprite)
				m_pet->m_watchWindow->SetLine(i + 1, "%d (%d): %s", i, m_goals[i].m_38, (m_goals[i].m_index >= 0 ? m_pet->GetGoalStringName(m_goals[i].m_index) : ""));
			else if (m_goals[i].m_second == g_EmptySprite)
				m_pet->m_watchWindow->SetLine(i + 1, "%d (%d): %s %s", i, m_goals[i].m_38, (m_goals[i].m_index >= 0 ? m_pet->GetGoalStringName(m_goals[i].m_index) : ""), (m_goals[i].m_first ? m_goals[i].m_first->m_loadInfo.m_file : ""));
			else if (m_goals[i].m_first == g_EmptySprite)
				m_pet->m_watchWindow->SetLine(i + 1, "%d (%d): %s with %s", i, m_goals[i].m_38, (m_goals[i].m_index >= 0 ? m_pet->GetGoalStringName(m_goals[i].m_index) : ""), (m_goals[i].m_second ? m_goals[i].m_second->m_loadInfo.m_file : ""));
			else
				m_pet->m_watchWindow->SetLine(i + 1, "%d (%d): %s %s with %s", i, m_goals[i].m_38, (m_goals[i].m_index >= 0 ? m_pet->GetGoalStringName(m_goals[i].m_index) : ""), (m_goals[i].m_first ? m_goals[i].m_first->m_loadInfo.m_file : ""), (m_goals[i].m_second ? m_goals[i].m_second->m_loadInfo.m_file : ""));
		} else
			m_pet->m_watchWindow->SetLine(i + 1, "                                         ");
	}
}

void GoalManager::SetGoalProcessing(bool on)
{
	if (on == m_processing)
		return;
	m_processing = on;
	if (on) {
		if (m_goals[0].m_138) {
			DeleteGoal(0, true);
			UpdateGoals();
		} else if (m_goals[0].m_index != -1)
			SetPlanStepStatus((PlanStatus)2);
	}
}

void GoalManager::DeleteAllGoalsWithSprite(AlpoSprite *sprite, bool always)
{
	if (sprite == 0 || sprite == g_EmptySprite)
		return;
	if (m_pet->IsSpriteInContainer1(m_pet) && !always)
		return;
	for (int i = 0, deleted = 0; i < m_goals.GetSize(); i++) {
		if (m_goals[i].m_index == -1 || deleted > 10)
			break;
		if (m_goals[i].m_first == sprite || m_goals[i].m_second == sprite
			|| m_goals[i].m_plan.m_first == sprite || m_goals[i].m_plan.m_second == sprite) {
			DeleteGoal(i, false);
			i = -1;
			deleted++;
		}
	}
}

void GoalManager::DeleteAllGoalsBeyondIndex(int index, bool always)
{
	if (m_pet->IsSpriteInContainer1(m_pet) && !always)
		return;
	for (int i = 9; i > index; i--)
		if (m_goals[i].m_index != -1)
			DeleteGoal(i, false);
	PrintOutGoals();
}

void GoalManager::TrimGoals(int priority, int keep)
{
	int first = -1;
	int count = 0;
	for (int i = 1; i < 10; i++) {
		if (m_goals[i].m_38 == priority) {
			if (first == -1)
				first = i;
			count++;
		}
	}
	count -= keep;
	for (i = first; i < first + count; i++)
		DeleteGoal(i, true);
}

bool GoalManager::GetGoalFromHistory(int goal, XTimestamp &time)
{
	for (int i = 0; i < m_history.GetSize(); i++) {
		if (m_history[i].m_goal == goal) {
			time = m_history[i].m_time;
			return true;
		}
	}
	return false;
}

void GoalManager::SetGoalHistory(int goal, XTimestamp &time)
{
	for (int i = 0; i < m_history.GetSize(); i++) {
		if (m_history[i].m_goal == goal) {
			m_history[i].m_time = time;
			return;
		}
	}
	m_history.Append(GoalHistoryToken(goal, time));
}

bool GoalManager::DidGoalRecently(int goal, int seconds)
{
	XTimestamp then;
	if (GetGoalFromHistory(goal, then)) {
		if (XTimestamp().SecondsSince(then) < seconds)
			return true;
	}
	return false;
}

void GoalManager::SearchAndAddGoal(GoalSearchContext context, EventName event, AlpoSprite *first, AlpoSprite *second, bool always)
{
	PetSprite *pet = (PetSprite *)m_pet;
	if (pet->GetActiveGoal() && pet->GetActiveGoal()->IsBusy())
		return;
	if (first && first != g_EmptySprite && !always && !m_pet->GetPersonality()->DoIKnowOfSprite(first))
		return;
	if (second && second != g_EmptySprite && !m_pet->GetPersonality()->DoIKnowOfSprite(second))
		return;
	NewResetToDoList();
	SearchGoals(context, event, first, second);
	NewAddGoalFromToDoList(false);
}

void GoalManager::SearchGoals(GoalSearchContext context, EventName event, AlpoSprite *first, AlpoSprite *second)
{
	bool found = false;
	if (first == m_pet)
		first = g_EmptySprite;
	if (second == m_pet)
		second = g_EmptySprite;
	int count = SBehaviorRegistry::s_registeredGoals.m_size;
	XTSmartPtr<AlpoSprite *> goalFirst;
	XTSmartPtr<AlpoSprite *> goalSecond;
	for (int i = 0; i < count; i++) {
		Goal *goal = SBehaviorRegistry::GetGoal(i);
		AlpoSprite *one = first, *two = second;
		goalFirst = one;
		goalSecond = two;
		int priority = 0, a = -1, b = -1, c = -1;
		if (goal && m_pet) {
			int weight = goal->Filter(*m_pet, context, event, priority, goalFirst, goalSecond, a, b, c);
			if (weight) {
				found = true;
				int attitude = m_pet->GetPersonality()->GetAttitudeTowardsGoal(
					GoalToken(goal->GetRegistryIndex(), priority, goalFirst, goalSecond, a, b, c));
				weight *= (int)((attitude - 50) * 0.02L + 1.0L);
				cprintf(0x1000, "##### %d Adding %s (%d) to ToDoList", m_toDoList.GetSize(), goal->GetName(), weight);
				m_toDoList.Append(GoalRequestToken(weight, goal->GetRegistryIndex(), priority, goalFirst, goalSecond, a, b, c));
			}
		}
	}
	if (!found)
		cprintf(0x1000, "##### No goals found");
}

bool GoalManager::NewAlreadyDoingSomethingOnToDoList()
{
	bool result = false;
	int count = m_toDoList.GetSize();
	for (int i = 0; i < count; i++) {
		if (m_toDoList[i].m_priority > m_goals[0].m_38)
			return false;
		for (int j = 0; j < 10; j++) {
			if (m_toDoList[i].m_index == m_goals[j].m_index && m_toDoList[i].m_priority <= m_goals[j].m_38
				&& m_toDoList[i].m_first == m_goals[j].m_first && m_toDoList[i].m_second == m_goals[j].m_second)
				result = true;
		}
	}
	return result;
}

void GoalManager::NewAddGoalFromToDoList(bool)
{
	int count = m_toDoList.GetSize();
	if (count == 0)
		return;
	int total = 0;
	for (int i = 0; i < count; i++)
		total += m_toDoList[i].m_weight;
	if (total <= 0)
		return;
	int pick = rand2(0, total);
	int chosen = -1;
	for (i = 0; i < count && chosen == -1; i++) {
		if (pick <= m_toDoList[i].m_weight && m_toDoList[i].m_weight != 0)
			chosen = i;
		else
			pick -= m_toDoList[i].m_weight;
	}
	AddGoal(m_toDoList[chosen]);
	cprintf(0x1000, "#####->Chose goal %d", chosen);
	cprintf(0x1000, "####################");
}

void GoalManager::UpdatePlan(PlanToken &plan)
{
	int before = plan.m_step;
	plan.m_44++;
	plan.m_3c = plan.m_44 / 14;
	plan.m_48++;
	plan.m_40 = plan.m_48 / 14;
	switch (plan.m_state) {
	case 0:
		plan.m_step = 0;
		break;
	case 2:
		plan.m_state = 1;
		if (plan.m_4c != -1) {
			plan.m_step = plan.m_4c;
			plan.m_40 = plan.m_48 = 0;
		} else
			MoveToPhase(plan, (PlanStepIndex)0);
		break;
	case 3:
		MoveToPhase(plan, (PlanStepIndex)2);
		break;
	case 4:
		MoveToPhase(plan, (PlanStepIndex)3);
		break;
	case 5:
		AdvanceToNextStep(plan);
		plan.m_state = 1;
		plan.m_4c = -1;
		break;
	}
	m_pet->DispatchPlans(plan);
	if (plan.m_step % 4 == 0)
		MoveToPhase(plan, (PlanStepIndex)1);
	if (before / 4 + 1 != plan.m_step / 4 + 1)
		PrintOutGoals();
}

void GoalManager::AdvanceToNextStep(PlanToken &plan)
{
	plan.m_step = plan.m_step - plan.m_step % 4 + 4;
	plan.m_40 = plan.m_48 = 0;
}

void GoalManager::MoveToPhase(PlanToken &plan, PlanStepIndex phase)
{
	plan.m_step = plan.m_step - plan.m_step % 4 + phase;
}

void GoalManager::SetupGoToStep(PlanToken &plan, PlanStepIndex step)
{
	if (step / 4 + 1 != plan.m_step / 4 + 1)
		plan.m_40 = plan.m_48 = 0;
	plan.m_step = step;
	plan.m_state = 2;
	plan.m_4c = -1;
	UpdatePlan(plan);
}
