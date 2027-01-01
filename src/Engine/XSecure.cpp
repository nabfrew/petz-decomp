#include "PetzCommon.h"
#include "XSecure.h"
#include <ctype.h>
#include <string.h>

int XSecure::m_nSerial[12];
bool XSecure::m_fast = false;

char XSecure::Int2Digit(int value)
{
	char digits[] = "0123456789";
	return digits[value];
}

int XSecure::Digit2Int(char digit)
{
	switch (digit) {
	case '0': return 0;
	case '1': return 1;
	case '2': return 2;
	case '3': return 3;
	case '4': return 4;
	case '5': return 5;
	case '6': return 6;
	case '7': return 7;
	case '8': return 8;
	case '9': return 9;
	}
	return 0;
}

char *XSecure::StripToJustDigits(char *text)
{
	char *from = text;
	char *to = text - 1;
	while (*from) {
		if (isdigit(*from))
			*++to = *from;
		from++;
	}
	*++to = 0;
	return text;
}

bool XSecure::ValidRetailSerialNumber(const char *serial, ERunMode mode)
{
	int counts[10] = { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 };
	int sum = 0;
	int i;
	if (m_fast) {
		for (i = 0; i < 12; i++) {
			sum += m_nSerial[i];
			counts[m_nSerial[i]]++;
		}
	} else {
		if (strlen(serial) != 12)
			return false;
		for (unsigned int j = 0; j < 12; j++) {
			m_nSerial[j] = isdigit(serial[j]) ? Digit2Int(serial[j]) : 0;
			sum += m_nSerial[j];
			counts[m_nSerial[j]]++;
		}
	}
	for (i = 0; i < 10; i++)
		if (counts[i] > 5)
			return false;
	bool isRight = m_nSerial[0] != 0 && m_nSerial[11] != 0;
	if (mode == (ERunMode)1)
		return isRight && m_nSerial[4] != 6 && m_nSerial[3] + m_nSerial[9] == 11 && !(sum % 67) ? true : false;
	else
		return isRight && m_nSerial[7] != 4 && m_nSerial[4] + m_nSerial[11] == 11 && !(sum % 53) ? true : false;
}
