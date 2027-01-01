// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// atlas_convert_godot_sprite.c: the sprites of a scene of Godot whose image has a grid of frames, `hframes` by
// `vframes`, in the atlas for a game (atlas_convert_godot_internal.h). The source is `sprite_2d.cpp`, `animation.cpp`
// and `animation_mixer.cpp` of Godot 4, and `sprite.cpp` and `variant_op.cpp` of Godot 3.
//
// Each frame is a region with the name of the sprite. An `AnimationPlayer` has animations, and a track of one can give
// the `frame` of a sprite. Such a track gives an animation of its own, with the name of the sprite before the name.
//
// A track has keys, each with a time and a frame. It holds the frame of a key up to the next one, or it goes over the
// frames between the two. Godot 4 rounds a number between two frames, and Godot 3 cuts it. The conversion asks for the
// frame at each millisecond of the animation, as the times of an atlas are whole milliseconds
#include "atlas_convert_godot_internal.h"
#include "cellularum_laboro/cellularum_laboro.h"
#include "memoria_operor/memoria_operor.h"
#include "text/messages/messages.h"

// the keys of a track, the frames of a sprite and the milliseconds of an animation at most
#define SPRITE_KEYS 1024u
#define SPRITE_FRAMES 65536.0
#define SPRITE_TIME 600000.0
// The codes of `update` and `interp` of a track: a value that holds, and the two ways between two keys
#define SPRITE_DISCRETE 1u
#define SPRITE_NEAREST 0u
#define SPRITE_LINEAR 1u

// The keys of a track, with what its animation tells of it
typedef struct
{
    double times[SPRITE_KEYS];
    double values[SPRITE_KEYS];
    unsigned int times_count;
    unsigned int values_count;
    double length;
    unsigned int loops;
    unsigned int update;
    unsigned int way;
    unsigned int eased;
    unsigned int old;
} SpriteKeys;

static double sprite_number(const AtlasWalk *walk, unsigned int at)
{
    double number = 0.0;
    const int is = (at < walk->count) && (statement_number(walk->words[at], &number) == REDDO2D_READ);
    return is ? number : 0.0;
}

static int sprite_member(const AtlasWalk *walk, const char *member)
{
    return (walk->count > 1u) && statement_word_is(walk->words[0], member);
}

static int sprite_same(StatementWord one, StatementWord other)
{
    return (one.length == other.length) &&
           (EMBED_CALL(memor.cmp, MemoriaCfg, .src = one.text, .other = other.text, .bytes = one.length) == 0);
}

// whether `word` begins with `start`: the rest goes into `rest`
static int sprite_begins(StatementWord word, const char *start, StatementWord *rest)
{
    const unsigned int length =
        (unsigned int)EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = start, .cap = REDDO2D_CHAIN_BYTES);
    const int is =
        (word.length >= length) && sprite_same((StatementWord){word.text, length}, (StatementWord){start, length});
    *rest = is ? (StatementWord){word.text + length, word.length - length} : (StatementWord){"", 0u};
    return is;
}

// a note on the animation `name`
static void sprite_noted(const SheetAtlas *atlas, StatementWord name, const char *text)
{
    // the look at the files of the frames comes once, and it gives the notes
    if ((atlas->args->notes_out != EMBED_NULL) && (atlas->page == REDDO2D_NONE))
    {
        VerbaLinea *const out = &atlas->args->notes_out->line;
        mmgr_line_put(out, "0: ");
        command_line_message_put(&(MessageCfg){.id = text,
                                               .out = out,
                                               .names = (const char *const[]){"name"},
                                               .values = (const char *const[]){name.text},
                                               .sizes = (const unsigned long long[]){name.length},
                                               .count = 1u});
        mmgr_line_ch(out, '\n');
    }
}

// ---- the paths of a scene ----

