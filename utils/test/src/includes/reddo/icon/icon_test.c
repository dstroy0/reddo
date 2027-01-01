// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// icon_test.c: the check of the icon file of reddo. The writer draws the icon again, and the file in the tree has the
// same bytes. A change of the drawing thus needs a new file, which `harness.py window icon` writes
#include "../../../check/check.h"

#define program_main icon_written
#include "reddo_icon_file.c"
#undef program_main

// the bytes of an icon file at most
#define CHECK_ICON_BYTES (1u << 20u)

static char s_written[CHECK_ICON_BYTES];
static char s_kept[CHECK_ICON_BYTES];

// the file at `path` into `bytes`: its count of bytes, 0 for a file that does not read
static unsigned long long file_taken(const char *path, char *bytes)
{
    unsigned long long size = 0ULL;
    const int read = platform_file_read(path, bytes, CHECK_ICON_BYTES, &size);
    return read ? size : 0ULL;
}

int program_main(int word_count, char **words)
{
    check_that(icon_written(word_count, words) == 0, "the icon of reddo draws at each of its sizes");
    const unsigned long long written = file_taken("reddo.ico", s_written);
    const unsigned long long kept = file_taken("../../includes/reddo/icon/reddo.ico", s_kept);
    check_that(
        (written != 0ULL) && (written == kept) &&
            (EMBED_CALL(memor.cmp, MemoriaCfg, .src = s_written, .other = s_kept, .bytes = (embed_word)kept) == 0),
        "the icon file of the tree has the bytes of the icon that reddo draws");
    return check_ended();
}
