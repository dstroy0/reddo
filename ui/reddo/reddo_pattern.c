// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// reddo_pattern.c: the files that a path of the command line names (reddo_pattern.h). The wildcards become a regular
// expression, as those of the text search of the tree do (skeleton_tree_search.h). One walk of the folder counts the
// names, a second one takes them, and one sort puts them in their order
#include "reddo_pattern.h"

#include "cellularum_laboro/cellularum_laboro.h"
#include "memoria_operor/memoria_operor.h"
#include "platform/platform.h"
#include "skeleton/skeleton_tree_search.h"
#include "text/regexp/regexp.h"
#include "verba_scribo/verba_linea.h"

#define PATTERN_WILD "*?"
#define PATTERN_SLASHES "/\\"

// A walk of a folder: its values, the expression of the names, EMBED_NULL for each name, and the room of the table. The
// pass that counts has no table
typedef struct
{
    const ReddoPatternCfg *args;
    const Regexp *regexp;
    unsigned int room;
} PatternWalk;

// the byte where the last part of the path `path` of `length` bytes begins
static embed_word pattern_last(const char *path, embed_word length)
{
    return length -
           EMBED_CALL(cellul.span_not_last, CatenaFinitaCfg, .src = path, .cap = length, .other = PATTERN_SLASHES);
}

int reddo_pattern_is(const ReddoPatternCfg *args)
{
    const embed_word length = EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = args->path, .cap = PATH_MAX_LEN);
    const embed_word last = pattern_last(args->path, length);
    return EMBED_CALL(cellul.span_not, CatenaFinitaCfg, .src = args->path + last, .cap = length - last,
                      .other = PATTERN_WILD) < (length - last);
}

// 1 where the name `name` of `length` bytes ends in one of the ends of the walk, after a name of its own
static int pattern_ends(const ReddoPatternCfg *args, const char *name, embed_word length)
{
    int ends = args->ends == 0u;
    for (unsigned int at = 0u; !ends && (at < args->ends); at += 1u)
    {
        const char *const end = args->ends_read[at];
        const embed_word tail = EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = end, .cap = REDDO_PATTERN_NAME);
        ends = (length > tail) && (EMBED_CALL(cellul.starts, CatenaFinitaCfg, .src = name + length - tail, .cap = tail,
                                              .other = end, .ci = 1) != 0);
    }
    return ends;
}

// 1 where the expression matches the whole name `name` of `length` bytes
static int pattern_matches(const Regexp *regexp, const char *name, embed_word length)
{
    // a name has no more characters than bytes
    unsigned int characters[REDDO_PATTERN_NAME];
    const unsigned long long count = EMBED_CALL(regexp_text.characters, RegexpTextCfg, .text = name, .size = length,
                                                .characters = characters, .capacity_u64 = REDDO_PATTERN_NAME);
    RegexpSpan groups[REGEXP_GROUPS + 1u];
    return EMBED_CALL(regexp_text_u_32s.match_into, RegexpTextU32sCfg, .regexp = regexp, .text_u32s = characters,
                      .length = count, .at = 0ULL, .groups = groups) != 0;
}

// one entry of the folder: a file that the path names counts, and its name goes into the table
static void pattern_heard(void *context, const char *name, int folder)
{
    const PatternWalk *const walk = (const PatternWalk *)context;
    ReddoPatternFiles *const files = walk->args->files_out;
    const embed_word length = EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = name, .cap = REDDO_PATTERN_NAME);
    const int named = !folder && (length < REDDO_PATTERN_NAME) && pattern_ends(walk->args, name, length) &&
                      ((walk->regexp == EMBED_NULL) || pattern_matches(walk->regexp, name, length));
    if (!named || ((files->names != EMBED_NULL) && (files->count >= walk->room)))
    {
        return;
    }
    if (files->names != EMBED_NULL)
    {
        EMBED_CALL(memor.set, MemoriaCfg, .dst = files->names[files->count], .val = 0u, .bytes = REDDO_PATTERN_NAME);
        EMBED_CALL(memor.cpy, MemoriaCfg, .dst = files->names[files->count], .src = name, .bytes = length);
    }
    files->count += 1u;
}

// the order of two names, each 0 after its end
static int pattern_order(const void *left, const void *right)
{
    // the difference of two bytes fits an int
    return (int)EMBED_CALL(memor.cmp, MemoriaCfg, .src = left, .other = right, .bytes = REDDO_PATTERN_NAME);
}

