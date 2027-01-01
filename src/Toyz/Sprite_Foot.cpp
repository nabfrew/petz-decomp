// A footprint in a scene out of a library (`Sprite_Foot`).
#include "PetzCommon.h"
#include "Filmstrip.h"
#include "Oberon.h"
#include "Sprite_Foot.h"

Sprite_Foot::Sprite_Foot()
{
	m_clipable = false;
	m_grabable = false;
	m_photable = false;
	m_physical = false;
	m_saveable = false;
}

void Sprite_Foot::InitFoot(short id, const XTPoint<int> &place, const char *kind)
{
	char path[0x100] = "";
	InitAlpoSprite(LoadInfo(id, "Foot"), (EType)4);
	m_3b70 = -40000;
	m_3b7c = true;
	sprintf(path, "\\Art\\Sprites\\Foot\\Foot_%s.flm", kind);
	m_filmstrip = new Filmstrip(m_libraries);
	m_filmstrip->LoadFilmstrip(path);
	m_filmstrip->PushGroup("FootA");
	SetDrawRect(m_filmstrip->GetBounds("FootA"));
	SetDrawPoint(place);
	g_Oberon.AddAlpo(*this);
}

void Sprite_Foot::RunUpdate()
{
	AlpoSprite::RunUpdate();
	if (m_filmstrip->GetStackDone())
		SetShouldIBeDeleted(true);
	UpdateFilmstripAndRect();
}
