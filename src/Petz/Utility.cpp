// Of everything that a pet can do, what is kept apart from its actions: its files and its age, how it stands to its
// family, mice, shelves and toys nearby.
#include "PetzCommon.h"
#include "XTimestamp.h"
#include "XStruct.h"
#include "DxSound.h"
#include "Sprites.h"
#include "Affinity.h"
#include "PetSprite.h"
#include "LnzInfo.h"
#include "Genome.h"
#include "Personality.h"
#include "EmotionManager.h"
#include "GoalManager.h"
#include "Goal.h"
#include "SBehaviorRegistry.h"
#include "VeterinaryInfo.h"
#include "MiceMatch.h"
#include "MouseSprite.h"
#include "Sprite_Case.h"
#include "Sprite_Adpt.h"
#include "Area.h"
#include "Oberon.h"
#include "ShlGlobals.h"
#include "DirSpyTask.h"
#include "DownloadInfo.h"
#include "CDataFile.h"
#include "VoiceRec.h"
#include "PetzApp.h"
#include "Sprite_Util.h"

short GetNewSessionID(short id);	// AlpoSprite.cpp

// PetzInfo.h keeps the looks and the paint as bytes only
static inline LnzInfo &GetLnzInfo(PetzInfo *info) { return info->m_lnzInfo; }
static inline PetSavedColorInfo &GetColors(PetzInfo *info) { return info->m_colors; }
// guessed
static inline int GetMinutesSinceSaved(const XTSmartPtr<PetzInfo *> &info)
{
	time_t now = time(0);
	return (int)(difftime(now, info->m_0048.m_time) / 60.0);
}
#define BIORHYTHM(i) (m_petzInfo->m_biorhythms[i])

void PetSprite::PetGetsTiredAndHungry(int tired, int hungry)
{
	if (percentChance(MapTraitToRange((BehaviorTrait)0, 10, 5)))
		BIORHYTHM(0).Decrement(tired);
	if (percentChance(hungry == 1 ? 10 : 15)) {
		BIORHYTHM(1).Decrement(hungry);
		if (percentChance(50))
			BIORHYTHM(2).Decrement(hungry);
	}
}

AlpoSprite *PetSprite::FindSleepToy(const pfvector<AlpoSprite *, const char *> &list)
{
	for (int i = 0; i < list.GetSize(); i++) {
		if (!list[i]->GetGrabbing() && !IsSpriteInStrongContainer1(list[i]) && !GetSpriteHoldingSprite1(list[i]))
			return list[i];
	}
	return 0;
}

void PetSprite::LoadLinezFileStuff(const char *name)
{
	unsigned int seed;
	int index;
	if (g_ShlGlobals->m_shellMode != 0 && !AmIHostChar())
		index = GetMyAdoptedPetIndex(true);
	else
		index = -1;
	seed = index < 0 ? m_internals.m_000c : PetzInfo::s_AdoptedPetPetzInfo[index]->m_004c;
	bool isDressed = true;
	GetLnzInfo(m_petzInfo).Load(*this, name, seed);
	if (index >= 0 && PetzInfo::s_AdoptedPetLoadInfo[index].m_version > 0x4d3U)
		isDressed = GetLnzInfo(m_petzInfo).LoadClothes();
	UpdateLinezFileStuff();
	if (!isDressed)
		CreateHeadShot((ColorTypes)0xf3);
	XSoundInit(GetLnzInfo(m_petzInfo).m_now.m_sounds);
}

void PetSprite::UpdateLinezFileStuff()
{
	int percent, smaller;
	int age = BIORHYTHM(8).GetVal();
	int grown = PetzInfo::GetJuvenileAge();
	if (age < grown) {
		percent = 0;
		smaller = (int)((grown - age) * 2.0);
	} else {
		percent = (int)((age - grown) * 100.0 / (100 - grown));
		smaller = 0;
	}
	LnzInfo &looks = GetLnzInfo(m_petzInfo);
	looks.m_now.Average(looks.m_young, looks.m_adult, 100 - percent);
	m_fudgers[18].SetFudgerNow(-smaller);
	m_fudgers[17].SetFudgerNow(-smaller);
	m_ballz->ReloadLinezFile(GetLnzInfo(m_petzInfo).m_now);
	m_ballz->LoadChangedColors(GetColors(m_petzInfo));
	m_nextBallState.m_petScale = GetLnzInfo(m_petzInfo).m_now.m_defaultScale1;
	m_nextBallState.m_ballScale = GetLnzInfo(m_petzInfo).m_now.m_defaultScale2;
}

