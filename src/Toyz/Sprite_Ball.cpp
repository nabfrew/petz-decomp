// A ball.
#include "PetzCommon.h"
#include <stdlib.h>
#include "XStruct.h"
#include "Sprites.h"
#include "Affinity.h"
#include "Area.h"
#include "Filmstrip.h"
#include "Sprite_Ball.h"

Sprite_Ball::Sprite_Ball()
{
	m_baskable = true;
	m_caseable = true;
	m_holeable = true;
	m_presable = true;
	m_grabCurs = (CursorType)5;
	m_isNew = true;
}

void Sprite_Ball::RunUpdate()
{
	AlpoSprite::RunUpdate();
	if (!GetGrabbing()) {
		if (m_speed > 3.0 && GetBounced())
			m_filmstrip->Reset(false);
		if (m_filmstrip->GetStackDone()) {
			if (m_speed > 0.0 && GetHostArea(*this)) {
				if (pi * 0.5 < m_angle)
					m_filmstrip->PushGroup(m_speed > 5.0 ? "UsedB" : "UsedA");
				if (pi * 0.5 >= m_angle && m_angle > 0.0)
					m_filmstrip->PushGroup(m_speed > 5.0 ? "UsedD" : "UsedC");
				if (m_angle <= 0.0 && pi * -0.5 < m_angle)
					m_filmstrip->PushGroup(m_speed > 5.0 ? "UsedF" : "UsedE");
				if (pi * -0.5 >= m_angle)
					m_filmstrip->PushGroup(m_speed > 5.0 ? "UsedH" : "UsedG");
				PlayFoleySound((EFoleySound)5, (EFlavor)-1);
			}
		} else if (m_speed == 0.0 && !m_isNew)
			m_filmstrip->Reset(false);
		else
			m_isNew = false;
	}
	UpdateFilmstripAndRect();
}
