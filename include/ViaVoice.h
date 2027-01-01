// What the game uses of IBM's ViaVoice, written from the calls in VoiceRec.cpp: the functions' names are true
// (imports and symbols), those of types, fields and parameters guessed.
#ifndef VIAVOICE_H
#define VIAVOICE_H

struct SmArg {
	const char *m_name;
	void *m_value;
};

struct SmVocabWord {
	long m_flags;			// 0x0
	unsigned short m_length;	// 0x4
	char *m_text;			// 0x8
};

struct SmHeardWord {
	char m_00[0xa];			// not known
	unsigned short m_length;	// 0x0a
	char *m_text;			// 0x0c
	char m_10[8];			// not known
};

typedef int (*SmCallback)(void *reply, char *client, char *data);

extern "C" {
int SmOpen(int count, SmArg *args);
int SmClose();
int SmConnect(int count, SmArg *args, void **reply);
int SmDisconnect(int count, SmArg *args, void **reply);
int SmDispatch(long message);
int SmAddCallback(const char *name, SmCallback callback, char *client);
int SmGetRc(void *reply, int *result);
int SmMicOn(void **reply);
int SmMicOff(void **reply);
int SmSet(int item, int value, void **reply);
int SmGetAudioLevel(void *reply, short *level);
int SmHaltRecognizer(void **reply);
int SmRecognizeNextWord(void **reply);
int SmDefineVocab(const char *name, int count, SmVocabWord **words, void **reply);
int SmUndefineVocab(const char *name, void **reply);
int SmEnableVocab(const char *name, void **reply);
int SmDisableVocab(const char *name, void **reply);
int SmGetVocabName(void *reply, char **name);
int SmGetVocWords(void *reply, int *count, SmVocabWord **words);
int SmGetFirmWords(void *reply, int *count, SmHeardWord **words);
__declspec(dllimport) int VtGeneratePronunciations(int what, int count, SmVocabWord *words);
}

#endif
