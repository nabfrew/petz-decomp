#include "PetzCommon.h"
#include "AlpoSprite.h"
#include "VoiceRec.h"
#include "ViaVoice.h"
#include "ShlGlobals.h"
#include "DlgGlobals.h"
#include "SSvGlobals.h"
#include "LoadInfo.h"
#include "PetzInfo.h"
#include "WarnErr.h"
#include <stdio.h>
#include <string.h>

void UpdateVoiceRecPracticeDialog();

// guessed names, true numbers
#define COMMAND_VOICE_LEVEL 0x4e85
#define TEXT_CAPTION 0x15a4
#define TEXT_PROLOG 0x15b9
#define TEXT_CALL_FAILED 0x15ba
#define TEXT_RESULTS 0x16c4

static const int c_VRec_MaxVocab = 2000;

static char log_buff[255];
static char msg_text[255] = "";
static char level_text[21] = "";
static const char g_VRec_VocabNames[2][12] = { "BaseVocab", "ExtraVocab" };

VoiceRec *VoiceRec::s_Self = 0;

VoiceRec::VoiceRec(HWND window)
	: m_level(0), m_connected(false), m_listening(false), m_useMore(true), m_word(-1)
{
	m_window = window;
}

void VoiceRec::LogMessage(char *text)
{
}

void VoiceRec::SetZeroLevel()
{
	strcpy(level_text, "--------------------");
	AppendMenu(g_ShlGlobals->m_menu, MF_DISABLED, COMMAND_VOICE_LEVEL, level_text);
}

void VoiceRec::LogLevel(short level)
{
	short i = 0;
	for (short j = 0; j < level; j++)
		level_text[i++] = '=';
	for (; level < 10; level++) {
		level_text[i++] = '-';
		level_text[i++] = '-';
	}
	level_text[i] = 0;
	ModifyMenu(g_ShlGlobals->m_menu, 6, MF_BYPOSITION, COMMAND_VOICE_LEVEL, level_text);
	DrawMenuBar(g_ShlGlobals->m_window);
}

void LogError(char *text)
{
	if (!g_SSvGlobals->m_10)
		MessageBox(0, text, "Petz 4", 0);
}

int CheckSmRc(char *function, char *call, int result, int failed)
{
	if (result) {
		GetPetzString(TEXT_CALL_FAILED, msg_text, sizeof(msg_text));
		sprintf(log_buff, msg_text, call, function, failed);
		GetPetzString(result + TEXT_RESULTS, msg_text, sizeof(msg_text));
		WarnErr::WarningMessageString2((ErrorType)79, msg_text, log_buff, TEXT_PROLOG, TEXT_CAPTION, 0x84a50000, true);
		return failed;
	}
	return 0;
}

int VoiceRec::OpenEngine()
{
	SmArg args[10];
	SetZeroLevel();
	args[0].m_name = "applicationName";
	args[0].m_value = "Petz 4";
	args[1].m_name = "windowHandle";
	args[1].m_value = m_window;
	args[2].m_name = "connectionId";
	args[2].m_value = (void *)999;
	int result = SmOpen(3, args);
	if (CheckSmRc("OpenEngine", "SmOpen", result, -1))
		return -1;
	SmAddCallback("disconnectCallback", DisconnectCB, 0);
	SmAddCallback("micOnCallback", MicOnCB, 0);
	SmAddCallback("micOffCallback", MicOffCB, 0);
	SmAddCallback("audioLevelCallback", MicLevelCB, 0);
	SmAddCallback("defineVocabCallback", DefineVocabCB, 0);
	SmAddCallback("enableVocabCallback", EnableVocabCB, 0);
	SmAddCallback("recognizeNextWordCallback", RecoNextWordCB, 0);
	SmAddCallback("recognizedWordCallback", RecoWordCB, 0);
	return 0;
}

int VoiceRec::ConnectToEngine(bool trained)
{
	SmArg args[10];
	void *reply;
	char *user = trained ? "family22" : "";
	args[0].m_name = "userId";
	args[0].m_value = trained ? (char *)"family22" : (char *)"";
	args[1].m_name = "enrollId";
	args[1].m_value = args[0].m_value;
	args[2].m_name = "task";
	args[2].m_value = args[0].m_value;
	args[3].m_name = "recognize";
	args[3].m_value = (void *)1;
	int result = SmConnect(4, args, &reply);
	if (result) {
		if (result == 90 && trained) {
			WarnErr::WarningMessageWithShutoff((ErrorType)74, TEXT_PROLOG, TEXT_CAPTION, &g_DlgGlobals->m_176, 0, 0, 0, 0);
			return ConnectToEngine(false);
		}
		WarnErr::WarningMessageWithShutoff((ErrorType)78, TEXT_PROLOG, TEXT_CAPTION, &g_DlgGlobals->m_175, 0, 0, 0, 0);
		return result;
	}
	return 0;
}

