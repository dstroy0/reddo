// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// reddo_export.c: the word `export` of reddo. `reddo export <skeleton> <folder> <export> [--clean]` exports a skeleton
// as the command line of Spine does (export.h). The export is `json`, `json+pack`, `binary`, `binary+pack` or `html`.
// Else it is the path of a settings file that Save of the Export dialog gives (export_settings.h).
//
// `reddo export <settings> [--clean]` takes the skeleton and the folder from `input` and `output` of the settings. In
// place of a skeleton, a folder or a path with wildcards exports each skeleton of it, in the order of their names. With
// Skeletons at the one that the settings name, that one alone goes out. The images of each skeleton of a folder go into
// a folder with its name.
//
// `reddo export <map> <folder> tiled` exports a map text, and `reddo export <sprite> <folder> aseprite` a sprite text
// (reddo_asset_text.c).
//
// The word opens no window. A refusal goes to the standard error as a compiler gives a fault: the path, the line and
// the reason. The path is that of the settings for a refusal of the settings
#include "../../includes/reddo/reddo2d/export.h"
#include "../../includes/reddo/reddo2d/export_sink.h"
#include "../../includes/reddo/reddo2d/statement.h"
#include "base/system_calls/command_line_base_calls.h"
#include "reddo.h"
#include "reddo_pattern.h"
#include "text/messages/messages.h"

// the owner of the cells of the export, the owner of reddo
#define REDDO_EXPORT_OWNER g_reddo_owner

// A word of an export: its text, its format, and 1 where it packs an atlas
typedef struct
{
    const char *word;
    unsigned int format;
    unsigned int pack;
} ReddoExportWord;

static const ReddoExportWord s_words[] = {
    {"json", REDDO2D_FORMAT_JSON, 0u},     {"json+pack", REDDO2D_FORMAT_JSON, 1u},
    {"binary", REDDO2D_FORMAT_BINARY, 0u}, {"binary+pack", REDDO2D_FORMAT_BINARY, 1u},
    {"html", REDDO2D_FORMAT_HTML, 0u},
};
// the end of the name of a skeleton file
#define REDDO_EXPORT_END ".skeleton"
// the bytes of the warnings of an export at most
#define REDDO_EXPORT_NOTES 1048576u
#define REDDO_EXPORT_WORDS (EMBED_SIZEOF(s_words) / EMBED_SIZEOF(s_words[0]))

// The option that changes a member of the settings, and those of a run at most
#define REDDO_EXPORT_SET "--set"
#define REDDO_EXPORT_SETS 64u
// the words of an export at most with no options, the two words of the program among them
#define REDDO_EXPORT_ARGUMENTS 5u

// The words of a run that are no option, with their count, and the changes of its options. `cleans` is 1 for --clean,
// and `every` for --export-all
typedef struct
{
    // a project of LDtk has the folder of its maps after its program
    const char *words[REDDO_EXPORT_ARGUMENTS + 1u];
    unsigned int count;
    const char *sets[REDDO_EXPORT_SETS];
    unsigned int sets_count;
    int cleans;
    int every;
} ReddoExportRun;

// 1 where the word `one` is `other`
static int export_word_is(const char *one, const char *other)
{
    return EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = one, .other = other, .cap = PATH_MAX_LEN) != 0;
}

