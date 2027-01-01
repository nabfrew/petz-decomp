// A pet as a whole: how it is made and taken apart, what happens to it in every picture, its portrait.
#include "PetzCommon.h"
#include "XTimestamp.h"
#include "XStruct.h"
#include "DxSound.h"
#include "Sprites.h"
#include "Affinity.h"
#include "PetSprite.h"
#include "CatDogSprite.h"
#include "GlobalPetStateMachine.h"
#include "CharacterDebugManager.h"
#include "LnzInfo.h"
#include "Clothing.h"
#include "Genome.h"
#include "Personality.h"
#include "EmotionManager.h"
#include "GoalManager.h"
#include "StochasticsManager.h"
#include "SliderWindow.h"
#include "SBehaviorRegistry.h"
#include "VeterinaryInfo.h"
#include "CommentInfo.h"
#include "XDib.h"
#include "Sprite_Case.h"
#include "Sprite_Adpt.h"
#include "Sprite_Dirt.h"
#include "Sprite_Util.h"
#include "ToySprite.h"
#include "CursorSprite.h"
#include "Area.h"
#include "Oberon.h"
#include "ShlGlobals.h"
#include "SSvGlobals.h"
#include "PetzApp.h"

const int PetSprite::cHaulDistance = 150;

short GetNewSessionID(short id);	// AlpoSprite.cpp
AlpoSprite *GetAlpoBySessionID(short id);

// guessed, as in Utility.cpp; the calls that CreateHeadShot has left speak for it
static inline LnzInfo &GetLnzInfo(PetzInfo *info) { return info->m_lnzInfo; }

// guessed, as in AlpoSprite.cpp
static inline void SetUserStop(AlpoSprite *sprite) { AlpoSprite::s_UserStop = sprite; }
// guessed, as in StatesBasic.cpp
static inline int GetTargetBall(const PetSprite &pet) { return pet.m_3310; }

// guessed: the time is asked for before m_petzInfo
static inline void SetTime4(PetSprite &pet, int t) { pet.m_petzInfo->m_5bbc4 = t; }
static inline void SetTime0(PetSprite &pet, int t) { pet.m_petzInfo->m_5bbc0 = t; }

// guessed, as in Sprite_Cloc.cpp; that it is a function is shown by the call of GetSaveable in the destructor
static inline bool IsSaved(const AlpoSprite &sprite)
{
	return g_ShlGlobals && g_ShlGlobals->m_2c && g_ShlGlobals->m_30 && !g_SSvGlobals->m_10 && sprite.GetSaveable() && !(sprite.m_loadInfo.m_flags & 0x200);
}
// guessed, by ~PetSprite: nobody else points there. It may be a member of XTSmartPtr, but it does not stand in
// XDLink.h: one declaration more there, and BehaviorChromosome() in Genome.cpp no longer matches
template <class T> inline bool IsOnlyOne(const XTSmartPtr<T> &pointer)
{
	return pointer && pointer->GetNext() == (const XDLink *)&pointer && pointer->GetPrevious() == (const XDLink *)&pointer;
}

// guessed (a member Clear of EventList would do as well, but in its header it turns the order of the functions of
// object 192); that both are functions in place is likely, the vector's _destruct is called from them and not put in place
static inline void ClearEvents(EventList &events)
{
	events.m_events.SetNull();
	events.m_0c = false;
}

static inline void ClearPhrases(VoicePhraseHistory &phrases)
{
	phrases.m_phrases.SetNull();
}

#define BIORHYTHM(i) (m_petzInfo->m_biorhythms[i])

// the first byte of the picture itself behind its header and its 256 colours
static const int c_DibHeader = sizeof(BITMAPINFOHEADER) + 256 * sizeof(RGBQUAD);

// guessed; that CreateHeadShot has two functions in place of this kind is likely by what the inliner leaves as calls
static inline float GetFittingScale(const XTRect<int, long> &rect, const XTRect<int, long> &bounds)
{
	float scaleX = (float)rect.right / bounds.right;
	float scaleY = (float)rect.bottom / bounds.bottom;
	return min(scaleX, scaleY);
}

static inline void ScaleState(BallState &state, float scale)
{
	state.m_petScale = (int)(state.m_petScale * scale);
	state.m_ballScale = (int)(state.m_ballScale * scale);
}

void GlobalPetStateMachine::InitPetGlobalState(PetSprite *pet)
{
	m_pet = pet;
	LoadStateNames(3000, 2);
}