// The path `path` that the node with the path `from` gives, into `out` of REDDO2D_ART_PATH bytes. The root of a scene
// is
// `.`, and `..` goes up. 1, or 0 past the bound and above the root
static int sprite_path(const char *from, StatementWord path, char *out)
{
    VerbaLinea line = mmgr_line_over(out, REDDO2D_ART_PATH);
    mmgr_line_put(&line, from);
    unsigned int length = (unsigned int)mmgr_line_finish(&line);
    unsigned int at = 0u;
    while (at < path.length)
    {
        const char *const end =
            EMBED_CALL(cellul.chr, CatenaFinitaCfg, .src = path.text + at, .cap = path.length - at, .byte = '/');
        // the slash is inside the path, whose length is an unsigned int
        const unsigned int cut = (end != EMBED_NULL) ? (unsigned int)(end - (path.text + at)) : (path.length - at);
        const StatementWord part = {path.text + at, cut};
        at += cut + 1u;
        if (statement_word_is(part, "."))
        {
            continue;
        }
        if (statement_word_is(part, ".."))
        {
            if ((length == 1u) && (out[0] == '.'))
            {
                return 0;
            }
            const char *const last =
                EMBED_CALL(cellul.chr_last, CatenaFinitaCfg, .src = out, .cap = length, .byte = '/');
            length = (last != EMBED_NULL) ? (unsigned int)(last - out) : 1u;
            out[0] = (last != EMBED_NULL) ? out[0] : '.';
            out[length] = '\0';
            continue;
        }
        const int root = (length == 1u) && (out[0] == '.');
        const unsigned int start = root ? 0u : (length + 1u);
        if ((start + cut) >= REDDO2D_ART_PATH)
        {
            return 0;
        }
        out[length] = root ? out[length] : '/';
        EMBED_CALL(memor.cpy, MemoriaCfg, .dst = out + start, .src = part.text, .bytes = cut);
        length = start + cut;
        out[length] = '\0';
    }
    return length != 0u;
}

// the path of the node whose section the walk is at, into `out`: 1, or 0 past its bound
static int sprite_node_path(const AtlasWalk *walk, char *out)
{
    const StatementWord parent = sheet_key(walk, "parent");
    char above[REDDO2D_ART_PATH];
    // the root of the scene has no parent
    return (parent.length == 0u)
               ? sprite_path(".", (StatementWord){"", 0u}, out)
               : (sprite_path(".", parent, above) && sprite_path(above, sheet_key(walk, "name"), out));
}

// ---- the sprites ----

// the statement of the walk, a member of a node, into the sprite `sprite`
static void sprite_read(const AtlasWalk *walk, SheetSprite *sprite)
{
    const double value = sprite_number(walk, 1u);
    // the comparisons come first, and thus the cast holds its number
    const unsigned int whole = ((value >= 1.0) && (value < SPRITE_FRAMES)) ? (unsigned int)value : 1u;
    sprite->across = sprite_member(walk, "hframes") ? whole : sprite->across;
    sprite->down = sprite_member(walk, "vframes") ? whole : sprite->down;
    const int is = (walk->count > 1u) && statement_word_is(walk->words[1], "true");
    sprite->cut =
        (sprite_member(walk, "region_enabled") || sprite_member(walk, "region")) ? (is ? 1u : 0u) : sprite->cut;
    sprite->centered = sprite_member(walk, "centered") ? is : sprite->centered;
    if (sprite_member(walk, "texture") && (walk->count > 2u))
    {
        sprite->inner = statement_word_is(walk->words[1], "SubResource") ? 1u : 0u;
        sprite->texture = walk->words[2];
    }
    if (sprite_member(walk, "region_rect"))
    {
        sheet_rect(walk, sprite->region);
    }
    if (sprite_member(walk, "offset"))
    {
        sprite->offset[0] = sprite_number(walk, 2u);
        sprite->offset[1] = sprite_number(walk, 3u);
    }
}

// The sprite `sprite` into the table, where it has a grid of frames and a texture of the text. A second sprite of one
// name has its path for a name. 1, or 0 past the bound of the table
static int sprite_kept(SheetAtlas *atlas, const SheetSprite *sprite)
{
    const int grid = ((double)sprite->across * sprite->down) > 1.0;
    const int fits = ((double)sprite->across * sprite->down) <= SPRITE_FRAMES;
    if (!grid || !fits || (sheet_found(atlas, sprite->texture, sprite->inner) == EMBED_NULL))
    {
        return 1;
    }
    if (atlas->sprites_count == SHEET_SPRITES)
    {
        return 0;
    }
    SheetSprite *const own = &atlas->sprites[atlas->sprites_count];
    *own = *sprite;
    for (unsigned int at = 0u; at < atlas->sprites_count; at += 1u)
    {
        if (sprite_same(atlas->sprites[at].name, sprite->name))
        {
            own->name.text = own->path;
            own->name.length =
                (unsigned int)EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = own->path, .cap = REDDO2D_ART_PATH);
        }
    }
    atlas->sprites_count += 1u;
    return 1;
}

