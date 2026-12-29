// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// game_pack_test.c: the check of a pack (game_pack.h). Each example game goes into a pack, and so does a game of the
// check with a folder of PNG files. A play from the pack holds the same as a play from the files. That is each image,
// each frame, each atlas, the live limbs and the sounds. That holds at a scale that the pack has, and at one that bakes
// from the source files of the pack.
//
// A pack also opens behind other bytes, as behind a program. A pack with a byte that changed either refuses or gives
// the same play. A file with no pack, one of another version and a pack with no start each refuse. Last, the names
// of a pack lose each `.` and each `..` that a folder comes before
#include "../../../../../../includes/reddo/reddo2d/game_files.h"
#include "../../../../../../includes/reddo/reddo2d/play_internal.h"
#include "../../../../../../includes/reddo/reddo2d/png_write.h"
#include "../../../check/check.h"
#include "base/system_calls/system_calls.h"
#include "codecs/zip/zip.h"
#include "platform/platform.h"

// the scales that a pack of the check has, 1 and 2, and one that it does not have
#define CHECK_SCALES 3u
#define CHECK_SCALE_PACKED 2u
#define CHECK_SCALE_BAKED 3u
#define CHECK_PACK_BYTES (32u << 20u)
#define CHECK_DAMAGES 300u
#define CHECK_GRAY 0xff808080u
#define CHECK_RIGHT 0xffff8080u

static char s_root[PATH_MAX_LEN];
static Reddo2dPlay s_play;
static unsigned char s_pack[CHECK_PACK_BYTES];
static unsigned int s_random = 1u;

// A game with a skeleton whose images are in a folder of PNG files, one with a normal map
static const char s_face_skeleton[] = "skeleton face\nx -4\ny -4\nsize 8 8\nfps 1\nimages ../art/faces\nbone root\n"
                                      "slot root.body attachment face\nskin default\n"
                                      "attachment root.body.face region width 4 height 4\n"
                                      "end\nanimation still\ntime 0\nend\n";
static const char s_face_game[] = "game play\nview 32 24\natlas face skeletons/./face.skeleton\natlas a a.atlas\n"
                                  "object hero sprite_index face.face.still\nobject box sprite_index a.box\n";
static const char s_atlas[] = "art/a.png\nsize: 8, 4\nbox\n  bounds: 0, 0, 4, 4\n";

static unsigned int random_next(void)
{
    // the low bits of the state have short periods, and thus the answer takes the high ones
    s_random = (s_random * 1664525u) + 1013904223u;
    return s_random >> 8u;
}

// the path `relative` of the folder of the check into `path`
static void path_of(const char *relative, char *path)
{
    VerbaLinea line = mmgr_line_over(path, PATH_MAX_LEN);
    mmgr_line_put(&line, s_root);
    mmgr_line_put(&line, "/");
    mmgr_line_put(&line, relative);
    (void)mmgr_line_finish(&line);
}

static void file_put(const char *relative, const void *bytes, unsigned long long size)
{
    char path[PATH_MAX_LEN];
    path_of(relative, path);
    check_that(platform_file_written(path, bytes, size), relative);
}

static void png_put(const char *relative, unsigned int width, unsigned int height, Color color)
{
    static Color s_pixels[64];
    static unsigned char s_png[4096];
    for (unsigned int at = 0u; at < (width * height); at += 1u)
    {
        s_pixels[at] = color ^ (at * 3u);
    }
    const Raster raster = {.width = width, .height = height, .pixels = s_pixels};
    unsigned long long size = 0ULL;
    (void)EMBED_CALL(reddo2d_png_written, Reddo2dPngCfg, .width = width, .height = height, .raster = &raster,
                     .out = s_png, .room = EMBED_SIZEOF(s_png), .size_out = &size, .owner = g_view_owner);
    file_put(relative, s_png, size);
}

// the sum of `bytes` bytes at `data` after the sum `sum`
static unsigned long long summed(unsigned long long sum, const void *data, unsigned long long bytes)
{
    return zip_crc32_continue(sum, (const unsigned char *)data, (data != EMBED_NULL) ? bytes : 0ULL);
}

