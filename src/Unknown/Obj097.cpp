// Personality, AssociationMatrix, the descriptors and their keys. The name of the file is not known.
#include "PetzCommon.h"
#include "XStruct.h"
#include "Sprites.h"
#include "Affinity.h"
#include "NullString.h"
#include "Personality.h"
#include "Goal.h"
#include "Genome.h"
#include "Oberon.h"
#include "SBehaviorRegistry.h"

const int AssociationMatrix::cMaxAssociation = 100;
const int AssociationMatrix::cNoAssociation = 0;

// guessed name and place: what a goal is known by in the matrix, 20000 without a goal
static inline short GetGoalClassID(int goal)
{
	if (goal != -1)
		return SBehaviorRegistry::GetGoal(goal)->GetNumber();
	return 20000;
}

// guessed name and place: the first one on screen of this class
static inline AlpoSprite *FindSpriteOfClass(short classID)
{
	for (int i = 0; i < g_Oberon.m_sprites.GetSize(); i++)
		if (g_Oberon.m_sprites[i]->GetClassID() == classID)
			return g_Oberon.m_sprites[i];
	return 0;
}

Personality::Personality()
{
}

Personality::Personality(const XTSmartPtr<AlpoSprite *> &sprite) : m_sprite(sprite)
{
	DataValue value = GetGoalAttitudes()->m_values[10];
	m_relaxTime = value.GetValue() + 10;
}

// nothing is copied
Personality::Personality(const Personality &)
{
}

Personality::~Personality() {}

AssociationMatrix *Personality::GetMatrix() const
{
	return ((PetSprite *)(AlpoSprite *)m_sprite)->m_petzInfo->m_5bb7c;
}

SpriteDescriptor *Personality::GetSpriteAttitudes() const
{
	return ((PetSprite *)(AlpoSprite *)m_sprite)->m_petzInfo->m_5bb80;
}

GoalDescriptor *Personality::GetGoalAttitudes() const
{
	return ((PetSprite *)(AlpoSprite *)m_sprite)->m_petzInfo->m_5bb84;
}

void Personality::ForgetAboutSprite(const XTSmartPtr<AlpoSprite *> &sprite)
{
	if (sprite)
		GetMatrix()->DeleteSpriteKey(SpriteIdentifier(sprite));
}

void Personality::ForgetAboutSprite(const SpriteIdentifier &sprite)
{
	GetMatrix()->DeleteSpriteKey(sprite);
}

int Personality::GetAttitudeTowardsSprite(const XTSmartPtr<AlpoSprite *> &sprite) const
{
	XTimestamp time;
	return GetAttitudeTowardsSprite(sprite, time);
}

int Personality::GetAttitudeTowardsSprite(const XTSmartPtr<AlpoSprite *> &sprite, XTimestamp &time) const
{
	if (sprite == g_EmptySprite || !sprite)
		return Allele::cMidDataValueValue;
	int attitude = sprite->IsThisAPet(sprite) ? Allele::cMidDataValueValue
		: GetSpriteAttitudes()->Similarity(SpriteDescriptor(sprite));
	int learned = GetMatrix()->GetAssociation(sprite, time);
	return CalcAttitudeTowardsSprite(attitude, learned);
}

int Personality::GetAttitudeTowardsGoal(const GoalToken &goal) const
{
	XTimestamp time;
	return GetAttitudeTowardsGoal(goal, time);
}

int Personality::GetAttitudeTowardsGoal(const GoalToken &goal, XTimestamp &time) const
{
	int attitude = GetGoalAttitudes()->Similarity(GoalDescriptor(goal));
	return CalcAttitudeTowardsGoal(attitude, GetMatrix()->GetAssociation(goal, time));
}

