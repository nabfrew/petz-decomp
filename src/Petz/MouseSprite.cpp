// The mice and the cockroaches (`MouseSprite`): how one is made, its inner values, and what it does in the hand.
#include "PetzCommon.h"
#include <stdlib.h>
#include <string.h>
#include "XStruct.h"
#include "Sprites.h"
#include "Affinity.h"
#include "Area.h"
#include "PetzMatch.h"
#include "PetzInfo.h"
#include "XCursor.h"
#include "ShlGlobals.h"
#include "Personality.h"
#include "DownloadInfo.h"
#include "VoiceRec.h"
#include "GlobalMouseStateMachine.h"
#include "SliderWindow.h"

short GetNewSessionID(short);

pfvector<XTSmartPtr<MouseSprite *>, const char *> g_MouseSprite(5);
Area *g_PlaysceneEditor;

// guessed, both as in AlpoSprite.cpp
inline XTPoint<int> PointOf(int x, int y)
{
	XTPoint<int> p;
	p.y = y;
	p.x = x;
	return p;
}
inline void SetUserStop(AlpoSprite *sprite) { AlpoSprite::s_UserStop = sprite; }

// guessed: that one more inline function is called at the end of InitMouseSprite is proven by what stands in place
// there, that it is this one is not
inline const char *GetSounds(const XBallz &ballz) { return ballz.m_owner->m_linez->m_sounds; }

void GlobalMouseStateMachine::NewState(MouseGlobalState state)
{
	BaseNewState(state);
}

void GlobalMouseStateMachine::InitMouseGlobalState(MouseSprite *mouse)
{
	m_mouse = mouse;
	LoadStateNames(4000, 4);
}

void GlobalMouseStateMachine::Dispatch(bool isNew, bool isLeaving)
{
	switch (m_state) {
	case 1: m_mouse->DoGSInMouseHole(isNew, isLeaving); break;
	case 2: m_mouse->DoGSMouseExplore(isNew, isLeaving); break;
	case 3: m_mouse->DoGSMouseFlee(isNew, isLeaving); break;
	}
}

MouseGlobalState GlobalMouseStateMachine::GetState()
{
	return (MouseGlobalState)m_state;
}

MouseSprite::MouseSprite() : m_biorhythms(4)
{
	m_3d4c = 0;
	m_3d50 = 0;
	m_biorhythms.SetN(4);
	m_3d60 = 0; m_isCockroach = false; m_3d68 = 0; m_3d6c = false; m_3d70 = 0; m_3d74 = 0;
	m_3d78 = 0; m_3d88 = 0; m_3d98 = 0; m_3da8 = false; m_3da9 = false; m_3daa = false; m_3dab = false; m_3dac = false;
	m_3db0 = 0; m_3dc0 = 0;
	m_2d3c = 47;
	m_2d3a = true;
	m_3663 = false;
}

MouseSprite::~MouseSprite()
{
	SafeDelete(m_3d4c);
	SafeDelete(m_3d60);
	SafeDelete(m_3d50);
	DeleteObject(m_3db0);
	DeleteObject(m_3dc0);
}

