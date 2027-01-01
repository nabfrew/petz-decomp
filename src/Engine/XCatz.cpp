// The frames of a cat changed to the measures of its breed: length of the legs, body, face and ears, size of head and feet. Names of the functions true; the name of the file is guessed.
#include "PetzCommon.h"
#include "XBallz.h"
#include "XBallGroup.h"
#include "XLinez.h"

void XBallzData::CatzModifyRawBallzData(int group)
{
	CatzUpdateAlignmentList(group);
	if (m_owner->m_linez->m_bodyExtension) CatzExtendBody(group, m_owner->m_linez->m_bodyExtension);
	if (m_owner->m_linez->m_legExtension1 || m_owner->m_linez->m_legExtension2) CatzExtendLegLength(group, m_owner->m_linez->m_legExtension1, m_owner->m_linez->m_legExtension2);
	if (m_owner->m_linez->m_faceExtension) CatzExtendFace(group, m_owner->m_linez->m_faceExtension);
	if (m_owner->m_linez->m_headEnlargement1 != 100) CatzEnlargeHead(group, m_owner->m_linez->m_headEnlargement1);
	if (m_owner->m_linez->m_earExtension != 100) CatzExtendEars(group, m_owner->m_linez->m_earExtension);
	if (m_owner->m_linez->m_feetEnlargement1 != 100) CatzEnlargeFeet(group, m_owner->m_linez->m_feetEnlargement1);
	if (m_owner->m_linez->m_moveCount > 0) MoveBallz(group);
	if (m_owner->m_linez->m_projectCount > 0) ProjectBallz(group);
}

void XBallzData::CatzUpdateAlignmentList(int group)
{
	BallzHeader *header = (BallzHeader *)m_header->GetPointer();
	int start = 0, count = header->m_groupEnd[group];
	if (group) {
		start = header->m_groupEnd[group - 1];
		count -= start;
	}
	void *frames = header->m_groups[group]->XLock(false, false);
	for (int i = 0; i < count; i++) {
		BallFrame *frame = (BallFrame *)((char *)frames + header->m_frameOffsets[i + start]);
		XTPoint<int> d;
		d.Set(frame->m_balls[3].x - frame->m_balls[36].x, frame->m_balls[3].z - frame->m_balls[36].z);
		if (!d.x && !d.y)
			m_alignments[i + start] = 9999;
		else
			m_alignments[i + start] = ArcTan(d.x, d.y);
		if (d.x * d.x + d.y * d.y < 500)
			m_alignments[i + start] = 9999;
	}
	header->m_groups[group]->XUnlock();
}

