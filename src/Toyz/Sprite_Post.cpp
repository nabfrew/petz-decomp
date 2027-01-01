// A post to scratch.
#include "PetzCommon.h"
#include <stdlib.h>
#include "XStruct.h"
#include "Sprites.h"
#include "Affinity.h"
#include "Filmstrip.h"
#include "Sprite_Post.h"
#include "Sprite_TClo.h"

Sprite_Post::Sprite_Post()
{
	m_caseable = true;
	m_grabCurs = (CursorType)5;
}

void Sprite_Post::RemInHostExtraCode(Host &host, const char *grabbed, const char *resting)
{
	if (m_grabbing && (&host == g_Case || &host == g_TClo)) {
		m_filmstrip->Reset(false);
		m_filmstrip->PushGroup("TakeOutA");
		m_filmstrip->PushGroup("GrabbedA");
		m_3666 = false;
	}
	ToySprite::RemInHostExtraCode(host, grabbed, resting);
}