void GlobalPetStateMachine::NewState(PetGlobalState state)
{
	BaseNewState(state);
}

PetGlobalState GlobalPetStateMachine::GetState()
{
	return (PetGlobalState)m_state;
}

void GlobalPetStateMachine::Dispatch(bool, bool)
{
}

PetSprite::PetSprite()
{
	m_petzInfo = XTSmartPtr<PetzInfo *>(new PetzInfo);
	m_2d3a = true;
	m_3d4c = 0;
	m_sliderWindow = 0;
	m_watchWindow = 0;
	m_watchWindow2 = 0;
	m_goalManager = 0; m_emotionManager = 0; m_3c30 = 0; m_3d5c = 0;
	m_internals.m_pack = m_internals.m_0af4 = 'DEF ';
	m_personality = 0;
	m_4ad4 = 0; m_4ae4 = 0; m_4af4 = 0; m_4b04 = 0;
	m_activities.m_180 = 0;
	m_recentFlags.m_03 = false;
	m_recentFlags.m_0c = true;
}

PetSprite::~PetSprite()
{
	if (m_isFullyInitialized && m_internals.m_0afe != -1) {
		PetSprite *pet = g_Oberon.FindPet(m_internals.m_0afe);
		if (pet)
			delete pet;
	}
	if (IsSaved(*this) && m_isFullyInitialized) {
		if (g_ShlGlobals->m_2c8 == this) {
			XTSmartPtr<CharacterSprite *> other;
			if (GetOtherSuitablePet(other, (EChrz)-1))
				g_ShlGlobals->m_2c8 = other;
			else
				g_ShlGlobals->m_2c8 = 0;
		}
		if ((!g_ShlGlobals || g_ShlGlobals->m_30) && !GetIsDependent())
			CreateHeadShot(eColor0xF3);
		SavePetzInfo(false);
		if (!GetIsDependent())
			SavePetToDisk();
	}
	if (g_Adpt && GetHostArea(*g_Adpt) == g_Oberon.m_0004)
		g_Adpt->SetDirty(true);
	if (g_Case && GetHostArea(*g_Case) == g_Oberon.m_0004)
		g_Case->SetDirty(true);
	if (g_ShlGlobals->m_2c8 == this)
		g_ShlGlobals->m_2c8 = 0;
	DeleteObject(m_4af4);
	DeleteObject(m_4b04);
	DeleteObject(m_4ae4);
	DeleteObject(m_4ad4);
	SafeDelete(m_sliderWindow);
	SafeDelete(m_watchWindow2);
	SafeDelete(m_watchWindow);
	SafeDelete(m_3d4c);
	SafeDelete(m_goalManager);
	SafeDelete(m_emotionManager);
	SafeDelete(m_3c30);
	SafeDelete(m_3d5c);
	SafeDelete(m_personality);
	// the last one that knows it takes it along
	if (IsOnlyOne(m_petzInfo))
		DeleteObject(m_petzInfo);
	else if (m_petzInfo)
		GetLnzInfo(m_petzInfo).Init(this);
}

PetzInternals &PetzInternals::Init()
{
	m_0000 = 130;
	m_0004 = 70;
	m_isBehindPetDoor = false;
	m_000c = 0;
	m_isHostChar = m_isHostChar == true;
	m_0012 = -1;
	m_0014 = -1;
	m_0018 = 0;
	m_001c = 0;
	m_0020 = 0;
	m_trickToDo = -1;
	m_0028 = -1;
	m_002c = 0;
	m_0030 = false;
	m_0031 = false;
	m_0034 = 0;
	m_0038 = 0;
	m_003c = 70;
	m_0040 = -1;
	m_0044 = -1;
	m_0048.SetNull();
	m_0070 = 0;
	m_0074 = (UAction)0;
	m_0078 = (UAction)0;
	m_007c = 0;
	m_0080 = 0;
	m_0084 = 0;
	m_0088 = 0;
	m_008c = 0;
	m_0090 = 0;
	m_0094 = 42;
	m_purring = 0;
	m_009c = false;
	m_009d = false;
	m_00cc = 0;
	m_00d0 = false;
	m_00d1 = PercentChance(5);
	m_carriedBy = 0;
	m_carrying = 0;
	m_00f4 = 0;
	m_0104 = 0;
	m_0114 = 0;
	m_0124 = 0;
	m_0134.Init();
	m_0adc.SetNull();
	m_0ae8.SetNull();
	m_pack = m_0af4 = 'DEF ';
	m_dependentID = -1;
	m_0afe = -1;
	m_0b00.Set(0, 0);
	return *this;
}

