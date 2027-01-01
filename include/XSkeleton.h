// Which ball hangs on which. Names of classes and functions true, of fields guessed.
// Made from the map (tools/make_header.py); home is object 60.
#ifndef XSKELETON_H
#define XSKELETON_H

#include "PfVector.h"

enum ESpecies;

class XSkeleton {
public:
	class Node {
	public:
		Node(int parent) : m_parent(parent) {}

		int m_parent;		// 0x00  -1: hangs on nothing
		pfvector<int, const char *> m_children;	// 0x04
	};
	struct STreeInfo {
		int m_ball;
		int m_parent;
	};

	static const XSkeleton &Get(ESpecies species)
	{
		if (!s_Skeletons[species])
			s_Skeletons[species] = new XSkeleton(species);
		return *s_Skeletons[species];
	}
	XSkeleton(ESpecies);
	~XSkeleton();
	bool CanAttach(int, int) const;
	// guessed name; that an inline function stands here is shown by Node's constructor, which the compiler calls
	void AddNode(const STreeInfo &info) { m_nodes[info.m_ball] = new Node(info.m_parent); }
	void _initTree(int, const STreeInfo *const, unsigned int);
	static pfarray<XSkeleton *, 4> s_Skeletons;

	ESpecies m_species;
	pfvector<Node *, const char *> m_nodes;	// 0x04
	int m_count;	// 0x10  how many balls there can be, 67
	int m_root;	// 0x14
};

#endif
