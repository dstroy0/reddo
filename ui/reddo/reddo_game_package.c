// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// reddo_game_package.c: the word `package` of reddo. It makes one file of a game and of all that it plays with. The
// word is `reddo package <game> <out> [--player <program>] [--scales <n>[,<n>]...]`.
//
// An `<out>` that ends in `.pack` is the pack alone, which reddo_player opens. Another `<out>` is a program: the player
// with the pack behind it. The player is reddo_player beside reddo, or `<program>`, which can be the player of another
// system. A program of Windows opens no console window, as a person starts it with a press on its file.
//
// A program of macOS has a signature, and a program with other bytes behind it cannot have one. For a player of macOS,
// `<out>` is thus a copy of the player, and the pack is `<out>.pack` beside it.
//
// `--scales` gives the scales of the window that the pack has the pictures of. With none, they are those of a window
// and of the whole screen on the usual monitors (play_pack.c). The word opens no window. A refusal goes to the
// standard error with its path, its line and its reason, and `<out>` then stays as it was
#include "../../includes/reddo/reddo2d/answer.h"
#include "../../includes/reddo/reddo2d/game_pack.h"
#include "../../includes/reddo/reddo2d/play.h"
#include "base/system_calls/command_line_base_calls.h"
#include "endian/endian.h"
#include "reddo.h"
#include "reddo_started.h"

// the owner of the cells of the package, the owner of reddo
#define PACKAGE_OWNER g_reddo_owner
// the name of the player beside reddo, and the end of a program of Windows
#define PACKAGE_PLAYER "reddo_player"
#define PACKAGE_WINDOWS ".exe"
// the largest scale of a window that `--scales` takes, one for each bit of the word of the scales
#define PACKAGE_SCALES 32u
// The place of the head of a program of Windows, and the place of its subsystem in that head. Then the subsystems of a
// program with a console window and with none
#define PACKAGE_HEAD_AT 0x3cu
#define PACKAGE_SUBSYSTEM_AT 0x5cu
#define PACKAGE_CONSOLE 3u
#define PACKAGE_WINDOWED 2u
// the bytes of the start of a program that tell its system
#define PACKAGE_MARK 4u

// A package. It holds the words: the game, the file that comes out, the player and the scales. `player` is empty for a
// pack alone. The bytes of the player lie in a map of its file. `beside` is 1 for a player of macOS. Then come the
// answer of the pack and whether the write came to it
typedef struct
{
    const char *game;
    const char *out;
    char player[PATH_MAX_LEN];
    unsigned int scales;
    const unsigned char *program;
    unsigned long long program_bytes;
    unsigned int beside;
    unsigned int answer;
    unsigned int packed;
} GamePackage;

// a run of reddo makes one package
static GamePackage s_package;
static Reddo2dPlay s_play;

// the scales of the text `text`, numbers from 1 to PACKAGE_SCALES with a comma between two, or 0 where it does not read
static unsigned int package_scales_read(const char *text)
{
    unsigned int scales = 0u;
    const char *at = text;
    int whole = 1;
    while (whole)
    {
        const char *end = at;
        const embed_word scale = EMBED_CALL(cellul.to_ulong_in, TransfiguroCfg, .src = at, .end = &end, .base = 10u);
        const int inside = (end != at) && (scale >= 1u) && (scale <= PACKAGE_SCALES);
        scales |= inside ? (1u << (scale - 1u)) : 0u;
        whole = inside && (*end == ',');
        scales = (inside && ((*end == ',') || (*end == '\0'))) ? scales : 0u;
        at = end + 1;
    }
    return scales;
}

// The words of `args` read into the package. 1, or 0 where they do not read
static int package_words_read(const ReddoWordsCfg *args)
{
    s_package.game = (args->count > 2) ? args->words[2] : EMBED_NULL;
    s_package.out = (args->count > 3) ? args->words[3] : EMBED_NULL;
    int read = (args->count > 3) && ((args->count % 2) == 0);
    for (int at = 4; read && (at < args->count); at += 2)
    {
        const char *const value = args->words[at + 1];
        if (EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = args->words[at], .other = "--player", .cap = 16u))
        {
            VerbaLinea line = mmgr_line_over(s_package.player, PATH_MAX_LEN);
            mmgr_line_put(&line, value);
            read = mmgr_line_finish(&line) != 0u;
        }
        else
        {
            read = EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = args->words[at], .other = "--scales", .cap = 16u);
            s_package.scales = read ? package_scales_read(value) : 0u;
            read = s_package.scales != 0u;
        }
    }
    return read;
}

// the path of the player beside reddo into the package, with the end that the program of reddo has
static void package_player_found(void)
{
    char own[PATH_MAX_LEN] = "";
    char folder[PATH_MAX_LEN];
    (void)platform_program_path(own, PATH_MAX_LEN);
    VerbaLinea line = mmgr_line_over(s_package.player, PATH_MAX_LEN);
    if (EMBED_CALL(path_out_type_internal.path_parent, PathOutTypeCtx, .path = own, .out = folder))
    {
        mmgr_line_put(&line, folder);
        mmgr_line_ch(&line, '/');
    }
    mmgr_line_put(&line, PACKAGE_PLAYER);
    mmgr_line_put(&line, reddo_path_ends(own, PACKAGE_WINDOWS) ? PACKAGE_WINDOWS : "");
    (void)mmgr_line_finish(&line);
}

