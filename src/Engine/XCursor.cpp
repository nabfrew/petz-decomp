// The game's own mouse pointers: single pictures and the sequences that lead from one to the other.
#include "PetzCommon.h"
#include "XCursor.h"
#include "Stack.h"
#include "ShlGlobals.h"

// The pictures of each sequence, up to the -1. The first and the last are poses (0 to 7), the others the way
// between them.
int theCursorFrame[23][30] = {
	{ 0, 40, 41, 42, 43, 44, 5, -1 },
	{ 5, 60, 61, 62, 0, -1 },
	{ 0, 80, 81, 82, 4, -1 },
	{ 4, 82, 81, 80, 0, -1 },
	{ 0, 200, 201, 202, 203, 204, 6, -1 },
	{ 6, 204, 203, 202, 201, 200, 0, -1 },
	{ 0, 160, 160, 161, 161, 162, 162, 1, -1 },
	{ 1, 180, 181, 182, 0, -1 },
	{ 0, 120, 121, 122, 123, 2, -1 },
	{ 2, 123, 122, 121, 120, 0, -1 },
	{ 2, 140, 141, 142, 143, 144, 145, 146, 145, 144, 143, 142, 141, 140, 2, -1 },
	{ 2, 220, 221, 222, 223, 224, 225, 226, 227, 228, 229, 228, 227, 226, 225, 224, 223, 222, 221, 220, 2, -1 },
	{ 2, 240, 241, 242, 243, 3, -1 },
	{ 3, 243, 242, 241, 240, 2, -1 },
	{ 3, 260, 261, 262, 263, 262, 261, 260, 3, -1 },
	{ 0, 20, 21, 22, 22, 23, 23, 24, 24, 25, 25, 24, 24, 23, 22, 21, 0, -1 },
	{ 0, 280, 281, 282, 283, 284, 285, 284, 283, 282, 281, 0, -1 },
	{ 4, 82, 300, 301, 302, 303, 302, 301, 300, 301, 302, 303, 302, 301, 300, 82, 4, -1 },
	{ 4, 320, 321, 322, 323, 324, 325, 324, 323, 322, 321, 322, 323, 324, 325, 324, 323, 322, 321, 320, 82, 4, -1 },
	{ 4, 82, 340, 341, 342, 343, 344, 345, 344, 343, 342, 341, 340, 341, 342, 343, 344, 345, 344, 343, 342, 341, 340, 82, 4, -1 },
	{ 4, 82, 360, 361, 362, 363, 364, 363, 362, 361, 360, 361, 362, 363, 364, 363, 362, 361, 360, 4, -1 },
	{ 0, 380, 381, 382, 383, 384, 385, 7, -1 },
	{ 7, 385, 384, 383, 382, 381, 380, 0, -1 },
};

// Where the pointer is drawn in the picture, by its number.
static const XTPoint<int> c_CursorOffsets[400] = {
	{ 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 },	// 0
	{ 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 },	// 10
	{ 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 },	// 20
	{ 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 },	// 30
	{ 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 },	// 40
	{ 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 },	// 50
	{ 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 },	// 60
	{ 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 },	// 70
	{ 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 },	// 80
	{ 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 },	// 90
	{ 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 },	// 100
	{ 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 },	// 110
	{ 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 },	// 120
	{ 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 },	// 130
	{ 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 },	// 140
	{ 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 },	// 150
	{ 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 },	// 160
	{ 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 },	// 170
	{ 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 },	// 180
	{ 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 },	// 190
	{ 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 },	// 200
	{ 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 },	// 210
	{ 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 },	// 220
	{ 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 },	// 230
	{ 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 },	// 240
	{ 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 },	// 250
	{ 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 },	// 260
	{ 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 },	// 270
	{ 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 },	// 280
	{ 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 },	// 290
	{ -10, 17 }, { -10, 19 }, { -10, 21 }, { -10, 23 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 },	// 300
	{ 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 },	// 310
	{ -14, -3 }, { -17, -3 }, { -18, -3 }, { -21, -3 }, { -23, -3 }, { -24, -3 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 },	// 320
	{ 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 },	// 330
	{ -10, 0 }, { -9, -2 }, { -8, -4 }, { -8, -7 }, { -8, -8 }, { -8, -10 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 },	// 340
	{ 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 },	// 350
	{ -14, -2 }, { -10, -3 }, { -7, -4 }, { -5, -5 }, { -3, -5 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 },	// 360
};

XCursor *XCursor::theirCursor;

void XCursor::OffsetPointALittle(XTPoint<int> &p)
{
	if (m_shown >= 0)
		p += c_CursorOffsets[m_shown];
}

XCursor::XCursor()
{
	m_wanted = (CursorType)-1;
	m_repeatFrom = -1;
	m_stack = 0;
	m_ticks = 0;
	m_rate = 1;
	m_shown = (CursorType)-1;
	m_overridden = false;
	memset(m_lengths, 0, sizeof m_lengths);
}

ErrorType XCursor::InitCursor()
{
	m_stack = new Stack;
	m_stack->InitStack(4096);
	for (int i = 0; i < 23; i++)
		for (int j = 0; j < 30; j++)
			if (theCursorFrame[i][j] == -1) {
				m_lengths[i] = j;
				break;
			}
	for (i = 0; i < 23; i++) {
		m_ends[i][0] = (CursorType)theCursorFrame[i][0];
		m_ends[i][1] = (CursorType)theCursorFrame[i][m_lengths[i] - 1];
	}
	m_repeats = 0;
	m_pose = (CursorType)0;
	return eNoError;
}

XCursor::~XCursor()
{
	ChangeCursorImage((CursorType)-100);
	delete m_stack;
}

