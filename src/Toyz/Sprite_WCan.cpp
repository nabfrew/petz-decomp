// A can: what it waters gets wet, and bowls and seeds fill and grow faster.
#include "PetzCommon.h"
#include <stdlib.h>
#include "XStruct.h"
#include "Sprites.h"
#include "Affinity.h"
#include "CursorSprite.h"
#include "DxSound.h"
#include "Filmstrip.h"
#include "MouseSprite.h"
#include "Oberon.h"
#include "PetSprite.h"
#include "Sprite_Bowl.h"
#include "Sprite_SBox.h"
#include "Sprite_WCan.h"

Sprite_WCan::Sprite_WCan()
{
	m_caseable = true;
	m_isPouring = false;
}

void Sprite_WCan::RunUpdate()
{
	pfvector<AlpoSprite *, const char *> list(0);
	AlpoSprite::RunUpdate();
	if (GetGrabbing() && (GetGrabbing() == g_CursorSprite || m_3314)) {
		XTRect<int, long> water;
		water = GetDrawRect();
		water.right = water.left + Width(water) / (m_isPouring ? 2 : 4);
		water.top += Height(water) / 2;
		GetAlpoList(list, 0);
		for (int i = 0; i < list.GetSize(); i++) {
			if (list[i] != this && (list[i]->GetIsChrz() || list[i]->GetIsToyz()) && list[i]->GetDrawRect().DoesIsect(water)) {
				if (m_isPouring) {
					if (m_filmstrip->GetStackDone())
						m_filmstrip->PushGroup("PourB");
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
							pet->PushEvent((EventName)14, this, m_grabbing);
					} else if (list[i]->GetIsMice()) {
						MouseSprite *mouse = (MouseSprite *)list[i];
						if (water.DoesIsect(mouse->GetDrawRect()) && mouse->GetCurState() != 1) {
							mouse->m_biorhythms[1].SetVal(100);
							mouse->DetachSprites(-1, 666);
						}
					} else {
						AlpoSprite *sprite = list[i];
						if (water.DoesIsect(sprite->GetDrawRect())) {
							if (!sprite->GetAdjValue((EAdj)14))
								sprite->SetAdjValue((EAdj)14, 1);
							if (sprite->GetAdjValue((EAdj)2) == 5 && sprite->GetAdjValue((EAdj)7) != 4)
								((Sprite_Bowl *)sprite)->SetRush(3);
							if (sprite->GetAdjValue((EAdj)2) == 31)
								((Sprite_Seed *)sprite)->SetRush(3);
						}
					}
				} else {
					m_filmstrip->PushGroup("PourA");
					m_isPouring = true;
					PlayFoleySound((EFoleySound)7, (EFlavor)-1);
					break;
				}
			}
		}
		if (m_filmstrip->GetStackDone() && m_isPouring) {
			m_filmstrip->PushGroup("PourC");
			m_isPouring = false;
			if (m_sound.IsValid()) {
				XSoundStop(m_sound);
				PlayFoleySound((EFoleySound)6, (EFlavor)-1);
			}
		}
	} else {
		if (m_isPouring && m_sound.IsValid()) {
			XSoundStop(m_sound);
			PlayFoleySound((EFoleySound)6, (EFlavor)-1);
		}
		m_isPouring = false;
	}
	UpdateFilmstripAndRect();
}

void Sprite_WCan::AddInHostExtraCode(Host &host)
{
	if (m_isPouring)
		StopPouring();
	m_isPouring = false;
	ToySprite::AddInHostExtraCode(host);
}
