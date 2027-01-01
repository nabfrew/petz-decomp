// The frames of a dog changed to the measures of its breed: length of the legs, body, face and ears, size of head and feet. Names of the functions true; the name of the file is guessed.
#include "PetzCommon.h"
#include "XBallz.h"
#include "XBallGroup.h"
#include "XLinez.h"

void XBallzData::DogzModifyRawBallzData(int group)
{
	DogzUpdateAlignmentList(group);
	if (m_owner->m_linez->m_bodyExtension) DogzExtendBody(group, m_owner->m_linez->m_bodyExtension);
	if (m_owner->m_linez->m_legExtension1 || m_owner->m_linez->m_legExtension2) DogzExtendLegLength(group, m_owner->m_linez->m_legExtension1, m_owner->m_linez->m_legExtension2);
	if (m_owner->m_linez->m_faceExtension) DogzExtendFace(group, m_owner->m_linez->m_faceExtension);
	if (m_owner->m_linez->m_headEnlargement1 != 100) DogzEnlargeHead(group, m_owner->m_linez->m_headEnlargement1);
	if (m_owner->m_linez->m_earExtension != 100) DogzExtendEars(group, m_owner->m_linez->m_earExtension);
	if (m_owner->m_linez->m_feetEnlargement1 != 100) DogzEnlargeFeet(group, m_owner->m_linez->m_feetEnlargement1);
	if (m_owner->m_linez->m_moveCount > 0) MoveBallz(group);
	if (m_owner->m_linez->m_projectCount > 0) ProjectBallz(group);
}

void XBallzData::DogzUpdateAlignmentList(int group)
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
		d.Set(frame->m_balls[49].x - frame->m_balls[54].x, frame->m_balls[49].z - frame->m_balls[54].z);
		if (!d.x && !d.y)
			m_alignments[i + start] = 9999;
		else
			m_alignments[i + start] = ArcTan(d.x, d.y);
		if (d.x * d.x + d.y * d.y < 500)
			m_alignments[i + start] = 9999;
	}
	header->m_groups[group]->XUnlock();
}