void XBallzData::CatzExtendLegLength(BallFrameEx *frame, int frontAmount, int hindAmount)
{
	XPointRot3_16 before, after, hip, knee, ankle, shoulder, elbow, wrist, hindStep, frontStep, step;
	long hipLength, kneeLength, ankleLength, shoulderLength, elbowLength, wristLength;
	int hipAmount = hindAmount / 5;
	int kneeAmount = hindAmount;
	int ankleAmount = hindAmount;
	int shoulderAmount = frontAmount / 5;
	int elbowAmount = frontAmount;
	int wristAmount = frontAmount;
	VectorAverage(&before, frame->m_balls[26], frame->m_balls[25]);
	VectorSubtract(&hip, frame->m_balls[1], frame->m_balls[42]);
	VectorSubtract(&knee, frame->m_balls[33], frame->m_balls[1]);
	VectorSubtract(&ankle, frame->m_balls[26], frame->m_balls[33]);
	hipLength = VectorLength(hip);
	kneeLength = VectorLength(knee);
	ankleLength = VectorLength(ankle);
	VectorNormalize(&hip, hipAmount + hipLength, hipLength);
	VectorNormalize(&knee, kneeAmount + kneeLength, kneeLength);
	VectorNormalize(&ankle, ankleAmount + ankleLength, ankleLength);
	VectorAdd(&frame->m_balls[1], frame->m_balls[42], hip);
	VectorAdd(&frame->m_balls[33], frame->m_balls[1], knee);
	VectorAdd(&frame->m_balls[26], frame->m_balls[33], ankle);
	VectorSubtract(&hip, frame->m_balls[0], frame->m_balls[41]);
	VectorSubtract(&knee, frame->m_balls[32], frame->m_balls[0]);
	VectorSubtract(&ankle, frame->m_balls[25], frame->m_balls[32]);
	hipLength = VectorLength(hip);
	kneeLength = VectorLength(knee);
	ankleLength = VectorLength(ankle);
	VectorNormalize(&hip, hipAmount + hipLength, hipLength);
	VectorNormalize(&knee, kneeAmount + kneeLength, kneeLength);
	VectorNormalize(&ankle, ankleAmount + ankleLength, ankleLength);
	VectorAdd(&frame->m_balls[0], frame->m_balls[41], hip);
	VectorAdd(&frame->m_balls[32], frame->m_balls[0], knee);
	VectorAdd(&frame->m_balls[25], frame->m_balls[32], ankle);
	VectorAverage(&after, frame->m_balls[26], frame->m_balls[25]);
	VectorSubtract(&hindStep, after, before);
	MacroVectorAdd(frame->m_balls, 3, hindStep);
	MacroVectorAdd(frame->m_balls, 43, hindStep);
	MacroVectorAdd(frame->m_balls, 44, hindStep);
	MacroVectorAdd(frame->m_balls, 45, hindStep);
	MacroVectorAdd(frame->m_balls, 46, hindStep);
	MacroVectorAdd(frame->m_balls, 47, hindStep);
	MacroVectorAdd(frame->m_balls, 48, hindStep);
	VectorAverage(&before, frame->m_balls[39], frame->m_balls[38]);
	VectorSubtract(&shoulder, frame->m_balls[64], frame->m_balls[42]);
	VectorSubtract(&elbow, frame->m_balls[13], frame->m_balls[64]);
	VectorSubtract(&wrist, frame->m_balls[39], frame->m_balls[13]);
	shoulderLength = VectorLength(shoulder);
	elbowLength = VectorLength(elbow);
	wristLength = VectorLength(wrist);
	VectorNormalize(&shoulder, shoulderAmount + shoulderLength, shoulderLength);
	VectorNormalize(&elbow, elbowAmount + elbowLength, elbowLength);
	VectorNormalize(&wrist, wristAmount + wristLength, wristLength);
	VectorAdd(&frame->m_balls[64], frame->m_balls[42], shoulder);
	VectorAdd(&frame->m_balls[13], frame->m_balls[64], elbow);
	VectorAdd(&frame->m_balls[39], frame->m_balls[13], wrist);
	VectorSubtract(&shoulder, frame->m_balls[63], frame->m_balls[41]);
	VectorSubtract(&elbow, frame->m_balls[12], frame->m_balls[63]);
	VectorSubtract(&wrist, frame->m_balls[38], frame->m_balls[12]);
	shoulderLength = VectorLength(shoulder);
	elbowLength = VectorLength(elbow);
	wristLength = VectorLength(wrist);
	VectorNormalize(&shoulder, shoulderAmount + shoulderLength, shoulderLength);
	VectorNormalize(&elbow, elbowAmount + elbowLength, elbowLength);
	VectorNormalize(&wrist, wristAmount + wristLength, wristLength);
	VectorAdd(&frame->m_balls[63], frame->m_balls[41], shoulder);
	VectorAdd(&frame->m_balls[12], frame->m_balls[63], elbow);
	VectorAdd(&frame->m_balls[38], frame->m_balls[12], wrist);
	VectorAverage(&after, frame->m_balls[39], frame->m_balls[38]);
	VectorSubtract(&frontStep, after, before);
	VectorAverage(&step, frontStep, hindStep);
	MacroVectorAdd(frame->m_balls, 2, step);
	MacroVectorAdd(frame->m_balls, 10, frontStep);
	MacroVectorAdd(frame->m_balls, 11, frontStep);
	MacroVectorAdd(frame->m_balls, 8, frontStep);
	MacroVectorAdd(frame->m_balls, 9, frontStep);
	MacroVectorAdd(frame->m_balls, 15, frontStep);
	MacroVectorAdd(frame->m_balls, 28, frontStep);
	MacroVectorAdd(frame->m_balls, 14, frontStep);
	MacroVectorAdd(frame->m_balls, 27, frontStep);
	MacroVectorAdd(frame->m_balls, 24, frontStep);
	MacroVectorAdd(frame->m_balls, 29, frontStep);
	MacroVectorAdd(frame->m_balls, 7, frontStep);
	MacroVectorAdd(frame->m_balls, 40, frontStep);
	MacroVectorAdd(frame->m_balls, 31, frontStep);
	MacroVectorAdd(frame->m_balls, 30, frontStep);
	MacroVectorAdd(frame->m_balls, 55, frontStep);
	MacroVectorAdd(frame->m_balls, 56, frontStep);
	MacroVectorAdd(frame->m_balls, 36, frontStep);
	MacroVectorAdd(frame->m_balls, 37, frontStep);
	MacroVectorAdd(frame->m_balls, 6, frontStep);
	MacroVectorAdd(frame->m_balls, 4, frontStep);
	MacroVectorAdd(frame->m_balls, 5, frontStep);
	MacroVectorAdd(frame->m_balls, 57, frontStep);
	MacroVectorAdd(frame->m_balls, 58, frontStep);
	MacroVectorAdd(frame->m_balls, 59, frontStep);
	MacroVectorAdd(frame->m_balls, 60, frontStep);
	MacroVectorAdd(frame->m_balls, 61, frontStep);
	MacroVectorAdd(frame->m_balls, 62, frontStep);
	MacroVectorAdd(frame->m_balls, 65, frontStep);
	MacroVectorAdd(frame->m_balls, 65, frontStep);
}

