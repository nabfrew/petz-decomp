// The serial number of the shop version. Names of functions and data true.
#ifndef XSECURE_H
#define XSECURE_H

enum ERunMode;

class XSecure {
public:
	static char Int2Digit(int value);
	static int Digit2Int(char digit);
	static char *StripToJustDigits(char *text);
	static bool ValidRetailSerialNumber(const char *serial, ERunMode mode);
	static int m_nSerial[12];
	static bool m_fast;		// m_nSerial is filled already
};

#endif
