// A sprite moved by a script, second file: what happens in each picture. PopScript runs the script up to its next
// frame, the rest are its helpers. The name of the file is guessed.
#include "PetzCommon.h"
#include "ScriptSprite.h"
#include "Stack.h"
#include "XLinez.h"
#include "ShlGlobals.h"
#include "ScriptVerbs.h"
#include "DxSound.h"
#include "AlpoSprite.h"
#include "Area.h"
#include "Oberon.h"

#define NO_FRAME -1
#define FOREVER 999

// Guessed name: the frame stands in the downloaded files of these balls.
inline bool IsFrameOf(const XBallz &ballz, long frame)
{
	return ballz.m_downloadedFrames && ballz._GetRealData(frame, false) == ballz.m_downloadedFrames;
}

// Guessed name, as in XScrSprt.cpp.
inline int GetFrameFlags(XBallz *ballz, int frame)
{
	const BallFrame *f = ballz->GetRawFramePtr(frame);
	int flags = f->m_flags;
	ballz->ReleaseRawFramePtr(frame);
	return flags;
}

// Guessed name.
inline int GetHeight(const XTRect<int, long> &rect) { return rect.bottom - rect.top; }

// Guessed name: the place a sprite is in, if it is in none of the toys.
// Guessed name. In six places the number goes through one more step than GetNext() gives; what the author wrote there is not known.
inline long Next(Stack *s) { return s->GetNext(); }
// Guessed names.
inline void TurnAngle(int &angle, int by) { angle = NormalizeAngleFunc(angle + by); }
inline void StopAim(Fudger &fudger) { fudger.m_isAimOff = true; }
// Guessed names and form. That these two are assigned by one more function is shown by XDLink::Detach, which the exe calls
// there and has in place at the assignments further down.
inline void LookAt(XTSmartPtr<XSprite *> &target, XSprite *sprite) { target = sprite; }
inline void SwingOn(XTSmartPtr<ScriptSprite *> &swing, ScriptSprite *sprite) { swing = sprite; }
void ScriptSprite::UpdateSwing()
{
	if (m_3358) {
		XTPoint<int> p = m_3358->GetDrawPoint();
		if (m_2d3a)
			m_2d3c = Max(m_2d3c, GetHeight(GetDrawRect()) / 2);
		m_fudgers[1].SetSwingTarget(-p.x, m_2d38, m_2d3c, m_pendulumFriction);
		m_fudgers[2].SetSwingTarget(-(p.y / m_ballz->m_9a1c), m_2d39, m_2d3c, m_pendulumFriction);
	}
}

void ScriptSprite::PopScriptLight()
{
	const XTRect<int, long> &drawRect = GetDrawRect();
	XTRect<int, long> rect = drawRect;
	XTRect<int, long> old = drawRect;
	if (m_3358)
		UpdateSwing();
	UpdateFudgers();
	m_ballz->MoveFrameRect(&rect, &m_nextBallState, &m_ballState);
	m_ballState.m_whiskerTick = m_nextBallState.m_whiskerTick;
	if (rect != old || !(m_ballState == m_nextBallState))
		SetDrawRect(rect);
	m_2d48 = !(m_ballState == m_nextBallState);
	m_ballState = m_nextBallState;
}

