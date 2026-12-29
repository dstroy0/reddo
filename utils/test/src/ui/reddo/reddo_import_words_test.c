// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// reddo_import_words_test.c: the check of the words `import` and `clean` of reddo, and of the paths with wildcards that
// it takes (ui/reddo/reddo_import_words.c, ui/reddo/reddo_pattern.c). An import writes a skeleton beside its file. A
// merge puts the animations of the files into one skeleton, and a merge that does not read leaves that skeleton as it
// is
#include "../../../../../ui/reddo/reddo.h"
#include "../../../../../ui/reddo/reddo_pattern.h"
#include "../../check/check.h"
#include "platform/platform.h"

#define CHECK_BYTES 8192u
#define CHECK_WORDS 10u

#define CHECK_BONES                                                                                                    \
    "skeleton hero\n"                                                                                                  \
    "size 4 4\n"                                                                                                       \
    "bone root\n"                                                                                                      \
    "bone root.arm\n"
#define CHECK_ANIMATION(name_, degrees_)                                                                               \
    "animation " name_ "\n"                                                                                            \
    "time 0\n"                                                                                                         \
    "root.arm.rotate(deg " degrees_ ")\n"                                                                              \
    "end\n"
#define CHECK_JSON(animation_)                                                                                         \
    "{\"skeleton\":{\"spine\":\"4.2.0\",\"x\":0,\"y\":0,\"width\":4,\"height\":4},"                                    \
    "\"bones\":[{\"name\":\"root\"},{\"name\":\"arm\",\"parent\":\"root\"}],"                                          \
    "\"animations\":{\"" animation_ "\":{\"bones\":{\"arm\":{\"rotate\":[{\"value\":7}]}}}}}"

static char s_root[PATH_MAX_LEN];
static char s_said[CHECK_BYTES];
static VerbaLinea s_line;
static char s_file[CHECK_BYTES];

void reddo_said(const ReddoCfg *args)
{
    mmgr_line_put(&s_line, args->text);
}

int reddo_refused(const ReddoCfg *args)
{
    mmgr_line_put(&s_line, args->text);
    mmgr_line_ch(&s_line, '\n');
    return 1;
}

// the path `name` of the folder of the check into `path`
static void path_of(const char *name, char *path)
{
    VerbaLinea line = mmgr_line_over(path, PATH_MAX_LEN);
    mmgr_line_put(&line, s_root);
    mmgr_line_ch(&line, '/');
    mmgr_line_put(&line, name);
    (void)mmgr_line_finish(&line);
}

static void file_put(const char *name, const char *text)
{
    char path[PATH_MAX_LEN];
    path_of(name, path);
    check_that(
        platform_file_written(path, text, EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = text, .cap = CHECK_BYTES)),
        "a file of the check goes");
}

// 1 where the file `name` has the text `part` in it
static int file_has(const char *name, const char *part)
{
    char path[PATH_MAX_LEN];
    unsigned long long got = 0ULL;
    path_of(name, path);
    const int read = platform_file_read(path, s_file, CHECK_BYTES - 1u, &got);
    s_file[read ? got : 0ULL] = '\0';
    return read && EMBED_CALL(cellul.has, CatenaFinitaCfg, .src = s_file, .cap = CHECK_BYTES, .other = part,
                              .other_len = EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = part, .cap = CHECK_BYTES));
}

static int said_has(const char *part)
{
    return EMBED_CALL(cellul.has, CatenaFinitaCfg, .src = s_said, .cap = CHECK_BYTES, .other = part,
                      .other_len = EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = part, .cap = CHECK_BYTES)) != 0;
}

// The exit of the word `run` of reddo, whose name is `word`, with the words up to the first EMBED_NULL. A word that
// starts with `@` is a path of the folder of the check
static int word_ran(int (*run)(const ReddoWordsCfg *args), char *word, const char *const *given)
{
    static char s_words[CHECK_WORDS][PATH_MAX_LEN];
    char *words[CHECK_WORDS + 2u];
    int count = 2;
    static char program[] = "reddo";
    words[0] = program;
    words[1] = word;
    for (unsigned int at = 0u; (at < CHECK_WORDS) && (given[at] != EMBED_NULL); at += 1u)
    {
        if (given[at][0] == '@')
        {
            path_of(given[at] + 1, s_words[at]);
        }
        else
        {
            EMBED_CALL(cellul.copy, CatenaFinitaCfg, .dst = s_words[at], .src = given[at], .cap = PATH_MAX_LEN);
        }
        words[count] = s_words[at];
        count += 1;
    }
    s_line = mmgr_line_over(s_said, EMBED_SIZEOF(s_said));
    const int answer = EMBED_CALL(run, ReddoWordsCfg, .count = count, .words = words);
    (void)mmgr_line_finish(&s_line);
    return answer;
}
static char s_import[] = "import";
static char s_clean[] = "clean";
#define IMPORTED(...) word_ran(reddo_imported, s_import, (const char *const[CHECK_WORDS + 1u]){__VA_ARGS__})
#define CLEANED(...) word_ran(reddo_cleaned, s_clean, (const char *const[CHECK_WORDS + 1u]){__VA_ARGS__})

