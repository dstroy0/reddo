// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// reddo_pack.c: the word `pack` of reddo, which packs a folder of images as the command line of Spine does (export.h).
// The word is `reddo pack <images> <folder> <name|settings> [<name>] [--project <skeleton>] [--set <name>=<value>]`.
//
// The third argument is the path of a settings file where a file is at that path. The atlas then has the name `<name>`,
// or that of the settings file. Else the argument is the name of the atlas, and the packer has the settings that Spine
// starts from. A `pack.json` in a folder of images changes the settings for that folder.
//
// Each `--set` changes a member of the settings after their file. Each `--project` gives a skeleton, and the images
// that its meshes show keep the boxes of those meshes. The word `unpack` is `reddo unpack <atlas> <folder> [<pages>]
// [--unpremultiply] [--project <skeleton>]`. It writes each image of the atlas into the folder (atlas_unpack.h). The
// pages are in the folder `<pages>`, or beside the atlas. With
// `--project`, the pixels outside the meshes of an image from Polygons are clear.
//
// The work of the two words is that of the two panes of reddo (skeleton_packer.h).
//
// The two words open no window. A refusal goes to the standard error with the path of its file, the line and the reason
#include "../../includes/reddo/reddo2d/answer.h"
#include "../../includes/reddo/reddo2d/export_settings.h"
#include "base/system_calls/command_line_base_calls.h"
#include "reddo.h"
#include "reddo_pattern.h"
#include "skeleton/skeleton_packer.h"

// the owner of the cells of the pack, the owner of reddo
#define REDDO_PACK_OWNER g_reddo_owner
// the arguments of an unpack at most, the two words of the program among them
#define REDDO_UNPACK_ARGUMENTS 5u
// the option for straight colors
#define REDDO_UNPACK_STRAIGHT "--unpremultiply"
// the skeletons of a pack or of an unpack at most
#define REDDO_PACK_PROJECTS 64u
// the changes of the settings of a pack at most
#define REDDO_PACK_SETS 64u
// the arguments before the first option, the two words of the program among them
#define REDDO_PACK_ARGUMENTS 6u

// The words of a pack: the images, the folder, the name or the settings, and the name. Those of an unpack are the
// atlas, the folder and the pages. A word that is not there is EMBED_NULL. Then come the skeletons and their count, and
// the changes of the settings and theirs. Last is 1 in `straight` for the option of an unpack
typedef struct
{
    const char *words[REDDO_PACK_ARGUMENTS];
    const char *projects[REDDO_PACK_PROJECTS];
    unsigned int projects_count;
    const char *sets[REDDO_PACK_SETS];
    unsigned int sets_count;
    unsigned int straight;
} ReddoPackWords;

// a run of reddo packs one folder or unpacks one atlas
static ReddoPackWords s_words;
static Reddo2dSheet s_sheet;

// The skeleton that the path `path` names put into `words`, or each skeleton of a path with wildcards
// (reddo_pattern.h). 1, or 0 for more skeletons than a run takes, and for a pattern that names none
static int pack_projects_read(const char *path, ReddoPackWords *words)
{
    // the paths last as long as the run, which reads its words one time
    static char s_paths[REDDO_PACK_PROJECTS][PATH_MAX_LEN];
    static const char *const s_ends[] = {".skeleton"};
    const ReddoPatternCfg pattern = {.path = path};
    if (!reddo_pattern_is(&pattern))
    {
        const int fits = words->projects_count < REDDO_PACK_PROJECTS;
        words->projects[words->projects_count % REDDO_PACK_PROJECTS] = path;
        words->projects_count += fits ? 1u : 0u;
        return fits;
    }
    ReddoPatternFiles files;
    int whole = EMBED_CALL(reddo_pattern_listed, ReddoPatternCfg, .path = path, .ends_read = s_ends, .ends = 1u,
                           .files_out = &files, .owner = REDDO_PACK_OWNER) &&
                (files.count != 0u) && (files.count <= (REDDO_PACK_PROJECTS - words->projects_count));
    for (unsigned int at = 0u; whole && (at < files.count); at += 1u)
    {
        VerbaLinea line = mmgr_line_over(s_paths[words->projects_count], PATH_MAX_LEN);
        mmgr_line_put(&line, files.folder);
        mmgr_line_put(&line, "/");
        mmgr_line_put(&line, files.names[at]);
        whole = mmgr_line_finish(&line) != 0u;
        words->projects[words->projects_count] = s_paths[words->projects_count];
        words->projects_count += 1u;
    }
    if (files.names != EMBED_NULL)
    {
        g_platform_guard->buf_release(files.names, REDDO_PACK_OWNER);
    }
    return whole;
}

// The arguments of the word put into `words`. The answer is the count of those that are no option, or 0 where they are
// those of no pack and of no unpack
static unsigned int pack_words_read(const ReddoWordsCfg *args, ReddoPackWords *words)
{
    unsigned int count = 0u;
    for (int at = 0; at < args->count; at += 1)
    {
        const char *const word = args->words[at];
        if (EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = word, .other = "--project", .cap = EMBED_SIZEOF("--project")))
        {
            at += 1;
            if ((at >= args->count) || !pack_projects_read(args->words[at], words))
            {
                return 0;
            }
        }
        else if (EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = word, .other = "--set", .cap = EMBED_SIZEOF("--set")))
        {
            at += 1;
            if ((at >= args->count) || (words->sets_count >= REDDO_PACK_SETS))
            {
                return 0;
            }
            words->sets[words->sets_count] = args->words[at];
            words->sets_count += 1u;
        }
        else if (EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = word, .other = REDDO_UNPACK_STRAIGHT,
                            .cap = EMBED_SIZEOF(REDDO_UNPACK_STRAIGHT)))
        {
            words->straight = 1u;
        }
        else if (count < REDDO_PACK_ARGUMENTS)
        {
            words->words[count] = word;
            count += 1u;
        }
        else
        {
            return 0;
        }
    }
    return count;
}

