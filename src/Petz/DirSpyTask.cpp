// Watches the folders of the pets, toys, clothes, breeds and scenes, each with a thread of its own, and brings the lists
// up to date when files come or go. Names of functions and statics true, those of locals and fields guessed.
#include "PetzCommon.h"
#include "XStruct.h"
#include "Sprites.h"
#include "Affinity.h"
#include "AlpoSprite.h"
#include "PetzInfo.h"
#include "VeterinaryInfo.h"
#include "Personality.h"
#include "ShlGlobals.h"
#include "DlgGlobals.h"
#include "DownloadInfo.h"
#include "XDownload.h"
#include "Sprite_Adpt.h"
#include "Sprite_TClo.h"
#include "Sprite_CClo.h"
#include "Oberon.h"
#include "WinMenu.h"
#include "VoiceRec.h"
#include "DirSpyTask.h"

short GetNewSessionID(short id);	// AlpoSprite.cpp
DWORD WINAPI DirSpyMonitorDirectoryLoop(void *);

void *DirSpyTask::s_AllThreadsShouldDie = 0;
DirSpyTask *DirSpyTask::g_MonitorPetDir = 0;
DirSpyTask *DirSpyTask::g_MonitorToyDir = 0;
DirSpyTask *DirSpyTask::g_MonitorCltDir = 0;
DirSpyTask *DirSpyTask::g_MonitorDogDir = 0;
DirSpyTask *DirSpyTask::g_MonitorCatDir = 0;
DirSpyTask *DirSpyTask::g_MonitorAreaDir = 0;

void DirSpyTask::CreateAllThreads()
{
	char path[MAX_PATH];
	if (!s_AllThreadsShouldDie)
		s_AllThreadsShouldDie = CreateEvent(0, TRUE, FALSE, 0);
	if (!g_MonitorPetDir) {
		sprintf(path, "%s\\Adopted Petz", g_ShlGlobals->m_rootPath);
		g_MonitorPetDir = new DirSpyTask(path);
	}
	if (!g_MonitorToyDir) {
		sprintf(path, "%s\\Resource\\Toyz", g_ShlGlobals->m_rootPath);
		g_MonitorToyDir = new DirSpyTask(path);
	}
	if (!g_MonitorCltDir) {
		sprintf(path, "%s\\Resource\\Clothes", g_ShlGlobals->m_rootPath);
		g_MonitorCltDir = new DirSpyTask(path);
	}
	if (!g_MonitorDogDir) {
		sprintf(path, "%s\\Resource\\Dogz", g_ShlGlobals->m_rootPath);
		g_MonitorDogDir = new DirSpyTask(path);
	}
	if (!g_MonitorCatDir) {
		sprintf(path, "%s\\Resource\\Catz", g_ShlGlobals->m_rootPath);
		g_MonitorCatDir = new DirSpyTask(path);
	}
	if (!g_MonitorAreaDir) {
		sprintf(path, "%s\\Resource\\Area", g_ShlGlobals->m_rootPath);
		g_MonitorAreaDir = new DirSpyTask(path);
	}
}

void DirSpyTask::Handle_WM_USER_DIRCHANGE(unsigned long thread)
{
	cprintf(4, "Got WM_USER_DIRCHANGE");
	if (g_MonitorPetDir && thread == g_MonitorPetDir->m_thread) {
		g_MonitorPetDir->UpdateAdoptedPets("\\Adopted Petz");
		SetEvent(g_MonitorPetDir->m_done);
	}
	else if (g_MonitorToyDir && thread == g_MonitorToyDir->m_thread) {
		g_MonitorToyDir->UpdateDownloadedToys("\\Resource\\Toyz", false);
		g_TClo->m_wantsLoad = true;
		SetEvent(g_MonitorToyDir->m_done);
	}
	else if (g_MonitorCltDir && thread == g_MonitorCltDir->m_thread) {
		g_MonitorCltDir->UpdateDownloadedToys("\\Resource\\Clothes", true);
		g_CClo->m_wantsLoad = true;
		SetEvent(g_MonitorCltDir->m_done);
	}
	else if (g_MonitorDogDir && thread == g_MonitorDogDir->m_thread) {
		g_MonitorDogDir->UpdateDownloadedPets("\\Resource\\Dogz", (ELoadType)1);
		if (!g_ShlGlobals->m_shellMode)
			g_Adpt->LoadPetzBMPs();
		SetEvent(g_MonitorDogDir->m_done);
	}
	else if (g_MonitorCatDir && thread == g_MonitorCatDir->m_thread) {
		g_MonitorCatDir->UpdateDownloadedPets("\\Resource\\Catz", (ELoadType)0);
		if (!g_ShlGlobals->m_shellMode)
			g_Adpt->LoadPetzBMPs();
		SetEvent(g_MonitorCatDir->m_done);
	}
	else if (g_MonitorAreaDir && thread == g_MonitorAreaDir->m_thread) {
		g_MonitorAreaDir->UpdateDownloadedAreas("\\Resource\\Area");
		g_Oberon.LoadArea();
		WinMenu::s_Self->BuildGotoMenu();
		SetEvent(g_MonitorAreaDir->m_done);
	}
}