// the one it likes best, of those on screen that are of this type; no pets, and none of the kinds 3 and 5
AlpoSprite *Personality::GetFavoriteSprite(EType type) const
{
	AlpoSprite *favorite = 0;
	int best = 0;
	AssociationMatrix *matrix = GetMatrix();
	for (int i = 0; i < matrix->m_spriteKeys.GetSize(); i++) {
		AlpoSprite *sprite = dynamic_cast<AlpoSprite *>(FindSpriteOfClass(matrix->m_spriteKeys[i].m_sprite.m_id));
		if (sprite && !sprite->IsThisAPet(sprite) && sprite->GetAdjValue((EAdj)0) == type
			&& sprite->GetAdjValue((EAdj)2) != 5 && sprite->GetAdjValue((EAdj)2) != 3) {
			int attitude = GetAttitudeTowardsSprite(sprite);
			if (attitude > best) {
				best = attitude;
				favorite = sprite;
			}
		}
	}
	return favorite;
}

bool Personality::DoIKnowOfSprite(const XTSmartPtr<AlpoSprite *> &sprite) const
{
	if (sprite) {
		AssociationMatrix *matrix = GetMatrix();
		for (int i = 0; i < matrix->m_spriteKeys.GetSize(); i++) {
			if (sprite->IsThisAPet(sprite)) {
				if (matrix->m_spriteKeys[i].m_sprite.m_guid == sprite->m_loadInfo.m_guid)
					return true;
			} else {
				short classID = matrix->m_spriteKeys[i].m_sprite.m_id;
				if (classID == sprite->GetClassID())
					return true;
			}
		}
	}
	return false;
}

void Personality::LearnAboutSprite(const XTSmartPtr<AlpoSprite *> &sprite)
{
	if (sprite && sprite != g_EmptySprite && !DoIKnowOfSprite(sprite)) {
		GoalToken token(-1, 0, sprite, m_sprite, -1, -1, -1);
		GetMatrix()->ReinforceAssociation(sprite, 20000, 0);
	}
}

int Personality::CalcAttitudeTowardsSprite(int inborn, int learned)
{
	int attitude = inborn + learned;
	if (attitude > 100)
		attitude = 100;
	else if (attitude < 0)
		attitude = 0;
	return attitude;
}

void Personality::GetBehavioralAttitude(int index, DataValue &value) const
{
	const GoalDescriptor *attitudes;
	value = (attitudes = GetGoalAttitudes()) ? attitudes->m_values[index] : DataValue(50, 0);
}

void Personality::GetSpriteAttitude(int index, DataValue &value) const
{
	value = GetSpriteAttitudes()->m_values[index];
}

void Personality::SetSpriteAttitude(int index, const DataValue &value)
{
	GetSpriteAttitudes()->m_values[index] = value;
}

int Personality::CalcAttitudeTowardsGoal(int inborn, int learned)
{
	int attitude = inborn + learned;
	if (attitude > 100)
		attitude = 100;
	else if (attitude < 0)
		attitude = 0;
	return attitude;
}

int Personality::CalcReinforcementStrength(bool positive, bool weak)
{
	DataValue value = GetGoalAttitudes()->m_values[10];
	int strength = weak ? 1 : value.GetValue() / 25 + 1;
	if (!positive)
		strength = -strength;
	return strength;
}

void Personality::RelaxAssociations()
{
	if (XTimestamp().SecondsSince(m_relaxed) > m_relaxTime) {
		GetMatrix()->RelaxAssociations();
		m_relaxed = XTimestamp();
	}
}

void Personality::ReinforceAssociation(const GoalToken &goal, bool positive, bool weak)
{
	GoalToken token(goal);
	if (token.m_first && (token.m_first == g_EmptySprite || token.m_first->m_loadInfo.m_id == m_sprite->m_loadInfo.m_id))
		token.m_first = 0;
	short goalID = GetGoalClassID(token.m_index);
	GetMatrix()->ReinforceAssociation(token.m_first, goalID, CalcReinforcementStrength(positive, weak));
	if (token.m_second && (token.m_second == g_EmptySprite || token.m_second->m_loadInfo.m_id == m_sprite->m_loadInfo.m_id))
		token.m_second = 0;
	goalID = GetGoalClassID(token.m_index);
	GetMatrix()->ReinforceAssociation(token.m_second, goalID, CalcReinforcementStrength(positive, weak));
}

bool Personality::GetAffinity(const XGUID &guid, AffinityDescriptor &affinity) const
{
	return GetMatrix()->GetAffinity(guid, affinity);
}

