// Pointers that become zero when the thing they point to dies: rings of links. Names of classes and
// functions true, of fields guessed.
#ifndef XDLINK_H
#define XDLINK_H

// A check that is switched off, as PFVECTOR_CHECK in PfVector.h: no code, 11 nodes for the inliner. Guessed: that
// it is one, the name, what is checked. Proven: XDLink::Detach costs 90 or 91, has 5 lines and no local variable.
#define XDLINK_DEBUG 0
#define XDLINK_CHECK(condition) if (XDLINK_DEBUG && !(condition)) DebugBreak()

class XDLink {
public:
	XDLink() { m_next = m_previous = this; }
	XDLink(const XDLink &) { m_next = m_previous = this; }	// a copy is linked to nothing
	virtual void Detach()
	{
		if (m_next == this) return;
		XDLINK_CHECK(m_next);
		m_next->m_previous = m_previous;
		m_previous->m_next = m_next;
		m_previous = this; m_next = this;
	}
	virtual void AttachTo(XDLink &other)
	{
		if (m_next != this) Detach();
		m_next = other.m_next;
		m_next->m_previous = this;
		m_previous = &other;
		other.m_next = this;
	}
	virtual ~XDLink() { if (IsLinked()) XDLink::Detach(); }

	bool IsLinked() const { return m_next != this; }
	XDLink *GetNext() const { return m_next; }
	XDLink *GetPrevious() const { return m_previous; }
	void SetNext(XDLink *p) { m_next = p; }
	void SetPrevious(XDLink *p) { m_previous = p; }

protected:
	// guessed name
	void Unlink()
	{
		if (m_next != this) {
			m_next->m_previous = m_previous;
			m_previous->m_next = m_next;
			m_next = m_previous = this;
		}
	}

	XDLink *m_next;		// 0x4
	XDLink *m_previous;	// 0x8
};

class XSmartObject : public XDLink {
public:
	// Guessed name. Likely: the object takes the link into its ring, and not the pointer itself. Only so is the
	// address worked out first where an object with a destructor is alive, and in the call itself elsewhere.
	void AddLink(XDLink &link) { link.AttachTo(*this); }

	virtual ~XSmartObject()
	{
		while (m_next != this)
			m_next->Detach();
	}
};

template <class T> class XTSmartPtr : public XDLink {
public:
	// The members stand in this order in all 20 objects that show it: the compiler puts the instances of a template
	// out in the order of their definitions.
	virtual void _parentDied() {}
	virtual void Detach()
	{
		Unlink();
		_parentDied();
		m_pointer = 0;
	}
	// How dear this and XDLink::Detach are decides where the compiler takes them apart and where it calls
	// them: see "The inliner" in docs/compiler_habits.md before changing a word here.
	T operator=(T p)
	{
		XDLINK_CHECK(m_next);
		if (p == m_pointer) return p;
		if (m_next != this)
			XDLink::Detach();
		m_pointer = p;
		if (p)
			p->AddLink(*this);
		return p;
	}
	// The value and not the pointer itself comes back: ChaseSprite and SleepWalk of the goals, a = b = c
	T operator=(const XTSmartPtr &other)
	{
		return *this = other.m_pointer;
	}
	XTSmartPtr() : m_pointer(0) {}
	XTSmartPtr(T p) : m_pointer(0) { *this = p; }
	XTSmartPtr(const XTSmartPtr &other) : m_pointer(0) { *this = other.m_pointer; }
	virtual ~XTSmartPtr() {}
	bool operator==(T const p) const { return m_pointer == p; }
	bool operator!=(T const p) const { return m_pointer != p; }	// without it !(a == b) was needed in eight places
	operator T() const { return m_pointer; }
	T operator->() const { return m_pointer; }

protected:
	T m_pointer;		// 0xc
};

// Guessed name and form. Proven by ~PetzInfo, FixUpVersionIIPetz and ~PetSprite: the delete of a smart pointer stands
// in an inline function of its own that tests it first. The pointer becomes zero by itself. Not a member: ~PetSprite
// does not match then.
template <class T> inline void DeleteObject(XTSmartPtr<T> &p)
{
	if (p)
		delete p;
}

#endif