void PetSprite::InitPetSprite(const LoadInfo &loadInfo, EChrz kind, char *linezName, char *scriptName, char *scriptPath,
	bool flag, int petzInfoIndex)
{
	m_internals.Init();
	m_internals.m_0012 = loadInfo.m_id;
	InitAlpoSprite(loadInfo, (EType)0);
	InitHost((EOpen)3, true, 1);
	m_recentFlags.m_0002 = flag;
	SetAdjValue((EAdj)1, kind);
	switch (kind) {
	case 0:
		SetAdjValue((EAdj)7, 16);
		break;
	case 1:
		SetAdjValue((EAdj)7, 18);
		break;
	}
	m_baskable = true;
	m_holeable = true;
	m_presable = true;
	m_3d4c = new GlobalPetStateMachine;
	m_3d4c->InitPetGlobalState(this);
	LoadStateNames(1000, 86);
	GetLnzInfo(m_petzInfo).Init(this);
	switch (kind) {
	case 0:
		InitScriptSprite("\\PtzFiles\\Cat\\", GetLnzInfo(m_petzInfo).m_now, "Cat", 0x4bec, (ScriptSpriteInitMode)0);
		break;
	case 1:
		InitScriptSprite("\\PtzFiles\\Dog\\", GetLnzInfo(m_petzInfo).m_now, "Dog", 0x4bec, (ScriptSpriteInitMode)0);
		break;
	}
	m_4ad4 = new Sprite_Util;
	m_4ad4->InitUtil(GetNewSessionID(4000), 0);
	m_4ae4 = new Sprite_Util;
	m_4ae4->InitUtil(GetNewSessionID(4000), 0);
	m_4af4 = new Sprite_Util;
	m_4af4->InitUtil(GetNewSessionID(4000), 0);
	m_fudgers[18].SetFudgerNow(m_nextBallState.m_petScale);
	m_fudgers[17].SetFudgerNow(m_nextBallState.m_ballScale);
	m_fudgers[1].SetDefaultAimRate(2000, 2, 90, 4);
	m_fudgers[2].SetDefaultAimRate(2000, 2, 90, 4);
	m_fudgers[3].SetDefaultAimRate(2000, 2, 90, 0);
	m_fudgers[4].SetDefaultAimRate(2000, 2, 90, 0);
	SetHeft(8);
	ResetLayeredAction(0);
	ResetLayeredAction(1);
	ResetLayeredAction(2);
	m_3048 = false;
	m_3ccc.x = Width(GetScreen()) / 2 + GetScreen().left;
	m_3ccc.y = Height(GetScreen()) / 2 + GetScreen().top;
	m_other = 0;
	m_second = 0;
	m_3cd4 = 0;
	m_locomote.m_goTo = 0;
	ResetLocomoteVariables0();
	ResetDockingVariables0();
	m_fudgers[43].SetFudgerNow(100);
	ResetPickUpVariables0();
	m_3dec[0] = 0;
	m_3dec[1] = 0;
	m_3dec[2] = 0;
	m_3dec[3] = 0;
	m_3dec[4] = 0;
	m_3dec[5] = 0;
	m_3dec[6] = 0;
	m_activities.m_edge = (EdgeName)0;
	m_recentFlags.m_0004 = false;
	m_recentFlags.m_0005 = false;
	m_recentFlags.m_0008 = false;
	m_recentFlags.m_0014 = true;
	m_recentFlags.m_0018 = 0;
	m_activities.m_002c = false;
	m_3cbc = -1;
	m_3cc0 = 0;
	m_activities.m_isWrestling = false;
	m_activities.m_004c = false;
	m_activities.m_0058 = false;
	m_activities.m_0060 = false;
	m_recentFlags.m_0006 = false;
	m_recentFlags.m_0007 = false;
	m_recentFlags.m_0000 = false;
	m_activities.m_isGoingToSleep = false;
	m_activities.m_0135 = false;
	m_activities.m_013c = false;
	m_activities.m_140 = 0;
	m_activities.m_150 = 0;
	m_recentFlags.m_0009 = false;
	m_recentFlags.m_000a = false;
	m_recentFlags.m_000b = false;
	m_recentFlags.m_0c = m_recentFlags.m_0c != false;
	m_recentFlags.m_001c = 0;
	m_recentFlags.m_0020 = 0;
	m_recentFlags.m_24 = XTSmartPtr<AlpoSprite *>(0);
	m_3ce8 = -1;
	m_internals.m_0b00 = GetHaulToPoint();
	m_recentFlags.m_10 = 0;
	LoadLinezFileStuff(linezName);
	m_fudgers[3].SetLowerLim(GetLnzInfo(m_petzInfo).m_now.m_headRotationMin);
	m_fudgers[3].SetUpperLim(GetLnzInfo(m_petzInfo).m_now.m_headRotationMax);
	m_fudgers[4].SetLowerLim(GetLnzInfo(m_petzInfo).m_now.m_headTiltMin);
	m_fudgers[4].SetUpperLim(GetLnzInfo(m_petzInfo).m_now.m_headTiltMax);
	LoadScripts(scriptName, scriptPath, 0, 0);
	LoadPetzInfo(petzInfoIndex);
	if (!m_petzInfo->m_5bb88) {
		m_petzInfo->m_5bb88 = new Genome;
		CreateGenome(*m_petzInfo->m_5bb88);
		m_petzInfo->m_5bb80 = m_petzInfo->m_5bb88->CreateSpriteAttitudes();
		m_petzInfo->m_5bb84 = m_petzInfo->m_5bb88->CreateBehaviorAttitudes();
	}
	if (!m_petzInfo->m_5bba8)
		m_petzInfo->m_5bba8 = new TextInfo;
	if (!m_petzInfo->m_5bbac)
		m_petzInfo->m_5bbac = new CommentInfo;
	if (!m_petzInfo->m_5bba4) {
		AncestryInfo *ancestry = new AncestryInfo(m_petzInfo->m_5bba0, true);
		ancestry->m_id = loadInfo.m_guid;
		ancestry->SetName(loadInfo.m_file);
		ancestry->SetBreed(loadInfo.m_baseName);
		ancestry->SetAdopter(m_petzInfo->m_5bba8->GetText());
		m_petzInfo->m_5bba4 = ancestry;
	}
	m_personality = new Personality(XTSmartPtr<AlpoSprite *>(this));
	LoadPetBiorhythms();
	ClearEvents(m_events);
	if (g_ShlGlobals->m_showGoals) {
		if (!m_watchWindow)
			m_watchWindow = new WatchWindow;
		m_watchWindow->InitWatchWindow(GetID(), -1);
	}
	m_goalManager = new GoalManager;
	m_goalManager->InitGoalManager(this);
	m_emotionManager = new EmotionManager;
	m_emotionManager->InitEmotions(this);
	m_3c30 = new StochasticsManager;
	m_3d5c = new CharacterDebugManager;
	m_3d5c->InitCharacterDebugManager(this);
	if (g_ShlGlobals->m_showEmotions) {
		if (!m_watchWindow2)
			m_watchWindow2 = new WatchWindow;
		if (m_watchWindow)
			m_watchWindow2->InitWatchWindow(GetID(), m_watchWindow->GetBottom());
		else
			m_watchWindow2->InitWatchWindow(GetID(), -1);
	}
	if (g_ShlGlobals->m_showSliderBrain) {
		if (!m_sliderWindow)
			m_sliderWindow = new SliderWindow;
		m_sliderWindow->InitSliderWindow(111, this, "Biorhythm Sliders");
	}
	m_4b78 = 0;
	if (!IsSaverOn())
		m_internals.m_isBehindPetDoor = true;
	m_3d4c->NewState((PetGlobalState)1);
	m_internals.m_0040 = BIORHYTHM(8).GetVal();
	UpdateLinezFileStuff();
	if (!m_personality->DoIKnowOfSprite(XTSmartPtr<AlpoSprite *>(this)))
		m_personality->LearnAboutSprite(XTSmartPtr<AlpoSprite *>(this));
	if (!m_personality->DoIKnowOfSprite(XTSmartPtr<AlpoSprite *>(g_CursorSprite)))
		m_personality->LearnAboutSprite(XTSmartPtr<AlpoSprite *>(g_CursorSprite));
	if (IsShelfHere0()) {
		if (!m_personality->DoIKnowOfSprite(XTSmartPtr<AlpoSprite *>(g_Case)))
			m_personality->LearnAboutSprite(XTSmartPtr<AlpoSprite *>(g_Case));
	}
	SetTime4(*this, time(0));
	SetTime0(*this, time(0));
	ClearPhrases(m_voicePhrases);
	InitDramaManager();
	m_petzInfo->m_5bbf0 = ComputeMatchmakerID();
	if (m_petzInfo->m_5bba0) {
		PetSprite *child = 0;
		bool isNew = false;
		if (m_petzInfo->m_5bb8c) {
			if (m_petzInfo->m_0004) {
				BIORHYTHM(2).Increment(400 / MapTraitToRange((BehaviorTrait)15, 50, 25));
				BIORHYTHM(0).Increment(250 / MapTraitToRange((BehaviorTrait)0, 50, 25));
			}
			if (IsOffspringDue()) {
				child = DeliverOffspring();
				if (child) {
					child->m_recentFlags.m_0c = false;
					isNew = true;
					BIORHYTHM(0).Decrement(20);
					BIORHYTHM(2).Decrement(50);
				}
			}
		} else if (m_petzInfo->m_5bbf4) {
			int i;
			for (i = 0; i < PetzInfo::s_AdoptedPetLoadInfo.m_size; i++) {
				RPC_STATUS status;
				if (UuidEqual((UUID *)&m_petzInfo->m_5bbf4->m_5bba4->m_id,
					(UUID *)&PetzInfo::s_AdoptedPetLoadInfo[i].m_guid, &status))
					break;
			}
			try {
				child = dynamic_cast<PetSprite *>(XDownload::DLLNew((ELoadType)0,
					PetzInfo::s_AdoptedPetLoadInfo[i].m_displayName, PetzInfo::s_AdoptedPetLoadInfo[i].m_count));
				DeleteObject(child->m_petzInfo);
				child->m_petzInfo = XTSmartPtr<PetzInfo *>(PetzInfo::s_AdoptedPetPetzInfo[i]);
				child->m_recentFlags.m_0c = false;
				child->InitBreedSprite(PetzInfo::s_AdoptedPetLoadInfo[i], false);
				child->CreateHeadShot(eColor0xF3);
			} catch (...) {
				delete child;
				throw;
			}
			if (child->m_petzInfo->m_biorhythms[8].GetVal() >= PetzInfo::GetJuvenileAge()) {
				child->m_internals.m_009d = false;
				child->m_recentFlags.m_0c = false;
				m_petzInfo->m_5bbf4 = XTSmartPtr<PetzInfo *>();
				m_internals.m_dependentID = -1;
				PetzInfo::s_AdoptedPetPetzInfo[i]->m_isDependent = false;
				PetzInfo::UpdatePetsStuff();
				CreateHeadShot(eColor0xF3);
				if (g_PetzApp.m_drawing) {
					int index = child->GetMyAdoptedPetIndex(true);
					ShellRequest request(11);
					request.m_8 = index;
					g_PetzApp.m_commands.Push(request);
				} else
					PostMessage(g_ShlGlobals->m_window, 0x865, 0x84a50000, child->GetMyAdoptedPetIndex(true));
				g_Case->FixIconList(this, child);
				SetShouldIBeDeleted(true);
				child = 0;
			} else {
				child->m_internals.m_009d = true;
				child->m_recentFlags.m_0c = true;
			}
		}
		if (child) {
			m_internals.m_dependentID = child->GetID();
			child->m_internals.m_0afe = GetID();
			if (isNew)
				CreateHeadShot(eColor0xF3);
			if (g_ShlGlobals->m_30 && g_ShlGlobals->m_shellMode)
				CarryBaby();
		}
	}
	g_Oberon.AddAlpo(*this);
	g_Oberon.MoveAlpoToHere(*this, -1);
	if (IsSaverOn()) {
		m_goalManager->SetProcessing(true);
		// it comes from outside of the screen
		XTPoint<int> place;
		if (percentChance(50)) {
			place.x = rand2(0, Width(GetScreen()));
			place.y = percentChance(95) ? -10000 : Height(GetScreen()) + 10000;
		} else {
			place.x = percentChance(50) ? -10000 : Width(GetScreen()) + 10000;
			place.y = rand2(0, Height(GetScreen()));
		}
		SetDrawPoint(place);
		m_3b7c = true;
		PushUAction((UAction)1);
		m_goalManager->AddGoal(GoalToken(96, 99, (AlpoSprite *)g_EmptySprite, (AlpoSprite *)g_EmptySprite, -1, -1, -1));
	} else {
		m_goalManager->SetProcessing(false);
		NewState((PetState)14);
	}
}