static unsigned long long raster_summed(unsigned long long sum, const Raster *raster)
{
    const unsigned int sides[2] = {raster->width, raster->height};
    return summed(summed(sum, sides, EMBED_SIZEOF(sides)), raster->pixels,
                  (unsigned long long)raster->width * raster->height * EMBED_SIZEOF(Color));
}

// The sum of what the play of the check holds: its images, its drawn images and its frames. Then come the regions of
// its atlases, its live limbs, its companions and its sounds
static unsigned long long play_summed(void)
{
    const Reddo2dPlay *const play = &s_play;
    const Reddo2dScene *const scene = &play->scene;
    unsigned long long sum = 0ULL;
    for (unsigned int at = 0u; at < scene->images_count; at += 1u)
    {
        sum = raster_summed(sum, &play->images[at]);
    }
    for (unsigned int at = 0u; at < play->drawn_count; at += 1u)
    {
        sum = raster_summed(sum, &play->drawn[at]);
    }
    sum = summed(sum, scene->frames, (unsigned long long)scene->frames_count * EMBED_SIZEOF(scene->frames[0]));
    sum = summed(sum, scene->drawn_frames, (unsigned long long)scene->frames_count * EMBED_SIZEOF(scene->frames[0]));
    for (unsigned int file = 0u; file < play->game.count.atlases; file += 1u)
    {
        const Reddo2dAtlas *const atlas = &play->atlases[file];
        const Reddo2dLive *const live = &play->lives[file];
        sum = summed(sum, atlas->regions, (unsigned long long)atlas->regions_count * EMBED_SIZEOF(atlas->regions[0]));
        sum = summed(sum, atlas->pages, (unsigned long long)atlas->pages_count * EMBED_SIZEOF(atlas->pages[0]));
        sum = summed(sum, live->capsules,
                     (live->frames != 0u)
                         ? EMBED_CALL(reddo2d_live.bytes, Reddo2dLiveCfg, .capsules = live->capsules_count,
                                      .frames = live->frames, .slots = live->slots)
                         : 0ULL);
    }
    for (unsigned int at = 0u; at < play->companions_count; at += 1u)
    {
        const unsigned int place[3] = {play->companions[at].file, play->companions[at].page, play->companions[at].kind};
        sum = raster_summed(summed(sum, place, EMBED_SIZEOF(place)), &play->companions[at].raster);
    }
    for (unsigned int file = 0u; file < play->game.count.sounds; file += 1u)
    {
        const AudioSound *const sound = &play->sounds[file];
        // a frame is a sample for the left and one for the right
        sum = summed(summed(sum, &sound->count, EMBED_SIZEOF(sound->count)), sound->frames,
                     (unsigned long long)sound->count * 2ULL * EMBED_SIZEOF(sound->frames[0]));
    }
    return sum;
}

// The play of the game at `path` made at the scale `scale` and ended, with its sum into `sum_out`. The answer is that
// of the play
static unsigned int played(const char *path, unsigned int scale, unsigned long long *sum_out)
{
    const unsigned int answer = EMBED_CALL(reddo2d_play.made, Reddo2dPlayCfg, .play = &s_play, .path = path,
                                           .owner = g_view_owner, .scale = scale);
    *sum_out = 0ULL;
    if (answer == REDDO2D_READ)
    {
        *sum_out = play_summed();
        EMBED_CALL(reddo2d_play.ended, Reddo2dPlayCfg, .play = &s_play, .owner = g_view_owner);
    }
    return answer;
}

// what the write of a pack takes and gives: the path of the game, the answer, and the count of the entries
typedef struct
{
    const char *game;
    unsigned int answer;
    unsigned int count;
} CheckPack;

static int pack_put(VerbaLinea *line, void *context)
{
    CheckPack *const pack = (CheckPack *)context;
    pack->answer = EMBED_CALL(reddo2d_play.packed, Reddo2dPlayCfg, .play = &s_play, .path = pack->game, .line = line,
                              .scales = CHECK_SCALES, .count_out = &pack->count, .owner = g_view_owner);
    return pack->answer == REDDO2D_READ;
}