int VoiceRec::DefineVocabulary(EVocabType type, pfvector<char *, const char *> words)
{
	SmVocabWord vocab[c_VRec_MaxVocab];
	SmVocabWord *list[c_VRec_MaxVocab];
	SmVocabWord *added;
	const char *name;
	int count, result;
	void *reply;
	if (type && !m_connected)
		return -99;
	if (m_listening) {
		result = SmHaltRecognizer(&reply);
		if (CheckSmRc("DefineVocabulary", "SmHaltRecognizer", result, -1))
			return -1;
	}
	switch (type) {
	case eVocabCommands:
		m_commands.Copy(words);
		break;
	case eVocabMore:
		m_more.Copy(words);
		break;
	}
	name = g_VRec_VocabNames[type];
	result = SmDisableVocab(name, &reply);
	if (result != 83 && result != 1) {
		if (CheckSmRc("DefineVocabulary", "SmDisableVocab", result, -2))
			return -2;
	}
	if (!result)
		SmUndefineVocab(name, &reply);
	for (int i = 0; i < words.GetSize(); i++) {
		list[i] = &vocab[i];
		vocab[i].m_text = words[i];
		vocab[i].m_length = strlen(words[i]);
		vocab[i].m_flags = 0;
	}
	result = SmDefineVocab(name, words.GetSize(), list, &reply);
	if (CheckSmRc("DefineVocabulary", "SmDefineVocab", result, -4))
		return -4;
	result = SmGetVocWords(reply, &count, &added);
	if (CheckSmRc("DefineVocabulary", "SmGetVocWords", result, -5))
		return -5;
	if (count)
		VtGeneratePronunciations(0, count, added);
	result = SmEnableVocab(name, &reply);
	if (CheckSmRc("DefineVocabulary", "SmEnableVocab", result, -6))
		return -6;
	if (type == eVocabCommands)
		m_connected = true;
	if (m_listening) {
		result = SmRecognizeNextWord(0);
		if (CheckSmRc("DefineVocabulary", "SmRecognizeNextWord", result, -7))
			return -7;
	}
	return 0;
}

int VoiceRec::DefinePetNameVocabulary()
{
	SmVocabWord vocab[c_VRec_MaxVocab];
	SmVocabWord *list[c_VRec_MaxVocab];
	int result;
	void *reply;
	if (!m_connected)
		return 0;
	if (m_listening) {
		result = SmHaltRecognizer(&reply);
		if (CheckSmRc("DefinePetNameVocabulary", "SmHaltRecognizer", result, -1))
			return -1;
	}
	result = SmDisableVocab("PetNameVocab", &reply);
	if (result != 83 && result != 1) {
		if (CheckSmRc("DefinePetNameVocabulary", "SmDisableVocab", result, -2))
			return -2;
	}
	if (!result)
		SmUndefineVocab("PetNameVocab", &reply);
	int count = Min(PetzInfo::s_AdoptedPetLoadInfo.GetSize(), c_VRec_MaxVocab);
	for (int i = 0; i < count; i++) {
		list[i] = &vocab[i];
		vocab[i].m_text = PetzInfo::s_AdoptedPetLoadInfo[i].m_file;
		vocab[i].m_length = strlen(PetzInfo::s_AdoptedPetLoadInfo[i].m_file);
		vocab[i].m_flags = 0;
	}
	result = SmDefineVocab("PetNameVocab", count, list, 0);
	if (CheckSmRc("DefinePetNameVocabulary", "SmDefineVocab", result, -4))
		return -4;
	return 0;
}

int VoiceRec::TurnMicOn()
{
	int result = SmMicOn(0);
	if (CheckSmRc("TurnMicOn", "SmMicOn", result, -1))
		return -1;
	SmSet(12, 1, 0);
	return 0;
}

int VoiceRec::TurnMicOff()
{
	int result = SmMicOff(0);
	if (CheckSmRc("TurnMicOff", "SmMicOff", result, -1))
		return -1;
	SmSet(12, 0, 0);
	return 0;
}

int VoiceRec::DisconnectFromEngine()
{
	int result = SmDisconnect(0, 0, 0);
	if (CheckSmRc("DisconnectFromEngine", "SmDisconnect", result, -1))
		return -1;
	return 0;
}

int VoiceRec::CloseEngine()
{
	int result = SmClose();
	if (CheckSmRc("CloseEngine", "SmClose", result, -1))
		return -1;
	return 0;
}

void VoiceRec::VRecDoDispatch(long message)
{
	if (m_connected)
		SmDispatch(message);
}

int VoiceRec::RealDisconnectCB(void *reply, char *client, char *data)
{
	m_connected = false;
	return 0;
}

int VoiceRec::RealMicOnCB(void *reply, char *client, char *data)
{
	try {
		int result;
		SmGetRc(reply, &result);
		if (CheckSmRc("MicOnCB", "SmMicOn", result, -1))
			return -1;
		result = SmRecognizeNextWord(0);
		if (CheckSmRc("MicOnCB", "SmRecognizeNextWord", result, -2))
			return -2;
		m_listening = true;
	} catch (...) {
	}
	return 0;
}

