// class XGUID: a number that is unique in the world, to know pets and other things by.
#ifndef XGUID_H
#define XGUID_H

#include <rpc.h>
#include <stdlib.h>

class XGUID {
public:
	XGUID() { memset(&m_id, 0, sizeof(m_id)); }
	bool MakeGUID();

	static const XGUID c_InvalidID;

private:
	UUID m_id;
};

#endif