// the pack `out` of the game at `path` written, and its bytes read into the room of the check. The answer is its bytes
static unsigned long long packed(const char *path, const char *out)
{
    CheckPack pack = {.game = path, .answer = REDDO2D_UNREAD};
    char full[PATH_MAX_LEN];
    path_of(out, full);
    const int written =
        EMBED_CALL(path_put_internal.file_put_write, PathPutCtx, .path = full, .put = pack_put, .context = &pack);
    check_that(written && (pack.answer == REDDO2D_READ) && (pack.count > 1u), out);
    unsigned long long size = 0ULL;
    check_that(platform_file_read(full, s_pack, CHECK_PACK_BYTES, &size), "the pack reads");
    return size;
}

// the answer of the open of the pack `out`, with the path of its game into `game`
static unsigned int opened(const char *out, char *game)
{
    char full[PATH_MAX_LEN];
    path_of(out, full);
    return EMBED_CALL(reddo2d_game_pack.opened, Reddo2dGamePackCfg, .path = full, .path_out = game,
                      .path_room = REDDO2D_MAP_PATH_BYTES);
}

// The game at `path` packed into `out`. Its play from the files and from the pack have one sum, at each scale
static void game_checked(const char *path, const char *out)
{
    static const unsigned int s_scales[] = {1u, CHECK_SCALE_PACKED, CHECK_SCALE_BAKED};
    unsigned long long sums[3];
    char game[REDDO2D_MAP_PATH_BYTES];
    int same = 1;
    for (unsigned int at = 0u; at < 3u; at += 1u)
    {
        check_that(played(path, s_scales[at], &sums[at]) == REDDO2D_READ, path);
    }
    // two packs of one game are the same, byte for byte
    const unsigned long long size = packed(path, out);
    const unsigned long long first = zip_crc32(s_pack, size);
    check_that((packed(path, out) == size) && (zip_crc32(s_pack, size) == first), "a pack comes out the same again");
    check_that(opened(out, game) == REDDO2D_READ, "a pack opens");
    const embed_word before = mmgr_owner_in_use(g_view_owner);
    for (unsigned int at = 0u; at < 3u; at += 1u)
    {
        unsigned long long sum = 0ULL;
        same = same && (played(game, s_scales[at], &sum) == REDDO2D_READ) && (sum == sums[at]);
    }
    check_that(same, "a play from a pack holds the same as one from the files");
    check_that(mmgr_owner_in_use(g_view_owner) == before, "each cell of a play from a pack goes back");
    reddo2d_game_pack.closed();
}

static void examples_checked(void)
{
    static const char *const s_games[][2] = {{"reddo2d/demo.game", "demo.pack"},
                                             {"reddo2d/lights.game", "lights.pack"},
                                             {"tutorial/first.game", "first.pack"},
                                             {"tutorial/room.game", "room.pack"},
                                             {"tutorial/space.game", "space.pack"}};
    for (unsigned int at = 0u; at < (EMBED_SIZEOF(s_games) / EMBED_SIZEOF(s_games[0])); at += 1u)
    {
        // the checks run in a folder of the build, two below the top of the repository
        char path[REDDO2D_MAP_PATH_BYTES];
        VerbaLinea line = mmgr_line_over(path, EMBED_SIZEOF(path));
        mmgr_line_put(&line, "../../examples/");
        mmgr_line_put(&line, s_games[at][0]);
        (void)mmgr_line_finish(&line);
        game_checked(path, s_games[at][1]);
    }
}

// each name that a list gives, with a mark after a folder
static void entry_heard(void *context, const char *name, int folder)
{
    VerbaLinea *const line = (VerbaLinea *)context;
    mmgr_line_put(line, name);
    mmgr_line_put(line, folder ? "/ " : " ");
}

// whether the folder `path` of the pack lists `names`
static int listed(const char *path, const char *names)
{
    char text[512];
    VerbaLinea line = mmgr_line_over(text, EMBED_SIZEOF(text));
    const int there =
        EMBED_CALL(reddo2d_game_files.listed, Reddo2dGameFilesCfg, .path = path, .each = entry_heard, .context = &line);
    (void)mmgr_line_finish(&line);
    return there && EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = text, .other = names, .cap = EMBED_SIZEOF(text));
}