void XCursor::PushTransitionToNeutral(CursorType type)
{
	if (m_pose == -1) {
		JumpCutToCursor(type, false);
		return;
	}
	if (type == m_pose)
		return;
	for (int i = 0; i < 23; i++)
		if (m_ends[i][0] == m_pose && m_ends[i][1] == type) {
			Push((CursorSequence)i);
			goto done;
		}
	if (i == 23) {
		for (int j = 0; j < 23; j++)
			if (m_ends[j][0] == m_pose)
				for (i = 0; i < 23; i++)
					if (m_ends[j][1] == m_ends[i][0] && m_ends[i][1] == type) {
						Push((CursorSequence)j);
						Push((CursorSequence)i);
						goto done;
					}
		if (j == 23) {
			for (j = 0; j < 23; j++)
				if (m_ends[j][0] == m_pose)
					for (int k = 0; k < 23; k++)
						if (m_ends[j][1] == m_ends[k][0])
							for (i = 0; i < 23; i++)
								if (m_ends[k][1] == m_ends[i][0] && m_ends[i][1] == type) {
									Push((CursorSequence)j);
									Push((CursorSequence)k);
									Push((CursorSequence)i);
									goto done;
								}
		}
	}
done:
	m_pose = type;
	m_repeats = 0;
	m_ticks = m_rate;
}

void XCursor::PushStoredAction(CursorSequence sequence, int repeats)
{
	m_stack->Compress();
	PushTransitionToNeutral(m_ends[sequence][0]);
	m_repeatFrom = m_stack->GetSize();
	Push(sequence);
	m_repeats = repeats;
	m_pose = m_ends[sequence][1];
	m_ticks = m_rate;
}

void XCursor::Push(CursorSequence sequence)
{
	m_stack->Compress();
	for (int i = 1; i < m_lengths[sequence]; i++) {
		if (m_stack->GetPosition() >= 4096)
			dprintf("###WARNING:  Exceeding cursor push stack size");
		else
			m_stack->Push(theCursorFrame[sequence][i]);
	}
}

void XCursor::ResetStack(ResetCursorType type)
{
	if (type == 0) {
		m_stack->Reset();
		m_repeats = 0;
		m_repeatFrom = -1;
		m_pose = (CursorType)-1;
	} else
		m_repeats = 0;
}

void XCursor::JumpCutToCursor(CursorType type, bool always)
{
	m_stack->Reset();
	m_repeatFrom = -1;
	m_repeats = 0;
	m_pose = (CursorType)-1;
	if (always)
		m_shown = (CursorType)-1;
	m_wanted = m_pose = type;
	ChangeCursorImage(type);
}

void XCursor::Override(CursorType type)
{
	m_overridden = false;
	ChangeCursorImage(type);
	m_overridden = true;
}

void XCursor::Restore()
{
	m_overridden = false;
	ChangeCursorImage(m_wanted);
}

void XCursor::Update()
{
	if (m_stack->GetSize() <= m_stack->GetPosition()) {
		m_repeats--;
		if (m_repeats > 0 && m_repeatFrom >= 0)
			m_stack->SetPosition(m_repeatFrom);
	} else {
		m_ticks++;
		if (m_ticks >= m_rate) {
			m_wanted = (CursorType)m_stack->GetNext();
			ChangeCursorImage(m_wanted);
			m_ticks = 0;
		}
	}
	if (m_repeats < 0)
		m_repeats = 0;
}

void XCursor::SetRate(int rate)
{
	m_rate = rate;
}

bool XCursor::SetCursorPosition(const XTPoint<int> &p)
{
	POINT corner = { 0, 0 };
	if (g_ShlGlobals->m_28 && !g_ShlGlobals->m_dialogs && !g_ShlGlobals->m_29) {
		ClientToScreen(g_ShlGlobals->m_window, &corner);
		int x = g_ShlGlobals->m_2bc.x + p.x + corner.x;
		int y = g_ShlGlobals->m_2bc.y + p.y + corner.y;
		ClipCursor(0);
		SetCursorPos(x, y);
		return true;
	}
	dprintf("&&&&& trying to move cursor w/o being topmost or non-minimzed");
	return false;
}

void XCursor::ChangeCursorImage(CursorType type)
{
	if (m_overridden)
		return;
	if (g_ShlGlobals->m_shellMode != 5 && (!g_ShlGlobals->m_28 || g_ShlGlobals->m_29))
		return;
	if (!g_ShlGlobals || type == m_shown || g_ShlGlobals->m_2b)
		return;
	HCURSOR cursor;
	switch (type) {
	case -100: cursor = LoadCursor(0, IDC_ARROW); break;
	case -99: cursor = LoadCursor(0, IDC_WAIT); break;
	case -97: cursor = LoadCursor(0, IDC_SIZENS); break;
	case -98: cursor = LoadCursor(0, IDC_SIZEWE); break;
	case -96: cursor = LoadCursor(0, IDC_SIZENWSE); break;
	case -95: cursor = LoadCursor(0, IDC_SIZENESW); break;
	default: cursor = LoadCursor(g_ShlGlobals->m_instance, MAKEINTRESOURCE(type + 1000)); break;
	}
	if (cursor) {
		SetClassLong(g_ShlGlobals->m_window, GCL_HCURSOR, (LONG)cursor);
		if (g_ShlGlobals->m_screen.Contains(g_ShlGlobals->m_mouse[0])) {
			g_ShlGlobals->m_cursor = cursor;
			SetCursor(cursor);
			m_shown = type;
			if (g_ShlGlobals->m_shellMode == 5) {
				POINT p;
				GetCursorPos(&p);
				SetCursorPos(p.x, p.y);
			}
		}
	}
}

bool XCursor::IsCursorStackEmpty()
{
	return m_stack->GetSize() <= m_stack->GetPosition();
}
