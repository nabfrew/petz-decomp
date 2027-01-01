// What a pet likes and dislikes: traits it has by birth, and what it has learned of sprites and goals.
// Names of classes and functions true, of fields and parameters guessed.
#ifndef PERSONALITY_H
#define PERSONALITY_H

#include "PfVector.h"
#include "XDLink.h"
#include "XTimestamp.h"
#include "AssociationKey.h"
#include "DataValue.h"

class AlpoSprite;
class BehaviorChromosome;
class GoalToken;
class Personality;
class SpriteChromosome;
enum EType;
struct P2AttitudeType;

// guessed form: that it stands in place is proven, XGUID has no function for it in the exe. b before a is likely: only so
// does DirSpyTask::UpdateAdoptedPets match, and SpriteIdentifier compares "m_guid == other.m_guid" like its other field.
inline bool operator==(const XGUID &a, const XGUID &b)
{
	RPC_STATUS status;
	return UuidEqual((UUID *)&b, (UUID *)&a, &status) != 0;
}

// The names of the values are those of the tables in Affinity.h.
enum AffinityType { eAffinityNegative, eAffinityNeutral, eAffinityPositive };
enum AffinityModifier {
	eAffinityNone, eAffinityFirstBase, eAffinitySecondBase, eAffinityThirdBase, eAffinityHomeRun,
	eAffinityTerrified, eAffinityAggressive
};

class AffinityDescriptor {
public:
	AffinityDescriptor();
	AffinityDescriptor(AffinityType, AffinityModifier);
	AffinityDescriptor(const AffinityDescriptor &);
	~AffinityDescriptor() {}
	AffinityDescriptor &operator=(const AffinityDescriptor &);
	AffinityType GetType() const { return m_type; }		// guessed names; that they are there: PetSprite::GetSpriteRelationship
	AffinityModifier GetModifier() const { return m_modifier; }
	void StreamOut(ostream &) const;
	void StreamIn(istream &);

	AffinityType m_type;		// 0x0
	AffinityModifier m_modifier;	// 0x4
};

// how a pet stands with one other
class One2OneDescriptor {
public:
	One2OneDescriptor();
	One2OneDescriptor(const AffinityDescriptor &, const XGUID &);
	One2OneDescriptor(const One2OneDescriptor &);
	~One2OneDescriptor() {}
	One2OneDescriptor &operator=(const One2OneDescriptor &);
	void GetRelations(AffinityDescriptor &) const;
	void SetRelations(const AffinityDescriptor &);
	void SetTemporaryRelations(const AffinityDescriptor &);
	void ResetRelations(const AffinityDescriptor &);
	void StreamOut(ostream &) const;
	void StreamIn(istream &);

	XGUID m_guid;			// 0x00
	AffinityDescriptor m_relations;	// 0x10
	AffinityDescriptor m_temporary;	// 0x18
	bool m_isTemporary;		// 0x20
};

class BehaviorDescriptor {
public:
	BehaviorDescriptor();
	BehaviorDescriptor(const pfvector<DataValue, const char *> &);
	BehaviorDescriptor(int count);
	BehaviorDescriptor(const BehaviorDescriptor &);
	virtual ~BehaviorDescriptor();
	int Similarity(const BehaviorDescriptor &) const;
	bool operator==(const BehaviorDescriptor &) const;
	void Print() const;
	void StreamOut(ostream &) const;
	void StreamIn(istream &);

	pfvector<DataValue, const char *> m_values;	// 0x4
};

class SpriteDescriptor : public BehaviorDescriptor {	// 41 values
public:
	SpriteDescriptor();
	SpriteDescriptor(const SpriteChromosome &, const SpriteChromosome &);
	SpriteDescriptor(const pfvector<DataValue, const char *> &);
	SpriteDescriptor(const XTSmartPtr<AlpoSprite *> &);
	SpriteDescriptor(const SpriteDescriptor &);
	virtual ~SpriteDescriptor();
	void Print() const;
};

class GoalDescriptor : public BehaviorDescriptor {	// 22 values
public:
	GoalDescriptor();
	GoalDescriptor(const BehaviorChromosome &, const BehaviorChromosome &);
	GoalDescriptor(const pfvector<DataValue, const char *> &);
	GoalDescriptor(const GoalToken &);
	GoalDescriptor(const GoalDescriptor &);
	virtual ~GoalDescriptor();
	void Print() const;
};

