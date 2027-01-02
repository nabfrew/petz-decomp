// A sprite moved by a script: ScriptSprite. A script is a row of numbers, frames and commands mixed; the commands
// are 0x40000000 and up.
#include "PetzCommon.h"
#include "ScriptSprite.h"
#include "Stack.h"
#include "XLinez.h"
#include "ShlGlobals.h"
#include "ScriptVerbs.h"

#define NO_FRAME -1
#define RANDOM_NUMBERS 150

// At the start and the end of each file of scripts.
#define SCRIPT_MARK "PFM_[V2.001] (c) 1997 PF. Magic, Inc. Lets not talk about me."

// The next pose: those of downloaded files begin with 20000.
inline void Next(int &i, int size)
{
	if (++i == size)
		i = 20000;
}
#define NEXT_NEUTRAL(i) Next(i, size)

VerbInfo theVerbInfo[100] = {
	{ 0, "", "startPos" },	// 0x00
	{ 0, "", "actionDone0" },
	{ 1, "a", "actionStart1" },
	{ 0, "", "alignScripts0" },
	{ 3, "b##", "alignBallToPtSetup3" },
	{ 0, "", "alignBallToPtGo0" },
	{ 0, "", "alignBallToPtStop0" },
	{ 2, "f#", "alignFudgeBallToPtSetup2" },
	{ 3, "ss#", "blendToFrame3" },
	{ 1, "c", "cueCode1" },
	{ 1, "#", "debugCode1" },	// 0x0a
	{ 1, "f", "disableFudgeAim1" },
	{ 0, "", "disableSwing0" },
	{ 0, "", "doneTalking0" },
	{ 1, "#", "doneTalking1" },
	{ 1, "f", "enableFudgeAim1" },
	{ 1, "o", "enableSwing1" },
	{ 0, "", "endBlock0" },
	{ 0, "", "endBlockAlign0" },
	{ 0, "", "glueScripts0" },
	{ 1, "b", "glueScriptsBall1" },	// 0x14
	{ 0, "", "interruptionsDisable0" },
	{ 0, "", "interruptionsEnable0" },
	{ 2, "##", "lookAtLocation2" },
	{ 2, "##", "lookAtLocationEyes2" },
	{ 0, "", "lookAtRandomPt0" },
	{ 0, "", "lookAtRandomPtEyes0" },
	{ 1, "o", "lookAtSprite1" },
	{ 1, "o", "lookAtSpriteEyes1" },
	{ 0, "", "lookAtUser0" },
	{ 0, "", "lookFoward0" },	// 0x1e
	{ 0, "", "lookFowardEyes0" },
	{ 0, "", "null0" },
	{ 1, "#", "null1" },
	{ 2, "##", "null2" },
	{ 3, "###", "null3" },
	{ 4, "####", "null4" },
	{ 5, "#####", "null5" },
	{ 6, "######", "null6" },
	{ 2, "a#", "playAction2" },
	{ 2, "a#", "playActionRecall2" },	// 0x28
	{ 2, "a#", "playActionStore2" },
	{ 3, "a##", "playLayeredAction3" },
	{ 4, "a##s", "playLayeredAction4" },
	{ 5, "laa##", "playLayeredActionCallback5" },
	{ 6, "laa###", "playLayeredActionCallback6" },
	{ 1, "a", "playTransitionToAction1" },
	{ 2, "##", "rand2" },
	{ 1, "f", "resetFudger1" },
	{ 1, "f", "resumeFudging1" },
	{ 1, "#", "resumeLayerRotation1" },	// 0x32
	{ 2, "ss", "sequence2" },
	{ 1, "s", "sequenceToEnd1" },
	{ 1, "s", "sequenceToStart1" },
	{ 3, "ssb", "setBlendOffset3" },
	{ 5, "f#####", "setFudgeAimDefaults5" },
	{ 2, "f#", "setFudgerDrift2" },
	{ 2, "f#", "setFudgerRate2" },
	{ 2, "f#", "setFudgerTarget2" },
	{ 2, "f#", "setFudgerNow2" },
	{ 1, "#", "setHeadTrackAcuteness1" },	// 0x3c
	{ 1, "#", "setHeadTrackMode1" },
	{ 2, "s#", "setLayeredBaseFrame2" },
	{ 1, "#", "setMotionScale1" },
	{ 2, "s#", "setMotionScale2" },
	{ 1, "#", "setReverseHeadTrack1" },
	{ 1, "b", "setRotationPivotBall1" },
	{ 0, "", "soundEmptyQueue0" },
	{ 1, "#", "soundLoop1" },
	{ 1, "#", "soundSetPan1" },
	{ 1, "d", "soundPlay1" },	// 0x46
	{ 2, "dd", "soundPlay2" },
	{ 3, "ddd", "soundPlay3" },
	{ 4, "dddd", "soundPlay4" },
	{ 5, "ddddd", "soundPlay5" },
	{ 1, "d", "soundQueue1" },
	{ 2, "dd", "soundQueue2" },
	{ 3, "ddd", "soundQueue3" },
	{ 4, "dddd", "soundQueue4" },
	{ 5, "ddddd", "soundQueue5" },
	{ 1, "#", "soundSetDefltVocPitch1" },	// 0x50
	{ 1, "#", "soundSetPitch1" },
	{ 1, "#", "soundSetVolume1" },
	{ 0, "", "soundStop0" },
	{ 0, "", "startListening0" },
	{ 1, "#", "startBlockLoop1" },
	{ 2, "l#", "startBlockCallback2" },
	{ 1, "#", "startBlockChance1" },
	{ 0, "", "startBlockDialogSynch0" },
	{ 0, "", "startBlockElse0" },
	{ 0, "", "startBlockListen0" },	// 0x5a
	{ 1, "f", "stopFudging1" },
	{ 1, "f", "suspendFudging1" },
	{ 1, "#", "suspendLayerRotation1" },
	{ 1, "#", "tailSetNeutral1" },
	{ 1, "s", "tailSetRestoreNeutral1" },
	{ 1, "#", "tailSetWag1" },
	{ 4, "o###", "targetSprite4" },
	{ 0, "", "throwMe0" },
	{ 0, "", "endPos" },
};

char *theCueName[31] = {	// index: CueType
	"introDone", "introNotDone", "grabObject", "releaseObject", "lookAtInterest", "lookAtInteractor",
	"useObject", "swatObject", "gnawObject", "scratchObject", "digHole", "fillHole", "trip", "snoreActive",
	"snoreIn", "snoreOut", "snoreDream", "ateFood", "scare", "stepHandL", "stepHandR", "stepFootL",
	"stepFootR", "stompHandL", "stompHandR", "stompFootL", "stompFootR", "land", "scuffle", "showLinez",
	"hideLinez",
};

char *theSpriteName[7] = {	// index: EScriptSpriteToken
	"NONE", "cursor", "shelf", "otherPet", "focusSprite1", "focusSprite2", "focusSprite3",
};

char *theCallbackName[3] = {	// index: CallbackType
	"percentChance", "ifSoundAdult", "isAdoptionKit",
};

