// The scene: puts the background and the sprites together, where something has changed, and shows it.
#include "PetzCommon.h"
#include "XDrawPort.h"
#include "XStage.h"
#include "Filmstrip.h"
#include "AlpoSprite.h"
#include "ShlGlobals.h"

static const int cMaxCircleDiameter = 128;	// guessed that it stands here and not in a header
static inline int Pad4(const int &n) { return (n + 3) & ~3; }	// guessed

// How far a sprite may reach over the edge of the picture without being cut off.
static const int c_XStage_MaxBallSize = Pad4(cMaxCircleDiameter);

XStage *g_Stage = 0;

XStage::XStage()
{
	m_0004 = 0;
	m_0008 = 0;
	m_000c = 0;
	m_0010 = true;
	m_0011 = true;
	m_0014.Clear();
	m_0048.Clear();
	m_00b0 = 0xf4;
	m_00b4 = false;
}

XStage::~XStage()
{
	SafeDelete(m_000c);
	SafeDelete(m_0008);
	// guessed: two of the three through SafeDelete and one written out is what the compiler's choices demand
	if (m_0004) { delete m_0004; m_0004 = 0; }
}

void XStage::InitStage(bool save, bool draw)
{
	XTRect<int, long> r;
	r = g_ShlGlobals->m_288;
	SafeDelete(m_0008);
	if (save) {
		int depth;
		bool b1, b2;
		if (g_ShlGlobals->m_shellMode != 3 && g_ShlGlobals->m_shellMode != 5) {
			depth = 8;
			b1 = true;
			b2 = true;
		} else {
			depth = g_ShlGlobals->m_screenDepth;
			b1 = g_ShlGlobals->m_shellMode != 5;
			b2 = false;
		}
		m_0008 = new XDrawPort;
		m_0008->XInitPort(&r, depth, false, b1, b2);
	}
	SafeDelete(m_000c);
	if (draw) {
		r.Size(c_XStage_MaxBallSize, c_XStage_MaxBallSize);
		m_000c = new XDrawPort;
		m_000c->XInitPort(&r, 8, true, true, true);
	}
	m_0010 = true;
}

void XStage::RedoStage()
{
	InitStage(m_0008 != 0, m_000c != 0);
}

void XStage::FillStage(EShlMode mode)
{
	m_0011 = true;
	if (mode == 3)
		XDrawPort::theirScreenDrawPort->XCopyBits(m_0008, &g_ShlGlobals->m_288, &g_ShlGlobals->m_288, (BrushType)0);
}

void XStage::LoadTilePort(Filmstrip &film, bool)
{
	KillTilePort();
	XTRect<int, long> r;
	r = film.GetBounds((short)0);
	r.ZeroBase();
	XTRect<int, long> whole;
	int width = Width(r);
	int height = Height(r);
	whole.Set(0, 0, (256 / width + 1) * width, (256 / height + 1) * height);
	m_0004 = new XDrawPort;
	m_0004->XInitPort(&whole, 8, false, true, false);
	while (r.top < whole.bottom) {
		while (r.left < whole.right) {
			film.DrawFilmstripImage(0, m_0004, &r, 0, -1, false);
			r.Offset(Width(r), 0);
		}
		r.Offset(-r.left, Height(r));
	}
	m_0010 = true;
}

void XStage::KillTilePort()
{
	SafeDelete(m_0004);
}

// guessed: cuts off what of a place lies outside, and as much of where it is copied from
static inline void ClipBoth(XTRect<int, long> &to, XTRect<int, long> &from, const XTRect<int, long> &rect)
{
	if (to.left < rect.left) {
		from.left += rect.left - to.left;
		to.left = rect.left;
	}
	if (to.top < rect.top) {
		from.top += rect.top - to.top;
		to.top = rect.top;
	}
	if (to.right > rect.right) {
		from.right += rect.right - to.right;
		to.right = rect.right;
	}
	if (to.bottom > rect.bottom) {
		from.bottom += rect.bottom - to.bottom;
		to.bottom = rect.bottom;
	}
}