DirSpyTask::DirSpyTask(const char *path) : m_isLocked(false), m_isChanged(false), m_path(path)
{
	CreateDirectory(m_path, 0);
	m_event = CreateEvent(0, TRUE, TRUE, 0);
	m_done = CreateEvent(0, FALSE, FALSE, 0);
	m_waits[0] = s_AllThreadsShouldDie;
	m_handle = CreateThread(0, 0, DirSpyMonitorDirectoryLoop, this, 0, &m_thread);
}

DirSpyTask::~DirSpyTask()
{
	if (m_done)
		CloseHandle(m_done);
	if (m_event)
		CloseHandle(m_event);
	if (m_handle)
		CloseHandle(m_handle);
}

DWORD WINAPI DirSpyMonitorDirectoryLoop(void *data)
{
	DirSpyTask *task = (DirSpyTask *)data;
	HANDLE change = FindFirstChangeNotification(task->m_path, FALSE, FILE_NOTIFY_CHANGE_FILE_NAME);
	if (change == INVALID_HANDLE_VALUE) {
		DWORD error = GetLastError();
		PostMessage(g_ShlGlobals->m_soundWindow, 0x85e, error, task->m_thread);
		DirSpyTask::ExitThread(task, error);
		return error;
	}
	do {
		task->m_waits[1] = change;
		DWORD which = WaitForMultipleObjects(2, task->m_waits, FALSE, INFINITE);
		if (which == WAIT_OBJECT_0) {
			FindCloseChangeNotification(change);
			DirSpyTask::ExitThread(task, 0);
		}
		else if (which == WAIT_FAILED)
			continue;
		task->m_waits[1] = task->m_event;
		if (WaitForMultipleObjects(2, task->m_waits, FALSE, INFINITE) == WAIT_OBJECT_0) {
			FindCloseChangeNotification(change);
			DirSpyTask::ExitThread(task, 0);
		}
		task->Lock();
		PostMessage(g_ShlGlobals->m_soundWindow, 0x85f, 0x84a50000, task->m_thread);
		task->m_waits[1] = task->m_done;
		if (WaitForMultipleObjects(2, task->m_waits, FALSE, INFINITE) == WAIT_OBJECT_0) {
			FindCloseChangeNotification(change);
			DirSpyTask::ExitThread(task, 0);
		}
		task->Unlock(false);
	} while (FindNextChangeNotification(change));
	DWORD error = GetLastError();
	PostMessage(g_ShlGlobals->m_soundWindow, 0x85e, error, task->m_thread);
	FindCloseChangeNotification(change);
	DirSpyTask::ExitThread(task, error);
	return error;
}

void DirSpyTask::ExitThread(DirSpyTask *task, unsigned long code)
{
	if (task == g_MonitorPetDir)
		SafeDelete(g_MonitorPetDir);
	else if (task == g_MonitorToyDir)
		SafeDelete(g_MonitorToyDir);
	else if (task == g_MonitorCltDir)
		SafeDelete(g_MonitorCltDir);
	else if (task == g_MonitorDogDir)
		SafeDelete(g_MonitorDogDir);
	else if (task == g_MonitorCatDir)
		SafeDelete(g_MonitorCatDir);
	else if (task == g_MonitorAreaDir)
		SafeDelete(g_MonitorAreaDir);
	if (!g_MonitorPetDir && !g_MonitorToyDir && !g_MonitorCltDir && !g_MonitorDogDir && !g_MonitorCatDir && !g_MonitorAreaDir && s_AllThreadsShouldDie) {
		CloseHandle(s_AllThreadsShouldDie);
		s_AllThreadsShouldDie = 0;
	}
	::ExitThread(code);
}

