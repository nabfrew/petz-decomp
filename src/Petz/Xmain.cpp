// What the game does for each picture, and which pet comes out next (`PetModule`).
#include "PetzCommon.h"
#include "XStruct.h"
#include "Sprites.h"
#include "Affinity.h"
#include "CharacterVoiceFocus.h"
#include "CursorSprite.h"
#include "CustomDictionary.h"
#include "DownloadInfo.h"
#include "GoalManager.h"
#include "Ledge.h"
#include "MouseSprite.h"
#include "MyString.h"
#include "Oberon.h"
#include "PetModule.h"
#include "PetzInfo.h"
#include "PetzMatch.h"
#include "SBehaviorRegistry.h"
#include "ShlGlobals.h"
#include "Sprite_Adpt.h"
#include "Sprite_Case.h"
#include "Sprite_Util.h"
#include "SSvGlobals.h"
#include "VoiceRec.h"
#include "XCursor.h"
#include "XDrawPort.h"
#include "XLibraryList.h"
#include "XStage.h"
#include "XStateMachine.h"

enum MouseGlobalState;

// Names of the class and its functions true; written out as far as it is used.
class GlobalMouseStateMachine : public StateMachine {
public:
	virtual void Dispatch(bool, bool);
	virtual void NewState(MouseGlobalState);	// 0x20
};

extern pfvector<XTSmartPtr<MouseSprite *>, const char *> g_MouseSprite;

ErrorType InitGlobalPetzData()
{
	XCursor::theirCursor = new XCursor;
	XCursor::theirCursor->InitCursor();
	InitMath();
	XDrawPort::theirScreenDrawPort = new XDrawPort;
	g_Stage = new XStage;
	XDrawPort::theirScreenDrawPort->XInitScreenPort();
	g_Stage->InitStage(!g_ShlGlobals->m_2a, true);
	return eNoError;
}

void DeleteGlobalPetzData()
{
	SafeDelete(g_Stage);
	SafeDelete(XDrawPort::theirScreenDrawPort);
	SafeDelete(XCursor::theirCursor);
}

PetModule::PetModule()
{
	g_MouseSprite.SetN(5);
}

PetModule::~PetModule()
{
	g_Oberon.KillOberon();
	g_MouseSprite.SetNull();
	g_Dictionary.Clear();
	g_CharacterVoiceFocus.Clear();
	SBehaviorRegistry::Finalize();
	PetzInfo::DeallocatePetzInfoArray();
}

// From here to ThunkInlines: code that is never run. It calls inline functions so that the compiler writes them out.
class Thunk_XPolyRegionQuerry : public XPolyRegionQuerry {
public:
	virtual bool Contains(int, const XTPoint<int> &) const { return false; }
	virtual bool Contains(int, const XTRect<int, long> &) const { return false; }
	virtual int GetN(int) const;
	virtual XTRect<int, long> &GetRandomContainedRect(int) { return m_own; }
	virtual const XTRect<int, long> &GetRandomContainedRect(int) const { return m_own; }
	virtual void Thunk_Virtual();

	XTRect<int, long> m_own;	// 0x14
};

// true name; only the one function is known
class WMTimerClient {
public:
	virtual void Timer() = 0;
};

class Thunk_WMTimerClient : public WMTimerClient {
public:
	void foo();
	virtual void Timer();
};

void Thunk_XPolyRegionQuerry::Thunk_Virtual()
{
	dprintf("hello");
}

int Thunk_XPolyRegionQuerry::GetN(int) const
{
	return 0;
}

void Thunk_WMTimerClient::foo()
{
	dprintf("foo");
}

void Thunk_WMTimerClient::Timer()
{
	foo();
}

// guessed: functions of mystring that stand in place here
inline int operator==(const mystring &a, const char *b) { return strcmp(a, b) == 0; }
inline int operator==(const mystring &a, const mystring &b) { return strcmp(a, b) == 0; }
inline int operator!=(const mystring &a, const mystring &b) { return strcmp(a, b) != 0; }
inline bool IsEmpty(const mystring &a) { return *(const char *)a == 0; }
inline mystring &Append(mystring &a, char c)
{
	char text[2];
	text[0] = c;
	text[1] = 0;
	return a += text;
}

