// Speech recognition with IBM's ViaVoice. Names of the class, its functions and s_Self true, of fields guessed.
#ifndef VOICEREC_H
#define VOICEREC_H

#include "PfVector.h"

enum EVocabType { eVocabCommands, eVocabMore };	// guessed names

class VoiceRec {
public:
	VoiceRec(HWND window);
	~VoiceRec() {}
	// guessed: ~PetzApp calls the destructor only if there is a function more between them
	static void Destroy() { SafeDelete(s_Self); }
	void LogMessage(char *text);
	void SetZeroLevel();
	void LogLevel(short level);
	int OpenEngine();
	// what the engine calls; one line each in the original
	static int DisconnectCB(void *reply, char *client, char *data) { return s_Self->RealDisconnectCB(reply, client, data); }
	static int MicOnCB(void *reply, char *client, char *data) { return s_Self->RealMicOnCB(reply, client, data); }
	static int MicOffCB(void *reply, char *client, char *data) { return s_Self->RealMicOffCB(reply, client, data); }
	static int MicLevelCB(void *reply, char *client, char *data) { return s_Self->RealMicLevelCB(reply, client, data); }
	static int DefineVocabCB(void *reply, char *client, char *data) { return s_Self->RealDefineVocabCB(reply, client, data); }
	static int EnableVocabCB(void *reply, char *client, char *data) { return s_Self->RealEnableVocabCB(reply, client, data); }
	static int RecoNextWordCB(void *reply, char *client, char *data) { return s_Self->RealRecoNextWordCB(reply, client, data); }
	static int RecoWordCB(void *reply, char *client, char *data) { return s_Self->RealRecoWordCB(reply, client, data); }
	int ConnectToEngine(bool trained);
	int DefineVocabulary(EVocabType type, pfvector<char *, const char *> words);
	int DefinePetNameVocabulary();
	int TurnMicOn();
	int TurnMicOff();
	int DisconnectFromEngine();
	int CloseEngine();
	void VRecDoDispatch(long message);
	int RealDisconnectCB(void *reply, char *client, char *data);
	int RealMicOnCB(void *reply, char *client, char *data);
	int RealMicOffCB(void *reply, char *client, char *data);
	int RealMicLevelCB(void *reply, char *client, char *data);
	int RealDefineVocabCB(void *reply, char *client, char *data);
	int RealEnableVocabCB(void *reply, char *client, char *data);
	int RealRecoNextWordCB(void *reply, char *client, char *data);
	int RealRecoWordCB(void *reply, char *client, char *data);
	void GetAllVocab(pfvector<char *, const char *> &words);
	void GetVocab(pfvector<char *, const char *> &words, EVocabType type);
	static VoiceRec &self() { return *s_Self; }

	static VoiceRec *s_Self;

	int m_level;					// 0x00  loudness, 0 to 10
	HWND m_window;					// 0x04
	bool m_connected;				// 0x08
	bool m_listening;				// 0x09
	bool m_useMore;					// 0x0a
	int m_word;					// 0x0c  the last one heard, -1: none, -2: unknown
	pfvector<char *, const char *> m_commands;	// 0x10
	pfvector<char *, const char *> m_more;		// 0x1c
};

#endif