const XTRect<int, long> &XStage::CopyTilePort(XDrawPort &port, const XTRect<int, long> &rect)
{
	XTRect<int, long> bounds;
	bounds = m_0004->GetBounds();
	int width = Width(bounds);
	int height = Height(bounds);
	int left = rect.left / width * width - g_ShlGlobals->m_2bc.x;
	int top = rect.top / height * height - g_ShlGlobals->m_2bc.y;
	XTRect<int, long> place;
	place.Set(left, top, left + width, top + height);
	while (place.top < rect.bottom) {
		while (place.left < rect.right) {
			XTRect<int, long> from;
			from = m_0004->GetBounds();
			XTRect<int, long> to;
			to = place;
			ClipBoth(to, from, rect);
			m_0004->XCopyBits(&port, &from, &to, (BrushType)0);
			place.Offset(Width(place), 0);
		}
		place.Offset(left - place.left, Height(place));
	}
	return rect;
}

const XTRect<int, long> &XStage::CopySavePort(XDrawPort &port, const XTRect<int, long> &rect)
{
	if (m_00b4)
		port.XFillRect(rect, m_00b0);
	else
		m_0008->XCopyBits(&port, &rect, &rect, (BrushType)0);
	return rect;
}

const XTRect<int, long> &XStage::FillSavePort(const XTRect<int, long> &rect)
{
	if (m_0004 && !m_00b4)
		CopyTilePort(*m_0008, rect);
	else if (g_ShlGlobals->m_shellMode != 3)
		m_0008->XFillRect(rect, m_00b0);
	return rect;
}

const XTRect<int, long> &XStage::FillDrawPort(const XTRect<int, long> &rect)
{
	if (m_0008 && !m_00b4)
		CopySavePort(*m_000c, rect);
	else if (m_0004 && !m_00b4)
		CopyTilePort(*m_000c, rect);
	else
		m_000c->XFillRect(rect, m_00b0);
	return rect;
}

void XStage::DrawSprites(const pfvector<AlpoSprite *, char const *> &sprites)
{
	int i;
	m_000c->SetOrigin(c_XStage_MaxBallSize, c_XStage_MaxBallSize);
	for (i = 0; i < sprites.m_size; i++) {
		if (sprites[i]->m_drawRect != sprites[i]->m_oldRect)
			sprites[i]->m_oldDirty.RealAppend(sprites[i]->m_oldRect);
		if (sprites[i]->m_138 || sprites[i]->m_isMoved)
			sprites[i]->m_dirty.RealAppend(sprites[i]->m_drawRect);
	}
	if (m_0010) {
		m_0010 = false;
		m_0011 = true;
		if (m_0008) {
			m_0014.Clear();
			m_0014.RealAppend(m_0008->GetBounds());
			m_007c.Clear();
			m_007c.RealAppend(m_0008->GetBounds());
		}
	} else {
		m_007c.Clear();
		for (i = 0; i < sprites.m_size; i++) {
			if (sprites[i]->m_isDirty && sprites[i]->m_136) {
				m_0014.RealAppend(sprites[i]->m_oldDirty);
				m_0014.RealAppend(sprites[i]->m_dirty);
				if (sprites[i]->m_13d) {
					m_007c.RealAppend(sprites[i]->m_oldDirty);
					m_007c.RealAppend(sprites[i]->m_dirty);
				}
			}
		}
	}
	if (m_0014.GetN() && m_0008) {
		for (i = 0; i < m_007c.GetN(); i++)
			FillSavePort(m_007c[i]);
		for (i = 0; i < sprites.m_size; i++)
			if (sprites[i]->m_136)
				Draw(sprites[i], m_0008, m_0014);
	}
	if (m_0011) {
		m_0011 = false;
		m_0048.Clear();
		m_0048.RealAppend(g_ShlGlobals->m_screen);
		m_007c.Clear();
		m_007c.RealAppend(g_ShlGlobals->m_screen);
	} else {
		m_0048.RealAppend(m_0014);
		m_007c.Clear();
		m_007c.RealAppend(m_0048);
		for (i = 0; i < sprites.m_size; i++) {
			if (sprites[i]->m_isDirty) {
				m_0048.RealAppend(sprites[i]->m_oldDirty);
				m_0048.RealAppend(sprites[i]->m_dirty);
				if (sprites[i]->m_13d) {
					m_007c.RealAppend(sprites[i]->m_oldDirty);
					m_007c.RealAppend(sprites[i]->m_dirty);
				}
			}
		}
	}
	if (m_0048.GetN()) {
		for (i = 0; i < m_007c.GetN(); i++)
			FillDrawPort(m_007c[i]);
		for (i = 0; i < sprites.m_size; i++)
			if (!sprites[i]->m_136)
				Draw(sprites[i], m_000c, m_0048);
		for (i = 0; i < m_0048.GetN(); i++)
			m_000c->XCopyBits(XDrawPort::theirScreenDrawPort, &m_0048[i], &m_0048[i], (BrushType)0);
	}
	SetClean();
}

