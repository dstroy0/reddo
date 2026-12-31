// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// pixel_macro_commands.c: the macros, as tabvla has them. A macro is a text with a line for each input, `key <name>` or
// `text <bytes>` (input_lines.h). A command with its words is a line too, as a step of a door macro. A retained macro
// is a setting of its own, and its keys are a second one.
//
// A macro that plays waits here, and pixel_macro_step takes its next line. The command line takes the lines one after
// another. The window takes a line after the inputs of the one before it
#include "pixel_macro.h"

#include "../../includes/reddo/reddo2d/statement.h"
#include "base/system_calls/system_calls.h"
#include "cellularum_laboro/cellularum_laboro.h"
#include "program/command_line/saved_setting.h"
#include "program/machine/state.h"
#include "text/text.h"
#include "window/input_lines.h"

#define MACRO_KEY "macro."
#define MACRO_KEYS_KEY "keys.macro."
#define MACRO_FILE_MOST (1ULL << 20u)

// The macro recorded last, or the one that plays. It has its text and the place of its next line. Then come the count
// of the plays that remain, and the number of the line that ran
typedef struct
{
    char text[PIXEL_MACRO_BYTES];
    unsigned long long length;
    int records;
    unsigned char *play;
    unsigned long long size;
    unsigned long long at;
    int times;
    unsigned int line;
} PixelMacroCtx;

static PixelMacroCtx s_macro;

int pixel_setting_read(const char *key, char *value, embed_word room)
{
    char folder[PATH_MAX_LEN];
    if (!EMBED_CALL(folder_internal.home_folder, FolderCtx, .folder_out = folder))
    {
        return 0;
    }
    StateEntries entries = state_entries_alloc(&(StateEntriesCfg){.folder = folder, .owner = PIXEL_OWNER});
    const int read =
        state_entry_value(&(StateEntryCfg){.entries = &entries, .key = key, .out = value, .capacity = room}) !=
        EMBED_NULL;
    state_entries_release(&(StateEntriesCfg){.entries = &entries});
    return read;
}

// the setting `prefix` with the name `name` after it, into `key`. 1, or 0 where it does not fit
static int macro_setting(const char *prefix, const char *name, char key[NAME_MAX_LEN])
{
    VerbaLinea line = mmgr_line_over(key, NAME_MAX_LEN);
    mmgr_line_put(&line, prefix);
    mmgr_line_put(&line, name);
    return mmgr_line_finish(&line) != 0ULL;
}

// ---- the record ----

int pixel_macro_records(void)
{
    return s_macro.records;
}

void pixel_macro_recorded(Studio *studio, const PixelMacroLine *put)
{
    if (!s_macro.records)
    {
        return;
    }
    VerbaLinea line = mmgr_line_over(s_macro.text + s_macro.length, PIXEL_MACRO_BYTES - s_macro.length);
    if (put->type != INPUT_LINE_NONE)
    {
        input_line_put(&(InputLineCfg){.put = &line, .type = put->type, .text = put->text, .size = put->size});
    }
    else
    {
        mmgr_line_put(&line, put->text);
        for (unsigned int at = 0u; at < put->count; at += 1u)
        {
            mmgr_line_ch(&line, ' ');
            statement_name_put(&line, put->words[at]);
        }
        mmgr_line_ch(&line, '\n');
    }
    if (mmgr_line_finish(&line) == 0ULL)
    {
        s_macro.text[s_macro.length] = '\0';
        s_macro.records = 0;
        (void)studio_refused(studio, STUDIO_SAY_MACRO_FULL, EMBED_NULL);
        return;
    }
    s_macro.length += line.at;
}

static int recorded(const PixelCommandCfg *args)
{
    s_macro.records = !s_macro.records;
    if (s_macro.records)
    {
        s_macro.length = 0ULL;
        s_macro.text[0] = '\0';
    }
    studio_say(args->studio, s_macro.records ? STUDIO_SAY_MACRO_RECORDS : STUDIO_SAY_MACRO_RECORDED, EMBED_NULL);
    return 1;
}