void Personality::SetAffinity(const XGUID &guid, const AffinityDescriptor &affinity)
{
	GetMatrix()->SetAffinity(guid, affinity);
}

void Personality::SetTemporaryAffinity(const XGUID &guid, const AffinityDescriptor &affinity)
{
	GetMatrix()->SetTemporaryAffinity(guid, affinity);
}

void Personality::ResetAffinity(const XGUID &guid, const AffinityDescriptor &affinity)
{
	GetMatrix()->ResetAffinity(guid, affinity);
}

void Personality::PrintAssociationMatrix() {}

void Personality::PrintAttitudes() {}

bool Personality::IsAfraidOf(const XTSmartPtr<AlpoSprite *> &sprite) const
{
	XTimestamp attitudeTime, associationTime;
	return GetAttitudeTowardsSprite(sprite, associationTime) < 50
		&& GetMatrix()->GetAssociation(sprite, attitudeTime) < -25;
}

bool Personality::IsAttractedTo(const XTSmartPtr<AlpoSprite *> &sprite) const
{
	XTimestamp attitudeTime, associationTime;
	return GetAttitudeTowardsSprite(sprite, associationTime) > 50
		&& GetMatrix()->GetAssociation(sprite, attitudeTime) > 25;
}

int Personality::MatchAttitude(const DataValue &value, int index) const
{
	DataValue mine = GetGoalAttitudes()->m_values[index];
	return mine.Overlap(value);
}

int Personality::MatchAttitude(const DataValue &value, const XTSmartPtr<AlpoSprite *> &sprite) const
{
	DataValue mine(GetAttitudeTowardsSprite(sprite), 0);
	return mine.Overlap(value);
}

AssociationMatrix::AssociationMatrix()
{
}

AssociationMatrix::AssociationMatrix(const AssociationMatrix &other)
	: m_spriteKeys(other.m_spriteKeys), m_goalKeys(other.m_goalKeys), m_associations(other.m_associations),
	m_times(other.m_times), m_affinities(other.m_affinities)
{
}

AssociationMatrix::~AssociationMatrix()
{
}

void AssociationMatrix::Load(const P2AttitudeType &) {}

void AssociationMatrix::ReinforceAssociation(XTSmartPtr<AlpoSprite *> sprite, short goal, int strength)
{
	int spriteKey;
	{
		SpriteIdentifier identifier;
		if (sprite)
			identifier = SpriteIdentifier(sprite->IsThisAPet(sprite) ? sprite->m_loadInfo.m_guid : XGUID(), sprite->GetClassID());
		spriteKey = LookUpSpriteKey(identifier);
		if (spriteKey < 0) {
			spriteKey = m_spriteKeys.GetSize();
			m_spriteKeys.Append(SpriteKey(identifier));
		}
	}
	int goalKey = LookUpGoalKey(goal);
	if (goalKey < 0) {
		goalKey = m_goalKeys.GetSize();
		m_goalKeys.Append(GoalKey(goal));
	}
	int found;
	if (m_spriteKeys[spriteKey].FindIntersection(m_goalKeys[goalKey], found)) {
		m_associations[found] += strength;
		if (m_associations[found] < -100)
			m_associations[found] = -100;
		else if (m_associations[found] > 100)
			m_associations[found] = 100;
		m_times[found] = XTimestamp();
	} else {
		m_spriteKeys[spriteKey].Append(m_associations.GetSize());
		m_goalKeys[goalKey].Append(m_associations.GetSize());
		if (strength < -100)
			strength = -100;
		else if (strength > 100)
			strength = 100;
		m_associations.Append(strength);
		m_times.AppendAllocate() = XTimestamp();
	}
}

void AssociationMatrix::RelaxAssociations()
{
	for (int i = 0; i < m_associations.GetSize(); i++)
		if (m_associations[i] < 0)
			m_associations[i]++;
}

bool AssociationMatrix::GetAffinity(const XGUID &guid, AffinityDescriptor &affinity) const
{
	for (int i = 0; i < m_affinities.GetSize(); i++)
		if (m_affinities[i].m_guid == guid) {
			m_affinities[i].GetRelations(affinity);
			return true;
		}
	affinity = AffinityDescriptor();
	return false;
}

