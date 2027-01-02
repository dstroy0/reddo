// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// reddo_rig.c: the word `rig` of reddo. `reddo rig <sheet> <body> <skeleton>` puts the layers of a character sheet on
// the bones of a body (sheet_cut.h). It writes the skeleton, with its images in a folder beside it. The sheet is a
// sprite text or a file of Aseprite. Its layers have the names `front: <name>`, `side: <name>` and `back: <name>`, and
// each other layer stays out. The names `front left: <name>` and so on are for the four views between
// those, which a sheet can have.
//
// `--front <x> <y>`, `--side <x> <y>` and `--back <x> <y>`, and `--front-left` and `--back-left` in the same way, are
// the places of the ground under the character on the sheet. `--scale <n>` is the size of the character there, as a
// part of the size of the body. `--pose <name>` is the pose of the character on the sheet, which the body has as
// animations. `--on <layer> <bone>` puts each layer of that name on that bone whole. A layer that has two bones goes to
// the nearer one
//
// `--piece <name> <x> <y>` takes the layers `<name>: <part>` as one drawing, as the edge of a sword. It goes on the
// bone of the last `--on`, with the place `x`, `y` of the sheet on it. An animation picks the one that shows.
//
// The layers of each `--on` after a `--skin <name>` go into the skin of that name. A weapon is then apart from the
// character, and it shows with its skin alone
#include "../../includes/reddo/pixel/pixel.h"
#include "../../includes/reddo/reddo2d/sheet_cut.h"
#include "../../includes/reddo/reddo2d/statement.h"
#include "reddo.h"
#include "reddo_started.h"

// the places of the files among the words, and the first word after them
#define RIG_SHEET 2
#define RIG_BODY 3
#define RIG_OUT 4
#define RIG_FIRST 5
// the layers of a sheet and the words `--on` of a run at most
#define RIG_LAYERS REDDO2D_SHEET_LAYERS
#define RIG_ONS 32u
// the drawings that stand alone of a run at most
#define RIG_PIECES 32u

// a drawing that stands alone: its name, the bone and the skin that take it, and its place on the sheet
typedef struct
{
    const char *name;
    const char *bone;
    const char *skin;
    float place[2];
} RigPiece;

// A run: the places of the views, the scale and the pose of the sheet. Then come the layers that go on a bone by their
// names. Next are the layers of the sheet with the place of each one there. `folder` is the folder of the images, and
// `named` is its name. `shown` is the layer at work, EMBED_NULL for none, and `raster` its pixels
typedef struct
{
    float place[REDDO2D_SHEET_VIEWS][2];
    float scale;
    const char *pose;
    const char *skin;
    const char *on[RIG_ONS][3];
    unsigned int ons;
    RigPiece piece[RIG_PIECES];
    unsigned int pieces;
    Reddo2dSheetLayer layer[RIG_LAYERS];
    unsigned int at[RIG_LAYERS];
    unsigned int layers;
    char folder[PATH_MAX_LEN];
    char named[REDDO2D_CHAIN_BYTES];
    PixelSprite *sprite;
    PixelPlain *shown;
    Raster raster;
} ReddoRigRun;

// a run of reddo makes one rig
static ReddoRigRun s_run;

static int rig_word_is(const char *one, const char *other)
{
    return EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = one, .other = other, .cap = PATH_MAX_LEN) != 0;
}

// the number of the word `text` into `number`: 1, or 0 for a word that is no number
static int rig_number_read(const char *text, float *number)
{
    // a word of the command line is far shorter than an unsigned int counts
    const unsigned int length =
        (unsigned int)EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = text, .cap = REDDO2D_CHAIN_BYTES);
    double value = 0.0;
    const int reads = statement_number((StatementWord){text, length}, &value) == REDDO2D_READ;
    // a place on a sheet is far inside a float
    *number = (float)value;
    return reads;
}