// The settings of the export `word` into `settings`: those of a word of the table, or those of the file at the path
// `word`. The answer is REDDO2D_READ, or a refusal of the file at the line in `line_out`
static unsigned int export_settings_read(const char *word, Reddo2dExportSettings *settings, unsigned int *line_out)
{
    for (unsigned int at = 0u; at < REDDO_EXPORT_WORDS; at += 1u)
    {
        if (export_word_is(word, s_words[at].word))
        {
            EMBED_CALL(reddo2d_export_settings.begun, Reddo2dExportSettingsCfg, .settings = settings,
                       .format = s_words[at].format);
            settings->pack = s_words[at].pack;
            return REDDO2D_READ;
        }
    }
    char *text = EMBED_NULL;
    unsigned long long got = 0ULL;
    unsigned int answer = EMBED_CALL(reddo_file_read, ReddoFileCfg, .path = word, .text_out = &text, .got_out = &got);
    // the text is below REDDO2D_FILE_BYTES, as the read checks, and fits an unsigned int
    answer = (answer == REDDO2D_READ) ? EMBED_CALL(reddo2d_export_settings.read, Reddo2dExportSettingsCfg, .text = text,
                                                   .length = (unsigned int)got, .settings = settings,
                                                   .owner = REDDO_EXPORT_OWNER, .line_out = line_out)
                                      : answer;
    if (text != EMBED_NULL)
    {
        g_platform_guard->buf_release(text, REDDO_EXPORT_OWNER);
    }
    return answer;
}

// The refusal `answer` of the step `step` at the line `line` of the file at `path` said. The answer is 1
static int export_refused(const char *path, const Reddo2dSheet *sheet, unsigned int answer, unsigned int line,
                          unsigned int step)
{
    char said[PATH_MAX_LEN + ERR_MSG_MAX_LEN];
    VerbaLinea refusal = mmgr_line_over(said, EMBED_SIZEOF(said));
    EMBED_CALL(reddo2d_sheet.refusal_put, Reddo2dSheetCfg, .sheet = (Reddo2dSheet *)sheet, .path = path,
               .answer = answer, .line = line, .step = step, .text_out = &refusal);
    mmgr_line_ch(&refusal, '\n');
    (void)mmgr_line_finish(&refusal);
    EMBED_CALL(reddo_said, ReddoCfg, .text = said);
    return 1;
}

// Each warning of the export on the text `notes` said for the file at `path`, a line each. A warning is a line
// `<line>: <text>` (export.h)
static void export_warned(const char *path, PlatformText *notes)
{
    const char *const bytes = platform_text_bytes(notes);
    const embed_word size = (bytes != EMBED_NULL) ? (embed_word)platform_text_size(notes) : 0u;
    embed_word at = 0u;
    while (at < size)
    {
        const char *const end =
            EMBED_CALL(cellul.chr, CatenaFinitaCfg, .src = bytes + at, .cap = size - at, .byte = '\n');
        // the end lies inside the text, at or after the start of the line
        const embed_word length = (end != EMBED_NULL) ? (embed_word)(end - (bytes + at)) : (size - at);
        char said[PATH_MAX_LEN + ERR_MSG_MAX_LEN];
        VerbaLinea line = mmgr_line_over(said, EMBED_SIZEOF(said));
        mmgr_line_put(&line, path);
        mmgr_line_ch(&line, ':');
        const embed_word digits =
            EMBED_CALL(cellul.span, CatenaFinitaCfg, .src = bytes + at, .cap = length, .other = "0123456789");
        (void)mmgr_line_put_n(&line, bytes + at, digits);
        mmgr_line_put(&line, ": ");
        mmgr_line_put(&line, command_line_message("export.warning"));
        (void)mmgr_line_put_n(&line, bytes + at + digits, length - digits);
        mmgr_line_ch(&line, '\n');
        (void)mmgr_line_finish(&line);
        EMBED_CALL(reddo_said, ReddoCfg, .text = said);
        at += length + 1u;
    }
}

// The names of the skeletons that a run exported, with their count, for the paths that name several
typedef struct
{
    char (*names)[REDDO2D_CHAIN_BYTES];
    unsigned int count;
} ReddoExportNames;

