#include "PetzCommon.h"
#include "AlpoSprite.h"

Ledge::Ledge(const XTRect<int, long> &bounds, bool b28, bool petsAllowed)
	: m_bounds(bounds), m_28(b28), m_petsAllowed(petsAllowed), m_2c(0)
{
}

void Ledge::SetPetsAllowed(bool allowed)
{
	m_petsAllowed = allowed;
}

const XTRect<int, long> &Ledge::SetBounds(const XTRect<int, long> &bounds)
{
	if (!(m_bounds == bounds)) {
		m_bounds = bounds;
		NotifyInterestedSprites();
	}
	return m_bounds;
}

void Ledge::NotifyInterestedSprites() const
{
	for (int i = 0; i < m_interested.GetSize(); i++) {
		if (m_interested.m_data[i])
			m_interested.m_data[i]->FixLedgeMove(*this);
	}
}