// the options of `args` into `run`. 1, or 0 where they are those of no rig
static int rig_run_read(const ReddoWordsCfg *args, ReddoRigRun *run)
{
    static const char *const s_views[REDDO2D_SHEET_VIEWS] = {
        "--front", "--side", "--back", "--front-left", "--back-left", "--front-right", "--back-right"};
    int reads = args->count >= RIG_FIRST;
    for (int at = RIG_SHEET; reads && (at < RIG_FIRST); at += 1)
    {
        reads = args->words[at][0] != '-';
    }
    for (int at = RIG_FIRST; reads && (at < args->count); at += 3)
    {
        if (rig_word_is(args->words[at], "--scale"))
        {
            // this option has one word, and the next one starts a word sooner
            reads =
                ((at + 1) < args->count) && rig_number_read(args->words[at + 1], &run->scale) && (run->scale > 0.0f);
            at -= 1;
            continue;
        }
        const int skin = rig_word_is(args->words[at], "--skin");
        if (skin || rig_word_is(args->words[at], "--pose"))
        {
            reads = (at + 1) < args->count;
            const char **const word = skin ? &run->skin : &run->pose;
            *word = reads ? args->words[at + 1] : EMBED_NULL;
            at -= 1;
            continue;
        }
        if (rig_word_is(args->words[at], "--piece"))
        {
            // this option has three words, and it goes where the last `--on` went
            reads = ((at + 3) < args->count) && (run->pieces < RIG_PIECES) && (run->ons != 0u);
            if (reads)
            {
                RigPiece *const piece = &run->piece[run->pieces];
                *piece = (RigPiece){.name = args->words[at + 1], .bone = run->on[run->ons - 1u][1], .skin = run->skin};
                reads = rig_number_read(args->words[at + 2], &piece->place[0]) &&
                        rig_number_read(args->words[at + 3], &piece->place[1]);
                run->pieces += 1u;
            }
            at += 1;
            continue;
        }
        unsigned int view = 0u;
        while ((view < REDDO2D_SHEET_VIEWS) && !rig_word_is(args->words[at], s_views[view]))
        {
            view += 1u;
        }
        const int on = rig_word_is(args->words[at], "--on") && (run->ons < RIG_ONS);
        if (((at + 2) >= args->count) || (!on && (view == REDDO2D_SHEET_VIEWS)))
        {
            return 0;
        }
        if (on)
        {
            run->on[run->ons][0] = args->words[at + 1];
            run->on[run->ons][1] = args->words[at + 2];
            run->on[run->ons][2] = run->skin;
            run->ons += 1u;
            continue;
        }
        reads = rig_number_read(args->words[at + 1], &run->place[view][0]) &&
                rig_number_read(args->words[at + 2], &run->place[view][1]);
    }
    return reads;
}

// The layer `at` of the sheet with the name `name` into the run where a drawing that stands alone has it. Its name is
// then that of the drawing, `: ` and its own. 1, or 0 for more than the room of the run
static int rig_piece_found(ReddoRigRun *run, unsigned int at, const char *name)
{
    for (unsigned int piece = 0u; piece < run->pieces; piece += 1u)
    {
        const RigPiece *const own = &run->piece[piece];
        const embed_word length = EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = own->name, .cap = REDDO2D_SHEET_NAME);
        const int is = EMBED_CALL(cellul.starts, CatenaFinitaCfg, .src = name, .other = own->name, .other_len = length,
                                  .cap = REDDO2D_SHEET_NAME) &&
                       (name[length] == ':') && (name[length + 1u] == ' ');
        if (is && (run->layers == RIG_LAYERS))
        {
            return 0;
        }
        if (is)
        {
            Reddo2dSheetLayer *const made = &run->layer[run->layers];
            *made = (Reddo2dSheetLayer){.view = REDDO2D_SHEET_PIECE,
                                        .bone = own->bone,
                                        .skin = own->skin,
                                        .piece = own->name,
                                        .place = {own->place[0], own->place[1]}};
            EMBED_CALL(cellul.copy, CatenaFinitaCfg, .dst = made->name, .src = name + length + 2u,
                       .cap = REDDO2D_SHEET_NAME);
            run->at[run->layers] = at;
            run->layers += 1u;
        }
    }
    return 1;
}