void PetSprite::RunClicks()
{
	XTPoint<int> mouse = g_ShlGlobals->m_mouse[0];
	XTRect<int, long> rect = GetDrawRect();
	Host::RunClicks();
	if (!GetGrabbing() && !s_UserGrab && !s_UserStop) {
		bool right = g_ShlGlobals->m_2da[0] && !g_ShlGlobals->m_2da[1];
		bool left = g_ShlGlobals->m_2d0[0] && !g_ShlGlobals->m_2d0[1];
		bool isUndressed = right && !left && g_Oberon.IsHere("Clothes Closet") && !m_internals.m_isBehindPetDoor;
		if (GetDrawRect().Contains(g_ShlGlobals->m_mouse[0])) {
			int ball = isUndressed ? m_ballz->HitTestForClothes(rect, m_nextBallState, mouse, 10)
				: m_ballz->HitTest(rect, m_nextBallState, mouse);
			if (ball >= 0) {
				if (GetHostArea(*this))
					SetUserStop(this);
				if (isUndressed) {
					ClothingSpec spec;
					if (GetLnzInfo(m_petzInfo).m_now.m_clothing->RemoveItemFromPet(*this, ball, spec)) {
						CreateHeadShot(eColor0xF3);
						const char *name = spec.GetToyDLLName();
						ToySprite *piece = dynamic_cast<ToySprite *>(XDownload::DLLNew((ELoadType)2, name, 0));
						if (piece) {
							PushEvent((EventName)16, piece, g_CursorSprite);
							piece->InitToy(true, 0);
							piece->SetGrabbing(g_CursorSprite, 0);
							piece->PlayFoleySound((EFoleySound)0, (EFlavor)-1);
							g_Oberon.MoveAlpoToHere(*piece, -1);
						}
					}
				}
				if (left && !m_internals.m_isBehindPetDoor && !m_internals.m_carriedBy
					&& (g_ShlGlobals->m_30 || m_state != 13)) {
					bool isBehind = m_3b70 == -30000;
					bool isOverCase = IsShelfHere0() && g_Case->GetIsInHere() && g_Case->GetDrawRect().Contains(GetDrawPoint());
					int size = m_nextBallState.m_petScale * 150 / GetLnzInfo(m_petzInfo).m_now.m_defaultScale1;
					rect.Set(0, 0, size, size);
					rect.SetCenter(m_ballz->GetBallPoint(&m_nextBallState, GetDrawRect(), MapFromUBall((UBall)2)));
					if (rect.Contains(mouse) && !(isBehind && isOverCase) && GetOkToBeGrabbed()) {
						SetGrabbing(g_CursorSprite, 0);
						NewState((PetState)9);
					}
				}
			}
		}
	}
	if (m_internals.m_carriedBy && m_state != 9)
		NewState((PetState)9);
}

