// Something to chew.
#include "PetzCommon.h"
#include <stdlib.h>
#include "XStruct.h"
#include "Sprites.h"
#include "Affinity.h"
#include "Filmstrip.h"
#include "Sprite_Chew.h"

Sprite_Chew::Sprite_Chew()
{
	m_baskable = true;
	m_caseable = true;
	m_holeable = true;
	m_presable = true;
	m_grabCurs = (CursorType)5;
}

void Sprite_Chew::SetUsed(AlpoSprite *)
{
	if (m_filmstrip->GetStackDone()) {
		m_filmstrip->PushGroup("UsedA");
		PlayFoleySound((EFoleySound)5, (EFlavor)-1);
	}
}
