// A bottle of milk.
#include "PetzCommon.h"
#include <stdlib.h>
#include "XStruct.h"
#include "Filmstrip.h"
#include "Sprite_Milk.h"

Sprite_Milk::Sprite_Milk()
{
	m_baskable = true;
	m_caseable = true;
	m_holeable = true;
	m_presable = true;
	m_grabCurs = (CursorType)5;
	m_mouthBall = 3;
	m_3c74 = 1;
	m_canBeTugged = true;
}

XTPoint<int> Sprite_Milk::GetHoldPoint()
{
	XTPoint<int> point;
	if (m_3310 > -1)
		return AlpoSprite::GetHoldPoint();
	m_ballz->GetBallOffset(&point, &m_nextBallState, GetDrawRect(), 0);
	return point;
}

void Sprite_Milk::GetFreeBallToAttachTo(E3DToyAttach how, int held, int *ball, int *angle)
{
	if (how == 1) {
		if (held == 2) {
			*ball = 1;
			*angle = 64;
		} else {
			*ball = 2;
			*angle = -64;
		}
	} else {
		*ball = 0;
		*angle = 0;
	}
}