void PetSprite::RunUpdate()
{
	AlpoSprite::RunUpdate();
	m_internals.m_0018++;
	m_recentFlags.m_0006 = false;
	m_recentFlags.m_0007 = false;
	m_internals.m_00cc--;
	if (m_internals.m_00cc < 0)
		m_internals.m_00cc = 0;
	if (m_internals.m_00d0) {
		m_internals.m_00d0 = false;
		HandleCatnipped(false);
	}
	if (m_recentFlags.m_000a && !g_ShlGlobals->m_2da[0])
		m_recentFlags.m_000a = false;
	if (m_recentFlags.m_24) {
		AlpoSprite *sprite = m_recentFlags.m_24;
		sprite->SetDepth(0, -1);
		m_recentFlags.m_24 = XTSmartPtr<AlpoSprite *>(0);
	}
	HandleEvents();
	if (m_recentFlags.m_001c > 0) {
		m_recentFlags.m_001c--;
		if (m_recentFlags.m_001c == 0 && CarryBaby())
			m_goalManager->AddGoal(GoalToken(10, 99, (AlpoSprite *)g_EmptySprite, GetAlpoBySessionID(GetDependentID()), 1, -1, -1));
	} else {
		HandleVoiceRecognition();
		HandleMiscEnvironment();
		HandleMiscLayering();
		HandleSocialAwareness();
		HandleUserTugging();
		HandlePetting();
		HandleBiorhythms();
		HandleEvents();
		m_emotionManager->UpdateEmotions();
		m_goalManager->UpdateGoals();
		m_3d4c->UpdateState();
		UpdateState();
		HandleCaseZSort();
		if (m_sliderWindow)
			m_sliderWindow->UpdateSliders();
		UpdateShiftSprite();
		ToySprite3D *toy = (ToySprite3D *)(ScriptSprite *)m_3300;
		if (toy && toy->GetAdjValue((EAdj)0) == 6 && toy->GetAdjValue((EAdj)5) == 100) {
			bool isNow = m_state != 24 && m_state != 27;
			bool isWithHead = GetTargetBall(*this) == MapFromUBall((UBall)3);
			toy->AlignToPet(this, isNow, isWithHead, m_activities.m_002c);
		}
		m_recentFlags.m_0000 = false;
	}
}