int ScriptSprite::PopScript()
{
	int i, result = 0, glueBall = -1;
	long element;
	XTPoint<int> p;
	XTRect<int, long> rect = GetDrawRect(), focus;
	bool align = false, throwIt = false, lookAtUser = false;
	if (!m_2d49)
		AdvanceToNextBallState(true);
	m_2d49 = false;
	m_3068 = 0;
	m_306c = 0;
	for (;;) {
		while (m_stack->GetSize() <= m_stack->GetPosition()) {
			if (!m_2d64)
				goto shown;
			PopStackList();
		}
		element = m_stack->GetNext();
		if (element >= VERB(0)) {
			switch (element) {
			case VERB_START:
			case VERB_ALIGN_STOP:
			case VERB_NULL0:
			case VERB_END:
				break;
			case VERB_ACTION_START: {
				long action = m_stack->GetNext();
				m_3030 = action;
				m_2f94 = 0;
				m_3014 = m_actions(action).m_glueBall == -2;
				if (m_actions(action).m_startNeutral != m_3016.m_8)
					m_neutral = m_actions(action).m_startNeutral;
				if (m_dialogState == 0) {
					switch (m_actions(action).m_16) {
					case 0:
						m_dialogState = (ScriptDialogState)3;
						break;
					case 1:
						m_dialogState = (ScriptDialogState)4;
						break;
					case 2:
						switch (GetOtherPetPtr_NoNull()->m_dialogState) {
						case 3:
							m_dialogState = (ScriptDialogState)4;
							break;
						case 4:
							m_dialogState = (ScriptDialogState)3;
							break;
						case 5:
							m_dialogState = (ScriptDialogState)(Rand(2) ? 4 : 3);
							break;
						}
						break;
					case 3:
						m_dialogState = (ScriptDialogState)0;
						break;
					}
				}
				break;
			}
			case VERB_ACTION_DONE:
				if (m_3030 >= 0) {
					if (m_actions(m_3030).m_endNeutral != m_3016.m_8)
						m_neutral = m_actions(m_3030).m_endNeutral;
					if (!m_2d64) {
						m_dialogState = (ScriptDialogState)0;
						ScriptSprite *other = GetOtherPetPtr_CanReturnNull();
						if (other && other->m_dialogState == 2)
							other->StopWaitingForOtherPet(this);
					}
				}
				m_3014 = true;
				StopAim(m_fudgers[0]);
				m_304c = -2;
				if (m_hasRemoveDownloadActionReqest && !m_32ec) {
					bool safe = m_3030 < 0 || m_3030 >= m_339c || m_actions(m_3030).m_isDownloaded
						|| IsFrameOf(*m_ballz, m_ballState.m_frame) || IsFrameOf(*m_ballz, m_nextBallState.m_frame)
						? false : true;
					if (safe && m_3388) {
						if (!m_2d64 && m_stack->GetSize() <= m_stack->GetPosition()) {
							dprintf("#NOTE: calling UnloadDownloadedScripts because of m_HasRemoveDownloadActionReqest");
							UnloadDownloadedScripts();
						} else
							cprintf(0x40, "#NOTE: safe actions, but stack was not empty");
					} else
						m_3388 = safe;
				}
				m_3030 = -1;
				break;
			case VERB_START_BLOCK_LOOP:
			case VERB_START_BLOCK_CALLBACK:
			case VERB_START_BLOCK_CHANCE:
			case VERB_START_BLOCK_DIALOG_SYNCH:
			case VERB_START_BLOCK_ELSE:
			case VERB_START_BLOCK_LISTEN: {
				long count;
				switch (element) {
				case VERB_START_BLOCK_LOOP:
					count = Next(m_stack);
					break;
				case VERB_START_BLOCK_CHANCE: {
					long chance = m_stack->GetNext();
					count = Rand(100) < chance;
					break;
				}
				case VERB_START_BLOCK_CALLBACK: {
					long type = m_stack->GetNext();
					long argument = m_stack->GetNext();
					count = HandleCallbacks((CallbackType)type, argument);
					break;
				}
				case VERB_START_BLOCK_ELSE:
					count = !m_2fec[m_2fc0];
					m_2fec[m_2fc0] = count;
					break;
				case VERB_START_BLOCK_DIALOG_SYNCH: {
					ScriptSprite *other = GetOtherPetPtr_NoNull();
					if (other->m_dialogState == 3 || other->m_dialogState == 4) {
						count = 0;
						other->StopWaitingForOtherPet(this);
						if (m_dialogState == 3)
							m_dialogState = (ScriptDialogState)1;
						else if (m_dialogState == 4)
							m_dialogState = (ScriptDialogState)2;
						break;
					}
				}
				case VERB_START_BLOCK_LISTEN:
					count = FOREVER;
					if (element == VERB_START_BLOCK_LISTEN) {
						GetOtherPetPtr_NoNull();
						m_dialogState = (ScriptDialogState)2;
					}
					m_stack->SavePosition();
					SkipToEndOfLoop(m_stack);
					m_3050 = m_2d64;
					m_3054 = m_stack->GetPosition();
					m_3058 = m_neutral;
					m_stack->RestorePosition();
					break;
				default:
					count = 0;
					break;
				}
				m_2fec[m_2fc0] = count;
				if (!count)
					SkipToEndOfLoop(m_stack);
				else {
					m_2fc0++;
					m_2f98[m_2fc0] = count;
					m_2fc4[m_2fc0] = m_stack->GetPosition();
					if (m_2fc0 >= 10)
						dprintf("###ERROR:loop nesting overflow!");
				}
				break;
			}
			case VERB_START_LISTENING:
				GetOtherPetPtr_NoNull();
				m_dialogState = (ScriptDialogState)2;
				break;
			case VERB_DONE_TALKING1:
				m_stack->GetNext();
			case VERB_DONE_TALKING0: {
				ScriptSprite *other = (ScriptSprite *)GetSpritePtrFromGenericType((EScriptSpriteToken)3);
				m_dialogState = (ScriptDialogState)0;
				other->StopWaitingForOtherPet(this);
				break;
			}
			case VERB_PLAY_LAYERED_ACTION3: {
				long action = m_stack->GetNext();
				long count = m_stack->GetNext();
				long layer = m_stack->GetNext();
				PushLayeredAction(action, -1, count, layer, NO_FRAME);
				break;
			}
			case VERB_PLAY_LAYERED_ACTION4: {
				long action = m_stack->GetNext();
				long count = m_stack->GetNext();
				long layer = m_stack->GetNext();
				long baseFrame = m_stack->GetNext();
				PushLayeredAction(action, -1, count, layer, baseFrame);
				break;
			}
			case VERB_PLAY_LAYERED_ACTION_CALLBACK5:
			case VERB_PLAY_LAYERED_ACTION_CALLBACK6: {
				long type = m_stack->GetNext();
				long yes = m_stack->GetNext();
				long no = m_stack->GetNext();
				long count = m_stack->GetNext();
				long layer = m_stack->GetNext();
				long baseFrame = element == VERB_PLAY_LAYERED_ACTION_CALLBACK6 ? Next(m_stack) : NO_FRAME;
				if (HandleCallbacks((CallbackType)type, 0))
					PushLayeredAction(yes, -1, count, layer, baseFrame);
				else
					PushLayeredAction(no, -1, count, layer, baseFrame);
				break;
			}
			case VERB_SET_MOTION_SCALE1:
			case VERB_SET_MOTION_SCALE2: {
				long frame = element == VERB_SET_MOTION_SCALE1 ? m_nextBallState.m_frame : Next(m_stack);
				long scale = m_stack->GetNext();
				m_2f8c = frame;
				m_2f90 = scale;
				m_nextBallState.m_blendOffset.x = 0;
				m_nextBallState.m_blendOffset.y = 0;
				m_nextBallState.m_blendOffset.z = 0;
				break;
			}
			case VERB_SET_BLEND_OFFSET: {
				long from = m_stack->GetNext();
				long to = m_stack->GetNext();
				int ball = GetGlueBall(m_stack->GetNext());
				m_nextBallState.m_blendOffset = m_ballz->GetRawOffset(from, to, ball);
				break;
			}
			case VERB_SET_LAYERED_BASE_FRAME: {
				long frame = m_stack->GetNext();
				long layer = m_stack->GetNext();
				if (layer == -1)
					dprintf("####WARNING:  Ambiguous track number specefied for setLayeredBaseFrame2.  Layer base frame NOT SET!!");
				else if (m_2d68[layer] >= 0)
					m_2d68[layer] = frame;
				else
					dprintf("####WARNING:  Calling verb 'setLayeredBaseFrame2', but you're not in a layer.  IGNORED");
				break;
			}
			case VERB_PLAY_TRANSITION_TO_ACTION: {
				long action = m_stack->GetNext();
				PushStackList();
				PushTransitionToAction(action);
				break;
			}
			case VERB_PLAY_ACTION:
			case VERB_PLAY_ACTION_RECALL:
			case VERB_PLAY_ACTION_STORE: {
				long action = m_stack->GetNext();
				long count = m_stack->GetNext();
				m_stack->SavePosition();
				long following = m_stack->GetNext();
				int before = 0, size = 0;
				if (following != VERB_DONE_TALKING0 && following != VERB_DONE_TALKING1)
					m_stack->RestorePosition();
				else {
					if (following == VERB_DONE_TALKING1)
						before = Next(m_stack);
					m_stack->ForgetPosition();
				}
				if (count > 0) {
					int variant = -1, last = -1;
					PushStackList();
					size = m_stack->GetSize();
					if (element == VERB_PLAY_ACTION_RECALL) {
						if (m_33fc[action] >= 0)
							variant = m_33fc[action];
						else {
							dprintf("***********************************************");
							dprintf("*                                             *");
							dprintf("###WARNING:  Recalling script without storing *");
							dprintf("*                                             *");
							dprintf("***********************************************");
						}
					}
					for (i = 0; i < count; i++)
						last = PushStoredAction(action, variant, false);
					if (element == VERB_PLAY_ACTION_STORE) {
						SetLastScriptIndex(action, last);
						if (GetOtherPetPtr_CanReturnNull())
							GetOtherPetPtr_CanReturnNull()->SetLastScriptIndex(action, last);
					}
				}
				if (following == VERB_DONE_TALKING0) {
					if (!count)
						PushStackList();
					PushScriptElements(VERB_DONE_TALKING0, VERB_END);
				} else if (following == VERB_DONE_TALKING1) {
					m_stack->SavePosition();
					m_stack->SetPosition(size);
					do {
						long next = m_stack->GetNext();
						if (next < VERB(0))
							break;
						m_stack->Skip(theVerbInfo[next - VERB(0)].m_arguments);
					} while (m_stack->GetSize() > m_stack->GetPosition());
					if (m_stack->GetSize() <= m_stack->GetPosition()) {
						dprintf("*****************************************************");
						dprintf("**                                                 **");
						dprintf("**  WARNING:  doneTalking1 IGNORED\t\t\t\t    **");
						dprintf("**  It's been converted into regular doneTalking0  **");
						dprintf("**                                                 **");
						dprintf("*****************************************************");
						m_stack->RestorePosition();
						PushScriptElements(VERB_DONE_TALKING0, VERB_END);
					} else {
						int first = m_stack->GetPosition() + 1;
						m_stack->RestorePosition();
						int at = WalkFramesBackwards(m_stack, before);
						if (at < first) {
							dprintf("###WARNING:  Starting doneTalking1 too many frames prior (over by %d).  LIMITING", first - at);
							at = first;
						}
						m_stack->InsertElement(VERB_DONE_TALKING0, at);
					}
				}
				if (count)
					PushTransitionToNeutralPos(m_3028);
				break;
			}
			case VERB_NULL6:
				m_stack->GetNext();
			case VERB_NULL5:
				m_stack->GetNext();
			case VERB_NULL4:
				m_stack->GetNext();
			case VERB_NULL3:
				m_stack->GetNext();
			case VERB_NULL2:
				m_stack->GetNext();
			case VERB_NULL1:
			case VERB_TAIL_SET_NEUTRAL:
			case VERB_TAIL_SET_RESTORE_NEUTRAL:
			case VERB_TAIL_SET_WAG:
				m_stack->GetNext();
				break;
			case VERB_DEBUG_CODE:
				dprintf("You got a debug code of %ld", m_stack->GetNext());
				break;
			case VERB_ALIGN_SCRIPTS:
				m_2d60 = true;
				break;
			case VERB_GLUE_SCRIPTS:
			case VERB_GLUE_SCRIPTS_BALL:
				if (element == VERB_GLUE_SCRIPTS_BALL)
					glueBall = GetGlueBall(m_stack->GetNext());
				else
					glueBall = GetGlueBall(-1);
				break;
			case VERB_END_BLOCK:
			case VERB_END_BLOCK_ALIGN:
				if (m_2fc0) {
					if (m_2f98[m_2fc0] != FOREVER)
						m_2f98[m_2fc0]--;
					if (m_2f98[m_2fc0] > 0) {
						m_stack->SetPosition(m_2fc4[m_2fc0]);
						if (element == VERB_END_BLOCK_ALIGN)
							glueBall = GetGlueBall(-1);
					} else
						m_2fc0--;
				}
				break;
			case VERB_SET_FUDGER_TARGET: {
				long type = m_stack->GetNext();
				long value = m_stack->GetNext();
				UpdateRequestedFudgerList((FudgerType)type);
				for (i = 0; i < 59; i++)
					if (m_requestedFudgers[i])
						m_requestedFudgers[i]->SetAimTarget(value);
				break;
			}
			case VERB_SET_FUDGER_NOW: {
				long type = m_stack->GetNext();
				long value = m_stack->GetNext();
				UpdateRequestedFudgerList((FudgerType)type);
				for (i = 0; i < 59; i++)
					if (m_requestedFudgers[i])
						m_requestedFudgers[i]->SetFudgerNow(value);
				break;
			}
			case VERB_SET_FUDGER_DRIFT: {
				long type = m_stack->GetNext();
				long value = m_stack->GetNext();
				UpdateRequestedFudgerList((FudgerType)type);
				for (i = 0; i < 59; i++)
					if (m_requestedFudgers[i])
						m_requestedFudgers[i]->SetDriftTarget(value);
				break;
			}
			case VERB_SET_FUDGER_RATE: {
				long type = m_stack->GetNext();
				long value = m_stack->GetNext();
				UpdateRequestedFudgerList((FudgerType)type);
				for (i = 0; i < 59; i++)
					if (m_requestedFudgers[i])
						m_requestedFudgers[i]->SetAimRate(value);
				break;
			}
			case VERB_STOP_FUDGING:
				UpdateRequestedFudgerList((FudgerType)m_stack->GetNext());
				for (i = 0; i < 59; i++)
					if (m_requestedFudgers[i])
						m_requestedFudgers[i]->m_state = 0;
				break;
			case VERB_RESET_FUDGER:
				UpdateRequestedFudgerList((FudgerType)m_stack->GetNext());
				for (i = 0; i < 59; i++)
					if (m_requestedFudgers[i])
						m_requestedFudgers[i]->Reset();
				break;
			case VERB_SUSPEND_FUDGING:
				UpdateRequestedFudgerList((FudgerType)m_stack->GetNext());
				for (i = 0; i < 59; i++)
					if (m_requestedFudgers[i])
						m_requestedFudgers[i]->Suspend();
				break;
			case VERB_RESUME_FUDGING:
				UpdateRequestedFudgerList((FudgerType)m_stack->GetNext());
				for (i = 0; i < 59; i++)
					if (m_requestedFudgers[i])
						m_requestedFudgers[i]->Resume();
				break;
			case VERB_DISABLE_FUDGE_AIM:
				UpdateRequestedFudgerList((FudgerType)m_stack->GetNext());
				for (i = 0; i < 59; i++)
					if (m_requestedFudgers[i])
						m_requestedFudgers[i]->m_isAimOff = true;
				break;
			case VERB_ENABLE_FUDGE_AIM:
				UpdateRequestedFudgerList((FudgerType)m_stack->GetNext());
				for (i = 0; i < 59; i++)
					if (m_requestedFudgers[i])
						m_requestedFudgers[i]->m_isAimOff = false;
				break;
			case VERB_SET_FUDGE_AIM_DEFAULTS: {
				UpdateRequestedFudgerList((FudgerType)m_stack->GetNext());
				long target = m_stack->GetNext();
				long rate = m_stack->GetNext();
				long speed = m_stack->GetNext();
				long damping = m_stack->GetNext();
				for (i = 0; i < 59; i++)
					if (m_requestedFudgers[i])
						m_requestedFudgers[i]->SetDefaultAimRate(target, rate, speed, damping);
				break;
			}
			case VERB_ENABLE_SWING:
				SwingOn(m_3358, (ScriptSprite *)GetSpritePtrFromGenericType((EScriptSpriteToken)m_stack->GetNext()));
				if (m_2d3a)
					m_2d3c = GetHeight(GetDrawRect()) / 2;
				break;
			case VERB_DISABLE_SWING:
				SwingOn(m_3358, 0);
				break;
			case VERB_THROW_ME:
				throwIt = true;
				m_fudgers[2].m_state = 0;
				m_fudgers[1].m_state = 0;
				break;
			case VERB_LOOK_AT_LOCATION: {
				ResetHeadEyes();
				p.x = m_stack->GetNext();
				p.y = m_stack->GetNext();
				SetHeadTarget(&p, 0);
				LookAt(m_3378, 0);
				break;
			}
			case VERB_LOOK_AT_LOCATION_EYES: {
				ResetEyes();
				p.x = m_stack->GetNext();
				p.y = m_stack->GetNext();
				SetEyesTarget(&p);
				LookAt(m_3378, 0);
				break;
			}
			case VERB_LOOK_AT_RANDOM_PT: {
				ResetHeadEyes();
				p.x = Random();
				p.x = p.x % (g_ShlGlobals->m_screen.right - g_ShlGlobals->m_screen.left) + g_ShlGlobals->m_screen.left;
				p.y = Random();
				p.y = p.y % (g_ShlGlobals->m_screen.bottom - g_ShlGlobals->m_screen.top) + g_ShlGlobals->m_screen.top;
				m_3378 = 0;
				SetHeadTarget(&p, 0);
				break;
			}
			case VERB_LOOK_AT_RANDOM_PT_EYES: {
				ResetEyes();
				p.x = Random();
				p.x = p.x % (g_ShlGlobals->m_screen.right - g_ShlGlobals->m_screen.left) + g_ShlGlobals->m_screen.left;
				p.y = Random();
				p.y = p.y % (g_ShlGlobals->m_screen.bottom - g_ShlGlobals->m_screen.top) + g_ShlGlobals->m_screen.top;
				m_3378 = 0;
				SetEyesTarget(&p);
				break;
			}
			case VERB_LOOK_AT_USER:
				lookAtUser = true;
				ResetHeadEyes();
				m_fudgers[3].SetAimTarget(-m_nextBallState.m_rotation.m_angle);
				m_fudgers[4].SetAimTarget(0);
				m_3378 = 0;
				m_nextBallState.m_0088 = 2;
				m_nextBallState.m_eyeGrow = 0;
				break;
			case VERB_LOOK_FOWARD:
				ResetHeadEyes();
				SetHeadTarget(0, 0);
				m_3378 = 0;
				break;
			case VERB_LOOK_FOWARD_EYES:
				ResetEyes();
				SetEyesTarget(0);
				m_3378 = 0;
				break;
			case VERB_LOOK_AT_SPRITE:
			case VERB_LOOK_AT_SPRITE_EYES:
				ResetHeadEyes();
				m_3378 = GetSpritePtrFromGenericType((EScriptSpriteToken)m_stack->GetNext());
				if (!m_3378)
					m_3378 = GetSpritePtrFromGenericType((EScriptSpriteToken)1);
				m_3034 = element == VERB_LOOK_AT_SPRITE_EYES;
				break;
			case VERB_SET_HEAD_TRACK_ACUTENESS:
				m_303c = m_stack->GetNext();
				if (m_303c <= 0)
					m_303c = m_3040;
				break;
			case VERB_SET_HEAD_TRACK_MODE:
				m_3044 = m_stack->GetNext();
				break;
			case VERB_SET_REVERSE_HEAD_TRACK:
				m_3048 = m_stack->GetNext() != 0;
				break;
			case VERB_TARGET_SPRITE: {
				long token = m_stack->GetNext();
				if (!token) {
					m_target = 0;
					m_stack->GetNext();
					m_stack->GetNext();
					m_stack->GetNext();
				} else {
					m_target = GetSpritePtrFromGenericType((EScriptSpriteToken)token);
					m_305c = m_stack->GetNext();
					m_3060 = m_stack->GetNext();
					m_3064 = m_stack->GetNext();
				}
				break;
			}
			case VERB_ALIGN_BALL_TO_PT_SETUP:
				m_2dc8 = m_stack->GetNext();
				m_2dcc = m_stack->GetNext();
				m_2dd0 = m_stack->GetNext();
				align = false;
				m_2dc5 = true;
				break;
			case VERB_ALIGN_BALL_TO_PT_GO:
				if (m_2dc5) {
					align = true;
					m_2dc5 = false;
				}
				break;
			case VERB_ALIGN_FUDGE_BALL_TO_PT_SETUP: {
				m_2dc8 = -12;
				m_2dc5 = true;
				long type = m_stack->GetNext();
				long value = m_stack->GetNext();
				UpdateRequestedFudgerList((FudgerType)type);
				for (i = 0; i < 59; i++)
					if (m_requestedFudgers[i])
						m_requestedFudgers[i]->SetupAlign(value);
				break;
			}
			case VERB_SET_ROTATION_PIVOT_BALL:
				m_304c = m_stack->GetNext();
				break;
			case VERB_CUE_CODE:
				m_3068 |= 1 << m_stack->GetNext();
				break;
			case VERB_SUSPEND_LAYER_ROTATION: {
				long layer = m_stack->GetNext();
				if (layer != -1)
					m_2db8[layer] = true;
				else {
					for (i = 0; i < m_2d54; i++)
						m_2db8[i] = true;
				}
				break;
			}
			case VERB_RESUME_LAYER_ROTATION: {
				long layer = m_stack->GetNext();
				if (layer != -1)
					m_2db8[layer] = false;
				else {
					for (i = 0; i < m_2d54; i++)
						m_2db8[i] = false;
				}
				break;
			}
			case VERB_BLEND_TO_FRAME: {
				long frame = m_stack->GetNext();
				long blendFrame = m_stack->GetNext();
				long weight = m_stack->GetNext();
				m_nextBallState.m_frame = frame;
				m_nextBallState.m_blendFrame = blendFrame;
				m_nextBallState.m_blendWeight = weight;
				goto shown;
			}
			default:
				if (!HandleSoundVerb(element, m_stack))
					dprintf("verb %d not recognized", element);
				break;
			}
		} else {
			if (!m_2d60) {
				m_nextBallState.m_frame = element;
				break;
			}
			m_2d60 = false;
			m_ballz->MoveFrameRect(&rect, &m_nextBallState, &m_ballState);
			m_nextBallState.m_frame = element;
			int turn = m_ballz->CheckAlignment(element, m_ballState.m_frame);
			if (turn > 6 || turn < -6) {
				TurnAngle(m_nextBallState.m_rotation.m_angle, turn);
				if (lookAtUser)
					m_fudgers[3].SetAimTarget(-m_nextBallState.m_rotation.m_angle);
			}
			m_ballz->MoveFrameRectBall(&rect, &m_nextBallState, &m_ballState, GetGlueBall(-1));
			AdvanceToNextBallState(false);
		}
	}
shown:
	m_2f94++;
	m_nextBallState.m_stackedBall = m_304c;
	if (m_stack->GetSize() <= m_stack->GetPosition()) {
		result = 1;
		m_3028 = m_neutral;
	}
	if (m_target) {
		XTPoint<int> p = m_target->GetDrawPoint();
		SetTargetLocation(&p);
		MakeFocusRectBall(&focus, m_ballz->m_owner->m_linez->m_keyBalls[0], m_305c, m_3060, m_3064);
		p = m_target->GetDrawPoint();
		if (focus.Contains(p))
			result |= 2;
	}
	if (m_2f90) {
		m_nextBallState.m_blendFrame = m_2f8c;
		m_nextBallState.m_blendWeight = m_2f90;
	}
	if (m_2df4 && m_2df4 == m_2df0) {
		glueBall = GetGlueBall(m_2f88);
		m_2df4++;
		m_nextBallState.m_blendFrame = NO_FRAME;
		m_nextBallState.m_blendWeight = 0;
	}
	if (m_2df4 < m_2df0) {
		int next = m_2df4++;
		m_nextBallState.m_blendFrame = m_2df8[next];
		if (m_2df4 == 1) {
			m_nextBallState.m_blendOffset = m_ballz->GetRawOffset(m_nextBallState.m_frame, m_nextBallState.m_blendFrame,
				GetGlueBall(m_2f88));
			m_2df0 = Min(m_2df0, GetNumFramesRemainingInCurAction());
		}
		m_nextBallState.m_blendWeight = m_2df4 * 100 / (m_2df0 + 1);
	}
	if (m_3378) {
		XTPoint<int> p = m_3378->GetDrawPoint();
		if (m_3034)
			SetEyesTarget(&p);
		else {
			int side = 0;
			if (GetIsBehind(*m_3378))
				side = 1;
			if (GetIsBefore(*m_3378))
				side = -1;
			SetHeadTarget(&p, side);
		}
	}
	if (m_3358)
		UpdateSwing();
	for (i = 0; i < m_2d54; i++) {
		if (m_2d68[i] < 0)
			continue;
		if (m_layers[i]->GetSize() <= m_layers[i]->GetPosition()) {
			if (--m_2d90[i] > 0) {
				if (m_2d90[i] == FOREVER - 1)
					m_2d90[i] = FOREVER;
				PushLayeredAction(m_2d7c[i], -1, m_2d90[i], i, NO_FRAME);
			} else {
				m_2d7c[i] = m_2d68[i] = m_nextBallState.m_diffFrom[i] = m_nextBallState.m_diffTo[i] = NO_FRAME;
				m_2db8[i] = false;
			}
			continue;
		}
		do {
			long verb = m_layers[i]->GetNext();
			if (verb >= VERB(0)) {
				switch (verb) {
				case VERB_CUE_CODE:
					m_306c |= 1 << m_layers[i]->GetNext();
					break;
				case VERB_START_BLOCK_CALLBACK: {
					long type = m_layers[i]->GetNext();
					long argument = m_layers[i]->GetNext();
					m_2da4[i] = HandleCallbacks((CallbackType)type, argument);
					if (!m_2da4[i])
						SkipToEndOfLoop(m_layers[i]);
					break;
				}
				case VERB_START_BLOCK_ELSE:
					if (m_2da4[i])
						SkipToEndOfLoop(m_layers[i]);
					break;
				case VERB_SET_LAYERED_BASE_FRAME: {
					long frame = m_layers[i]->GetNext();
					long layer = Next(m_layers[i]);
					if (layer == -1)
						layer = i;
					if (frame == NO_FRAME) {
						m_layers[layer]->SavePosition();
						int left = m_layers[layer]->GetSize() - m_layers[layer]->GetPosition();
						while (left) {
							if (m_layers[layer]->GetSize() > m_layers[layer]->GetPosition()) {
								frame = Next(m_layers[layer]);
								if (frame < VERB(0))
									break;
								int index = frame - VERB(0);
								m_layers[layer]->Skip(theVerbInfo[index].m_arguments);
								left -= theVerbInfo[index].m_arguments + 1;
							} else
								left = 0;
						}
						m_layers[layer]->RestorePosition();
						if (!left)
							frame = 0;
					}
					m_2d68[layer] = frame;
					break;
				}
				case VERB_RESUME_LAYER_ROTATION:
				case VERB_SUSPEND_LAYER_ROTATION: {
					long layer = m_stack->GetNext();
					if (layer == -1)
						layer = i;
					m_2db8[layer] = verb == VERB_SUSPEND_LAYER_ROTATION;
					break;
				}
				default:
					if (!HandleSoundVerb(verb, m_layers[i]))
						m_layers[i]->Skip(theVerbInfo[verb - VERB(0)].m_arguments);
					break;
				}
			} else {
				m_nextBallState.m_diffFrom[i] = m_2d68[i];
				m_nextBallState.m_diffTo[i] = verb;
				goto nextLayer;
			}
		} while (m_layers[i]->GetSize() > m_layers[i]->GetPosition());
		if (--m_2d90[i] > 0) {
			if (m_2d90[i] == FOREVER - 1)
				m_2d90[i] = FOREVER;
			PushLayeredAction(m_2d7c[i], -1, m_2d90[i], i, NO_FRAME);
		} else
			m_2d7c[i] = m_2d68[i] = m_nextBallState.m_diffFrom[i] = m_nextBallState.m_diffTo[i] = NO_FRAME;
nextLayer:	;
	}
	for (i = 0; i < m_2d54; i++)
		m_nextBallState.m_diffUnturned[i] = m_2db8[i];
	UpdateFudgers();
	m_nextBallState.m_0124 = NormalizeAngleFunc(m_nextBallState.m_rotation.m_angle
		- m_ballz->GetAlignment(m_nextBallState.m_frame) + 64);
	if (glueBall >= 0 && glueBall < m_ballz->m_ballCount) {
		int turn = m_ballz->CheckAlignment(m_nextBallState.m_frame, m_ballState.m_frame);
		if (turn > 6 || turn < -6) {
			TurnAngle(m_nextBallState.m_rotation.m_angle, turn);
			if (lookAtUser)
				m_fudgers[3].SetAimTarget(-m_nextBallState.m_rotation.m_angle);
		}
		m_ballz->MoveFrameRectBall(&rect, &m_nextBallState, &m_ballState, glueBall);
	} else
		m_ballz->MoveFrameRect(&rect, &m_nextBallState, &m_ballState);
	if (m_2dc4)
		ProcessAlignRequest(&rect);
	rect.Offset(m_fudgers[12].Update(0), m_fudgers[13].Update(0));
	m_01d0 = GetDrawPoint();
	if (!m_32ec) {
		DoLocationClipping(&rect);
		CheckForFootstepCues(m_3068);
	}
	SetDrawRect(rect);
	if (result & 1)
		PushScriptElements(VERB_ALIGN_SCRIPTS, VERB_END);
	if (align)
		InitializeAlignRequest(&rect);
	if (throwIt)
		InitializeThrowRequest(&rect);
	return result;
}

