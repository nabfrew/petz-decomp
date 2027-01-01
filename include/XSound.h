// Sprites and scenes that make sounds.
// Names of functions and types true, of fields guessed.
// XSoundFX is what the game gives: volume 0 to 100, pan -100 to 100. CDxSoundFX (DxSound.h) has the same four
// fields in the units of DirectSound; XSound.cpp makes the second from the first for each call. Both names are true.
#ifndef XSOUND_H
#define XSOUND_H

#include "xdownload.h"

class DxSHandle;
class XMemory;

class XSoundFX {
public:
	void Reset() { m_volume = 100; m_pan = 0; m_pitch = 0; m_loop = false; }	// guessed name

	// guessed names, proven meaning: XSound.cpp makes a CDxSoundFX of them
	long m_volume;		// 0x0000  0 to 100
	long m_pan;		// 0x0004  -100 to 100
	long m_pitch;		// 0x0008
	bool m_loop;		// 0x000c
};

class XSound : public XDownload {
public:
	class XSoundManager;	// a CDxSound

	XSound();
	virtual ~XSound();
	bool XSoundInit(const char *);
	void LoadSoundList(const char *);
	DxSHandle XSoundPlay(unsigned int, const XSoundFX &, const void *);
	DxSHandle XSoundPlay(const char *, XMemory &, const XSoundFX &, const void *);
	DxSHandle XSoundPlay(const char *, const XSoundFX &, const void *) const;
	void XSoundPlay(const DxSHandle &) const;
	void XSoundPause(const DxSHandle &) const;
	void XSoundStop(const DxSHandle &) const;
	static void XSoundPauseAll(bool);
	static void XSoundMuteAll(bool);
	void XSoundSetGroupEffects(const void *, const XSoundFX &) const;
	void XSoundPlayGroup(const void *) const;
	void XSoundPauseGroup(const void *) const;
	void XSoundStopGroup(const void *) const;
	void XSoundStopAll() const;
	void XSoundStopMine() const;
	bool XSoundQueue(unsigned int, const XSoundFX &);
	void XSoundEmptyQueue();
	unsigned int XSoundQueueSize();
	char *GetSoundName(unsigned int);
	static char s_pSoundNameBuffer[MAX_PATH];

	XSoundFX m_effects;	// 0x0008
	bool m_isInited;	// 0x0018
	int m_count;	// 0x001c
	XMemory *m_names;	// 0x0020
	XMemory *m_offsets;	// 0x0024
	XSoundManager *m_manager;	// 0x0028
	char m_path[MAX_PATH];	// 0x002c
};

#endif