void PetSprite::LoadPetBiorhythms()
{
	BIORHYTHM(0).InitBrain(eBrainDrift, 0);
	BIORHYTHM(0).SetCenterVal(0);
	BIORHYTHM(0).SetCenteringRate(30);
	BIORHYTHM(1).InitBrain(eBrainDrift, 1);
	BIORHYTHM(1).SetCenterVal(0);
	BIORHYTHM(1).SetCenteringRate(30);
	BIORHYTHM(2).InitBrain((BrainType)1, 2);
	BIORHYTHM(3).InitBrain(eBrainDrift, 3);
	BIORHYTHM(3).SetCenterVal(0);
	BIORHYTHM(3).SetCenteringRate(5);
	BIORHYTHM(4).InitBrain(eBrainDrift, 4);
	BIORHYTHM(4).SetCenterVal(0);
	BIORHYTHM(4).SetCenteringRate(5);
	BIORHYTHM(6).InitBrain(eBrainDrift, 6);
	BIORHYTHM(6).SetCenterVal(10);
	BIORHYTHM(6).SetCenteringRate(10);
	BIORHYTHM(5).InitBrain((BrainType)1, 5);
	BIORHYTHM(7).InitBrain((BrainType)1, 7);
	BIORHYTHM(8).InitBrain((BrainType)1, 8);
	if (g_ShlGlobals->m_shellMode == 0 || AmIHostChar()) {
		BIORHYTHM(2).SetVal(50);
		BIORHYTHM(7).SetVal(0);
		BIORHYTHM(8).SetVal(AmIHostChar() ? PetzInfo::GetAdultAge() : PetzInfo::GetJuvenileAge());
	}
	if (g_ShlGlobals->m_shellMode == 0 || AmIHostChar() || (g_ShlGlobals && g_ShlGlobals->m_2b) || m_petzInfo->m_0004
		|| GetMinutesSinceSaved(m_petzInfo) > 30) {
		BIORHYTHM(0).SetVal(100);
		BIORHYTHM(1).SetVal(50);
		int chance = BIORHYTHM(2).GetVal() < 25 ? 25 : 5;
		BIORHYTHM(3).SetVal(percentChance(chance) ? rand2(50, 100) : 0);
		BIORHYTHM(4).SetVal(0);
		BIORHYTHM(5).SetVal(percentChance(5) && BIORHYTHM(8).GetVal() > 0 ? rand2(50, 100) : 0);
		BIORHYTHM(6).SetVal(0);
	}
	m_internals.m_0040 = -1;
}

bool PetSprite::GetShouldIDoHorizon() const
{
	if (g_ShlGlobals && g_ShlGlobals->m_2b)
		return false;
	if (m_internals.m_isBehindPetDoor || m_state == 16 || m_state == 13 || m_state == 10 || m_state == 17 || m_state == 49
		|| m_state == 43 || m_state == 44 || m_state == 45 || m_state == 46 || m_state == 47 || m_state == 48
		|| m_state == 65 || m_state == 50)
		return false;
	return true;
}

bool PetSprite::GetMustIDoHorizon() const
{
	if (m_state == 4) {
		int neutral = GetNeutral();
		if (AmIDoglike() && (neutral == 111 || neutral == 190))
			return false;
		int angle = GetSpriteRotation1((AlpoSprite *)this);
		if (angle > 80 || angle < -80)
			return true;
	}
	return false;
}

bool PetSprite::GetShouldIDoFootprints() const
{
	return !(g_ShlGlobals && g_ShlGlobals->m_2b) && !m_internals.m_isBehindPetDoor
		&& m_state != 40 && m_state != 41 && m_state != 16 && m_state != 13;
}

XTPoint<int> PetSprite::GetNosePointIfFacingForward()
{
	SaveEnvironment(false);
	SetHeadTracking(false, 0, (HeadTrackMode)0, 2500, false);
	m_nextBallState.m_head.m_rotation = 0;
	m_nextBallState.m_head.m_tilt = 0;
	m_nextBallState.m_head.m_cock = 0;
	ResetStack((ResetType)2, 5);
	SupressNextAutoTransition();
	PushUAction((UAction)1);
	ScriptSprite::PopScript();
	ScriptSprite::PopScript();
	XTPoint<int> nose = GetUBallPoint((UBall)10);
	RestoreEnvironment();
	return nose;
}

XTPoint<int> PetSprite::GetBallPointAfterSimulation(int ball, int action, int second, int rotation, XTPoint<int> place, int anchor)
{
	SaveEnvironment(false);
	SetHeadTracking(false, 0, (HeadTrackMode)0, 2500, false);
	RotateParams &body = m_nextBallState.m_rotation;
	body.m_angle = rotation;
	m_nextBallState.m_head.m_rotation = 0;
	m_nextBallState.m_head.m_tilt = 0;
	m_nextBallState.m_head.m_cock = 0;
	if (anchor != -1) {
		ResetStack((ResetType)2, 5);
		SupressNextAutoTransition();
		if (action != -1)
			PushStoredAction(action, -1, false);
		if (second != -1)
			PushStoredAction(second, -1, false);
		ScriptSprite::PopScript();
		ScriptSprite::PopScript();
	} else {
		ResetStack((ResetType)0, 5);
		if (action != -1)
			PushStoredAction(action, -1, false);
		if (second != -1)
			PushStoredAction(second, -1, false);
		int i = 0;
		while (true)
			if (i++ >= 100 || (ScriptSprite::PopScript() & 1))
				break;
	}
	XTPoint<int> point = GetBallPoint(ball);
	if (anchor != -1) {
		XTPoint<int> now = GetBallPoint(anchor);
		point.x += place.x - now.x;
		point.y += place.y - now.y;
	}
	RestoreEnvironment();
	return point;
}

long PetSprite::HandleCallbacks(CallbackType type, long value)
{
	switch (type) {
	case 0:
		return percentChance(value);
	case 1:
		return CanISoundAdult();
	case 2:
		return g_ShlGlobals->m_30 == 0;
	}
	return 0;
}

bool PetSprite::CanISoundAdult() const
{
	int age = BIORHYTHM(8).GetVal();
	int from = AmICatlike() && g_ShlGlobals->m_30 ? PetzInfo::GetJuvenileAge() : PetzInfo::GetJuvenileAge() + 18;
	int to = AmICatlike() ? PetzInfo::GetJuvenileAge() + 18 : PetzInfo::GetJuvenileAge() + 30;
	if (age < from)
		return false;
	if (age > to)
		return true;
	age -= from;
	to -= from;
	if (to <= 0)
		to = 1;
	return percentChance((int)(age * 100.0 / to))
		|| (AmICatlike() && g_ShlGlobals->m_30 && percentChance(50));
}

