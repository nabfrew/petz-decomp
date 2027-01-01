// A piece of clothing that lies about, flat or as a body of its own.
#include "PetzCommon.h"
#include <stdlib.h>
#include "XStruct.h"
#include "Sprites.h"
#include "Affinity.h"
#include "CursorSprite.h"
#include "LinezCache.h"
#include "Oberon.h"
#include "PetSprite.h"
#include "PetzMatch.h"
#include "Filmstrip.h"
#include "Sprite_Case.h"
#include "Sprite_Clot.h"
#include "XLibraryList.h"
#include "XLinez.h"

Clot::~Clot()
{
	m_forCats.DeletePointers().m_size = 0;
	m_forDogs.DeletePointers().m_size = 0;
}

void Clot::InitClot(const char *tag, const char *library, const XLibraryList *libraries)
{
	char file[256] = "";
	sprintf(file, "%s%s\\%s%s", "\\Art\\Sprites\\Toyz\\", tag, tag, ".clz");
	ClothingInfo::InitFromFile(m_forCats, file, library, (EClothType)0, (ESpecies)2, libraries);
	ClothingInfo::InitFromFile(m_forDogs, file, library, (EClothType)0, (ESpecies)1, libraries);
}

bool Clot::DropOnPet(XTPoint<int> at)
{
	if (g_Oberon.m_0004 == g_Oberon.GetArea("Clothes Closet")) {
		pfvector<AlpoSprite *, const char *> list(0);
		if (GetAlpoList(list, PetzMatch(eMatchAll), 0))
			for (int i = 0; i < list.GetSize(); i++)
				if (list[i]->GetDrawRect().Contains(at)
					&& (!g_Case->GetDrawRect().Contains(at) || list[i]->GetIsBefore(*g_Case, true))) {
					PetSprite *pet = (PetSprite *)list[i];
					Linez &linez = pet->m_petzInfo->m_lnzInfo.m_now;
					if (linez.m_clothing->PutOnNearestEmptySlot(*pet, linez.m_species == 2 ? m_forCats : m_forDogs, at)) {
						pet->CreateHeadShot((ColorTypes)243);
						m_pet = pet;
						return true;
					}
				}
	}
	return false;
}

Sprite_Clot_Flat::Sprite_Clot_Flat()
{
	m_caseable = false;
	m_photable = false;
	m_saveable = false;
}

void Sprite_Clot_Flat::InitToy(bool isNew, Host *host)
{
	char tag[256] = "";
	ToySprite::InitToy(isNew, host);
	SetAdjValue((EAdj)0, 1);
	SetAdjValue((EAdj)21, 15);
	LoadString(*(m_libraries ? m_libraries->GetInstanceList() : &s_NullLibInstance), 1002, tag, sizeof(tag));
	InitClot(tag, m_loadInfo.m_displayName, m_libraries);
}

void Sprite_Clot_Flat::RunClicksDropped(const char *command, const char *from)
{
	if (DropOnPet(GetDrawPoint())) {
		m_pet->PushEvent((EventName)15, this, g_CursorSprite);
		PlayFoleySound((EFoleySound)1, (EFlavor)-1);
		SetShouldIBeDeleted(true);
	} else
		ToySprite::RunClicksDropped(command, from);
}

void Sprite_Clot_Flat::PlayFoleySound(EFoleySound sound, EFlavor flavor)
{
	AlpoSprite::PlayFoleySound(sound, flavor);
}

Sprite_Clot_More::Sprite_Clot_More()
{
	m_caseable = false;
	m_photable = false;
	m_saveable = false;
}

void Sprite_Clot_More::InitToy(bool isNew, Host *host)
{
	char tag[256] = "";
	ToySprite::InitToy(isNew, host);
	SetAdjValue((EAdj)0, 1);
	SetAdjValue((EAdj)21, 15);
	LoadString(*(m_libraries ? m_libraries->GetInstanceList() : &s_NullLibInstance), 1002, tag, sizeof(tag));
	InitClot(tag, m_loadInfo.m_displayName, m_libraries);
	InitToyLnzAndScp("Clothes", sizeof(Sprite_Clot_More), 0);
	if (m_forCats.GetSize()) {
		m_linez->m_clothing->AddTo(*m_forCats[0], 0);
		m_linez->m_clothing->PutOnAll(*m_ballz, false);
	}
}

void Sprite_Clot_More::RunClicksDropped(const char *command, const char *from)
{
	if (DropOnPet(GetDrawPoint())) {
		m_pet->PushEvent((EventName)15, this, g_CursorSprite);
		PlayFoleySound((EFoleySound)1, (EFlavor)-1);
		SetShouldIBeDeleted(true);
	} else
		ToySprite3D::RunClicksDropped(command, from);
}

void Sprite_Clot_More::PlayFoleySound(EFoleySound sound, EFlavor flavor)
{
	AlpoSprite::PlayFoleySound(sound, flavor);
}

void Sprite_Clot_More::GetFreeBallToAttachTo(E3DToyAttach how, int held, int *ball, int *angle)
{
	*ball = 0;
	*angle = 0;
}