bool ScriptSprite::HandleSoundVerb(int verb, Stack *stack)
{
	static int bOverRidePan;
	int sounds[10], count = 0, sound;
	memset(sounds, 0, sizeof(sounds));
	switch (verb) {
	case VERB_SOUND_EMPTY_QUEUE:
		XSoundEmptyQueue();
		return true;
	case VERB_SOUND_SET_PAN:
		m_effects.m_pan = stack->GetNext();
		bOverRidePan = 1;
		return true;
	case VERB_SOUND_SET_DEFLT_VOC_PITCH:
	case VERB_SOUND_SET_PITCH:
		m_effects.m_pitch = stack->GetNext();
		return true;
	case VERB_SOUND_SET_VOLUME:
		m_effects.m_volume = stack->GetNext();
		return true;
	case VERB_SOUND_LOOP:
		m_effects.m_loop = stack->GetNext() != 0;
		return true;
	case VERB_SOUND_PLAY5:
	case VERB_SOUND_QUEUE5:
		if ((sound = stack->GetNext()) >= 0)
			sounds[count++] = sound;
	case VERB_SOUND_PLAY4:
	case VERB_SOUND_QUEUE4:
		if ((sound = stack->GetNext()) >= 0)
			sounds[count++] = sound;
	case VERB_SOUND_PLAY3:
	case VERB_SOUND_QUEUE3:
		if ((sound = stack->GetNext()) >= 0)
			sounds[count++] = sound;
	case VERB_SOUND_PLAY2:
	case VERB_SOUND_QUEUE2:
		if ((sound = stack->GetNext()) >= 0)
			sounds[count++] = sound;
	case VERB_SOUND_PLAY1:
	case VERB_SOUND_QUEUE1:
		if ((sound = stack->GetNext()) >= 0)
			sounds[count++] = sound;
		if (count && !m_32ec) {
			if (verb >= VERB_SOUND_PLAY1 && verb <= VERB_SOUND_PLAY5) {
				XSoundPlay(sounds[Rand(count)], m_effects, 0);
				bOverRidePan = 0;
			} else
				XSoundQueue(sounds[Rand(count)], m_effects);
		}
		return true;
	case VERB_SOUND_STOP:
		return true;
	}
	return false;
}