void AssociationMatrix::SetAffinity(const XGUID &guid, const AffinityDescriptor &affinity)
{
	for (int i = 0; i < m_affinities.GetSize(); i++)
		if (m_affinities[i].m_guid == guid) {
			m_affinities[i].SetRelations(affinity);
			return;
		}
	m_affinities.Append(One2OneDescriptor(affinity, guid));
}

void AssociationMatrix::SetTemporaryAffinity(const XGUID &guid, const AffinityDescriptor &affinity)
{
	for (int i = 0; i < m_affinities.GetSize(); i++)
		if (m_affinities[i].m_guid == guid) {
			m_affinities[i].SetTemporaryRelations(affinity);
			return;
		}
}

void AssociationMatrix::ResetAffinity(const XGUID &guid, const AffinityDescriptor &affinity)
{
	for (int i = 0; i < m_affinities.GetSize(); i++)
		if (m_affinities[i].m_guid == guid) {
			m_affinities[i].ResetRelations(affinity);
			return;
		}
}

int AssociationMatrix::LookUpSpriteKey(const SpriteIdentifier &sprite) const
{
	int count = m_spriteKeys.GetSize();
	for (int i = 0; i < count; i++)
		if (m_spriteKeys[i].m_sprite == sprite)
			return i;
	return -1;
}

int AssociationMatrix::LookUpGoalKey(short goal) const
{
	int count = m_goalKeys.GetSize();
	for (int i = 0; i < count; i++)
		if (m_goalKeys[i].GetGoal() == goal)
			return i;
	return -1;
}

// how a sprite has done so far: the mean over all goals; time: when it was last changed
int AssociationMatrix::GetAssociation(const XTSmartPtr<AlpoSprite *> &sprite, XTimestamp &time) const
{
	int association = 0;
	time = XTimestamp(0);
	SpriteIdentifier identifier(sprite->IsThisAPet(sprite) ? sprite->m_loadInfo.m_guid : XGUID(), sprite->GetClassID());
	int spriteKey = LookUpSpriteKey(identifier);
	if (spriteKey >= 0) {
		int count = m_spriteKeys[spriteKey].m_numbers.GetSize();
		for (int i = 0; i < count; i++) {
			int number = m_spriteKeys[spriteKey].m_numbers[i];
			association += m_associations[number];
			if (m_times[number] > time)
				time = m_times[number];
		}
		association /= count;
	}
	return association;
}

// With a sprite: the one number that it and the goal have in common, and the time stays 0. Without: the
// mean over all sprites.
int AssociationMatrix::GetAssociation(const GoalToken &goal, XTimestamp &time) const
{
	int association = 0;
	time = XTimestamp(0);
	if (goal.m_first && goal.m_first != g_EmptySprite) {
		SpriteIdentifier identifier(goal.m_first->IsThisAPet(goal.m_first) ? goal.m_first->m_loadInfo.m_guid : XGUID(), goal.m_first->GetClassID());
		int spriteKey = LookUpSpriteKey(identifier);
		if (spriteKey >= 0) {
			int goalKey = LookUpGoalKey(GetGoalClassID(goal.m_index));
			if (goalKey >= 0) {
				int number;
				if (m_spriteKeys[spriteKey].FindIntersection(m_goalKeys[goalKey], number))
					return m_associations[number];
			}
		}
	} else {
		int goalKey = LookUpGoalKey(GetGoalClassID(goal.m_index));
		if (goalKey >= 0) {
			int count = m_goalKeys[goalKey].m_numbers.GetSize();
			for (int i = 0; i < count; i++) {
				int number = m_goalKeys[goalKey].m_numbers[i];
				association += m_associations[number];
				if (m_times[number] > time)
					time = m_times[number];
			}
			association /= count;
		}
	}
	return association;
}