void XBallzData::CatzExtendLegLength(int group, int frontAmount, int hindAmount)
{
	XPointRot3_16 before, after, hip, knee, ankle, shoulder, elbow, wrist, hindStep, frontStep, step;
	long hipLength, kneeLength, ankleLength, shoulderLength, elbowLength, wristLength;
	BallzHeader *header = (BallzHeader *)m_header->GetPointer();
	int start = 0, count = header->m_groupEnd[group];
	if (group) {
		start = header->m_groupEnd[group - 1];
		count -= start;
	}
	void *frames = header->m_groups[group]->XLock(false, false);
	int hipAmount = hindAmount / 5;
	int kneeAmount = hindAmount;
	int ankleAmount = hindAmount;
	int shoulderAmount = frontAmount / 5;
	int elbowAmount = frontAmount;
	int wristAmount = frontAmount;
	for (int i = 0; i < count; i++) {
		BallFrame *frame = (BallFrame *)((char *)frames + header->m_frameOffsets[i + start]);
		VectorAverage(&before, frame->m_balls[26], frame->m_balls[25]);
		VectorSubtract(&hip, frame->m_balls[1], frame->m_balls[42]);
		VectorSubtract(&knee, frame->m_balls[33], frame->m_balls[1]);
		VectorSubtract(&ankle, frame->m_balls[26], frame->m_balls[33]);
		hipLength = VectorLength(hip);
		kneeLength = VectorLength(knee);
		ankleLength = VectorLength(ankle);
		VectorNormalize(&hip, hipAmount + hipLength, hipLength);
		VectorNormalize(&knee, kneeAmount + kneeLength, kneeLength);
		VectorNormalize(&ankle, ankleAmount + ankleLength, ankleLength);
		VectorAdd(&frame->m_balls[1], frame->m_balls[42], hip);
		VectorAdd(&frame->m_balls[33], frame->m_balls[1], knee);
		VectorAdd(&frame->m_balls[26], frame->m_balls[33], ankle);
		VectorSubtract(&hip, frame->m_balls[0], frame->m_balls[41]);
		VectorSubtract(&knee, frame->m_balls[32], frame->m_balls[0]);
		VectorSubtract(&ankle, frame->m_balls[25], frame->m_balls[32]);
		hipLength = VectorLength(hip);
		kneeLength = VectorLength(knee);
		ankleLength = VectorLength(ankle);
		VectorNormalize(&hip, hipAmount + hipLength, hipLength);
		VectorNormalize(&knee, kneeAmount + kneeLength, kneeLength);
		VectorNormalize(&ankle, ankleAmount + ankleLength, ankleLength);
		VectorAdd(&frame->m_balls[0], frame->m_balls[41], hip);
		VectorAdd(&frame->m_balls[32], frame->m_balls[0], knee);
		VectorAdd(&frame->m_balls[25], frame->m_balls[32], ankle);
		VectorAverage(&after, frame->m_balls[26], frame->m_balls[25]);
		VectorSubtract(&hindStep, after, before);
		MacroVectorAdd(frame->m_balls, 3, hindStep);
		MacroVectorAdd(frame->m_balls, 43, hindStep);
		MacroVectorAdd(frame->m_balls, 44, hindStep);
		MacroVectorAdd(frame->m_balls, 45, hindStep);
		MacroVectorAdd(frame->m_balls, 46, hindStep);
		MacroVectorAdd(frame->m_balls, 47, hindStep);
		MacroVectorAdd(frame->m_balls, 48, hindStep);
		VectorAverage(&before, frame->m_balls[39], frame->m_balls[38]);
		VectorSubtract(&shoulder, frame->m_balls[64], frame->m_balls[42]);
		VectorSubtract(&elbow, frame->m_balls[13], frame->m_balls[64]);
		VectorSubtract(&wrist, frame->m_balls[39], frame->m_balls[13]);
		shoulderLength = VectorLength(shoulder);
		elbowLength = VectorLength(elbow);
		wristLength = VectorLength(wrist);
		VectorNormalize(&shoulder, shoulderAmount + shoulderLength, shoulderLength);
		VectorNormalize(&elbow, elbowAmount + elbowLength, elbowLength);
		VectorNormalize(&wrist, wristAmount + wristLength, wristLength);
		VectorAdd(&frame->m_balls[64], frame->m_balls[42], shoulder);
		VectorAdd(&frame->m_balls[13], frame->m_balls[64], elbow);
		VectorAdd(&frame->m_balls[39], frame->m_balls[13], wrist);
		VectorSubtract(&shoulder, frame->m_balls[63], frame->m_balls[41]);
		VectorSubtract(&elbow, frame->m_balls[12], frame->m_balls[63]);
		VectorSubtract(&wrist, frame->m_balls[38], frame->m_balls[12]);
		shoulderLength = VectorLength(shoulder);
		elbowLength = VectorLength(elbow);
		wristLength = VectorLength(wrist);
		VectorNormalize(&shoulder, shoulderAmount + shoulderLength, shoulderLength);
		VectorNormalize(&elbow, elbowAmount + elbowLength, elbowLength);
		VectorNormalize(&wrist, wristAmount + wristLength, wristLength);
		VectorAdd(&frame->m_balls[63], frame->m_balls[41], shoulder);
		VectorAdd(&frame->m_balls[12], frame->m_balls[63], elbow);
		VectorAdd(&frame->m_balls[38], frame->m_balls[12], wrist);
		VectorAverage(&after, frame->m_balls[39], frame->m_balls[38]);
		VectorSubtract(&frontStep, after, before);
		MacroVectorAdd(frame->m_balls, 10, frontStep);
		MacroVectorAdd(frame->m_balls, 11, frontStep);
		MacroVectorAdd(frame->m_balls, 8, frontStep);
		MacroVectorAdd(frame->m_balls, 9, frontStep);
		MacroVectorAdd(frame->m_balls, 15, frontStep);
		MacroVectorAdd(frame->m_balls, 28, frontStep);
		MacroVectorAdd(frame->m_balls, 14, frontStep);
		MacroVectorAdd(frame->m_balls, 27, frontStep);
		MacroVectorAdd(frame->m_balls, 24, frontStep);
		MacroVectorAdd(frame->m_balls, 29, frontStep);
		MacroVectorAdd(frame->m_balls, 7, frontStep);
		MacroVectorAdd(frame->m_balls, 40, frontStep);
		MacroVectorAdd(frame->m_balls, 31, frontStep);
		MacroVectorAdd(frame->m_balls, 30, frontStep);
		MacroVectorAdd(frame->m_balls, 55, frontStep);
		MacroVectorAdd(frame->m_balls, 56, frontStep);
		MacroVectorAdd(frame->m_balls, 36, frontStep);
		MacroVectorAdd(frame->m_balls, 37, frontStep);
		MacroVectorAdd(frame->m_balls, 6, frontStep);
		MacroVectorAdd(frame->m_balls, 4, frontStep);
		MacroVectorAdd(frame->m_balls, 5, frontStep);
		MacroVectorAdd(frame->m_balls, 57, frontStep);
		MacroVectorAdd(frame->m_balls, 58, frontStep);
		MacroVectorAdd(frame->m_balls, 59, frontStep);
		MacroVectorAdd(frame->m_balls, 60, frontStep);
		MacroVectorAdd(frame->m_balls, 61, frontStep);
		MacroVectorAdd(frame->m_balls, 62, frontStep);
		MacroVectorAdd(frame->m_balls, 65, frontStep);
		MacroVectorAdd(frame->m_balls, 65, frontStep);
		VectorAverage(&step, frontStep, hindStep);
		MacroVectorAdd(frame->m_balls, 2, step);
	}
	header->m_groups[group]->XUnlock();
}