char *theFudgeName[73] = {	// index: FudgerType
	"rotation", "roll", "tilt", "headRotation", "headTilt", "headCock", "rEyelidHeight", "lEyelidHeight",
	"rEyelidTilt", "lEyelidTilt", "eyeTargetX", "eyeTargetY", "XTrans", "YTrans", "scaleX", "scaleY",
	"scaleZ", "ballScale", "masterScale", "rEyeSizeXXX", "lEyeSizeXXX", "rArmSizeXXX", "lArmSizeXXX",
	"rLegSizeXXX", "lLegSizeXXX", "rHandSizeXXX", "lHandSizeXXX", "rFootSizeXXX", "lFootSizeXXX",
	"headSizeXXX", "bodyExtend", "frontLegExtend", "hindLegExtend", "faceExtend", "headEnlarge",
	"headEnlargeBalance", "earExtend", "footEnlarge", "footEnlargeBalance", "preRotation", "preRoll",
	"preTilt", "addBallz0", "addBallzFlower1", "addBallzHeart2", "addBallzQuestion3",
	"addBallzExclamation4", "addBallzLightBulbOff5", "addBallzStickMan6", "addBallzCrossbones7",
	"addBallzLightning8", "addBallzBrokenHeart9", "addBallzSnowOne10", "addBallzSnowTwo11",
	"addBallzSnowThree12", "addBallzLightBulbOn13", "addBallzTears14", "addBallzOddLove15", "morph",
	"bothEyelidHeights", "bothEyelidTilts", "bothEyeSizes", "bothArmSizes", "bothLegSizes",
	"rightLimbSizes", "leftLimbSizes", "allLimbSizes", "bothHandSizes", "bothFeetSizes", "rightDigitSizes",
	"leftDigitSizes", "allDigitSizes", "allFudgers",
};
ScriptSprite::ScriptSprite()
{
	int i;
	m_3048 = false;
	for (i = 0; i < 6; i++)
		m_stacks[i] = 0;
	m_3354 = sizeof(ScriptSprite);
	m_controlled = 0;
	m_3300 = 0;
	m_3310 = -1;
	m_3314 = 0;
	m_3358 = 0;
	m_2d38 = false;
	m_2d39 = false;
	m_2d3a = false;
	m_2d3c = 0x93;
	m_pendulumFriction = c_DefaultPendulumFriction;
	m_2ded = false;
	for (i = 0; i < 5; i++)
		m_layers[i] = 0;
	m_2d64 = 0;
	m_randomMemory = 0;
	m_2dc0 = 0;
	m_ballz = 0;
	m_2fc0 = 0;
	SetTargetSprite(0);
	m_3378 = 0;
	m_neutral = m_3028 = m_3016.m_4 = -12;
	m_339c = 0;
	m_33c4 = 0;
	m_3016.m_8 = -11;
	m_3016.m_0 = 0;
	m_3016.m_c = 0;
	m_3030 = -1;
	for (i = 0; i < 5; i++) {
		m_2d68[i] = -1;
		m_2d90[i] = 0;
		m_2d7c[i] = -1;
	}
	m_heft = 6;
	m_3040 = m_303c = 0x18;
	ResetHeadEyes();
	m_2d60 = false;
	m_3044 = 0;
	InitBallStates();
	for (i = 0; i < 5; i++)
		m_2db8[i] = false;
	m_33fc = 0;
	m_hasRemoveDownloadActionReqest = false;
	m_3388 = true;
	m_338c = 0;
	m_3390.SetNull();
	m_3324 = 0;
	m_3334 = 0;
	m_3344 = 0;
	m_32ec = 0;
	m_2d37 = m_2d36 = m_2d35 = m_2d34 = false;
}

ScriptSprite::~ScriptSprite()
{
	if (!m_134) {
		for (int i = 0; i < 6; i++)
			SafeDelete(m_stacks[i]);
		for (int j = 0; j < 5; j++)
			SafeDelete(m_layers[j]);
		if (m_randomMemory)
			m_randomMemory->XUnlock();
		SafeDelete(m_randomMemory);
		SafeDelete(m_33c4);
		SafeDelete(m_33fc);
		SafeDelete(m_32ec);
	}
}

ScriptSprite *ScriptSprite::Clone(bool light) const
{
	ScriptSprite *clone = new ScriptSprite;
	clone->m_134 = true;
	clone->m_135 = light;
	clone->CloneCopy(*this);
	return clone;
}

void ScriptSprite::RestoreFromClone(const XSprite *clone)
{
	CloneCopy(*(const ScriptSprite *)clone);
}

void ScriptSprite::CloneCopy(const ScriptSprite &other)
{
	int i;
	XSprite::CloneCopy(other);
	memcpy(m_01cc, other.m_01cc, FIELD_OFFSET(ScriptSprite, m_3070) - FIELD_OFFSET(ScriptSprite, m_01cc));
	m_ballz = other.m_ballz;
	m_ballState = other.m_ballState;
	m_nextBallState = other.m_nextBallState;
	m_controlled = other.m_controlled;
	m_3300 = other.m_3300;
	m_3310 = other.m_3310;
	m_3314 = other.m_3314;
	m_3324 = other.m_3324;
	m_3334 = other.m_3334;
	m_3344 = other.m_3344;
	m_3358 = other.m_3358;
	m_target = other.m_target;
	m_3378 = other.m_3378;
	m_stack = other.m_stack;
	for (i = 0; i < 6; i++)
		m_stacks[i] = other.m_stacks[i];
	for (i = 0; i < 5; i++)
		m_layers[i] = other.m_layers[i];
	if (m_134) {
		if (m_135)
			other.m_stack->SavePosition();
		else {
			for (i = 0; i < 6; i++)
				other.m_stacks[i]->SaveState();
			for (i = 0; i < 5; i++)
				other.m_layers[i]->SaveState();
		}
	} else {
		if (m_32ec->m_135)
			m_stack->RestorePosition();
		else {
			for (i = 0; i < 6; i++)
				m_stacks[i]->RestoreState();
			for (i = 0; i < 5; i++)
				m_layers[i]->RestoreState();
		}
	}
}

void ScriptSprite::SaveEnvironment(bool light)
{
	if (!m_32ec)
		m_32ec = Clone(light);
}

void ScriptSprite::RestoreEnvironment()
{
	if (m_32ec) {
		RestoreFromClone(m_32ec);
		SafeDelete(m_32ec);
	}
}

ScriptSprite *ScriptSprite::GetOtherPetPtr_NoNull()
{
	return (ScriptSprite *)GetSpritePtrFromGenericType((EScriptSpriteToken)3);
}

ScriptSprite *ScriptSprite::GetOtherPetPtr_CanReturnNull()
{
	return (ScriptSprite *)GetSpritePtrFromGenericType((EScriptSpriteToken)3);
}

void ScriptSprite::InitScriptSprite(const char *name, const Linez &linez, const char *linezName, long number, ScriptSpriteInitMode mode)
{
	m_ballz = new XBallz(m_libraries);
	m_ballz->InitBallz(name, &linez, linezName);
	m_2d5c = mode;
	switch (mode) {
	case 0:
		m_2d4c = 5000;
		m_2d50 = 6;
		m_2d54 = 5;
		m_2d58 = true;
		break;
	case 1:
		m_2d4c = 5000;
		m_2d50 = 2;
		m_2d54 = 2;
		m_2d58 = true;
		break;
	case 2:
		m_2d4c = 1000;
		m_2d50 = 1;
		m_2d54 = 0;
		m_2d58 = true;
		break;
	}
	InitScriptSprite(name, linez, linezName, number);
}

