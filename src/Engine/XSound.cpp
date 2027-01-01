// Sounds of a sprite, scene or toy: the list of its sound files, and playing them through CDxSound.
#include "PetzCommon.h"
#include "DxSound.h"
#include "XSound.h"
#include "Exceptf.h"
#include "ShlGlobals.h"
#include "DlgGlobals.h"
#include "SSvGlobals.h"
#include "WarnErr.h"

static const char cSoundPathTagString[] = "Sounds root path=";

char XSound::s_pSoundNameBuffer[MAX_PATH];

class XSound::XSoundManager : public CDxSound {
};

// The volume of 0 to 100 in hundredths of decibels below full, the pan of -100 to 100 bent towards
// the middle, the pitch times ten
inline CDxSoundFX::CDxSoundFX(const XSoundFX &rFX)
{
	Set((rFX.m_volume - 100) * 100, rFX.m_pan * rFX.m_pan * rFX.m_pan / 100, rFX.m_pitch * 10, rFX.m_loop != 0);
}

XSound::XSound()
{
	m_isInited = false;
	m_count = 0;
	m_names = 0;
	m_manager = 0;
	m_offsets = 0;
	m_path[0] = 0;
	m_effects.Reset();
}

XSound::~XSound()
{
	SafeDelete(m_offsets);
	SafeDelete(m_names);
	SafeDelete(m_manager);
}

bool XSound::XSoundInit(const char *list)
{
	static bool soundfailedwarninggiven = false;
	static bool _8bitsoundwarninggiven = false;
	SafeDelete(m_offsets);
	SafeDelete(m_names);
	SafeDelete(m_manager);
	try {
		m_manager = new XSoundManager;
		if (!m_manager)
#line 98
			throw Exceptf(__FILE__, __LINE__, "SoundManager class failed to construct itself.");
		if (!m_manager->Init(g_ShlGlobals->m_soundWindow, DSSCL_PRIORITY)) {
			if (!soundfailedwarninggiven)
				WarnErr::WarningMessageWithShutoff((ErrorType)0x10, 0x159f, 0x1589, &g_DlgGlobals->m_16c, 0, 0, 0, 0);
			soundfailedwarninggiven = true;
#line 108
			throw Exceptf(__FILE__, __LINE__, "SoundManager class was unable to initialize.");
		}
		if (list) {
			LoadSoundList(list);
			m_offsets = new XMemory(m_libraries);
			if (!m_offsets)
#line 120
				throw Exceptf(__FILE__, __LINE__, "SoundFile XMemory object failed to construct itself.");
		}
	} catch (const Exceptf &e) {
		SafeDelete(m_offsets);
		SafeDelete(m_names);
		SafeDelete(m_manager);
		dprintf("XSound class failed to init because: \"%s\"", e.m_text);
		m_isInited = false;
		return false;
	}
	if (!_8bitsoundwarninggiven && m_manager->m_wBits == 8)
		WarnErr::WarningMessageWithShutoff((ErrorType)0x32, 0x159f, 0x1589, &g_DlgGlobals->m_16f, 0, 0, 0, 0);
	_8bitsoundwarninggiven = true;
	m_isInited = true;
	return true;
}

void XSound::LoadSoundList(const char *list)
{
	char line[MAX_PATH];
	m_count = 0;
	m_path[0] = 0;
	m_names = new XMemory(m_libraries);
	if (!m_names)
#line 156
		throw Exceptf(__FILE__, __LINE__, "SoundList XMemory object failed to construct itself.");
	if (m_names->XLoadFromFile(list, "rt", 4, false))
#line 160
		throw Exceptf(__FILE__, __LINE__, "Unable to load sound list \"%s\"", list);
	m_names->XLock(false, false);
	m_names->fgets(line, MAX_PATH);
	if (strncmp(cSoundPathTagString, line, strlen(cSoundPathTagString))) {
		m_names->XUnlock();
		m_path[0] = 0;
#line 171
		throw Exceptf(__FILE__, __LINE__, "Unable to parse sound list \"%s\", expected first line to be \"%s\"\n but found \"%s\" instead.", list, cSoundPathTagString, line);
	}
	strcpy(m_path, "\\");
	strcat(m_path, strchr(line, '=') + 1);
	*strchr(m_path, '\n') = 0;
	if (g_ShlGlobals->m_18) {
		char folder[] = "\\..\\AlpoSounds";
		strcat(_strrev(m_path), _strrev(folder));
		_strrev(m_path);
	}
	while (m_names->fgets(line, MAX_PATH) && line[0] != '\n')
		m_count++;
	m_names->rewind();
	m_names->XUnlock();
}

// guessed names
static inline bool SoundsAreOn()
{
	return g_ShlGlobals
		&& (g_ShlGlobals->m_2b ? !g_SSvGlobals || g_SSvGlobals->m_08 : g_ShlGlobals->m_380)
		&& (!g_ShlGlobals->m_382 || g_ShlGlobals->m_28 && g_ShlGlobals->m_shellMode != 5);
}

