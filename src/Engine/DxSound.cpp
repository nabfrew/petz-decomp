#include "PetzCommon.h"
#include <process.h>
#include "DxSound.h"
#include "Exceptf.h"

// the name of the macro is guessed; its text is in the exe
#define DS_CHECK(call) { HRESULT hr = call; if (hr != DS_OK) { CDxSound::ShowDSError(hr); \
	throw Exceptf(__FILE__, __LINE__, #call " Failed"); } }

// Empty in the released game. It stands here and not in DxSound.h: its place among the functions
// (behind Free, its first use, long before _$E18) asks for it.
inline void CDxSound::dsprintf(const char *, ...) {}

unsigned int CDxSound::s_nDxSoundRef = 0;
IDirectSound *CDxSound::s_pDS = 0;
IDirectSoundBuffer *CDxSound::s_pPDSB = 0;
CRITICAL_SECTION CDxSound::s_CS;
unsigned int CDxSound::s_nBuffersUsed = 0;
CDxSound::CSoundInfo CDxSound::s_aSI[eMaxSounds];
unsigned int CDxSound::CSoundInfo::s_numSI = 0;

bool DxSHandle::IsValid() const
{
	if (m_bValid) {
		const DxSHandle &rSH = CDxSound::s_aSI[m_nIndex].m_SH;
		if (rSH.m_nIndex != m_nIndex || rSH.m_nSerial != m_nSerial || rSH.m_pOwner != m_pOwner || !rSH.m_bValid)
			m_bValid = false;
	}
	return m_bValid;
}

const char *const DxSHandle::GetName()
{
	if (IsValid())
		return CDxSound::s_aSI[m_nIndex].m_name;
	return 0;
}

CDxSound::CDxSound() : m_nInstance(0), m_bInit(false), m_wBits(0), m_nStreams(0), m_hSoundThreadsDie(0), m_298(0)
{
	m_nInstance = ++s_nDxSoundRef;
	memset(m_06c, 0, sizeof m_06c);
	memset(&m_DSCaps, 0, sizeof m_DSCaps);
	m_DSCaps.dwSize = sizeof m_DSCaps;
	for (int i = 0; i < eMaxStreams; i++) {
		m_hSoundThreads[i] = 0;
		m_hSoundThreadsKilled[i] = 0;
	}
}

CDxSound::~CDxSound()
{
	if (m_bInit)
		Free();
	if (s_nDxSoundRef == 1) {
		if (s_pDS)
			s_pDS->Release();
		s_nBuffersUsed = 0;
		s_pDS = 0;
		s_pPDSB = 0;
		CoUninitialize();
		if (m_bInit)
			DeleteCriticalSection(&s_CS);
	}
	m_bInit = false;
	s_nDxSoundRef--;
}

void CDxSound::Free()
{
	unsigned int i;
	if (m_hSoundThreadsDie) {
		EnterCriticalSection(&s_CS);
		SetEvent(m_hSoundThreadsDie);
		LeaveCriticalSection(&s_CS);
		if (WaitForMultipleObjects(eMaxStreams, m_hSoundThreadsKilled, TRUE, 2000) == WAIT_TIMEOUT) {
			for (i = 0; i < eMaxStreams; i++) {
				if (m_hSoundThreads[i]) {
					dsprintf("Sound thread %d seems stuck, terminating..", i);
					if (!TerminateThread(m_hSoundThreads[i], -3))
						dsprintf("Thread %d refuses to die.", i);
				}
			}
		}
		for (i = 0; i < eMaxStreams; i++) {
			CloseHandle(m_hSoundThreadsKilled[i]);
			m_hSoundThreadsKilled[i] = 0;
		}
		CloseHandle(m_hSoundThreadsDie);
		m_hSoundThreadsDie = 0;
	}
	EnterCriticalSection(&s_CS);
	for (i = 0; i < s_nBuffersUsed; i++) {
		if (s_aSI[i].m_SH.m_pOwner == this) {
			s_aSI[i].Stop();
			s_aSI[i].m_bPaused = false;
			s_aSI[i].m_nAge = -1;
		}
	}
	LeaveCriticalSection(&s_CS);
}

bool CDxSound::Init(HWND hWnd, DWORD dwLevel)
{
	bool bResult;
	DSBUFFERDESC dsbdesc = {0};
	WAVEFORMATEX wf = {0};
	if (!s_pDS)
		InitializeCriticalSection(&s_CS);
	try {
		if (m_hSoundThreadsDie)
			Free();
		for (unsigned int i = 0; i < eMaxStreams; i++) {
			m_hSoundThreadsKilled[i] = CreateEvent(0, TRUE, TRUE, 0);
			if (!m_hSoundThreadsKilled[i])
#line 193
				throw Exceptf(__FILE__, __LINE__, "Unable to create m_hSoundThreadsKilled[%d] event.", i);
		}
		m_hSoundThreadsDie = CreateEvent(0, TRUE, FALSE, 0);
		if (!m_hSoundThreadsDie)
#line 200
			throw Exceptf(__FILE__, __LINE__, "Unable to create m_hSoundThreadsDie event Instance %ld.", m_nInstance);
		if (!s_pDS) {
			if (FAILED(CoInitialize(0)))
#line 209
				throw Exceptf(__FILE__, __LINE__, "Unable to Initialize COM");
#line 213
			DS_CHECK(CoCreateInstance(CLSID_DirectSound, NULL, CLSCTX_INPROC_SERVER, IID_IDirectSound, (void**)&s_pDS))

			DS_CHECK(s_pDS->Initialize(NULL))
#line 220
			DS_CHECK(s_pDS->GetCaps(&m_DSCaps))
			DumpCaps();

#line 224
			DS_CHECK(s_pDS->SetCooperativeLevel(hWnd, dwLevel))
			m_wBits = m_DSCaps.dwFlags & DSCAPS_PRIMARY16BIT ? 16 : 8;
			wf.wFormatTag = WAVE_FORMAT_PCM;
			wf.nChannels = 2;
			wf.nSamplesPerSec = 22050;
			wf.nBlockAlign = m_wBits / 4;
			wf.nAvgBytesPerSec = wf.nSamplesPerSec * wf.nBlockAlign;
			wf.wBitsPerSample = m_wBits;
			dsbdesc.dwSize = sizeof dsbdesc;
			dsbdesc.dwFlags = DSBCAPS_PRIMARYBUFFER | DSBCAPS_CTRLVOLUME;
			dsbdesc.dwBufferBytes = 0;
			dsbdesc.lpwfxFormat = 0;
#line 244
			DS_CHECK(s_pDS->CreateSoundBuffer(&dsbdesc, &s_pPDSB, NULL ))

			DS_CHECK(s_pPDSB->SetFormat(&wf))
#line 251
			DS_CHECK(s_pPDSB->Play(0,0, DSBPLAY_LOOPING ))
		}
		bResult = true;
	} catch (const Exceptf &e) {
		dsprintf("%s", e.m_text);
		bResult = false;
	}
	m_bInit = bResult;
	return bResult;
}

const DxSHandle CDxSound::Play(const char *pName, const CDxSoundFX &rFX, const void *pGroup)
{
	DxSHandle sh = PlayCachedSound(pName, rFX, pGroup);
	if (!sh.IsValid()) {
		CWave wave;
		if (wave.Create(pName))
			sh = CacheAndPlaySound(wave, rFX, pGroup, 0);
	}
	return sh;
}

const DxSHandle CDxSound::PlayCachedSound(const char *pName, const CDxSoundFX &rFX, const void *pGroup)
{
	DxSHandle sh;
	if (pName) {
		EnterCriticalSection(&s_CS);
		int nSlot = FindCachedSound(pName, rFX, pGroup);
		try {
			if (nSlot >= 0) {
				AgeAllSounds();
#line 312
				DS_CHECK(s_aSI[nSlot].Play(rFX))
				sh = s_aSI[nSlot].m_SH;
			}
		} catch (const Exceptf &e) {
			dsprintf("Failed to play sound %s buffer number %d %s", pName, nSlot, e.m_text);
		}
		LeaveCriticalSection(&s_CS);
	}
	return sh;
}

const DxSHandle CDxSound::CacheAndPlaySound(const char *pName, const void *pData, unsigned long dwSize, const CDxSoundFX &rFX, const void *pGroup)
{
	CWave wave;
	DxSHandle sh;
	if (pName && wave.Create(pName, pData, dwSize))
		sh = CacheAndPlaySound(wave, rFX, pGroup, 0);
	return sh;
}

const DxSHandle CDxSound::CacheAndPlaySound(CWave &rWave, const CDxSoundFX &rFX, const void *pGroup, void *const hStop)
{
	DSBPOSITIONNOTIFY dsbPosNotify = {0};
	IDirectSoundNotify *pDSNotify = 0;
	unsigned int nSlotToUse = eMaxSounds;
	dsprintf("Entering CacheAndPlaySound %s", rWave.m_name);
	if (m_nStreams < eMaxStreams && rWave.m_length >= 3000) {
		DxSHandle sh = CreateStreamSound(rWave, rFX, pGroup, hStop);
		if (sh.IsValid())
			return sh;
	}
	try {
		EnterCriticalSection(&s_CS);
		nSlotToUse = FindBufferToUse();
		if (nSlotToUse >= eMaxSounds)
#line 383
			throw Exceptf(__FILE__, __LINE__, "FindBufferToUse returned bad number %d eMaxSounds = %d.", nSlotToUse, eMaxSounds);
		dsprintf("Atempting to inititialize slot # %d", nSlotToUse);
		(CWave &)s_aSI[nSlotToUse] = rWave;
		s_aSI[nSlotToUse].m_FX = rFX;
		s_aSI[nSlotToUse].m_eType = eStatic;
		dsprintf("Instance %ld, Calling InitDSbuffer on slot %d", m_nInstance, nSlotToUse);
		if (!InitDSBuffer(s_aSI[nSlotToUse], 0))
#line 397
			throw Exceptf(__FILE__, __LINE__, "Failed to init DS buffer # %d", nSlotToUse);
		s_aSI[nSlotToUse].m_bPaused = false;
		if (hStop) {
#line 405
			DS_CHECK(s_aSI[nSlotToUse].m_pDSBuff->QueryInterface( IID_IDirectSoundNotify, (void**)&pDSNotify))
			dsbPosNotify.dwOffset = DSBPN_OFFSETSTOP;
			dsbPosNotify.hEventNotify = hStop;

			DS_CHECK(pDSNotify->SetNotificationPositions(1, &dsbPosNotify))
		}
		HRESULT hr = s_aSI[nSlotToUse].Play();
		s_aSI[nSlotToUse].m_SH.m_bValid = hr == DS_OK;
		if (s_aSI[nSlotToUse].m_SH.IsValid()) {
			s_aSI[nSlotToUse].m_SH.Set(pGroup, this);
		}
		if (hr == DS_OK)
			dsprintf("New sound cached/played, in slot #%d %s", nSlotToUse, s_aSI[nSlotToUse].m_name);
		else
			dsprintf("New sound NOT PLAYED, %s", s_aSI[nSlotToUse].m_name);
	} catch (const Exceptf &e) {
		dsprintf("%s", e.m_text);
		s_aSI[nSlotToUse].m_SH.m_bValid = false;
	}
	dsprintf("LEAVING CacheAndplay");
	LeaveCriticalSection(&s_CS);
	return s_aSI[nSlotToUse].m_SH;
}

const DxSHandle CDxSound::CreateStreamSound(CWave &rWave, const CDxSoundFX &rFX, const void *pGroup, void *const hStop)
{
	DxSHandle sh;
	unsigned int nSlotToUse = eMaxSounds;
	IDirectSoundNotify *pDSNotify = 0;
	DSBPOSITIONNOTIFY dsbPosNotify[eStreamBufferEvents + 1] = {0};
	StreamingSoundInfo SSI = {0};
	HANDLE hThread = 0;
	dsprintf("Entering CreateStreamSound instance %d, soundname %s", m_nInstance, rWave.m_name);
	try {
		EnterCriticalSection(&s_CS);
		nSlotToUse = FindBufferToUse();
		if (nSlotToUse >= eMaxSounds)
#line 470
			throw Exceptf(__FILE__, __LINE__, "FindBufferToUse returned bad number %d eMaxSounds = %d.", nSlotToUse, eMaxSounds);
		s_aSI[nSlotToUse].m_eType = eStream;
		(CWave &)s_aSI[nSlotToUse] = rWave;
		DWORD dwNotifySize = rWave.m_format->nSamplesPerSec * 2 / eStreamBufferEvents;
		WAVEFORMATEX *pFormat = rWave.m_format;
		DWORD dwRest = dwNotifySize % pFormat->nBlockAlign;
		if (dwRest)
			dwNotifySize -= rWave.m_format->nBlockAlign + dwRest;
		if (dwNotifySize * eStreamBufferEvents > rWave.m_samplesSize)
#line 485
			throw Exceptf(__FILE__, __LINE__, "Error determining size of streaming buffer sound %s", rWave.m_name);
		DWORD dwBufferSize = dwNotifySize * eStreamBufferEvents;
		if (!InitDSBuffer(s_aSI[nSlotToUse], dwBufferSize))
#line 490
			throw Exceptf(__FILE__, __LINE__, "Failed to init (streaming) DS buffer # %d", nSlotToUse);
#line 495
		DS_CHECK(s_aSI[nSlotToUse].m_pDSBuff->QueryInterface( IID_IDirectSoundNotify, (void**)&pDSNotify))
		dsbPosNotify[0].dwOffset = dwNotifySize;
		dsbPosNotify[0].hEventNotify = CreateEvent(0, FALSE, FALSE, 0);
		dsbPosNotify[eStreamBufferEvents].hEventNotify = hStop ? hStop : CreateEvent(0, FALSE, FALSE, 0);
		dsbPosNotify[eStreamBufferEvents].dwOffset = DSBPN_OFFSETSTOP;
		if (!dsbPosNotify[0].hEventNotify || !dsbPosNotify[eStreamBufferEvents].hEventNotify)
#line 512
			throw Exceptf(__FILE__, __LINE__, "Failed to create event for streaming sound notify");
		for (int i = 1; i < eStreamBufferEvents; i++) {
			dsbPosNotify[i].dwOffset = dsbPosNotify[i - 1].dwOffset + dwNotifySize;
			dsbPosNotify[i].hEventNotify = dsbPosNotify[0].hEventNotify;
		}
		dsbPosNotify[i - 1].dwOffset--;
#line 524
		DS_CHECK(pDSNotify->SetNotificationPositions(eStreamBufferEvents+1, dsbPosNotify))
		SetEffects(s_aSI[nSlotToUse].m_SH, rFX);
		DxSHandle &rSH = s_aSI[nSlotToUse].m_SH;
		rSH.m_pGroup = pGroup;
		rSH.m_pOwner = this;
		s_aSI[nSlotToUse].m_SH.m_nIndex = nSlotToUse;
		rSH.m_nSerial++;
		s_aSI[nSlotToUse].m_SH.m_bValid = true;
		sh = rSH;
		SSI.pThis = this;
		SSI.pSH = &sh;
		SSI.nSlot = nSlotToUse;
		SSI.bLoop = rFX.GetLoop();
		SSI.dwBufferSize = dwBufferSize;
		SSI.dwNotifySize = dwNotifySize;
		SSI.hDie = m_hSoundThreadsDie;
		SSI.hFill = dsbPosNotify[0].hEventNotify;
		SSI.hStop = dsbPosNotify[eStreamBufferEvents].hEventNotify;
		SSI.hStarted = CreateEvent(0, FALSE, FALSE, 0);
		if (!SSI.hStarted)
#line 552
			throw Exceptf(__FILE__, __LINE__, "Unable to create event for thread management");
		SSI.nThreadIndex = GetSoundThreadIndex();
		dsprintf("Instance %d Starting sound thread %d, soundname %s", m_nInstance, SSI.nThreadIndex, rWave.m_name);
		HANDLE hThread = (HANDLE)_beginthread(sDoStream, 0, &SSI);
		if (hThread == (HANDLE)-1)
#line 566
			throw Exceptf(__FILE__, __LINE__, "Failed to start sDoStream thread.");
		if (WaitForSingleObject(SSI.hStarted, 3000) != WAIT_OBJECT_0)
#line 575
			throw Exceptf(__FILE__, __LINE__, "Tired of waiting for Stream Start Info to be received.");
		m_hSoundThreads[SSI.nThreadIndex] = hThread;
		CloseHandle(SSI.hStarted);
		SSI.hStarted = 0;
		HRESULT hr = s_aSI[nSlotToUse].m_pDSBuff->Play(0, 0, DSBPLAY_LOOPING);
		s_aSI[nSlotToUse].m_bPaused = false;
		s_aSI[nSlotToUse].m_SH.m_bValid = hr == DS_OK;
		sh = s_aSI[nSlotToUse].m_SH;
		m_nStreams++;
	} catch (const Exceptf &e) {
		dsprintf("%s", e.m_text);
		if (s_aSI[nSlotToUse].m_pDSBuff) {
			s_aSI[nSlotToUse].m_pDSBuff->Release();
			s_aSI[nSlotToUse].m_pDSBuff = 0;
		}
		if (hThread) {
			dsprintf("Attempting to shut down stream thread.");
			TerminateThread(hThread, -2);
		}
		s_aSI[nSlotToUse].Free();
		s_aSI[nSlotToUse].m_SH.m_bValid = false;
		s_aSI[nSlotToUse].m_eType = eStatic;
		if (SSI.hStarted) {
			CloseHandle(SSI.hStarted);
			SSI.hStarted = 0;
		}
		sh.m_bValid = false;
	}
	LeaveCriticalSection(&s_CS);
	dsprintf("Leaving CreateStreamSound instance %d, soundname %s", m_nInstance, rWave.m_name);
	return sh;
}

void CDxSound::sDoStream(void *p)
{
	((StreamingSoundInfo *)p)->pThis->doStream((StreamingSoundInfo *)p);
}

void CDxSound::doStream(StreamingSoundInfo *pSSI)
{
	HANDLE ahEvents[3] = {0};
	bool bFinalLap = false;
	bool bInCS = false;
	StreamingBufferInfo SBI = {0};
	DWORD dwDoneOffset = 0xffffffff;
	DxSHandle sh = *pSSI->pSH;
	unsigned int nThreadIndex = pSSI->nThreadIndex;
	unsigned int nSlot = pSSI->nSlot;
	SBI.dwNotifySize = pSSI->dwNotifySize;
	SBI.dwBufferSize = pSSI->dwBufferSize;
	SBI.dwNextReadOffset = pSSI->dwBufferSize;
	SBI.bLoop = pSSI->bLoop;
	ahEvents[0] = pSSI->hFill;
	ahEvents[1] = pSSI->hStop;
	ahEvents[2] = pSSI->hDie;
	SetEvent(pSSI->hStarted);
	try {
		if (nSlot >= eMaxSounds || nThreadIndex >= eMaxStreams)
#line 681
			throw Exceptf(__FILE__, __LINE__, "Bad nThreadIndex (%d) or nSlot (%d)", nThreadIndex, nSlot);
		EnterCriticalSection(&s_CS);
		dsprintf("Entering doStream Instance %ld Thread %d slot %d Wave = %s, sh.IsValid() = %d", m_nInstance, nThreadIndex, nSlot, s_aSI[nSlot].m_name, sh.IsValid());
		ResetEvent(m_hSoundThreadsKilled[nThreadIndex]);
		dsprintf("Instance %ld Just set thread %d to undead", m_nInstance, nThreadIndex);
		SBI.pSI = &s_aSI[nSlot];
		SBI.pDSBuff = s_aSI[nSlot].m_pDSBuff;
		LeaveCriticalSection(&s_CS);
		for (;;) {
			DWORD dwEvent = WaitForMultipleObjects(3, ahEvents, FALSE, INFINITE);
			if (dwEvent != WAIT_FAILED) {
				EnterCriticalSection(&s_CS);
				bInCS = true;
				switch (dwEvent - WAIT_OBJECT_0) {
				case 0:
					dsprintf("Starting fill event %s Instance %ld Thread %d slot %d Read %ld, Write  = %ld", SBI.pSI->m_name, m_nInstance, nThreadIndex, nSlot, SBI.dwNextReadOffset, SBI.dwNextWriteOffset);
					if (!sh.IsValid()) {
						dsprintf("$$$$$$$$$$$$$    Instance %ld, thread %d, While we where waiting for critical section, someone invalidated buffer %ld", m_nInstance, nThreadIndex, nSlot);
						break;
					}
					if (!SBI.pDSBuff)
#line 723
						throw Exceptf(__FILE__, __LINE__, "doStream found NULL m_pDSBuff.");
					s_aSI[nSlot].m_nAge = 0;
					if (SBI.bFoundEnd && dwDoneOffset == SBI.dwNextWriteOffset) {
						if (!bFinalLap) {
							dsprintf("Thread %d is starting on final lap of its buffer.", nThreadIndex);
							bFinalLap = true;
						} else {
							dsprintf("Reached dwDoneOffset, stopping sound; thread %ld", nThreadIndex);
#line 737
							DS_CHECK(SBI.pDSBuff->Stop())
							s_aSI[nSlot].m_bPaused = false;
							break;
						}
					}
					if (!StuffBuffer(SBI)) {
						dsprintf("StuffBuffer Failed, stopping sound.");
						SBI.pDSBuff->Stop();
						s_aSI[nSlot].m_bPaused = false;
					}
					if (!SBI.bFoundEnd)
						dwDoneOffset = (SBI.dwNextWriteOffset + SBI.dwNotifySize) % SBI.dwBufferSize;
					else
						dsprintf("Thread %d  bFoundEnd, dwDoneOffset = %ld", nThreadIndex, dwDoneOffset);
					dsprintf("Leaving instance %ld thread %d's fill event. Read %ld, Write %ld file %s", m_nInstance, nThreadIndex, SBI.dwNextReadOffset, SBI.dwNextWriteOffset, SBI.pSI->m_name);
					break;
				case 1:
					if (s_aSI[nSlot].m_bPaused) {
						dsprintf("Thread %d Instance %ld got Pause event.", nThreadIndex, m_nInstance);
						break;
					}
					dsprintf("Thread %d Instance %ld got Stop event.", nThreadIndex, m_nInstance);
				case 2:
					dsprintf("Thread %d Instance %ld got die event.", nThreadIndex, m_nInstance);
#line 780
					DS_CHECK(SBI.pDSBuff->Stop())
					s_aSI[nSlot].m_bPaused = false;
					SetEvent(m_hSoundThreadsKilled[nThreadIndex]);
					m_hSoundThreads[nThreadIndex] = 0;
					CloseHandle(ahEvents[0]);
					ahEvents[0] = 0;
					CloseHandle(ahEvents[1]);
					ahEvents[1] = 0;
					s_aSI[nSlot].m_SH.m_bValid = false;
					dsprintf("Streaming sound thread %d for Instance %ld, nSlot %d, wave %s terminated normally.", nThreadIndex, m_nInstance, nSlot, SBI.pSI->m_name);
					return;
				default:
#line 809
					throw Exceptf(__FILE__, __LINE__, "WaitForMultipleObjects returned unexpected number");
				}
				LeaveCriticalSection(&s_CS);
				bInCS = false;
			} else
#line 818
				throw Exceptf(__FILE__, __LINE__, "WaitForMultipleObjects ... FAILED ??? wow, heavy man.");
		}
	} catch (const Exceptf &e) {
		CloseHandle(ahEvents[0]);
		ahEvents[0] = 0;
		CloseHandle(ahEvents[1]);
		ahEvents[1] = 0;
		CloseHandle(ahEvents[2]);
		ahEvents[2] = 0;
		dsprintf("Ending streaming sound thread because:\n%s", e.m_text);
		if (SBI.pDSBuff)
			SBI.pDSBuff->Stop();
		s_aSI[nSlot].m_bPaused = false;
		dsprintf("Sound thread %d is dead again.", nThreadIndex);
		SetEvent(m_hSoundThreadsKilled[nThreadIndex]);
		if (bInCS)
			LeaveCriticalSection(&s_CS);
	}
}

bool CDxSound::StuffBuffer(StreamingBufferInfo &rSBI)
{
	void *lp1 = 0;
	void *lp2 = 0;
	DWORD dwLimitP1 = 0;
	DWORD dwLimitP2 = 0;
	DWORD dwWritten = 0;
	try {
		if (!rSBI.pDSBuff)
			throw "StuffBuffer called with NULL pDSBuff.";
		if (rSBI.bFoundEnd) {
			rSBI.dwNextReadOffset = 0;
#line 894
			DS_CHECK((rSBI.pDSBuff)->Lock( rSBI.dwNextWriteOffset , rSBI.dwNotifySize, &lp1, &dwLimitP1, &lp2, &dwLimitP2, 0))
			if (lp2 || dwLimitP2 || dwLimitP1 != rSBI.dwNotifySize)
#line 897
				throw Exceptf(__FILE__, __LINE__, "Stream buffer lock was not monolithic");
			memset(lp1, rSBI.pSI->GetSilence(), rSBI.dwNotifySize);
			rSBI.dwNextWriteOffset = (rSBI.dwNotifySize + rSBI.dwNextWriteOffset) % rSBI.dwBufferSize;
			dsprintf("Song finished, filling with silence write = %ld, read = %ld", rSBI.dwNextWriteOffset, rSBI.dwNextReadOffset);
		} else {
#line 919
			DS_CHECK((rSBI.pDSBuff)->Lock( rSBI.dwNextWriteOffset , rSBI.dwNotifySize, &lp1, &dwLimitP1, &lp2, &dwLimitP2, 0))
			if (lp2 || dwLimitP2 || dwLimitP1 != rSBI.dwNotifySize)
#line 922
				throw Exceptf(__FILE__, __LINE__, "Stream buffer lock was not monolithic");
			DWORD dwLeft = rSBI.pSI->GetSize() - rSBI.dwNextReadOffset;
			if (dwLeft >= rSBI.dwNotifySize) {
				memcpy(lp1, rSBI.pSI->GetSamples() + rSBI.dwNextReadOffset, rSBI.dwNotifySize);
				rSBI.dwNextReadOffset += rSBI.dwNotifySize;
				rSBI.dwNextWriteOffset = (rSBI.dwNotifySize + rSBI.dwNextWriteOffset) % rSBI.dwBufferSize;
#line 939
				DS_CHECK((rSBI.pDSBuff)->Unlock(lp1, dwLimitP1, lp2, dwLimitP2))
			} else {
				if (!rSBI.bLoop) {
					memcpy(lp1, rSBI.pSI->GetSamples() + rSBI.dwNextReadOffset, dwLeft);
					DWORD dwSilence = rSBI.dwNotifySize - dwLeft;
					memset((char *)lp1 + dwLeft, rSBI.pSI->GetSilence(), dwSilence);
					rSBI.dwNextReadOffset = 0;
					rSBI.dwNextWriteOffset = (dwSilence + dwLeft + rSBI.dwNextWriteOffset) % rSBI.dwBufferSize;
					rSBI.bFoundEnd = true;
				} else {
					do {
						dwLeft = rSBI.pSI->GetSize() - rSBI.dwNextReadOffset;
						DWORD dwSize = rSBI.dwNotifySize - dwWritten;
						if (dwLeft <= dwSize) {
							memcpy((char *)lp1 + dwWritten, rSBI.pSI->GetSamples() + rSBI.dwNextReadOffset, dwLeft);
							dwWritten += dwLeft;
							rSBI.dwNextReadOffset += dwLeft;
							rSBI.dwNextReadOffset %= rSBI.pSI->GetSize();
						} else {
							memcpy((char *)lp1 + dwWritten, rSBI.pSI->GetSamples() + rSBI.dwNextReadOffset, dwSize);
							dwWritten += dwSize;
							rSBI.dwNextReadOffset += dwSize;
						}
					} while (dwWritten < rSBI.dwNotifySize);
					rSBI.dwNextWriteOffset = (dwWritten + rSBI.dwNextWriteOffset) % rSBI.dwBufferSize;
				}
#line 1007
				DS_CHECK((rSBI.pDSBuff)->Unlock(lp1, dwLimitP1, lp2, dwLimitP2))
			}
		}
		return true;
	} catch (const Exceptf &e) {
		dsprintf("Unable to fill streaming Sound Buffer because\n%s", e.m_text);
	}
	return false;
}

void CDxSound::Play(const DxSHandle &rSH, const CDxSoundFX &rFX)
{
	EnterCriticalSection(&s_CS);
	AgeAllSounds();
	CSoundInfo *pSI = GetSI(rSH);
	if (pSI) {
		pSI->m_FX = rFX;
		if (pSI->Play() != DS_OK)
			dsprintf("Error playing sound by SoundHandle");
	}
	LeaveCriticalSection(&s_CS);
}

void CDxSound::Play(const DxSHandle &rSH) const
{
	EnterCriticalSection(&s_CS);
	CSoundInfo *pSI = GetSI(rSH);
	if (pSI) {
		AgeAllSounds();
		if (pSI->Play() != DS_OK)
			dsprintf("Error playing sound by SoundHandle");
	}
	LeaveCriticalSection(&s_CS);
}

void CDxSound::Pause(const DxSHandle &rSH) const
{
	EnterCriticalSection(&s_CS);
	CSoundInfo *pSI = GetSI(rSH);
	if (pSI) {
		if (rSH.IsValid()) {
			pSI->m_pDSBuff->Stop();
			pSI->m_bPaused = true;
		}
	}
	LeaveCriticalSection(&s_CS);
}

void CDxSound::Stop(const DxSHandle &rSH) const
{
	EnterCriticalSection(&s_CS);
	CSoundInfo *pSI = GetSI(rSH);
	if (pSI) {
		HRESULT hr = pSI->m_pDSBuff->Stop();
		pSI->m_bPaused = false;
		if (hr == DS_OK && pSI->m_eType != eStream)
			pSI->m_pDSBuff->SetCurrentPosition(0);
	}
	LeaveCriticalSection(&s_CS);
}

void CDxSound::MuteAll(bool bState)
{
	if (s_pPDSB) {
		EnterCriticalSection(&s_CS);
		dsprintf("Entering MuteAll bState = %s", bState ? "true" : "false");
		for (unsigned int i = 0; i < s_nBuffersUsed; i++)
#line 1120
			DS_CHECK(s_aSI[i].m_pDSBuff->SetVolume( bState ? DSBVOLUME_MIN : DSBVOLUME_MAX))
		LeaveCriticalSection(&s_CS);
	}
}

void CDxSound::PauseAll(bool bState)
{
	DWORD dwStatus = 0;
	dsprintf("Entering PauseAll bState = %s", bState ? "true" : "false");
	if (s_pPDSB) {
		EnterCriticalSection(&s_CS);
		for (unsigned int i = 0; i < s_nBuffersUsed; i++) {
			if (bState) {
#line 1143
				DS_CHECK(s_aSI[i].GetStatus(dwStatus))
				if (dwStatus & DSBSTATUS_PLAYING) {
					s_aSI[i].m_bPaused = true;
					DS_CHECK(s_aSI[i].m_pDSBuff->Stop())
				}
			} else {
				if (s_aSI[i].m_SH.IsValid() && s_aSI[i].m_bPaused) {
					dsprintf("Restarting buffer %d", i);
					s_aSI[i].m_bPaused = false;
#line 1160
					DS_CHECK(s_aSI[i].m_pDSBuff->Play(0,0, ( (s_aSI[i].m_FX.GetLoop() == true) || (eStream == s_aSI[i].m_eType)) ? DSBPLAY_LOOPING :0))
				}
			}
		}
		LeaveCriticalSection(&s_CS);
	}
}

void CDxSound::StopMySounds() const
{
	EnterCriticalSection(&s_CS);
	for (unsigned int i = 0; i < s_nBuffersUsed; i++)
		if (this == s_aSI[i].m_SH.m_pOwner)
			Stop(s_aSI[i].m_SH);
	LeaveCriticalSection(&s_CS);
}

void CDxSound::StopAll() const
{
	EnterCriticalSection(&s_CS);
	dsprintf("StopAll called");
	for (unsigned int i = 0; i < s_nBuffersUsed; i++)
		Stop(s_aSI[i].m_SH);
	LeaveCriticalSection(&s_CS);
}

void CDxSound::SetEffects(const DxSHandle &rSH, const CDxSoundFX &rSFX) const
{
	EnterCriticalSection(&s_CS);
	CSoundInfo *pSI = GetSI(rSH);
	try {
		if (pSI && pSI->m_pDSBuff) {
#line 1213
			DS_CHECK(pSI->m_pDSBuff->SetVolume(rSFX.GetVolume()))
			DS_CHECK(pSI->m_pDSBuff->SetFrequency(rSFX.GetPitch()))
			DS_CHECK(pSI->m_pDSBuff->SetPan(rSFX.GetPan()))
			pSI->m_FX = rSFX;
		}
	} catch (const Exceptf &e) {
		dsprintf("%s", e.m_text);
	}
	LeaveCriticalSection(&s_CS);
}

bool CDxSound::GetIsPlaying(const DxSHandle &rSH) const
{
	DWORD dwStatus = 0;
	EnterCriticalSection(&s_CS);
	CSoundInfo *pSI = GetSI(rSH);
	if (pSI)
		pSI->m_pDSBuff->GetStatus(&dwStatus);
	LeaveCriticalSection(&s_CS);
	bool bPlaying = dwStatus & DSBSTATUS_PLAYING;
	return bPlaying;
}

void CDxSound::GPlay(const void *pGroup) const
{
	EnterCriticalSection(&s_CS);
	AgeAllSounds();
	for (unsigned int i = 0; i < s_nBuffersUsed; i++)
		if (IsInGroup(i, pGroup) && s_aSI[i].Play() != DS_OK)
			dsprintf("Error in GPlay playing slot %d", i);
	LeaveCriticalSection(&s_CS);
}

void CDxSound::GPause(const void *pGroup) const
{
	EnterCriticalSection(&s_CS);
	for (unsigned int i = 0; i < s_nBuffersUsed; i++)
		if (IsInGroup(i, pGroup))
			Pause(s_aSI[i].m_SH);
	LeaveCriticalSection(&s_CS);
}

void CDxSound::GStop(const void *pGroup) const
{
	EnterCriticalSection(&s_CS);
	for (unsigned int i = 0; i < s_nBuffersUsed; i++)
		if (IsInGroup(i, pGroup))
			Stop(s_aSI[i].m_SH);
	LeaveCriticalSection(&s_CS);
}

void CDxSound::GSetEffects(const void *pGroup, const CDxSoundFX &rFX) const
{
	EnterCriticalSection(&s_CS);
	try {
		for (unsigned int i = 0; i < s_nBuffersUsed; i++)
			if (IsInGroup(i, pGroup))
				SetEffects(s_aSI[i].m_SH, rFX);
	} catch (const Exceptf &e) {
		dsprintf("%s", e.m_text);
	}
	LeaveCriticalSection(&s_CS);
}

bool CDxSound::InitDSBuffer(CSoundInfo &rSI, DWORD dwBytes)
{
	DSBUFFERDESC DSBuffDesc = {0};
	void *lp1 = 0;
	void *lp2 = 0;
	DWORD dwLimitP1 = 0;
	DWORD dwLimitP2 = 0;
	EnterCriticalSection(&s_CS);
	dsprintf("Entering InitDSBuffer. Instance %ld, wave %s", m_nInstance, rSI.m_name);
	try {
		if (!s_pDS)
#line 1359
			throw Exceptf(__FILE__, __LINE__, "DirectSound Object not Created...");
		if (!rSI.m_format || !rSI.m_samples)
#line 1363
			throw Exceptf(__FILE__, __LINE__, "InitDSBuffer sent a Sound Info with bad wave...");
		DSBuffDesc.dwSize = sizeof DSBuffDesc;
		DSBuffDesc.dwFlags = DSBCAPS_GETCURRENTPOSITION2 | DSBCAPS_CTRLPOSITIONNOTIFY | DSBCAPS_GLOBALFOCUS | DSBCAPS_CTRLDEFAULT | DSBCAPS_STATIC;
		DSBuffDesc.lpwfxFormat = rSI.m_format;
		if (!dwBytes)
			dwBytes = rSI.m_samplesSize;
		DSBuffDesc.dwBufferBytes = dwBytes;
#line 1375
		DS_CHECK(s_pDS->CreateSoundBuffer(&DSBuffDesc, &rSI.m_pDSBuff, NULL))
#line 1378
		DS_CHECK((rSI.m_pDSBuff)->Lock( 0, DSBuffDesc.dwBufferBytes, &lp1, &dwLimitP1, &lp2, &dwLimitP2, 0))
		memcpy(lp1, rSI.m_samples, dwLimitP1);
		if (dwLimitP2)
			memcpy(lp2, rSI.GetSamples() + dwLimitP1, dwLimitP2);
#line 1387
		DS_CHECK((rSI.m_pDSBuff)->Unlock(lp1, dwLimitP1, lp2, dwLimitP2))
		DS_CHECK(rSI.m_pDSBuff->SetVolume(rSI.m_FX.GetVolume()))
		DS_CHECK(rSI.m_pDSBuff->SetPan(rSI.m_FX.GetPan()))
		DS_CHECK(rSI.m_pDSBuff->SetFrequency(rSI.m_FX.GetPitch()))
		if (s_nBuffersUsed < eMaxSounds)
			s_nBuffersUsed++;
		LeaveCriticalSection(&s_CS);
		return true;
	} catch (const Exceptf &e) {
		dsprintf("%s", e.m_text);
		LeaveCriticalSection(&s_CS);
	}
	return false;
}

void CDxSound::AgeAllSounds() const
{
	for (unsigned int i = 0; i < s_nBuffersUsed; i++)
		s_aSI[i].Age();
}

int CDxSound::FindCachedSound(const char *pName, const CDxSoundFX &rFX, const void *pGroup) const
{
	int nFound = -1;
	for (unsigned int i = 0; i < s_nBuffersUsed; i++) {
		if (pGroup == s_aSI[i].m_SH.m_pGroup && s_aSI[i].m_FX == rFX && s_aSI[i].m_eType == eStatic && !strcmp(pName, s_aSI[i].m_name)) {
			nFound = i;
			break;
		}
	}
	return nFound;
}

unsigned int CDxSound::FindBufferToUse()
{
	DWORD dwStatus = 0;
	unsigned int nSlotToUse = eMaxSounds;
	bool bPlaying = true;
	if (s_nBuffersUsed < eMaxSounds) {
		dsprintf("Vacancy available, using slot = %d", s_nBuffersUsed);
		nSlotToUse = s_nBuffersUsed;
		dsprintf("Incrementing s_nBuffersUsed to %d", nSlotToUse);
		return nSlotToUse;
	}
	for (unsigned int nSlot = 0; nSlot < eMaxSounds; nSlot++) {
		try {
#line 1473
			DS_CHECK(s_aSI[nSlot].GetStatus(dwStatus))
			bool bThisPlaying = dwStatus & DSBSTATUS_PLAYING;
			if (nSlotToUse == eMaxSounds || !bThisPlaying && bPlaying || bThisPlaying == bPlaying && s_aSI[nSlot].m_nAge > s_aSI[nSlotToUse].m_nAge) {
				nSlotToUse = nSlot;
				bPlaying = bThisPlaying;
			}
		} catch (const Exceptf &e) {
			dsprintf("%s ", e.m_text);
			dsprintf("Failed to GetStatus of s_aSI[%d]", nSlot);
		}
	}
	if (nSlotToUse >= eMaxSounds)
#line 1500
		throw Exceptf(__FILE__, __LINE__, "Bad nSlotToUse found (d%)", nSlotToUse);
	if (bPlaying) {
		dsprintf("Instance %ld Stopping buffer in slot %d (%s) ", m_nInstance, nSlotToUse, s_aSI[nSlotToUse].m_name);
		s_aSI[nSlotToUse].m_SH.m_bValid = false;
		s_aSI[nSlotToUse].m_bPaused = false;
		s_aSI[nSlotToUse].m_eType = eStatic;
#line 1509
		DS_CHECK(s_aSI[nSlotToUse].m_pDSBuff->Stop())
	}
	s_aSI[nSlotToUse].m_pDSBuff->Release();
	dsprintf("Instance %ld Releasing buffer in slot %d. (%s)", m_nInstance, nSlotToUse, s_aSI[nSlotToUse].m_name);
	return nSlotToUse;
}

unsigned int CDxSound::GetSoundThreadIndex()
{
	unsigned int nIndex = eMaxStreams;
	for (unsigned int i = 0; i < eMaxStreams; i++) {
		if (!m_hSoundThreads[i]) {
			nIndex = i;
			break;
		}
	}
	if (nIndex >= eMaxStreams)
#line 1547
		throw Exceptf(__FILE__, __LINE__, "Sound thread index too large (%d)", nIndex);
	return nIndex;
}

#define DS_FLAG(flag) { flag, #flag }

void CDxSound::DumpCaps()
{
	DSCAPS dsCaps;
	dsCaps.dwSize = sizeof dsCaps;
	if (s_pDS) {
#line 1573
		DS_CHECK(s_pDS->GetCaps(&dsCaps))
		struct {
			DWORD dwFlag;
			const char *pName;
		} aFlags[] = {
			DS_FLAG(DSCAPS_CERTIFIED),
			DS_FLAG(DSCAPS_CONTINUOUSRATE),
			DS_FLAG(DSCAPS_EMULDRIVER),
			DS_FLAG(DSCAPS_PRIMARY16BIT),
			DS_FLAG(DSCAPS_PRIMARY8BIT),
			DS_FLAG(DSCAPS_PRIMARYMONO),
			DS_FLAG(DSCAPS_PRIMARYSTEREO),
			DS_FLAG(DSCAPS_SECONDARY16BIT),
			DS_FLAG(DSCAPS_SECONDARY8BIT),
			DS_FLAG(DSCAPS_SECONDARYMONO),
			DS_FLAG(DSCAPS_SECONDARYSTEREO)
		};
		dsprintf("#####################################################");
		dsprintf("Direct Sound Device and Driver Capabilities: ");
		for (int i = 0; i < sizeof aFlags / sizeof aFlags[0]; i++)
			if (dsCaps.dwFlags & aFlags[i].dwFlag)
				dsprintf("Direct Sound Caps flag: %s", aFlags[i].pName);
		dsprintf("dwSize = %d", dsCaps.dwSize);
		dsprintf("dwFlags = %d", dsCaps.dwFlags);
		dsprintf("dwMinSecondarySampleRate = %d", dsCaps.dwMinSecondarySampleRate);
		dsprintf("dwMaxSecondarySampleRate = %d", dsCaps.dwMaxSecondarySampleRate);
		dsprintf("dwPrimaryBuffers = %d", dsCaps.dwPrimaryBuffers);
		dsprintf("dwMaxHwMixingAllBuffers = %d", dsCaps.dwMaxHwMixingAllBuffers);
		dsprintf("dwMaxHwMixingStaticBuffers = %d", dsCaps.dwMaxHwMixingStaticBuffers);
		dsprintf("dwMaxHwMixingStreamingBuffers = %d", dsCaps.dwMaxHwMixingStreamingBuffers);
		dsprintf("dwFreeHwMixingAllBuffers = %d", dsCaps.dwFreeHwMixingAllBuffers);
		dsprintf("dwFreeHwMixingStaticBuffers = %d", dsCaps.dwFreeHwMixingStaticBuffers);
		dsprintf("dwFreeHwMixingStreamingBuffers = %d", dsCaps.dwFreeHwMixingStreamingBuffers);
		dsprintf("dwMaxHw3DAllBuffers = %d", dsCaps.dwMaxHw3DAllBuffers);
		dsprintf("dwMaxHw3DStaticBuffers = %d", dsCaps.dwMaxHw3DStaticBuffers);
		dsprintf("dwMaxHw3DStreamingBuffers = %d", dsCaps.dwMaxHw3DStreamingBuffers);
		dsprintf("dwFreeHw3DAllBuffers = %d", dsCaps.dwFreeHw3DAllBuffers);
		dsprintf("dwFreeHw3DStaticBuffers = %d", dsCaps.dwFreeHw3DStaticBuffers);
		dsprintf("dwFreeHw3DStreamingBuffers = %d", dsCaps.dwFreeHw3DStreamingBuffers);
		dsprintf("dwTotalHwMemBytes = %d", dsCaps.dwTotalHwMemBytes);
		dsprintf("dwFreeHwMemBytes = %d", dsCaps.dwFreeHwMemBytes);
		dsprintf("dwMaxContigFreeHwMemBytes = %d", dsCaps.dwMaxContigFreeHwMemBytes);
		dsprintf("dwUnlockTransferRateHwBuffers = %d", dsCaps.dwUnlockTransferRateHwBuffers);
		dsprintf("dwPlayCpuOverheadSwBuffers = %d", dsCaps.dwPlayCpuOverheadSwBuffers);
		dsprintf("dwReserved1 = %d", dsCaps.dwReserved1);
		dsprintf("dwReserved2 = %d", dsCaps.dwReserved2);
		dsprintf("#####################################################");
	}
}

CDxSound::CSoundInfo::CSoundInfo() : m_pDSBuff(0), m_nAge(0xffffffff), m_eType(eStatic), m_bPaused(false)
{
	int nIndex = s_numSI++;
	m_SH.m_nIndex = nIndex;
}

CDxSound::CSoundInfo::~CSoundInfo() {}

CDxSound::CSoundInfo *CDxSound::GetSI(const DxSHandle &rSH) const
{
	int n = rSH.m_nIndex;
	if (n == s_aSI[n].m_SH.m_nIndex && rSH.m_nSerial == s_aSI[n].m_SH.m_nSerial
		&& rSH.m_pOwner == s_aSI[n].m_SH.m_pOwner && rSH.m_bValid && s_aSI[n].m_SH.m_bValid)
		return &s_aSI[n];
	return 0;
}

void CDxSound::ShowDSError(HRESULT error)
{
	switch (error) {
	case DSERR_ALLOCATED:
		dsprintf("DSERR_ALLOCATED: The request failed because resources, such as a priority level, were already in use by another caller.");
		break;
	case DSERR_ALREADYINITIALIZED:
		dsprintf("DSERR_ALREADYINITIALIZED:\tThe object is already initialized.");
		break;
	case DSERR_BADFORMAT:
		dsprintf("DSERR_BADFORMAT: The specified wave format is not supported.");
		break;
	case DSERR_BUFFERLOST:
		dsprintf("DSERR_BUFFERLOST: The buffer memory has been lost and must be restored.");
		break;
	case DSERR_CONTROLUNAVAIL:
		dsprintf("DSERR_CONTROLUNAVAIL: The control (volume, pan, and so forth) requested by the caller is not available.");
		break;
	case DSERR_GENERIC:
		dsprintf("DSERR_GENERIC:\tAn undetermined error occurred inside the DirectSound subsystem.");
		break;
	case DSERR_INVALIDCALL:
		dsprintf("DSERR_INVALIDCALL:\tThis function is not valid for the current state of this object.");
		break;
	case DSERR_INVALIDPARAM:
		dsprintf("DSERR_INVALIDPARAM: An invalid parameter was passed to the returning function.");
		break;
	case DSERR_NOAGGREGATION:
		dsprintf("DSERR_NOAGGREGATION: The object does not support aggregation.");
		break;
	case DSERR_NODRIVER:
		dsprintf("DSERR_NODRIVER: No sound driver is available for use.");
		break;
	case DSERR_OTHERAPPHASPRIO:
		dsprintf("DSERR_OTHERAPPHASPRIO: This value is obsolete and is not used.");
		break;
	case DSERR_OUTOFMEMORY:
		dsprintf("DSERR_OUTOFMEMORY: The DirectSound subsystem could not allocate sufficient memory to complete the caller's request.");
		break;
	case DSERR_PRIOLEVELNEEDED:
		dsprintf("DSERR_PRIOLEVELNEEDED: The caller does not have the priority level required for the function to succeed.");
		break;
	case DSERR_UNINITIALIZED:
		dsprintf("DSERR_UNINITIALIZED: The IDirectSound::Initializemethod has not been called or has not been called successfully before other methods were called.");
		break;
	case DSERR_UNSUPPORTED:
		dsprintf("DSERR_UNSUPPORTED: The function called is not supported at this time.");
		break;
	default:
		dsprintf("Unknown Error Code: %d", error);
	}
}
