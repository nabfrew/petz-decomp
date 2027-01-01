// How the balls of a 3D sprite stand at one moment.
// Names of functions and types true, of fields guessed; m_xxxx: its place, use not known.
#ifndef BALLSTATE_H
#define BALLSTATE_H

#include "PfVector.h"
#include "XPoint.h"
#include "XDLink.h"
#include "XRotation.h"

class XSprite;

class RotateParams {
public:
	int GetAngle() const { return m_angle; }
	int GetTilt() const { return m_tilt; }
	int GetRoll() const { return m_roll; }
	int m_angle;		// 0x00  turned to the side, 256 parts of a circle as all of them
	int m_tilt;
	int m_roll;
	int m_afterTilt;	// 0x0c  tilted a second time, after all the others
};

struct BallMods {		// how a frame is changed before it is turned
	int m_00;
	int m_frontLegs;	// 0x04
	int m_hindLegs;		// 0x08  never set
	char m_0c[0x18];	// not known
};

struct HeadTrackParams {	// how the head is turned against the body
	int m_rotation;		// 0x00
	int m_tilt;
	int m_cock;		// 0x08  to the side
};

class BallState {
public:
	class StackedInfo {	// name true: what stands upon this one
	public:
		pfvector<XTSmartPtr<XSprite *>, const char *> m_sprites;	// 0x00
		XTSmartPtr<XSprite *> m_0c;	// 0x0c
	};

	// guessed name, proven call
	void SetInvalid() { m_isValid = 0; m_frame = -1; }
	BallState &Clear();
	BallState();
	~BallState();
	BallState &operator=(const BallState &);
	BallState(const BallState &);

	// guessed; two states whose first 0xe4 bytes are the same look the same.
	bool operator==(const BallState &other) const { return !memcmp(this, &other, FIELD_OFFSET(BallState, m_stacked)); }

	long m_frame;			// 0x000
	int m_whiskerTick;		// 0x004  counted on by every frame, makes the whiskers twitch
	int m_scaleX, m_scaleY, m_scaleZ;	// 0x008  come on top of m_petScale
	int m_petScale;			// 0x014  of the distances between the balls, 256: as they are
	BallMods m_mods;		// 0x018
	int m_ballScale;		// 0x03c  of the balls themselves
	RotateParams m_rotation;	// 0x040
	bool m_afterTiltFixed;		// 0x050  not to be worked out anew
	HeadTrackParams m_head;		// 0x054
	int m_eyelidTiltLeft, m_eyelidTiltRight;	// 0x060
	int m_eyeSizeLeft, m_eyeSizeRight;	// 0x068  added to the radius
	int m_eyelidRight, m_eyelidLeft;	// 0x070  how far they are down
	int m_eyeGrow;			// 0x078  never other than 0
	int m_007c;			// ?
	int m_eyeTargetX, m_eyeTargetY;	// 0x080  what the eyes look at
	int m_0088;			// ?
	long m_blendFrame;		// 0x08c  the frame that is faded from
	int m_blendWeight;		// 0x090  of m_frame in percent, 0: nothing is blended
	XTVector3<int, long> m_blendOffset;	// 0x094
	int m_stackedBall;		// 0x0a0  -2: none; MoveFrameRect then keeps this ball where it is
	RotateParams m_preRotation;	// 0x0a4  before the others
	int m_diffFrom[5];		// 0x0b4  frames whose difference to those of m_diffTo is added
	int m_diffTo[5];		// 0x0c8
	bool m_diffUnturned[5];		// 0x0dc
	StackedInfo *m_stacked;		// 0x0e4
	bool m_isClipped;		// 0x0e8
	int m_clipBase;			// 0x0ec  added to m_clipZ
	XTRect<int, long> m_clipRect;	// 0x0f0  what XBallz::Clip leaves alone
	int m_clipZ;			// 0x100  the picture behind is copied when the balls reach this depth
	// what XBallz::GetCartesianCoordinates found out
	XTRect<int, long> m_bounds;	// 0x104
	int m_minZ, m_maxZ, m_depth;	// 0x114
	int m_isValid;			// 0x120  only in a BallFrameEx: whether it is worked out at all
	int m_0124;
	char m_0128[0xc];		// not known
};

#endif