void ScriptSprite::InitScriptSprite(const char *, const Linez &, const char *, long number)
{
	int i;
	char name[32];
	BallState &state = m_ballState;
	m_2f94 = 0;
	m_3354 = number;
	state.Clear();
	m_nextBallState.Clear();
	m_2d49 = true;
	m_randomMemory = new XMemory(m_libraries);
	m_randomMemory->XAllocate(RANDOM_NUMBERS * sizeof(int), 0);
	m_random = (int *)m_randomMemory->XLock(false, true);
	for (i = 0; i < RANDOM_NUMBERS; i++)
		m_random[i] = rand() >> 2;
	for (i = 0; i < m_2d50; i++) {
		m_stacks[i] = new Stack;
		m_stacks[i]->InitStack(m_2d4c);
	}
	m_2d64 = 0;
	m_stack = m_stacks[m_2d64];
	for (i = 0; i < m_2d54; i++) {
		m_layers[i] = new Stack;
		m_layers[i]->InitStack(m_2d4c);
	}
	m_fudgers[0].InitFudger("rotation", (FudgeMode)1);
	m_fudgers[0].SetDefaultAimRate(1000, 3, 90, 0);
	m_fudgers[0].m_isAimOff = true;
	m_fudgers[1].InitFudger("roll", (FudgeMode)1);
	m_fudgers[1].SetDefaultAimRate(1000, 3, 90, 0);
	m_fudgers[1].m_defaultTarget = 0;
	m_fudgers[2].InitFudger("tilt", (FudgeMode)1);
	m_fudgers[2].SetDefaultAimRate(1000, 3, 90, 0);
	m_fudgers[2].m_defaultTarget = 0;
	m_fudgers[39].InitFudger("PreRotation", (FudgeMode)1);
	m_fudgers[39].SetDefaultAimRate(1000, 3, 90, 0);
	m_fudgers[39].m_defaultTarget = 0;
	m_fudgers[40].InitFudger("PreRoll", (FudgeMode)1);
	m_fudgers[40].SetDefaultAimRate(1000, 3, 90, 0);
	m_fudgers[40].m_defaultTarget = 0;
	m_fudgers[41].InitFudger("PreTilt", (FudgeMode)1);
	m_fudgers[41].SetDefaultAimRate(1000, 3, 90, 0);
	m_fudgers[41].m_defaultTarget = 0;
	m_fudgers[3].InitFudger("head rotation", (FudgeMode)2);
	m_fudgers[3].SetDefaultAimRate(1000, 3, 90, 0);
	m_fudgers[3].m_defaultTarget = 0;
	m_fudgers[4].InitFudger("head tilt", (FudgeMode)1);
	m_fudgers[4].SetDefaultAimRate(1000, 3, 90, 0);
	m_fudgers[4].m_defaultTarget = 0;
	m_fudgers[5].InitFudger("head cock", (FudgeMode)1);
	m_fudgers[5].SetDefaultAimRate(1000, 3, 90, 0);
	m_fudgers[5].m_defaultTarget = 0;
	m_fudgers[6].InitFudger("rEyelid height", (FudgeMode)0);
	m_fudgers[6].SetDefaultAimRate(5000, 3, 90, 0);
	m_fudgers[6].m_defaultTarget = 30;
	m_fudgers[7].InitFudger("lEyelid height", (FudgeMode)0);
	m_fudgers[7].SetDefaultAimRate(5000, 3, 90, 0);
	m_fudgers[7].m_defaultTarget = 30;
	m_fudgers[8].InitFudger("rEyelid tilt", (FudgeMode)0);
	m_fudgers[8].SetDefaultAimRate(1000, 3, 90, 0);
	m_fudgers[8].m_defaultTarget = 0;
	m_fudgers[9].InitFudger("lEyelid tilt", (FudgeMode)0);
	m_fudgers[9].SetDefaultAimRate(1000, 3, 90, 0);
	m_fudgers[9].m_defaultTarget = 0;
	m_fudgers[10].InitFudger("eyeTargetX", (FudgeMode)0);
	m_fudgers[10].SetDefaultAimRate(1000, 1, 90, 0);
	m_fudgers[10].m_defaultTarget = 0;
	m_fudgers[11].InitFudger("eyeTargetY", (FudgeMode)0);
	m_fudgers[11].SetDefaultAimRate(1000, 1, 90, 0);
	m_fudgers[11].m_defaultTarget = 0;
	m_fudgers[9].InitFudger("XTrans", (FudgeMode)0);
	m_fudgers[9].SetDefaultAimRate(4000, 3, 90, 0);
	m_fudgers[9].m_defaultTarget = 0;
	m_fudgers[9].InitFudger("YTrans", (FudgeMode)0);
	m_fudgers[9].SetDefaultAimRate(1000, 3, 90, 0);
	m_fudgers[9].m_defaultTarget = 0;
	m_fudgers[31].InitFudger("Front Leg Extend", (FudgeMode)0);
	m_fudgers[31].SetDefaultAimRate(1000, 3, 90, 0);
	m_fudgers[31].m_defaultTarget = 0;
	m_fudgers[30].InitFudger("Body Extend", (FudgeMode)0);
	m_fudgers[30].SetDefaultAimRate(1000, 3, 90, 0);
	m_fudgers[30].m_defaultTarget = 0;
	m_fudgers[32].InitFudger("hind Leg Extend", (FudgeMode)0);
	m_fudgers[32].SetDefaultAimRate(1000, 3, 90, 0);
	m_fudgers[32].m_defaultTarget = 0;
	m_fudgers[33].InitFudger("Face Extend", (FudgeMode)0);
	m_fudgers[33].SetDefaultAimRate(1000, 3, 90, 0);
	m_fudgers[33].m_defaultTarget = 0;
	m_fudgers[34].InitFudger("Head Enlarge", (FudgeMode)0);
	m_fudgers[34].SetDefaultAimRate(1000, 3, 90, 0);
	m_fudgers[34].m_defaultTarget = 0;
	m_fudgers[35].InitFudger("Head Enlarge Balance", (FudgeMode)0);
	m_fudgers[35].SetDefaultAimRate(1000, 3, 90, 0);
	m_fudgers[35].m_defaultTarget = 0;
	m_fudgers[36].InitFudger("Ear Extend", (FudgeMode)0);
	m_fudgers[36].SetDefaultAimRate(1000, 3, 90, 0);
	m_fudgers[36].m_defaultTarget = 0;
	m_fudgers[37].InitFudger("Foot Enlarge", (FudgeMode)0);
	m_fudgers[37].SetDefaultAimRate(1000, 3, 90, 0);
	m_fudgers[37].m_defaultTarget = 0;
	m_fudgers[38].InitFudger("Foot Enlarge Balance", (FudgeMode)0);
	m_fudgers[38].SetDefaultAimRate(1000, 3, 90, 0);
	m_fudgers[38].m_defaultTarget = 0;
	m_fudgers[58].InitFudger("Morph", (FudgeMode)0);
	m_fudgers[1].SetLowerLim(-70);
	m_fudgers[1].SetUpperLim(70);
	m_fudgers[2].SetLowerLim(-70);
	m_fudgers[2].SetUpperLim(70);
	m_fudgers[3].SetLowerLim(-80);
	m_fudgers[3].SetUpperLim(80);
	m_fudgers[4].SetLowerLim(-75);
	m_fudgers[4].SetUpperLim(75);
	m_fudgers[5].SetLowerLim(-70);
	m_fudgers[5].SetUpperLim(70);
	for (i = 14; i < 21; i++) {
		sprintf(name, "sizeDiff%d", i);
		m_fudgers[i].InitFudger(name, (FudgeMode)0);
		m_fudgers[i].SetDefaultAimRate(1000, 3, 90, 0);
		m_fudgers[i].m_defaultTarget = 0;
	}
	for (i = 42; i < 58; i++) {
		sprintf(name, "addBallz%d", i);
		m_fudgers[i].InitFudger(name, (FudgeMode)0);
		m_fudgers[i].SetDefaultAimRate(1000, 3, 90, 0);
		m_fudgers[i].m_defaultTarget = 0;
		m_fudgers[i].Update(0);
	}
	for (i = 0; i < 59; i++)
		m_fudgers[i].Reset();
	ResetParams();
}

int ScriptSprite::ScriptRand()
{
	if (m_2dc0 >= 150)
		m_2dc0 = 0;
	return m_random[m_2dc0++];
}

bool ScriptSprite::LoadDownloadedScripts(const char *name, bool frames, const XLibraryList *libraries)
{
	XMemory *memory = 0;
	int i, count, length;
	UnloadDownloadedScripts();
	try {
		if (frames)
			m_ballz->LoadDownloadedFrames(name, libraries);
		memory = new XMemory(libraries);
		memory->XLoadFromFile(name, "rb", 0, true);
		char *data = (char *)memory->XLock(false, false);
		if (strcmp(data, SCRIPT_MARK)) {
			SafeStringCopy(XApex::theirErrorParamString1, name, 0x3ff);
#line 909
			PETZ_THROW(10);
		}
		data += strlen(SCRIPT_MARK) + 1;
		ScriptPlace place;
		memcpy(&place, data, sizeof(place));
		data += sizeof(ScriptPlace);
		count = *(int *)data;
		data += sizeof(int);
		const ActionInfo *actions = (ActionInfo *)data;
		m_actions.SetSecondN(count);
		m_transitions.SetSecondN(place.m_c);
		m_3016.m_c = place.m_c;
		data += count * sizeof(ActionInfo);
		length = *(int *)data;
		data += sizeof(int);
		for (i = 0; i < count; i++) {
			const ActionInfo &action = actions[i];
			long number = m_338c + 100000;
			if (action.m_startNeutral != action.m_endNeutral && action.m_isTransition)
				m_transitions(action.m_startNeutral, action.m_endNeutral) = number;
			if (actions[i].m_00 < m_339c) {
				m_actions(actions[i].m_00) = actions[i];
				m_actions(actions[i].m_00).m_isDownloaded = true;
			} else {
				m_actions(number) = actions[i];
				m_actions(number).m_isDownloaded = true;
				m_338c++;
			}
		}
		m_3390.SetN(length);
		m_3390.Copy((long *)data, length);
		data += length * sizeof(long);
		if (strcmp(data, SCRIPT_MARK)) {
			SafeStringCopy(XApex::theirErrorParamString1, name, 0x3ff);
#line 972
			PETZ_THROW(10);
		}
		memory->XUnlock();
		SafeDelete(memory);
	} catch (ErrorType) {
		SafeDelete(memory);
		UnloadDownloadedScripts();
		XApex::ClearError();
	}
	return m_338c > 0;
}

