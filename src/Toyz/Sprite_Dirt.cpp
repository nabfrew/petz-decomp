// Dirt that a pet digs up and fills in again.
#include "PetzCommon.h"
#include <stdlib.h>
#include "XStruct.h"
#include "Filmstrip.h"
#include "Oberon.h"
#include "Sprite_Dirt.h"

Sprite_Dirt::Sprite_Dirt()
{
	m_clipable = false;
	m_grabable = false;
	m_saveable = false;
}

void Sprite_Dirt::InitDirt(short id, const XTPoint<int> &place, const char *name)
{
	InitAlpoSprite(LoadInfo(2000, "Dirt"), (EType)6);
	m_3b70 = -40000;
	m_3b7c = true;
	SetDrawPoint(place);
	InitToyLnzAndScp(name, sizeof(Sprite_Dirt), "Dirt");
	SetAdjValue((EAdj)2, 13);
	SetAdjValue((EAdj)6, 9);
	SetAdjValue((EAdj)7, 15);
	SetAdjValue((EAdj)8, 60);
	SetAdjValue((EAdj)9, 60);
	SetAdjValue((EAdj)10, 100);
	g_Oberon.AddAlpo(*this);
}

void Sprite_Dirt::RunUpdate()
{
	m_fudgers[2].SetIsAimOff(false);
	m_fudgers[0].SetIsAimOff(false);
	m_fudgers[1].SetIsAimOff(false);
	PopScript();
}

void Sprite_Dirt::DoDirtDigsAnimation(XTPoint<int> place, int angle)
{
	if (!GetNumFramesRemainingInCurAction()) {
		SetDrawPoint(place);
		m_fudgers[0].SetFudgerNow(angle);
		PushStoredAction(0, -1, false);
	}
}

void Sprite_Dirt::DoDirtFillAnimation(XTPoint<int> place, int angle)
{
	ResetStack((ResetType)2, 5);
	SetDrawPoint(place);
	m_fudgers[0].SetFudgerNow(angle);
	PushStoredAction(1, -1, false);
}