int PetSprite::GetMyAdoptedPetIndex(bool) const
{
	short id = g_ShlGlobals && g_ShlGlobals->m_2b ? m_internals.m_0012 : m_loadInfo.m_id;
	for (int i = 0; i < PetzInfo::s_AdoptedPetLoadInfo.GetSize(); i++)
		if (id == PetzInfo::s_AdoptedPetLoadInfo[i].m_id)
			break;
	return i < PetzInfo::s_AdoptedPetLoadInfo.GetSize() ? i : -1;
}

const Goal *PetSprite::GetActiveGoal()
{
	int index = m_goalManager->GetActiveGoalToken()->m_index;
	return index != -1 ? SBehaviorRegistry::GetGoal(index) : 0;
}

bool PetSprite::IsPetInAnAlignmentGoal(PetSprite *pet)
{
	for (int i = 0; i < 10; i++) {
		GoalToken &token = pet->m_goalManager->GetGoal(i);
		int index = token.m_index;
		if (index == -1)
			break;
		AlpoSprite *second = token.m_second;
		int priority = token.m_38;
		if (second && SBehaviorRegistry::GetGoal(index)->IsAlignment() && second->GetIsPetz() && (i == 0 || priority >= 98))
			return true;
	}
	return false;
}

bool PetSprite::AreWeAsleep() const
{
	int index = m_goalManager->GetActiveGoalToken()->m_index;
	return ((index == 87 || index == 88) && m_goalManager->GetActiveGoalToken()->m_28 == 1) || index == 89;
}

bool PetSprite::GetIsEatableSizeObject(AlpoSprite *sprite)
{
	return sprite->GetAdjValue((EAdj)2) == 5 || (sprite->GetAdjValue((EAdj)2) == 31 && sprite->GetRooted());
}

// what is done when nothing else is known to be right
void PetSprite::FailSafe()
{
	ResetPet();
	m_goalManager->SetGoalProcessing(false);
	if (m_state != 14 && m_state != 15) {
		m_nextBallState = m_ballState;
		DetachSprites(-1, 666);
		ClearTransitioningFlags();
		NewState((PetState)85);
	} else {
		SetDepth(0, -1);
		EnterBackyard();
	}
}

// guessed name; that it is a function in place is shown by the code. In EventList.h it changes the order of the
// functions in object 192, so it stands here.
static inline void ClearEvents(EventList &events)
{
	events.m_events.SetNull();
	events.m_0c = false;
}

void PetSprite::ResetPet()
{
	ResetStack((ResetType)2, 5);
	SupressNextAutoTransition();
	ResetLayeredAction(0);
	ResetLayeredAction(1);
	ResetLayeredAction(2);
	m_goalManager->DeleteAllGoalsBeyondIndex(-1, true);
	m_3cd8 = 0;
	StopAnySocialDiversion();
	DetachSprites(-1, 666);
	m_emotionManager->InitEmotions(this);
	LookForward();
	m_recentFlags.m_0014 = true;
	m_recentFlags.m_0020 = 0;
	ClearEvents(m_events);
	m_nextBallState.m_isClipped = false;
	g_Oberon.MoveAlpoToHere(*this, -1);
}

void PetSprite::SwitchToNewEnvironment()
{
	if (m_internals.m_isBehindPetDoor) {
		EnterBackyard();
		return;
	}
	ResetPet();
	m_internals.m_0b00 = GetHaulToPoint();
	XTPoint<int> place;
	place.x = g_ShlGlobals->m_screen.left - 500;
	place.y = rand2(g_Oberon.m_0004->GetHorizonAt(MakePoint(g_ShlGlobals->m_screen.left, g_ShlGlobals->m_screen.top)),
		g_ShlGlobals->m_screen.bottom);
	SetDrawPoint(place);
	m_recentFlags.m_001c = 14;
}

void PetSprite::InitNewPetSprite(int percentFemale)
{
	m_petzInfo->m_0008 = rand2(1, 3);
	m_petzInfo->m_000c = 10;
	m_petzInfo->m_0010 = 10;
	m_petzInfo->m_0014 = 1;
	m_petzInfo->m_0018 = 10;
	m_petzInfo->m_001c = rand2(30, 50);
	m_petzInfo->m_0028 = rand2(80, 100);
	m_petzInfo->m_0020 = 101;
	m_petzInfo->m_0024 = 101;
	InitPersonalityBiorhythms();
	InitTrickMemory();
	m_petzInfo->m_002c = false;
	time_t now = time(0);
	m_petzInfo->m_0030 = now;
	now = time(0);
	m_petzInfo->m_0034 = now;
	m_petzInfo->m_0038 = 0;
	now = time(0);
	m_petzInfo->m_003c = now;
	m_petzInfo->m_0040 = 0;
	m_petzInfo->m_0044 = 0;
	m_petzInfo->m_0048 = 0;
	m_petzInfo->m_0004 = false;
	PetSavedColorInfo &colors = GetColors(m_petzInfo);
	colors.m_isSet = colors.m_isChanged = false;
	m_petzInfo->m_5bb78 = new VeterinaryHistory;
	m_petzInfo->m_5bb7c = new AssociationMatrix;
	m_petzInfo->m_5bb94 = 0;
	m_petzInfo->m_5bba0 = percentChance(percentFemale);
	m_petzInfo->m_5bba1 = false;
	if (!m_petzInfo->m_isDependent) {
		if (GetLnzInfo(m_petzInfo).m_now.m_forceToFemale)
			m_petzInfo->m_5bba0 = true;
		if (GetLnzInfo(m_petzInfo).m_now.m_forceToMale)
			m_petzInfo->m_5bba0 = false;
	}
	m_petzInfo->m_5bbbc = rand2(100000, 999999);
	m_petzInfo->m_5bbc0 = 0;
	m_petzInfo->m_5bbc4 = 0;
	m_petzInfo->m_5bbc8 = false;
	m_petzInfo->m_5bbf0 = 0;
}

