#include "PetzCommon.h"
#include "Wave.h"
#include "Exceptf.h"

// guessed name: how long the format is, in bytes
#define FORMAT_SIZE(F) ((F)->wFormatTag == WAVE_FORMAT_PCM ? sizeof(PCMWAVEFORMAT) : sizeof(WAVEFORMATEX) + (F)->cbSize)

CWave::CWave() : m_format(0), m_004(-1), m_file(0), m_fileSize(0), m_114(0), m_samples(0), m_samplesSize(0), m_length(0), m_bits(16) {}

void CWave::Init()
{
	m_004 = -1;
	m_format = 0; m_samples = 0; m_file = 0; m_fileSize = 0; m_samplesSize = 0; m_length = 0; m_bits = 16;
}

CWave::~CWave()
{
	Free();
}

int CWave::MMPlay(int async, int loop) const
{
	if (m_file)
		return 0;
	return PlaySoundA(0, 0, (async ? SND_ASYNC : 0) | (loop ? SND_LOOP | SND_ASYNC : 0) | SND_NODEFAULT | SND_MEMORY);
}

bool CWave::QuickCheckValid(const char *name)
{
	DWORD got = 0;
	DWORD riff = 0;
	DWORD wave = 0;
	DWORD size = 0;
	HANDLE file = CreateFileA(name, GENERIC_READ, FILE_SHARE_READ, 0, OPEN_EXISTING, 0, 0);
	if (file == INVALID_HANDLE_VALUE)
		return false;
	if (GetFileSize(file, 0) < 12) {
		CloseHandle(file);
		return false;
	}
	ReadFile(file, &riff, 4, &got, 0);
	ReadFile(file, &size, 4, &got, 0);
	ReadFile(file, &wave, 4, &got, 0);
	CloseHandle(file);
	return riff == 0x46464952 && wave == 0x45564157;
}

void CWave::Free()
{
	if (m_samples) {
		delete m_samples;
		m_samples = 0;
	}
	if (m_format) {
		delete m_format;
		m_format = 0;
	}
	if (m_file) {
		delete m_file;
		m_file = 0;
	}
}

void CWave::ShowError(const char *text)
{
	cprintf(0, "%s", text);
}

void CWave::SetBitsPerSample(unsigned short bits)
{
	m_bits = bits;
}

int CWave::UnpackRiff()
{
	m_samplesSize = 0;
	int done = 0;
	int hasFormat = 0;
	int hasSamples = 0;
	SafeDelete(m_format);
	SafeDelete(m_samples);
	DWORD *p = (DWORD *)m_file;
	DWORD riff = *p++;
	DWORD size = *p++;
	DWORD wave = *p++;
	if (riff != 0x46464952 || wave != 0x45564157)
		return 0;
	BYTE *end = (BYTE *)p + (size - 4);
	try {
		while (!done) {
			DWORD id = *p++;
			DWORD length = *p++;
			switch (id) {
			case 0x20746d66:	// 'fmt '
				if (length < sizeof(WAVEFORMAT))
					return 0;
				m_format = (WAVEFORMATEX *)new char[FORMAT_SIZE((WAVEFORMATEX *)p)];
				memset(m_format, 0xfe, FORMAT_SIZE((WAVEFORMATEX *)p));
				memcpy(m_format, p, FORMAT_SIZE((WAVEFORMATEX *)p));
				hasFormat = 1;
				if (hasSamples)
					done = 1;
				break;
			case 0x61746164:	// 'data'
				m_samplesSize = length;
				m_samples = new char[length];
				memcpy(m_samples, p, length);
				hasSamples = 1;
				if (hasFormat)
					done = 1;
				break;
			}
			p = (DWORD *)((BYTE *)p + ((length + 1) & ~1));
			if ((BYTE *)p >= end)
				done = 1;
		}
		if (m_format->wFormatTag != WAVE_FORMAT_PCM)
			ConvertToPCM();
		m_length = m_samplesSize * 1000 / m_format->nSamplesPerSec;
		return 1;
	} catch (Exceptf e) {
		cprintf(0, "%s", e.m_text);
	}
	return 0;
}