void MouseSprite::InitMouseSprite(short id)
{
	InitAlpoSprite(LoadInfo(id, "Mouse"), (EType)0);
	InitHost((EOpen)3, true, 1);
	SetAdjValue((EAdj)1, 2);
	SetAdjValue((EAdj)36, 100);
	SetAdjValue((EAdj)8, Rand(11) + 40);
	SetAdjValue((EAdj)9, Rand(11) + 40);
	SetAdjValue((EAdj)10, Rand(11) + 45);
	m_3d4c = new Linez(m_libraries);
	if (g_MouseSprite[0] == this) {
		m_3d4c->LoadLinezFile("\\PtzFiles\\Mouse\\mouse1.lnz", 0, 0);
		m_isCockroach = false;
	} else if (g_MouseSprite[1] == this) {
		m_3d4c->LoadLinezFile("\\PtzFiles\\Mouse\\mouse2.lnz", 0, 0);
		m_isCockroach = false;
	} else {
		m_3d4c->LoadLinezFile("\\PtzFiles\\Mouse\\cockroach.lnz", 0, 0);
		m_isCockroach = true;
		strcpy(m_loadInfo.m_file, "Cockroach");
	}
	m_3d68 = 0;
	InitScriptSprite("\\PtzFiles\\Mouse\\", *m_3d4c, "Mouse", sizeof(MouseSprite), (ScriptSpriteInitMode)1);
	LoadScripts("\\ptzfiles\\mouse\\mouse.scp", 0, 0, 0);
	m_3d50 = new GlobalMouseStateMachine;
	m_3d50->InitMouseGlobalState(this);
	m_3db0 = new Sprite_Util;
	m_3db0->InitUtil(GetNewSessionID(4000), 0);
	m_3dc0 = new Sprite_Util;
	m_3dc0->InitUtil(GetNewSessionID(4000), 0);
	SetHeft(3);
	InitBrain();
	m_fudgers[1].SetDefaultAimRate(5000, 3, 90, 0);
	m_fudgers[2].SetDefaultAimRate(5000, 3, 90, 0);
	m_fudgers[1].SetLowerLim(-40);
	m_fudgers[1].SetUpperLim(40);
	m_fudgers[2].SetLowerLim(-50);
	m_fudgers[2].SetUpperLim(50);
	m_fudgers[1].SetDefaultAimRate(3000, 3, 90, 0);
	m_fudgers[18].SetFudgerNow(m_ballz->m_owner->m_linez->m_defaultScale1);
	m_fudgers[17].SetFudgerNow(m_ballz->m_owner->m_linez->m_defaultScale2);
	LoadStateNames(2000, 9);
	m_fudgers[1].SetLowerLim(-40);
	m_fudgers[1].SetUpperLim(40);
	m_fudgers[2].SetLowerLim(-50);
	m_fudgers[2].SetUpperLim(50);
	m_fudgers[1].SetDefaultAimRate(3000, 3, 90, 0);
	m_fudgers[0].SetAimRate(5000);
	m_3da8 = false;
	m_3da9 = false;
	m_3dab = percentChance(m_isCockroach ? 90 : 50);
	m_3daa = false;
	m_3dac = false;
	XSoundInit(GetSounds(*m_ballz));
	g_Oberon.AddAlpo(*this);
	g_Oberon.MoveAlpoToHere(*this, -1);
}

void MouseSprite::DoPhysics()
{
	if (m_state == 7 && AmIAboveHorizon())
		AlpoSprite::DoPhysics();
}

bool MouseSprite::AmIAboveHorizon()
{
	XTPoint<int> p = GetDrawPoint();
	p.y += 100;
	return IsPointAboveHorizon1(p);
}

void MouseSprite::RunClicks()
{
	Host::RunClicks();
	if (!GetGrabbing() && !s_UserGrab && !s_UserStop && GetDrawRect().Contains(g_ShlGlobals->m_mouse[0])) {
		if (GetHostArea(*this))
			SetUserStop(this);
		if ((g_ShlGlobals->m_2da[0] && !g_ShlGlobals->m_2da[1] || g_ShlGlobals->m_2d0[0] && !g_ShlGlobals->m_2d0[1])
			&& m_state != 1 && !m_3314) {
			SetGrabbing(g_CursorSprite, 0);
			m_3d98 = g_CursorSprite;
			ResetStack((ResetType)2, 5);
			NewState((MouseState)6);
		}
	}
}

void MouseSprite::RunUpdate()
{
	AlpoSprite::RunUpdate();
	bool isInHand = m_state == 6 || m_state == 7 || g_Case->GetDrawRect().Contains(GetDrawPoint());
	if (m_isCockroach && !isInHand)
		m_3b70 = -40000;
	else if (IsShelfHere0() && !isInHand)
		SetDepth(g_Case, 0);
	for (int i = 0; i < 4; i++)
		m_biorhythms[i].Update();
	m_3d50->UpdateState();
	UpdateState();
	UpdateShiftSprite();
	if (m_3d60)
		m_3d60->UpdateSliders();
}