// the layers of the sheet with a view before their names into the run. 1, or 0 for more than its room
static int rig_layers_found(ReddoRigRun *run)
{
    static const char *const s_views[REDDO2D_SHEET_VIEWS] = {
        "front: ", "side: ", "back: ", "front left: ", "back left: ", "front right: ", "back right: "};
    for (unsigned int at = 0u; at < run->sprite->layers; at += 1u)
    {
        const PixelLayer own = pixel_layer(run->sprite, at);
        if (!rig_piece_found(run, at, own.name))
        {
            return 0;
        }
        for (unsigned int view = 0u; view < REDDO2D_SHEET_VIEWS; view += 1u)
        {
            const embed_word length =
                EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = s_views[view], .cap = REDDO2D_SHEET_NAME);
            if (EMBED_CALL(memor.cmp, MemoriaCfg, .src = own.name, .other = s_views[view], .bytes = length) != 0)
            {
                continue;
            }
            if (run->layers == RIG_LAYERS)
            {
                return 0;
            }
            Reddo2dSheetLayer *const made = &run->layer[run->layers];
            *made = (Reddo2dSheetLayer){.view = view, .bone = EMBED_NULL};
            EMBED_CALL(cellul.copy, CatenaFinitaCfg, .dst = made->name, .src = own.name + length,
                       .cap = REDDO2D_SHEET_NAME);
            for (unsigned int on = 0u; on < run->ons; on += 1u)
            {
                // a name with two bones has the first one, and then the other one
                if (rig_word_is(made->name, run->on[on][0]))
                {
                    made->other = (made->bone != EMBED_NULL) ? run->on[on][1] : EMBED_NULL;
                    made->bone = (made->bone != EMBED_NULL) ? made->bone : run->on[on][1];
                    made->skin = run->on[on][2];
                }
            }
            run->at[run->layers] = at;
            run->layers += 1u;
        }
    }
    return 1;
}

static void rig_layer_ended(ReddoRigRun *run)
{
    if (run->shown != EMBED_NULL)
    {
        pixel_cell_free(run->shown);
        run->shown = EMBED_NULL;
    }
}

// the pixels of the layer `layer`. It is the Reddo2dSheetLayerRead of the cut
static const Raster *rig_layer_read(void *context, unsigned int layer)
{
    // Explicit cast reads the context as the run that the rig gave
    ReddoRigRun *const run = (ReddoRigRun *)context;
    rig_layer_ended(run);
    PixelImage *const image = pixel_flat_layer(run->sprite, 0u, run->at[layer]);
    if (image == EMBED_NULL)
    {
        return EMBED_NULL;
    }
    run->shown = pixel_plain_of(image);
    pixel_image_free(image);
    if (run->shown == EMBED_NULL)
    {
        return EMBED_NULL;
    }
    run->raster = (Raster){.width = run->shown->width, .height = run->shown->height, .pixels = run->shown->pixels};
    return &run->raster;
}

// the image `name` as a PNG file of the folder. It is the Reddo2dSheetImagePut of the cut
static unsigned int rig_image_put(void *context, const char *name, const Raster *image)
{
    // Explicit cast reads the context as the run that the rig gave
    const ReddoRigRun *const run = (const ReddoRigRun *)context;
    char path[PATH_MAX_LEN];
    VerbaLinea line = mmgr_line_over(path, EMBED_SIZEOF(path));
    mmgr_line_put(&line, run->folder);
    mmgr_line_ch(&line, '/');
    mmgr_line_put(&line, name);
    mmgr_line_put(&line, ".png");
    if (mmgr_line_finish(&line) == 0u)
    {
        return REDDO2D_TEXT_LONG;
    }
    unsigned char *bytes = EMBED_NULL;
    unsigned long long size = 0ULL;
    unsigned int answer = reddo_png_made(image, &bytes, &size);
    if (answer == REDDO2D_READ)
    {
        answer = platform_file_written(path, (const char *)bytes, size) ? REDDO2D_READ : REDDO2D_UNWRITTEN;
    }
    if (bytes != EMBED_NULL)
    {
        g_platform_guard->buf_release(bytes, g_reddo_owner);
    }
    return answer;
}

// the folder of the images beside the skeleton at `path`, with the name of the skeleton: 1, or 0
static int rig_folder_made(ReddoRigRun *run, const char *path)
{
    char folder[PATH_MAX_LEN];
    char name[REDDO2D_CHAIN_BYTES];
    if (!reddo_asset_path_cut(path, folder, name))
    {
        return 0;
    }
    const char *const dot =
        EMBED_CALL(cellul.chr_last, CatenaFinitaCfg, .src = name, .cap = REDDO2D_CHAIN_BYTES, .byte = '.');
    if (dot != EMBED_NULL)
    {
        name[dot - name] = '\0';
    }
    EMBED_CALL(cellul.copy, CatenaFinitaCfg, .dst = run->named, .src = name, .cap = REDDO2D_CHAIN_BYTES);
    VerbaLinea line = mmgr_line_over(run->folder, EMBED_SIZEOF(run->folder));
    mmgr_line_put(&line, folder);
    mmgr_line_ch(&line, '/');
    mmgr_line_put(&line, name);
    return (mmgr_line_finish(&line) != 0u) && (platform_folder_is(run->folder) || platform_folder_made(run->folder));
}