void ScriptSprite::UnloadDownloadedScripts()
{
	m_hasRemoveDownloadActionReqest = false;
	m_338c = 0;
	m_3390.SetNull();
	m_transitions.SetSecondN(0);
	m_3016.m_c = 0;
	if (m_339c > 0)
		m_actions.Restore();
	if (m_ballz) {
		SafeDelete(m_ballz->m_downloadedFrames);
		if (!m_ballz->HasFrame(m_ballState.m_frame))
			m_ballState.m_frame = 0;
		if (!m_ballz->HasFrame(m_nextBallState.m_frame))
			m_nextBallState.m_frame = m_ballState.m_frame;
	}
}

void ScriptSprite::LoadScripts(const char *name, const char *childName, const unsigned char *resource, int size)
{
	XMemory *child = 0;
	XMemory *memory = 0;
	int childLength = 0;
	int childCount = 0;
	int count, length;
	m_138 = 1;
	m_2dc0 = (rand() >> 2) % RANDOM_NUMBERS;
	int i;
	for (i = 0; i < 10; i++)
		m_2fec[i] = -1;
	for (i = 0; i < 5; i++)
		m_2da4[i] = -1;
	try {
		char *childData = 0;
		if (!resource && !size) {
			memory = new XMemory(m_libraries);
			memory->XLoadFromFile(name, "rb", 0, true);
			if (childName) {
				child = new XMemory(m_libraries);
				if (child->XLoadFromFile(childName, "rb", 0, false)) {
					SafeDelete(child);
					dprintf("#####WARNING:  Child script file \"%s\" didn't load", childName);
				}
			}
		} else {
			memory = new XMemory(m_libraries);
			memory->XAllocate(size, 0);
			memcpy(memory->XLock(false, false), resource, size);
			memory->XUnlock();
		}
		char *data = (char *)memory->XLock(false, false);
		if (child)
			childData = (char *)child->XLock(false, false);
		if (strcmp(data, SCRIPT_MARK)) {
			SafeStringCopy(XApex::theirErrorParamString1, name, 0x3ff);
#line 1076
			PETZ_THROW(10);
		}
		data += strlen(SCRIPT_MARK) + 1;
		if (childData) {
			if (strcmp(childData, SCRIPT_MARK)) {
				SafeStringCopy(XApex::theirErrorParamString1, childName, 0x3ff);
#line 1083
				PETZ_THROW(10);
			}
			childData += strlen(SCRIPT_MARK) + 1;
		}
		m_3016 = *(ScriptPlace *)data;
		data += sizeof(ScriptPlace);
		if (childData) {
			ScriptPlace place = *(ScriptPlace *)childData;
			childData += sizeof(ScriptPlace);
			m_3016 = place;
		}
		count = *(int *)data;
		data += sizeof(int);
		if (childData) {
			childCount = *(int *)childData;
			childData += sizeof(int);
		}
		m_actions.SetN(count + childCount);
		m_transitions.SetN(m_3016.m_0);
		m_transitions.SetSecondN(m_3016.m_c);
		const ActionInfo *childActions = (ActionInfo *)childData;
		m_actions.Copy((ActionInfo *)data, count);
		data += count * sizeof(ActionInfo);
		length = *(int *)data;
		data += sizeof(int);
		if (childData) {
			childData += childCount * sizeof(ActionInfo);
			childLength = *(int *)childData;
			childData += sizeof(int);
		}
		m_339c = count;
		if (childData) {
			for (i = 0; i < childCount; i++) {
				if (childActions[i].m_00 < count) {
					m_actions(childActions[i].m_00) = childActions[i];
					m_actions(childActions[i].m_00).m_script += length;
				} else {
					m_actions(m_339c) = childActions[i];
					m_actions(m_339c).m_script += length;
					m_339c++;
				}
			}
		}
		SafeDeleteVector(m_33c4);
		m_33c4 = new long[childLength + length];
		memcpy(m_33c4, data, length * sizeof(long));
		data += length * sizeof(long);
		if (childData) {
			memcpy(m_33c4 + length, childData, childLength * sizeof(long));
			childData += childLength * sizeof(long);
		}
		if (strcmp(data, SCRIPT_MARK)) {
			SafeStringCopy(XApex::theirErrorParamString1, name, 0x3ff);
#line 1185
			PETZ_THROW(10);
		}
		if (childData) {
			if (strcmp(childData, SCRIPT_MARK)) {
				SafeStringCopy(XApex::theirErrorParamString1, childName, 0x3ff);
#line 1191
				PETZ_THROW(10);
			}
		}
		memory->XUnlock();
		SafeDelete(memory);
		if (childData) {
			child->XUnlock();
			SafeDelete(child);
		}
	} catch (ErrorType) {
		delete child;
		delete memory;
#line 1208
		PETZ_THROW(XApex::theirError);
	}
	for (i = 0; i < m_339c; i++)
		m_actions(i).m_isDownloaded = false;
	for (i = 0; i < m_339c; i++) {
		const long *script = m_33c4 + m_actions(i).m_script;
		for (int j = 0; j < m_actions(i).m_variants; j++) {
			if (script[1] != VERB_START) {
				dprintf("###WARNING corruption (action = %d script = %d)", i, j);
				SafeStringCopy(XApex::theirErrorParamString1, name, 0x3ff);
#line 1228
				PETZ_THROW(9);
			}
			script += *script;
		}
	}
	for (i = 0; i < m_339c; i++) {
		int start = m_actions(i).m_startNeutral;
		int end = m_actions(i).m_endNeutral;
		if (start != end && m_actions(i).m_isTransition) {
			if (m_transitions(start, end))
				dprintf("action %d is the duplicate", i);
			else
				m_transitions(start, end) = i;
		}
	}
	ResetStack((ResetType)2, 5);
	m_3030 = -1;
	m_neutral = m_3028 = m_3016.m_4;
	m_3358 = 0;
	m_2ded = false;
	m_3044 = 0;
	SafeDeleteVector(m_33fc);
	m_33fc = new int[m_339c];
	for (i = 0; i < m_339c; i++)
		m_33fc[i] = -1;
	ResetParams();
	m_actions.Save();
}

void ScriptSprite::InvalidateBallState()
{
	m_nextBallState.m_007c++;
}

bool ScriptSprite::IsCued(CueType cue) const
{
	return (m_3068 & 1 << cue) != 0;
}

bool ScriptSprite::IsLayerCued(CueType cue) const
{
	return (m_306c & 1 << cue) != 0;
}

void ScriptSprite::SetLastScriptIndex(int action, int index)
{
	if (action < m_339c)
		m_33fc[action] = index;
}

void ScriptSprite::AdvanceToNextBallState(bool twitch)
{
	BallState &next = m_nextBallState;
	m_2d48 = !(m_ballState == next);
	m_ballState = next;
	m_2d49 = true;
	if (twitch)
		next.m_whiskerTick++;
}

void ScriptSprite::SetClean()
{
	XSprite::SetClean();
	AdvanceToNextBallState(true);
}

int ScriptSprite::GetGlueBall(int ball) const
{
	if (ball < 0 || ball >= m_ballz->m_owner->m_linez->GetBalls())
		return m_ballz->m_owner->m_linez->m_defaultGlueBall;
	return ball;
}

void ScriptSprite::ResetHeadEyes()
{
	m_303c = m_3040;
	ResetEyes();
	m_3034 = false;
	SetEyesTarget(0);
}

void ScriptSprite::ResetEyes()
{
	m_nextBallState.m_0088 = 1;
	m_nextBallState.m_eyeGrow = 0;
}