void MouseSprite::InitBrain()
{
	m_biorhythms[0].InitBrain(eBrainDrift, 0);
	m_biorhythms[0].SetCenterVal(0);
	m_biorhythms[0].SetCenteringRate(m_isCockroach ? 2 : 8);
	m_biorhythms[0].SetVal(100);
	m_biorhythms[1].InitBrain(eBrainDrift, 1);
	m_biorhythms[1].SetCenterVal(0);
	m_biorhythms[1].SetCenteringRate(10);
	m_biorhythms[1].SetVal(0);
	m_biorhythms[2].InitBrain(eBrainDrift, 2);
	m_biorhythms[2].SetCenterVal(0);
	m_biorhythms[2].SetCenteringRate(10);
	m_biorhythms[2].SetVal(0);
	m_biorhythms[3].InitBrain(eBrainDrift, 3);
	m_biorhythms[3].SetCenterVal(100);
	m_biorhythms[3].SetCenteringRate(10);
	m_biorhythms[3].SetVal(100);
	m_biorhythms[1].SetVal(Rand(70) + 30);
}

void MouseSprite::NewState(MouseState state)
{
	BaseNewState(state);
	if (state != 6 && state != 7 && (m_nextBallState.m_rotation.GetTilt() || m_nextBallState.m_rotation.GetRoll())) {
		dprintf("###NOTE:  Doing extra special tilt/roll reset");
		SetSwingSprite(0);
		if (m_nextBallState.m_rotation.GetTilt()) {
			m_fudgers[2].SetupAlign(0);
			m_fudgers[2].AlignOverStepsGo(5);
		}
		if (m_nextBallState.m_rotation.GetRoll()) {
			m_fudgers[1].SetupAlign(0);
			m_fudgers[1].AlignOverStepsGo(5);
		}
	}
}

void MouseSprite::Dispatch(bool isNew, bool isLeaving)
{
	switch (m_state) {
	case 1: DoMouseWaitInHole(isNew, isLeaving); break;
	case 2: DoMouseMightComeOut(isNew, isLeaving); break;
	case 3: DoMouseLocomote(isNew, isLeaving); break;
	case 4: DoMouseSniffingInterest(isNew, isLeaving); break;
	case 5: DoMouseLookAround(isNew, isLeaving); break;
	case 6: DoMouseDangling(isNew, isLeaving); break;
	case 7: DoMousePostDangling(isNew, isLeaving); break;
	case 8: DoMousePlayDead(isNew, isLeaving); break;
	}
}

void MouseSprite::Draw(XTRect<int, long> *place, XTRect<int, long> *clip, XDrawPort *port, EStackDraw stack)
{
	ScriptSprite::Draw(place, clip, port, stack);
}

void MouseSprite::DoMouseDangling(bool isNew, bool isLeaving)
{
	if (isNew) {
		PushScriptElements(0x40000010, m_3d98->GetID(), 0x40000063);
		if (m_3d98 && m_3d98->GetIsPetz())
			m_3d70 = 0;
		else {
			m_biorhythms[1].Increment(m_isCockroach ? 100 : 45);
			XCursor::theirCursor->JumpCutToCursor((CursorType)0, false);
			XCursor::theirCursor->PushTransitionToNeutral((CursorType)1);
		}
		m_fudgers[0].SetIsAimOff(false);
		m_fudgers[0].SetDriftTarget(Rand(3) - 4);
	}
	if (isLeaving) {
		SetGrabbing(0, 0);
		SetSwingSprite(0);
		if (m_3d98 == g_CursorSprite)
			XCursor::theirCursor->PushTransitionToNeutral((CursorType)0);
	} else if (m_3d98 && (m_3d98 != g_CursorSprite || g_ShlGlobals->m_2da[0] || g_ShlGlobals->m_2d0[0])) {
		if (PopScript() & 1) {
			if (m_3d98 && m_3d98->GetIsPetz()) {
				if (m_3d70 < Rand(3) + 2)
					m_3d70++;
				else if (!m_isCockroach) {
					NewState((MouseState)8);
					return;
				}
			} else
				m_biorhythms[1].Increment(5);
			PushStoredAction(m_isCockroach ? 40 : 4, -1, false);
			if (percentChance(50))
				PushLayeredAction(21, -1, 1, 0, -1);
			PopScript();
		}
		XTRect<int, long> place = GetDrawRect();
		XTPoint<int> p;
		m_ballz->GetBallOffset(&p, &m_nextBallState, place, 15);
		place += PointOf(g_ShlGlobals->m_mouse[0].x - p.x, g_ShlGlobals->m_mouse[0].y - p.y);
		SetDrawRect(place);
	} else {
		ResetStack((ResetType)2, 5);
		NewState((MouseState)7);
	}
}