static inline void PostIfInFront(int message)
{
	HWND window = g_ShlGlobals->m_window;
	if (GetForegroundWindow() == window)
		PostMessage(window, 0x862, 0x84a50000, message);
}
static inline void SetID(AncestryInfo &pet, const XGUID &id) { pet.m_id = id; }

void DirSpyTask::UpdateAdoptedPets(const char *directory)
{
	FindFiles files;
	LoadInfo info;
	pfvector<LoadInfo, const char *> found;
	bool isChanged = false;
	char name[MAX_PATH], path[MAX_PATH];
	int i, j;
	if (m_isChanged) {
		m_isChanged = false;
		cprintf(4, "DirSpyTask::UpdateAdoptedPets processing skipped");
		return;
	}
	files.Find(directory, "*.pet", 0);
	for (i = 0; i < files.m_files.GetSize(); i++) {
		files.GetFoundFile(i, name);
		sprintf(path, "%s\\%s", directory, name);
		PetzInfo pet;
		if (PetzInfo::LoadAnAdoptedPet(path, info, pet, 0, true)) {
			if (info.m_version == 0x4d3) {
				ELoadType type = PetzInfo::CheckForValidV2Pet(path);
				if (type == -1) {
					g_DlgGlobals->m_169 = true;
					PetzInfo::MoveBadPetzFile(path, "\\Invalid Petz II Petz");
					continue;
				}
				if (type == 5) {
					g_DlgGlobals->m_16a = true;
					PetzInfo::MoveBadPetzFile(path, "\\Petz Missing Breedz");
					continue;
				}
			}
			RemoveExtension(name);
			strcpy(info.m_file, name);
			found.Append(info);
		}
	}
	int numDependent = 0;
	int numBefore = PetzInfo::s_AdoptedPetLoadInfo.GetSize();
	for (i = 0; i < numBefore; i++)
		if (PetzInfo::s_AdoptedPetPetzInfo[i]->GetIsDependent())
			numDependent++;
	int numBad = 0;
	for (i = 0; i < found.GetSize(); i++) {
		strcpy(name, found[i].m_file);
		int sameName = -1;
		for (j = 0; j < PetzInfo::s_AdoptedPetLoadInfo.m_size; j++) {
			if (_stricmp(name, PetzInfo::s_AdoptedPetLoadInfo[j].m_file) == 0)
				sameName = j;
			if (found[i].m_id == PetzInfo::s_AdoptedPetLoadInfo[j].m_id || found[i].m_guid == PetzInfo::s_AdoptedPetLoadInfo[j].m_guid) {
				if (sameName != j) {
					PetzInfo *pet = new PetzInfo;
					sprintf(path, "%s\\%s.pet", directory, name);
					if (PetzInfo::LoadAnAdoptedPet(path, info, *pet, 0, false)) {
						info.m_guid.MakeGUID();
						info.m_id = GetNewSessionID(3000);
						strcpy(info.m_file, name);
						pet->m_5bba4->SetName(name);
						SetID(*pet->m_5bba4, info.m_guid);
						LARGE_INTEGER counter;
						QueryPerformanceCounter(&counter);
						pet->m_9bc = counter.LowPart;
						PetzInfo::s_AdoptedPetLoadInfo.Append(info);
						XTSmartPtr<PetzInfo *> &last = PetzInfo::s_AdoptedPetPetzInfo.Append(pet);
						if (pet->m_5bbf4) {
							LoadInfo young = info;
							young.m_guid = pet->m_5bbf4->m_5bba4->m_id;
							young.m_id = GetNewSessionID(3000);
							strcpy(young.m_file, pet->m_5bbf4->m_5bba4->m_name);
							strcpy(young.m_baseName, pet->m_5bbf4->m_5bba4->m_breed);
							strcpy(young.m_name, DownloadInfo::GetVisualBreedFromBreedName(young.m_baseName, (ELoadType)young.m_type));
							young.ConstructDNameFromBName();
							pet->m_5bbf4->m_isDependent = true;
							SetID(*pet->m_5bbf4->m_5bba4->m_mother, info.m_guid);
							for (int k = 0; k < PetzInfo::s_AdoptedPetLoadInfo.GetSize(); k++) {
								if (young.m_guid == PetzInfo::s_AdoptedPetLoadInfo[k].m_guid) {
									young.m_guid.MakeGUID();
									SetID(*pet->m_5bbf4->m_5bba4, young.m_guid);
									SetID(*last->m_5bbf4->m_5bba4, young.m_guid);
									break;
								}
							}
							PetzInfo::s_AdoptedPetLoadInfo.Append(young);
							PetzInfo::s_AdoptedPetPetzInfo.Append(pet->m_5bbf4);
						}
						isChanged = true;
						g_DlgGlobals->m_168 = true;
					}
					else {
						delete pet;
						numBad++;
					}
				}
				break;
			}
		}
		if (j == PetzInfo::s_AdoptedPetLoadInfo.GetSize()) {
			sprintf(path, "%s\\%s.pet", directory, name);
			PetzInfo *pet = new PetzInfo;
			if (PetzInfo::LoadAnAdoptedPet(path, info, *pet, 0, false)) {
				strcpy(info.m_file, name);
				pet->m_5bba4->SetName(name);
				if (sameName >= 0) {
					for (int number = 2;; number++) {
						sprintf(path, "%s\\%s%d.pet", directory, name, number);
						FILE *file = fopen(path, "rb");
						if (file) {
							fclose(file);
							continue;
						}
						sprintf(path, "%s%d", name, number);
						for (int k = 0; k < PetzInfo::s_AdoptedPetLoadInfo.GetSize(); k++)
							if (_stricmp(path, PetzInfo::s_AdoptedPetLoadInfo[k].m_file) == 0)
								break;
						if (k == PetzInfo::s_AdoptedPetLoadInfo.GetSize())
							break;
					}
					strcpy(info.m_file, path);
					pet->m_5bba4->SetName(path);
				}
				PetzInfo::s_AdoptedPetLoadInfo.Append(info);
				XTSmartPtr<PetzInfo *> &last = PetzInfo::s_AdoptedPetPetzInfo.Append(pet);
				if (pet->m_5bbf4) {
					LoadInfo young = info;
					young.m_guid = pet->m_5bbf4->m_5bba4->m_id;
					young.m_id = GetNewSessionID(3000);
					strcpy(young.m_file, pet->m_5bbf4->m_5bba4->m_name);
					pet->m_5bbf4->m_isDependent = true;
					SetID(*pet->m_5bbf4->m_5bba4->m_mother, info.m_guid);
					for (int k = 0; k < PetzInfo::s_AdoptedPetLoadInfo.GetSize(); k++) {
						if (young.m_guid == PetzInfo::s_AdoptedPetLoadInfo[k].m_guid) {
							young.m_guid.MakeGUID();
							SetID(*pet->m_5bbf4->m_5bba4, young.m_guid);
							SetID(*last->m_5bbf4->m_5bba4, young.m_guid);
							break;
						}
					}
					PetzInfo::s_AdoptedPetLoadInfo.AppendAllocate() = young;
					PetzInfo::s_AdoptedPetPetzInfo.Append(pet->m_5bbf4);
				}
				isChanged = true;
				g_DlgGlobals->m_168 = true;
			}
			else {
				delete pet;
				numBad++;
			}
		}
	}
	PetzInfo::FixUpVersionIIPetz(true);
	if (numBefore != PetzInfo::s_AdoptedPetLoadInfo.GetSize() || found.GetSize() - numBad != PetzInfo::s_AdoptedPetLoadInfo.GetSize() - numDependent) {
		g_DlgGlobals->m_168 = true;
		isChanged = true;
	}
	if (isChanged) {
		cprintf(4, "UpdateAdoptedPets:  saving all petz, numPetsChanged = %s.", isChanged ? "T" : "F");
		PetzInfo::SaveAdoptedPets();
		if (g_DlgGlobals->m_168)
			PostIfInFront(1);
		VoiceRec::s_Self->DefinePetNameVocabulary();
	}
	else
		cprintf(4, "UpdateAdoptedPets:  nothing saved because nothing changed");
	if (g_DlgGlobals->m_169)
		PostIfInFront(2);
	if (g_DlgGlobals->m_16a)
		PostIfInFront(3);
}