// the recorded macro written to a file, which a later run of the program plays
static int filed(const PixelCommandCfg *args)
{
    if (s_macro.length == 0ULL)
    {
        return studio_refused(args->studio, STUDIO_SAY_MACRO_NONE, EMBED_NULL);
    }
    return platform_file_written(args->words[0], s_macro.text, s_macro.length) ||
           studio_refused(args->studio, STUDIO_SAY_FILE_UNWRITTEN, args->words[0]);
}

// ---- the play ----

void pixel_macro_ended(void)
{
    pixel_cell_free(s_macro.play);
    s_macro.play = EMBED_NULL;
    s_macro.times = 0;
}

int pixel_macro_plays(void)
{
    return s_macro.times > 0;
}

unsigned int pixel_macro_line(void)
{
    return s_macro.line;
}

int pixel_macro_next(Studio *studio, PixelMacroLine *line)
{
    // the bytes of the line, and its words, which last until the next line
    static char s_bytes[PIXEL_MACRO_BYTES];
    static const char *s_words[REDDO2D_WORDS];
    while (pixel_macro_plays())
    {
        if (s_macro.at >= s_macro.size)
        {
            s_macro.at = 0ULL;
            s_macro.line = 0u;
            s_macro.times -= 1;
            continue;
        }
        const char *const text = (const char *)s_macro.play;
        InputLine read = {INPUT_LINE_NONE, 0ULL};
        // a macro has at most MACRO_FILE_MOST bytes
        const StatementLine whole = statement_line(text, (unsigned int)s_macro.size, (unsigned int)s_macro.at);
        // the blanks at the end of a typed text are a part of it, and thus the read takes the line itself
        (void)input_line_read(&(InputLineCfg){.text = text + s_macro.at,
                                              .size = s_macro.size - s_macro.at,
                                              .out = s_bytes,
                                              .capacity = EMBED_SIZEOF(s_bytes),
                                              .line = &read});
        s_macro.at = whole.next;
        s_macro.line += 1u;
        if (read.type != INPUT_LINE_NONE)
        {
            *line = (PixelMacroLine){.type = read.type, .text = s_bytes, .size = read.length};
            return 1;
        }
        StatementWord words[REDDO2D_WORDS];
        unsigned int count = 0u;
        VerbaLinea put = mmgr_line_over(s_bytes, EMBED_SIZEOF(s_bytes));
        if (statement_words_split(whole.text, whole.length, words, &count) != REDDO2D_READ)
        {
            pixel_macro_ended();
            return studio_refused(studio, STUDIO_SAY_WORDS, EMBED_NULL);
        }
        // a line of a semicolon is a comment, as in the texts of reddo2d
        if ((count == 0u) || (words[0].text[0] == ';'))
        {
            continue;
        }
        for (unsigned int at = 0u; at < count; at += 1u)
        {
            s_words[at] = s_bytes + put.at;
            (void)mmgr_line_put_n(&put, words[at].text, words[at].length);
            mmgr_line_ch(&put, '\0');
        }
        if (!mmgr_line_ok(&put))
        {
            pixel_macro_ended();
            return studio_refused(studio, STUDIO_SAY_MACRO_FULL, EMBED_NULL);
        }
        *line =
            (PixelMacroLine){.type = INPUT_LINE_NONE, .text = s_words[0], .words = s_words + 1, .count = count - 1u};
        return 1;
    }
    pixel_macro_ended();
    return 0;
}