void XBallzData::DogzExtendLegLength(BallFrameEx *frame, int frontAmount, int hindAmount)
{
	XPointRot3_16 before, after, hip, knee, ankle, shoulder, elbow, wrist, hindStep, frontStep, step;
	long hipLength, kneeLength, ankleLength, shoulderLength, elbowLength, wristLength;
	int hipAmount = hindAmount / 5;
	int kneeAmount = hindAmount;
	int ankleAmount = hindAmount;
	int shoulderAmount = frontAmount / 5;
	int elbowAmount = frontAmount;
	int wristAmount = frontAmount;
	VectorAverage(&before, frame->m_balls[43], frame->m_balls[19]);
	VectorSubtract(&hip, frame->m_balls[24], frame->m_balls[36]);
	VectorSubtract(&knee, frame->m_balls[40], frame->m_balls[24]);
	VectorSubtract(&ankle, frame->m_balls[43], frame->m_balls[40]);
	hipLength = VectorLength(hip);
	kneeLength = VectorLength(knee);
	ankleLength = VectorLength(ankle);
	VectorNormalize(&hip, hipAmount + hipLength, hipLength);
	VectorNormalize(&knee, kneeAmount + kneeLength, kneeLength);
	VectorNormalize(&ankle, ankleAmount + ankleLength, ankleLength);
	VectorAdd(&frame->m_balls[24], frame->m_balls[36], hip);
	VectorAdd(&frame->m_balls[40], frame->m_balls[24], knee);
	VectorAdd(&frame->m_balls[43], frame->m_balls[40], ankle);
	VectorSubtract(&hip, frame->m_balls[0], frame->m_balls[12]);
	VectorSubtract(&knee, frame->m_balls[16], frame->m_balls[0]);
	VectorSubtract(&ankle, frame->m_balls[19], frame->m_balls[16]);
	hipLength = VectorLength(hip);
	kneeLength = VectorLength(knee);
	ankleLength = VectorLength(ankle);
	VectorNormalize(&hip, hipAmount + hipLength, hipLength);
	VectorNormalize(&knee, kneeAmount + kneeLength, kneeLength);
	VectorNormalize(&ankle, ankleAmount + ankleLength, ankleLength);
	VectorAdd(&frame->m_balls[0], frame->m_balls[12], hip);
	VectorAdd(&frame->m_balls[16], frame->m_balls[0], knee);
	VectorAdd(&frame->m_balls[19], frame->m_balls[16], ankle);
	VectorAverage(&after, frame->m_balls[43], frame->m_balls[19]);
	VectorSubtract(&hindStep, after, before);
	MacroVectorAdd(frame->m_balls, 49, hindStep);
	MacroVectorAdd(frame->m_balls, 57, hindStep);
	MacroVectorAdd(frame->m_balls, 58, hindStep);
	MacroVectorAdd(frame->m_balls, 59, hindStep);
	MacroVectorAdd(frame->m_balls, 60, hindStep);
	MacroVectorAdd(frame->m_balls, 61, hindStep);
	MacroVectorAdd(frame->m_balls, 62, hindStep);
	VectorAverage(&before, frame->m_balls[42], frame->m_balls[18]);
	VectorSubtract(&shoulder, frame->m_balls[47], frame->m_balls[37]);
	VectorSubtract(&elbow, frame->m_balls[31], frame->m_balls[47]);
	VectorSubtract(&wrist, frame->m_balls[42], frame->m_balls[31]);
	shoulderLength = VectorLength(shoulder);
	elbowLength = VectorLength(elbow);
	wristLength = VectorLength(wrist);
	VectorNormalize(&shoulder, shoulderAmount + shoulderLength, shoulderLength);
	VectorNormalize(&elbow, elbowAmount + elbowLength, elbowLength);
	VectorNormalize(&wrist, wristAmount + wristLength, wristLength);
	VectorAdd(&frame->m_balls[47], frame->m_balls[37], shoulder);
	VectorAdd(&frame->m_balls[31], frame->m_balls[47], elbow);
	VectorAdd(&frame->m_balls[42], frame->m_balls[31], wrist);
	VectorSubtract(&shoulder, frame->m_balls[23], frame->m_balls[13]);
	VectorSubtract(&elbow, frame->m_balls[7], frame->m_balls[23]);
	VectorSubtract(&wrist, frame->m_balls[18], frame->m_balls[7]);
	shoulderLength = VectorLength(shoulder);
	elbowLength = VectorLength(elbow);
	wristLength = VectorLength(wrist);
	VectorNormalize(&shoulder, shoulderAmount + shoulderLength, shoulderLength);
	VectorNormalize(&elbow, elbowAmount + elbowLength, elbowLength);
	VectorNormalize(&wrist, wristAmount + wristLength, wristLength);
	VectorAdd(&frame->m_balls[23], frame->m_balls[13], shoulder);
	VectorAdd(&frame->m_balls[7], frame->m_balls[23], elbow);
	VectorAdd(&frame->m_balls[18], frame->m_balls[7], wrist);
	VectorAverage(&after, frame->m_balls[42], frame->m_balls[18]);
	VectorSubtract(&frontStep, after, before);
	VectorAverage(&step, frontStep, hindStep);
	MacroVectorAdd(frame->m_balls, 48, step);
	MacroVectorAdd(frame->m_balls, 1, frontStep);
	MacroVectorAdd(frame->m_balls, 2, frontStep);
	MacroVectorAdd(frame->m_balls, 3, frontStep);
	MacroVectorAdd(frame->m_balls, 25, frontStep);
	MacroVectorAdd(frame->m_balls, 26, frontStep);
	MacroVectorAdd(frame->m_balls, 27, frontStep);
	MacroVectorAdd(frame->m_balls, 4, frontStep);
	MacroVectorAdd(frame->m_balls, 5, frontStep);
	MacroVectorAdd(frame->m_balls, 6, frontStep);
	MacroVectorAdd(frame->m_balls, 28, frontStep);
	MacroVectorAdd(frame->m_balls, 29, frontStep);
	MacroVectorAdd(frame->m_balls, 30, frontStep);
	MacroVectorAdd(frame->m_balls, 32, frontStep);
	MacroVectorAdd(frame->m_balls, 38, frontStep);
	MacroVectorAdd(frame->m_balls, 8, frontStep);
	MacroVectorAdd(frame->m_balls, 14, frontStep);
	MacroVectorAdd(frame->m_balls, 52, frontStep);
	MacroVectorAdd(frame->m_balls, 53, frontStep);
	MacroVectorAdd(frame->m_balls, 51, frontStep);
	MacroVectorAdd(frame->m_balls, 56, frontStep);
	MacroVectorAdd(frame->m_balls, 39, frontStep);
	MacroVectorAdd(frame->m_balls, 15, frontStep);
	MacroVectorAdd(frame->m_balls, 63, frontStep);
	MacroVectorAdd(frame->m_balls, 64, frontStep);
	MacroVectorAdd(frame->m_balls, 54, frontStep);
	MacroVectorAdd(frame->m_balls, 55, frontStep);
	MacroVectorAdd(frame->m_balls, 50, frontStep);
	MacroVectorAdd(frame->m_balls, 17, frontStep);
	MacroVectorAdd(frame->m_balls, 41, frontStep);
	MacroVectorAdd(frame->m_balls, 65, frontStep);
	MacroVectorAdd(frame->m_balls, 65, frontStep);
}