// the names of the folder of `args` that `regexp` matches, in their order. 1, or 0 with no names
static int pattern_names(const ReddoPatternCfg *args, const Regexp *regexp)
{
    ReddoPatternFiles *const files = args->files_out;
    PatternWalk walk = {.args = args, .regexp = regexp, .room = 0u};
    if (!platform_folder_listed(files->folder, pattern_heard, &walk))
    {
        return 0;
    }
    walk.room = files->count;
    files->count = 0u;
    if (walk.room == 0u)
    {
        return 1;
    }
    // the count widens before the product, and the second half is the room of the sort
    files->names = g_platform_guard->temporary_buf_alloc((embed_word)walk.room * 2u * REDDO_PATTERN_NAME, args->owner);
    if (files->names == EMBED_NULL)
    {
        return 0;
    }
    const int listed = platform_folder_listed(files->folder, pattern_heard, &walk);
    (void)EMBED_CALL(memor.sort, MemoriaCfg, .dst = files->names, .bytes = REDDO_PATTERN_NAME,
                     .scratch = files->names + walk.room, .count = files->count, .order = pattern_order);
    if (!listed)
    {
        g_platform_guard->buf_release(files->names, args->owner);
        files->names = EMBED_NULL;
        files->count = 0u;
    }
    return listed;
}

int reddo_pattern_listed(const ReddoPatternCfg *args)
{
    ReddoPatternFiles *const files = args->files_out;
    files->names = EMBED_NULL;
    files->count = 0u;
    const embed_word length = EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = args->path, .cap = PATH_MAX_LEN);
    const int wild = reddo_pattern_is(args);
    const embed_word last = wild ? pattern_last(args->path, length) : length;
    VerbaLinea folder = mmgr_line_over(files->folder, EMBED_SIZEOF(files->folder));
    // the slash after the folder stays out, but for that of a top folder. A pattern with no folder is in the folder at
    // hand
    const embed_word before = last - ((wild && (last > 1u) && (args->path[last - 2u] != ':')) ? 1u : 0u);
    (void)mmgr_line_put_n(&folder, (last != 0u) ? args->path : ".", (last != 0u) ? before : 1u);
    if ((mmgr_line_finish(&folder) == 0u) || ((length - last) >= REDDO_PATTERN_NAME))
    {
        return 0;
    }
    if (!wild)
    {
        return pattern_names(args, EMBED_NULL);
    }
    RegexpWorkState *const work = g_platform_guard->temporary_buf_alloc(EMBED_SIZEOF(RegexpWorkState), args->owner);
    if (work == EMBED_NULL)
    {
        return 0;
    }
    char source[(2u * REDDO_PATTERN_NAME) + 8u];
    VerbaLinea line = mmgr_line_over(source, EMBED_SIZEOF(source));
    mmgr_line_put(&line, "^(?:");
    EMBED_CALL(reddo_skeleton_tree_search.wild, ReddoSkeletonTreeSearchCfg, .text = args->path + last,
               .length = length - last, .line_out = &line);
    mmgr_line_put(&line, ")$");
    (void)mmgr_line_finish(&line);
    Regexp regexp;
    char reason[REDDO_PATTERN_NAME];
    VerbaLinea refusal = mmgr_line_over(reason, EMBED_SIZEOF(reason));
    EMBED_CALL(regexp_capacity.capacity, RegexpWorkStateCfg, .regexp_out = &regexp, .work_state = work);
    const int listed = EMBED_CALL(regexp_source.read, RegexpSourceCfg, .regexp_out = &regexp, .source = source,
                                  .flags = "iu", .err_msg = &refusal) &&
                       pattern_names(args, &regexp);
    g_platform_guard->buf_release(work, args->owner);
    return listed;
}

int reddo_pattern_path(const ReddoPatternFiles *files, unsigned int at, char *path)
{
    VerbaLinea line = mmgr_line_over(path, PATH_MAX_LEN);
    mmgr_line_put(&line, files->folder);
    const embed_word length = line.at;
    // a folder of a pattern has a slash at its end, and a folder alone can have none
    const int slashed = (length != 0u) && ((files->folder[length - 1u] == '/') || (files->folder[length - 1u] == '\\'));
    mmgr_line_put(&line, slashed ? "" : "/");
    mmgr_line_put(&line, files->names[at]);
    return mmgr_line_finish(&line) != 0u;
}