void PetSprite::LoadPetzInfo(int percentFemale)
{
	int index = GetMyAdoptedPetIndex(false);
	if (index == -1) {
		InitNewPetSprite(percentFemale);
		m_petzInfo->m_004c = GetLnzInfo(m_petzInfo).m_now.GetRandSeed();
	} else
		m_petzInfo = PetzInfo::s_AdoptedPetPetzInfo[index];
	m_ballz->LoadChangedColors(GetColors(m_petzInfo));
}

Filmstrip &PetSprite::GetCaseIcon() const
{
	if (GetIsCatz()) {
		if (m_petzInfo->m_5bba0)
			return *g_Case->m_catFemale;
		return *g_Case->m_catMale;
	}
	if (m_petzInfo->m_5bba0)
		return *g_Case->m_dogFemale;
	return *g_Case->m_dogMale;
}

Filmstrip &PetSprite::GetAdptIcon() const
{
	if (GetIsCatz()) {
		if (m_petzInfo->m_5bba0)
			return *g_Adpt->m_3d10;
		return *g_Adpt->m_3d14;
	}
	if (m_petzInfo->m_5bba0)
		return *g_Adpt->m_3d18;
	return *g_Adpt->m_3d1c;
}

bool PetSprite::IsOffspringDue() const
{
	time_t now = time(0);
	return (int)(difftime(now, m_petzInfo->m_5bb94) / 86400.0) >= 2;
}

PetSprite *PetSprite::DeliverOffspring()
{
	LoadInfo info = DownloadInfo::GetClassLoadInfo((ELoadType)m_loadInfo.m_type, m_petzInfo->m_5bb90->m_breed);
	PetSprite *baby = NewPet(info.m_displayName, info.m_count);
	if (baby) {
		baby->m_petzInfo->m_5bb88 = m_petzInfo->m_5bb8c;
		baby->m_petzInfo->m_5bba4 = m_petzInfo->m_5bb90;
		GetLnzInfo(baby->m_petzInfo).StreamIn(*m_petzInfo->m_5bb9c);
		baby->m_petzInfo->m_004c = m_petzInfo->m_5bb9c->GetSeed();
		m_petzInfo->m_5bb8c = 0;
		m_petzInfo->m_5bb90 = 0;
		SafeDelete(m_petzInfo->m_5bb9c);
		m_petzInfo->m_5bb94 = 0;
		baby->m_petzInfo->m_5bb80 = baby->m_petzInfo->m_5bb88->CreateSpriteAttitudes();
		baby->m_petzInfo->m_5bb84 = baby->m_petzInfo->m_5bb88->CreateBehaviorAttitudes();
		info.m_guid = baby->m_petzInfo->m_5bba4->m_id;
		info.m_id = GetNewSessionID(3000);

		// a name that no file and no other pet has: that of the breed and a number
		char breed[MAX_PATH], name[MAX_PATH];
		strcpy(breed, info.m_file);
		int n = 2;
		while (true) {
			sprintf(name, "\\Adopted Petz\\%s%d.pet", breed, n);
			FILE *file = fopen(name, "rb");
			if (file) {
				fclose(file);
				n++;
				continue;
			}
			sprintf(name, "%s%d", breed, n);
			for (int i = 0; i < PetzInfo::s_AdoptedPetLoadInfo.GetSize(); i++)
				if (_stricmp(name, PetzInfo::s_AdoptedPetLoadInfo[i].m_file) == 0)
					break;
			if (i == PetzInfo::s_AdoptedPetLoadInfo.GetSize())
				break;
			n++;
		}
		strcpy(info.m_file, name);
		baby->m_petzInfo->m_5bba4->SetName(info.m_file);
		baby->m_petzInfo->m_5bba4->SetAdopter(g_ShlGlobals->m_userName);
		baby->m_petzInfo->m_5bba4->SetBorn(XTimestamp());
		baby->m_petzInfo->m_isDependent = true;
		LoadInfo &added = PetzInfo::s_AdoptedPetLoadInfo.Append(info);
		PetzInfo::s_AdoptedPetPetzInfo.Append(baby->m_petzInfo);
		baby->InitNewPetSprite(50);
		baby->InitBreedSprite(added, false);
		baby->m_petzInfo->m_5bba0 = m_petzInfo->m_5bb98;
		baby->m_internals.m_009d = true;
		m_petzInfo->m_5bb98 = false;
		m_petzInfo->m_004c = GetLnzInfo(m_petzInfo).m_now.GetRandSeed();
		m_petzInfo->m_5bbf4 = XTSmartPtr<PetzInfo *>(baby->m_petzInfo);
		PetzInfo::UpdatePetsStuff();
		baby->CreateHeadShot((ColorTypes)0xf3);
		VoiceRec::s_Self->DefinePetNameVocabulary();
		int index = baby->GetMyAdoptedPetIndex(true);
		if (g_PetzApp.m_drawing) {
			ShellRequest request(10);
			request.m_8 = index;
			g_PetzApp.m_commands.Push(request);
		} else
			PostMessage(g_ShlGlobals->m_window, 0x864, 0x84a50000, index);
	}
	return baby;
}

// guessed; that it is a function in place is supported by the registers of Mate
static inline bool IsFemale(const PetSprite &pet) { return pet.m_petzInfo->m_5bba0; }