class AssociationMatrix : public XSmartObject {
public:
	AssociationMatrix();
	AssociationMatrix(const AssociationMatrix &);
	virtual ~AssociationMatrix();
	void Load(const P2AttitudeType &);
	void ReinforceAssociation(XTSmartPtr<AlpoSprite *>, short, int);
	void RelaxAssociations();
	bool GetAffinity(const XGUID &, AffinityDescriptor &) const;
	void SetAffinity(const XGUID &, const AffinityDescriptor &);
	void SetTemporaryAffinity(const XGUID &, const AffinityDescriptor &);
	void ResetAffinity(const XGUID &, const AffinityDescriptor &);
	int LookUpSpriteKey(const SpriteIdentifier &) const;
	int LookUpGoalKey(short) const;
	int GetAssociation(const XTSmartPtr<AlpoSprite *> &, XTimestamp &) const;
	int GetAssociation(const GoalToken &, XTimestamp &) const;
	void Cleanup();
	void DeleteSpriteKey(const SpriteIdentifier &);
	int FindGoalKeyFor(int) const;
	void Print() const;
	void PrintAttitudes(Personality *) const;
	void StreamOut(ostream &) const;
	void StreamIn(istream &);

	static const int cMaxAssociation;
	static const int cNoAssociation;

	pfvector_unsafe<SpriteKey> m_spriteKeys;		// 0x0c
	pfvector_unsafe<GoalKey> m_goalKeys;			// 0x18
	pfvector_unsafe<int> m_associations;			// 0x24
	pfvector_unsafe<XTimestamp> m_times;			// 0x30
	pfvector<One2OneDescriptor, const char *> m_affinities;	// 0x3c
};

class Personality {
public:
	Personality();
	Personality(const XTSmartPtr<AlpoSprite *> &);
	Personality(const Personality &);
	~Personality();
	AssociationMatrix *GetMatrix() const;
	SpriteDescriptor *GetSpriteAttitudes() const;
	GoalDescriptor *GetGoalAttitudes() const;
	void ForgetAboutSprite(const XTSmartPtr<AlpoSprite *> &);
	void ForgetAboutSprite(const SpriteIdentifier &);
	int GetAttitudeTowardsSprite(const XTSmartPtr<AlpoSprite *> &) const;
	int GetAttitudeTowardsSprite(const XTSmartPtr<AlpoSprite *> &, XTimestamp &) const;
	int GetAttitudeTowardsGoal(const GoalToken &) const;
	int GetAttitudeTowardsGoal(const GoalToken &, XTimestamp &) const;
	AlpoSprite *GetFavoriteSprite(EType) const;
	bool DoIKnowOfSprite(const XTSmartPtr<AlpoSprite *> &) const;
	void LearnAboutSprite(const XTSmartPtr<AlpoSprite *> &);
	static int CalcAttitudeTowardsSprite(int, int);
	void GetBehavioralAttitude(int, DataValue &) const;
	void GetSpriteAttitude(int, DataValue &) const;
	void SetSpriteAttitude(int, const DataValue &);
	static int CalcAttitudeTowardsGoal(int, int);
	int CalcReinforcementStrength(bool, bool);
	void RelaxAssociations();
	void ReinforceAssociation(const GoalToken &, bool, bool);
	bool GetAffinity(const XGUID &, AffinityDescriptor &) const;
	void SetAffinity(const XGUID &, const AffinityDescriptor &);
	void SetTemporaryAffinity(const XGUID &, const AffinityDescriptor &);
	void ResetAffinity(const XGUID &, const AffinityDescriptor &);
	void PrintAssociationMatrix();
	void PrintAttitudes();
	bool IsAfraidOf(const XTSmartPtr<AlpoSprite *> &) const;
	bool IsAttractedTo(const XTSmartPtr<AlpoSprite *> &) const;
	int MatchAttitude(const DataValue &, int) const;
	int MatchAttitude(const DataValue &, const XTSmartPtr<AlpoSprite *> &) const;

	XTimestamp m_relaxed;			// 0x00
	int m_relaxTime;			// 0x04  seconds
	XTSmartPtr<AlpoSprite *> m_sprite;	// 0x08  whose it is
};

#endif