static void patterns_checked(void)
{
    char path[PATH_MAX_LEN];
    path_of("m?n*.json", path);
    ReddoPatternFiles files;
    const ReddoPatternCfg pattern = {.path = path, .files_out = &files, .owner = g_view_owner};
    const int listed = reddo_pattern_listed(&pattern);
    check_that(reddo_pattern_is(&pattern) && listed && (files.count == 2u) &&
                   EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = files.names[0], .other = "man.json",
                              .cap = REDDO_PATTERN_NAME) &&
                   EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = files.names[1], .other = "mint.json",
                              .cap = REDDO_PATTERN_NAME),
               "a pattern names the files that it matches whole, in their order");
    if (files.names != EMBED_NULL)
    {
        g_platform_guard->buf_release(files.names, g_view_owner);
    }
    const ReddoPatternCfg plain = {.path = "a*b/man.json"};
    check_that(!reddo_pattern_is(&plain), "a wildcard in a folder makes no pattern");
}

// the word `clean`: a skeleton with a key that changes no pose, one with none, and one that does not read
static void cleaned_checked(void)
{
    static const char s_keys[] = CHECK_BONES "animation nod\ntime 0\nroot.arm.rotate(deg 5)\ntime 0.5\n"
                                             "root.arm.rotate(deg 5)\ntime 1\nroot.arm.rotate(deg 5)\ntime 2\n"
                                             "root.arm.rotate(deg 7)\nend\n";
    file_put("tidy_a.skeleton", s_keys);
    file_put("tidy_b.skeleton", CHECK_BONES CHECK_ANIMATION("walk", "1"));
    check_that((CLEANED(EMBED_NULL) == 2) && (CLEANED("@tidy_a.skeleton", "--all") == 2) &&
                   file_has("tidy_a.skeleton", "time 0.5\n"),
               "words of no clean give the usage, and change no file");
    check_that((CLEANED("@tidy_?.skeleton") == 0) && !file_has("tidy_a.skeleton", "time 0.5\n") &&
                   file_has("tidy_a.skeleton", "time 1\nroot.arm.rotate(deg 5)\ntime 2\n") &&
                   file_has("tidy_b.skeleton", CHECK_BONES CHECK_ANIMATION("walk", "1")) &&
                   said_has("tidy_a.skeleton: 1 keys deleted") && said_has("tidy_b.skeleton: 0 keys deleted"),
               "clean saves each skeleton of a pattern with no key that changes no pose");
    file_put("tidy_c.skeleton", "bone\n");
    check_that((CLEANED("@tidy_c.skeleton", "@tidy_b.skeleton") == 1) && said_has("tidy_c.skeleton:1: ") &&
                   said_has("tidy_b.skeleton: 0 keys deleted"),
               "a skeleton that does not read is a refusal with its line, and the next one goes");
}

int program_main(int word_count, char **words)
{
    (void)word_count;
    (void)words;
    (void)pool_made(POOL_BYTES);
    check_folder("import_words", s_root);
    file_put("man.json", CHECK_JSON("nod"));
    file_put("mint.json", CHECK_JSON("bow"));
    file_put("moon.json", "{");
    file_put("mini.json.txt", "none");
    file_put("hero.skeleton", CHECK_BONES CHECK_ANIMATION("walk", "1"));
    file_put("other.skeleton", CHECK_BONES CHECK_ANIMATION("walk", "2") CHECK_ANIMATION("run", "3"));
    file_put("leg.skeleton", "skeleton leg\nsize 4 4\nbone root\nbone root.leg\n"
                             "animation kick\ntime 0\nroot.leg.rotate(deg 1)\nend\n");
    patterns_checked();
    cleaned_checked();
    check_that((IMPORTED(EMBED_NULL) == 2) && (IMPORTED("@man.json", "--replace") == 2) &&
                   (IMPORTED("@man.json", "--into") == 2) && (IMPORTED("@man.json", "--merge") == 2),
               "words of no import give the usage");
    check_that((IMPORTED("@m?n*.json") == 0) && file_has("man.skeleton", "animation nod\n") &&
                   file_has("mint.skeleton", "animation bow\n"),
               "each file of a pattern imports beside itself");
    check_that((IMPORTED("@moon.json", "@man.json") == 1) && said_has("moon.json"),
               "a file that does not read is a refusal, and the next one goes");
    check_that((IMPORTED("@none*.json") == 1) && said_has("none*.json"), "a pattern with no file is a refusal");
    check_that((IMPORTED("@other.skeleton", "--merge", "@hero.skeleton") == 0) &&
                   file_has("hero.skeleton", CHECK_BONES CHECK_ANIMATION("walk", "1") CHECK_ANIMATION("run", "3")) &&
                   said_has("1 animations added, 0 replaced, 1 kept"),
               "a merge adds the new animations, and keeps one whose name is there");
    check_that((IMPORTED("@other.skeleton", "--merge", "@hero.skeleton", "--animation", "walk", "--replace") == 0) &&
                   file_has("hero.skeleton", CHECK_BONES CHECK_ANIMATION("walk", "2") CHECK_ANIMATION("run", "3")),
               "with --replace the named animation takes the place of the old one");
    check_that((IMPORTED("@m?n*.json", "--merge", "@hero.skeleton") == 0) &&
                   file_has("hero.skeleton", "animation nod\n") && file_has("hero.skeleton", "animation bow\n"),
               "the files of Spine merge with no import of their own");
    check_that((IMPORTED("@leg.skeleton", "--merge", "@hero.skeleton") == 1) && said_has("leg.skeleton:7: ") &&
                   !file_has("hero.skeleton", "kick"),
               "an animation of a bone that is not there is a refusal, and the skeleton stays");
    return check_ended();
}
