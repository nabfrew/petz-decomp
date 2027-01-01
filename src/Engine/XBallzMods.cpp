// What is changed in the balls of a frame as it comes from the file: what the .lnz file moves or pushes out, and by species.
// The name of the file is guessed; it stands between XAbstractDraw.cpp and XBallz.cpp.
#include "PetzCommon.h"
#include "XBallz.h"
#include "XBallGroup.h"
#include "XLinez.h"

void XBallzData::ModifyRawBallzData(int group)
{
	if (m_owner->m_linez) {
		switch (m_owner->m_linez->m_species) {
		case 2:
			DogzModifyRawBallzData(group);
			break;
		case 1:
			CatzModifyRawBallzData(group);
			break;
		case 0:
			if (m_owner->m_linez->m_moveCount > 0)
				MoveBallz(group);
			if (m_owner->m_linez->m_projectCount > 0)
				ProjectBallz(group);
			break;
		}
	}
}

// The sizes of the head and of the feet
void XBallzDataBase::FirstTimeBallMods()
{
	if (!m_linez)
		return;
	int percent = m_owner->m_linez->m_headEnlargement1 + m_owner->m_linez->m_headEnlargement2;
	if (percent != 100) {
		for (int i = 0; i < m_ballCount; i++)
			if (m_owner->m_linez->IsAHeadBall(i))
				m_ballSizes[i] = m_ballSizes[i] * percent / 100;
	}
	percent = m_owner->m_linez->m_feetEnlargement1 + m_owner->m_linez->m_feetEnlargement2;
	if (percent != 100) {
		for (int i = 0; i < m_ballCount; i++) {
			const EBodyArea &area = m_owner->m_linez->m_bodyAreas[i];
			if (area == 6 || area == 7 || area == 4 || area == 5)
				m_ballSizes[i] = m_ballSizes[i] * percent / 100;
		}
	}
}

void XBallzData::ProjectBallz(int group)
{
	BallzHeader *header = (BallzHeader *)m_header->GetPointer();
	int start = 0;
	int count = header->m_groupEnd[group];
	if (group > 0) {
		start = header->m_groupEnd[group - 1];
		count -= start;
	}
	char *frames = (char *)header->m_groups[group]->XLock(false, false);
	for (int i = 0; i < count; i++) {
		BallFrame *frame = (BallFrame *)(frames + header->m_frameOffsets[start + i]);
		for (int j = 0; j < m_owner->m_linez->m_projectCount; j++) {
			const BallProject &project = m_owner->m_linez->m_projects[j];
			if (project.m_base < m_ballCount && project.m_ball < m_ballCount) {
				int percent = project.m_percent;
				const XPointRot3_16 &base = frame->m_balls[project.m_base];
				XPointRot3_16 &ball = frame->m_balls[project.m_ball];
				ball.x = base.x + (ball.x - base.x) * percent / 100;
				ball.y = base.y + (ball.y - base.y) * percent / 100;
				ball.z = base.z + (ball.z - base.z) * percent / 100;
			}
		}
	}
	header->m_groups[group]->XUnlock();
}

void XBallzData::MoveBallz(int group)
{
	BallzHeader *header = (BallzHeader *)m_header->GetPointer();
	int start = 0;
	int count = header->m_groupEnd[group];
	if (group > 0) {
		start = header->m_groupEnd[group - 1];
		count -= start;
	}
	char *frames = (char *)header->m_groups[group]->XLock(false, false);
	for (int i = 0; i < count; i++) {
		BallFrame *frame = (BallFrame *)(frames + header->m_frameOffsets[start + i]);
		for (int j = 0; j < m_owner->m_linez->m_moveCount; j++) {
			const BallMove &move = m_owner->m_linez->m_moves[j];
			XTVector3<long, long> offset = move.m_offset;
			XBallz::sRotatePoint(offset, frame->m_balls[move.m_relativeTo]);
			XPointRot3_16 &ball = frame->m_balls[move.m_ball];
			ball.x += offset.x;
			ball.y += offset.y;
			ball.z += offset.z;
		}
	}
	header->m_groups[group]->XUnlock();
}

void XBallzData::DoSpeciesSpecificMods(BallFrameEx *frame, const BallMods &mods)
{
	switch (m_owner->m_linez->m_species) {
	case 2:
		if (mods.m_frontLegs || mods.m_hindLegs)
			DogzExtendLegLength(frame, mods.m_frontLegs, mods.m_hindLegs);
		break;
	case 1:
		if (mods.m_frontLegs || mods.m_hindLegs)
			CatzExtendLegLength(frame, mods.m_frontLegs, mods.m_hindLegs);
		break;
	}
}
