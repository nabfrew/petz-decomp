// What can be drawn: a place on the screen and what of it has to be drawn anew.
// Names of functions and types true, of fields guessed; m_xxxx: its place, use not known.
#ifndef XSPRITE_H
#define XSPRITE_H

#include "XDLink.h"
#include "XPolyRegion.h"
#include "XSound.h"

class ScriptSprite;
class XDrawPort;
enum EStackDraw;

class XSprite : public XSound, public virtual XSmartObject {
public:
	virtual bool GetIsAlpo() const { return false; }	// 0x008
	virtual bool GetIsChrz() const { return false; }	// 0x00c
	virtual bool GetIsPetz() const { return false; }	// 0x010
	virtual bool GetIsCatz() const { return false; }	// 0x014
	virtual bool GetIsDogz() const { return false; }	// 0x018
	virtual bool GetIsMice() const { return false; }	// 0x01c
	virtual bool GetIsToyz() const { return false; }	// 0x020
	virtual bool GetIsClot() const { return false; }	// 0x024
	virtual const XTRect<int, long> &GetDrawRect() const { return m_drawRect; }	// 0x028
	virtual const XTRect<int, long> &SetDrawRect(const XTRect<int, long> &rect)
	{
		m_drawRect = rect;
		SetDirty(true);
		return m_drawRect;
	}
	virtual const XTRect<int, long> &GetLevitateRect() const { return GetDrawRect(); }	// 0x030
	virtual XTPoint<int> GetDrawPoint() const { return m_drawRect.GetCenter(); }	// 0x034
	virtual XTPoint<int> SetDrawPoint(XTPoint<int> p)
	{
		m_drawRect.SetCenter(p);
		SetDirty(true);
		return p;
	}
	virtual XTPoint<int> GetHoldPoint() const { return m_drawRect.GetCenter(); }	// 0x03c
	virtual XTPoint<int> SetHoldPoint(XTPoint<int> p) { XTPoint<int> d = GetDrawPoint() - GetHoldPoint(); m_drawRect.SetCenter(MakePoint(p.x + d.x, p.y + d.y)); SetDirty(true); return p; }	// one source line, as recorded
	virtual bool SetDirty(bool dirty)
	{
		if (dirty) {
			m_isDirty = true;
			m_isMoved = true;
		} else
			m_isMoved = true;
		return dirty;
	}
	virtual const XTRect<int, long> &SetDirty(const XTRect<int, long> &rect, bool dirty)
	{
		if (dirty)
			m_isDirty = true;
		return m_dirty.RealAppend(rect);
	}
	virtual const XRegion &SetDirty(const XRegion &region, bool dirty)
	{
		if (dirty)
			m_isDirty = true;
		for (int i = 0; i < region.GetN(); i++)
			m_dirty.RealAppend(region[i]);
		return region;
	}
	virtual void SetClean();	// 0x050
	virtual bool GetIsBefore(XSprite &other) { return GetDrawRect().bottom > other.GetDrawRect().bottom; }	// 0x054
	virtual bool GetIsBehind(XSprite &other) { return GetDrawRect().bottom < other.GetDrawRect().bottom; }	// 0x058
	virtual bool GetShouldIDoHorizon() const { return false; }	// 0x05c
	virtual bool GetMustIDoHorizon() const { return false; }	// 0x060
	virtual bool GetShouldIDoFootprints() const { return false; }	// 0x064
	virtual bool GetShouldIBeDeleted() const { return m_shouldIBeDeleted; }	// 0x068
	virtual bool SetShouldIBeDeleted(bool b)
	{
		m_shouldIBeDeleted = b;
		return b;
	}
	virtual void DrawStacked(XDrawPort *, EStackDraw);	// 0x070
	virtual void Draw(XTRect<int, long> *, XTRect<int, long> *, XDrawPort *, EStackDraw) = 0;	// 0x074
	virtual void DebugDump() { }	// 0x078
	virtual ScriptSprite *Clone(bool) const { return 0; }	// 0x07c
	virtual void RestoreFromClone(const XSprite *) { }	// 0x080
	XSprite();
	void CloneCopy(const XSprite &);
	void FixStage();

	bool m_134;	// 0x0134
	bool m_135;	// 0x0135
	bool m_136;	// 0x0136
	bool m_isDirty;	// 0x0137
	int m_138;	// 0x0138
	bool m_isMoved;	// 0x013c
	bool m_13d;	// 0x013d
	XTRect<int, long> m_drawRect;	// 0x0140
	XTRect<int, long> m_oldRect;	// 0x0150
	XRegion m_dirty;	// 0x0160
	XRegion m_oldDirty;	// 0x0194
	bool m_shouldIBeDeleted;	// 0x01c8
};

#endif