// Takes out the numbers that have come back to nothing, and the keys that have none left.
void AssociationMatrix::Cleanup()
{
	for (int number = m_associations.GetSize() - 1; number >= 0; number--)
		if (m_associations[number] == 0) {
			int i;
			for (i = m_spriteKeys.GetSize() - 1; i >= 0; i--) {
				for (int j = m_spriteKeys[i].GetSize() - 1; j >= 0; j--)
					if (m_spriteKeys[i].GetNumber(j) == number)
						m_spriteKeys[i].Remove(j);
					else if (m_spriteKeys[i].GetNumber(j) > number)
						m_spriteKeys[i].GetNumber(j)--;
				if (m_spriteKeys[i].GetSize() == 0)
					m_spriteKeys.Remove(i);
			}
			for (i = m_goalKeys.GetSize() - 1; i >= 0; i--) {
				for (int j = m_goalKeys[i].GetSize() - 1; j >= 0; j--)
					if (m_goalKeys[i].GetNumber(j) == number)
						m_goalKeys[i].Remove(j);
					else if (m_goalKeys[i].GetNumber(j) > number)
						m_goalKeys[i].GetNumber(j)--;
				if (m_goalKeys[i].GetSize() == 0)
					m_goalKeys.Remove(i);
			}
			m_associations.Remove(number);
			m_times.Remove(number);
		}
}

// What was learned from this sprite goes to the key without a sprite. Where that key has a number for the same goal
// already, the original adds the places of the two in the list instead of what stands there.
void AssociationMatrix::DeleteSpriteKey(const SpriteIdentifier &sprite)
{
	for (int i = 0; i < m_spriteKeys.GetSize(); i++)
		if (m_spriteKeys[i].m_sprite == sprite) {
			SpriteIdentifier nobody;
			int key = LookUpSpriteKey(nobody);
			if (key < 0) {
				key = m_spriteKeys.GetSize();
				m_spriteKeys.Append(SpriteKey(nobody));
			}
			for (int j = 0; j < m_spriteKeys[i].GetSize(); j++) {
				int number = m_spriteKeys[i].GetNumber(j);
				int goal = FindGoalKeyFor(number);
				int k;
				for (k = 0; k < m_spriteKeys[key].GetSize(); k++)
					if (FindGoalKeyFor(m_spriteKeys[key].GetNumber(k)) == goal)
						break;
				if (k < m_spriteKeys[key].GetSize())
					m_spriteKeys[key].GetNumber(k) += number;
				else
					m_spriteKeys[key].Append(number);
			}
			m_spriteKeys.Remove(i);
			return;
		}
}

int AssociationMatrix::FindGoalKeyFor(int number) const
{
	for (int i = 0; i < m_goalKeys.GetSize(); i++)
		for (int j = 0; j < m_goalKeys[i].m_numbers.GetSize(); j++)
			if (m_goalKeys[i].m_numbers[j] == number)
				return i;
	return -1;
}

void AssociationMatrix::Print() const {}

void AssociationMatrix::PrintAttitudes(Personality *) const {}

BehaviorDescriptor::BehaviorDescriptor()
{
}

BehaviorDescriptor::BehaviorDescriptor(const pfvector<DataValue, const char *> &values) : m_values(values)
{
}

BehaviorDescriptor::BehaviorDescriptor(int count) : m_values(count)
{
	m_values.SetN(count);
}

BehaviorDescriptor::BehaviorDescriptor(const BehaviorDescriptor &other) : m_values(other.m_values)
{
}

BehaviorDescriptor::~BehaviorDescriptor()
{
}

// the overlap of all values that both care for, by weight
int BehaviorDescriptor::Similarity(const BehaviorDescriptor &other) const
{
	int sum = 0, count = 0, weights = 0;
	for (int i = 0; i < m_values.GetSize(); i++) {
		if (m_values[i].GetWeight() && !m_values[i].DontCare() && !other.m_values[i].DontCare()) {
			int overlap = m_values[i].Overlap(other.m_values[i]);
			int weight = m_values[i].GetAdjustedWeight(overlap);
			weights += weight;
			sum += weight * overlap;
			count++;
		}
	}
	if (count > 0 && weights > 0)
		return sum / weights;
	return Allele::cMidDataValueValue;
}