// The name of the skeleton of the `length` bytes at `text` kept in `names`, which has room for it. 1, or 0 where one
// before it has the name, whatever its case, as a file system can take the two for one file. A text with no name keeps
// none, and its read gives the refusal
static int export_name_kept(ReddoExportNames *names, const char *text, unsigned int length)
{
    unsigned int at = 0u;
    char *const name = names->names[names->count];
    name[0] = '\0';
    while ((name[0] == '\0') && (at < length))
    {
        const StatementLine line = statement_line(text, length, at);
        StatementWord words[REDDO2D_WORDS];
        unsigned int count = 0u;
        const int heads = (statement_words_split(line.text, line.length, words, &count) == REDDO2D_READ) &&
                          (count > 1u) && statement_word_is(words[0], "skeleton");
        if (heads && (words[1].length < REDDO2D_CHAIN_BYTES))
        {
            EMBED_CALL(memor.cpy, MemoriaCfg, .dst = name, .src = words[1].text, .bytes = words[1].length);
            name[words[1].length] = '\0';
        }
        at = heads ? length : line.next;
    }
    int alone = 1;
    for (unsigned int other = 0u; (name[0] != '\0') && (other < names->count); other += 1u)
    {
        alone = alone && !EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = names->names[other], .other = name,
                                     .cap = REDDO2D_CHAIN_BYTES, .ci = 1);
    }
    names->count += (alone && (name[0] != '\0')) ? 1u : 0u;
    return alone;
}

// The skeleton at `path` exported by `settings` into `out` (export.h). The call makes its folder where that is not
// there. A data file of a name that `names` has is a refusal, and EMBED_NULL is a run of one skeleton. The answer is 0,
// or 1 for a refusal
static int export_written(const char *path, const char *out, const Reddo2dExportSettings *settings,
                          ReddoExportNames *names)
{
    // the skeletons of a folder export one after the other, and each export gives its cells back
    static Reddo2dSheet s_sheet;
    char *text = EMBED_NULL;
    unsigned long long got = 0ULL;
    unsigned int answer = EMBED_CALL(reddo_file_read, ReddoFileCfg, .path = path, .text_out = &text, .got_out = &got);
    // a data file has the name of its skeleton, and the images of each skeleton have a folder of their own
    const int alike = (answer == REDDO2D_READ) && (names != EMBED_NULL) && (settings->format <= REDDO2D_FORMAT_BINARY);
    // the text is below REDDO2D_FILE_BYTES, as the read checks, and fits an unsigned int
    answer = (alike && !export_name_kept(names, text, (unsigned int)got)) ? REDDO2D_TWICE : answer;
    char made[REDDO2D_ART_PATH];
    EMBED_CALL(reddo_path_foldered, ReddoPathCfg, .path = out, .format = settings->format, .name_out = made);
    answer = ((answer == REDDO2D_READ) && !platform_folders_made(made, 0755u)) ? REDDO2D_UNWRITTEN : answer;
    char folder[PATH_MAX_LEN];
    if (!EMBED_CALL(path_out_type_internal.path_parent, PathOutTypeCtx, .path = path, .out = folder))
    {
        folder[0u] = '.';
        folder[1u] = '\0';
    }
    unsigned int line = 0u;
    unsigned int step = REDDO2D_SHEET_SKELETON;
    char name[REDDO2D_CHAIN_BYTES];
    const int named = EMBED_CALL(reddo_path_stemmed, ReddoPathCfg, .path = path, .name_out = name);
    PlatformText notes;
    platform_text_begun(&notes, REDDO_EXPORT_NOTES, platform_owner_place(REDDO_EXPORT_OWNER), PLATFORM_TIER_MOVABLE);
    // the text is below REDDO2D_FILE_BYTES, as the read checks, and fits an unsigned int
    answer = (answer == REDDO2D_READ)
                 ? EMBED_CALL(reddo2d_export.ran, Reddo2dExportCfg, .text = text, .length = (unsigned int)got,
                              .folder = folder, .out = out, .settings_read = settings,
                              .project = named ? name : EMBED_NULL, .skin = REDDO2D_NONE, .sheet = &s_sheet,
                              .owner = REDDO_EXPORT_OWNER, .line_out = &line, .step_out = &step, .notes_out = &notes)
                 : answer;
    export_warned(path, &notes);
    platform_text_ended(&notes);
    if (text != EMBED_NULL)
    {
        g_platform_guard->buf_release(text, REDDO_EXPORT_OWNER);
    }
    return (answer == REDDO2D_READ) ? 0 : export_refused(path, &s_sheet, answer, line, step);
}

