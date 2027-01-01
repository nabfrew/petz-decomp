// The mouse that resists: a driver MMouse.VxD slows the cursor while a pet is stroked or held by the scruff.
// Object 95. Name of the file guessed from the class. The numbers of the commands are true, their names are
// those of the functions that send them.
#include "PetzCommon.h"
#include "CMouseTrap.h"

enum MouseCommand {
	eMouseVersion = 1,
	eMouseStep = 2,
	eMouseGain = 3,
	eMouseMass = 4,
	eMouseFriction = 5,
	eMouseOn = 6,
	eMouseOff = 7
};

CMouseTrap::CMouseTrap()
{
	m_device = 0;
	m_version = 0;
	m_fullGain = 0xffff;
	m_gain = 1.0f;
	m_10 = 0;
	m_14 = 0;
	m_18 = 0;
}

CMouseTrap::~CMouseTrap()
{
	if (m_device && !CloseHandle(m_device)) {
		char *message;
		FormatMessage(FORMAT_MESSAGE_ALLOCATE_BUFFER | FORMAT_MESSAGE_FROM_SYSTEM, 0, GetLastError(), MAKELANGID(LANG_NEUTRAL, SUBLANG_DEFAULT), (char *)&message, 0, 0);
		OutputDebugString(message);
		LocalFree(message);
	}
}

int CMouseTrap::Init(const char *driver)
{
	char path[MAX_PATH];
	DWORD size;
	strcpy(path, "\\\\.\\");
	if (driver)
		strcat(path, driver);
	else
		strcat(path, "MMouse.VxD");
	m_device = CreateFile(path, 0, 0, 0, CREATE_NEW, FILE_FLAG_DELETE_ON_CLOSE, 0);
	if (m_device == INVALID_HANDLE_VALUE) {
		if (GetLastError() == ERROR_NOT_SUPPORTED)
			OutputDebugString("MMouse.VxD is claiming to not support DeviceIoControl.\n");
		if (GetLastError() == ERROR_FILE_NOT_FOUND)
			OutputDebugString("File Not Found, MMouse.VxD\n");
		m_device = 0;
		return 0;
	}
	return m_isDone = !DeviceIoControl(m_device, eMouseVersion, 0, 0, &m_version, sizeof m_version, &size, 0);
}

int CMouseTrap::SetStep(const int &step)
{
	if (!m_device)
		return 0;
	m_isDone = !DeviceIoControl(m_device, eMouseStep, (void *)&step, sizeof step, 0, 0, 0, 0);
	if (m_isDone) {
		m_10 = step;
		m_14 = step;
		m_18 = step;
	}
	return m_isDone;
}

int CMouseTrap::SetGain(const float &gain)
{
	if (!m_device)
		return 0;
	if (gain <= 1.0) {
		unsigned int scaled = m_fullGain * gain;
		m_isDone = !DeviceIoControl(m_device, eMouseGain, &scaled, sizeof scaled, 0, 0, 0, 0);
	}
	if (m_isDone)
		m_gain = gain;
	return m_isDone;
}

int CMouseTrap::SetMass(const unsigned int &mass)
{
	if (!m_device)
		return 0;
	return m_isDone = !DeviceIoControl(m_device, eMouseMass, (void *)&mass, sizeof mass, 0, 0, 0, 0);
}

int CMouseTrap::SetFriction(const unsigned int &friction)
{
	if (!m_device)
		return 0;
	return m_isDone = !DeviceIoControl(m_device, eMouseFriction, (void *)&friction, sizeof friction, 0, 0, 0, 0);
}

void CMouseTrap::On()
{
	if (m_device)
		DeviceIoControl(m_device, eMouseOn, 0, 0, 0, 0, 0, 0);
}

void CMouseTrap::Off()
{
	if (m_device)
		DeviceIoControl(m_device, eMouseOff, 0, 0, 0, 0, 0, 0);
}

void CMouseTrap::Reset()
{
	if (m_device) {
		Off();
		SetStep(0);
		SetGain(1.0f);
	}
}