// The macro of a word: a retained macro with that name, or else the file with that path. A word that is a number gives
// the count of the plays. With no name the macro recorded last plays
static int played(const PixelCommandCfg *args)
{
    Studio *const studio = args->studio;
    int times = 1;
    const char *name = EMBED_NULL;
    for (unsigned int at = 0u; at < args->count; at += 1u)
    {
        const int counts = pointer_words_number(args->words[at], &times);
        name = counts ? name : args->words[at];
    }
    if (pixel_macro_plays() || s_macro.records)
    {
        return studio_refused(studio, STUDIO_SAY_MACRO_BUSY, EMBED_NULL);
    }
    unsigned long long size = s_macro.length;
    int found = name == EMBED_NULL;
    char key[NAME_MAX_LEN];
    char retained[PIXEL_MACRO_BYTES];
    const char *text = s_macro.text;
    if (!found && macro_setting(MACRO_KEY, name, key) && pixel_setting_read(key, retained, EMBED_SIZEOF(retained)))
    {
        text = retained;
        size = pixel_length(retained);
        found = 1;
    }
    if (!found)
    {
        if (!platform_file_size(name, &size) || (size > MACRO_FILE_MOST))
        {
            return studio_refused(studio, STUDIO_SAY_MACRO_UNKNOWN, name);
        }
        s_macro.play = (unsigned char *)pixel_cell(size + 1ULL);
        found = (s_macro.play != EMBED_NULL) && platform_file_read(name, s_macro.play, size, &size);
    }
    else
    {
        s_macro.play = (unsigned char *)pixel_cell(size + 1ULL);
        if (s_macro.play != EMBED_NULL)
        {
            pixel_copy(s_macro.play, text, size);
        }
    }
    if (!found || (s_macro.play == EMBED_NULL) || (size == 0ULL))
    {
        pixel_macro_ended();
        return studio_refused(studio, (name != EMBED_NULL) ? STUDIO_SAY_MACRO_UNKNOWN : STUDIO_SAY_MACRO_NONE, name);
    }
    s_macro.size = size;
    s_macro.at = 0ULL;
    s_macro.line = 0u;
    s_macro.times = times;
    return 1;
}

// ---- the retained macros ----

static int retained(const PixelCommandCfg *args)
{
    char key[NAME_MAX_LEN];
    if (s_macro.length == 0ULL)
    {
        return studio_refused(args->studio, STUDIO_SAY_MACRO_NONE, EMBED_NULL);
    }
    if (!macro_setting(MACRO_KEY, args->words[0], key))
    {
        return studio_refused(args->studio, STUDIO_SAY_WORDS, args->name);
    }
    EMBED_CALL(saved_setting.save, SavedSettingCfg, .key = key, .value = s_macro.text);
    return 1;
}

static int forgotten(const PixelCommandCfg *args)
{
    char key[NAME_MAX_LEN];
    char keys[NAME_MAX_LEN];
    if (!macro_setting(MACRO_KEY, args->words[0], key) || !macro_setting(MACRO_KEYS_KEY, args->words[0], keys))
    {
        return studio_refused(args->studio, STUDIO_SAY_MACRO_UNKNOWN, args->words[0]);
    }
    EMBED_CALL(saved_setting.save, SavedSettingCfg, .key = key, .value = EMBED_NULL);
    EMBED_CALL(saved_setting.save, SavedSettingCfg, .key = keys, .value = EMBED_NULL);
    return 1;
}

static int keyed(const PixelCommandCfg *args)
{
    char key[NAME_MAX_LEN];
    if (!macro_setting(MACRO_KEYS_KEY, args->words[0], key))
    {
        return studio_refused(args->studio, STUDIO_SAY_MACRO_UNKNOWN, args->words[0]);
    }
    EMBED_CALL(saved_setting.save, SavedSettingCfg, .key = key,
               .value = (args->count > 1u) ? args->words[1] : EMBED_NULL);
    return 1;
}

#define PASSES (PIXEL_COMMAND_FREE | PIXEL_COMMAND_PASSES)

static const PixelCommand s_commands[] = {
    {"macro-record", 0u, PASSES | PIXEL_COMMAND_KEEPS, recorded, 0u},
    {"macro-play", 0u, PASSES, played, 0u},
    {"macro-save", 1u, PASSES | PIXEL_COMMAND_KEEPS, filed, 0u},
    {"macro-retain", 1u, PASSES | PIXEL_COMMAND_KEEPS, retained, 0u},
    {"macro-keys", 1u, PASSES | PIXEL_COMMAND_KEEPS, keyed, 0u},
    {"macro-forget", 1u, PASSES | PIXEL_COMMAND_KEEPS, forgotten, 0u},
};

const PixelCommandTable g_pixel_macro_commands = PIXEL_COMMANDS(s_commands);
