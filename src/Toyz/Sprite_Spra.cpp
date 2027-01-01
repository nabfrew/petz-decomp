// A spray bottle, and what comes out of it: that wets and frightens whoever it meets.
#include "PetzCommon.h"
#include <stdlib.h>
#include "XStruct.h"

// stands before the tables of Sprites.h (proven by the order of the symbols), so probably in a header
static const double c_Alpo_MinThrowSpeed = 30;

#include "Sprites.h"
#include "Affinity.h"
#include "CursorSprite.h"
#include "Filmstrip.h"
#include "MouseSprite.h"
#include "Oberon.h"
#include "PetSprite.h"
#include "Sprite_Bowl.h"
#include "Sprite_Case.h"
#include "Sprite_Spra.h"
#include "Sprite_SBox.h"

Sprite_Mist::Sprite_Mist()
{
	m_clipable = false;
	m_grabable = false;
	m_physical = false;
	m_saveable = false;
	m_bottle = 0;
	m_user = 0;
	m_offset.x = 0;
	m_offset.y = 0;
}

void Sprite_Mist::RunUpdate()
{
	pfvector<AlpoSprite *, const char *> list(0);
	AlpoSprite::RunUpdate();
	if (m_filmstrip->GetStackDone()) {
		m_user = 0;
		g_Oberon.MoveAlpoToHost(*this, *g_Oberon.GetArea("Crib"), -1);
	}
	if (m_filmstrip->GetIndex() == 2) {
		XTRect<int, long> water;
		water = GetDrawRect();
		water.right -= 30;
		GetAlpoList(list, 0);
		for (int i = 0; i < list.GetSize(); i++) {
			if (list[i]->GetIsPetz()) {
				bool getsWet = true;
				PetSprite *pet = (PetSprite *)list[i];
				if (pet->GetIsBehind(*g_Case, true)) {
					XTRect<int, long> all = pet->GetDrawRect();
					XTRect<int, long> hidden = pet->GetDrawRect();
					hidden.Isect(g_Case->GetDrawRect());
					int width = Width(all) - Width(hidden);
					int height = Height(all) - Height(hidden);
					if (width < 50 && height < 50)
						getsWet = false;
				}
				if (water.DoesIsect(pet->GetDrawRect()) && getsWet)
					pet->PushEvent((EventName)14, m_bottle, m_user ? m_user : g_CursorSprite);
				else
					pet->PushEvent((EventName)13, m_bottle, m_user ? m_user : g_CursorSprite);
			} else if (list[i]->GetIsMice()) {
				MouseSprite *mouse = (MouseSprite *)list[i];
				if (water.DoesIsect(mouse->GetDrawRect()) && mouse->GetCurState() != 1) {
					mouse->DetachSprites(-1, 666);
					mouse->m_biorhythms[1].SetVal(100);
					if (m_bottle && m_bottle->GetAdjValue((EAdj)7) == 26)
						mouse->m_3dac = true;
				}
			} else if (list[i]->GetIsToyz()) {
				AlpoSprite *sprite = list[i];
				if (water.DoesIsect(sprite->GetDrawRect())) {
					if (!sprite->GetAdjValue((EAdj)14))
						sprite->SetAdjValue((EAdj)14, 1);
					if (sprite->GetAdjValue((EAdj)2) == 5 && sprite->GetAdjValue((EAdj)7) != 4) {
						if (GetAdjValue((EAdj)7) == 23) {
							if (sprite->GetAdjValue((EAdj)7) == 6)
								sprite->SetAdjValue((EAdj)17, Min(sprite->GetAdjValue((EAdj)17) + 20, 100));
						} else
							((Sprite_Bowl *)sprite)->SetRush(3);

					}
					if (sprite->GetAdjValue((EAdj)2) == 31) {
						if (GetAdjValue((EAdj)7) == 23) {
							if (sprite->GetAdjValue((EAdj)7) == 6)
								sprite->SetAdjValue((EAdj)17, Min(sprite->GetAdjValue((EAdj)17) + 20, 100));
						} else
							((Sprite_Seed *)sprite)->SetRush(3);

					}
				}
			}
		}
	}
	UpdateFilmstripAndRect();
}

void Sprite_Mist::Spray(XTPoint<int> at, AlpoSprite *user)
{
	g_Oberon.MoveAlpoToHere(*this, -1);
	m_filmstrip->Reset(false);
	m_filmstrip->PushGroup("UsedA");
	SetDrawRect(m_filmstrip->GetBounds("UsedA"));
	SetDrawPoint(at += m_offset);
	m_user = user;
}

Sprite_Spra::Sprite_Spra()
{
	m_baskable = true;
	m_caseable = true;
	m_holeable = true;
	m_presable = true;
	m_grabCurs = (CursorType)5;
	m_mist = 0;
}

void Sprite_Spra::InitToyHostStuff()
{
	InitHost((EOpen)0, false, 0);
	m_mist = NewNewMist();
	if (m_mist) {
		m_mist->InitToy(true, 0);
		m_mist->m_bottle = this;
	}
}

void Sprite_Spra::RunClicksDropped(const char *command, const char *from)
{
	ToySprite::RunClicksDropped(command, from);
	if (m_mist) {
		if (GetSpeed() >= c_Alpo_MinThrowSpeed)
			PlayFoleySound((EFoleySound)1, (EFlavor)-1);
		m_mist->Spray(GetDrawPoint(), m_grabbingOld);
	}
}

bool Sprite_Spra::SetShouldIBeDeleted(bool isToBe)
{
	if (m_mist)
		m_mist->SetShouldIBeDeleted(isToBe);
	return AlpoSprite::SetShouldIBeDeleted(isToBe);
}