void XBallzData::CatzExtendBody(int group, int amount)
{
	BallzHeader *header = (BallzHeader *)m_header->GetPointer();
	int start = 0, count = header->m_groupEnd[group];
	if (group) {
		start = header->m_groupEnd[group - 1];
		count -= start;
	}
	void *frames = header->m_groups[group]->XLock(false, false);
	for (int i = 0; i < count; i++) {
		BallFrame *frame = (BallFrame *)((char *)frames + header->m_frameOffsets[i + start]);
		XPointRot3_16 step;
		VectorSubtract(&step, frame->m_balls[6], frame->m_balls[3]);
		VectorNormalize(&step, -amount, VectorLength(step));
		MacroVectorAdd(frame->m_balls, 3, step);
		MacroVectorAdd(frame->m_balls, 43, step);
		MacroVectorAdd(frame->m_balls, 44, step);
		MacroVectorAdd(frame->m_balls, 45, step);
		MacroVectorAdd(frame->m_balls, 46, step);
		MacroVectorAdd(frame->m_balls, 47, step);
		MacroVectorAdd(frame->m_balls, 48, step);
		MacroVectorAdd(frame->m_balls, 26, step);
		MacroVectorAdd(frame->m_balls, 25, step);
		MacroVectorAdd(frame->m_balls, 33, step);
		MacroVectorAdd(frame->m_balls, 32, step);
		MacroVectorAdd(frame->m_balls, 1, step);
		MacroVectorAdd(frame->m_balls, 0, step);
		MacroVectorAdd(frame->m_balls, 42, step);
		MacroVectorAdd(frame->m_balls, 41, step);
		MacroVectorAdd(frame->m_balls, 52, step);
		MacroVectorAdd(frame->m_balls, 53, step);
		MacroVectorAdd(frame->m_balls, 54, step);
		MacroVectorAdd(frame->m_balls, 49, step);
		MacroVectorAdd(frame->m_balls, 50, step);
		MacroVectorAdd(frame->m_balls, 51, step);
		MacroVectorAdd(frame->m_balls, 34, step);
		MacroVectorAdd(frame->m_balls, 35, step);
		VectorDivide(&step, 2);
		MacroVectorAdd(frame->m_balls, 2, step);
	}
	header->m_groups[group]->XUnlock();
}