// whether the program in the map of the package starts with the bytes `mark`
static int package_marked(const unsigned char *mark)
{
    return (s_package.program_bytes >= PACKAGE_MARK) &&
           (EMBED_CALL(memor.cmp, MemoriaCfg, .src = s_package.program, .other = mark, .bytes = PACKAGE_MARK) == 0);
}

// The place of the subsystem in the program of the package, 0 for a program that is not one of Windows with a console
static unsigned long long package_subsystem_at(void)
{
    const unsigned char *const program = s_package.program;
    const unsigned long long bytes = s_package.program_bytes;
    if ((bytes < (PACKAGE_HEAD_AT + 4u)) || (program[0] != 'M') || (program[1] != 'Z'))
    {
        return 0ULL;
    }
    const unsigned long long head = (unsigned long long)EMBED_CALL(
        parva_extremitas.rd, EndianCfg, .src = program + PACKAGE_HEAD_AT, .width = MMGR_ENDIAN_32);
    const int inside = (head < bytes) && ((bytes - head) > (PACKAGE_SUBSYSTEM_AT + 1u));
    const int windows = inside && (EMBED_CALL(memor.cmp, MemoriaCfg, .src = program + head, .other = "PE\0\0",
                                              .bytes = PACKAGE_MARK) == 0);
    return (windows && (program[head + PACKAGE_SUBSYSTEM_AT] == PACKAGE_CONSOLE)) ? (head + PACKAGE_SUBSYSTEM_AT)
                                                                                  : 0ULL;
}

// The program of the package put to `line`, with no console window on Windows, then zeros up to the place of a pack
static void package_program_put(VerbaLinea *line)
{
    static const char s_windowed[1] = {(char)PACKAGE_WINDOWED};
    static const char s_zeros[REDDO2D_PACK_ALIGNED] = {0};
    // Explicit cast reads the program as the bytes of a text, which a line takes. A program in memory fits a size
    const char *const program = (const char *)s_package.program;
    const embed_word bytes = (embed_word)s_package.program_bytes;
    const embed_word at = (embed_word)package_subsystem_at();
    (void)mmgr_line_put_n(line, program, at);
    (void)mmgr_line_put_n(line, s_windowed, (at != 0u) ? 1u : 0u);
    const embed_word from = (at != 0u) ? (at + 1u) : 0u;
    (void)mmgr_line_put_n(line, program + from, bytes - from);
    (void)mmgr_line_put_n(line, s_zeros,
                          (REDDO2D_PACK_ALIGNED - (bytes % REDDO2D_PACK_ALIGNED)) % REDDO2D_PACK_ALIGNED);
}

// the whole package put to `line`. 1, or 0 with the answer kept
static int package_put(VerbaLinea *line, void *context)
{
    unsigned int count = 0u;
    (void)context;
    if ((s_package.program != EMBED_NULL) && (s_package.beside == 0u))
    {
        package_program_put(line);
    }
    s_package.packed = 1u;
    s_package.answer =
        EMBED_CALL(reddo2d_play.packed, Reddo2dPlayCfg, .play = &s_play, .path = s_package.game, .line = line,
                   .scales = s_package.scales, .count_out = &count, .owner = PACKAGE_OWNER);
    return s_package.answer == REDDO2D_READ;
}

// the message `id` said with the path `path`. The answer is 1, the exit of a refusal
static int package_refused(const char *id, const char *path)
{
    char text[PATH_MAX_LEN + ERR_MSG_MAX_LEN];
    VerbaLinea line = mmgr_line_over(text, EMBED_SIZEOF(text));
    command_line_message_put(&(MessageCfg){.id = id,
                                           .out = &line,
                                           .names = (const char *const[]){"path"},
                                           .values = (const char *const[]){path},
                                           .count = 1u});
    mmgr_line_ch(&line, '\n');
    (void)mmgr_line_finish(&line);
    EMBED_CALL(reddo_said, ReddoCfg, .text = text);
    return 1;
}

// the refusal of the play said, as a compiler gives a fault: its path, its line and its reason. The answer is 1
static int package_play_refused(void)
{
    char text[PATH_MAX_LEN + ERR_MSG_MAX_LEN];
    VerbaLinea line = mmgr_line_over(text, EMBED_SIZEOF(text));
    mmgr_line_put(&line, s_play.path);
    if (s_play.line != 0u)
    {
        mmgr_line_ch(&line, ':');
        mmgr_line_decimal(&line, s_play.line, 1u);
    }
    mmgr_line_put(&line, ": ");
    mmgr_line_put(&line, EMBED_CALL(reddo2d_answer.reason, Reddo2dAnswerCfg, .answer = s_package.answer,
                                    .game = reddo_path_ends(s_play.path, ".game") ? 1u : 0u));
    mmgr_line_ch(&line, '\n');
    (void)mmgr_line_finish(&line);
    EMBED_CALL(reddo_said, ReddoCfg, .text = text);
    return 1;
}