// 1 where the word `out` needs no slash after it. A data format takes its folder with none, and a path can have one at
// its end. An export of images can also give the path of its file, with the end of the format. `several` is 1 for a
// folder of skeletons
static int export_filed(const char *out, const Reddo2dExportSettings *settings, int several)
{
    const char *const end = EMBED_CALL(reddo2d_export_sink.extension, Reddo2dExportSinkCfg, .settings_read = settings);
    const embed_word length = EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = out, .cap = REDDO2D_ART_PATH);
    const embed_word ends = EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = end, .cap = REDDO2D_SETTING_BYTES);
    const int slashed = (length != 0u) && ((out[length - 1u] == '/') || (out[length - 1u] == '\\'));
    const int file =
        !several && (length > ends) &&
        EMBED_CALL(cellul.starts, CatenaFinitaCfg, .src = out + length - ends, .cap = ends, .other = end, .ci = 1);
    return (settings->format <= REDDO2D_FORMAT_BINARY) || slashed || file;
}

// The skeleton `name` of the folder `input` exported into `out`. The images of a skeleton go into a folder with its
// name, as two skeletons can have an animation of one name. The answer is 0, or 1 for a refusal
static int export_named(const char *input, const char *name, const char *out, const Reddo2dExportSettings *settings,
                        ReddoExportNames *names)
{
    static const Reddo2dSheet s_none;
    char path[PATH_MAX_LEN];
    char into[PATH_MAX_LEN];
    char stem[REDDO2D_CHAIN_BYTES];
    const int stemmed = EMBED_CALL(reddo_path_stemmed, ReddoPathCfg, .path = name, .name_out = stem);
    const int single = (settings->skeleton_type == REDDO2D_EXPORT_SINGLE) && (settings->skeleton[0] != '\0');
    if (stemmed && single && !export_word_is(settings->skeleton, stem))
    {
        return 0;
    }
    VerbaLinea line = mmgr_line_over(path, EMBED_SIZEOF(path));
    mmgr_line_put(&line, input);
    mmgr_line_ch(&line, '/');
    mmgr_line_put(&line, name);
    int whole = stemmed && (mmgr_line_finish(&line) != 0u);
    line = mmgr_line_over(into, EMBED_SIZEOF(into));
    mmgr_line_put(&line, out);
    if (settings->format > REDDO2D_FORMAT_BINARY)
    {
        mmgr_line_put(&line, stem);
        mmgr_line_ch(&line, '/');
    }
    whole = (mmgr_line_finish(&line) != 0u) && whole;
    return whole ? export_written(path, into, settings, names)
                 : export_refused(name, &s_none, REDDO2D_TEXT_LONG, 0u, REDDO2D_SHEET_SKELETON);
}

// Each skeleton that the path `input` names exported into `out`: those of a folder, or those of a pattern
// (reddo_pattern.h). A refusal of one skeleton does not stop the next one. The answer is 0, or 1 for a refusal and for
// a path that names no skeleton
static int export_several(const char *input, const char *out, const Reddo2dExportSettings *settings)
{
    static const Reddo2dSheet s_none;
    static const char *const s_ends[] = {REDDO_EXPORT_END};
    ReddoPatternFiles files;
    const int listed = EMBED_CALL(reddo_pattern_listed, ReddoPatternCfg, .path = input, .ends_read = s_ends, .ends = 1u,
                                  .files_out = &files, .owner = REDDO_EXPORT_OWNER);
    if (!listed || (files.count == 0u))
    {
        return export_refused(input, &s_none, REDDO2D_UNREAD, 0u, REDDO2D_SHEET_SKELETON);
    }
    // each name takes a place, and the test of the last one needs one more
    ReddoExportNames names = {.names = g_platform_guard->temporary_buf_alloc(
                                  ((embed_word)files.count + 1u) * REDDO2D_CHAIN_BYTES, REDDO_EXPORT_OWNER)};
    if (names.names == EMBED_NULL)
    {
        g_platform_guard->buf_release(files.names, REDDO_EXPORT_OWNER);
        return export_refused(input, &s_none, REDDO2D_NO_CELL, 0u, REDDO2D_SHEET_SKELETON);
    }
    int refused = 0;
    for (unsigned int at = 0u; at < files.count; at += 1u)
    {
        refused = (export_named(files.folder, files.names[at], out, settings, &names) != 0) || refused;
    }
    g_platform_guard->buf_release(names.names, REDDO_EXPORT_OWNER);
    g_platform_guard->buf_release(files.names, REDDO_EXPORT_OWNER);
    return refused ? 1 : 0;
}