void ScriptSprite::ResetStack(ResetType type, int count)
{
	m_2fc0 = 0;
	m_dialogState = (ScriptDialogState)0;
	switch (type) {
	case 0: {
		m_stack->SavePosition();
		do {
			long element = m_stack->GetNext();
			if (element == VERB_ACTION_DONE || element == VERB_INTERRUPTIONS_ENABLE)
				break;
			if (element >= VERB_START)
				m_stack->Skip(theVerbInfo[element - VERB_START].m_arguments);
		} while (m_stack->GetSize() > m_stack->GetPosition());
		int size = m_stack->GetPosition();
		m_stack->RestorePosition();
		m_stack->SetSize(size);
		m_stack->Compress();
		if (m_2d64) {
			Stack *stack = m_stacks[m_2d64];
			m_stacks[m_2d64] = m_stacks[0];
			m_stacks[0] = stack;
			m_2d64 = 0;
			m_stack = m_stacks[m_2d64];
		}
		m_3028 = m_3030 >= 0 ? m_actions(m_3030).m_endNeutral : m_neutral;
		PushScriptElements(VERB_DISABLE_FUDGE_AIM, 0, VERB_RESUME_LAYER_ROTATION, -1, VERB_ALIGN_SCRIPTS, VERB_END);
		break;
	}
	case 1: {
		bool isFree = m_3014;
		if ((m_3030 >= 0 && m_actions(m_3030).m_isTransition || !isFree) && m_2f94 > 1) {
			ResetStack((ResetType)0, 5);
			break;
		}
	}
	case 2: {
		m_nextBallState.m_blendFrame = NO_FRAME;
		m_nextBallState.m_blendWeight = 0;
		if (m_3030 < 0)
			m_3028 = m_neutral;
		else {
			int frames = 0;
			m_stack->SavePosition();
			m_2df0 = 0;
			m_2df4 = 0;
			while (m_stack->GetSize() > m_stack->GetPosition()) {
				long element = m_stack->GetNext();
				if (element == VERB_ACTION_DONE || element == VERB_INTERRUPTIONS_ENABLE)
					break;
				if (element >= VERB_START)
					m_stack->Skip(theVerbInfo[element - VERB_START].m_arguments);
				else {
					if (m_2df0 < 100)
					{
						int n = m_2df0++;
						m_2df8[n] = element;
					}
					frames++;
				}
			}
			m_stack->RestorePosition();
			m_3028 = m_neutral = m_2f94 < frames ? m_actions(m_3030).m_startNeutral : m_actions(m_3030).m_endNeutral;
			if (count < m_2df0)
				m_2df0 = count;
			m_2f88 = GetGlueBall(m_actions(m_3030).m_glueBall);
			if (type == 2) {
				m_2df4 = 0;
				m_2df0 = 0;
			}
		}
		m_2fc0 = 0;
		m_3015 = false;
		m_2d64 = 0;
		m_stack = m_stacks[m_2d64];
		m_stack->Reset();
		m_2dc4 = false;
		m_2dc5 = false;
		int ball;
		if (m_3030 >= 0) {
			PushScriptElements(VERB_ACTION_DONE, VERB_END);
			ball = GetGlueBall(m_actions(m_3030).m_glueBall);
		} else
			ball = m_ballz->m_owner->m_linez->m_defaultGlueBall;
		if (ball < 0 || ball >= m_ballz->m_ballCount)
			ball = m_ballz->m_owner->m_linez->m_defaultGlueBall;
		PushScriptElements(VERB_DISABLE_FUDGE_AIM, 0, VERB_GLUE_SCRIPTS_BALL, ball, VERB_END);
		for (int i = 0; i < 5; i++)
			m_2db8[i] = false;
		break;
	}
	}
}

void ScriptSprite::ResetParams()
{
	m_2fc0 = 0;
	m_target = 0;
	m_3378 = 0;
	m_3015 = false;
	m_2d64 = 0;
	m_stack = m_stacks[m_2d64];
	m_stack->Reset();
	ResetHeadEyes();
	m_2dc4 = false;
	m_2dc5 = false;
	for (int i = 0; i < 59; i++)
		m_fudgers[i].Reset();
	m_3064 = 4;
	m_3014 = true;
	m_nextBallState.m_blendFrame = NO_FRAME;
	m_nextBallState.m_blendWeight = 0;
	m_2df0 = 0;
	m_2df4 = 0;
	m_2f88 = -1;
	m_2f8c = -1;
	m_2f90 = 0;
	m_dialogState = (ScriptDialogState)0;
	m_304c = -2;
}

void ScriptSprite::StopWaitingForOtherPet(ScriptSprite *)
{
	switch (m_dialogState) {
	case 2:
	case 3:
		m_dialogState = (ScriptDialogState)1;
		break;
	case 4:
		m_dialogState = (ScriptDialogState)2;
		break;
	default:
		return;
	}
	if (m_3030 >= 0) {
		m_stack->SavePosition();
		m_2df0 = 0;
		m_2df4 = 0;
		while (m_stack->GetSize() > m_stack->GetPosition()) {
			long element = m_stack->GetNext();
			if (element == VERB_ACTION_DONE || element == VERB_INTERRUPTIONS_ENABLE)
				break;
			if (element >= VERB(0))
				m_stack->Skip(theVerbInfo[element - VERB(0)].m_arguments);
			else if (m_2df0 < 100) {
				int i = m_2df0++;
				m_2df8[i] = element;
			}
		}
		m_stack->RestorePosition();
		if (m_2df0 > 5)
			m_2df0 = 5;
	}
	m_2d64 = m_3050 + 1;
	m_stack = m_stacks[m_2d64];
	m_stack->Reset();
	m_3030 = m_stack->GetSecond();
	PushScriptElements(VERB_ACTION_DONE, VERB_END);
	PushScriptElements(VERB_GLUE_SCRIPTS, VERB_END);
	m_stacks[m_2d64 - 1]->SetPosition(m_3054);
}

XTPoint<int> ScriptSprite::SetBallPoint(int ball, XTPoint<int> p)
{
	XTPoint<int> d = GetBallPoint(ball);
	d = GetDrawPoint() - d;
	SetDrawPoint(p + d);
	return p;
}

XTPoint<int> ScriptSprite::GetBallPoint(int ball)
{
	XTPoint<int> p;
	p.Set(0, 0);
	m_ballz->GetBallOffset(&p, &m_nextBallState, GetDrawRect(), ball);
	return p;
}

XTPoint<int> ScriptSprite::GetHoldPoint() const
{
	XTPoint<int> p;
	p.Set(0, 0);
	if (m_3310 > -1) {
		m_ballz->GetBallOffset(&p, (BallState *)&m_nextBallState, GetDrawRect(), m_3310);
		return p;
	}
	return m_drawRect.GetCenter();
}

int ScriptSprite::PopScriptOnHoldPoint()
{
	XTPoint<int> p = GetHoldPoint();
	PopScriptLight();
	if (GetHoldPoint() != p)
		SetHoldPoint(p);
	return 0;
}

ScriptSprite *ScriptSprite::SetControlSprite(ScriptSprite *sprite, EShiftMode mode, EStackMode stackMode, int ball, int spriteBall)
{
	if (m_controlled)
		EndControlSprite();
	m_controlled = sprite;
	switch (mode) {
	case 0:
		sprite->Set3314(this);
		sprite->Set3310(spriteBall);
		Set3300(sprite);
		Set3310(ball);
		SetDirty(sprite->GetDrawRect(), false);
		break;
	case 1:
		Set3314(sprite);
		Set3310(ball);
		sprite->m_3300 = this;	// not Set3300: the function matches only so
		sprite->Set3310(spriteBall);
		sprite->SetDirty(GetDrawRect(), false);
		break;
	}
	m_ballz->SetStackedSprite(m_nextBallState, sprite, stackMode, ball);
	return sprite;
}

ScriptSprite *ScriptSprite::EndControlSprite()
{
	ScriptSprite *sprite = m_controlled;
	if (m_ballz)
		m_ballz->EndStackedSprite(m_nextBallState);
	Set3300(0);
	Set3310(-1);
	Set3314(0);
	if (m_controlled) {
		m_controlled->Set3300(0);
		m_controlled->Set3310(-1);
		m_controlled->Set3314(0);
		m_controlled = 0;
	}
	return sprite;
}

void ScriptSprite::UpdateShiftSprite()
{
	if (m_3300 && m_3310 > -1)
		m_3300->Shift(GetHoldPoint());
	if (m_controlled) {
		SetDirty(m_controlled->GetDrawRect(), false);
		SetDirty(m_controlled->m_dirty, false);
	}
}

void ScriptSprite::Shift(XTPoint<int> p)
{
	SetHoldPoint(p);
}

#define IS_ANGLE(angle) ((angle) >= -128 && (angle) <= 128)

