// Texts that belong to a pet: its comments and its diary. The name of the file is guessed.
#include "PetzCommon.h"
#include "CommentInfo.h"

const char TextInfo::s_NullText[] = "";

TextInfo::TextInfo() : m_text(0), m_length(0)
{
}

TextInfo::TextInfo(const char *text, int length) : m_text(0), m_length(0)
{
	if (length && text) {
		m_length = length > 0 ? length : strlen(text);
		m_text = new char[m_length + 1];
		strcpy(m_text, text);
		m_text[m_length] = 0;
	}
}

TextInfo::TextInfo(const TextInfo &other) : m_text(0), m_length(0)
{
	if (other.m_length > 0) {
		m_length = other.m_length;
		m_text = new char[m_length + 1];
		strcpy(m_text, other.m_text);
		m_text[m_length] = 0;
	}
}

TextInfo::~TextInfo()
{
	SafeDeleteVector(m_text);
	m_length = 0;
}

const char *TextInfo::GetText() const
{
	if (m_text)
		return m_text;
	return s_NullText;
}

void TextInfo::AdoptText(const char *text, int length)
{
	SafeDeleteVector(m_text);
	if (length && text) {
		m_length = length > 0 ? length : strlen(text);
		m_text = new char[m_length + 1];
		strcpy(m_text, text);
		m_text[m_length] = 0;
	} else {
		m_text = 0;
		m_length = 0;
	}
}

void TextInfo::StreamOut(ostream &to) const
{
	to.write((const char *)&m_length, sizeof(m_length));
	if (m_length > 0)
		to.write(m_text, m_length);
}

void TextInfo::StreamIn(istream &from)
{
	from.read((char *)&m_length, sizeof(m_length));
	if (m_length > 0) {
		m_text = new char[m_length + 1];
		from.read(m_text, m_length);
		m_text[m_length] = 0;
	}
}

CommentInfo::CommentInfo()
{
}

CommentInfo::CommentInfo(const char *text, int length) : TextInfo(text, length)
{
}

CommentInfo::CommentInfo(const XTimestamp &time, const char *text, int length) : TextInfo(text, length), m_time(time)
{
}

CommentInfo::CommentInfo(const CommentInfo &other) : TextInfo(other), m_time(other.m_time)
{
}

CommentInfo::~CommentInfo()
{
}

CommentInfo &CommentInfo::operator=(const CommentInfo &other)
{
	m_length = other.m_length;
	m_time = other.m_time;
	SafeDeleteVector(m_text);
	if (m_length > 0) {
		m_text = new char[m_length + 1];
		strcpy(m_text, other.m_text);
		m_text[m_length] = 0;
	}
	return *this;
}

void CommentInfo::StreamOut(ostream &to) const
{
	TextInfo::StreamOut(to);
	to.write((const char *)&m_time, sizeof(m_time));
}

void CommentInfo::StreamIn(istream &from)
{
	TextInfo::StreamIn(from);
	time_t time;
	from.read((char *)&time, sizeof(time));
	m_time = XTimestamp(time);
}

DiaryInfo::DiaryInfo() : m_last(0), m_next(0), m_20(false), m_21(false)
{
}

DiaryInfo::DiaryInfo(const char *text, int length) : TextInfo(text, length), m_last(0), m_next(0), m_20(false), m_21(false)
{
}

DiaryInfo::DiaryInfo(const CommentInfo &comment) : TextInfo(comment), m_last(0), m_next(0), m_20(false), m_21(false)
{
}

DiaryInfo::~DiaryInfo()
{
}

void DiaryInfo::StreamOut(ostream &to) const
{
	m_0c.StreamOut(to);
	TextInfo::StreamOut(to);
}

void DiaryInfo::StreamIn(istream &from)
{
	m_0c.StreamIn(from);
	TextInfo::StreamIn(from);
}