// Guessed name. The class with the store at 0x14 is still unknown.
struct ThunkTarget {
	int m_00[5];
	int m_14;
};

void PetModule::ThunkInlines()
{
	mystring a("foo");
	mystring b(a);
	Thunk_WMTimerClient *client = new Thunk_WMTimerClient;
	client->foo();
	if (IsEmpty(a))
		dprintf("string is empty");
	if (a != mystring("foo"))
		dprintf("not equal");
	a = b;
	a = "hello";
	ifstream from("hello");
	a.StreamIn(from);
	ofstream to("hello");
	a.StreamOut(to);
	a += "foo";
	Append(a, 'c');
	if (a == b)
		dprintf("equalls");
	if (a == "foo")
		dprintf("equalls");
	dprintf("string is %s", (const char *)a);
	if (g_Oberon.GetArea("hello"))
		dprintf("Hello");
	XTRect<int, long> rect;
	Ledge *ledge = 0;
	ledge->SetBounds(rect);
	AlpoSprite *alpo = 0;
	dprintf("foo string is %s", alpo->GetInHostName());
	alpo->GetInHostName();

	// Guessed targets of the inline calls. The first two stores need separate pointers.
	ThunkTarget *target = 0;
	target->m_14 = 0;
	XDrawPort *port = 0;	// guessed from the store at 0xa8 alone
	port->m_a8 = 0;

	// The three ports and two flags have the same offsets as in XStage::XStage.
	XStage *stage = 0;
	stage->m_0004 = 0;
	stage->m_0008 = 0;
	stage->m_0010 = true;
	stage->m_0011 = true;
	stage->m_000c = 0;

	XRegion *area = 0;
	area->m_query = 0;
	area->m_number = 0;

	Thunk_XPolyRegionQuerry region;
	region.Thunk();
	region.Thunk_Virtual();
	XPolyRegionQuerry *query = new Thunk_XPolyRegionQuerry;
	{ XTPoint<int> p;
	p.x = 10;
	p.y = 10;
	query->Contains(1, p); }
	query->GetRandomContainedRect(0);
	query->Thunk();
	query->Thunk_Virtual();
	(new XPolyRegionQuerry)->GetN(0);
}

void PetModule::InitPetModule()
{
	pfvector<AlpoSprite *, const char *> mice(0);
	SBehaviorRegistry::Initialize();
	g_Oberon.InitOberon();
	int i;
	for (i = 0; i < g_MouseSprite.GetSize(); i++) {
		g_MouseSprite[i] = new MouseSprite;
		g_MouseSprite[i]->InitMouseSprite(i * 10 + 960);
	}
	for (i = 0; i < g_MouseSprite.GetSize(); i++)
		((GlobalMouseStateMachine *)g_MouseSprite[i]->m_3d50)->NewState((MouseGlobalState)1);
	if (g_ShlGlobals->m_firstTimeRun && g_ShlGlobals->m_360 == 0)
		g_ShlGlobals->m_368 = 14;
	Match(eMatchAll).ScreenList(g_Oberon.m_sprites, mice, false);
	for (i = 0; i < mice.GetSize(); i++)
		((PetSprite *)mice[i])->SaveToyz(true);
}

void PetModule::GetPetToComeOutOnStartup(int &index)
{
	if (g_ShlGlobals->m_petsInPlaypen[0] != 0 && g_ShlGlobals->m_shellMode != 0
		&& (g_ShlGlobals->m_360 == 1 || g_ShlGlobals->m_360 == 0x38))
		for (int i = 0; i < 2; i++)
			if (g_ShlGlobals->m_petsInPlaypen[i] != 0)
				index = i;
}