// The words of the run `args` put into `run`. 1, or 0 where they are those of no export
static int export_run_read(const ReddoWordsCfg *args, ReddoExportRun *run)
{
    for (int at = 0; at < args->count; at += 1)
    {
        const char *const word = args->words[at];
        if (export_word_is(word, "--clean"))
        {
            run->cleans = 1;
        }
        else if (export_word_is(word, "--export-all"))
        {
            run->every = 1;
        }
        else if (export_word_is(word, REDDO_EXPORT_SET))
        {
            at += 1;
            if ((at >= args->count) || (run->sets_count >= REDDO_EXPORT_SETS))
            {
                return 0;
            }
            run->sets[run->sets_count] = args->words[at];
            run->sets_count += 1u;
        }
        else if (run->count <= REDDO_EXPORT_ARGUMENTS)
        {
            run->words[run->count] = word;
            run->count += 1u;
        }
        else
        {
            return 0;
        }
    }
    const int merges =
        (run->count > REDDO_EXPORT_ARGUMENTS) && export_word_is(run->words[REDDO_EXPORT_ARGUMENTS - 1u], "ldtk");
    return merges || (run->count == REDDO_EXPORT_ARGUMENTS) || (run->count == 3u);
}

// The version of the program that the changes of `run` give an asset into `version`, EMBED_NULL for none. An asset
// takes no other setting: 1, or 0 with the refusal said
static int export_version_read(const ReddoExportRun *run, const char **version)
{
    *version = EMBED_NULL;
    for (unsigned int at = 0u; at < run->sets_count; at += 1u)
    {
        const char *const set = run->sets[at];
        const embed_word length = EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = set, .cap = PATH_MAX_LEN);
        // a word of a command line is far inside an unsigned int
        *version = EMBED_CALL(reddo2d_export_settings.version, Reddo2dExportSettingsCfg, .text = set,
                              .length = (unsigned int)length);
        if (*version == EMBED_NULL)
        {
            char said[PATH_MAX_LEN + ERR_MSG_MAX_LEN];
            VerbaLinea line = mmgr_line_over(said, EMBED_SIZEOF(said));
            command_line_message_put(&(MessageCfg){.id = "reddo.export-asset-set",
                                                   .out = &line,
                                                   .names = (const char *const[]){"name"},
                                                   .values = (const char *const[]){set},
                                                   .count = 1u});
            mmgr_line_ch(&line, '\n');
            (void)mmgr_line_finish(&line);
            EMBED_CALL(reddo_said, ReddoCfg, .text = said);
            return 0;
        }
    }
    return 1;
}