// a game with a folder of PNG files, and the reads of its files from the pack
static void folder_checked(void)
{
    static const char *const s_folders[] = {"skeletons", "art", "art/faces"};
    char path[PATH_MAX_LEN];
    for (unsigned int at = 0u; at < 3u; at += 1u)
    {
        path_of(s_folders[at], path);
        check_that(platform_folder_made(path), s_folders[at]);
    }
    file_put("face.game", s_face_game, EMBED_SIZEOF(s_face_game) - 1u);
    file_put("a.atlas", s_atlas, EMBED_SIZEOF(s_atlas) - 1u);
    file_put("skeletons/face.skeleton", s_face_skeleton, EMBED_SIZEOF(s_face_skeleton) - 1u);
    png_put("art/a.png", 8u, 4u, 0x80ff4020u);
    png_put("art/faces/face.png", 4u, 4u, CHECK_GRAY);
    png_put("art/faces/face_n.png", 4u, 4u, CHECK_RIGHT);
    path_of("face.game", path);
    game_checked(path, "face.pack");
    char game[REDDO2D_MAP_PATH_BYTES];
    check_that((opened("face.pack", game) == REDDO2D_READ) &&
                   EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = game, .other = "pack:/face.game", .cap = 64u),
               "a pack gives the path of its game");
    check_that(listed("pack:/", "a.atlas art/ face.game skeletons/ "), "a pack lists its folders and its files once");
    check_that(listed("pack:/skeletons/../art/faces", "face.png face_n.png "), "a folder of a pack lists its files");
    check_that(!listed("pack:/none", ""), "a pack has no folder that no file is in");
    unsigned long long size = 0ULL;
    unsigned char bytes[16];
    check_that(!EMBED_CALL(reddo2d_game_files.size, Reddo2dGameFilesCfg, .path = "pack:/art/a.png", .bytes_out = &size),
               "a pack has the pixels of an image in place of its file");
    check_that(
        EMBED_CALL(reddo2d_game_files.size, Reddo2dGameFilesCfg, .path = "pack:/face.game", .bytes_out = &size) &&
            (size == (EMBED_SIZEOF(s_face_game) - 1u)),
        "a pack gives the bytes of a file");
    check_that(EMBED_CALL(reddo2d_game_files.read_at, Reddo2dGameFilesCfg, .path = "pack:/./face.game", .from = 5u,
                          .out = bytes, .capacity = 4u, .bytes_out = &size) &&
                   (size == 4u) && (EMBED_CALL(memor.cmp, MemoriaCfg, .src = bytes, .other = "play", .bytes = 4u) == 0),
               "a pack gives a piece of a file");
    reddo2d_game_pack.closed();
    check_that(EMBED_CALL(reddo2d_game_pack.found, Reddo2dGamePackCfg, .path = "pack:/face.game",
                          .kind = REDDO2D_PACK_FILE) == EMBED_NULL,
               "a closed pack has no entry");
}

