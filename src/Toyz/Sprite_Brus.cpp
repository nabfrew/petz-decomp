// A brush.
#include "PetzCommon.h"
#include <stdlib.h>
#include "XStruct.h"
#include "Area.h"
#include "CursorSprite.h"
#include "Filmstrip.h"
#include "Oberon.h"
#include "PetzMatch.h"
#include "Sprite_Brus.h"

Sprite_Brus::Sprite_Brus()
{
	m_baskable = true;
	m_caseable = true;
	m_holeable = true;
	m_presable = true;
}

// Guessed name and form. The same condition stands in Bowl, Pill, WCan and ToySprite, which match with it too.
static inline bool IsBrushing(AlpoSprite &brush, const XTSmartPtr<ScriptSprite *> &controller)
{
	return brush.GetGrabbing() && (brush.GetGrabbing() == g_CursorSprite || controller);
}

void Sprite_Brus::RunUpdate()
{
	pfvector<AlpoSprite *, const char *> pets(0);
	AlpoSprite::RunUpdate();
	if (m_filmstrip->GetStackDone() && IsBrushing(*this, m_3314)) {
		GetAlpoList(pets, PetzMatch(eMatchAll), 0);
		for (int i = 0; i < pets.GetSize(); i++)
			if (pets[i] != GetGrabbing() && GetDrawRect().DoesIsect(pets[i]->GetDrawRect())) {
				m_filmstrip->PushGroup("UsedA");
				PlayFoleySound((EFoleySound)5, (EFlavor)-1);
			}
	}
	UpdateFilmstripAndRect();
}

void Sprite_Brus::SetUsed(AlpoSprite *user)
{
	SetGrabbing(0, user);
}
