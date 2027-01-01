// A bottle with a message in it: taken up it brings a banner.
#include "PetzCommon.h"
#include <stdlib.h>
#include "XStruct.h"
#include "Filmstrip.h"
#include "Sprite_Bttl.h"

Sprite_Bttl::Sprite_Bttl() : m_message(-1)
{
	m_physical = true;
	m_caseable = true;
	m_baskable = true;
	m_holeable = false;
	m_presable = false;
	m_saveable = true;
	m_grabable = true;
	m_grabCurs = (CursorType)5;
}

void Sprite_Bttl::InitToyResources()
{
	ToySprite::InitToyResources();
	if (m_banners.GetSize() > 0)
		m_message = Random() % m_banners.GetSize();
}

void Sprite_Bttl::RunClicksGrabbed(const char *comment)
{
	AlpoSprite::RunClicksGrabbed(comment);
	m_filmstrip->Reset(true);
	if (!comment)
		comment = "GrabbedA";
	m_filmstrip->PushGroup(comment);
	UpdateFilmstripAndRect();
	if (m_message >= 0)
		s_BEvent = m_banners[m_message];
}