void XBallzData::CatzExtendFace(int group, int amount)
{
	BallzHeader *header = (BallzHeader *)m_header->GetPointer();
	int start = 0, count = header->m_groupEnd[group];
	if (group) {
		start = header->m_groupEnd[group - 1];
		count -= start;
	}
	void *frames = header->m_groups[group]->XLock(false, false);
	for (int i = 0; i < count; i++) {
		BallFrame *frame = (BallFrame *)((char *)frames + header->m_frameOffsets[i + start]);
		XPointRot3_16 step;
		VectorSubtract(&step, frame->m_balls[29], frame->m_balls[37]);
		VectorNormalize(&step, -amount, VectorLength(step));
		MacroVectorAdd(frame->m_balls, 37, step);
		MacroVectorAdd(frame->m_balls, 40, step);
		MacroVectorAdd(frame->m_balls, 7, step);
		MacroVectorAdd(frame->m_balls, 31, step);
		MacroVectorAdd(frame->m_balls, 30, step);
		MacroVectorAdd(frame->m_balls, 55, step);
		MacroVectorAdd(frame->m_balls, 56, step);
		MacroVectorAdd(frame->m_balls, 4, step);
		MacroVectorAdd(frame->m_balls, 5, step);
		MacroVectorAdd(frame->m_balls, 57, step);
		MacroVectorAdd(frame->m_balls, 58, step);
		MacroVectorAdd(frame->m_balls, 59, step);
		MacroVectorAdd(frame->m_balls, 60, step);
		MacroVectorAdd(frame->m_balls, 61, step);
		MacroVectorAdd(frame->m_balls, 62, step);
		MacroVectorAdd(frame->m_balls, 65, step);
		MacroVectorAdd(frame->m_balls, 65, step);
	}
	header->m_groups[group]->XUnlock();
}

