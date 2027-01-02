// Which sprites are meant when a host is asked for some.
#include "PetzCommon.h"
#include "Traits.h"
#include "Affinity.h"
#include "Match.h"
#include "PetSprite.h"

AlpoSprite *Match::ScreenAlpo(AlpoSprite *sprite) const
{
	if (!sprite || sprite->GetShouldIBeDeleted())
		return 0;
	if (m_match == eMatchNone)
		return Test(sprite, 0) ? 0 : sprite;
	return Test(sprite, 0) ? sprite : 0;
}

int Match::ScreenList(pfvector<AlpoSprite *, const char *> &list, bool keepPlaces) const
{
	if (list.GetSize()) {
		if (keepPlaces) {
			for (int i = 0; i < list.GetSize(); i++)
				list[i] = ScreenAlpo(list[i]);
		} else {
			pfvector<AlpoSprite *, const char *> found(list.GetSize());
			for (int i = 0; i < list.GetSize(); i++)
				if (ScreenAlpo(list[i]))
					found.Append(list[i]);
			list = found;
		}
		return list.GetSize();
	}
	return 0;
}

int Match::ScreenList(pfvector<XTSmartPtr<AlpoSprite *>, const char *> &list, bool keepPlaces) const
{
	if (list.GetSize()) {
		if (keepPlaces) {
			for (int i = 0; i < list.GetSize(); i++)
				list[i] = ScreenAlpo(list[i]);
		} else {
			pfvector<XTSmartPtr<AlpoSprite *>, const char *> found(list.GetSize());
			for (int i = 0; i < list.GetSize(); i++)
				if (ScreenAlpo(list[i]))
					found.Append(list[i]);
			list = found;
		}
		return list.GetSize();
	}
	return 0;
}

int Match::ScreenList(const pfvector<AlpoSprite *, const char *> &from, pfvector<AlpoSprite *, const char *> &to, bool keepPlaces) const
{
	if (from.GetSize()) {
		int size = max(to.GetSize() * 2, to.GetSize() + from.GetSize());
		if (size > to.m_allocated)
			to.SetSize(size);
		int i;
		if (keepPlaces) {
			for (i = 0; i < from.GetSize(); i++) {
				if (ScreenAlpo(from[i]))
					to.Append(from[i]);
				else
					to.Append(0);
			}
			return from.GetSize();
		}
		int count = 0;
		for (i = 0; i < from.GetSize(); i++)
			if (ScreenAlpo(from[i])) {
				to.Append(from[i]);
				count++;
			}
		return count;
	}
	return 0;
}

int Match::ScreenList(const pfvector<AlpoSprite *, const char *> &from, pfvector<XTSmartPtr<AlpoSprite *>, const char *> &to, bool keepPlaces) const
{
	if (from.GetSize()) {
		int size = max(to.GetSize() * 2, to.GetSize() + from.GetSize());
		if (size > to.m_allocated)
			to.SetSize(size);
		int i;
		if (keepPlaces) {
			for (i = 0; i < from.m_size; i++) {
				if (ScreenAlpo(from[i]))
					to.Append(from[i]);
				else
					to.Append(XTSmartPtr<AlpoSprite *>());
			}
			return from.GetSize();
		}
		int count = 0;
		for (i = 0; i < from.GetSize(); i++)
			if (ScreenAlpo(from[i])) {
				to.Append(from[i]);
				count++;
			}
		return count;
	}
	return 0;
}

int Match::ScreenList(const pfvector<XTSmartPtr<AlpoSprite *>, const char *> &from, pfvector<AlpoSprite *, const char *> &to, bool keepPlaces) const
{
	if (from.GetSize()) {
		int size = max(to.GetSize() * 2, to.GetSize() + from.GetSize());
		if (size > to.m_allocated)
			to.SetSize(size);
		int i;
		if (keepPlaces) {
			for (i = 0; i < from.m_size; i++) {
				if (ScreenAlpo(from[i]))
					to.Append(from[i]);
				else
					to.Append(0);
			}
			return from.GetSize();
		}
		int count = 0;
		for (i = 0; i < from.m_size; i++)
			if (ScreenAlpo(from[i])) {
				to.Append(from[i]);
				count++;
			}
		return count;
	}
	return 0;
}