bool PetSprite::Mate(const PetSprite &one, PetSprite &other)
{
	bool isMated = false;
	if (one.GetAdjValue((EAdj)1) == other.GetAdjValue((EAdj)1) && (one.GetIsDogz() || one.GetIsCatz())
		&& (other.GetIsDogz() || other.GetIsCatz()) && IsFemale(one) != IsFemale(other)
		&& !one.m_petzInfo->m_5bba1 && !other.m_petzInfo->m_5bba1
		&& one.GetIsAtBreedableAge() && other.GetIsAtBreedableAge()) {
		PetSprite *mother, *father;
		if (one.m_petzInfo->m_5bba0) {
			mother = (PetSprite *)&one;
			father = &other;
		} else {
			mother = &other;
			father = (PetSprite *)&one;
		}
		if (!mother->m_petzInfo->m_5bb8c && mother->m_internals.m_dependentID == -1) {
			try {
				pfvector<Chromosome *, const char *> fromFather;
				father->m_petzInfo->m_5bb88->GetGamete(fromFather);
				pfvector<Chromosome *, const char *> fromMother;
				mother->m_petzInfo->m_5bb88->GetGamete(fromMother);
				Genome *genome = new Genome(fromMother, fromFather);
				fromFather.DeletePointers();
				fromFather.SetNull();
				fromMother.DeletePointers();
				fromMother.SetNull();
				mother->m_petzInfo->m_5bb8c = genome;
				mother->m_petzInfo->m_5bb98 = mother->percentChance(50);
				time_t now = time(0);
				mother->m_petzInfo->m_5bb94 = now;
				LnzInfo *looks = new LnzInfo;
				mother->m_petzInfo->m_5bb9c = looks;
				mystring breed;
				bool isPurebred;
				mother->m_petzInfo->m_5bb9c->Mate(*mother, *father, isPurebred, breed);
				AncestryInfo *child = new AncestryInfo(mother->m_petzInfo->m_5bb98, isPurebred);
				XGUID id;
				id.MakeGUID();
				child->m_id = id;
				child->SetBreed(breed);
				child->AdoptMother(child->CloneAncestry(*mother->m_petzInfo->m_5bba4));
				child->AdoptFather(child->CloneAncestry(*father->m_petzInfo->m_5bba4));
				mother->m_petzInfo->m_5bb90 = child;
				father->m_petzInfo->m_5bb78->Record('MATE', 1, 60);
				mother->m_petzInfo->m_5bb78->Record('MATE', 1, 60);
				isMated = mother->SavePetToDisk();
				if (!isMated) {
					SafeDelete(mother->m_petzInfo->m_5bb8c);
					SafeDelete(mother->m_petzInfo->m_5bb9c);
				}
			} catch (ErrorType) {
				SafeDelete(mother->m_petzInfo->m_5bb90);
				SafeDelete(mother->m_petzInfo->m_5bb9c);
				SafeDelete(mother->m_petzInfo->m_5bb8c);
				ErrorType error = XApex::theirError;
#line 923
				PETZ_THROW(error);
			}
			if (isMated) {
				g_ShlGlobals->m_conceptions++;
				g_DataFile.SetInstData("Number Conceptions", &g_ShlGlobals->m_conceptions, sizeof(int), REG_BINARY);
			}
		}
	}
	return isMated;
}

bool PetSprite::SavePetToDisk() const
{
	bool isSaved = false;
	if (g_ShlGlobals && !g_ShlGlobals->m_30)
		return false;
	if (m_loadInfo.m_flags & 0x200)
		return false;
	if (!g_ShlGlobals || !g_ShlGlobals->m_2c)
		return false;
	int index = GetMyAdoptedPetIndex(true);
	if (index >= 0) {
		if (DirSpyTask::g_MonitorPetDir)
			DirSpyTask::g_MonitorPetDir->Lock();
		isSaved = PetzInfo::SaveAnAdoptedPet(PetzInfo::s_AdoptedPetLoadInfo[index], *PetzInfo::s_AdoptedPetPetzInfo[index], true);
		if (DirSpyTask::g_MonitorPetDir)
			DirSpyTask::g_MonitorPetDir->Unlock(true);
	}
	return isSaved;
}

void PetSprite::SavePetzInfo(bool isForced)
{
	if (g_ShlGlobals && !g_ShlGlobals->m_30)
		return;
	if (m_loadInfo.m_flags & 0x200)
		return;
	if (!isForced && (!g_ShlGlobals || !g_ShlGlobals->m_2c))
		return;
	int id = m_loadInfo.m_id;
	if (id >= 3000 && id <= 3999) {
		time_t now = time(0);
		m_petzInfo->m_0048 = now;
		for (int i = 0; i < 9; i++)
			BIORHYTHM(i).SetVal(GetPetBiorhythm2(this, (PetBiorhythm)i));
		m_ballz->SaveChangedColors(GetColors(m_petzInfo));
		int index = GetMyAdoptedPetIndex(false);
		if (index != -1)
			PetzInfo::s_AdoptedPetPetzInfo[index] = m_petzInfo;
	}
}

void PetSprite::ResetStack(ResetType type, int n)
{
	m_fudgers[31].Reset();
	ScriptSprite::ResetStack(type, n);
}

bool PetSprite::AmIAnAdultToYou(AlpoSprite *sprite) const
{
	return GetPetBiorhythm2(this, (PetBiorhythm)8) >= 50 && GetPetBiorhythm2(sprite, (PetBiorhythm)8) <= 30;
}

bool PetSprite::AmIAChildToYou(AlpoSprite *sprite) const
{
	if (!IsThisAPet(sprite))
		return false;
	return ((PetSprite *)sprite)->AmIAnAdultToYou((AlpoSprite *)this);
}

