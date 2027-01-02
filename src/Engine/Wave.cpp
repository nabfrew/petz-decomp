#include "PetzCommon.h"
#include <mmreg.h>
#include <msacm.h>
#include "Wave.h"
#include "Exceptf.h"

// guessed name: how long the format is, in bytes
#define FORMAT_SIZE(F) ((F)->wFormatTag == WAVE_FORMAT_PCM ? sizeof(PCMWAVEFORMAT) : sizeof(WAVEFORMATEX) + (F)->cbSize)

CWave::CWave() : m_format(0), m_004(-1), m_file(0), m_fileSize(0), m_114(0), m_samples(0), m_samplesSize(0), m_length(0), m_bits(16) {}

// Free looks at the fields of a CWave not yet made: harmless only if the memory was zero.
CWave::CWave(const CWave &from)
{
	Free();
	Init();
	m_114 = from.m_114;
	m_length = from.m_length;
	m_fileSize = from.m_fileSize;
	m_samplesSize = from.m_samplesSize;
	m_bits = from.m_bits;
	m_004 = from.m_004;
	m_file = new char[m_fileSize];
	memcpy(m_file, from.m_file, m_fileSize);
	m_samples = new char[m_samplesSize];
	memcpy(m_samples, from.m_samples, m_samplesSize);
	m_format = (WAVEFORMATEX *)new char[FORMAT_SIZE(from.m_format)];
	memset(m_format, 0xfe, FORMAT_SIZE(from.m_format));
	memcpy(m_format, from.m_format, FORMAT_SIZE(from.m_format));
	strcpy(m_name, from.m_name);
}

CWave &CWave::operator=(const CWave &from)
{
	if (this == &from)
		return *this;
	Free();
	Init();
	m_114 = from.m_114;
	m_length = from.m_length;
	m_fileSize = from.m_fileSize;
	m_samplesSize = from.m_samplesSize;
	m_bits = from.m_bits;
	m_004 = from.m_004;
	m_file = new char[m_fileSize];
	memcpy(m_file, from.m_file, m_fileSize);
	m_samples = new char[m_samplesSize];
	memcpy(m_samples, from.m_samples, m_samplesSize);
	int size = Max(FORMAT_SIZE(from.m_format), sizeof(WAVEFORMATEX));
	m_format = (WAVEFORMATEX *)new char[size];
	memset(m_format, 0xfe, size);
	memcpy(m_format, from.m_format, FORMAT_SIZE(from.m_format));
	strcpy(m_name, from.m_name);
	return *this;
}

void CWave::Init()
{
	m_format = 0; m_samples = 0; m_file = 0; m_fileSize = 0; m_samplesSize = 0; m_length = 0;
	m_004 = -1;
	m_bits = 16;
}

bool CWave::Create(const char *name, const void *data, unsigned long size)
{
	Free();
	Init();
	m_fileSize = size;
	m_file = new char[m_fileSize];
	memcpy(m_file, data, m_fileSize);
	strcpy(m_name, name);
	bool isGood = UnpackRiff() && m_file;
	if (!isGood)
		cprintf(0, "Failed to create Wave object File: %s", name);
	return isGood;
}

bool CWave::Create(const char *name)
{
	DWORD high = 0;
	DWORD got = 0;
	DWORD size;
	char *data;
	Free();
	Init();
	try {
		HANDLE file = CreateFile(name, GENERIC_READ, FILE_SHARE_READ, 0, OPEN_EXISTING, 0, 0);
		if (file == INVALID_HANDLE_VALUE)
			return false;
		size = GetFileSize(file, &high);
		if (high != 0 || size == 0xffffffff)
			throw;
		data = new char[size];
		ReadFile(file, data, size, &got, 0);
		if (!CloseHandle(file))
			throw Exceptf(GetLastError());
	} catch (...) {
#line 208
		cprintf(0, "Unknown exception generated in %s(%d)", __FILE__, __LINE__);
		throw;
	}
	bool created = Create(name, data, size);
	delete data;
	return created;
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

// The way through the chunks is that of DSParseWaveResource in dsutil.c, a published sample of the DirectX SDK.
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
	DWORD *start = p - 1;	// guessed: the size of a RIFF file counts from the word WAVE
	BYTE *end = (BYTE *)start + size;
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

int CWave::ConvertToPCM()
{
	if (m_format->wFormatTag != WAVE_FORMAT_PCM) {
		DWORD bytes = 0;
		DWORD size;
		acmMetrics(0, ACM_METRIC_MAX_SIZE_FORMAT, &size);
		size = Max(size, (DWORD)sizeof(IMAADPCMWAVEFORMAT));
		WAVEFORMATEX *plain = (WAVEFORMATEX *)new char[size];
		memset(plain, 0, size);
		plain->wFormatTag = WAVE_FORMAT_PCM;
		plain->nChannels = 1;
		plain->nSamplesPerSec = 22050;
		plain->wBitsPerSample = m_bits;
		if (acmFormatSuggest(0, m_format, plain, size, ACM_FORMATSUGGESTF_WFORMATTAG
			| ACM_FORMATSUGGESTF_NCHANNELS | ACM_FORMATSUGGESTF_NSAMPLESPERSEC | ACM_FORMATSUGGESTF_WBITSPERSAMPLE)) {
			cprintf(0, "%s", "This system is unable to convert the given sound files to the requested PCM format");
			delete plain;
			return 0;
		}
		HACMSTREAM stream;
		MMRESULT error = acmStreamOpen(&stream, 0, m_format, plain, 0, 0, 0, 0);
		if (error) {
			delete plain;
			if (error == ACMERR_NOTPOSSIBLE) {
				cprintf(0, "%s", "The requested a wave format conversion, is NOT POSSIBLE");
				return 0;
			}
#line 444
			throw Exceptf(__FILE__, __LINE__, "acmStreamOpen failed");
		}
		if (acmStreamSize(stream, m_samplesSize, &bytes, ACM_STREAMSIZEF_SOURCE)) {
			delete plain;
#line 453
			throw Exceptf(__FILE__, __LINE__, "acmStreamSize failed");
		}
		ACMSTREAMHEADER header;
		memset(&header, 0, sizeof(header));
		header.fdwStatus = 0;
		header.dwUser = 0;
		header.pbSrc = (BYTE *)m_samples;
		header.cbSrcLength = m_samplesSize;
		header.cbSrcLengthUsed = 0;
		header.dwSrcUser = 0;
		header.cbStruct = sizeof(header);
		header.pbDst = (BYTE *)new char[bytes];
		header.cbDstLength = bytes;
		memset(header.pbDst, 0, bytes);
		if (acmStreamPrepareHeader(stream, &header, 0) || header.fdwStatus != ACMSTREAMHEADER_STATUSF_PREPARED)
#line 474
			throw Exceptf(__FILE__, __LINE__, "acmStreamPrepareHeader failed");
		if (acmStreamConvert(stream, &header, 0))
#line 479
			throw Exceptf(__FILE__, __LINE__, "acmStreamConvert failed");
		if (acmStreamUnprepareHeader(stream, &header, 0))
#line 484
			throw Exceptf(__FILE__, __LINE__, "acmStreamUnprepareHeader failed");
		if (acmStreamClose(stream, 0))
#line 489
			throw Exceptf(__FILE__, __LINE__, "acmStreamClose failed");
		SafeDelete(m_samples);
		m_samples = new char[bytes];
		memcpy(m_samples, header.pbDst, bytes);
		memcpy(m_format, plain, FORMAT_SIZE(plain));
		m_samplesSize = bytes;
		delete header.pbDst;
		delete plain;
	}
	return 1;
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
