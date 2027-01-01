// Food that crumbs fall from, and the crumbs.
#include "PetzCommon.h"
#include <stdlib.h>
#include "XStruct.h"
#include "Filmstrip.h"
#include "Sprite_Food.h"

static const char *c_Crum_GrabComment[] = { "GrabbedA\0", "GrabbedB\0", "GrabbedC\0", "GrabbedD\0", "GrabbedE\0", "GrabbedF\0" };
static const char *c_Crum_DropComment[] = { "DroppedA\0", "DroppedB\0", "DroppedC\0", "DroppedD\0", "DroppedE\0", "DroppedF\0" };
static const char *c_Crum_RestComment[] = { "RestingA\0", "RestingB\0", "RestingC\0", "RestingD\0", "RestingE\0", "RestingF\0" };

Sprite_Crum::Sprite_Crum()
{
	m_holeable = true;
	m_sBoxable = true;
	m_tBoxable = true;
	m_saveable = false;
}

void Sprite_Crum::RunClicksGrabbed(const char *)
{
	ToySprite::RunClicksGrabbed(c_Crum_GrabComment[m_shape]);
}

void Sprite_Crum::RunClicksDropped(const char *, const char *)
{
	ToySprite::RunClicksDropped(c_Crum_DropComment[m_shape], c_Crum_RestComment[m_shape]);
}

Sprite_Food::Sprite_Food()
{
	m_baskable = true;
	m_caseable = true;
	m_holeable = true;
	m_presable = true;
}

Sprite_Crum *Sprite_Food::GetNewCrum()
{
	Sprite_Crum *crum = NewNewCrum();
	if (crum) {
		crum->InitToy(true, 0);
		crum->SetDrawPoint(GetDrawPoint());
		return crum;
	}
	return 0;
}