void ScriptSprite::SetXYZRotation(int tilt, int rotation, int roll, bool now)
{
	if (now) {
		if (IS_ANGLE(tilt))
			m_fudgers[2].SetFudgerNow(tilt);
		if (IS_ANGLE(rotation))
			m_fudgers[0].SetFudgerNow(rotation);
		if (IS_ANGLE(roll))
			m_fudgers[1].SetFudgerNow(roll);
	} else {
		if (IS_ANGLE(tilt)) {
			m_fudgers[2].m_isAimOff = false;
			m_fudgers[2].SetAimTarget(tilt);
		}
		if (IS_ANGLE(rotation)) {
			m_fudgers[0].m_isAimOff = false;
			m_fudgers[0].SetAimTarget(rotation);
		}
		if (IS_ANGLE(roll)) {
			m_fudgers[1].m_isAimOff = false;
			m_fudgers[1].SetAimTarget(roll);
		}
	}
}

void ScriptSprite::GetXYZRotation(int *tilt, int *rotation, int *roll) const
{
	*tilt = m_fudgers[2].m_value;
	*rotation = m_fudgers[0].m_value;
	*roll = m_fudgers[1].m_value;
}

void ScriptSprite::MakeFocusRect(XTRect<int, long> *rect, XTPoint<int> *from, int width, int height, int part)
{
	int tilt = NormalizeAngleFunc(m_nextBallState.m_rotation.GetTilt());
	int angle = NormalizeAngleFunc(m_nextBallState.m_rotation.GetAngle());
	int distance = (int)sqrt((double)height * height + (double)width * width) / part;
	XTPoint<int> d;
	d.x = theSinTable[angle + 128] * theCosTable[tilt + 128] * distance / 0x10000;
	d.y = theSinTable[tilt + 128] * distance / 256;
	XTPoint<int> p = *from - d;
	rect->left = p.x - width / 2;
	rect->right = p.x + width / 2;
	rect->top = p.y - height / 2;
	rect->bottom = p.y + height / 2;
}

void ScriptSprite::MakeFocusRectBall(XTRect<int, long> *rect, int ball, int width, int height, int part)
{
	XTPoint<int> p;
	XTRect<int, long> drawRect = GetDrawRect();
	m_ballz->GetBallOffset(&p, &m_nextBallState, drawRect, ball);
	MakeFocusRect(rect, &p, width, height, part);
}

void ScriptSprite::PopStackList()
{
	m_2d64--;
	m_stack = m_stacks[m_2d64];
	m_3028 = m_stack->GetFirst();
	m_3030 = m_stack->GetSecond();
}

void ScriptSprite::PushStackList()
{
	m_stack->SetFirst(m_3028);
	m_stack->SetSecond(m_3030);
	m_2d64++;
	m_stack = m_stacks[m_2d64];
	m_stack->Reset();
	m_3028 = m_neutral;
}

bool ScriptSprite::BuildTransition(long *transition, int from, int to)
{
	if (GetTransition(from, to)) {
		*transition = GetTransition(from, to);
		return true;
	}
	int size = m_3016.m_0;
	int end = m_3016.m_c > 0 ? m_3016.m_c + 20000 : size;
	int i, j, k, l;
	for (i = 0; i < end; NEXT_NEUTRAL(i)) {
		if (GetTransition(from, i) && GetTransition(i, to) && m_actions(GetTransition(from, i)).m_endNeutral == m_actions(GetTransition(i, to)).m_startNeutral) {
			transition[0] = GetTransition(from, i);
			transition[1] = GetTransition(i, to);
			return true;
		}
	}
	for (i = 0; i < end; NEXT_NEUTRAL(i)) {
		if (GetTransition(from, i)) {
			for (j = 0; j < end; NEXT_NEUTRAL(j)) {
				if (GetTransition(j, to) && m_actions(GetTransition(from, i)).m_endNeutral == m_actions(GetTransition(i, j)).m_startNeutral
						&& m_actions(GetTransition(i, j)).m_endNeutral == m_actions(GetTransition(j, to)).m_startNeutral) {
					transition[0] = GetTransition(from, i);
					transition[1] = GetTransition(i, j);
					transition[2] = GetTransition(j, to);
					return true;
				}
			}
		}
	}
	for (i = 0; i < end; NEXT_NEUTRAL(i)) {
		if (GetTransition(from, i)) {
			for (j = 0; j < end; NEXT_NEUTRAL(j)) {
				if (GetTransition(j, to)) {
					for (k = 0; k < end; NEXT_NEUTRAL(k)) {
						if (GetTransition(i, k) && m_actions(GetTransition(from, i)).m_endNeutral == m_actions(GetTransition(i, k)).m_startNeutral
								&& m_actions(GetTransition(i, k)).m_endNeutral == m_actions(GetTransition(k, j)).m_startNeutral
								&& m_actions(GetTransition(k, j)).m_endNeutral == m_actions(GetTransition(j, to)).m_startNeutral) {
							transition[0] = GetTransition(from, i);
							transition[1] = GetTransition(i, k);
							transition[2] = GetTransition(k, j);
							transition[3] = GetTransition(j, to);
							dprintf("###OPTIMIZATION:  Just did a 3-deep search");
							return true;
						}
					}
				}
			}
		}
	}
	for (i = 0; i < end; NEXT_NEUTRAL(i)) {
		if (GetTransition(from, i)) {
			for (j = 0; j < end; NEXT_NEUTRAL(j)) {
				if (GetTransition(j, to)) {
					for (k = 0; k < end; NEXT_NEUTRAL(k)) {
						if (GetTransition(i, k)) {
							for (l = 0; l < end; NEXT_NEUTRAL(l)) {
								if (GetTransition(k, l) && m_actions(GetTransition(from, i)).m_endNeutral == m_actions(GetTransition(i, k)).m_startNeutral
										&& m_actions(GetTransition(i, k)).m_endNeutral == m_actions(GetTransition(k, l)).m_startNeutral
										&& m_actions(GetTransition(k, l)).m_endNeutral == m_actions(GetTransition(l, j)).m_startNeutral
										&& m_actions(GetTransition(l, j)).m_endNeutral == m_actions(GetTransition(j, to)).m_startNeutral) {
									transition[0] = GetTransition(from, i);
									transition[1] = GetTransition(i, k);
									transition[2] = GetTransition(k, l);
									transition[3] = GetTransition(l, j);
									transition[4] = GetTransition(j, to);
									dprintf("###OPTIMIZATION:  Just did a 4-deep search");
									return true;
								}
							}
						}
					}
				}
			}
		}
	}
	dprintf("###OPTIMIZATION:  Failed to find transition");
	return false;
}

bool ScriptSprite::PushTransitionToNeutralPos(int neutral)
{
	bool isPushed = false;
	if (neutral != m_3028 && !m_3015 && neutral != m_3016.m_8 && m_3028 != m_3016.m_8) {
		if (neutral == m_3016.m_4 || m_3028 == m_3016.m_4)
			m_3028 = m_3016.m_4;
		else {
			long actions[5];
			memset(actions, -1, sizeof(actions));
			if (!BuildTransition(actions, m_3028, neutral)) {
				dprintf("############################################");
				dprintf("#                                          #");
				dprintf("###WARNING:  no transition for %d to %d", m_3028, neutral);
				dprintf("#                                          #");
				dprintf("############################################");
			}
			for (int j = 0; j < 5; j++) {
				if (actions[j] < 0)
					break;
				PushStoredAction(actions[j], -1, false);
			}
			isPushed = true;
		}
	}
	return isPushed;
}

bool ScriptSprite::PushTransitionToAction(long action)
{
	return PushTransitionToNeutralPos(m_actions(action).m_startNeutral);
}

int ScriptSprite::GetNumFramesRemainingInCurAction() const
{
	int frames = 0;
	m_stack->SavePosition();
	while (m_stack->GetSize() > m_stack->GetPosition()) {
		long element = m_stack->GetNext();
		if (element == VERB_ACTION_DONE)
			break;
		if (element >= VERB(0))
			m_stack->Skip(theVerbInfo[element - VERB(0)].m_arguments);
		else
			frames++;
	}
	m_stack->RestorePosition();
	return frames;
}

