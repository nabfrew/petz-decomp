// The sound through DirectSound.
// Names of functions, types and statics true, also the fields named in the texts of the errors (m_DSCaps,
// m_pDSBuff, m_FX, m_eType, m_hSoundThreadsKilled, m_hSoundThreadsDie) and of the getters; the other
// fields' names are guessed. m_xxx: its place, use not known.
#ifndef DXSOUND_H
#define DXSOUND_H

#include "Wave.h"

class XSoundFX;		// what the game gives, see XSound.h

class CDxSoundFX {
public:
	CDxSoundFX() : m_lVolume(0), m_lPan(0), m_dwPitch(0), m_bLoop(false) {}
	// Guessed, only the effect is known: XSound.cpp makes one of these from its own XSoundFX, all four values
	// computed before the first is stored.
	CDxSoundFX(const XSoundFX &rFX);
	void Set(long lVolume, long lPan, unsigned long dwPitch, bool bLoop)
	{
		m_lVolume = lVolume;
		m_lPan = lPan;
		m_dwPitch = dwPitch;
		m_bLoop = bLoop;
	}
	bool operator==(const CDxSoundFX &rFX) const
	{
		return m_lVolume == rFX.m_lVolume && m_lPan == rFX.m_lPan && m_dwPitch == rFX.m_dwPitch;
	}
	long GetVolume() const { return m_lVolume; }
	long GetPan() const { return m_lPan; }
	unsigned long GetPitch() const { return m_dwPitch; }
	bool GetLoop() const { return m_bLoop; }

private:
	long m_lVolume;			// 0x00
	long m_lPan;			// 0x04
	unsigned long m_dwPitch;	// 0x08
	bool m_bLoop;			// 0x0c
};

class CDxSound;

// A sound that was started. It becomes invalid when its buffer is given to another sound.
class DxSHandle {
public:
	DxSHandle() : m_nIndex(0), m_nSerial(0), m_bValid(false), m_pGroup(0), m_pOwner(0) {}
	bool IsValid() const;
	void Set(const void *g, const CDxSound *o) { m_pGroup = g; m_nSerial++; m_pOwner = o; m_bValid = true; }
	void Set(const CDxSound *o, const void *g) { m_pGroup = g; m_nSerial++; m_pOwner = o; m_bValid = true; }
	const char *const GetName();

	int m_nIndex;		// 0x00  in CDxSound::s_aSI
	unsigned int m_nSerial;		// 0x04
	mutable bool m_bValid;		// 0x08
	const void *m_pGroup;		// 0x0c
	const CDxSound *m_pOwner;	// 0x10
};

class CDxSound {
public:
	enum { eMaxSounds = 80, eMaxStreams = 64, eStreamBufferEvents = 4 };
	enum ESoundType { eStatic, eStream };

	class CSoundInfo : public CWave {
	public:
		CSoundInfo();
		~CSoundInfo();
		HRESULT Play() { return Play(m_FX); }
		HRESULT Play(const CDxSoundFX &rFX)
		{
			HRESULT hr = DSERR_GENERIC;
			if (m_pDSBuff) {
				m_nAge = 0;
				hr = m_pDSBuff->Play(0, 0, rFX.GetLoop());
			}
			m_bPaused = false;
			return hr;
		}
		void Stop()
		{
			if (m_pDSBuff)
				m_pDSBuff->Stop();
			m_bPaused = false;
		}
		HRESULT GetStatus(DWORD &rdwStatus) const
		{
			HRESULT hr = DSERR_GENERIC;
			if (m_pDSBuff)
				hr = m_pDSBuff->GetStatus(&rdwStatus);
			return hr;
		}
		void Age()
		{
			if (m_nAge < 0xffffffff)
				m_nAge++;
		}

		IDirectSoundBuffer *m_pDSBuff;	// 0x128
		CDxSoundFX m_FX;		// 0x12c
		unsigned int m_nAge;		// 0x13c  -1: not used
		DxSHandle m_SH;			// 0x140
		ESoundType m_eType;		// 0x154
		bool m_bPaused;			// 0x158

		static unsigned int s_numSI;
	};