// a pack that is not whole
static void damaged_checked(void)
{
    char game[REDDO2D_MAP_PATH_BYTES];
    char path[PATH_MAX_LEN];
    unsigned long long whole = 0ULL;
    unsigned long long sum = 0ULL;
    path_of("face.game", path);
    check_that(played(path, CHECK_SCALE_PACKED, &whole) == REDDO2D_READ, "the game of the check plays");
    const unsigned long long size = packed(path, "whole.pack");
    // the pack stands behind the bytes of a program
    static unsigned char s_behind[CHECK_PACK_BYTES];
    EMBED_CALL(memor.set, MemoriaCfg, .dst = s_behind, .val = 0x5au, .bytes = 4096u);
    EMBED_CALL(memor.cpy, MemoriaCfg, .dst = s_behind + 4096u, .src = s_pack, .bytes = (embed_word)size);
    file_put("behind.exe", s_behind, size + 4096u);
    check_that((opened("behind.exe", game) == REDDO2D_READ) &&
                   (played(game, CHECK_SCALE_PACKED, &sum) == REDDO2D_READ) && (sum == whole),
               "a pack behind other bytes plays the same");
    reddo2d_game_pack.closed();
    check_that(opened("face.game", game) == REDDO2D_NAME_UNKNOWN, "a file with no pack is no pack");
    check_that(opened("none.pack", game) == REDDO2D_NAME_UNKNOWN, "a file that is not there is no pack");
    file_put("cut.pack", s_pack + 64u, size - 64u);
    check_that(opened("cut.pack", game) == REDDO2D_UNREAD, "a pack whose start is not there does not open");
    s_pack[size - EMBED_SIZEOF(Reddo2dPackEnd) + REDDO2D_PACK_MARK_BYTES] += 1u;
    file_put("other.pack", s_pack, size);
    check_that(opened("other.pack", game) == REDDO2D_UNREAD, "a pack of another version does not open");
    s_pack[size - EMBED_SIZEOF(Reddo2dPackEnd) + REDDO2D_PACK_MARK_BYTES] -= 1u;
    int safe = 1;
    unsigned int refused = 0u;
    path_of("damaged.pack", path);
    for (unsigned int turn = 0u; turn < CHECK_DAMAGES; turn += 1u)
    {
        const unsigned long long at = random_next() % size;
        const unsigned char was = s_pack[at];
        // one bit of the byte changes
        s_pack[at] = (unsigned char)(was ^ (1u << (random_next() % 8u)));
        safe = safe && platform_file_written(path, s_pack, size);
        s_pack[at] = was;
        const unsigned int answer = opened("damaged.pack", game);
        const int plays = (answer == REDDO2D_READ) && (played(game, CHECK_SCALE_PACKED, &sum) == REDDO2D_READ);
        reddo2d_game_pack.closed();
        safe = safe && (!plays || (sum == whole));
        refused += plays ? 0u : 1u;
    }
    check_that(safe, "a damaged pack refuses, or it plays the same");
    check_that(refused > (CHECK_DAMAGES / 4u), "a damage shows");
}

// each image of a pack of one color, of noise and of a size that is no multiple of a tile
static void blocks_checked(void)
{
    static Color s_pixels[200u * 130u];
    static Color s_read[200u * 130u];
    static unsigned char s_file[1u << 18u];
    static Reddo2dPacker s_packer;
    static const unsigned int s_sides[][2] = {{1u, 1u}, {64u, 64u}, {65u, 64u}, {200u, 130u}, {3u, 129u}};
    for (unsigned int kind = 0u; kind < 3u; kind += 1u)
    {
        for (unsigned int side = 0u; side < 5u; side += 1u)
        {
            const Raster raster = {.width = s_sides[side][0], .height = s_sides[side][1], .pixels = s_pixels};
            const unsigned int pixels = raster.width * raster.height;
            for (unsigned int at = 0u; at < pixels; at += 1u)
            {
                s_pixels[at] = (kind == 0u) ? 0xff102030u : (kind == 1u) ? random_next() : (0xff000000u + (at % 7u));
            }
            VerbaLinea line = mmgr_line_over((char *)s_file, EMBED_SIZEOF(s_file));
            unsigned int count = 0u;
            EMBED_CALL(reddo2d_game_pack.begun, Reddo2dGamePackCfg, .packer = &s_packer, .path = "a.game",
                       .line = &line, .owner = g_view_owner);
            EMBED_CALL(reddo2d_game_pack.put, Reddo2dGamePackCfg, .path = "a.game", .kind = REDDO2D_PACK_FILE,
                       .data = s_pixels, .bytes = (unsigned long long)pixels * EMBED_SIZEOF(Color));
            EMBED_CALL(reddo2d_game_pack.put, Reddo2dGamePackCfg, .path = "a.svg", .kind = REDDO2D_PACK_IMAGE,
                       .scale = 4u, .raster = &raster);
            const unsigned int answer =
                EMBED_CALL(reddo2d_game_pack.ended, Reddo2dGamePackCfg, .packer = &s_packer, .count_out = &count);
            check_that((answer == REDDO2D_READ) && (count == 2u), "a pack of an image ends");
            file_put("blocks.pack", s_file, s_packer.at);
            char game[REDDO2D_MAP_PATH_BYTES];
            check_that(opened("blocks.pack", game) == REDDO2D_READ, "a pack of an image opens");
            const Reddo2dPackEntry *const image =
                EMBED_CALL(reddo2d_game_pack.found, Reddo2dGamePackCfg, .path = "pack:/a.svg",
                           .kind = REDDO2D_PACK_IMAGE, .scale = 4u);
            const Reddo2dPackEntry *const file = EMBED_CALL(reddo2d_game_pack.found, Reddo2dGamePackCfg,
                                                            .path = "pack:/a.game", .kind = REDDO2D_PACK_FILE);
            const Reddo2dPackEntry *const entries[2] = {image, file};
            for (unsigned int at = 0u; at < 2u; at += 1u)
            {
                EMBED_CALL(memor.set, MemoriaCfg, .dst = s_read, .val = 0u, .bytes = EMBED_SIZEOF(s_read));
                check_that((entries[at] != EMBED_NULL) &&
                               EMBED_CALL(reddo2d_game_pack.unpacked, Reddo2dGamePackCfg, .entry = entries[at],
                                          .out = s_read) &&
                               (EMBED_CALL(memor.cmp, MemoriaCfg, .src = s_read, .other = s_pixels,
                                           .bytes = pixels * EMBED_SIZEOF(Color)) == 0),
                           "the blocks of an entry unpack to its bytes");
            }
            reddo2d_game_pack.closed();
        }
    }
}

