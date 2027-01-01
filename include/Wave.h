// class CWave: a sound file (RIFF WAVE) in memory. The names of the fields are guessed.
#ifndef WAVE_H
#define WAVE_H

class CWave {
public:
	CWave();
	CWave(const CWave &from);
	~CWave();
	void Init();
	bool Create(const char *name);
	bool Create(const char *name, const void *data, unsigned long size);
	CWave &operator=(const CWave &from);
	int MMPlay(int async, int loop) const;
	static bool QuickCheckValid(const char *name);
	void Free();
	unsigned long GetSize() const { return m_samplesSize; }	// guessed
	char *GetSamples() const { return m_samples; }	// guessed
	void ShowError(const char *text);
	int UnpackRiff();
	int ConvertToPCM();
	void SetBitsPerSample(unsigned short bits);

	// the byte that is silence in this format; guessed
	unsigned char GetSilence() const { return m_format->wBitsPerSample == 8 ? 0x80 : 0; }

	WAVEFORMATEX *m_format;		// 0x000
	int m_004;			// 0x004  -1: none
	char m_name[MAX_PATH];		// 0x008
	char *m_file;			// 0x10c  the whole file
	unsigned long m_fileSize;	// 0x110
	int m_114;			// 0x114
	char *m_samples;		// 0x118
	unsigned long m_samplesSize;	// 0x11c
	unsigned int m_length;		// 0x120  in milliseconds
	unsigned short m_bits;		// 0x124
};

#endif