	// what a new thread gets
	struct StreamingSoundInfo {
		CDxSound *pThis;		// 0x00
		bool bLoop;			// 0x04
		unsigned int nThreadIndex;	// 0x08
		unsigned int nSlot;		// 0x0c
		DxSHandle *pSH;			// 0x10
		DWORD dwBufferSize;		// 0x14
		DWORD dwNotifySize;		// 0x18
		HANDLE hFill;			// 0x1c
		HANDLE hStop;			// 0x20
		HANDLE hDie;			// 0x24
		HANDLE hStarted;		// 0x28
	};

	struct StreamingBufferInfo {
		bool bLoop;			// 0x00
		DWORD dwNotifySize;		// 0x04
		DWORD dwBufferSize;		// 0x08
		CSoundInfo *pSI;		// 0x0c
		DWORD dwNextReadOffset;		// 0x10
		DWORD dwNextWriteOffset;	// 0x14
		bool bFoundEnd;			// 0x18
		IDirectSoundBuffer *pDSBuff;	// 0x1c
	};

	CDxSound();
	virtual ~CDxSound();
	void Free();
	static void dsprintf(const char *, ...);
	bool Init(HWND hWnd, DWORD dwLevel);
	const DxSHandle Play(const char *pName, const CDxSoundFX &rFX, const void *pGroup);
	const DxSHandle PlayCachedSound(const char *pName, const CDxSoundFX &rFX, const void *pGroup);
	const DxSHandle CacheAndPlaySound(const char *pName, const void *pData, unsigned long dwSize, const CDxSoundFX &rFX, const void *pGroup);
	const DxSHandle CacheAndPlaySound(CWave &rWave, const CDxSoundFX &rFX, const void *pGroup, void *const hStop);
	const DxSHandle CreateStreamSound(CWave &rWave, const CDxSoundFX &rFX, const void *pGroup, void *const hStop);
	static void sDoStream(void *p);
	void doStream(StreamingSoundInfo *pSSI);
	bool StuffBuffer(StreamingBufferInfo &rSBI);
	void Play(const DxSHandle &rSH, const CDxSoundFX &rFX);
	void Play(const DxSHandle &rSH) const;
	void Pause(const DxSHandle &rSH) const;
	void Stop(const DxSHandle &rSH) const;
	static void MuteAll(bool bState);
	static void PauseAll(bool bState);
	void StopMySounds() const;
	void StopAll() const;
	void SetEffects(const DxSHandle &rSH, const CDxSoundFX &rSFX) const;
	bool GetIsPlaying(const DxSHandle &rSH) const;
	void GPlay(const void *pGroup) const;
	void GPause(const void *pGroup) const;
	void GStop(const void *pGroup) const;
	void GSetEffects(const void *pGroup, const CDxSoundFX &rFX) const;
	bool InitDSBuffer(CSoundInfo &rSI, DWORD dwBytes);
	void AgeAllSounds() const;
	int FindCachedSound(const char *pName, const CDxSoundFX &rFX, const void *pGroup) const;
	unsigned int FindBufferToUse();
	unsigned int GetSoundThreadIndex();
	void DumpCaps();
	CSoundInfo *GetSI(const DxSHandle &rSH) const;
	static void ShowDSError(HRESULT error);

	// Guessed. The original does not leave the critical section when the answer is yes.
	bool IsInGroup(unsigned int i, const void *pGroup) const
	{
		EnterCriticalSection(&s_CS);
		if (s_aSI[i].m_SH.IsValid() && s_aSI[i].m_SH.m_pGroup == pGroup)
			return true;
		LeaveCriticalSection(&s_CS);
		return false;
	}

	DSCAPS m_DSCaps;			// 0x004
	unsigned int m_nInstance;		// 0x064
	bool m_bInit;				// 0x068
	unsigned short m_wBits;			// 0x06a
	int m_06c[6];				// 0x06c
	unsigned int m_nStreams;		// 0x084
	HANDLE m_hSoundThreadsDie;		// 0x088
	int m_08c[3];				// 0x08c
	HANDLE m_hSoundThreads[eMaxStreams];	// 0x098
	HANDLE m_hSoundThreadsKilled[eMaxStreams];	// 0x198
	int m_298;				// 0x298

	static unsigned int s_nBuffersUsed;
	static CSoundInfo s_aSI[eMaxSounds];
	static IDirectSoundBuffer *s_pPDSB;
	static unsigned int s_nDxSoundRef;
	static CRITICAL_SECTION s_CS;
	static IDirectSound *s_pDS;
};

#endif
