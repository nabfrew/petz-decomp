// Texts that belong to a pet: its comments and its diary. Names of the classes and functions true, of the
// fields guessed; the name of the file is guessed.
#ifndef COMMENTINFO_H
#define COMMENTINFO_H

#include "XTimestamp.h"
#include <iostream.h>

class TextInfo {
public:
	virtual ~TextInfo();	// 0x000
	virtual void StreamOut(ostream &) const;	// 0x004
	virtual void StreamIn(istream &);	// 0x008
	TextInfo();
	TextInfo(const char *text, int length);
	TextInfo(const TextInfo &);
	const char *GetText() const;
	void AdoptText(const char *text, int length);
	static const char s_NullText[];

	char *m_text;	// 0x0004
	int m_length;	// 0x0008
};

class CommentInfo : public TextInfo {
public:
	CommentInfo();
	CommentInfo(const char *text, int length);
	CommentInfo(const XTimestamp &time, const char *text, int length);
	CommentInfo(const CommentInfo &);
	virtual ~CommentInfo();
	CommentInfo &operator=(const CommentInfo &);
	virtual void StreamOut(ostream &) const;
	virtual void StreamIn(istream &);

	XTimestamp m_time;	// 0x000c
};

class DiaryInfo : public TextInfo {
public:
	DiaryInfo();
	DiaryInfo(const char *text, int length);
	DiaryInfo(const CommentInfo &);
	virtual ~DiaryInfo();
	virtual void StreamOut(ostream &) const;
	virtual void StreamIn(istream &);

	TextInfo m_0c;	// 0x000c
	DiaryInfo *m_last;	// 0x0018  the page before, by TravelDiary::StreamIn
	DiaryInfo *m_next;	// 0x001c
	bool m_20;	// 0x0020
	bool m_21;	// 0x0021
};

#endif