void PetSprite::NewState(PetState state)
{
	BaseNewState(state);
	if (state != 9 && state != 10 && state != 17 && state != 34
		&& (m_nextBallState.m_rotation.GetTilt() || m_nextBallState.m_rotation.GetRoll())) {
		dprintf("###NOTE:  Doing extra special tilt/roll reset");
		SetSwingSprite(0);
		if (m_nextBallState.m_rotation.GetTilt()) {
			m_fudgers[2].SetupAlign(0);
			m_fudgers[2].AlignOverStepsGo(5);
		}
		if (m_nextBallState.m_rotation.GetRoll()) {
			m_fudgers[1].SetupAlign(0);
			m_fudgers[1].AlignOverStepsGo(5);
		}
	}
}

void PetSprite::Dispatch(bool isNew, bool isLeaving)
{
	SBehaviorRegistry::DispatchState(*this, isNew, isLeaving, MapState((PetState)m_state));
}

PetState PetSprite::MapState(PetState state) const
{
	return state;
}

void PetSprite::Draw(XTRect<int, long> *a, XTRect<int, long> *b, XDrawPort *port, EStackDraw mode)
{
	if (m_recentFlags.m_0c || (m_state != 14 && m_state != 72))
		ScriptSprite::Draw(a, b, port, mode);
}

