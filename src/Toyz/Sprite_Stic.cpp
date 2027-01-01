// A stick.
#include "PetzCommon.h"
#include <stdlib.h>
#include "XStruct.h"
#include "Filmstrip.h"
#include "Sprite_Stic.h"

Sprite_Stic::Sprite_Stic()
{
	m_baskable = true;
	m_caseable = true;
	m_holeable = true;
	m_presable = true;
	m_mouthBall = 0;
	m_3c74 = 6;
}

XTPoint<int> Sprite_Stic::GetHoldPoint()
{
	XTPoint<int> point;
	point.x = 0;
	point.y = 0;
	if (m_3310 > -1)
		return AlpoSprite::GetHoldPoint();
	m_ballz->GetBallOffset(&point, &m_nextBallState, GetDrawRect(), 3);
	return point;
}

void Sprite_Stic::GetFreeBallToAttachTo(E3DToyAttach how, int held, int *ball, int *angle)
{
	if (how == 1) {
		if (held == 6) {
			*ball = 0;
			*angle = 64;
		} else {
			*ball = 6;
			*angle = -64;
		}
	} else {
		*ball = 3;
		*angle = 0;
	}
}