int reddo_exported(const ReddoWordsCfg *args)
{
    // a run of reddo exports one time
    static ReddoExportRun s_run;
    s_run = (ReddoExportRun){0};
    if (!export_run_read(args, &s_run))
    {
        EMBED_CALL(reddo_said, ReddoCfg, .text = command_line_message("reddo.export-usage"));
        EMBED_CALL(reddo_said, ReddoCfg, .text = "\n");
        return 2;
    }
    // a text of an asset has one setting, the version of its program
    const char *const program = s_run.words[REDDO_EXPORT_ARGUMENTS - 1u];
    const char *version = EMBED_NULL;
    const int asset = (s_run.count >= REDDO_EXPORT_ARGUMENTS) && reddo_asset_word(program);
    if (asset && !export_version_read(&s_run, &version))
    {
        return 2;
    }
    // a project that takes the changes of its maps keeps its own version
    if ((s_run.count > REDDO_EXPORT_ARGUMENTS) && (version == EMBED_NULL))
    {
        return reddo_project_merged(s_run.words[2], s_run.words[3], s_run.words[REDDO_EXPORT_ARGUMENTS]) ? 0 : 1;
    }
    if (asset)
    {
        return reddo_asset_exported(s_run.words[2], s_run.words[3], program, version) ? 0 : 1;
    }
    // a run of reddo exports by one settings file
    static Reddo2dExportSettings s_settings;
    static const Reddo2dSheet s_none;
    unsigned int line = 0u;
    const char *const word = s_run.words[s_run.count - 1u];
    unsigned int answer = export_settings_read(word, &s_settings, &line);
    // a refusal of a change names the change
    const char *refused = word;
    for (unsigned int at = 0u; (answer == REDDO2D_READ) && (at < s_run.sets_count); at += 1u)
    {
        refused = s_run.sets[at];
        // a word of a command line is far inside an unsigned int
        const unsigned int length =
            (unsigned int)EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = refused, .cap = PATH_MAX_LEN);
        answer = EMBED_CALL(reddo2d_export_settings.changed, Reddo2dExportSettingsCfg, .text = refused,
                            .length = length, .settings = &s_settings, .owner = REDDO_EXPORT_OWNER, .line_out = &line);
    }
    refused = (answer == REDDO2D_READ) ? word : refused;
    const int given = s_run.count == REDDO_EXPORT_ARGUMENTS;
    const int whole = given || ((s_settings.input[0] != '\0') && (s_settings.output[0] != '\0'));
    // the word of an export alone, and a file with no `input` or no `output`, give no path
    answer = ((answer == REDDO2D_READ) && !whole) ? REDDO2D_NO_HEAD : answer;
    if (answer != REDDO2D_READ)
    {
        return export_refused(refused, &s_none, answer, line, REDDO2D_SHEET_SKELETON);
    }
    s_settings.clean = s_run.cleans ? 1u : s_settings.clean;
    s_settings.every = s_run.every ? 1u : s_settings.every;
    const char *const input = given ? s_run.words[2] : s_settings.input;
    const ReddoPatternCfg pattern = {.path = input};
    const int folder_given = platform_folder_is(input);
    const int several = folder_given || reddo_pattern_is(&pattern);
    char out[REDDO2D_ART_PATH];
    VerbaLinea path = mmgr_line_over(out, EMBED_SIZEOF(out));
    char folder[PATH_MAX_LEN];
    char output[REDDO2D_ART_PATH] = "";
    if (!EMBED_CALL(path_out_type_internal.path_parent, PathOutTypeCtx, .path = input, .out = folder))
    {
        // a name alone is in the folder at hand
        EMBED_CALL(cellul.copy, CatenaFinitaCfg, .dst = folder, .src = ".", .cap = EMBED_SIZEOF(folder));
    }
    // the output of the settings is a path from the folder of the skeleton
    const int beside = given || EMBED_CALL(reddo_path_whole, ReddoPathCfg, .path = s_settings.output,
                                           .folder = folder_given ? input : folder, .name_out = output);
    mmgr_line_put(&path, given ? s_run.words[3] : output);
    if (given && !export_filed(s_run.words[3], &s_settings, several))
    {
        mmgr_line_ch(&path, '/');
    }
    if (!beside || (mmgr_line_finish(&path) == 0u))
    {
        return export_refused(word, &s_none, REDDO2D_TEXT_LONG, 0u, REDDO2D_SHEET_SKELETON);
    }
    return several ? export_several(input, out, &s_settings) : export_written(input, out, &s_settings, EMBED_NULL);
}
