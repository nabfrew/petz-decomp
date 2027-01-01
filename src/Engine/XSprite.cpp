// What can be drawn: the part of XSprite that is not inline.
#include "PetzCommon.h"
#include "XSprite.h"
#include "XStage.h"

XSprite::XSprite()
{
	m_136 = false;
	m_isDirty = false;
	m_138 = 0;
	m_isMoved = false;
	m_13d = true;
	m_oldRect.SetNull();
	m_drawRect.SetNull();
	m_oldDirty.Clear();
	m_dirty.Clear();
	m_shouldIBeDeleted = false;
	m_134 = false;
	m_135 = false;
}

void XSprite::CloneCopy(const XSprite &other)
{
	m_136 = other.m_136;
	m_isDirty = other.m_isDirty;
	m_138 = other.m_138;
	m_isMoved = other.m_isMoved;
	m_13d = other.m_13d;
	m_drawRect = other.m_drawRect;
	m_oldRect = other.m_oldRect;
	m_dirty = other.m_dirty;
	m_oldDirty = other.m_oldDirty;
	m_shouldIBeDeleted = other.m_shouldIBeDeleted;
}

void XSprite::SetClean()
{
	m_isDirty = false;
	m_isMoved = false;
	m_oldRect = m_drawRect;
	m_oldDirty = m_dirty;
	m_dirty.Clear();
}

void XSprite::FixStage()
{
	g_Stage->SetDirty(m_oldRect, m_136);
	g_Stage->SetDirty(m_oldDirty, m_136);
	m_oldRect.SetNull();
	m_oldDirty.Clear();
	m_dirty.Clear();
}

void XSprite::DrawStacked(XDrawPort *port, EStackDraw stack)
{
	Draw(&m_drawRect, &m_drawRect, port, stack);
}
