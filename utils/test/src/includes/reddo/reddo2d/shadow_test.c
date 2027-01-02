// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// shadow_test.c: the check of a whole text in a shadow file (shadow.h). A short text stays in its stage, and a long one
// goes into its file. Each read has the same bytes either way, and no file stays after the end
#include "../../../../../../includes/reddo/reddo2d/shadow.h"
#include "../../../check/check.h"
#include "base/bounds/bounds.h"
#include "memoria_operor/memoria_operor.h"
#include "platform/platform.h"
#include "text/file_paging/file_paging.h"

// the numbers of a long text, and the bytes of each with the blank after it
#define CHECK_NUMBERS 20000u
#define CHECK_DIGITS 8u
#define CHECK_LONG ((unsigned long long)CHECK_NUMBERS * (CHECK_DIGITS + 1u))

// the long text onto `shadow`
static void numbers_put(Reddo2dShadow *shadow)
{
    for (unsigned int at = 0u; at < CHECK_NUMBERS; at += 1u)
    {
        mmgr_line_decimal(&shadow->line, at, CHECK_DIGITS);
        mmgr_line_ch(&shadow->line, ' ');
    }
}

// whether the `count` bytes of `shadow` from `offset` are those at `bytes`, by a read of them
static int read_is(const Reddo2dShadow *shadow, unsigned long long offset, const char *bytes, unsigned int count)
{
    char read[64];
    return (count <= EMBED_SIZEOF(read)) && reddo2d_shadow_read(shadow, offset, read, count) &&
           (EMBED_CALL(memor.cmp, MemoriaCfg, .src = read, .other = bytes, .bytes = count) == 0);
}

static void short_checked(void)
{
    Reddo2dShadow shadow;
    reddo2d_shadow_begun(&shadow, g_program_owner);
    mmgr_line_put(&shadow.line, "one two");
    const char *const bytes = reddo2d_shadow_bytes(&shadow);
    check_that((bytes != EMBED_NULL) && (reddo2d_shadow_size(&shadow) == 7ULL) &&
                   (EMBED_CALL(memor.cmp, MemoriaCfg, .src = bytes, .other = "one two", .bytes = 8u) == 0),
               "a short text has its bytes and a 0 after them");
    check_that(!shadow.filed, "a short text has no file");
    check_that(reddo2d_shadow_rewritten(&shadow, 4ULL, "six", 3ULL) && read_is(&shadow, 0ULL, "one six", 7u),
               "bytes go over those of a short text");
    check_that(!reddo2d_shadow_read(&shadow, 5ULL, (char[4]){0}, 3ULL), "a read past the end refuses");
    reddo2d_shadow_cut(&shadow, 3ULL);
    mmgr_line_put(&shadow.line, "!");
    check_that((reddo2d_shadow_size(&shadow) == 4ULL) && read_is(&shadow, 0ULL, "one!", 4u),
               "a cut text takes the next bytes at its new end");
    reddo2d_shadow_ended(&shadow);
}

static void long_checked(void)
{
    char path[PATH_MAX_LEN];
    Reddo2dShadow shadow;
    unsigned long long size = 0ULL;
    reddo2d_shadow_begun(&shadow, g_program_owner);
    numbers_put(&shadow);
    check_that(shadow.filed && (reddo2d_shadow_size(&shadow) == CHECK_LONG), "a long text goes into its file");
    check_that(read_is(&shadow, 0ULL, "00000000 00000001 ", 18u) &&
                   read_is(&shadow, CHECK_LONG - 9ULL, "00019999 ", 9u),
               "a read takes the file and the stage");
    const unsigned long long edge = shadow.line.flushed - 4ULL;
    check_that(reddo2d_shadow_rewritten(&shadow, edge, "abcdefgh", 8ULL) && read_is(&shadow, edge, "abcdefgh", 8u),
               "a write over the edge of the file goes into both parts");
    const char *const bytes = reddo2d_shadow_bytes(&shadow);
    check_that((bytes != EMBED_NULL) && (bytes[CHECK_LONG] == '\0') &&
                   (EMBED_CALL(memor.cmp, MemoriaCfg, .src = bytes + edge, .other = "abcdefgh", .bytes = 8u) == 0) &&
                   (EMBED_CALL(memor.cmp, MemoriaCfg, .src = bytes + CHECK_LONG - 9ULL, .other = "00019999 ",
                               .bytes = 10u) == 0),
               "a long text has its bytes and a 0 after them");
    mmgr_line_put(&shadow.line, "end");
    check_that((reddo2d_shadow_size(&shadow) == (CHECK_LONG + 3ULL)) && read_is(&shadow, CHECK_LONG - 1ULL, " end", 4u),
               "a text goes on after a read of it");
    reddo2d_shadow_cut(&shadow, 9ULL);
    mmgr_line_put(&shadow.line, "new");
    const char *const cut = reddo2d_shadow_bytes(&shadow);
    check_that((cut != EMBED_NULL) && (reddo2d_shadow_size(&shadow) == 12ULL) &&
                   (EMBED_CALL(memor.cmp, MemoriaCfg, .src = cut, .other = "00000000 new", .bytes = 13u) == 0),
               "a cut inside the file goes on there");
    const int named = EMBED_CALL(file_paging_shadow_named, FilePagingNameCfg, .name = "assets",
                                 .number = (unsigned long long)(embed_address)&shadow, .path = path);
    check_that(named && platform_file_size(path, &size), "the file lies in the folder of the shadows");
    reddo2d_shadow_ended(&shadow);
    check_that(named && !platform_file_size(path, &size), "no file stays after the end");
}

int program_main(int argument_count, char **argument_values)
{
    (void)argument_count;
    (void)argument_values;
    (void)pool_made(POOL_BYTES);
    short_checked();
    long_checked();
    return check_ended();
}
