// A pill bottle.
#include "PetzCommon.h"
#include <stdlib.h>
#include "XStruct.h"
#include "Sprites.h"
#include "Affinity.h"
#include "Area.h"
#include "Filmstrip.h"
#include "Sprite_Pill.h"
#include "Sprite_TClo.h"

Sprite_Pill::Sprite_Pill()
{
	m_caseable = true;
}

void Sprite_Pill::RunUpdate()
{
	AlpoSprite::RunUpdate();
	if (m_filmstrip->GetStackDone() && GetGrabbing() && (GetGrabbing() == g_CursorSprite || m_3314))
		m_filmstrip->PushGroup("GrabbedA");
	UpdateFilmstripAndRect();
}

EDrop Sprite_Pill::GetDropTest(const AlpoSprite &sprite) const
{
	XTRect<int, long> place = GetDrawRect();
	XTRect<int, long> other = sprite.GetDrawRect();
	place.top += Height(place) / 4;
	other.top += Height(other) / 2;
	if (place.DoesIsect(other) && GetHostArea(*this)) {
		((Sprite_Pill *)this)->SetUsed(0);
		return (EDrop)1;
	}
	return (EDrop)0;
}

void Sprite_Pill::RemInHostExtraCode(Host &host, const char *grabbed, const char *resting)
{
	if (m_grabbing && (&host == g_Case || &host == g_TClo)) {
		m_filmstrip->Reset(false);
		m_filmstrip->PushGroup("TakeOutA");
		m_filmstrip->PushGroup("GrabbedA");
		m_3666 = false;
	}
	ToySprite::RemInHostExtraCode(host, grabbed, resting);
}
