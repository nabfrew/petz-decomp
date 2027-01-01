// Watches a folder for files that come or go. Names of the class, its functions and statics true, fields guessed.
#ifndef DIRSPYTASK_H
#define DIRSPYTASK_H

#include "MyString.h"

enum ELoadType;

class DirSpyTask {
public:
	// guessed name: our own writing is not to be taken for a change
	void Lock()
	{
		m_isLocked = true;
		ResetEvent(m_event);
	}
	void Unlock(bool isChanged)	// the name of the parameter guessed
	{
		if (isChanged)
			m_isChanged = true;
		SetEvent(m_event);
		m_isLocked = false;
	}
	static void CreateAllThreads();
	static void Handle_WM_USER_DIRCHANGE(unsigned long);
	DirSpyTask(const char *);
	~DirSpyTask();
	static void ExitThread(DirSpyTask *, unsigned long);
	void UpdateAdoptedPets(const char *);
	void UpdateDownloadedToys(const char *, bool);
	void UpdateDownloadedPets(const char *, ELoadType);
	void UpdateDownloadedAreas(const char *);
	static void *s_AllThreadsShouldDie;
	static DirSpyTask *g_MonitorPetDir;
	static DirSpyTask *g_MonitorToyDir;
	static DirSpyTask *g_MonitorCltDir;
	static DirSpyTask *g_MonitorDogDir;
	static DirSpyTask *g_MonitorCatDir;
	static DirSpyTask *g_MonitorAreaDir;

	HANDLE m_event;		// 0x00  set while nobody writes into the folder
	HANDLE m_done;		// 0x04  set when a change was worked through
	// 0x08  waited for together: the end of all threads and, in turn, the change, m_event and m_done
	HANDLE m_waits[2];
	DWORD m_thread;		// 0x10
	bool m_isLocked;	// 0x14
	bool m_isChanged;	// 0x15
	HANDLE m_handle;	// 0x18  of the thread
	mystring m_path;	// 0x1c
};

#endif