void PetSprite::DebugDump()
{
	dprintf("+++++++++++++++++++++++++++");
	dprintf("Petsprite DebugDump() Begin");
	dprintf("+++++++++++++++++++++++++++");
	try {
		if (m_goalManager->GetActiveGoalToken()->m_plan.m_index < 0 || m_goalManager->GetActiveGoalToken()->m_plan.m_index > 111) {
			dprintf("debug dump value out of range");
			return;
		}
		dprintf("%s: %d  Plan: %s step %d", m_loadInfo.m_file, GetID(),
			GetPlanStringName(m_goalManager->GetActiveGoalToken()->m_plan.m_index),
			m_goalManager->GetActiveGoalToken()->m_plan.m_step / 4 + 1);
		for (int i = 0; i < 10; i++) {
			if (m_goalManager->GetGoal(i).m_index != -1)
				dprintf("Goal: %d Priority: (%d) GoalNameString: %s Interest: %s with Interactor: %s", i, m_goalManager->GetGoal(i).m_38, GetGoalStringName(m_goalManager->GetGoal(i).m_index),
					m_goalManager->GetGoal(i).m_first->m_loadInfo.m_file, m_goalManager->GetGoal(i).m_second->m_loadInfo.m_file);
		}
		dprintf("=======================");
		dprintf("Petsprite DebugDump End");
		dprintf("=======================");
	} catch (...) {
		dprintf("DEBUG DUMP FAILED BECAUSE OF ERROR");
	}
}

bool PetSprite::PopScript(int *command)
{
	if (m_internals.m_0014 == g_ShlGlobals->m_360)
		return true;
	*command = ScriptSprite::PopScript();
	if (!(*command & 1))
		m_internals.m_0014 = g_ShlGlobals->m_360;
	return false;
}