int ScriptSprite::GetLayeredFramesRemaining(int layer) const
{
	int frames = 0;
	if (m_layers[layer]->GetSize() <= m_layers[layer]->GetPosition())
		return 0;
	m_layers[layer]->SavePosition();
	do {
		long element = m_layers[layer]->GetNext();
		if (element < VERB(0)) {
			frames = 1;
			break;
		}
		m_layers[layer]->Skip(theVerbInfo[element - VERB(0)].m_arguments);
	} while (m_layers[layer]->GetSize() > m_layers[layer]->GetPosition());
	m_layers[layer]->RestorePosition();
	return frames;
}

void ScriptSprite::ResetAllLayeredActions()
{
	for (int i = 0; i < m_2d54; i++)
		ResetLayeredAction(i);
}

void ScriptSprite::ResetLayeredAction(int layer)
{
	m_layers[layer]->Reset();
	m_2d68[layer] = -1;
	m_nextBallState.m_diffFrom[layer] = NO_FRAME;
	m_2d90[layer] = 0;
	m_2db8[layer] = false;
}

void ScriptSprite::PushLayeredAction(long action, int variant, int count, int layer, int baseFrame)
{
	if (!m_33c4 || !count)
		return;
	m_2d90[layer] = count;
	m_2d7c[layer] = action;
	const long *script = m_actions(action).m_isDownloaded ? m_3390.m_data : m_33c4;
	if (variant == -1)
		variant = ScriptRand();
	variant %= m_actions(action).m_variants;
	script += m_actions(action).m_script;
	for (int i = 0; i < variant; i++)
		script += *script;
	Stack *stack = m_stack;
	int index = m_2d64;
	m_stack = m_layers[layer];
	PushScriptElements(VERB_SET_LAYERED_BASE_FRAME, baseFrame, layer, VERB_END);
	m_stack = stack;
	m_2d64 = index;
	PushScript(script + 1, 0, m_layers[layer]);
	if (m_2d68[layer] < 0)
		m_2d68[layer] = 0;
}

int ScriptSprite::GetNumDialogElements(long action)
{
	return m_actions(action).m_dialogElements;
}

int ScriptSprite::PushStoredAction(long action, int variant, bool)
{
	if (!m_33c4)
		return -1;
	const long *script = m_actions(action).m_isDownloaded ? m_3390.m_data : m_33c4;
	if (variant == -1)
		variant = ScriptRand();
	variant %= m_actions(action).m_variants;
	script += m_actions(action).m_script;
	for (int i = 0; i < variant; i++)
		script += *script;
	PushTransitionToNeutralPos(m_actions(action).m_startNeutral);
	PushScriptElements(VERB_ACTION_START, action, VERB_END);
	PushScript(script + 1, 0, m_stack);
	PushScriptElements(VERB_ALIGN_SCRIPTS, VERB_ACTION_DONE, VERB_END);
	if (m_actions(action).m_endNeutral != m_3016.m_8) {
		m_3015 = false;
		m_3028 = m_actions(action).m_endNeutral;
	}
	return variant;
}

void ScriptSprite::SupressNextAutoTransition()
{
	m_3015 = true;
}

void ScriptSprite::SetTargetLocation(XTPoint<int> *target)
{
	XTRect<int, long> rect = GetDrawRect();
	XTPoint<int> p;
	m_ballz->GetBallOffset(&p, &m_nextBallState, rect, m_ballz->m_owner->m_linez->m_keyBalls[9]);
	XTPoint<int> d = p - *target;
	if (d.x || d.y)
		m_fudgers[0].SetAimTarget(NormalizeAngleFunc(ArcTan(d.x, d.y) + 64));
}

void ScriptSprite::SetEyesTarget(XTPoint<int> *target)
{
	if (!target) {
		m_fudgers[10].SetAimTarget(0);
		m_fudgers[11].SetAimTarget(0);
	} else {
		XTRect<int, long> rect = GetDrawRect();
		XTPoint<int> p;
		m_ballz->GetBallOffset(&p, &m_nextBallState, rect, m_ballz->m_owner->m_linez->m_keyBalls[2]);
		XTPoint<float> d;
		d.x = (float)(p.x - target->x);
		d.y = (float)(p.y - target->y);
		if (m_3048) {
			d.x *= -1.0f;
			d.y *= -1.0f;
		}
		m_fudgers[10].SetAimTarget((int)d.x / -10);
		m_fudgers[11].SetAimTarget((int)d.y / -10);
	}
	m_nextBallState.m_0088 = 1;
}

void ScriptSprite::SetHeadTarget(XTPoint<int> *target, int side)
{
	int low = m_fudgers[3].m_lowerLim;
	int high = m_fudgers[3].m_upperLim;
	if (!target) {
		m_fudgers[3].SetAimTarget(0);
		m_fudgers[4].SetAimTarget(0);
		m_fudgers[10].SetAimTarget(0);
		m_fudgers[11].SetAimTarget(0);
		m_nextBallState.m_0088 = 1;
		return;
	}
	XTRect<int, long> rect = GetDrawRect();
	XTPoint<int> p;
	m_ballz->GetBallOffset(&p, &m_nextBallState, rect, m_ballz->m_owner->m_linez->m_keyBalls[2]);
	XTPoint<float> d;
	d.x = (float)(p.x - target->x);
	d.y = (float)(p.y - target->y);
	if (m_3048) {
		d.x *= -1.0f;
		d.y *= -1.0f;
	}
	m_fudgers[10].SetAimTarget((int)d.x / -10);
	m_fudgers[11].SetAimTarget((int)d.y / -10);
	m_nextBallState.m_0088 = 1;
	int rotation, tilt;
	if (d.x == 0 && d.y == 0)
		tilt = rotation = 0;
	else {
		double angle = atan2(d.y, d.x);
		int distance = (int)sqrt(d.y * d.y + d.x * d.x) / m_303c * 6;
		if (distance > 64)
			distance = 64;
		else if (distance < -64)
			distance = -64;
		rotation = (int)(cos(angle) * distance);
		tilt = (int)(sin(angle) * distance);
		if (m_3044 == 1) {
			if (side < 0)
				rotation = NormalizeAngleFunc(128 - m_nextBallState.m_0124 - rotation);
			else if (side > 0)
				rotation = NormalizeAngleFunc(rotation - m_nextBallState.m_0124);
			else if (abs(m_nextBallState.m_0124) > 64)
				rotation = NormalizeAngleFunc(128 - m_nextBallState.m_0124 - rotation);
			else
				rotation = NormalizeAngleFunc(rotation - m_nextBallState.m_0124);
		} else
			rotation -= m_nextBallState.m_0124;
	}
	if (m_3044 == 0) {
		if (rotation > high && rotation > 130 && NormalizeAngleFunc(high - m_nextBallState.m_0124) < -64)
			rotation = high;
		else if (rotation < high && rotation < -130 && NormalizeAngleFunc(low - m_nextBallState.m_0124) > 64)
			rotation = low;
	}
	m_fudgers[3].SetAimTarget(NormalizeAngleFunc(rotation));
	m_fudgers[4].SetAimTarget(tilt);
}

long ScriptSprite::ReadNextScriptNumber(const long **script)
{
	long number = *(*script)++;
	if (number == VERB_RAND) {
		int low = *(*script)++;
		int high = *(*script)++;
		int range = high - low + 1;
		if (range < 1)
			range = 1;
		number = ScriptRand() % range + low;
	}
	return number;
}

inline int GetFrameFlags(XBallz *ballz, int frame)
{
	const BallFrame *f = ballz->GetRawFramePtr(frame);
	int flags = f->m_flags;
	ballz->ReleaseRawFramePtr(frame);
	return flags;
}

void ScriptSprite::PushScript(const long *script, int count, Stack *stack)
{
	int i;
	stack->Compress();
	do {
		long element = *script++;
		switch (element) {
		case VERB_SEQUENCE: {
			int from = ReadNextScriptNumber(&script);
			int to = ReadNextScriptNumber(&script);
			if (from <= to)
				for (i = from; i <= to; i++)
					stack->Push(i);
			else
				for (i = from; i >= to; i--)
					stack->Push(i);
			break;
		}
		case VERB_SEQUENCE_TO_END: {
			i = ReadNextScriptNumber(&script) - 1;
			do {
				i++;
				stack->Push(i);
			} while (!(GetFrameFlags(m_ballz, i) & 2));
			break;
		}
		case VERB_SEQUENCE_TO_START: {
			i = ReadNextScriptNumber(&script) + 1;
			do {
				i--;
				stack->Push(i);
			} while (!(GetFrameFlags(m_ballz, i) & 1));
			break;
		}
		case VERB_END:
			return;
		default:
			stack->Push(element);
		}
	} while (--count);
}