bool PetSprite::AmIYourChild(PetSprite &pet) const
{
	AncestryInfo *parent = pet.m_petzInfo->m_5bba0 ? m_petzInfo->m_5bba4->m_mother : m_petzInfo->m_5bba4->m_father;
	if (parent)
		return parent->m_id == pet.m_petzInfo->m_5bba4->m_id;
	return false;
}

bool PetSprite::AmIYourParent(PetSprite &pet) const
{
	AncestryInfo *parent = m_petzInfo->m_5bba0 ? pet.m_petzInfo->m_5bba4->m_mother : pet.m_petzInfo->m_5bba4->m_father;
	if (parent)
		return parent->m_id == m_petzInfo->m_5bba4->m_id;
	return false;
}

bool PetSprite::AmIOlderThanYou(AlpoSprite *sprite) const
{
	return GetPetBiorhythm2(this, (PetBiorhythm)8) >= 50 && GetPetBiorhythm2(sprite, (PetBiorhythm)8) <= 30;
}

bool PetSprite::AmIYoungerThanYou(AlpoSprite *sprite) const
{
	return GetPetBiorhythm2(this, (PetBiorhythm)8) <= 30 && GetPetBiorhythm2(sprite, (PetBiorhythm)8) >= 50;
}

bool PetSprite::PutUtilityAtMouseHole()
{
	const pfvector_safe<Sprite_Lair *> &lairs = g_Oberon.m_0004->GetLairList();
	int n = lairs.GetSize();
	if (g_ShlGlobals && g_ShlGlobals->m_2b)
		return false;
	if (n > 0) {
		int i = Rand(n);
		XTRect<int, long> r = ((AlpoSprite *)lairs[i])->GetDrawRect();
		XTPoint<int> p = r.GetCenter();
		p.y = g_Oberon.m_0004->GetHorizonAt(p) + 1;
		if (g_ShlGlobals->m_screen.Contains(p)) {
			m_4ae4->SetDrawPoint(p);
			return true;
		}
	}
	return false;
}

bool PetSprite::GetPointNearMouseHole(XTPoint<int> *place)
{
	*place = m_4ae4->GetDrawPoint();
	XTPoint<int> hole = *place;
	place->y += 50;
	int left = hole.x - g_ShlGlobals->m_screen.left;
	int right = g_ShlGlobals->m_screen.right - hole.x;
	int away = m_internals.m_0000 * 3;
	if (left > away && right > away) {
		place->x = PickFrom2(away, -away) + hole.x;
		return true;
	}
	if (left > away) {
		place->x = hole.x - away;
		return true;
	}
	if (right > away) {
		place->x = away + hole.x;
		return true;
	}
	return false;
}

// guessed: two small functions in place are needed here, what they are is not known
static inline MouseSprite *ToMouse(AlpoSprite *sprite) { return (MouseSprite *)sprite; }
static inline int GetState(const MouseSprite *mouse) { return mouse->m_state; }

bool PetSprite::AreAnyMiceOut(bool orPeeping)
{
	pfvector<AlpoSprite *, const char *> mice(5);
	int n = GetAlpoList(*g_Oberon.m_0004, mice, MiceMatch(eMatchAll), 0);
	for (int i = 0; i < n; i++) {
		int state = GetState(ToMouse(mice[i]));
		if (orPeeping) {
			if (state != 1 && state != 2)
				return true;
		} else if (state != 1)
			return true;
	}
	return false;
}

int PetSprite::DetermineDistance(XTPoint<int> a, XTPoint<int> b)
{
	int x = abs(a.x - b.x);
	int y = abs(a.y - b.y);
	return _fround(sqrt((unsigned int)(x * x + y * y)));
}

// what it may carry to its hoard: a toy from the shelf, or one that lies far enough away from it
AlpoSprite *PetSprite::GetHoardingSprite()
{
	pfvector<AlpoSprite *, const char *> toys, good;
	int n = 0;
	AdjMatch match(eMatchAll);
	match.Append((EAdj)0, eTestEqual, 6);
	match.Append((EAdj)2, eTestNotEqual, 27);
	match.Append((EAdj)2, eTestNotEqual, 16);
	match.Append((EAdj)8, eTestAtMost, 99);
	if (IsShelfHere0() && percentChance(50))
		n = g_Case->GetHostList(toys, match, 0);
	int count = 0;
	for (int i = 0; i < n; i++) {
		if (!IsSpriteInStrongContainer1(toys[i])) {
			good.Append(toys[i]);
			count++;
		}
	}
	if (count > 0)
		return good[Rand(count)];
	toys.SetNull();
	n = GetAlpoList(*g_Oberon.m_0004, toys, match, 0);
	count = 0;
	for (i = 0; i < n; i++) {
		if (DetermineDistance(GetSpriteLocation1(toys[i]), m_internals.m_0b00) > cHaulDistance) {
			good.Append(toys[i]);
			count++;
		}
	}
	if (count <= 0)
		return 0;
	return good[Rand(count)];
}

// a place by chance, not nearer to the edge than that
XTPoint<int> PetSprite::GetHaulToPoint()
{
	int x = Random() % (Width(GetScreen()) - 100) + GetScreen().left + 50;
	int y = Random() % (Height(GetScreen()) - 100) + GetScreen().top + 50;
	return MakePoint(x, y);
}

bool PetSprite::InMySnubCone(AlpoSprite *sprite)
{
	XTPoint<int> there = GetSpriteLocation1(sprite);
	XTPoint<int> here = GetSpriteLocation1(this);
	int angle = PtToPtAngle(&here, &there);
	if (angle == 0x7fff)
		angle = 0;
	int turn = Abs(NormalizeAngleFunc(GetSpriteRotation1(this) - angle));
	return GetDistanceToSprite1(sprite) < m_internals.m_0000 * 2 && turn <= 32;
}