void ScriptSprite::GetFirstAndLastFrames(int *first, int *last) const
{
	if (first)
		*first = NO_FRAME;
	m_stack->SavePosition();
	do {
		long element = m_stack->GetNext();
		if (element == VERB_ACTION_DONE)
			break;
		if (element < VERB(0)) {
			if (first && *first < 0)
				*first = element;
			if (last)
				*last = element;
		} else
			m_stack->Skip(theVerbInfo[element - VERB(0)].m_arguments);
	} while (m_stack->GetSize() > m_stack->GetPosition());
	m_stack->RestorePosition();
}

void ScriptSprite::UpdateFudgers()
{
	m_nextBallState.m_rotation.m_angle = m_fudgers[0].Update(m_nextBallState.m_rotation.m_angle);
	m_nextBallState.m_rotation.m_roll = m_fudgers[1].Update(m_nextBallState.m_rotation.m_roll);
	m_nextBallState.m_rotation.m_tilt = m_fudgers[2].Update(m_nextBallState.m_rotation.m_tilt);
	// the two sizes go back to the default of the breed by way of their fudgers
	{
		Fudger &fudger = m_fudgers[17];
		const Linez &linez = *m_ballz->m_owner->m_linez;
		m_nextBallState.m_ballScale = fudger.Update(m_nextBallState.m_ballScale - linez.m_defaultScale2) + linez.m_defaultScale2;
	}
	{
		Fudger &fudger = m_fudgers[18];
		const Linez &linez = *m_ballz->m_owner->m_linez;
		m_nextBallState.m_petScale = fudger.Update(m_nextBallState.m_petScale - linez.m_defaultScale1) + linez.m_defaultScale1;
	}
	if (m_2d5c == 2) {
		m_nextBallState.m_preRotation.m_angle = m_fudgers[39].Update(m_nextBallState.m_preRotation.m_angle);
		m_nextBallState.m_preRotation.m_roll = m_fudgers[40].Update(m_nextBallState.m_preRotation.m_roll);
		m_nextBallState.m_preRotation.m_tilt = m_fudgers[41].Update(m_nextBallState.m_preRotation.m_tilt);
	}
	if (m_2d5c == 0 || m_2d5c == 2) {
		m_nextBallState.m_scaleX = m_fudgers[14].Update(m_nextBallState.m_scaleX);
		m_nextBallState.m_scaleY = m_fudgers[15].Update(m_nextBallState.m_scaleY);
		m_nextBallState.m_scaleZ = m_fudgers[16].Update(m_nextBallState.m_scaleZ);
	}
	if (m_2d5c == 0) {
		m_nextBallState.m_head.m_rotation = m_fudgers[3].Update(m_nextBallState.m_head.m_rotation);
		m_nextBallState.m_head.m_tilt = m_fudgers[4].Update(m_nextBallState.m_head.m_tilt);
		m_nextBallState.m_head.m_cock = m_fudgers[5].Update(m_nextBallState.m_head.m_cock);
		m_nextBallState.m_eyelidTiltLeft = m_fudgers[9].Update(m_nextBallState.m_eyelidTiltLeft);
		m_nextBallState.m_eyelidTiltRight = m_fudgers[8].Update(m_nextBallState.m_eyelidTiltRight);
		m_nextBallState.m_eyelidLeft = m_fudgers[7].Update(m_nextBallState.m_eyelidLeft);
		m_nextBallState.m_eyelidRight = m_fudgers[6].Update(m_nextBallState.m_eyelidRight);
		m_nextBallState.m_eyeTargetX = m_fudgers[10].Update(m_nextBallState.m_eyeTargetX);
		m_nextBallState.m_eyeTargetY = m_fudgers[11].Update(m_nextBallState.m_eyeTargetY);
		m_nextBallState.m_mods.m_frontLegs = m_fudgers[31].Update(m_nextBallState.m_mods.m_frontLegs);
		m_fudgers[58].Update(m_fudgers[58].m_value);
		m_nextBallState.m_eyeSizeRight = m_fudgers[19].Update(m_nextBallState.m_eyeSizeRight);
		m_nextBallState.m_eyeSizeLeft = m_fudgers[20].Update(m_nextBallState.m_eyeSizeLeft);
		for (int i = 43; i < 58; i++) {
			int size = m_ballz->m_morph[i - 42];
			if (size != m_fudgers[i].m_target && size != -1) {
				size = m_fudgers[i].Update(size);
				m_ballz->MorphAddedBallz(i - 42, size, false);
			}
		}
	}
}

