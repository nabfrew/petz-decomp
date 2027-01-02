// A thing that goes when the last XTRefCountSmartPtr to it does. Names of the classes true, of the field guessed.
#ifndef XREFCOUNT_H
#define XREFCOUNT_H

#include "XDLink.h"

class XRefCountSmartObject : public XSmartObject {
public:
	XRefCountSmartObject() : m_count(0) {}
	virtual ~XRefCountSmartObject() {}

	int m_count;		// 0xc
};

template <class T> class XTRefCountSmartPtr : public XTSmartPtr<T> {
public:
	T operator=(T p)
	{
		if (p != m_pointer) {
			T old = m_pointer;
			if (IsLinked()) {
				--old->m_count;
				XDLink::Detach();
			}
			m_pointer = p;
			if (p) {
				XRefCountSmartObject &o = *p;	// proven by XBallzDataBase::DoReloadLinezFile
				AttachTo(o);
				++o.m_count;
			}
			if (old && old->m_count <= 0)
				delete old;
		}
		return p;
	}
	XTRefCountSmartPtr &operator=(const XTRefCountSmartPtr &other)
	{
		*this = other.m_pointer;
		return *this;
	}
	XTRefCountSmartPtr() {}
	virtual ~XTRefCountSmartPtr() { *this = 0; }
};

#endif