void PetSprite::KnockRandomToyOffShelf()
{
	if (!IsShelfHere0())
		return;
	ResetStack((ResetType)2, 5);
	SupressNextAutoTransition();
	int angle = GetSpriteRotation1(this);
	if (angle > 0 && angle < 75)
		m_fudgers[0].SetFudgerNow(rand2(90, 100));
	else if (angle < 0 && angle > -75)
		m_fudgers[0].SetFudgerNow(rand2(-100, -90));
	XTPoint<int> push;
	push.x = push.y = 0;
	ProjectPoint(&push, GetSpriteRotation1(this), 25);
	g_Case->SetVelocity(push);
	g_Case->PlaySoundIndex(Rand(7) + 5, false, 100, 0, 0);
	pfvector<XTSmartPtr<AlpoSprite *>, const char *> toys;
	int n = GetAllToys(true, 0, toys, true, false);
	bool isDone = false;
	for (int i = 0; i < n && !isDone; i++) {
		if (toys[i] && percentChance(90) && toys[i]->GetHostSprite() == g_Case && !IsShelfMinimized0()) {
			g_Oberon.MoveAlpoToHere(*toys[i], -1);
			int x = PickFrom2(rand2(-50, -35), rand2(35, 50));
			int y = PickFrom2(rand2(-50, -35), rand2(35, 50));
			toys[i]->SetVelocity(MakePoint(x, y));
			toys[i]->SetUsed(this);
			isDone = true;
		}
	}
}

// guessed: as in AlpoSprite.cpp
static inline Area *GetHostArea(const AlpoSprite *sprite) { return sprite->m_host ? dynamic_cast<Area *>((Host *)sprite->m_host) : 0; }
// guessed: the angle from one point to another
static inline float AngleBetween(XTPoint<int> from, XTPoint<int> to)
{
	return to.y - from.y == 0 && to.x - from.x == 0 ? 0 : atan2f(to.y - from.y, to.x - from.x);
}

void PetSprite::BumpNearbyToys()
{
	pfvector<XTSmartPtr<AlpoSprite *>, const char *> toys;
	int n = GetAllToys(true, 0, toys, true, false);
	for (int i = 0; i < n; i++) {
		if (toys[i] && GetDistanceToSprite1(toys[i]) < 100 && GetHostArea(toys[i]) && toys[i]->GetGrabable()) {
			XTPoint<int> there = GetSpriteLocation1(toys[i]);
			XTPoint<int> here = GetSpriteLocation1(this);
			toys[i]->SetAngle(AngleBetween(here, there));
			toys[i]->SetSpeed(5);
			toys[i]->SetUsed(this);
		}
	}
}

AlpoSprite *PetSprite::GetCloseToy(AlpoSprite *notThis)
{
	pfvector<XTSmartPtr<AlpoSprite *>, const char *> toys;
	int n = GetAllToys(true, 0, toys, true, false);
	int near2 = (int)(m_internals.m_0000 * 2.0);
	bool isFound = false;
	for (int i = 0; i < n; i++) {
		if (!IsSpriteInStrongContainer1(toys[i]) && !GetSpriteHoldingSprite1(toys[i])) {
			if (GetHostArea(toys[i]) && GetDistanceToSprite1(toys[i]) <= near2 && percentChance(90))
				isFound = true;
			if (toys[i]->GetAdjValue((EAdj)8) == 100)
				isFound = false;
			if (isFound) {
				if (toys[i] == notThis)
					isFound = false;
				else
					return toys[i];
			}
		}
	}
	return 0;
}

// guessed: with four small calls here more of it comes out as in the exe
static inline const XTRect<int, long> &GetBounds(const Ledge *ledge) { return ledge->m_bounds; }

XTSmartPtr<Ledge *> PetSprite::GetLedgeNearby()
{
	XTSmartPtr<Ledge *> none;
	pfvector<XTSmartPtr<Ledge *>, const char *> ledges;
	g_Oberon.m_0004->GetLedgeList(ledges, false, false);
	XTPoint<int> a = GetUBallPoint((UBall)6);
	XTPoint<int> b = GetUBallPoint((UBall)8);
	for (int i = 0; i < ledges.GetSize(); i++) {
		int left = GetBounds(ledges[i]).left - 20;
		int right = GetBounds(ledges[i]).right + 20;
		int top = GetBounds(ledges[i]).top - 150;
		int bottom = GetBounds(ledges[i]).top;
		if (a.x > left && a.x < right && b.x > left && b.x < right && b.y > top && b.y < bottom)
			return ledges[i];
	}
	return none;
}

void PetSprite::HandleLedgeHasMoved(const Ledge &ledge)
{
	if (m_state == 47 && m_activities.m_onLedge->m_bounds == ledge.m_bounds)
		HandleLedgeMoveDuringJump();
	else if (m_state == 48 && m_activities.m_onLedge->m_bounds == ledge.m_bounds)
		HandleLedgeMoveWhenOnLedge();
}

bool PetSprite::CarryBaby()
{
	short id = GetDependentID();
	PetSprite *baby = g_Oberon.FindPet(id);
	if (id != -1 && baby) {
		XTPoint<int> place = GetUBallPoint((UBall)3);
		baby->SetDrawPoint(place);
		if (IsSafeToAttachSprite(baby, m_3cc8, 30)) {
			AttachSprite(baby, m_3cc8, (E3DToyAttach)0, baby->AmICatlike() ? 36 : 54, 0, true, (EStackMode)0);
			SetPetIAmCarrying(baby);
			return true;
		}
	}
	return false;
}

// Guessed names. Both filters call SetN but inline _copy, including the link assignments.
// With ordinary vector assignment VC6 does the opposite and emits _copy here ahead of Match.cpp.
typedef pfvector<XTSmartPtr<AlpoSprite *>, const char *> SpriteList;