void XBallzData::CatzEnlargeHead(int group, int percent)
{
	BallzHeader *header = (BallzHeader *)m_header->GetPointer();
	percent -= m_owner->m_linez->m_headEnlargement2;
	int start = 0, count = header->m_groupEnd[group];
	if (group) {
		start = header->m_groupEnd[group - 1];
		count -= start;
	}
	void *frames = header->m_groups[group]->XLock(false, false);
	for (int i = 0; i < count; i++) {
		BallFrame *frame = (BallFrame *)((char *)frames + header->m_frameOffsets[i + start]);
		for (int j = 0; j < m_ballCount; j++)
			if (m_owner->m_linez->IsAHeadBall(j))
				VectorProject(frame->m_balls, 24, j, percent);
	}
	header->m_groups[group]->XUnlock();
}

void XBallzData::CatzExtendEars(int group, int percent)
{
	BallzHeader *header = (BallzHeader *)m_header->GetPointer();
	int start = 0, count = header->m_groupEnd[group];
	if (group) {
		start = header->m_groupEnd[group - 1];
		count -= start;
	}
	void *frames = header->m_groups[group]->XLock(false, false);
	for (int i = 0; i < count; i++) {
		BallFrame *frame = (BallFrame *)((char *)frames + header->m_frameOffsets[i + start]);
		VectorProject(frame->m_balls, 24, 9, percent);
		VectorProject(frame->m_balls, 24, 11, percent);
	}
	header->m_groups[group]->XUnlock();
}

void XBallzData::CatzEnlargeFeet(int group, int percent)
{
	BallzHeader *header = (BallzHeader *)m_header->GetPointer();
	percent -= m_owner->m_linez->m_feetEnlargement2;
	int start = 0, count = header->m_groupEnd[group];
	if (group) {
		start = header->m_groupEnd[group - 1];
		count -= start;
	}
	void *frames = header->m_groups[group]->XLock(false, false);
	for (int i = 0; i < count; i++) {
		BallFrame *frame = (BallFrame *)((char *)frames + header->m_frameOffsets[i + start]);
		VectorProject(frame->m_balls, 23, 19, percent);
		VectorProject(frame->m_balls, 23, 20, percent);
		VectorProject(frame->m_balls, 23, 21, percent);
		VectorProject(frame->m_balls, 22, 16, percent);
		VectorProject(frame->m_balls, 22, 17, percent);
		VectorProject(frame->m_balls, 22, 18, percent);
		VectorProject(frame->m_balls, 42, 52, percent);
		VectorProject(frame->m_balls, 42, 53, percent);
		VectorProject(frame->m_balls, 42, 54, percent);
		VectorProject(frame->m_balls, 41, 49, percent);
		VectorProject(frame->m_balls, 41, 50, percent);
		VectorProject(frame->m_balls, 41, 51, percent);
	}
	header->m_groups[group]->XUnlock();
}