void ScriptSprite::PushScriptElements(long first, ...)
{
	long elements[31];
	int count = 0;
	va_list arguments;
	va_start(arguments, first);
	elements[count++] = first;
	for (int i = 0; i < 30; i++) {
		elements[count] = va_arg(arguments, long);
		if (elements[count++] == VERB_END)
			break;
	}
	PushScript(elements, count, m_stack);
}

void ScriptSprite::UpdateRequestedFudgerList(FudgerType type)
{
	memset(&m_requestedFudgers, 0, sizeof(m_requestedFudgers));
	if (type < 59)
		m_requestedFudgers[type] = &m_fudgers[type];
	else {
		switch (type) {
		case 59:
			m_requestedFudgers[6] = &m_fudgers[6];
			m_requestedFudgers[7] = &m_fudgers[7];
			break;
		case 60:
			m_requestedFudgers[8] = &m_fudgers[8];
			m_requestedFudgers[9] = &m_fudgers[9];
			break;
		case 72: {
			for (int i = 0; i < 59; i++)
				m_requestedFudgers[i] = &m_fudgers[i];
			break;
		}
		case 61:
			m_requestedFudgers[19] = &m_fudgers[19];
			m_requestedFudgers[20] = &m_fudgers[20];
			break;
		}
	}
}

void ScriptSprite::InitializeThrowRequest(XTRect<int, long> *)
{
	int frames = 0;
	m_3358 = 0;
	m_stack->SavePosition();
	do {
		long element = m_stack->GetNext();
		if (element == VERB_ACTION_DONE)
			break;
		if (element < VERB(0))
			frames++;
		else
			m_stack->Skip(theVerbInfo[element - VERB(0)].m_arguments);
	} while (m_stack->GetSize() > m_stack->GetPosition());
	m_stack->RestorePosition();
	frames--;
	if (frames < 1) {
		m_fudgers[2].Reset();
		m_fudgers[1].Reset();
		return;
	}
	m_fudgers[2].SetupAlign(0);
	m_fudgers[1].SetupAlign(0);
	m_fudgers[2].AlignOverStepsGo(frames);
	m_fudgers[1].AlignOverStepsGo(frames);
	XTPoint<int> speed;
	speed.x = (int)((g_ShlGlobals->GetMouse(0).x - g_ShlGlobals->GetMouse(1).x) * 0.4);
	speed.y = (int)((g_ShlGlobals->GetMouse(0).y - g_ShlGlobals->GetMouse(1).y) * 0.4);
	speed.x += (int)((g_ShlGlobals->GetMouse(1).x - g_ShlGlobals->GetMouse(2).x) * 0.1);
	speed.y += (int)((g_ShlGlobals->GetMouse(1).y - g_ShlGlobals->GetMouse(2).y) * 0.1);
	if (speed.x > 125)
		speed.x = 125;
	else if (speed.x < -125)
		speed.x = -125;
	if (speed.y > 125)
		speed.y = 125;
	else if (speed.y < -125)
		speed.y = -125;
	m_fudgers[12].SetDriftTarget(0);
	m_fudgers[13].SetDriftTarget(20);
	m_fudgers[12].DecayToTarget(0, speed.x, m_heft);
	m_fudgers[13].DecayToTarget(0, speed.y, m_heft);
}

void ScriptSprite::ProcessAlignRequest(XTRect<int, long> *rect)
{
	XTPoint<int> old;
	old.x = (int)m_2ddc;
	old.y = (int)m_2de0;
	m_2ddc += m_2dd4;
	m_2de0 += m_2dd8;
	int y = (int)(m_2de0 - old.y);
	int x = (int)(m_2ddc - old.x);
	rect->Offset(x, y);
	if (++m_2de4 >= m_2de8)
		m_2dc4 = false;
}

void ScriptSprite::InitializeAlignRequest(XTRect<int, long> *)
{
	int i, frames = 0;
	m_stack->SavePosition();
	do {
		long element = m_stack->GetNext();
		if (element == VERB_ALIGN_STOP || element == VERB_ACTION_DONE || element == VERB_ACTION_START)
			break;
		if (element < VERB(0))
			frames++;
		else
			m_stack->Skip(theVerbInfo[element - VERB(0)].m_arguments);
	} while (m_stack->GetSize() > m_stack->GetPosition());
	m_stack->RestorePosition();
	if (frames > 0) {
		for (i = 0; i < 59; i++)
			m_fudgers[i].AlignOverStepsGo(frames);
		if (m_2dc8 != -12) {
			SaveEnvironment(true);
			for (i = 0; i < frames; i++)
				PopScript();
			XTRect<int, long> rect = GetDrawRect();
			XTPoint<int> p;
			if (m_2dc8 >= 0)
				m_ballz->GetBallOffset(&p, &m_nextBallState, rect, m_2dc8);
			else if (m_2dc8 == -11)
			{
				p.x = (rect.right + rect.left) / 2;
				p.y = (rect.bottom + rect.top) / 2;
			}
			else
				p.Set(0, 0);
			RestoreEnvironment();
			m_2dc4 = true;
			XTPoint<int> d;
			d.x = m_2dcc - p.x;
			d.y = m_2dd0 - p.y;
			m_2dd4 = (float)d.x / frames;
			m_2dd8 = (float)d.y / frames;
			m_2de0 = 0;
			m_2ddc = 0;
			m_2de4 = 0;
			m_2de8 = frames;
		}
	}
}

void ScriptSprite::SetEyesTracking(XSprite *sprite)
{
	ResetEyes();
	m_3378 = sprite;
	m_3034 = true;
}

void ScriptSprite::SetHeadTracking(bool on, XSprite *sprite, HeadTrackMode mode, int rate, bool eyes)
{
	ResetHeadEyes();
	m_3034 = eyes;
	m_303c = m_3040;
	m_3048 = false;
	if (sprite && on) {
		m_fudgers[3].SetAimRate(rate);
		m_fudgers[4].SetAimRate(rate);
		m_3044 = mode;
		m_3378 = sprite;
	} else {
		SetHeadTarget(0, 0);
		m_fudgers[3].Reset();
		m_fudgers[4].Reset();
		m_3378 = 0;
	}
	m_fudgers[5].SetAimTarget(0);
}

int ScriptSprite::GetStackRemaining() const
{
	return m_stack->GetSize() - m_stack->GetPosition();
}

void ScriptSprite::Draw(XTRect<int, long> *, XTRect<int, long> *rect, XDrawPort *port, EStackDraw)
{
	m_ballz->DisplayBallzFrame(port, rect, &m_nextBallState);
}

long ScriptSprite::HandleCallbacks(CallbackType type, long argument)
{
	switch (type) {
	case 0:
		return Random() % 100 < argument ? 1 : 0;
	case 1:
		return Rand(2);
	case 2:
		return 0;
	}
	return 0;
}

int ScriptSprite::WalkFramesBackwards(Stack *stack, int count)
{
	int *history = new int[count];
	memset(history, 0, count * sizeof(int));
	stack->SavePosition();
	stack->SetPosition(0);
	while (stack->GetSize() > stack->GetPosition()) {
		long element = stack->GetNext();
		if (element >= VERB(0))
			stack->Skip(theVerbInfo[element - VERB(0)].m_arguments);
		else {
			memmove(&history[1], history, (count - 1) * sizeof(int));
			history[0] = stack->GetPosition();
		}
	}
	stack->RestorePosition();
	int position = history[count - 1];
	SafeDeleteVector(history);
	return position;
}

void ScriptSprite::SkipToEndOfLoop(Stack *stack)
{
	int depth = 0;
	do {
		long element = stack->GetNext();
		if ((element == VERB_END_BLOCK || element == VERB_END_BLOCK_ALIGN) && depth-- == 0)
			break;
		if (element == VERB_START_BLOCK_LOOP || element == VERB_START_BLOCK_CHANCE || element == VERB_START_BLOCK_CALLBACK
			|| element == VERB_START_BLOCK_ELSE || element == VERB_START_BLOCK_DIALOG_SYNCH)
			depth++;
		if (element >= VERB(0))
			stack->Skip(theVerbInfo[element - VERB(0)].m_arguments);
	} while (stack->GetSize() > stack->GetPosition());
}