// the sprites of the text into their table: 1, or 0 past its bound
static int sprites_found(SheetAtlas *atlas)
{
    AtlasWalk walk = {.text = {atlas->args->text, atlas->args->length}};
    SheetSprite sprite = {.across = 1u, .down = 1u};
    int node = 0;
    int fits = 1;
    while (fits && atlas_walk_next(&walk))
    {
        if ((walk.depth == 0u) && !walk.ends)
        {
            fits = !node || sprite_kept(atlas, &sprite);
            sprite = (SheetSprite){.name = sheet_key(&walk, "name"), .across = 1u, .down = 1u, .centered = 1};
            node = statement_word_is(walk.words[0], "node") && walk.body && sprite_node_path(&walk, sprite.path);
        }
        else if (node && (walk.depth == 1u))
        {
            sprite_read(&walk, &sprite);
        }
    }
    return fits && (!node || sprite_kept(atlas, &sprite));
}

// ---- the tracks ----

// An `AnimationPlayer`: the path of the node that the paths of its tracks begin at
typedef struct
{
    SheetAtlas *atlas;
    char root[REDDO2D_ART_PATH];
    int fits;
} SpritePlayer;

// the number of the track of the member `word`, `tracks/<n>/<member>`, and its member into `member`. REDDO2D_NONE is
// for another word
static unsigned int sprite_track_number(StatementWord word, StatementWord *member)
{
    StatementWord rest;
    double number = 0.0;
    *member = (StatementWord){"", 0u};
    if (!sprite_begins(word, "tracks/", &rest))
    {
        return REDDO2D_NONE;
    }
    const char *const slash =
        EMBED_CALL(cellul.chr, CatenaFinitaCfg, .src = rest.text, .cap = rest.length, .byte = '/');
    // the slash is inside the word, whose length is an unsigned int
    const unsigned int cut = (slash != EMBED_NULL) ? (unsigned int)(slash - rest.text) : 0u;
    const int is = (cut != 0u) && (statement_number((StatementWord){rest.text, cut}, &number) == REDDO2D_READ) &&
                   (number >= 0.0) && (number < SPRITE_FRAMES);
    *member = is ? (StatementWord){slash + 1, rest.length - cut - 1u} : *member;
    return is ? (unsigned int)number : REDDO2D_NONE;
}

// The tracks of the animation with the resource `id` that give the frame of a sprite, into the table
static void sprite_tracks_found(SpritePlayer *player, StatementWord library, StatementWord name, StatementWord id)
{
    SheetAtlas *const atlas = player->atlas;
    AtlasWalk walk = {.text = {atlas->args->text, atlas->args->length}};
    unsigned int at = 0u;
    unsigned int line = 0u;
    int own = 0;
    while (atlas_walk_next(&walk))
    {
        if ((walk.depth == 0u) && !walk.ends)
        {
            if (own)
            {
                return;
            }
            own = walk.body && statement_word_is(walk.words[0], "sub_resource") &&
                  statement_word_is(sheet_key(&walk, "type"), "Animation") && sprite_same(sheet_key(&walk, "id"), id);
            at = walk.at;
            line = walk.line;
            continue;
        }
        StatementWord member;
        const unsigned int number = sprite_track_number(walk.words[0], &member);
        if (!own || (walk.depth != 1u) || (number == REDDO2D_NONE) || !statement_word_is(member, "path") ||
            (walk.count < 3u))
        {
            continue;
        }
        const StatementWord path = walk.words[2];
        const char *const colon =
            EMBED_CALL(cellul.chr, CatenaFinitaCfg, .src = path.text, .cap = path.length, .byte = ':');
        // the colon is inside the path, whose length is an unsigned int
        const unsigned int cut = (colon != EMBED_NULL) ? (unsigned int)(colon - path.text) : path.length;
        const StatementWord property = {path.text + cut, path.length - cut};
        char whole[REDDO2D_ART_PATH];
        if (!statement_word_is(property, ":frame") ||
            !sprite_path(player->root, (StatementWord){path.text, cut}, whole))
        {
            continue;
        }
        for (unsigned int sprite = 0u; sprite < atlas->sprites_count; sprite += 1u)
        {
            if (EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = atlas->sprites[sprite].path, .other = whole,
                           .cap = REDDO2D_ART_PATH) == 0)
            {
                continue;
            }
            player->fits = player->fits && (atlas->tracks_count < SHEET_TRACKS);
            if (player->fits)
            {
                atlas->tracks[atlas->tracks_count] = (SheetTrack){
                    .sprite = sprite, .library = library, .name = name, .at = at, .line = line, .number = number};
                atlas->tracks_count += 1u;
            }
        }
    }
}