void *XStage::DrawPicture(const pfvector<AlpoSprite *, char const *> &sprites, const XTRect<int, long> &rect, const bool &screen)
{
	if (screen) {
		XTPoint<int> corner;
		corner.x = rect.left;
		corner.y = rect.top;
		ClientToScreen(g_ShlGlobals->m_window, (POINT *)&corner);
		XTRect<int, long> r;
		r.Set(corner.x, corner.y, corner.x + Width(rect), corner.y + Height(rect));
		XTRect<int, long> client;
		GetClientRect(g_ShlGlobals->m_window, (RECT *)&client);
		XTPoint<int> tl;
		tl.x = client.left;
		tl.y = client.top;
		ClientToScreen(g_ShlGlobals->m_window, (POINT *)&tl);
		XTPoint<int> br;
		br.x = client.right;
		br.y = client.bottom;
		ClientToScreen(g_ShlGlobals->m_window, (POINT *)&br);
		if (r.left < tl.x)
			r.left = tl.x;
		else if (r.left > br.x)
			r.left = br.x;
		if (r.top < tl.y)
			r.top = tl.y;
		else if (r.top > br.y)
			r.top = br.y;
		if (r.right > br.x)
			r.right = br.x;
		else if (r.right < tl.x)
			r.right = tl.x;
		if (r.bottom > br.y)
			r.bottom = br.y;
		else if (r.bottom < tl.y)
			r.bottom = tl.y;
		return XDrawPort::MakePictureFromRect(r);
	}
	m_000c->SetOrigin(-rect.left, -rect.top);
	m_000c->XFillRect(rect, 0xf5);
	for (int i = 0; i < sprites.m_size; i++)
		sprites[i]->Draw(&sprites[i]->m_drawRect, &sprites[i]->m_drawRect, m_000c, (EStackDraw)0);
	void *picture = m_000c->MakePictureFromBuffer(rect);
	m_000c->SetOrigin(c_XStage_MaxBallSize, c_XStage_MaxBallSize);
	return picture;
}

// guessed
static inline long Area(const XTRect<int, long> &r) { return Height(r) * Width(r); }

