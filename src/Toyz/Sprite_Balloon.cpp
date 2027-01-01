// A balloon, blown up by a machine.
#include "PetzCommon.h"
#include <stdlib.h>
#include "XStruct.h"
#include "Sprites.h"
#include "Affinity.h"
#include "Area.h"
#include "Filmstrip.h"
#include "Sprite_Balloon.h"

Sprite_Balloon::Sprite_Balloon()
{
	m_caseable = false;
	m_baskable = false;
	m_holeable = false;
	m_presable = false;
	m_saveable = false;
	m_grabable = false;
	m_grabCurs = (CursorType)5;
	m_state = 1;
	m_machine = 0;
}

Sprite_Balloon::~Sprite_Balloon()
{
	if (m_machine)
		m_machine->BalloonDetached(this, 4);
}

XTPoint<int> Sprite_Balloon::GetHoldMagic() const
{
	return MakePoint(128, 172);
}

#define TOY_DIR "\\Art\\Sprites\\Toyz\\"

void Sprite_Balloon::InitToyResources()
{
	char tag[256];
	char file[256];
	LoadString(*(m_libraries ? m_libraries->GetInstanceList() : &s_NullLibInstance), 1002, tag, sizeof(tag));
	sprintf(file, "%s%s\\%s.flm", TOY_DIR, tag, tag);
	m_filmstrip = new Filmstrip(m_libraries);
	m_filmstrip->LoadFilmstrip(file);
	m_filmstrip->SetIndex(0);
	sprintf(file, "%s%s\\Sounds_%s.txt", TOY_DIR, tag, tag);
	XSoundInit(file);
	sprintf(file, "%s%s\\BEvent_%s.txt", TOY_DIR, tag, tag);
	GetBannerDataFromFile(file, m_banners);
}

// guessed: that the three questions are one function in place is likely
inline bool IsAboveGround(const AlpoSprite &sprite)
{
	XTRect<int, long> place = sprite.GetDrawRect();
	return place.bottom < g_Oberon.m_0004->GetLowestHorizonAt(place.left, place.right);
}

void Sprite_Balloon::RunUpdate()
{
	ToySprite::RunUpdate();
	if (m_filmstrip->GetStackDone()) {
		switch (m_state) {
		case 2:
			m_state = 3;
			m_grabable = true;
			break;
		case 4:
			if (!IsAboveGround(*this)) {
				m_filmstrip->PushGroup("DroppedA");
				m_filmstrip->PushGroup("RestingA");
				m_state = 6;
			} else
				m_filmstrip->PushGroup("FloatA");
			break;
		case 5:
			SetShouldIBeDeleted(true);
			break;
		}
	}
}

bool Sprite_Balloon::IsFloating()
{
	XTRect<int, long> place = GetDrawRect();
	return place.bottom < g_Oberon.m_0004->GetLowestHorizonAt(place.left, place.right);
}

void Sprite_Balloon::RunClicksDropped(const char *dropped, const char *resting)
{
	if (!IsAboveGround(*this))
		ToySprite::RunClicksDropped(dropped, resting);
	else {
		m_filmstrip->Reset(false);
		m_filmstrip->PushGroup("FloatA");
		m_state = 4;
	}
}

void Sprite_Balloon::PlayFoleySound(EFoleySound sound, EFlavor flavor)
{
	if (sound != 4)
		AlpoSprite::PlayFoleySound(sound, flavor);
}

void Sprite_Balloon::DoInflate()
{
	if (m_state != 2) {
		if (m_state == 1) {
			m_filmstrip->PushGroup("InflateA");
			m_state = 2;
			PlayFoleySound((EFoleySound)22, (EFlavor)-1);
		} else if (m_state == 3) {
			m_state = 5;
			m_machine->BalloonDetached(this, 2);
			m_filmstrip->PushGroup("BurstA");
			PlayFoleySound((EFoleySound)23, (EFlavor)-1);
			PushEventToAllPetz((EventName)9, this, g_EmptySprite, 0);
		}
	}
}

void Sprite_Balloon::RunClicksGrabbed(const char *comment)
{
	if (m_state == 3 && m_machine) {
		m_physical = true;
		m_machine->BalloonDetached(this, 3);
		m_machine = 0;
		comment = "GrabbedB";
	}
	ToySprite::RunClicksGrabbed(comment);
}

void Sprite_Balloon::AttachToMachineAt(const XTPoint<int> &place, BalloonMachineInterface *machine)
{
	m_machine = machine;
	m_state = 1;
	m_physical = false;
	m_filmstrip->Reset(false);
	m_filmstrip->PushGroup("RestingB");
	SetHoldPoint(place);
}

void Sprite_Balloon::MachineDetached()
{
	m_machine = 0;
	m_physical = true;
}
