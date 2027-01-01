#include "PetzCommon.h"
#include "XGUID.h"

const XGUID XGUID::c_InvalidID;

bool XGUID::MakeGUID()
{
	RPC_STATUS status = UuidCreate(&m_id);
	bool ok = (status == RPC_S_OK || status == RPC_S_UUID_LOCAL_ONLY) ? true : false;
	RPC_STATUS ignored;
	if (UuidEqual((UUID *)&c_InvalidID.m_id, &m_id, &ignored)) {
		unsigned char bytes[17];
		for (unsigned int i = 0; i < 16; i++)
			bytes[i] = rand() >> 2;
		m_id = *(UUID *)bytes;
	}
	return ok;
}
