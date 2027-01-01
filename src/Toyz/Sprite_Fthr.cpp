// A feather.
#include "PetzCommon.h"
#include <stdlib.h>
#include "XStruct.h"
#include "Filmstrip.h"
#include "Sprite_Fthr.h"

Sprite_Fthr::Sprite_Fthr()
{
	m_physical = true;
	m_caseable = true;
	m_baskable = true;
	m_holeable = true;
	m_presable = true;
	m_saveable = true;
	m_grabable = true;
}

Sprite_Fthr::~Sprite_Fthr()
{
}

void Sprite_Fthr::RunUpdate()
{
	char comment[256];
	AlpoSprite::RunUpdate();
	strcpy(comment, m_filmstrip->GetLastComment());
	m_grabable = strcmp(comment, "Blown") != 0;
	if (strcmp(comment, "RestingA") == 0 && Random() % 1000 < 2) {
		m_filmstrip->PushGroup("Blown");
		m_filmstrip->PushGroup("RestingA");
	}
	UpdateFilmstripAndRect();
}

void Sprite_Fthr::SetUsed(AlpoSprite *)
{
	if (percentChance(20)) {
		m_filmstrip->PushGroup("Blown");
		m_filmstrip->PushGroup("RestingA");
	}
}