void DirSpyTask::UpdateDownloadedToys(const char *directory, bool isClothes)
{
	FindFiles files;
	char name[MAX_PATH], path[MAX_PATH];
	int count = DownloadInfo::s_DownloadedToyz.GetSize();
	files.Find(directory, isClothes ? "*.clo" : "*.toy", 0);
	for (int i = 0; i < count; i++)
		DownloadInfo::s_DownloadedToyz[i].m_flags &= ~0x100;
	for (i = 0; i < files.m_files.GetSize(); i++) {
		files.GetFoundFile(i, name);
		sprintf(path, "%s\\%s", directory, name);
		bool isNew = true;
		for (int j = 0; j < count; j++)
			if (_stricmp(path, DownloadInfo::s_DownloadedToyz[j].m_displayName) == 0) {
				DownloadInfo::s_DownloadedToyz[j].m_flags |= 0x100;
				isNew = false;
			}
		if (isNew)
			XDownload::GetLoadInfoFromDLL(DownloadInfo::s_DownloadedToyz, (ELoadType)2, path);
	}
	for (i = count - 1; i >= 0; i--) {
		if (DownloadInfo::s_DownloadedToyz[i].m_flags & 0x100)
			DownloadInfo::s_DownloadedToyz[i].m_flags &= ~0x100;
		else if ((DownloadInfo::s_DownloadedToyz[i].m_id >= 15000) == isClothes)
			DownloadInfo::s_DownloadedToyz.Remove(i);
	}
	DownloadInfo::s_DownloadedToyz.Trim();
	DownloadInfo::SortAndCheckLists();
}

