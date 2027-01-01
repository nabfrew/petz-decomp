// A rope for two to tug at.
#include "PetzCommon.h"
#include <stdlib.h>
#include "XStruct.h"
#include "Filmstrip.h"
#include "Sprite_Tugs.h"

Sprite_Tugs::Sprite_Tugs()
{
	m_baskable = true;
	m_caseable = true;
	m_holeable = true;
	m_presable = true;
	m_2d38 = true;
	m_mouthBall = 13;
	m_3c74 = 16;
	m_canBeTugged = true;
	m_maxLength = 100;
	m_preTilt[0] = -64;
	m_preRotation[0] = 0;
	m_preRoll[0] = 0;
	m_preTilt[1] = 0;
	m_preRotation[1] = 0;
	m_preRoll[1] = 0;
	m_preTilt[2] = 0;
	m_preRotation[2] = 64;
	m_preRoll[2] = 0;
}

XTPoint<int> Sprite_Tugs::GetHoldPoint()
{
	XTPoint<int> point;
	point.x = 0;
	point.y = 0;
	if (m_3310 > -1)
		return AlpoSprite::GetHoldPoint();
	m_ballz->GetBallOffset(&point, &m_nextBallState, GetDrawRect(), 4);
	return point;
}

void Sprite_Tugs::GetFreeBallToAttachTo(E3DToyAttach how, int held, int *ball, int *angle)
{
	if (how == 1) {
		if (held == 0) {
			*ball = 4;
			*angle = 128;
		} else {
			*ball = 0;
			*angle = 0;
		}
	} else {
		*ball = 3;
		*angle = 64;
	}
}
