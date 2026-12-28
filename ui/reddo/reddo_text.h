// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// reddo_text.h: the text of the file that reddo has open, by the key of its view. Each read and each write of that text
// goes through these calls. The lines count from 0, and the columns are UTF-16 units (reddo_text.c)
#ifndef REDDO_TEXT_H
#define REDDO_TEXT_H
#include "text/document/document.h"
#include "text/file_paging/file_paging.h"

// the head of the key of a text, before the path of its file from the top of the tree
#define REDDO_TEXT_KEY_HEAD "window:"

// the part that the name of each file has that a text puts beside its own
#define REDDO_TEXT_BESIDE ".reddo~"

// The place of a write in its step of undo. It is a step of its own, the first write of a step, or a later write of
// that step. One undo takes back a whole step, as that of a drag
#define REDDO_TEXT_ALONE 0u
#define REDDO_TEXT_BEGUN 1u
#define REDDO_TEXT_JOINED 2u

typedef struct ReddoTextCfg ReddoTextCfg;

// The count of the lines of a text, and its serial. Each change gives the text a serial that no text had before
typedef struct
{
    unsigned long long lines;
    unsigned long long serial;
} ReddoTextMarks;

// The text of the file at `path` from the top of the tree `root` opened, and its key into `key_out`, sized for
// NAME_MAX_LEN bytes. A text that is open stays as it is. 1, or 0 with the reason onto `err_msg`
int reddo_text_opened(const ReddoTextCfg *args);
// the text `key` closed, with its changes and its steps gone
void reddo_text_closed(const ReddoTextCfg *args);
// Each text with no edit read again from its file, where another program changed that file. 1 where a text did
int reddo_text_refreshed(void);
// the marks of the text `key` into `marks`: 1, or 0 where there is no such text
int reddo_text_marks(const char *key, ReddoTextMarks *marks);
// The lines from `first` to `last` of the text `key` onto `out`, with a line end after each one but the last. 1, or 0
// where there is no such text or `out` is full
int reddo_text_read(const ReddoTextCfg *args);
// the same lines given to `each` with `context`, for its call alone
int reddo_text_spanned(const ReddoTextCfg *args);
// each line of the text `key` given to `each` with `context`, for its call alone
int reddo_text_whole(const ReddoTextCfg *args);
// The span from `from` to `to` of the text `key` replaced by the `length` bytes at `text`. `drag` is the place of the
// write in its step of undo, REDDO_TEXT_*. 1, or 0 where the text does not take the write
int reddo_text_replaced(const ReddoTextCfg *args);
// The `count` edits at `edits_read` of whole lines put into the text `key` as one step of undo at the place `drag`. The
// lines of each edit are those of the text before the call, and no edit starts before the end of the one before it. 1,
// or 0 where the text does not take them
int reddo_text_lined(const ReddoTextCfg *args);
// the place in a text after the `length` bytes at `text`, which start at `from`
Position reddo_text_end(const ReddoTextCfg *args);
// the cursor of the text `key` into `cursor`: 1, or 0 where there is no such text
int reddo_text_cursor(const ReddoTextCfg *args);
// the cursor of the text `key` put at `from`: 1, or 0 where there is no such text
int reddo_text_placed(const ReddoTextCfg *args);
// The step of undo or of redo that `name` names, `undo` or `redo`. Each write of the step goes to `wrote` with
// `context` after it is in the text, where `wrote` is there. 1, or 0 with the reason onto `err_msg`
int reddo_text_stepped(const ReddoTextCfg *args);
// The text `key` written to its file: 1, or 0 with the reason onto `err_msg`. The first save after another program
// wrote the file refuses, and the next one writes over it
int reddo_text_saved(const ReddoTextCfg *args);
// 1 where the text `key` changed since its last save
int reddo_text_modified(const ReddoTextCfg *args);

struct ReddoTextCfg
{
    const char *key;
    unsigned long long first;
    unsigned long long last;
    VerbaLinea *out;
    void (*each)(const EachTextLengthCfg *args);
    void (*wrote)(const ReddoTextCfg *write, void *context);
    void *context;
    Position from;
    Position to;
    const char *text;
    unsigned long long length;
    const FilePageEdit *edits_read;
    unsigned long long count;
    unsigned int drag;
    Position *cursor;
    const char *name;
    const char *root;
    const char *path;
    char *key_out;
    VerbaLinea *err_msg;
};

typedef struct
{
    int (*opened)(const ReddoTextCfg *args);
    void (*closed)(const ReddoTextCfg *args);
    int (*read)(const ReddoTextCfg *args);
    int (*spanned)(const ReddoTextCfg *args);
    int (*whole)(const ReddoTextCfg *args);
    int (*replaced)(const ReddoTextCfg *args);
    int (*lined)(const ReddoTextCfg *args);
    Position (*end)(const ReddoTextCfg *args);
    int (*cursor)(const ReddoTextCfg *args);
    int (*placed)(const ReddoTextCfg *args);
    int (*stepped)(const ReddoTextCfg *args);
    int (*saved)(const ReddoTextCfg *args);
    int (*modified)(const ReddoTextCfg *args);
} ReddoTextNs;
EMBED_TABLE_LAYOUT(ReddoTextNs, opened, closed, read, spanned, whole, replaced, lined, end, cursor, placed, stepped,
                   saved, modified);
EMBED_TABLE_STORAGE ReddoTextNs reddo_text EMBED_UNUSED = {
    .opened = reddo_text_opened,
    .closed = reddo_text_closed,
    .read = reddo_text_read,
    .spanned = reddo_text_spanned,
    .whole = reddo_text_whole,
    .replaced = reddo_text_replaced,
    .lined = reddo_text_lined,
    .end = reddo_text_end,
    .cursor = reddo_text_cursor,
    .placed = reddo_text_placed,
    .stepped = reddo_text_stepped,
    .saved = reddo_text_saved,
    .modified = reddo_text_modified,
};

#endif