// the resource of a statement with `SubResource` as the value at the word `at` of the walk, empty for another value
static StatementWord sprite_inner(const AtlasWalk *walk, unsigned int at)
{
    const int is = ((at + 1u) < walk->count) && statement_word_is(walk->words[at], "SubResource");
    return is ? walk->words[at + 1u] : (StatementWord){"", 0u};
}

// The next pair of the dictionary that the walk is at. Its key goes into `key`, and the answer is the resource of its
// value. The answer is empty at the end of the dictionary. `own` is the depth of its body
static StatementWord sprite_pair(AtlasWalk *walk, unsigned int own, StatementWord *key)
{
    unsigned int items = 0u;
    while (atlas_walk_next(walk) && (walk->inside >= own))
    {
        items = walk->body ? 0u : items;
        // a key that is a plain text is a member of the body, and one with the name of a statement comes after `set`
        const unsigned int first = ((walk->count > 3u) && statement_word_is(walk->words[0], "set")) ? 1u : 0u;
        const StatementWord plain = (walk->depth == own) ? sprite_inner(walk, first + 1u) : (StatementWord){"", 0u};
        if (plain.length != 0u)
        {
            *key = walk->words[first];
            return plain;
        }
        if ((walk->depth == (own + 1u)) && statement_word_is(walk->words[0], "item"))
        {
            items += 1u;
            *key = (items == 1u) ? walk->words[walk->count - 1u] : *key;
            const StatementWord found = (items == 2u) ? sprite_inner(walk, 1u) : (StatementWord){"", 0u};
            if (found.length != 0u)
            {
                return found;
            }
        }
    }
    return (StatementWord){"", 0u};
}

// the tracks of each animation of the library with the resource `id`, whose name is `library`
static void sprite_library_found(SpritePlayer *player, StatementWord library, StatementWord id)
{
    const SheetAtlas *const atlas = player->atlas;
    AtlasWalk walk = {.text = {atlas->args->text, atlas->args->length}};
    int own = 0;
    while (atlas_walk_next(&walk))
    {
        if ((walk.depth == 0u) && !walk.ends)
        {
            if (own)
            {
                return;
            }
            own = walk.body && statement_word_is(walk.words[0], "sub_resource") &&
                  statement_word_is(sheet_key(&walk, "type"), "AnimationLibrary") &&
                  sprite_same(sheet_key(&walk, "id"), id);
            continue;
        }
        StatementWord name;
        if (own && (walk.depth == 1u) && sprite_begins(walk.words[0], "_data/", &name))
        {
            sprite_tracks_found(player, library, name, sprite_inner(&walk, 1u));
        }
        else if (own && (walk.depth == 1u) && sprite_member(&walk, "_data") && walk.body)
        {
            const unsigned int inside = walk.inside;
            for (StatementWord found = sprite_pair(&walk, inside, &name); found.length != 0u;
                 found = sprite_pair(&walk, inside, &name))
            {
                sprite_tracks_found(player, library, name, found);
            }
        }
    }
}