// Measures what the drawing costs, with rectangles by chance in place of sprites that move and that stand still.
void XStage::DrawProfile(int moving, int still, int frames)
{
	XRegion region;
	pfvector<XTRect<int, long>, const char *> old(moving);
	pfvector<XTRect<int, long>, const char *> now(moving);
	pfvector<XTRect<int, long>, const char *> standing(still);
	pfvector<unsigned long, const char *> times(frames);
	int blits = 0;
	int pixels = 0;
	int i, x, y;
	XTRect<int, long> r;
	for (int frame = 0; frame <= frames; frame++) {
		region.Clear();
		old.SetNull();
		now.SetNull();
		standing.SetNull();
		for (i = 0; i < moving; i++) {
			x = Random() % (Width(g_ShlGlobals->m_screen) - 205);
			y = Random() % (Height(g_ShlGlobals->m_screen) - 205);
			r = XTRect<int, long>().Set(x, y, x + Random() % 200 + 5, y + Random() % 200 + 5);
			old.Append(r);
			x = Random() % (Width(g_ShlGlobals->m_screen) - 205);
			y = Random() % (Height(g_ShlGlobals->m_screen) - 205);
			r = XTRect<int, long>().Set(x, y, x + Random() % 200 + 5, y + Random() % 200 + 5);
			now.Append(r);
		}
		for (i = 0; i < still; i++) {
			x = Random() % (Width(g_ShlGlobals->m_screen) - 205);
			y = Random() % (Height(g_ShlGlobals->m_screen) - 205);
			r = XTRect<int, long>().Set(x, y, x + Random() % 200 + 5, y + Random() % 200 + 5);
			standing.Append(r);
		}
		times.Append(timeGetTime());
		for (i = 0; i < moving; i++) {
			region.RealAppend(old[i]);
			region.RealAppend(now[i]);
		}
		for (i = 0; i < region.GetN(); i++) {
			FillDrawPort(region[i]);
			blits++;
			pixels += Area(region[i]);
		}
		for (i = 0; i < moving; i++) {
			FillDrawPort(now[i]);
			blits++;
			pixels += Area(now[i]);
		}
		for (i = 0; i < still; i++) {
			for (int j = 0; j < region.GetN(); j++) {
				if (!r.Isect(standing[i], region[j]).IsNull()) {
					FillDrawPort(r);
					blits++;
					pixels += Area(r);
				}
			}
		}
		for (i = 0; i < region.GetN(); i++) {
			m_000c->XCopyBits(XDrawPort::theirScreenDrawPort, &region[i], &region[i], (BrushType)0);
			blits++;
			pixels += Area(region[i]);
		}
		times[times.GetSize() - 1] = timeGetTime() - times[times.GetSize() - 1];
		for (i = 0; i < moving; i++) {
			XDrawPort::theirScreenDrawPort->XFrameRect(&old[i], 0xfc);
			XDrawPort::theirScreenDrawPort->XFrameRect(&now[i], 0xfa);
		}
		for (i = 0; i < still; i++)
			XDrawPort::theirScreenDrawPort->XFrameRect(&standing[i], 0xfb);
		for (i = 0; i < region.GetN(); i++)
			XDrawPort::theirScreenDrawPort->XFrameRect(&region[i], 0xf9);
	}
	unsigned long total = 0;
	for (i = 0; i < frames; i++)
		total += times[i];
	total /= frames;
	dprintf("Stage's Sprite Drawing Profiler:");
	dprintf("    Frames:       %d", frames);
	dprintf("    Average Time: %d", total);
	dprintf("    Total Blits:  %d", blits);
	dprintf("    Total Pixels: %d\n", pixels);
}

void XStage::Draw(XSprite *sprite, XDrawPort *port, XRegion &region)
{
	XTRect<int, long> whole;
	whole.SetNull();
	whole.Accumulate(sprite->m_drawRect);
	whole.Accumulate(sprite->m_dirty.m_bounds);
	if (sprite->m_isMoved)
		sprite->Draw(&whole, &sprite->m_drawRect, port, (EStackDraw)0);
	else {
		for (int i = 0; i < region.GetN(); i++) {
			XTRect<int, long> r;
			if (!r.Isect(whole, region[i]).IsNull()) {
				if (sprite->m_138 || r == whole) {
					sprite->Draw(&whole, &sprite->m_drawRect, port, (EStackDraw)0);
					break;
				}
				sprite->Draw(&r, &sprite->m_drawRect, port, (EStackDraw)0);
			}
		}
	}
	sprite->SetClean();
}