static void names_checked(void)
{
    static const char *const s_names[][2] = {{"a.png", "a.png"},
                                             {"./a//b/./c.png", "a/b/c.png"},
                                             {"a/../b.png", "b.png"},
                                             {"a/b/../../c.png", "c.png"},
                                             {"../a.png", "../a.png"},
                                             {"a/../../b.png", "../b.png"},
                                             {"../../a/../b.png", "../../b.png"},
                                             {"a\\b\\c.png", "a/b/c.png"},
                                             {"..a/b..", "..a/b.."},
                                             {".", ""}};
    for (unsigned int at = 0u; at < (EMBED_SIZEOF(s_names) / EMBED_SIZEOF(s_names[0])); at += 1u)
    {
        char name[REDDO2D_ART_PATH];
        const embed_word bytes =
            EMBED_CALL(reddo2d_game_pack.named, Reddo2dGamePackCfg, .path = s_names[at][0], .path_out = name);
        check_text(name, bytes, s_names[at][1], "a name of a pack has no step back past a folder");
    }
}

// a game whose file is outside the reach of its folder gives a refusal with the path of the file
static void outside_checked(void)
{
    char path[PATH_MAX_LEN];
    char text[PATH_MAX_LEN];
    char full[PATH_MAX_LEN];
    path_of("art/a.png", full);
    VerbaLinea line = mmgr_line_over(text, EMBED_SIZEOF(text));
    mmgr_line_put(&line, "skeleton far\nx -4\ny -4\nsize 8 8\nfps 1\nimages ");
    mmgr_line_put(&line, s_root);
    mmgr_line_put(&line, "/art/faces\nbone root\nslot root.body attachment face\nskin default\n"
                         "attachment root.body.face region width 4 height 4\nend\nanimation still\ntime 0\nend\n");
    file_put("far.skeleton", text, mmgr_line_finish(&line));
    static const char s_far[] =
        "game far\nview 32 24\natlas far far.skeleton\nobject hero sprite_index far.far.still\n";
    char near[PATH_MAX_LEN];
    path_of("near", near);
    check_that(platform_folder_made(near), "the folder of the game is made");
    file_put("near/far.game",
             "game far\nview 32 24\natlas far ../far.skeleton\nobject hero sprite_index far.far.still\n",
             EMBED_SIZEOF(s_far) - 1u + 3u);
    path_of("near/far.game", path);
    CheckPack pack = {.game = path, .answer = REDDO2D_READ};
    path_of("far.pack", full);
    const int written =
        EMBED_CALL(path_put_internal.file_put_write, PathPutCtx, .path = full, .put = pack_put, .context = &pack);
    check_that(!written && (pack.answer == REDDO2D_RANGE), "a file with a path from the root of a drive is a refusal");
    check_that(!reddo2d_game_pack.making(), "a refusal ends the pack");
}

int program_main(int word_count, char **words)
{
    (void)word_count;
    (void)words;
    (void)pool_made(POOL_BYTES);
    check_folder("game_pack", s_root);
    names_checked();
    blocks_checked();
    folder_checked();
    damaged_checked();
    outside_checked();
    examples_checked();
    return check_ended();
}
