// Which goal a pet follows, and the plan for it. Names of classes and functions true, of fields guessed.
#ifndef GOALMANAGER_H
#define GOALMANAGER_H

#include "PfVector.h"
#include "XTimestamp.h"
#include "BehaviorToken.h"

class CharacterSprite;
enum GoalStatus;
enum GoalSearchContext;
enum EventName;
enum PlanStatus;
enum PlanStepIndex;

// when a pet last had a goal
class GoalHistoryToken {
public:
	GoalHistoryToken();
	GoalHistoryToken(int goal, XTimestamp time);
	virtual ~GoalHistoryToken() {}

	int m_goal;			// 0x4
	XTimestamp m_time;		// 0x8
};

class GoalManager {
public:
	virtual ~GoalManager();	// 0x000
	virtual void InitGoalManager(CharacterSprite *);	// 0x004
	virtual GoalToken *GetCurrentGoalOf(int, AlpoSprite *, AlpoSprite *, int);	// 0x008
	virtual GoalToken *GetActiveGoalToken();	// 0x00c
	virtual void AddGoal(const GoalToken &);	// 0x010
	virtual void UpdateGoals();	// 0x014
	virtual void SetActiveGoalStatus(GoalStatus);	// 0x018
	virtual void ClearGoal(int);	// 0x01c
	virtual void CopyGoal(int, int);	// 0x020
	virtual void DeleteGoal(int, bool);	// 0x024
	virtual void PrintOutGoals();	// 0x028
	virtual void SetGoalProcessing(bool);	// 0x02c
	virtual void DeleteAllGoalsWithSprite(AlpoSprite *, bool);	// 0x030
	virtual void DeleteAllGoalsBeyondIndex(int, bool);	// 0x034
	virtual void TrimGoals(int, int);	// 0x038
	virtual void SearchAndAddGoal(GoalSearchContext, EventName, AlpoSprite *, AlpoSprite *, bool);	// 0x03c
	virtual void SearchGoals(GoalSearchContext, EventName, AlpoSprite *, AlpoSprite *);	// 0x040
	virtual bool NewAlreadyDoingSomethingOnToDoList();	// 0x044
	virtual void NewAddGoalFromToDoList(bool);	// 0x048
	virtual void NewResetToDoList() { m_toDoList.SetNull(); }	// 0x04c
	virtual void UpdatePlan(PlanToken &);	// 0x050
	virtual void PlanSuccess();	// 0x054
	virtual void PlanFailure();	// 0x058
	virtual void SetPlanStepStatus(PlanStatus);	// 0x05c
	virtual void AdvanceToNextStep(PlanToken &);	// 0x060
	virtual void MoveToPhase(PlanToken &, PlanStepIndex);	// 0x064
	virtual void SetupGoToStep(PlanToken &, PlanStepIndex);	// 0x068
	GoalManager();
	bool IsProcessing() const { return m_processing; }	// guessed name
	void StartProcessing() { if (!m_processing) m_processing = true; }	// guessed name, by DownloadArea::CreateHostCharacter
	bool GetGoalFromHistory(int, XTimestamp &);
	void SetGoalHistory(int, XTimestamp &);
	bool DidGoalRecently(int, int);
	// guessed: by the order in which three Filters of Goals.cpp work out the arguments
	bool DidGoalMinutes(int goal, int minutes) { return DidGoalRecently(goal, minutes * 60); }
	GoalToken &GetGoal(int i) { return m_goals[i]; }	// guessed name
	GoalToken *GetFirstGoal() { return &m_goals[0]; }	// guessed name

private:
	pfvector<GoalRequestToken, const char *> m_toDoList;	// 0x04
public:	// read from outside: EmotionFear matches with the field, a function for it loses it
	CharacterSprite *m_pet;					// 0x10
	pfvector<GoalToken, const char *> m_goals;		// 0x14  ten, the first is the one at work
	bool m_processing;					// 0x20  written from outside too, without a function: four functions show it
	GoalToken m_interrupted;				// 0x24  both read from outside by HandleDisciplined
	XTimestamp m_interruptedTime;				// 0x164
private:
	pfvector<GoalHistoryToken, const char *> m_history;	// 0x168
};

#endif
