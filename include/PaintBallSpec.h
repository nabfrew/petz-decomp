// A spot on a ball. Name of the class true, the rest guessed; only what is used so far.
#ifndef PAINTBALLSPEC_H
#define PAINTBALLSPEC_H

class PaintBallSpec {
public:
	PaintBallSpec() { m_ball = -1; m_paintBall = -1; }
	PaintBallSpec(int ball, int paintBall) { m_ball = ball; m_paintBall = paintBall; }
	bool operator==(const PaintBallSpec &o) const { return m_ball == o.m_ball && m_paintBall == o.m_paintBall; }

	int GetBall() const { return m_ball; }
	int GetPaintBall() const { return m_paintBall; }

	int m_ball;			// 0x0
	int m_paintBall;		// 0x4
};

#endif