void PetModule::GetNonDependentPetsArray(pfvector<PetSprite *, const char *> &pets, bool &isOut, int &index)
{
	pfvector<AlpoSprite *, const char *> sprites(0);
	GetAlpoList(sprites, PetzMatch(eMatchAll), 2);
	for (int i = 0; i < sprites.GetSize(); i++) {
		PetSprite *pet = (PetSprite *)sprites[i];
		if (pet && !pet->GetIsDependent()) {
			pets.Append(pet);
			if (index != -1 && pet->GetID() == g_ShlGlobals->m_petsInPlaypen[index]) {
				isOut = true;
				g_ShlGlobals->m_petsInPlaypen[index] = 0;
				index = -1;
			}
		}
	}
}

bool PetModule::GetIsFreeToTakeOutPet(pfvector<PetSprite *, const char *> &pets)
{
	bool isFree = false;
	int count = pets.GetSize();
	if (g_ShlGlobals && g_ShlGlobals->m_2b)
		isFree = count < 2 && PetzInfo::s_AdoptedPetLoadInfo.GetSize() > 0;
	else if (count < 2 && !g_ShlGlobals->m_4dc && g_ShlGlobals->m_dialogs == 0)
		isFree = g_ShlGlobals->m_shellMode == 0 ? g_Adpt->PickLoadPetz() : g_Case->PickLoadPetz();
	if (pets.GetSize() > 0 && pets[0]->m_internals.m_isBehindPetDoor == true && !(g_ShlGlobals && g_ShlGlobals->m_2b))
		isFree = false;
	return isFree;
}

// guessed: with the screen saver the number of the file stands elsewhere
inline short GetFileID(const PetSprite *pet)
{
	return IsSaverOn() ? pet->m_internals.m_0012 : pet->GetID();
}

void PetModule::GetPetsNotOut(pfvector<int, const char *> &notOut, int &recent, int &index,
	pfvector<PetSprite *, const char *> &pets)
{
	for (int i = 0; i < PetzInfo::s_AdoptedPetLoadInfo.GetSize(); i++) {
		if (index != -1 && g_ShlGlobals->m_petsInPlaypen[index] == PetzInfo::s_AdoptedPetLoadInfo[i].m_id)
			recent = i;
		int j;
		for (j = 0; j < pets.GetSize(); j++)
			if (PetzInfo::s_AdoptedPetLoadInfo[i].m_id == GetFileID(pets[j]))
				break;
		if (j >= pets.GetSize() && !PetzInfo::s_AdoptedPetPetzInfo[i]->GetIsRunaway()
			&& !PetzInfo::s_AdoptedPetPetzInfo[i]->GetIsDependent()
			&& !(IsSaverOn() && PetzInfo::s_AdoptedPetPetzInfo[i]->m_5bbf4)
			&& !(IsSaverOn() && PetzInfo::s_AdoptedPetPetzInfo[i]->m_5bb8c))
			notOut.Append(i);
	}
	if (index != -1)
		g_ShlGlobals->m_petsInPlaypen[index] = 0;
}

void PetModule::GetMostNeglectedPet(pfvector<int, const char *> &notOut, int &best, int &neglect)
{
	for (int i = 0; i < notOut.GetSize(); i++) {
		XTimestamp now;
		if (now.DaysSince(PetzInfo::s_AdoptedPetPetzInfo[notOut[i]]->m_0044) > 0) {
			int value = PetzInfo::s_AdoptedPetPetzInfo[notOut[i]]->m_biorhythms[7].GetVal();
			int limit = PetzInfo::s_AdoptedPetPetzInfo[notOut[i]]->m_001c;
			if ((value > neglect || PercentChance(50)) && value >= limit) {
				best = notOut[i];
				neglect = value;
			}
		}
	}
}

void PetModule::GetRandomPetToComeOut(pfvector<int, const char *> &notOut, int &index,
	pfvector<PetSprite *, const char *> &pets)
{
	if (IsSaverOn()) {
		if (notOut.GetSize() > 0 && PercentChance(pets.GetSize() ? 50 : 100))
			index = notOut[Rand(notOut.GetSize())];
	} else if (g_ShlGlobals->m_shellMode == 0) {
		if (PercentChance(pets.GetSize() ? 5 : 50) && DownloadInfo::s_DownloadedPetz.GetSize() > 0)
			index = rand2(0, DownloadInfo::s_DownloadedPetz.GetSize() - 1);
	} else if (notOut.GetSize() > 0) {
		bool isLonely = pets.GetSize() == 0 && g_ShlGlobals->m_360 - g_ShlGlobals->m_364 > 0x690;
		bool isFirst = g_ShlGlobals->m_firstTimeRun && g_ShlGlobals->m_360 == 14;
		if ((PercentChance(pets.GetSize() ? 5 : 20) || isLonely || isFirst)
			&& (pets.GetSize() == 0 || g_ShlGlobals->m_360 > 0x348))
			index = notOut[Rand(notOut.GetSize())];
	}
}