// Whether the package can go to `path`: no file is there, or the file holds a pack. Thus a wrong word never writes over
// a file of the game
static int package_free(const char *path)
{
    unsigned long long size = 0ULL;
    unsigned long long got = 0ULL;
    Reddo2dPackEnd end = {0};
    if (!platform_file_size(path, &size))
    {
        return 1;
    }
    return (size >= EMBED_SIZEOF(end)) &&
           platform_file_read_at(path, size - EMBED_SIZEOF(end), &end, EMBED_SIZEOF(end), &got) &&
           (EMBED_CALL(memor.cmp, MemoriaCfg, .src = end.mark, .other = REDDO2D_PACK_MARK,
                       .bytes = REDDO2D_PACK_MARK_BYTES) == 0);
}

// The package made whole. Its pack goes to `path`, and the copy of a player of macOS to the word `<out>`. The answer is
// the exit of the program
static int package_written(const char *path)
{
    if (!package_free(path))
    {
        return package_refused("reddo.package-taken", path);
    }
    const int written = EMBED_CALL(path_put_internal.file_put_write, PathPutCtx, .path = path, .put = package_put,
                                   .context = &s_package);
    if (!written)
    {
        return ((s_package.packed != 0u) && (s_package.answer != REDDO2D_READ))
                   ? package_play_refused()
                   : package_refused("reddo.package-not-written", path);
    }
    unsigned int mode = 0u;
    const int programs = s_package.program != EMBED_NULL;
    if (s_package.beside != 0u)
    {
        const FilePiece piece = {s_package.program, s_package.program_bytes};
        if (!system_calls_file_pieces_write(&(PathCountCtx){.path = s_package.out, .pieces = &piece, .count = 1u}))
        {
            return package_refused("reddo.package-not-written", s_package.out);
        }
    }
    // a system with permission bits starts the copy only where it has those of the player
    if (programs && platform_file_mode(s_package.player, &mode) && !platform_file_mode_set(s_package.out, mode))
    {
        return package_refused("reddo.package-not-written", s_package.out);
    }
    unsigned long long size = 0ULL;
    char bytes[LABEL_MAX_LEN];
    char text[PATH_MAX_LEN + ERR_MSG_MAX_LEN];
    (void)platform_file_size(path, &size);
    VerbaLinea count = mmgr_line_over(bytes, EMBED_SIZEOF(bytes));
    mmgr_line_decimal(&count, size, 1u);
    (void)mmgr_line_finish(&count);
    VerbaLinea line = mmgr_line_over(text, EMBED_SIZEOF(text));
    command_line_message_put(&(MessageCfg){.id = "reddo.game-packaged",
                                           .out = &line,
                                           .names = (const char *const[]){"path", "bytes"},
                                           .values = (const char *const[]){path, bytes},
                                           .count = 2u});
    mmgr_line_ch(&line, '\n');
    (void)mmgr_line_finish(&line);
    EMBED_CALL(reddo_said, ReddoCfg, .text = text);
    return 0;
}

int reddo_game_packaged(const ReddoWordsCfg *args)
{
    static const unsigned char s_macos[][PACKAGE_MARK] = {{0xcfu, 0xfau, 0xedu, 0xfeu}, {0xcau, 0xfeu, 0xbau, 0xbeu}};
    EMBED_CALL(memor.set, MemoriaCfg, .dst = &s_package, .val = 0u, .bytes = EMBED_SIZEOF(s_package));
    if (!package_words_read(args))
    {
        reddo_message_said("reddo.package-usage");
        return 2;
    }
    if (reddo_path_ends(s_package.out, REDDO2D_PACK_END))
    {
        return package_written(s_package.out);
    }
    if (s_package.player[0] == '\0')
    {
        package_player_found();
    }
    s_package.program = platform_file_mapped(s_package.player, &s_package.program_bytes);
    if ((s_package.program == EMBED_NULL) || (s_package.program_bytes == 0ULL))
    {
        return package_refused("reddo.package-player", s_package.player);
    }
    s_package.beside = (package_marked(s_macos[0]) || package_marked(s_macos[1])) ? 1u : 0u;
    char path[PATH_MAX_LEN];
    VerbaLinea line = mmgr_line_over(path, PATH_MAX_LEN);
    mmgr_line_put(&line, s_package.out);
    mmgr_line_put(&line, (s_package.beside != 0u) ? REDDO2D_PACK_END : "");
    const int whole = mmgr_line_finish(&line) != 0u;
    const int exit = whole ? package_written(path) : package_refused("reddo.package-not-written", s_package.out);
    platform_file_unmapped(s_package.program, s_package.program_bytes);
    return exit;
}