// The tracks of the player whose body begins at the place of `walk`
static void sprite_player_found(SpritePlayer *player, AtlasWalk *walk)
{
    const unsigned int own = walk->inside;
    while (atlas_walk_next(walk) && (walk->inside >= own))
    {
        StatementWord name = {"", 0u};
        if (walk->depth != own)
        {
            continue;
        }
        if (sprite_begins(walk->words[0], "anims/", &name))
        {
            sprite_tracks_found(player, (StatementWord){"", 0u}, name, sprite_inner(walk, 1u));
        }
        else if (sprite_begins(walk->words[0], "libraries/", &name))
        {
            sprite_library_found(player, name, sprite_inner(walk, 1u));
        }
        else if (sprite_member(walk, "libraries") && walk->body)
        {
            const unsigned int inside = walk->inside;
            for (StatementWord found = sprite_pair(walk, inside, &name); found.length != 0u;
                 found = sprite_pair(walk, inside, &name))
            {
                sprite_library_found(player, name, found);
            }
        }
    }
}

unsigned int sheet_sprites_read(SheetAtlas *atlas)
{
    if (!sprites_found(atlas))
    {
        return REDDO2D_TABLE_FULL;
    }
    SpritePlayer player = {.atlas = atlas, .fits = 1};
    AtlasWalk walk = {.text = {atlas->args->text, atlas->args->length}};
    while ((atlas->sprites_count != 0u) && atlas_walk_next(&walk))
    {
        if ((walk.depth != 0u) || walk.ends)
        {
            continue;
        }
        const int scene = statement_word_is(walk.words[0], "gd_scene");
        const StatementWord format = sheet_key(&walk, "format");
        atlas->old = (scene && (statement_word_is(format, "1") || statement_word_is(format, "2"))) ? 1u : atlas->old;
        char path[REDDO2D_ART_PATH];
        if (!statement_word_is(walk.words[0], "node") || !walk.body ||
            !statement_word_is(sheet_key(&walk, "type"), "AnimationPlayer") || !sprite_node_path(&walk, path))
        {
            continue;
        }
        // the first look finds the root of the paths. A player that names none has its parent for it
        AtlasWalk look = walk;
        StatementWord root = {"..", 2u};
        while (atlas_walk_next(&look) && (look.inside >= walk.inside))
        {
            root = ((look.depth == walk.inside) && sprite_member(&look, "root_node") && (look.count > 2u))
                       ? look.words[2]
                       : root;
        }
        if (sprite_path(path, root, player.root))
        {
            sprite_player_found(&player, &walk);
        }
    }
    return player.fits ? REDDO2D_READ : REDDO2D_TABLE_FULL;
}

// ---- the keys ----

// the numbers of the statement of the walk with its body onto the `count` numbers at `numbers`. The first number is at
// the word `from`
static void sprite_numbers(AtlasWalk *walk, unsigned int from, double *numbers, unsigned int *count)
{
    const unsigned int own = walk->inside;
    const int body = walk->body;
    int more = 1;
    while (more)
    {
        const unsigned int end = walk->body ? (walk->count - 1u) : walk->count;
        for (unsigned int at = from; (at < end) && !walk->ends; at += 1u)
        {
            if (*count < SPRITE_KEYS)
            {
                numbers[*count] = sprite_number(walk, at);
            }
            *count += 1u;
        }
        from = 1u;
        more = body && atlas_walk_next(walk) && (walk->inside >= own);
    }
}

