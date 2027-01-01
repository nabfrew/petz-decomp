#include "PetzCommon.h"
#include <iostream.h>
#include <stdio.h>
#include "AlpoSprite.h"
#include "DownloadInfo.h"

short GetNewSessionID(short id);

LoadInfo_V2::LoadInfo_V2(const char *file)
{
	m_id = -1;
	memset(m_file, 0, sizeof(m_file));
	memset(m_baseName, 0, sizeof(m_baseName));
	memset(m_displayName, 0, sizeof(m_displayName));
	m_count = -1;
	m_30c = -1;
	m_type = -1;
	m_flags = 0;
	m_version = 0xacb0002;
	m_31c = 0;
	m_31e = 0;
	if (file) {
		strcpy(m_file, file);
		strcpy(m_baseName, file);
	}
}

LoadInfo::LoadInfo(short id, const char *file) : LoadInfo_V2(file)
{
	m_id = id == -1 ? (short)-1 : GetNewSessionID(id);
	memset(m_name, 0, sizeof(m_name));
	if (file)
		strcpy(m_name, file);
}

LoadInfo &LoadInfo::ExtraToyDllItem(const char *file, int id, unsigned long flags)
{
	m_id = id;
	strcpy(m_file, file);
	strcpy(m_baseName, file);
	strcpy(m_name, file);
	m_count++;
	m_flags = flags;
	return *this;
}

bool LoadInfo::IsClothingSpec() const
{
	return m_id >= 15000;
}

LoadInfo &LoadInfo::ConstructDNameFromBName()
{
	sprintf(m_displayName, "%s%s%s", m_type == 1 ? "\\Resource\\Dogz\\" : "\\Resource\\Catz\\", m_baseName,
		m_type == 1 ? ".dog" : ".cat");
	return *this;
}

void LoadInfo::StreamOut(ostream &stream) const
{
	stream.write((const char *)this, sizeof(LoadInfo_V2));
	if (m_version == 0xacb0002)
		stream.write((const char *)&m_guid, sizeof(m_guid));
}

void LoadInfo::StreamIn(istream &stream)
{
	stream.read((char *)this, sizeof(LoadInfo_V2));
	if (m_version == 0x4d3)
		m_guid.MakeGUID();
	if (m_version == 0xacb0002)
		stream.read((char *)&m_guid, sizeof(m_guid));
	strcpy(m_name, DownloadInfo::GetVisualBreedFromBreedName(m_baseName, (ELoadType)m_type));
}