bool BehaviorDescriptor::operator==(const BehaviorDescriptor &other) const
{
	for (int i = 0; i < m_values.GetSize(); i++)
		if (!(m_values[i] == other.m_values[i]))
			return false;
	return true;
}

void BehaviorDescriptor::Print() const {}

SpriteDescriptor::SpriteDescriptor() : BehaviorDescriptor(41)
{
}

SpriteDescriptor::SpriteDescriptor(const SpriteChromosome &first, const SpriteChromosome &second) : BehaviorDescriptor(41)
{
	for (int i = 0; i < m_values.GetSize(); i++)
		m_values[i] = Chromosome::MapToPhenotype(first, second, i);
}

SpriteDescriptor::SpriteDescriptor(const pfvector<DataValue, const char *> &values) : BehaviorDescriptor(values)
{
}

// the first eight are kinds, of which it is one; the others are measures
SpriteDescriptor::SpriteDescriptor(const XTSmartPtr<AlpoSprite *> &sprite) : BehaviorDescriptor(41)
{
	for (int i = 0; i < 37; i++) {
		if (i < 8) {
			DataValue value(true);
			if (sprite->GetAdjValue((EAdj)i) != -1)
				value.AddState(sprite->GetAdjValue((EAdj)i));
			m_values[i] = value;
		} else if (sprite->GetAdjValue((EAdj)i) != -1)
			m_values[i] = DataValue(sprite->GetAdjValue((EAdj)i), 0);
		else
			m_values[i] = DataValue();
	}
}

SpriteDescriptor::SpriteDescriptor(const SpriteDescriptor &other) : BehaviorDescriptor(other)
{
}

void SpriteDescriptor::Print() const {}

SpriteDescriptor::~SpriteDescriptor()
{
}

GoalDescriptor::GoalDescriptor() : BehaviorDescriptor(22)
{
}

GoalDescriptor::GoalDescriptor(const BehaviorChromosome &first, const BehaviorChromosome &second) : BehaviorDescriptor(22)
{
	for (int i = 0; i < 22; i++)
		m_values[i] = Chromosome::MapToPhenotype(first, second, i);
}

GoalDescriptor::GoalDescriptor(const pfvector<DataValue, const char *> &values) : BehaviorDescriptor(values)
{
}

// the goal is not looked at
GoalDescriptor::GoalDescriptor(const GoalToken &) : BehaviorDescriptor(22)
{
}

GoalDescriptor::GoalDescriptor(const GoalDescriptor &other) : BehaviorDescriptor(other)
{
}

void GoalDescriptor::Print() const {}

GoalDescriptor::~GoalDescriptor()
{
}

SpriteIdentifier::SpriteIdentifier() : m_id(-1)
{
}

SpriteIdentifier::SpriteIdentifier(const XGUID &guid, short classID) : m_guid(guid), m_id(classID)
{
}

SpriteIdentifier::SpriteIdentifier(const XTSmartPtr<AlpoSprite *> &sprite)
	: m_guid(sprite->m_loadInfo.m_guid), m_id(sprite->GetClassID())
{
}

SpriteIdentifier::SpriteIdentifier(const SpriteIdentifier &other) : m_guid(other.m_guid), m_id(other.m_id)
{
}

SpriteIdentifier &SpriteIdentifier::operator=(const SpriteIdentifier &other)
{
	m_guid = other.m_guid;
	m_id = other.m_id;
	return *this;
}

bool SpriteIdentifier::operator==(const SpriteIdentifier &other) const
{
	return m_guid == other.m_guid && m_id == other.m_id;
}

AffinityDescriptor::AffinityDescriptor() : m_type(eAffinityNeutral), m_modifier(eAffinityNone)
{
}

AffinityDescriptor::AffinityDescriptor(AffinityType type, AffinityModifier modifier) : m_type(type), m_modifier(modifier)
{
}

AffinityDescriptor::AffinityDescriptor(const AffinityDescriptor &other) : m_type(other.m_type), m_modifier(other.m_modifier)
{
}

AffinityDescriptor &AffinityDescriptor::operator=(const AffinityDescriptor &other)
{
	m_type = other.m_type;
	m_modifier = other.m_modifier;
	return *this;
}