// the keys of the track `track` into `keys`
static void sprite_keys_read(const SheetAtlas *atlas, const SheetTrack *track, SpriteKeys *keys)
{
    AtlasWalk walk = {
        .text = {atlas->args->text, atlas->args->length}, .at = track->at, .line = track->line, .inside = 1u};
    unsigned int inside = 0u;
    while (atlas_walk_next(&walk) && (walk.inside != 0u))
    {
        StatementWord member;
        const double value = sprite_number(&walk, 1u);
        const unsigned int whole = ((value >= 0.0) && (value < 16.0)) ? (unsigned int)value : 15u;
        const int is = (walk.count > 1u) && statement_word_is(walk.words[1], "true");
        if (walk.depth == 1u)
        {
            const int own = sprite_track_number(walk.words[0], &member) == track->number;
            keys->length = sprite_member(&walk, "length") ? value : keys->length;
            // the loop that goes back and forth plays its first way as an animation with no loop does
            keys->loops = sprite_member(&walk, "loop") ? (is ? 1u : 0u) : keys->loops;
            keys->loops = sprite_member(&walk, "loop_mode") ? ((whole == 1u) ? 1u : 0u) : keys->loops;
            keys->way = (own && statement_word_is(member, "interp")) ? whole : keys->way;
            inside = (own && statement_word_is(member, "keys") && walk.body) ? walk.inside : 0u;
        }
        else if ((inside != 0u) && (walk.depth == inside) && (walk.count > 1u))
        {
            keys->update = sprite_member(&walk, "update") ? whole : keys->update;
            if (sprite_member(&walk, "times"))
            {
                sprite_numbers(&walk, 2u, keys->times, &keys->times_count);
            }
            else if (sprite_member(&walk, "values"))
            {
                sprite_numbers(&walk, 2u, keys->values, &keys->values_count);
            }
            else if (sprite_member(&walk, "transitions"))
            {
                double eases[SPRITE_KEYS];
                unsigned int count = 0u;
                sprite_numbers(&walk, 2u, eases, &count);
                for (unsigned int at = 0u; (at < count) && (at < SPRITE_KEYS); at += 1u)
                {
                    keys->eased |= (eases[at] != 1.0) ? 1u : 0u;
                }
            }
        }
    }
}

// The frame that the keys give at `time` in seconds, a whole number or one between two frames that is whole already
static double sprite_frame(const SpriteKeys *keys, double time)
{
    const unsigned int count = keys->times_count;
    unsigned int past = 0u;
    while ((past < count) && (keys->times[past] <= time))
    {
        past += 1u;
    }
    const int before = past == 0u;
    // before the first key, a loop still shows the last one
    const unsigned int last = before ? ((keys->loops != 0u) ? (count - 1u) : 0u) : (past - 1u);
    const int holds = (keys->update == SPRITE_DISCRETE) || (keys->way == SPRITE_NEAREST) || (count == 1u);
    const int edge = before || (past == count);
    if (holds || (edge && (keys->loops == 0u)))
    {
        return keys->values[last];
    }
    // at the edge of a loop, the way goes from the last key over the end to the first one
    const unsigned int next = edge ? 0u : past;
    const double end = keys->length - keys->times[count - 1u];
    const double rest = (end > 0.0) ? end : 0.0;
    const double way = edge ? (rest + keys->times[0]) : (keys->times[next] - keys->times[last]);
    const double gone = before ? (rest + time) : (time - keys->times[last]);
    const double share = (way > 0.0) ? (gone / way) : 0.0;
    const double value = keys->values[last] + ((keys->values[next] - keys->values[last]) * share);
    // a frame is 0 or more, and thus the cast cuts the part below 1
    const double most = (value > 0.0) ? value : 0.0;
    return (double)(unsigned int)(most + ((keys->old != 0u) ? 0.0 : 0.5));
}

// ---- the regions ----

// The region of the frame `frame` of `sprite` into `texture`, as a part of the file of the sprite. 1, or 0 for no file
static int sprite_region(const SheetAtlas *atlas, const SheetSprite *sprite, unsigned int frame, SheetTexture *texture)
{
    const SheetTexture *const own = sheet_found(atlas, sprite->texture, sprite->inner);
    if (own == EMBED_NULL)
    {
        return 0;
    }
    const double *const base = (sprite->cut != 0u) ? sprite->region : own->region;
    const double shift[2] = {(sprite->cut != 0u) ? own->region[SHEET_X] : 0.0,
                             (sprite->cut != 0u) ? own->region[SHEET_Y] : 0.0};
    const unsigned int place[2] = {frame % sprite->across, frame / sprite->across};
    const unsigned int counts[2] = {sprite->across, sprite->down};
    *texture = (SheetTexture){.cut = 1u, .path = (own->cut != 0u) ? own->path : own->id, .pivoted = 1};
    for (unsigned int axis = 0u; axis < 2u; axis += 1u)
    {
        const double size = base[SHEET_WIDTH + axis] / (double)counts[axis];
        texture->region[axis] = sheet_pixel(shift[axis] + base[axis] + (size * (double)place[axis]), 0.5);
        texture->region[SHEET_WIDTH + axis] = sheet_pixel(size, 0.0);
        texture->pivot[axis] = (sprite->centered ? (size * 0.5) : 0.0) - sprite->offset[axis];
    }
    return 1;
}