void ScriptSprite::DoLocationClipping(XTRect<int, long> *rect)
{
	if (GetIsAlpo() && GetHostArea(*(AlpoSprite *)this)) {
		if (GetIsChrz() && GetShouldIDoHorizon() && rect->top < g_Oberon.m_0004->GetHorizonAt(rect->GetCenter())) {
			int lift = 0;
			XTPoint<int> p;
			bool all = GetMustIDoHorizon() || rect->right - g_ShlGlobals->m_screen.left < 5
				|| g_ShlGlobals->m_screen.right - rect->left < 5;
			if (!GetIfPawIsInAir((EBFF)8) || all) {
				p = GetUBallPoint((UBall)6);
				lift = Max(lift, g_Oberon.m_0004->GetHorizonAt(p) - p.y);
			}
			if (!GetIfPawIsInAir((EBFF)16) || all) {
				p = GetUBallPoint((UBall)7);
				lift = Max(lift, g_Oberon.m_0004->GetHorizonAt(p) - p.y);
			}
			if (!GetIfPawIsInAir((EBFF)32) || all) {
				p = GetUBallPoint((UBall)8);
				lift = Max(lift, g_Oberon.m_0004->GetHorizonAt(p) - p.y);
			}
			if (!GetIfPawIsInAir((EBFF)64) || all) {
				p = GetUBallPoint((UBall)9);
				lift = Max(lift, g_Oberon.m_0004->GetHorizonAt(p) - p.y);
			}
			if (lift > 0)
				rect->Offset(0, lift);
		}
		if (rect->right < g_ShlGlobals->m_screen.left)
			rect->Offset(g_ShlGlobals->m_screen.left - rect->right, 0);
		if (rect->bottom < g_ShlGlobals->m_screen.top)
			rect->Offset(0, g_ShlGlobals->m_screen.top - rect->bottom);
		if (rect->left > g_ShlGlobals->m_screen.right)
			rect->Offset(g_ShlGlobals->m_screen.right - rect->left, 0);
		if (rect->top > g_ShlGlobals->m_screen.bottom)
			rect->Offset(0, g_ShlGlobals->m_screen.bottom - rect->top);
	}
}