One2OneDescriptor::One2OneDescriptor() : m_isTemporary(false)
{
}

One2OneDescriptor::One2OneDescriptor(const AffinityDescriptor &relations, const XGUID &guid)
	: m_guid(guid), m_relations(relations), m_isTemporary(false)
{
}

One2OneDescriptor::One2OneDescriptor(const One2OneDescriptor &other)
	: m_guid(other.m_guid), m_relations(other.m_relations), m_temporary(other.m_temporary), m_isTemporary(other.m_isTemporary)
{
}

One2OneDescriptor &One2OneDescriptor::operator=(const One2OneDescriptor &other)
{
	m_guid = other.m_guid;
	m_relations = other.m_relations;
	m_temporary = other.m_temporary;
	m_isTemporary = other.m_isTemporary;
	return *this;
}

void One2OneDescriptor::GetRelations(AffinityDescriptor &relations) const
{
	relations = m_isTemporary ? m_temporary : m_relations;
}

void One2OneDescriptor::SetRelations(const AffinityDescriptor &relations)
{
	if (m_isTemporary)
		m_temporary = relations;
	else
		m_relations = relations;
}

void One2OneDescriptor::SetTemporaryRelations(const AffinityDescriptor &relations)
{
	m_isTemporary = true; m_temporary = relations;
}

// what is given is not used
void One2OneDescriptor::ResetRelations(const AffinityDescriptor &)
{
	m_isTemporary = false;
}

AssociationKey::AssociationKey()
{
}

AssociationKey::AssociationKey(const AssociationKey &other) : m_numbers(other.m_numbers)
{
}

AssociationKey::~AssociationKey()
{
}

AssociationKey &AssociationKey::operator=(const AssociationKey &other)
{
	m_numbers = other.m_numbers;
	return *this;
}

bool AssociationKey::FindIntersection(const AssociationKey &other, int &found) const
{
	for (int i = 0; i < m_numbers.GetSize(); i++)
		for (int j = 0; j < other.m_numbers.GetSize(); j++)
			if (other.m_numbers[j] == m_numbers[i]) {
				found = m_numbers[i];
				return true;
			}
	return false;
}

SpriteKey::SpriteKey()
{
}

SpriteKey::SpriteKey(const SpriteIdentifier &sprite) : m_sprite(sprite)
{
}

SpriteKey::SpriteKey(const SpriteKey &other) : AssociationKey(other), m_sprite(other.m_sprite)
{
}

SpriteKey::~SpriteKey()
{
}

SpriteKey &SpriteKey::operator=(const SpriteKey &other)
{
	AssociationKey::operator=(other);
	m_sprite = other.m_sprite;
	return *this;
}

GoalKey::GoalKey()
{
}

GoalKey::GoalKey(short goal) : m_goal(goal)
{
}

GoalKey::GoalKey(const GoalKey &other) : AssociationKey(other), m_goal(other.m_goal)
{
}

GoalKey::~GoalKey()
{
}

GoalKey &GoalKey::operator=(const GoalKey &other)
{
	AssociationKey::operator=(other);
	m_goal = other.m_goal;
	return *this;
}

void BehaviorDescriptor::StreamOut(ostream &out) const
{
	int n = m_values.GetSize();
	out.write((const char *)&n, sizeof(n));
	for (int i = 0; i < n; i++)
		m_values[i].StreamOut(out);
}

void BehaviorDescriptor::StreamIn(istream &in)
{
	int n;
	in.read((char *)&n, sizeof(n));
	m_values.SetN(n);
	DataValue value;
	for (int i = 0; i < n; i++) {
		value.StreamIn(in);
		m_values[i] = value;
	}
}

void AssociationKey::StreamOut(ostream &out) const
{
	int n = m_numbers.GetSize();
	out.write((const char *)&n, sizeof(n));
	for (int i = 0; i < n; i++)
		out.write((const char *)&m_numbers[i], sizeof(int));
}

void AssociationKey::StreamIn(istream &in)
{
	int n, number;
	in.read((char *)&n, sizeof(n));
	m_numbers.SetN(n);
	for (int i = 0; i < n; i++) {
		in.read((char *)&number, sizeof(number));
		m_numbers[i] = number;
	}
}

