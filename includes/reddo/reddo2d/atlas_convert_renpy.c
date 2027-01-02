// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// atlas_convert_renpy.c: the images of a script of Ren'Py (renpy_text.h) as the atlas of a game. Each image file is a
// page of its own (atlas_convert_file.c).
//
// The line `image <name> = "<file>"` gives a region with that name. An `image` with a block is an animation where the
// block has files and pauses alone, as `atl.py` of Ren'Py reads them. A number with no word is a pause too. A file with
// no pause after it has no time. The end of each frame rounds to a whole millisecond from the start of the animation.
//
// A block with anything else moves or changes its image, and an atlas has no such thing. A note tells of each one
#include "atlas_convert_internal.h"
#include "cellularum_laboro/cellularum_laboro.h"
#include "godot_text_internal.h"
#include "text/messages/messages.h"

// The atlas on its way: its files and its regions, whose tables are not there in the first walks. `images` is the place
// of the ends of an image file in the ruleset
typedef struct
{
    const Reddo2dAtlasConvertCfg *args;
    const Reddo2dRules *rules;
    AtlasFile *files;
    unsigned int files_count;
    Reddo2dAtlas atlas;
    unsigned int answer;
    unsigned int line;
} RenpyAtlas;

// An image: the words of its name in the statement, from 1 to `to`, and its place in the text
typedef struct
{
    char name[REDDO2D_CHAIN_BYTES];
    unsigned int line;
    unsigned int frames;
    double time;
    int moved;
    int missing;
} RenpyImage;

// whether the word `word` in quotes names an image file, by its end
static int renpy_file_is(const RenpyAtlas *atlas, StatementWord word)
{
    const char *const dot =
        EMBED_CALL(cellul.chr_last, CatenaFinitaCfg, .src = word.text, .cap = word.length, .byte = '.');
    const unsigned int place =
        EMBED_CALL(reddo2d_rules.record, Reddo2dRulesCfg, .rules_read = atlas->rules, .name = "images");
    int is = 0;
    for (unsigned int at = 0u;
         (dot != EMBED_NULL) && (place != REDDO2D_NONE) && !is && (at < atlas->rules->records[place].rules); at += 1u)
    {
        // the point lies inside the word
        const StatementWord end = {dot, word.length - (unsigned int)(dot - word.text)};
        is = statement_word_is(end, atlas->rules->rules[atlas->rules->records[place].first_rule + at].member);
    }
    return is;
}

// The next statement into the walk, with no words for what comes after the line of the script. The answer is 1, or 0 at
// the end of the text
static int renpy_next(AtlasWalk *walk)
{
    const int is = atlas_walk_next(walk);
    const unsigned int words = is ? (walk->count - (walk->body ? 1u : 0u)) : 0u;
    const int noted = (words > 2u) && statement_word_is(walk->words[words - 2u], "comment") &&
                      (walk->words[words - 2u].text[-1] != '"') && (walk->words[words - 1u].text[-1] == '"');
    walk->count -= noted ? 2u : 0u;
    return is;
}

// the note `text` about the image `image`
static void renpy_noted(const RenpyAtlas *atlas, const RenpyImage *image, const char *text)
{
    if ((atlas->atlas.regions != EMBED_NULL) && (atlas->args->notes_out != EMBED_NULL))
    {
        VerbaLinea *const out = &atlas->args->notes_out->line;
        mmgr_line_put(out, "0: ");
        command_line_message_put(&(MessageCfg){.id = text,
                                               .out = out,
                                               .names = (const char *const[]){"name"},
                                               .values = (const char *const[]){image->name},
                                               .count = 1u});
        mmgr_line_ch(out, '\n');
    }
}

// the words of the statement from 1 to `to` with a blank between them as the name of `image`: 1, or 0 past its bound
static int renpy_named(const AtlasWalk *walk, unsigned int to, RenpyImage *image)
{
    VerbaLinea line = mmgr_line_over(image->name, EMBED_SIZEOF(image->name));
    for (unsigned int at = 1u; at < to; at += 1u)
    {
        mmgr_line_put(&line, (at != 1u) ? " " : "");
        (void)mmgr_line_put_n(&line, walk->words[at].text, walk->words[at].length);
    }
    return mmgr_line_finish(&line) != 0u;
}