static inline void ResizeSprites(SpriteList &to, int size)
{
	to.SetN(size);
}

static inline void CopySprites(SpriteList &to, const SpriteList &from)
{
	ResizeSprites(to, from.GetSize());
	to._copy(to.m_data, from.m_data, to.m_size);
}

int PetSprite::RemoveSpritesWeDontKnowAbout(SpriteList &sprites)
{
	SpriteList keep;
	bool removed = false;
	for (int i = 0; i < sprites.GetSize(); i++)
		if (m_personality->DoIKnowOfSprite(sprites[i]))
			keep.Append(sprites[i]);
		else
			removed = true;
	if (removed) CopySprites(sprites, keep);
	return sprites.GetSize();
}

int PetSprite::RemoveRootedSprites(SpriteList &sprites)
{
	SpriteList keep;
	bool removed = false;
	for (int i = 0; i < sprites.GetSize(); i++)
		if (!sprites[i]->GetRooted())
			keep.Append(sprites[i]);
		else
			removed = true;
	if (removed) CopySprites(sprites, keep);
	return sprites.GetSize();
}

bool PetSprite::GetOkToBeGrabbed()
{
	if (m_state == 12)
		return percentChance(10);
	if (m_state == 65)
		return percentChance(20);
	return true;
}

// guessed: how strong a trait is, in numbers; names of the levels not known
static inline int GetLevel(TraitLevel level)
{
	int value = 0;
	switch (level) {
	case 0: value = 0; break;
	case 1: value = rand2(0, 20); break;
	case 2: value = rand2(30, 70); break;
	case 3: value = rand2(80, 100); break;
	case 4: value = 50; break;
	case 5: value = 100; break;
	case 6: value = rand2(0, 100); break;
	}
	return value;
}

void PetSprite::EZSetGeneGoalTrait(Genome &genome, BehaviorTrait trait, TraitLevel level)
{
	int value = GetLevel(level);
	genome.m_first[1]->m_alleles[trait] = Allele(value, rand2(0, 50), 100, 0, 0);
	genome.m_second[1]->m_alleles[trait] = Allele(value, rand2(0, 50), 100, 0, 0);
}

void PetSprite::EZSetGeneSpriteTrait(Genome &genome, EAdj trait, TraitLevel level)
{
	int value = GetLevel(level);
	genome.m_first[0]->m_alleles[trait] = Allele(value, rand2(0, 50), 100, 1, 0);
	genome.m_second[0]->m_alleles[trait] = Allele(value, rand2(0, 50), 100, 1, 0);
}

// where a sprite was some pictures ago
XTRect<int, long> PetSprite::GetSpriteDrawRectLog(AlpoSprite *sprite, int ago)
{
	if (sprite->m_3ba4.GetSize() > ago)
		return sprite->m_3ba4[ago];
	return sprite->GetDrawRect();
}

XTPoint<int> PetSprite::GetSpriteDrawPointLog(AlpoSprite *sprite, int ago)
{
	if (sprite->m_3ba4.GetSize() > ago)
		return sprite->m_3ba4[ago].GetCenter();
	return sprite->GetDrawPoint();
}

void PetSprite::GetOffEdgePoint(CharacterSprite &sprite, XTPoint<int> &place) const
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	XTPoint<int> here = pet.GetSpriteLocation1(&pet);
	int middle = Width(g_ShlGlobals->m_screen) / 2 + g_ShlGlobals->m_screen.left;
	place.y = here.y;
	if (here.x < middle)
		place.x = g_ShlGlobals->m_screen.left - pet.m_internals.m_0000 * 2;
	else
		place.x = g_ShlGlobals->m_screen.right + pet.m_internals.m_0000 * 2;
}

void PetSprite::GetAnyOffEdgePoint(CharacterSprite &sprite, XTPoint<int> &place) const
{
	PetSprite &pet = dynamic_cast<PetSprite &>(sprite);
	XTPoint<int> here = pet.GetSpriteLocation1(&pet);
	place.y = here.y;
	if (percentChance(50))
		place.x = g_ShlGlobals->m_screen.left - pet.m_internals.m_0000 * 2;
	else
		place.x = g_ShlGlobals->m_screen.right + pet.m_internals.m_0000 * 2;
}

// What the mother is to do: for some of them more than one goal. That 10 runs on into 26 is so in the original.
void PetSprite::ILoveYouMom(PetGoalName goal)
{
	short id = m_internals.m_0afe;
	PetSprite *mother = g_Oberon.FindPet(id);
	mother->m_goalManager->DeleteAllGoalsBeyondIndex(-1, false);
	mother->DetachSprites(-1, 666);
	switch (goal) {
	case 29:
		mother->m_goalManager->AddGoal(GoalToken(29, 99, g_EmptySprite, this, 0, 463, -1));
		break;
	case 69:
		mother->m_goalManager->AddGoal(GoalToken(69, 99, g_EmptySprite, g_EmptySprite, 3, -1, -1));
		break;
	case 10:
		mother->m_goalManager->AddGoal(GoalToken(10, 99, g_EmptySprite, this, 0, 0, 0));
	case 26:
		mother->m_goalManager->AddGoal(GoalToken(10, 100, g_EmptySprite, this, 0, 1, -1));
		mother->m_goalManager->AddGoal(GoalToken(26, 99, g_EmptySprite, this, -1, -1, -1));
		break;
	default:
		mother->m_goalManager->AddGoal(GoalToken(35, 99, g_EmptySprite, this, -1, -1, -1));
		break;
	}
	mother->LookAtSprite1(this);
}
