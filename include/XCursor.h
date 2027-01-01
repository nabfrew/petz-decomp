// The mouse pointer. Names of the class, functions and enums true, of fields guessed; and what the comments say, too.
// Made from the map (tools/make_header.py); home is object 39.
#ifndef XCURSOR_H
#define XCURSOR_H

#include "XPoint.h"

class Stack;
enum CursorSequence;
enum CursorType;
enum ResetCursorType;

class XCursor {
public:
	virtual ~XCursor();	// 0x000
	void OffsetPointALittle(XTPoint<int> &);
	XCursor();
	ErrorType InitCursor();
	void PushTransitionToNeutral(CursorType);
	void PushStoredAction(CursorSequence, int);
	void Push(CursorSequence);
	void ResetStack(ResetCursorType);
	void JumpCutToCursor(CursorType, bool);
	void Override(CursorType);
	void Restore();
	void Update();
	void SetRate(int);
	bool SetCursorPosition(const XTPoint<int> &);
	void ChangeCursorImage(CursorType);
	bool IsCursorStackEmpty();
	static XCursor *theirCursor;

	bool m_overridden;	// 0x0004
	int m_lengths[23];	// 0x0008  of the sequences
	CursorType m_ends[23][2];	// 0x0064  first and last picture of the sequences
	CursorType m_wanted;	// 0x011c
	CursorType m_shown;	// 0x0120
	Stack *m_stack;		// 0x0124  the pictures still to come
	CursorType m_pose;	// 0x0128  where they end; -1: nowhere
	int m_repeats;		// 0x012c
	int m_repeatFrom;	// 0x0130  where in the stack a repetition begins, -1: nowhere
	int m_rate;		// 0x0134
	int m_ticks;		// 0x0138  counts up to m_rate
};

#endif
