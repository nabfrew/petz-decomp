#include "PetzCommon.h"
#include "XLibraryList.h"

pfvector<HINSTANCE, const char *> XLibraryList::s_DLLsToFree;

void XLibraryList::s_FreeDLLs()
{
	for (int i = 0; i < s_DLLsToFree.m_size; i++)
		FreeLibrary(s_DLLsToFree[i]);
	s_DLLsToFree.m_size = 0;
}

XLibraryListSmall::~XLibraryListSmall()
{
	if (!IsLinked()) {
		for (int i = 0; i < 2; i++)
			if (m_instances.m_list[i])
				s_DLLsToFree.AppendAllocate() = m_instances.m_list[i];
	}
}

XLibraryListLarge::XLibraryListLarge(const XLibraryList *list, int size) : m_lists(size), m_instances(size * 2 + 1)
{
	m_instances.Append(0);
	Append(list);
}

XLibraryListLarge::XLibraryListLarge(const XLibraryListLarge &other) : m_lists(other.m_lists.m_size), m_instances(other.m_instances)
{
	for (int i = 0; i < other.m_lists.m_size; i++)
		if (other.m_lists[i])
			m_lists.Append(other.m_lists[i]->Clone());
}

XLibraryListLarge::~XLibraryListLarge()
{
	m_lists.DeletePointers();
}

XLibraryListLarge &XLibraryListLarge::Append(const XLibraryList *list)
{
	if (list) {
		m_lists.Append(list->Clone());
		HINSTANCE const *instance = list->GetInstanceList();
		m_instances.Pop();
		do {
			m_instances.Append(*instance);
		} while (*instance++);
	}
	return *this;
}