void XBallzData::DogzExtendLegLength(int group, int frontAmount, int hindAmount)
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
		VectorAverage(&before, frame->m_balls[43], frame->m_balls[19]);
		VectorSubtract(&hip, frame->m_balls[24], frame->m_balls[36]);
		VectorSubtract(&knee, frame->m_balls[40], frame->m_balls[24]);
		VectorSubtract(&ankle, frame->m_balls[43], frame->m_balls[40]);
		hipLength = VectorLength(hip);
		kneeLength = VectorLength(knee);
		ankleLength = VectorLength(ankle);
		VectorNormalize(&hip, hipAmount + hipLength, hipLength);
		VectorNormalize(&knee, kneeAmount + kneeLength, kneeLength);
		VectorNormalize(&ankle, ankleAmount + ankleLength, ankleLength);
		VectorAdd(&frame->m_balls[24], frame->m_balls[36], hip);
		VectorAdd(&frame->m_balls[40], frame->m_balls[24], knee);
		VectorAdd(&frame->m_balls[43], frame->m_balls[40], ankle);
		VectorSubtract(&hip, frame->m_balls[0], frame->m_balls[12]);
		VectorSubtract(&knee, frame->m_balls[16], frame->m_balls[0]);
		VectorSubtract(&ankle, frame->m_balls[19], frame->m_balls[16]);
		hipLength = VectorLength(hip);
		kneeLength = VectorLength(knee);
		ankleLength = VectorLength(ankle);
		VectorNormalize(&hip, hipAmount + hipLength, hipLength);
		VectorNormalize(&knee, kneeAmount + kneeLength, kneeLength);
		VectorNormalize(&ankle, ankleAmount + ankleLength, ankleLength);
		VectorAdd(&frame->m_balls[0], frame->m_balls[12], hip);
		VectorAdd(&frame->m_balls[16], frame->m_balls[0], knee);
		VectorAdd(&frame->m_balls[19], frame->m_balls[16], ankle);
		VectorAverage(&after, frame->m_balls[43], frame->m_balls[19]);
		VectorSubtract(&hindStep, after, before);
		MacroVectorAdd(frame->m_balls, 49, hindStep);
		MacroVectorAdd(frame->m_balls, 57, hindStep);
		MacroVectorAdd(frame->m_balls, 58, hindStep);
		MacroVectorAdd(frame->m_balls, 59, hindStep);
		MacroVectorAdd(frame->m_balls, 60, hindStep);
		MacroVectorAdd(frame->m_balls, 61, hindStep);
		MacroVectorAdd(frame->m_balls, 62, hindStep);
		VectorAverage(&before, frame->m_balls[42], frame->m_balls[18]);
		VectorSubtract(&shoulder, frame->m_balls[47], frame->m_balls[37]);
		VectorSubtract(&elbow, frame->m_balls[31], frame->m_balls[47]);
		VectorSubtract(&wrist, frame->m_balls[42], frame->m_balls[31]);
		shoulderLength = VectorLength(shoulder);
		elbowLength = VectorLength(elbow);
		wristLength = VectorLength(wrist);
		VectorNormalize(&shoulder, shoulderAmount + shoulderLength, shoulderLength);
		VectorNormalize(&elbow, elbowAmount + elbowLength, elbowLength);
		VectorNormalize(&wrist, wristAmount + wristLength, wristLength);
		VectorAdd(&frame->m_balls[47], frame->m_balls[37], shoulder);
		VectorAdd(&frame->m_balls[31], frame->m_balls[47], elbow);
		VectorAdd(&frame->m_balls[42], frame->m_balls[31], wrist);
		VectorSubtract(&shoulder, frame->m_balls[23], frame->m_balls[13]);
		VectorSubtract(&elbow, frame->m_balls[7], frame->m_balls[23]);
		VectorSubtract(&wrist, frame->m_balls[18], frame->m_balls[7]);
		shoulderLength = VectorLength(shoulder);
		elbowLength = VectorLength(elbow);
		wristLength = VectorLength(wrist);
		VectorNormalize(&shoulder, shoulderAmount + shoulderLength, shoulderLength);
		VectorNormalize(&elbow, elbowAmount + elbowLength, elbowLength);
		VectorNormalize(&wrist, wristAmount + wristLength, wristLength);
		VectorAdd(&frame->m_balls[23], frame->m_balls[13], shoulder);
		VectorAdd(&frame->m_balls[7], frame->m_balls[23], elbow);
		VectorAdd(&frame->m_balls[18], frame->m_balls[7], wrist);
		VectorAverage(&after, frame->m_balls[42], frame->m_balls[18]);
		VectorSubtract(&frontStep, after, before);
		MacroVectorAdd(frame->m_balls, 1, frontStep);
		MacroVectorAdd(frame->m_balls, 2, frontStep);
		MacroVectorAdd(frame->m_balls, 3, frontStep);
		MacroVectorAdd(frame->m_balls, 25, frontStep);
		MacroVectorAdd(frame->m_balls, 26, frontStep);
		MacroVectorAdd(frame->m_balls, 27, frontStep);
		MacroVectorAdd(frame->m_balls, 4, frontStep);
		MacroVectorAdd(frame->m_balls, 5, frontStep);
		MacroVectorAdd(frame->m_balls, 6, frontStep);
		MacroVectorAdd(frame->m_balls, 28, frontStep);
		MacroVectorAdd(frame->m_balls, 29, frontStep);
		MacroVectorAdd(frame->m_balls, 30, frontStep);
		MacroVectorAdd(frame->m_balls, 32, frontStep);
		MacroVectorAdd(frame->m_balls, 38, frontStep);
		MacroVectorAdd(frame->m_balls, 8, frontStep);
		MacroVectorAdd(frame->m_balls, 14, frontStep);
		MacroVectorAdd(frame->m_balls, 52, frontStep);
		MacroVectorAdd(frame->m_balls, 53, frontStep);
		MacroVectorAdd(frame->m_balls, 51, frontStep);
		MacroVectorAdd(frame->m_balls, 56, frontStep);
		MacroVectorAdd(frame->m_balls, 39, frontStep);
		MacroVectorAdd(frame->m_balls, 15, frontStep);
		MacroVectorAdd(frame->m_balls, 63, frontStep);
		MacroVectorAdd(frame->m_balls, 64, frontStep);
		MacroVectorAdd(frame->m_balls, 54, frontStep);
		MacroVectorAdd(frame->m_balls, 55, frontStep);
		MacroVectorAdd(frame->m_balls, 50, frontStep);
		MacroVectorAdd(frame->m_balls, 17, frontStep);
		MacroVectorAdd(frame->m_balls, 41, frontStep);
		MacroVectorAdd(frame->m_balls, 65, frontStep);
		MacroVectorAdd(frame->m_balls, 65, frontStep);
		VectorAverage(&step, frontStep, hindStep);
		MacroVectorAdd(frame->m_balls, 48, step);
	}
	header->m_groups[group]->XUnlock();
}