// the track `track` as an animation: the frames that it shows, each with its time
static void sprite_track_put(SheetAtlas *atlas, const SheetTrack *track)
{
    const SheetSprite *const sprite = &atlas->sprites[track->sprite];
    SheetTexture first;
    const SheetTexture *const file =
        sprite_region(atlas, sprite, 0u, &first) ? sheet_found(atlas, first.path, 0u) : EMBED_NULL;
    if ((file == EMBED_NULL) || ((atlas->page != REDDO2D_NONE) && (&atlas->textures[atlas->page] != file)))
    {
        // the frames are on another page
        return;
    }
    SpriteKeys keys = {.length = 1.0, .way = SPRITE_LINEAR, .old = atlas->old};
    sprite_keys_read(atlas, track, &keys);
    const unsigned int count = keys.times_count;
    const int whole = (count != 0u) && (count <= SPRITE_KEYS) && (count == keys.values_count);
    const int holds = (keys.update == SPRITE_DISCRETE) || (keys.way == SPRITE_NEAREST) || (count == 1u);
    const double time = (keys.length * 1000.0) + 0.5;
    if (!whole || (!holds && ((keys.eased != 0u) || (keys.way > SPRITE_LINEAR))) || !(time < SPRITE_TIME))
    {
        sprite_noted(atlas, track->name,
                     !whole                  ? "reddo2d.note.animation-keys"
                     : !(time < SPRITE_TIME) ? "reddo2d.note.animation-long"
                                             : "reddo2d.note.animation-curve");
        return;
    }
    // the name of a library goes before the name of its animation, as Godot has it
    char name[SHEET_NAME];
    VerbaLinea line = mmgr_line_over(name, EMBED_SIZEOF(name));
    (void)mmgr_line_put_n(&line, track->library.text, track->library.length);
    mmgr_line_put(&line, (track->library.length != 0u) ? "/" : "");
    (void)mmgr_line_put_n(&line, track->name.text, track->name.length);
    // a name is below SHEET_NAME, its bound
    SheetAnimation animation = {
        .node = sprite->name, .name = {name, (unsigned int)mmgr_line_finish(&line)}, .speed = 1000.0};
    const double frames = (double)sprite->across * sprite->down;
    // the time is below SPRITE_TIME, and an animation shows for a millisecond at least
    const unsigned int length = (time >= 1.0) ? (unsigned int)time : 1u;
    double shown = -1.0;
    unsigned int from = 0u;
    for (unsigned int at = 0u; at <= length; at += 1u)
    {
        const double asked = (at < length) ? sprite_frame(&keys, ((double)at + 0.5) / 1000.0) : -1.0;
        // a frame that the sprite does not have leaves the one before it
        const double frame = ((at < length) && !((asked >= 0.0) && (asked < frames))) ? shown : asked;
        if (frame == shown)
        {
            continue;
        }
        SheetTexture texture;
        if ((shown >= 0.0) && sprite_region(atlas, sprite, (unsigned int)shown, &texture))
        {
            sheet_frame_put(atlas, &animation, &texture, (double)(at - from));
        }
        from = (shown >= 0.0) ? at : 0u;
        shown = frame;
    }
}

void sheet_sprites_put(SheetAtlas *atlas)
{
    for (unsigned int at = 0u; at < atlas->sprites_count; at += 1u)
    {
        const SheetSprite *const sprite = &atlas->sprites[at];
        SheetAnimation frames = {.node = {"", 0u}, .name = sprite->name};
        for (unsigned int frame = 0u; frame < (sprite->across * sprite->down); frame += 1u)
        {
            SheetTexture texture;
            if (sprite_region(atlas, sprite, frame, &texture))
            {
                sheet_frame_put(atlas, &frames, &texture, 0.0);
            }
        }
    }
    for (unsigned int at = 0u; at < atlas->tracks_count; at += 1u)
    {
        sprite_track_put(atlas, &atlas->tracks[at]);
    }
}
