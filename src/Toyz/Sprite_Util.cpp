// A sprite without a picture, to be put where a pet shall go (`Sprite_Util`).
#include "PetzCommon.h"
#include "XStruct.h"
#include "LoadInfo.h"
#include "Oberon.h"
#include "Sprite_Util.h"

Sprite_Util *g_EmptySprite = 0;

Sprite_Util::Sprite_Util()
{
}

void Sprite_Util::InitUtil(short id, const char *name)
{
	InitAlpoSprite(LoadInfo(id, name ? name : "Utility"), (EType)-1);
	g_Oberon.AddAlpo(*this);
}
