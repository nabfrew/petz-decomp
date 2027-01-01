// Messages about errors and warnings, as a box of Windows or as a dialog with "do not show again".
// Names of the class, functions and variables true, those of the parameters guessed.
#ifndef WARNERR_H
#define WARNERR_H

// guessed name: no style given. A box then has the stop sign.
#define WARNERR_DEFAULT_STYLE 0x84a50000

class WarnErr {
public:
	static int DoErrorMessage(unsigned int caption, unsigned int prolog, unsigned int style, bool clear);
	static int CantRunMessage();
	static int EngineErrorMessage();
	static int WarningMessage(ErrorType error, unsigned int caption, unsigned int prolog, unsigned int style, bool clear);
	static int WarningMessageNumber(ErrorType error, int number, unsigned int caption, unsigned int prolog,
		unsigned int style, bool clear);
	static int WarningMessageString(ErrorType error, const char *string, unsigned int caption, unsigned int prolog,
		unsigned int style, bool clear);
	static int WarningMessageString2(ErrorType error, const char *string1, const char *string2, unsigned int caption,
		unsigned int prolog, unsigned int style, bool clear);
	static int EngineWarningWithShutoff(unsigned int style);
	static int WarningMessageWithShutoff(ErrorType error, unsigned int caption, unsigned int prolog, bool *show,
		unsigned int style, const char *string1, const char *string2, int number);
	static int SmartMessageBox(HWND owner, int text, int caption, unsigned int style, ...);

	// kept for the shell to show later, when the message came while the picture was made
	static ErrorType s_ErrorIndex;
	static int s_ErrorCaptionID;
	static int s_ErrorPrologID;
	static unsigned int s_ErrorStyle;
	static bool *s_ShutOff;
};

int CleanEndDialog(HWND dialog, int result);

#endif