// `time` in milliseconds as a whole number, a half up
static unsigned int renpy_time(double time)
{
    // a time past the bound is no time of a frame
    return ((time >= 0.0) && (time < 4e9)) ? (unsigned int)(time + 0.5) : 0u;
}

// The file `path` as the frame `index` of `image`, from the time `from` to its own. A walk with no tables counts it,
// and one with the files alone puts the file
static void renpy_frame_put(RenpyAtlas *atlas, const RenpyImage *image, StatementWord path, embed_i32 index,
                            double from)
{
    if (atlas->atlas.regions == EMBED_NULL)
    {
        if (atlas->files != EMBED_NULL)
        {
            atlas->files[atlas->files_count] = (AtlasFile){.path = path, .line = image->line};
        }
        atlas->files_count += 1u;
        return;
    }
    const unsigned int page = atlas_file_page(atlas->files, atlas->files_count, path);
    const Reddo2dAtlasPage *const own = &atlas->atlas.pages[(page != REDDO2D_NONE) ? page : 0u];
    Reddo2dAtlasRegion *const region = &atlas->atlas.regions[atlas->atlas.regions_count];
    *region = (Reddo2dAtlasRegion){.page = (page != REDDO2D_NONE) ? page : 0u,
                                   .index = index,
                                   .width = own->width,
                                   .height = own->height,
                                   .original_width = own->width,
                                   .original_height = own->height,
                                   .duration = renpy_time(image->time) - renpy_time(from),
                                   .line = image->line};
    (void)EMBED_CALL(cellul.copy, CatenaFinitaCfg, .dst = region->name, .src = image->name, .cap = REDDO2D_CHAIN_BYTES);
    atlas->atlas.regions_count += 1u;
}

// The word `word` as a number. Python also takes one with no digit before its point, as `.5`
static int renpy_number(StatementWord word, double *number)
{
    char own[64];
    VerbaLinea line = mmgr_line_over(own, EMBED_SIZEOF(own));
    mmgr_line_put(&line, ((word.length != 0u) && (word.text[0] == '.')) ? "0" : "");
    (void)mmgr_line_put_n(&line, word.text, word.length);
    // the number is below the 64 bytes of its room
    const unsigned int length = (unsigned int)mmgr_line_finish(&line);
    return (length != 0u) && (statement_number((StatementWord){own, length}, number) == REDDO2D_READ);
}

// The next statement of the block of an image. The answer is 1 for a file into `path`, 2 for a pause into `pause` in
// milliseconds, 3 for another statement, or 0 at the end of the block
static int renpy_step(const RenpyAtlas *atlas, AtlasWalk *walk, unsigned int own, StatementWord *path, double *pause)
{
    if (!renpy_next(walk) || (walk->inside < own))
    {
        return 0;
    }
    const int quoted = walk->words[0].text[-1] == '"';
    const int paused = !quoted && (walk->count == 2u) && statement_word_is(walk->words[0], "pause");
    *path = walk->words[0];
    if ((walk->depth != own) || walk->body || (walk->count > 2u) || ((walk->count == 2u) && !paused))
    {
        return 3;
    }
    if (quoted)
    {
        return renpy_file_is(atlas, walk->words[0]) ? 1 : 3;
    }
    const int timed = renpy_number(walk->words[paused ? 1u : 0u], pause);
    *pause *= 1000.0;
    return (timed && (*pause >= 0.0)) ? 2 : 3;
}