void MouseSprite::DoMousePostDangling(bool isNew, bool isLeaving)
{
	if (isNew) {
		m_3d98 = 0;
		PushScriptElements(0x40000062, 0x40000063);
		m_fudgers[0].SetDriftTarget(0);
		m_fudgers[0].SetIsAimOff(true);
		if (AmIAboveHorizon()) {
			m_3d6c = false;
			PushStoredAction(m_isCockroach ? 40 : 4, -1, false);
		} else {
			m_3d6c = true;
			PushTransitionToNeutralPos(9);
		}
	}
	if (!isLeaving) {
		int cues = PopScript();
		if (!m_3d6c && !AmIAboveHorizon()) {
			m_3d6c = true;
			ResetStack((ResetType)2, 5);
			PushStoredAction(41, -1, false);
		}
		if (cues & 1) {
			if (!m_3d6c) {
				PushStoredAction(m_isCockroach ? 40 : 4, -1, false);
				PopScript();
			} else
				m_3d50->NewState(eMouseExplore);
		}
	}
}

bool MouseSprite::IsMouseHoleCovered()
{
	if (m_isCockroach)
		return false;
	return g_ShlGlobals->m_coverMouseHole;
}

bool MouseSprite::IsSpriteInShelf(AlpoSprite *)
{
	return true;
}

MouseSprite *MouseSprite::GetOther()
{
	MouseSprite *other = g_MouseSprite[0];
	if (other == this)
		other = g_MouseSprite[1];
	return other;
}

void MouseSprite::HandleSpriteDestroyed(AlpoSprite *sprite)
{
	if (m_3300 == sprite)
		DetachSprites(-1, 666);
	if (m_3d78 == sprite)
		m_3d78 = GetNextCuriosity();
	if (m_3378 == sprite)
		SetHeadTracking(false, 0, (HeadTrackMode)0, 2500, false);
}

int MouseSprite::MapBiorhythmToRange(MouseBiorhythm biorhythm, int from, int to)
{
	bool isBackwards = false;
	if (to <= from) {
		int old = to;
		to = from;
		from = old;
		isBackwards = true;
	}
	double range = to - from;
	double part = m_biorhythms[biorhythm].GetVal() * 0.01;
	if (isBackwards)
		part = 1 - part;
	part *= range;
	return (int)part + from;
}

bool MouseSprite::IsSpriteBeingHeldByCursor(AlpoSprite *sprite)
{
	return sprite->GetGrabbing() == g_CursorSprite || sprite == g_CursorSprite;
}

void MouseSprite::ResetMouse()
{
	ResetStack((ResetType)2, 5);
	SupressNextAutoTransition();
	ResetLayeredAction(0);
	SetHeadTracking(false, 0, (HeadTrackMode)0, 2500, false);
	m_fudgers[3].SetAimTarget(0);
	m_fudgers[4].SetAimTarget(0);
	m_fudgers[5].SetAimTarget(0);
	g_Oberon.MoveAlpoToHere(*this, -1);
	m_3d50->NewState(eMouseInHole);
}

bool MouseSprite::GetShouldIDoHorizon() const
{
	if (m_state == 3) {
		AlpoSprite *hole = ((MouseSprite *)this)->GetMouseHole();
		XTPoint<int> here = GetDrawPoint();
		XTPoint<int> there = hole->GetDrawPoint();
		if (here.y > there.y - 50 && here.x > there.x - 50 && here.x < there.x + 50)
			return false;
	}
	if (g_ShlGlobals && g_ShlGlobals->m_2b)
		return false;
	if (m_state == 2 || m_state == 7 && !m_3d6c)
		return false;
	return true;
}