int Match::ScreenList(const pfvector<XTSmartPtr<AlpoSprite *>, const char *> &from, pfvector<XTSmartPtr<AlpoSprite *>, const char *> &to, bool keepPlaces) const
{
	if (from.GetSize()) {
		int size = max(to.GetSize() * 2, to.GetSize() + from.GetSize());
		if (size > to.m_allocated)
			to.SetSize(size);
		int i;
		if (keepPlaces) {
			for (i = 0; i < from.GetSize(); i++) {
				if (ScreenAlpo(from[i]))
					to.Append(from[i]);
				else
					to.Append(XTSmartPtr<AlpoSprite *>());
			}
			return from.GetSize();
		}
		int count = 0;
		for (i = 0; i < from.GetSize(); i++)
			if (ScreenAlpo(from[i])) {
				to.Append(from[i]);
				count++;
			}
		return count;
	}
	return 0;
}

int Match::CountMatch(const pfvector<AlpoSprite *, const char *> &list) const
{
	if (list.GetSize()) {
		int count = 0;
		for (int i = 0; i < list.GetSize(); i++)
			if (ScreenAlpo(list[i]))
				count++;
		return count;
	}
	return 0;
}

int Match::CountMatch(const pfvector<XTSmartPtr<AlpoSprite *>, const char *> &list) const
{
	if (list.GetSize()) {
		int count = 0;
		for (int i = 0; i < list.GetSize(); i++)
			if (ScreenAlpo(list[i]))
				count++;
		return count;
	}
	return 0;
}

AlpoSprite *ManyMatch::ScreenAlpo(AlpoSprite *sprite) const
{
	int n = GetTestSize();
	int i;
	if (!sprite || sprite->GetShouldIBeDeleted())
		return 0;
	switch (m_match) {
	case eMatchAll:
		for (i = 0; i < n; i++)
			if (!Test(sprite, i))
				return 0;
		return sprite;
	case eMatchAny:
		for (i = 0; i < n; i++)
			if (Test(sprite, i))
				return sprite;
		return 0;
	case eMatchNone:
		for (i = 0; i < n; i++)
			if (Test(sprite, i))
				return 0;
		return sprite;
	}
	return 0;
}

Match *MaxiMatch::Clone() const
{
	MaxiMatch *copy = new MaxiMatch;
	for (int i = 0; i < m_matches.m_size; i++)
		copy->Append(*m_matches[i]->Clone());	// one copy too many
	return copy;
}

bool AdjMatch::Test(AlpoSprite *sprite, int i) const
{
	switch (m_tests[i]) {
	case eTestEqual:
		return sprite->GetAdjValue(m_adjs[i]) == m_values[i];
	case eTestAtLeast:
		return sprite->GetAdjValue(m_adjs[i]) >= m_values[i];
	case eTestAtMost:
		return sprite->GetAdjValue(m_adjs[i]) <= m_values[i];
	case eTestNotEqual:
		return sprite->GetAdjValue(m_adjs[i]) != m_values[i];
	case eTestNear:
		return abs(sprite->GetAdjValue(m_adjs[i]) - m_values[i]) < 10;
	case eTestAbout:
		return abs(sprite->GetAdjValue(m_adjs[i]) - m_values[i]) < 20;
	}
	return false;
}

bool GUIDMatch::Test(AlpoSprite *sprite, int i) const
{
	return sprite->m_loadInfo.m_id == m_ids[i];
}

bool LiveMatch::Test(AlpoSprite *sprite, int) const
{
	return sprite->GetIsPetz() && m_index == ((PetSprite *)sprite)->GetMyAdoptedPetIndex(true);
}