// guessed: a pet of this file is in the scene and shall go
inline bool IsLeaving(PetzInfo *info)
{
	for (int i = g_Oberon.m_sprites.GetSize() - 1; i >= 0; i--)
		if (g_Oberon.m_sprites[i] && g_Oberon.m_sprites[i]->GetIsPetz()
			&& ((PetSprite *)g_Oberon.m_sprites[i])->m_petzInfo == info && g_Oberon.m_sprites[i]->GetShouldIBeDeleted())
			return true;
	return false;
}

void PetModule::CheckForPetToComeOut()
{
	int wanted = -1;
	GetPetToComeOutOnStartup(wanted);
	g_ShlGlobals->m_368--;
	if (g_ShlGlobals->m_368 > 0 && wanted == -1 && !(g_ShlGlobals->m_firstTimeRun && g_ShlGlobals->m_360 == 14))
		return;
	bool isOut = false;
	pfvector<PetSprite *, const char *> pets(4);
	GetNonDependentPetsArray(pets, isOut, wanted);
	if (GetIsFreeToTakeOutPet(pets) && !isOut) {
		int neglect = -1;
		int best = -1;
		pfvector<int, const char *> notOut(PetzInfo::s_AdoptedPetLoadInfo.GetSize());
		int index = -1;
		if (g_ShlGlobals->m_shellMode != 0) {
			GetPetsNotOut(notOut, index, wanted, pets);
			if (notOut.GetSize() > 0 && !IsSaverOn())
				GetMostNeglectedPet(notOut, best, neglect);
		} else
			neglect = 0;
		if (best >= 0 && index == -1) {
			if (PercentChance(30))
				PetzInfo::s_AdoptedPetPetzInfo[best]->m_0044 = time(0);
			index = best;
		}
		if (index == -1)
			GetRandomPetToComeOut(notOut, index, pets);
		if (index >= 0 && !(g_ShlGlobals->m_shellMode != 0 && IsLeaving(PetzInfo::s_AdoptedPetPetzInfo[index]))) {
			if (IsSaverOn() && !PetzInfo::s_AdoptedPetPetzInfo[index]->m_5bbf4
				&& !PetzInfo::s_AdoptedPetPetzInfo[index]->m_5bb8c && !PetzInfo::s_AdoptedPetPetzInfo[index]->GetIsDependent()) {
				if (!g_ShlGlobals->m_noPetsInSSV) {
					pfvector<AlpoSprite *, const char *> found(0);
					if (LiveMatch(eMatchAll, index).ScreenList(g_Oberon.m_sprites, found, false) == 1) {
						PetSprite *pet = (PetSprite *)found[0];
						if (pet->m_internals.m_isBehindPetDoor) {
							pet->m_internals.m_isBehindPetDoor = false;
							pet->m_nextBallState.m_isClipped = false;
							pet->m_recentFlags.m_03 = true;
							pet->m_fudgers[17].SetIsAimOff(true);
							pet->m_fudgers[17].SetFudgerNow(0);
							pet->m_fudgers[18].SetIsAimOff(true);
							pet->m_fudgers[18].SetFudgerNow(0);
						}
						pet->m_goalManager->StartProcessing();
						g_Oberon.MoveAlpoToHere(*pet, -1);
						pet->SwitchToNewEnvironment();
					} else {
						PetSprite *pet = NewPet(PetzInfo::s_AdoptedPetLoadInfo[index].m_displayName, PetzInfo::s_AdoptedPetLoadInfo[index].m_count);
						if (pet) {
							try {
								DeleteObject(pet->m_petzInfo);
								pet->m_petzInfo = XTSmartPtr<PetzInfo *>(PetzInfo::s_AdoptedPetPetzInfo[index]);
								pet->InitBreedSprite(PetzInfo::s_AdoptedPetLoadInfo[index], true);
								pet->m_loadInfo.m_flags |= 0x200;
							} catch (ErrorType) {
								delete pet;
								XApex::ClearError();
							}
						}
					}
				}
			} else if (!IsSaverOn() && !(g_SSvGlobals->m_10 && !g_ShlGlobals->m_2b)) {
				if (g_ShlGlobals->m_shellMode == 0)
					g_Adpt->LoadPetz((short)(index + 3000), wanted != -1, false);
				else if (!(PetzInfo::s_AdoptedPetLoadInfo[index].m_flags & 0xc00)
					&& !PetzInfo::s_AdoptedPetPetzInfo[index]->GetIsDependent())
					g_Case->LoadPetz(PetzInfo::s_AdoptedPetLoadInfo[index].m_id, wanted != -1, false, false);
			}
		}
	}
	if (g_ShlGlobals->m_shellMode != 0 && !IsSaverOn())
		g_ShlGlobals->m_368 = (Rand(30) + 30) * 14;
	else
		g_ShlGlobals->m_368 = (Rand(8) + 2) * 14;
}