void DirSpyTask::UpdateDownloadedPets(const char *directory, ELoadType type)
{
	FindFiles files;
	char name[MAX_PATH], path[MAX_PATH];
	int count = DownloadInfo::s_DownloadedPetz.GetSize();
	files.Find(directory, type == 1 ? "*.dog" : "*.cat", 0);
	for (int i = 0; i < count; i++)
		DownloadInfo::s_DownloadedPetz[i].m_flags &= ~0x100;
	for (i = 0; i < files.m_files.GetSize(); i++) {
		files.GetFoundFile(i, name);
		sprintf(path, "%s\\%s", directory, name);
		strrchr(name, '.');	// sic, for nothing
		for (int j = 0; j < count; j++)
			if (_stricmp(path, DownloadInfo::s_DownloadedPetz[j].m_displayName) == 0)
				break;
		if (j == count)
			XDownload::GetLoadInfoFromDLL(DownloadInfo::s_DownloadedPetz, type, path);
		else
			DownloadInfo::s_DownloadedPetz[j].m_flags |= 0x100;
	}
	for (i = count - 1; i >= 0; i--) {
		if (DownloadInfo::s_DownloadedPetz[i].m_flags & 0x100)
			DownloadInfo::s_DownloadedPetz[i].m_flags &= ~0x100;
		else if (DownloadInfo::s_DownloadedPetz[i].m_type == type)
			DownloadInfo::s_DownloadedPetz.Remove(i);
	}
	DownloadInfo::s_DownloadedPetz.Trim();
	DownloadInfo::SortAndCheckLists();
}

void DirSpyTask::UpdateDownloadedAreas(const char *directory)
{
	FindFiles files;
	char name[MAX_PATH], path[MAX_PATH];
	int count = DownloadInfo::s_DownloadedArea.GetSize();
	files.Find(directory, "*.env", 0);
	for (int i = 0; i < count; i++)
		DownloadInfo::s_DownloadedArea[i].m_flags &= ~0x100;
	for (i = 0; i < files.m_files.GetSize(); i++) {
		files.GetFoundFile(i, name);
		sprintf(path, "%s\\%s", directory, name);
		bool isNew = true;
		for (int j = 0; j < count; j++)
			if (_stricmp(path, DownloadInfo::s_DownloadedArea[j].m_displayName) == 0) {
				DownloadInfo::s_DownloadedArea[j].m_flags |= 0x100;
				isNew = false;
			}
		if (isNew)
			XDownload::GetLoadInfoFromDLL(DownloadInfo::s_DownloadedArea, (ELoadType)4, path);
	}
	for (i = count - 1; i >= 0; i--) {
		if (DownloadInfo::s_DownloadedArea[i].m_flags & 0x100)
			DownloadInfo::s_DownloadedArea[i].m_flags &= ~0x100;
		else
			DownloadInfo::s_DownloadedArea.Remove(i);
	}
	DownloadInfo::s_DownloadedArea.Trim();
	DownloadInfo::SortAndCheckLists();
	DownloadInfo::s_DownloadedUserArea.Find();
}