// The skeleton of the `length` bytes at `text` read, and the sheet of the run cut onto it into `out`. The answer is
// REDDO2D_READ, or a refusal with its line in `line`
static unsigned int rig_cut(ReddoRigRun *run, const char *text, unsigned int length, PlatformText *out,
                            unsigned int *line)
{
    Reddo2dSkeletonCounts counts;
    unsigned int answer =
        EMBED_CALL(reddo2d_skeleton.counted, Reddo2dSkeletonCfg, .text = text, .length = length, .counts_out = &counts);
    if (answer != REDDO2D_READ)
    {
        return answer;
    }
    // the tables of a text under REDDO2D_FILE_BYTES fit an embed_word
    const embed_word bytes = (embed_word)EMBED_CALL(reddo2d_skeleton.bytes, Reddo2dSkeletonCfg, .counts = &counts);
    void *const cell = g_platform_guard->temporary_buf_alloc(bytes, g_reddo_owner);
    if (cell == EMBED_NULL)
    {
        return REDDO2D_NO_CELL;
    }
    Reddo2dSkeleton skeleton;
    EMBED_CALL(reddo2d_skeleton.laid, Reddo2dSkeletonCfg, .counts = &counts, .cell = cell, .skeleton = &skeleton);
    answer = EMBED_CALL(reddo2d_skeleton.read, Reddo2dSkeletonCfg, .text = text, .length = length,
                        .skeleton = &skeleton, .owner = g_reddo_owner, .line_out = line);
    if (answer == REDDO2D_READ)
    {
        answer =
            EMBED_CALL(reddo2d_sheet_cut.made, Reddo2dSheetCutCfg, .skeleton_read = &skeleton, .text = text,
                       .length = length, .layers_read = run->layer, .layers = run->layers, .layer_read = rig_layer_read,
                       .image_put = rig_image_put, .context = run, .places_read = run->place, .scale = run->scale,
                       .pose = run->pose, .folder = run->named, .text_out = out, .owner = g_reddo_owner);
    }
    rig_layer_ended(run);
    g_platform_guard->buf_release(cell, g_reddo_owner);
    return answer;
}

int reddo_rigged(const ReddoWordsCfg *args)
{
    if (!rig_run_read(args, &s_run))
    {
        reddo_message_said("reddo.rig-usage");
        return 2;
    }
    const char *const sheet = args->words[RIG_SHEET];
    const char *const body = args->words[RIG_BODY];
    const char *const path = args->words[RIG_OUT];
    s_run.sprite = pixel_file_read(sheet);
    if (s_run.sprite == EMBED_NULL)
    {
        (void)reddo_file_refused(sheet, 0u, REDDO2D_UNREAD);
        return 1;
    }
    char *text = EMBED_NULL;
    unsigned long long got = 0ULL;
    unsigned int line = 0u;
    unsigned int answer = rig_layers_found(&s_run) ? REDDO2D_READ : REDDO2D_TABLE_FULL;
    answer = ((answer == REDDO2D_READ) && !rig_folder_made(&s_run, path)) ? REDDO2D_UNWRITTEN : answer;
    PlatformText out;
    platform_text_begun(&out, REDDO2D_FILE_BYTES, platform_owner_place(g_reddo_owner), PLATFORM_TIER_MOVABLE);
    if (answer == REDDO2D_READ)
    {
        answer = EMBED_CALL(reddo_file_read, ReddoFileCfg, .path = body, .text_out = &text, .got_out = &got);
    }
    if (answer == REDDO2D_READ)
    {
        // the text is under 64 MiB, as the read checks, and fits an unsigned int
        answer = rig_cut(&s_run, text, (unsigned int)got, &out, &line);
    }
    if (answer == REDDO2D_READ)
    {
        const int written = platform_file_written(path, platform_text_bytes(&out), platform_text_size(&out));
        answer = written ? REDDO2D_READ : REDDO2D_UNWRITTEN;
    }
    platform_text_ended(&out);
    if (text != EMBED_NULL)
    {
        g_platform_guard->buf_release(text, g_reddo_owner);
    }
    pixel_sprite_free(s_run.sprite);
    if (answer != REDDO2D_READ)
    {
        (void)reddo_file_refused((answer == REDDO2D_UNWRITTEN) ? path : body, line, answer);
        return 1;
    }
    return 0;
}