// guessed: that two such functions are there is shown by what the compiler puts in place around GetAlpoList
inline XBallzDataBase *GetBallzWithoutFile() { return XBallzData::s_BallzGeneratingLast_bdtFileNotFound_Error; }
inline void ClearBallzWithoutFile() { XBallzData::s_BallzGeneratingLast_bdtFileNotFound_Error = 0; }

void PetModule::DoDrawFrame()
{
	try {
		g_CursorSprite->SetDrawPointForSpriteOnly(g_ShlGlobals->m_mouse[0]);
		g_CharacterVoiceFocus.Update();
		if (!g_Oberon.RunTransitions()) {
			g_ShlGlobals->m_360++;
			CheckForPetToComeOut();
			XCursor::theirCursor->Update();
			HandleVoiceRec();
			g_Oberon.Run();
			VoiceRec::self().m_word = -1;
			if (g_ShlGlobals->m_2c4) {
				g_ShlGlobals->m_2c4 = false;
				XCursor::theirCursor->JumpCutToCursor((CursorType)0, false);
			}
		}
	} catch (ErrorType) {
		if (XApex::theirError == 7) {
			dprintf("*****************************************************************");
			dprintf("  *****************************************************************");
			dprintf("    *****************************************************************");
			dprintf("      BDT File %s not found!", XApex::theirErrorParamString1);
			dprintf("    *****************************************************************");
			dprintf("  *****************************************************************");
			dprintf("*****************************************************************");
			pfvector<PetSprite *, const char *> pets(0);
			GetAlpoList(pets, PetzMatch(eMatchAll), 0);
			for (int i = 0; i < pets.GetSize(); i++)
				if (GetBallzWithoutFile() == pets[i]->m_ballz) {
					pets[i]->FailSafe();
					break;
				}
			ClearBallzWithoutFile();
			XApex::ClearError();
		} else {
			if (XLibraryList::s_DLLsToFree.GetSize() > 0)
				XLibraryList::s_FreeDLLs();
#line 797 "C:\\Petz\\Alpo\\Source\\Petz\\Xmain.cpp"
			PETZ_THROW(XApex::theirError);
		}
	}
}

void PetModule::HandleVoiceRec()
{
	static long frameHeardSound = 0;
	int level = VoiceRec::self().m_level;
	int word = VoiceRec::self().m_word;
	if (word != -1)
		PushEventToAllPetz((EventName)0x35, g_EmptySprite, g_EmptySprite, 0);
	else if (level >= 3 && g_ShlGlobals->m_360 > frameHeardSound + 28) {
		PushEventToAllPetz((EventName)0x34, g_EmptySprite, g_EmptySprite, 0);
		frameHeardSound = g_ShlGlobals->m_360;
	}
}