// the refusal `answer` at the line `line` of the file at `path` said. The answer is 1
static int pack_refused(const char *path, unsigned int answer, unsigned int line)
{
    char said[PATH_MAX_LEN + ERR_MSG_MAX_LEN];
    VerbaLinea refusal = mmgr_line_over(said, EMBED_SIZEOF(said));
    mmgr_line_put(&refusal, path);
    if (line != 0u)
    {
        mmgr_line_ch(&refusal, ':');
        mmgr_line_decimal(&refusal, line, 1u);
    }
    mmgr_line_put(&refusal, ": ");
    mmgr_line_put(&refusal, EMBED_CALL(reddo2d_answer.reason, Reddo2dAnswerCfg, .answer = answer));
    mmgr_line_ch(&refusal, '\n');
    (void)mmgr_line_finish(&refusal);
    EMBED_CALL(reddo_said, ReddoCfg, .text = said);
    return 1;
}

int reddo_unpacked(const ReddoWordsCfg *args)
{
    const unsigned int count = pack_words_read(args, &s_words);
    if ((count < (REDDO_UNPACK_ARGUMENTS - 1u)) || (count > REDDO_UNPACK_ARGUMENTS) || (s_words.sets_count != 0u))
    {
        EMBED_CALL(reddo_said, ReddoCfg, .text = command_line_message("reddo.unpack-usage"));
        EMBED_CALL(reddo_said, ReddoCfg, .text = "\n");
        return 2;
    }
    char refused[REDDO2D_ART_PATH] = {0};
    unsigned int line = 0u;
    const unsigned int answer =
        EMBED_CALL(reddo_skeleton_packer.unpacked, ReddoSkeletonPackerCfg, .path = s_words.words[2],
                   .out = s_words.words[3], .pages = s_words.words[4], .straight = s_words.straight,
                   .projects_read = s_words.projects, .projects = s_words.projects_count, .sheet = &s_sheet,
                   .refused_out = refused, .line_out = &line, .owner = REDDO_PACK_OWNER);
    return (answer == REDDO2D_READ) ? 0 : pack_refused(refused, answer, line);
}

int reddo_packed(const ReddoWordsCfg *args)
{
    // a run of reddo packs one folder
    static Reddo2dExportSettings s_settings;
    if ((pack_words_read(args, &s_words) < (REDDO_PACK_ARGUMENTS - 1u)) || (s_words.straight != 0u))
    {
        EMBED_CALL(reddo_said, ReddoCfg, .text = command_line_message("reddo.pack-usage"));
        EMBED_CALL(reddo_said, ReddoCfg, .text = "\n");
        return 2;
    }
    const char *const images = s_words.words[2];
    const char *const out = s_words.words[3];
    const char *const given = s_words.words[4];
    char name[REDDO2D_CHAIN_BYTES] = {0};
    unsigned int line = 0u;
    unsigned long long size = 0ULL;
    EMBED_CALL(reddo2d_export_settings.begun, Reddo2dExportSettingsCfg, .settings = &s_settings);
    const int filed = !platform_folder_is(given) && platform_file_size(given, &size);
    if (filed)
    {
        const unsigned int answer =
            EMBED_CALL(reddo_skeleton_packer.loaded, ReddoSkeletonPackerCfg, .path = given,
                       .packer = &s_settings.packer, .owner = REDDO_PACK_OWNER, .line_out = &line);
        if (answer != REDDO2D_READ)
        {
            return pack_refused(given, answer, line);
        }
    }
    for (unsigned int at = 0u; at < s_words.sets_count; at += 1u)
    {
        const char *const change = s_words.sets[at];
        // a word of a command line is far inside an unsigned int
        const unsigned int length =
            (unsigned int)EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = change, .cap = PATH_MAX_LEN);
        const unsigned int changed = EMBED_CALL(
            reddo2d_export_settings.changed, Reddo2dExportSettingsCfg, .text = change, .length = length,
            .settings = &s_settings, .packer = &s_settings.packer, .owner = REDDO_PACK_OWNER, .line_out = &line);
        if (changed != REDDO2D_READ)
        {
            return pack_refused(change, changed, 0u);
        }
    }
    if (filed && !EMBED_CALL(reddo_path_stemmed, ReddoPathCfg, .path = given, .name_out = name))
    {
        return pack_refused(given, REDDO2D_TEXT_LONG, 0u);
    }
    const char *const named = (s_words.words[5] != EMBED_NULL) ? s_words.words[5] : (filed ? name : given);
    char refused[REDDO2D_ART_PATH] = {0};
    const unsigned int answer = EMBED_CALL(
        reddo_skeleton_packer.packed, ReddoSkeletonPackerCfg, .path = images, .out = out, .name = named,
        .packer_read = &s_settings.packer, .projects_read = s_words.projects, .projects = s_words.projects_count,
        .refused_out = refused, .sheet = &s_sheet, .owner = REDDO_PACK_OWNER, .line_out = &line);
    return (answer == REDDO2D_READ) ? 0 : pack_refused(refused, answer, line);
}