bool ScriptSprite::GetIfPawIsInAir(EBFF paw)
{
	return GetFrameFlags(m_ballz, m_nextBallState.m_frame) & paw ? true : false;
}

void ScriptSprite::CheckForFootstepCues(unsigned long)
{
	bool quiet = !GetShouldIDoFootprints();
	if (IsCued((CueType)19) || IsCued((CueType)23)) {
		XTPoint<int> p = GetUBallPoint((UBall)6);
		g_Oberon.m_0004->PlayFootstep(p, GetIsDogz(), (EFoot)(IsCued((CueType)19) ? 0 : 1), quiet);
	}
	if (IsCued((CueType)20) || IsCued((CueType)24)) {
		XTPoint<int> p = GetUBallPoint((UBall)7);
		g_Oberon.m_0004->PlayFootstep(p, GetIsDogz(), (EFoot)(IsCued((CueType)20) ? 0 : 1), quiet);
	}
	if (IsCued((CueType)21) || IsCued((CueType)25)) {
		XTPoint<int> p = GetUBallPoint((UBall)8);
		g_Oberon.m_0004->PlayFootstep(p, GetIsDogz(), (EFoot)(IsCued((CueType)21) ? 0 : 1), quiet);
	}
	if (IsCued((CueType)22) || IsCued((CueType)26)) {
		XTPoint<int> p = GetUBallPoint((UBall)9);
		g_Oberon.m_0004->PlayFootstep(p, GetIsDogz(), (EFoot)(IsCued((CueType)22) ? 0 : 1), quiet);
	}
	if (IsCued((CueType)27)) {
		XTPoint<int> p;
		p.x = GetDrawPoint().x;
		p.y = GetDrawRect().bottom;
		g_Oberon.m_0004->PlayFootstep(p, GetIsDogz(), (EFoot)2, quiet);
	}
}