void PetSprite::CreateHeadShot(ColorTypes)
{
	BallState state = GetLnzInfo(m_petzInfo).m_now.m_ballState;
	XTRect<int, long> rect;
	rect.Set(0, 0, 108, 80);
	state.m_petScale = GetLnzInfo(m_petzInfo).m_now.m_defaultScale1;
	state.m_ballScale = GetLnzInfo(m_petzInfo).m_now.m_defaultScale2;
	m_ballz->GetCartesianCoordinates(&state);
	XTRect<int, long> bounds = state.m_bounds;
	bounds.ZeroBase();
	float scale = GetFittingScale(rect, bounds);
	ScaleState(state, scale);
	m_ballz->GetCartesianCoordinates(&state);
	bounds = state.m_bounds;
	rect.CenterOn(bounds);
	m_ballz->m_isZOrderNew = true;
	SafeDelete(m_petzInfo->m_picture);
	m_petzInfo->m_picture = new XDib;
	HANDLE dib = m_ballz->Snapshot(&state, &bounds, &rect, 0xfd, 0, 0);
	if (m_internals.m_dependentID != -1) {
		// its child is put in a corner
		int width = Width(rect);
		int height = Height(rect);
		int line = (width & 3) + width;
		PetSprite *child = dynamic_cast<PetSprite *>((AlpoSprite *)g_Oberon.FindPet(m_internals.m_dependentID));
		rect.Set(0, 0, 72, 53);
		state = GetLnzInfo(child->m_petzInfo).m_now.m_ballState;
		state.m_petScale = GetLnzInfo(child->m_petzInfo).m_now.m_defaultScale1;
		state.m_ballScale = GetLnzInfo(child->m_petzInfo).m_now.m_defaultScale2;
		child->m_ballz->GetCartesianCoordinates(&state);
		bounds = state.m_bounds;
		bounds.ZeroBase();
		float scale = GetFittingScale(rect, bounds);
		ScaleState(state, scale);
		child->m_ballz->GetCartesianCoordinates(&state);
		bounds = state.m_bounds;
		rect.CenterOn(bounds);
		child->m_ballz->m_isZOrderNew = true;
		HANDLE childDib = child->m_ballz->Snapshot(&state, &bounds, &rect, 0xfd, 0, 0);

		BYTE *picture = (BYTE *)GlobalLock(dib) + c_DibHeader;
		int childWidth = Width(rect);
		int childHeight = Height(rect);
		int childPad = childWidth & 3;
		int x, y, column;
		BYTE *from = picture;
		for (column = 0; column < width; column++) {
			for (y = 0; y < height; y++) {
				if (*from != 0xfd)
					goto found;
				from += line;
			}
			from = picture + column;
		}
found:
		BYTE *fromLine = from = picture + column;
		BYTE *toLine = picture + 1;
		BYTE *to = toLine;
		if (from > to) {
			for (y = 0; y < height; y++) {
				for (x = column; x < width; x++)
					*to++ = *from++;
				fromLine += line;
				from = fromLine;
				toLine += line;
				to = toLine;
			}
			toLine = to = picture - column + width + 2;
			for (y = 0; y < height; y++) {
				for (x = width - column + 2; x < width; x++)
					*to = 0xfd;
				toLine += line;
				to = toLine;
			}
		}
		from = (BYTE *)GlobalLock(childDib) + c_DibHeader;
		toLine = to = picture - childWidth + line + width;
		for (y = 0; y < childHeight; y++) {
			for (x = 0; x < childWidth; x++) {
				if (*from != 0xfd)
					*to = *from;
				from++;
				to++;
			}
			from += childPad;
			toLine += line;
			to = toLine;
		}
		GlobalUnlock(childDib);
		GlobalFree(childDib);
		GlobalUnlock(dib);
	}
	m_petzInfo->m_picture->Init(dib, eColor0xF3);
}

bool PetSprite::SetShouldIBeDeleted(bool b)
{
	if (b) {
		if (GetIsFullyInitialized()) {
			ResetPet();
			DetachSprites(-1, 666);
		}
		if (g_ShlGlobals && g_ShlGlobals->m_2b && !(m_loadInfo.m_flags & 0x200)) {
			g_Oberon.MoveAlpoToHost(*this, *g_Oberon.GetArea("Crib"), -1);
			return b;
		}
	}
	return AlpoSprite::SetShouldIBeDeleted(b);
}

bool CatSprite::GetIsDogz() const
{
	return false;
}

bool CatSprite::GetIsCatz() const
{
	return true;
}

CatSprite::CatSprite() {}

bool DogSprite::GetIsDogz() const
{
	return true;
}

bool DogSprite::GetIsCatz() const
{
	return false;
}

DogSprite::DogSprite() {}
