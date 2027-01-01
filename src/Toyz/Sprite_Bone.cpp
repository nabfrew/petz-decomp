// A bone.
#include "PetzCommon.h"
#include <stdlib.h>
#include "XStruct.h"
#include "Filmstrip.h"
#include "Sprite_Bone.h"

Sprite_Bone::Sprite_Bone()
{
	m_baskable = true;
	m_caseable = true;
	m_holeable = true;
	m_presable = true;
	m_mouthBall = 2;
	m_3c74 = 4;
}

void Sprite_Bone::GetFreeBallToAttachTo(E3DToyAttach how, int held, int *ball, int *angle)
{
	if (how == 1) {
		if (held == 4) {
			*ball = 2;
			*angle = 64;
		} else {
			*ball = 4;
			*angle = -64;
		}
	} else {
		*ball = 3;
		*angle = 0;
	}
}