// The animation `image` whose block begins at the place of `walk`, up to its end. The first look tells whether the
// block has files and pauses alone
static void renpy_animation_put(RenpyAtlas *atlas, AtlasWalk *walk, RenpyImage *image)
{
    AtlasWalk look = *walk;
    const unsigned int own = walk->inside;
    StatementWord path;
    double pause = 0.0;
    int ended = 0;
    for (int step = renpy_step(atlas, &look, own, &path, &pause); step != 0;
         step = renpy_step(atlas, &look, own, &path, &pause))
    {
        const int repeat = (step == 3) && (look.depth == own) && (look.count == 1u) && !look.body &&
                           statement_word_is(look.words[0], "repeat");
        image->moved = image->moved || ended || ((step == 3) && !repeat);
        ended = ended || repeat;
        image->frames += (step == 1) ? 1u : 0u;
        image->missing = image->missing || ((step == 1) && (atlas->atlas.regions != EMBED_NULL) &&
                                            (atlas_file_page(atlas->files, atlas->files_count, path) == REDDO2D_NONE));
    }
    const int is = (image->frames != 0u) && !image->moved;
    if ((image->frames != 0u) && image->moved)
    {
        renpy_noted(atlas, image, "reddo2d.note.image-moves");
    }
    if (is && image->missing)
    {
        renpy_noted(atlas, image, "reddo2d.note.image-missing");
    }
    StatementWord shown = {"", 0u};
    embed_i32 index = 0;
    double from = 0.0;
    const int single = image->frames == 1u;
    for (int step = renpy_step(atlas, walk, own, &path, &pause); step != 0;
         step = renpy_step(atlas, walk, own, &path, &pause))
    {
        if (!is || image->missing || (step == 3))
        {
            continue;
        }
        if (step == 2)
        {
            // the time before the first file shows nothing
            image->time += (shown.length != 0u) ? pause : 0.0;
            continue;
        }
        if (shown.length != 0u)
        {
            renpy_frame_put(atlas, image, shown, index, from);
            index += 1;
        }
        shown = path;
        from = image->time;
    }
    if (shown.length != 0u)
    {
        image->time = single ? from : image->time;
        renpy_frame_put(atlas, image, shown, single ? REDDO2D_ATLAS_NO_INDEX : index, from);
    }
}

// each image of the text, for the tables that are there
static void renpy_walked(RenpyAtlas *atlas)
{
    AtlasWalk walk = {.text = {atlas->args->text, atlas->args->length}};
    atlas->files_count = (atlas->atlas.regions == EMBED_NULL) ? 0u : atlas->files_count;
    atlas->atlas.regions_count = 0u;
    while (renpy_next(&walk))
    {
        const int image = (walk.count > 2u) && statement_word_is(walk.words[0], "image") &&
                          (walk.words[0].text[-1] != '"') && (walk.words[1].text[-1] != '"');
        RenpyImage own = {.line = walk.line};
        if (!image)
        {
            continue;
        }
        if (walk.body && renpy_named(&walk, walk.count - 1u, &own))
        {
            renpy_animation_put(atlas, &walk, &own);
            continue;
        }
        const StatementWord path = walk.words[walk.count - 1u];
        const int filed = !walk.body && (walk.count > 3u) && statement_word_is(walk.words[walk.count - 2u], "=") &&
                          (path.text[-1] == '"') && renpy_file_is(atlas, path);
        if (filed && renpy_named(&walk, walk.count - 2u, &own))
        {
            if ((atlas->atlas.regions != EMBED_NULL) &&
                (atlas_file_page(atlas->files, atlas->files_count, path) == REDDO2D_NONE))
            {
                renpy_noted(atlas, &own, "reddo2d.note.image-missing");
                continue;
            }
            renpy_frame_put(atlas, &own, path, REDDO2D_ATLAS_NO_INDEX, 0.0);
        }
    }
}