DxSHandle XSound::XSoundPlay(unsigned int sound, const XSoundFX &effects, const void *group)
{
	DxSHandle handle;
	if (m_isInited && SoundsAreOn()) {
		try {
			const char *name = GetSoundName(sound);
			cprintf(8, "Attempting to play sound Index: %d, Name: %s", sound, name);
			cprintf(8, "Volume : %d, Pan: %d", effects.m_volume, effects.m_pan);
			if (!m_manager || !m_offsets)
#line 235
				throw Exceptf(__FILE__, __LINE__, "Null Pointers XSoundPlay( soundIndex )");
			handle = m_manager->PlayCachedSound(name, effects, group);
			if (!handle.IsValid()) {
				ErrorType error = m_offsets->XLoadFromFile(name, "rb", 4, false);
				if (error) {
					if (error == 6 || error == 0xe)
#line 247
						throw Exceptf(__FILE__, __LINE__, "Unable to find sound file: \"%s\"", name);
#line 249
					throw Exceptf(__FILE__, __LINE__, "Unknown error sound file: \"%s\"", name);
				}
				handle = m_manager->CacheAndPlaySound(name, m_offsets->XLock(false, false), m_offsets->GetSize(), effects, group);
				m_offsets->XUnlock();
			}
		} catch (const Exceptf &e) {
			dprintf("Unable to play sound because:\n%s", e.m_text);
			handle.m_bValid = false;
		}
	}
	return handle;
}

DxSHandle XSound::XSoundPlay(const char *name, XMemory &memory, const XSoundFX &effects, const void *group)
{
	DxSHandle handle;
	if (m_isInited && SoundsAreOn()) {
		try {
			cprintf(8, "Attempting to play sound Index: %d, Name: %s", name);
			cprintf(8, "Volume : %d, Pan: %d", effects.m_volume, effects.m_pan);
			if (!m_manager || !m_offsets)
#line 287
				throw Exceptf(__FILE__, __LINE__, "Null Pointers XSoundPlay( soundIndex )");
			handle = m_manager->PlayCachedSound(name, effects, group);
			if (!handle.IsValid()) {
				m_offsets->XAllocate(memory.GetSize(), 0);
				m_offsets->XLock(false, false);
				memory.XLock(false, false);
				memcpy(m_offsets->GetPointer(), memory.GetPointer(), memory.GetSize());
				memory.XUnlock();
				m_offsets->XUnlock();
				handle = m_manager->CacheAndPlaySound(name, m_offsets->XLock(false, false), m_offsets->GetSize(), effects, group);
				m_offsets->XUnlock();
			}
		} catch (const Exceptf &e) {
			dprintf("Unable to play sound because:\n%s", e.m_text);
			handle.m_bValid = false;
		}
	}
	return handle;
}

DxSHandle XSound::XSoundPlay(const char *name, const XSoundFX &effects, const void *group) const
{
	DxSHandle handle;
	if (m_isInited && SoundsAreOn() && m_manager)
		handle = m_manager->Play(name, effects, group);
	return handle;
}

void XSound::XSoundPlay(const DxSHandle &handle) const
{
	if (m_manager)
		m_manager->Play(handle);
}

void XSound::XSoundPause(const DxSHandle &handle) const
{
	if (m_manager)
		m_manager->Pause(handle);
}

void XSound::XSoundStop(const DxSHandle &handle) const
{
	if (m_manager)
		m_manager->Stop(handle);
}

void XSound::XSoundPauseAll(bool state)
{
	CDxSound::PauseAll(state);
}

void XSound::XSoundMuteAll(bool state)
{
	CDxSound::MuteAll(state);
}

void XSound::XSoundSetGroupEffects(const void *group, const XSoundFX &effects) const
{
	if (m_manager)
		m_manager->GSetEffects(group, effects);
}

void XSound::XSoundPlayGroup(const void *group) const
{
	if (m_manager)
		m_manager->GPlay(group);
}

void XSound::XSoundPauseGroup(const void *group) const
{
	if (m_manager)
		m_manager->GPause(group);
}

void XSound::XSoundStopGroup(const void *group) const
{
	if (m_manager)
		m_manager->GStop(group);
}

void XSound::XSoundStopAll() const
{
	if (m_manager)
		m_manager->StopAll();
}

void XSound::XSoundStopMine() const
{
	if (m_manager)
		m_manager->StopMySounds();
}

bool XSound::XSoundQueue(unsigned int, const XSoundFX &)
{
	return false;
}

void XSound::XSoundEmptyQueue() {}

unsigned int XSound::XSoundQueueSize()
{
	return 0;
}

char *XSound::GetSoundName(unsigned int sound)
{
	char line[MAX_PATH];
	if (!m_names)
#line 503
		throw Exceptf(__FILE__, __LINE__, "Sound list not initialized?!");
	if (sound >= m_count)
#line 507
		throw Exceptf(__FILE__, __LINE__, "Bad sound number?!: %ld (%ld nsounds)", sound, m_count);
	m_names->rewind();
	m_names->XLock(false, false);
	m_names->fgets(line, MAX_PATH);
	sound++;
	while (sound--)
		m_names->fgets(line, MAX_PATH);
	if (!strlen(line))
#line 524
		throw Exceptf(__FILE__, __LINE__, "szBuffer is zero length");
	m_names->XUnlock();
	strcpy(s_pSoundNameBuffer, m_path);
	strcat(s_pSoundNameBuffer, "\\");
	strcat(s_pSoundNameBuffer, line);
	if (strchr(s_pSoundNameBuffer, '\n'))
		*strchr(s_pSoundNameBuffer, '\n') = 0;
	return s_pSoundNameBuffer;
}