int VoiceRec::RealMicOffCB(void *reply, char *client, char *data)
{
	int result;
	SmGetRc(reply, &result);
	if (CheckSmRc("MicOffCB", "SmMicOff", result, -1))
		return -1;
	m_listening = false;
	return 0;
}

int VoiceRec::RealMicLevelCB(void *reply, char *client, char *data)
{
	try {
		int result;
		SmGetRc(reply, &result);
		if (CheckSmRc("MicLevelCB", "SmGetRc", result, -1))
			return -1;
		short level;
		result = SmGetAudioLevel(reply, &level);
		if (CheckSmRc("MicLevelCB", "SmGetAudioLevel", result, -2))
			return -2;
		LogLevel(level);
		m_level = level;
	} catch (...) {
	}
	return 0;
}

int VoiceRec::RealDefineVocabCB(void *reply, char *client, char *data)
{
	char *name;
	SmVocabWord *added;
	int count;
	int result;
	SmGetRc(reply, &result);
	if (CheckSmRc("DefineVocabCB", "SmGetRc", result, -1))
		return -1;
	result = SmGetVocabName(reply, &name);
	if (CheckSmRc("DefineVocabCB", "SmGetVocabName", result, -2))
		return -2;
	result = SmGetVocWords(reply, &count, &added);
	if (CheckSmRc("DefineVocabCB", "SmGetVocWords", result, -3))
		return -3;
	if (count)
		VtGeneratePronunciations(0, count, added);
	result = SmEnableVocab(name, 0);
	if (CheckSmRc("DefineVocabCB", "SmEnableVocab", result, -4))
		return -4;
	if (m_listening) {
		result = SmRecognizeNextWord(0);
		if (CheckSmRc("DefineVocabCB", "SmRecognizeNextWord", result, -5))
			return -5;
	}
	return 0;
}

int VoiceRec::RealEnableVocabCB(void *reply, char *client, char *data)
{
	char *name;
	int result;
	SmGetRc(reply, &result);
	if (CheckSmRc("EnableVocabCB", "SmGetRc", result, -1))
		return -1;
	result = SmGetVocabName(reply, &name);
	if (CheckSmRc("EnableVocabCB", "SmGetVocabName", result, -2))
		return -2;
	sprintf(log_buff, "Vocab '%s' enabled", name);
	return 0;
}

int VoiceRec::RealRecoNextWordCB(void *reply, char *client, char *data)
{
	int result;
	SmGetRc(reply, &result);
	if (CheckSmRc("RecoNextWordCB", "SmGetRc", result, -1))
		return -1;
	return 0;
}

int VoiceRec::RealRecoWordCB(void *reply, char *client, char *data)
{
	int result;
	SmHeardWord *heard;
	int count;
	SmGetRc(reply, &result);
	if (CheckSmRc("RecoWordCB", "SmGetRc", result, -1)) {
		result = SmRecognizeNextWord(0);
		CheckSmRc("RecoWordCB", "SmRecognizeNextWord", result, -4);
		return -1;
	}
	result = SmGetFirmWords(reply, &count, &heard);
	if (CheckSmRc("RecoWordCB", "SmGetFirmWords", result, -2)) {
		result = SmRecognizeNextWord(0);
		CheckSmRc("RecoWordCB", "SmRecognizeNextWord", result, -5);
		return -2;
	}
	for (int i = 0; i < count; i++) {
		sprintf(log_buff, "Recognized '%s'", heard[i].m_length ? heard[i].m_text : "???");
		if (m_window) {
			int j;
			for (j = 0; j < m_commands.GetSize(); j++)
				if (!strcmp(heard[i].m_text, m_commands[j])) {
					m_word = j;
					break;
				}
			if (j == m_commands.GetSize()) {
				for (j = 0; j < PetzInfo::s_AdoptedPetLoadInfo.GetSize(); j++)
					if (!strcmp(heard[i].m_text, PetzInfo::s_AdoptedPetLoadInfo[j].m_file)) {
						m_word = j + 1000;
						break;
					}
				if (j == PetzInfo::s_AdoptedPetLoadInfo.GetSize()) {
					if (m_useMore) {
						for (j = 0; j < m_more.GetSize(); j++)
							if (!strcmp(heard[i].m_text, m_more[j])) {
								m_word = j + 10000;
								break;
							}
						if (j == m_more.GetSize())
							m_word = -2;
					} else
						m_word = -2;
				}
			}
		}
	}
	result = SmRecognizeNextWord(0);
	if (CheckSmRc("RecoWordCB", "SmRecognizeNextWord", result, -3))
		return -3;
	UpdateVoiceRecPracticeDialog();
	return 0;
}

void VoiceRec::GetAllVocab(pfvector<char *, const char *> &words)
{
	words.SetNull();
	words = m_commands;
	words.AddTail(m_more);
}

void VoiceRec::GetVocab(pfvector<char *, const char *> &words, EVocabType type)
{
	words.SetNull();
	switch (type) {
	case eVocabCommands:
		words = m_commands;
		break;
	case eVocabMore:
		words = m_more;
		break;
	}
}