// The atlas of the files and the regions of `atlas`, whose cell has room for `files` of each. The answer is that of the
// conversion
static unsigned int renpy_written(RenpyAtlas *atlas, unsigned char *cell, unsigned int files)
{
    static const char *const s_folders[] = {ATLAS_UPWARD, ATLAS_UPWARD "images/"};
    const AtlasSearch search = {.args = atlas->args, .folders = s_folders, .folders_count = 2u, .missing = 1};
    const embed_word files_bytes = (embed_word)files * EMBED_SIZEOF(AtlasFile);
    const embed_word regions_bytes = (embed_word)files * EMBED_SIZEOF(Reddo2dAtlasRegion);
    // the files begin with a pointer, and the two other records hold numbers of 32 bits at most. Thus each is in line
    atlas->files = (AtlasFile *)(void *)cell;
    atlas->atlas.pages = (Reddo2dAtlasPage *)(void *)(cell + files_bytes + regions_bytes);
    atlas->atlas.pages_room = files;
    renpy_walked(atlas);
    unsigned int answer = atlas_files_paged(&search, atlas->files, &atlas->files_count, &atlas->atlas, &atlas->line);
    if (answer != REDDO2D_READ)
    {
        return answer;
    }
    atlas->atlas.regions = (Reddo2dAtlasRegion *)(void *)(cell + files_bytes);
    atlas->atlas.regions_room = files;
    renpy_walked(atlas);
    if (atlas->atlas.regions_count == 0u)
    {
        return REDDO2D_READ;
    }
    answer = EMBED_CALL(reddo2d_atlas.sorted, Reddo2dAtlasCfg, .atlas = &atlas->atlas, .owner = atlas->args->owner,
                        .line_out = &atlas->line);
    if (answer == REDDO2D_TWICE)
    {
        if (atlas->args->notes_out != EMBED_NULL)
        {
            mmgr_line_put(&atlas->args->notes_out->line, "0: ");
            mmgr_line_put(&atlas->args->notes_out->line, command_line_message("reddo2d.note.images-one-name"));
            mmgr_line_ch(&atlas->args->notes_out->line, '\n');
        }
        return REDDO2D_READ;
    }
    if (answer == REDDO2D_READ)
    {
        EMBED_CALL(reddo2d_atlas.written, Reddo2dAtlasCfg, .atlas_read = &atlas->atlas,
                   .out = &atlas->args->text_out->line, .form = REDDO2D_ATLAS_PRETTY);
        answer = mmgr_line_ok(&atlas->args->text_out->line) ? REDDO2D_READ : REDDO2D_TOO_LARGE;
    }
    return answer;
}

unsigned int reddo2d_atlas_renpy_converted(const Reddo2dAtlasConvertCfg *args)
{
    Reddo2dRules rules;
    void *ruled = EMBED_NULL;
    *args->line_out = 0u;
    unsigned int answer = EMBED_CALL(reddo2d_rules.bundled, Reddo2dRulesCfg, .name = "renpy", .rules = &rules,
                                     .owner = args->owner, .cell_out = &ruled, .line_out = args->line_out);
    if (answer != REDDO2D_READ)
    {
        return answer;
    }
    RenpyAtlas atlas = {.args = args, .rules = &rules, .answer = REDDO2D_READ};
    renpy_walked(&atlas);
    const unsigned int files = atlas.files_count;
    if (files > REDDO2D_REGIONS)
    {
        answer = REDDO2D_TOO_LARGE;
    }
    else if (files != 0u)
    {
        // the files are inside the bound of the regions, and so the bytes of the tables fit a size
        unsigned char *const cell = (unsigned char *)g_platform_guard->temporary_buf_alloc(
            (embed_word)files *
                (EMBED_SIZEOF(AtlasFile) + EMBED_SIZEOF(Reddo2dAtlasRegion) + EMBED_SIZEOF(Reddo2dAtlasPage)),
            args->owner);
        answer = (cell != EMBED_NULL) ? renpy_written(&atlas, cell, files) : REDDO2D_NO_CELL;
        *args->line_out = (answer != REDDO2D_READ) ? atlas.line : 0u;
        if (cell != EMBED_NULL)
        {
            g_platform_guard->buf_release(cell, args->owner);
        }
    }
    g_platform_guard->buf_release(ruled, args->owner);
    return answer;
}