void XBallzData::DogzExtendBody(int group, int amount)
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
		VectorSubtract(&step, frame->m_balls[50], frame->m_balls[49]);
		VectorNormalize(&step, -amount, VectorLength(step));
		MacroVectorAdd(frame->m_balls, 49, step);
		MacroVectorAdd(frame->m_balls, 57, step);
		MacroVectorAdd(frame->m_balls, 58, step);
		MacroVectorAdd(frame->m_balls, 59, step);
		MacroVectorAdd(frame->m_balls, 60, step);
		MacroVectorAdd(frame->m_balls, 61, step);
		MacroVectorAdd(frame->m_balls, 62, step);
		MacroVectorAdd(frame->m_balls, 0, step);
		MacroVectorAdd(frame->m_balls, 24, step);
		MacroVectorAdd(frame->m_balls, 12, step);
		MacroVectorAdd(frame->m_balls, 36, step);
		MacroVectorAdd(frame->m_balls, 19, step);
		MacroVectorAdd(frame->m_balls, 43, step);
		MacroVectorAdd(frame->m_balls, 20, step);
		MacroVectorAdd(frame->m_balls, 21, step);
		MacroVectorAdd(frame->m_balls, 22, step);
		MacroVectorAdd(frame->m_balls, 44, step);
		MacroVectorAdd(frame->m_balls, 45, step);
		MacroVectorAdd(frame->m_balls, 46, step);
		MacroVectorAdd(frame->m_balls, 40, step);
		MacroVectorAdd(frame->m_balls, 16, step);
		VectorDivide(&step, 2);
		MacroVectorAdd(frame->m_balls, 48, step);
	}
	header->m_groups[group]->XUnlock();
}