void SpriteKey::StreamOut(ostream &out) const
{
	AssociationKey::StreamOut(out);
	m_sprite.StreamOut(out);
}

void SpriteKey::StreamIn(istream &in)
{
	AssociationKey::StreamIn(in);
	m_sprite.StreamIn(in);
}

void GoalKey::StreamOut(ostream &out) const
{
	AssociationKey::StreamOut(out);
	out.write((const char *)&m_goal, sizeof(m_goal));
}

void GoalKey::StreamIn(istream &in)
{
	AssociationKey::StreamIn(in);
	in.read((char *)&m_goal, sizeof(m_goal));
}

void SpriteIdentifier::StreamOut(ostream &out) const
{
	out.write((const char *)&m_guid, sizeof(m_guid));
	out.write((const char *)&m_id, sizeof(m_id));
}

void SpriteIdentifier::StreamIn(istream &in)
{
	in.read((char *)&m_guid, sizeof(m_guid));
	in.read((char *)&m_id, sizeof(m_id));
}

void AssociationMatrix::StreamOut(ostream &out) const
{
	int i;
	int n = m_spriteKeys.GetSize();
	out.write((const char *)&n, sizeof(n));
	for (i = 0; i < n; i++)
		m_spriteKeys[i].StreamOut(out);
	n = m_goalKeys.GetSize();
	out.write((const char *)&n, sizeof(n));
	for (i = 0; i < n; i++)
		m_goalKeys[i].StreamOut(out);
	n = m_associations.GetSize();
	out.write((const char *)&n, sizeof(n));
	for (i = 0; i < n; i++)
		out.write((const char *)&m_associations[i], sizeof(int));
	n = m_times.GetSize();
	out.write((const char *)&n, sizeof(n));
	for (i = 0; i < n; i++)
		out.write((const char *)&m_times[i], sizeof(XTimestamp));
	n = m_affinities.GetSize();
	out.write((const char *)&n, sizeof(n));
	for (i = 0; i < n; i++)
		m_affinities[i].StreamOut(out);
}

void AssociationMatrix::StreamIn(istream &in)
{
	int i, n;
	in.read((char *)&n, sizeof(n));
	m_spriteKeys.SetN(n);
	for (i = 0; i < n; i++)
		m_spriteKeys[i].StreamIn(in);
	in.read((char *)&n, sizeof(n));
	m_goalKeys.SetN(n);
	for (i = 0; i < n; i++)
		m_goalKeys[i].StreamIn(in);
	in.read((char *)&n, sizeof(n));
	m_associations.SetN(n);
	for (i = 0; i < n; i++)
		in.read((char *)&m_associations[i], sizeof(int));
	in.read((char *)&n, sizeof(n));
	m_times.SetN(n);
	for (i = 0; i < n; i++)
		in.read((char *)&m_times[i], sizeof(XTimestamp));
	in.read((char *)&n, sizeof(n));
	m_affinities.SetN(n);
	for (i = 0; i < n; i++)
		m_affinities[i].StreamIn(in);
}

void AffinityDescriptor::StreamOut(ostream &out) const
{
	out.write((const char *)&m_type, sizeof(m_type));
	out.write((const char *)&m_modifier, sizeof(m_modifier));
}

void AffinityDescriptor::StreamIn(istream &in)
{
	in.read((char *)&m_type, sizeof(m_type));
	in.read((char *)&m_modifier, sizeof(m_modifier));
}

void One2OneDescriptor::StreamOut(ostream &out) const
{
	out.write((const char *)&m_guid, sizeof(m_guid));
	m_relations.StreamOut(out);
	m_temporary.StreamOut(out);
	out.write((const char *)&m_isTemporary, sizeof(m_isTemporary));
}

void One2OneDescriptor::StreamIn(istream &in)
{
	in.read((char *)&m_guid, sizeof(m_guid));
	m_relations.StreamIn(in);
	m_temporary.StreamIn(in);
	in.read((char *)&m_isTemporary, sizeof(m_isTemporary));
}
