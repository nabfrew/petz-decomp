// A moment, in seconds since 1970. Names of the class and of the constructor from a date true, the others
// guessed. What they do is proven by the places where they stand in line: time(0) for a new one
// (_construct of pfvector<XTimestamp>), difftime alone and by 60 and 86400 (?HandleOnLedge@PetSprite,
// ?LoadPetBiorhythms@PetSprite, ?GetMostNeglectedPet@PetModule), localtime (?DrawFace@Sprite_Cloc).
#ifndef XTIMESTAMP_H
#define XTIMESTAMP_H

#include <time.h>

class XTimestamp {
public:
	XTimestamp() { m_time = time(0); }
	XTimestamp(int month, int day, int year);
	XTimestamp(time_t time) { m_time = time; }

	int SecondsSince(const XTimestamp &then) const { return (int)difftime(m_time, then.m_time); }
	int MinutesSince(const XTimestamp &then) const { return (int)(difftime(m_time, then.m_time) / 60.0); }
	int DaysSince(const XTimestamp &then) const { return (int)(difftime(m_time, then.m_time) / 86400.0); }
	tm *GetLocalTime() const { return localtime(&m_time); }
	// proven by the two GetAssociation@AssociationMatrix
	bool operator>(const XTimestamp &other) const { return m_time > other.m_time; }

	// public: VeterinaryInfo.cpp reads, subtracts and shifts it, and object 18 leaves no room for functions here
	time_t m_time;		// 0x0  the only field
};

#endif
