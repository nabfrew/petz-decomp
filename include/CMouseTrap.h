// Pulls the mouse to a place, for a joystick or mouse with force: guessed. Names of the class and its functions
// true, those of the fields guessed. It talks to a driver MMouse.VxD of Windows 95, which is not on the CD.
#ifndef CMOUSETRAP_H
#define CMOUSETRAP_H

class CMouseTrap {
public:
	CMouseTrap();
	~CMouseTrap();
	int Init(const char *);
	int SetStep(const int &);
	int SetGain(const float &);
	int SetMass(const unsigned int &);
	int SetFriction(const unsigned int &);
	void On();
	void Off();
	void Reset();

	void *m_device;		// 0x00  handle of the driver, 0 without one
	int m_isDone;		// 0x04  true when DeviceIoControl gave 0
	unsigned int m_version;	// 0x08  what the driver answers to 1; never read
	unsigned int m_fullGain;	// 0x0c  0xffff, a gain of 1 in the driver's numbers
	int m_10;		// 0x10  these three all take the step
	int m_14;		// 0x14
	int m_18;		// 0x18
	float m_gain;		// 0x1c
};

#endif