void XBallzData::DogzExtendFace(int group, int amount)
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
		VectorSubtract(&step, frame->m_balls[53], frame->m_balls[55]);
		VectorNormalize(&step, -amount, VectorLength(step));
		MacroVectorAdd(frame->m_balls, 55, step);
		MacroVectorAdd(frame->m_balls, 56, step);
		MacroVectorAdd(frame->m_balls, 51, step);
		MacroVectorAdd(frame->m_balls, 39, step);
		MacroVectorAdd(frame->m_balls, 15, step);
		MacroVectorAdd(frame->m_balls, 63, step);
		MacroVectorAdd(frame->m_balls, 64, step);
		MacroVectorAdd(frame->m_balls, 17, step);
		MacroVectorAdd(frame->m_balls, 41, step);
		MacroVectorAdd(frame->m_balls, 65, step);
		MacroVectorAdd(frame->m_balls, 65, step);
	}
	header->m_groups[group]->XUnlock();
}

void XBallzData::DogzEnlargeHead(int group, int percent)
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
				VectorProject(frame->m_balls, 52, j, percent);
	}
	header->m_groups[group]->XUnlock();
}

void XBallzData::DogzExtendEars(int group, int percent)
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
		VectorProject(frame->m_balls, 52, 5, percent);
		VectorProject(frame->m_balls, 52, 29, percent);
		VectorProject(frame->m_balls, 5, 6, percent);
		VectorProject(frame->m_balls, 29, 30, percent);
	}
	header->m_groups[group]->XUnlock();
}

void XBallzData::DogzEnlargeFeet(int group, int percent)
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
		VectorProject(frame->m_balls, 37, 33, percent);
		VectorProject(frame->m_balls, 37, 34, percent);
		VectorProject(frame->m_balls, 37, 35, percent);
		VectorProject(frame->m_balls, 13, 9, percent);
		VectorProject(frame->m_balls, 13, 10, percent);
		VectorProject(frame->m_balls, 13, 11, percent);
		VectorProject(frame->m_balls, 36, 44, percent);
		VectorProject(frame->m_balls, 36, 45, percent);
		VectorProject(frame->m_balls, 36, 46, percent);
		VectorProject(frame->m_balls, 12, 20, percent);
		VectorProject(frame->m_balls, 12, 21, percent);
		VectorProject(frame->m_balls, 12, 22, percent);
	}
	header->m_groups[group]->XUnlock();
}
