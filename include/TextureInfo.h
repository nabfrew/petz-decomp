// The texture of a ball and the spots on it. Names of the classes true where it says so, of the fields guessed.
#ifndef TEXTUREINFO_H
#define TEXTUREINFO_H

#include "PfVector.h"
#include "XRotation.h"
#include "XStruct.h"
#include "XDrawPort.h"

class istrstream;
class ostream;

class PaintBallInfo;
ostream &operator<<(ostream &to, const PaintBallInfo &paint);

class PaintBallInfo {
public:
	PaintBallInfo &Parse(istrstream &in);
	void Average(const PaintBallInfo &from, const PaintBallInfo &to, int percent);
	CircleRenderBlock *Update(int size, XTVector3<long, long> &offset);
	bool CalcBounds(const XTVector3<long, long> &offset, const XTRect<int, long> &rect);
	void DrawIt(XDrawPort &port, const XTVector3<long, long> &offset, const CircleRenderBlock &ball);

	int GetTexture() const { return m_34; }		// guessed: six small calls after AppendAllocate in Linez::ReallyLoadLinezFile

	int GetColor() const { return m_color; }	// guessed

	XTVector3<double, double> m_00;
	int m_18, m_1c, m_20, m_24;
	XTVector3<long, long> m_28;
	int m_34;
	int m_color;			// 0x38
	XTPoint<int> m_scroll;		// 0x3c
	bool m_44;
	int m_48;
	CircleRenderBlock m_block;	// 0x4c
};

class TextureInfo {			// true name
public:
	TextureInfo() : m_texture(-1), m_4(true) {}
	void Clear() { m_texture = -1; m_4 = true; m_paint.SetNull(); }	// guessed name

	int m_texture;			// a number, -1: none
	bool m_4;			// false: [No Texture Rotate]
	pfvector<PaintBallInfo, const char *> m_paint;	// 0x8
};

#endif
