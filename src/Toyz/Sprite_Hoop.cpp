// A hoop to jump through.
#include "PetzCommon.h"
#include <stdlib.h>
#include "XStruct.h"
#include "Filmstrip.h"
#include "Sprite_Hoop.h"

Sprite_Hoop::Sprite_Hoop()
{
	m_caseable = true;
	m_baskable = true;
	m_holeable = true;
	m_presable = true;
	m_saveable = true;
	m_grabCurs = (CursorType)5;
}

XTPoint<int> Sprite_Hoop::GetHoldMagic() const
{
	return MakePoint(192, 154);
}

void Sprite_Hoop::RunUpdate()
{
	char comment[256];
	ToySprite::RunUpdate();
	strcpy(comment, m_filmstrip->GetLastComment());
	m_grabable = strcmp(comment, "DroppedA") != 0;
}

void Sprite_Hoop::RunClicksDropped(const char *dropped, const char *resting)
{
	if (IsThisAPet(m_grabbingOld))
		dropped = "RestingA";
	ToySprite::RunClicksDropped(dropped, resting);
}
