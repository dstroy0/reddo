// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// pixel_macro_commands.c: the macros, as tabvla has them. A macro is a text with a line for each input, `key <name>` or
// `text <bytes>` (input_lines.h). A command with its words is a line too, as a step of a door macro. A retained macro
// is a setting of its own, and its keys are a second one.
//
// A macro that plays waits here, and pixel_macro_step takes its next line. The command line takes the lines one after
// another. The window takes a line after the inputs of the one before it
#include "pixel_macro.h"
#include "pixel_window.h"

#include "../../includes/reddo/reddo2d/statement.h"
#include "base/system_calls/system_calls.h"
#include "cellularum_laboro/cellularum_laboro.h"
#include "program/command_line/saved_setting.h"
#include "program/machine/state.h"
#include "text/text.h"
#include "window/input_event.h"
#include "window/input_lines.h"

#define MACRO_KEY "macro."
#define MACRO_KEYS_KEY "keys.macro."
// the most bytes of a macro in a file. The place of a line is an unsigned int, and a line has far fewer bytes than the
// rest
#define MACRO_FILE_MOST (1ULL << 31u)
// the points of one line of a stroke, two words each
#define STROKE_POINTS 200u
#define NUMBER_ROOM 12u
// the time from one line of a tutorial to the next one, which a person can follow
#define TUTORIAL_LINE_MS 500ULL
// the bytes of a note after the text of a line: the line end, and the two fences
#define NOTE_ENDS 16u
#define TOOL_BIT(tool_) (1u << (tool_))
// A stroke of these tools is the same in two lines, the second one from the last point of the first
#define TOOLS_PARTED                                                                                                   \
    (TOOL_BIT(STUDIO_PENCIL) | TOOL_BIT(STUDIO_ERASER) | TOOL_BIT(STUDIO_SPRAY) | TOOL_BIT(STUDIO_BLUR) |              \
     TOOL_BIT(STUDIO_JUMBLE))
// the path of these tools is their shape, and each other tool takes the first point and the last alone
#define TOOLS_TRACED                                                                                                   \
    (TOOL_BIT(STUDIO_CURVE) | TOOL_BIT(STUDIO_CONTOUR) | TOOL_BIT(STUDIO_LASSO) | TOOL_BIT(STUDIO_POLYGON) |           \
     TOOL_BIT(STUDIO_LASSO_POLYGON))

// The macro recorded last, or the one that plays. It has its text and the place of its next line. Then come the count
// of the plays that remain, and the number of the line that ran. Then the points of the stroke under way with its
// button, and the length of the text before it.
//
// Last come the tutorial, the bytes of its note, and the place after the last line of its step. `hurried` is 1 where the
// rest of the step plays with no wait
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
    int point[2u * STROKE_POINTS];
    unsigned int points;
    unsigned int button;
    unsigned long long before;
    char number[2u * STROKE_POINTS][NUMBER_ROOM];
    const char *word[2u * STROKE_POINTS];
    PixelTutorial tutorial;
    char note[PIXEL_MACRO_BYTES];
    unsigned long long end;
    int hurried;
} PixelMacroCtx;

static PixelMacroCtx s_macro;

// what a command of the play does: the whole macro, a step of a tutorial, or the end of the tutorial
#define PLAYS_WHOLE 0u
#define PLAYS_STEPS 1u
#define PLAYS_NONE 2u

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

// `count` numbers as the words of the line of `command`
static void numbers_recorded(Studio *studio, const char *command, const int *numbers, unsigned int count)
{
    for (unsigned int at = 0u; at < count; at += 1u)
    {
        VerbaLinea line = mmgr_line_over(s_macro.number[at], NUMBER_ROOM);
        const int below = numbers[at] < 0;
        if (below)
        {
            mmgr_line_ch(&line, '-');
        }
        mmgr_line_decimal(&line, (unsigned int)(below ? -numbers[at] : numbers[at]), 1u);
        (void)mmgr_line_finish(&line);
        s_macro.word[at] = s_macro.number[at];
    }
    pixel_macro_recorded(
        studio, &(PixelMacroLine){.type = INPUT_LINE_NONE, .text = command, .words = s_macro.word, .count = count});
}

static void points_recorded(Studio *studio)
{
    numbers_recorded(studio, (s_macro.button == BUTTON_RIGHT) ? "use-tool-right" : "use-tool", s_macro.point,
                     2u * s_macro.points);
}

void pixel_macro_point(Studio *studio, unsigned int button, int across, int down)
{
    const unsigned int tool = TOOL_BIT(studio->tool);
    unsigned int at = s_macro.points;
    if (!s_macro.records ||
        ((at != 0u) && (s_macro.point[(2u * at) - 2u] == across) && (s_macro.point[(2u * at) - 1u] == down)))
    {
        return;
    }
    if (at == 0u)
    {
        s_macro.before = s_macro.length;
        s_macro.button = button;
    }
    else if ((at >= STROKE_POINTS) && ((tool & TOOLS_TRACED) != 0u))
    {
        s_macro.records = 0;
        s_macro.points = 0u;
        (void)studio_refused(studio, STUDIO_SAY_MACRO_FULL, EMBED_NULL);
        return;
    }
    else if (at >= STROKE_POINTS)
    {
        // a tool of two points has only its first one and this one
        if ((tool & TOOLS_PARTED) != 0u)
        {
            points_recorded(studio);
            s_macro.point[0] = s_macro.point[(2u * STROKE_POINTS) - 2u];
            s_macro.point[1] = s_macro.point[(2u * STROKE_POINTS) - 1u];
        }
        at = 1u;
    }
    else if ((at > 1u) && ((tool & (TOOLS_PARTED | TOOLS_TRACED)) == 0u))
    {
        at = 1u;
    }
    s_macro.point[2u * at] = across;
    s_macro.point[(2u * at) + 1u] = down;
    s_macro.points = at + 1u;
}

void pixel_macro_stroke(Studio *studio)
{
    if (s_macro.records && (s_macro.points != 0u))
    {
        points_recorded(studio);
    }
    s_macro.points = 0u;
}

void pixel_macro_float(Studio *studio)
{
    const StudioFloat *const floating = &studio->floating;
    const PixelTurn *const turn = &floating->turn;
    if (!s_macro.records || (floating->active == 0u))
    {
        return;
    }
    // the pointer moves and turns the pixels by whole steps
    const int numbers[] = {(int)turn->x, (int)turn->y, (int)turn->width, (int)turn->height, (int)turn->angle};
    numbers_recorded(studio, (floating->copied != 0u) ? "transform-copy" : "transform", numbers, 5u);
}

void pixel_macro_dropped(Studio *studio)
{
    if (s_macro.points != 0u)
    {
        s_macro.length = s_macro.before;
        s_macro.points = 0u;
    }
    else if (s_macro.records && (studio->floating.pasted != 0u) && (studio->floating.copied == 0u))
    {
        // the paste is in the macro already, and a step back takes its pixels away
        pixel_macro_recorded(studio, &(PixelMacroLine){.type = INPUT_LINE_NONE, .text = "undo"});
    }
}

static int recorded(const PixelCommandCfg *args)
{
    if (s_macro.records)
    {
        pixel_work_ended(args->studio);
    }
    s_macro.records = !s_macro.records;
    s_macro.points = 0u;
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
    s_macro.tutorial = (PixelTutorial){0};
}

int pixel_macro_plays(void)
{
    return (s_macro.times > 0) && ((s_macro.tutorial.steps == 0u) || (s_macro.at < s_macro.end));
}

const PixelTutorial *pixel_macro_tutorial(void)
{
    return (s_macro.tutorial.steps != 0u) ? &s_macro.tutorial : EMBED_NULL;
}

unsigned long long pixel_macro_pace_ms(void)
{
    return ((s_macro.tutorial.steps != 0u) && !s_macro.hurried) ? TUTORIAL_LINE_MS : 0ULL;
}

// The step of the macro from the place `at` on: its comments, and then its commands up to the next comment. The answer
// is the place after its last command, or the end of the macro for a step of comments alone. `note` gets the comments
// as a paragraph and the commands as code, EMBED_NULL for the place alone
static unsigned long long step_read(unsigned long long at, VerbaLinea *note)
{
    unsigned long long end = 0ULL;
    unsigned long long next = at;
    while (next < s_macro.size)
    {
        const StatementLine line =
            statement_line((const char *)s_macro.play, (unsigned int)s_macro.size, (unsigned int)next);
        const int comment = (line.length != 0u) && (line.text[0] == ';');
        if (comment && (end != 0ULL))
        {
            break;
        }
        next = line.next;
        if (line.length == 0u)
        {
            continue;
        }
        // a line that does not fit stays out of the note, and it plays all the same
        if ((note != EMBED_NULL) && ((note->at + line.length + NOTE_ENDS) < EMBED_SIZEOF(s_macro.note)))
        {
            if (!comment && (end == 0ULL))
            {
                mmgr_line_put(note, "\n```\n");
            }
            // the semicolon and the blank after it are not a part of the text
            const unsigned int before = comment ? (((line.length > 1u) && (line.text[1] == ' ')) ? 2u : 1u) : 0u;
            (void)mmgr_line_put_n(note, line.text + before, line.length - before);
            mmgr_line_ch(note, '\n');
        }
        end = comment ? end : next;
    }
    return (end != 0ULL) ? end : s_macro.size;
}

// the next step of the tutorial with its note
static void step_begun(void)
{
    VerbaLinea note = mmgr_line_over(s_macro.note, EMBED_SIZEOF(s_macro.note));
    s_macro.end = step_read(s_macro.at, &note);
    s_macro.tutorial.note = s_macro.note;
    s_macro.tutorial.length = mmgr_line_finish(&note);
    s_macro.tutorial.step += 1u;
    s_macro.hurried = 0;
}

unsigned int pixel_macro_line(void)
{
    return s_macro.line;
}

int pixel_words_cut(Studio *studio, StatementLine line, VerbaLinea *put, const char **words, unsigned int *count)
{
    StatementWord word[REDDO2D_WORDS];
    if (statement_words_split(line.text, line.length, word, count) != REDDO2D_READ)
    {
        return studio_refused(studio, STUDIO_SAY_WORDS, EMBED_NULL);
    }
    for (unsigned int at = 0u; at < *count; at += 1u)
    {
        words[at] = put->out + put->at;
        (void)mmgr_line_put_n(put, word[at].text, word[at].length);
        mmgr_line_ch(put, '\0');
    }
    return mmgr_line_ok(put) || studio_refused(studio, STUDIO_SAY_MACRO_FULL, EMBED_NULL);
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
            // a file of Windows has a carriage return before each line feed, and it is no part of a key or a text
            read.length -= ((read.length != 0ULL) && (s_bytes[read.length - 1ULL] == 0x0d)) ? 1ULL : 0ULL;
            s_bytes[read.length] = 0;
            *line = (PixelMacroLine){.type = read.type, .text = s_bytes, .size = read.length};
            return 1;
        }
        VerbaLinea put = mmgr_line_over(s_bytes, EMBED_SIZEOF(s_bytes));
        unsigned int count = 0u;
        if (!pixel_words_cut(studio, whole, &put, s_words, &count))
        {
            pixel_macro_ended();
            return 0;
        }
        // a line of a semicolon is a comment, as in the texts of reddo2d
        if ((count == 0u) || (s_words[0][0] == ';'))
        {
            continue;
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
    // a tutorial that waits for its next step gives its place to another macro
    if (!pixel_macro_plays() && !s_macro.records)
    {
        pixel_macro_ended();
    }
    if ((args->what == PLAYS_STEPS) && (pixel_window()->system == EMBED_NULL))
    {
        return studio_refused(studio, STUDIO_SAY_WINDOW_NONE, args->name);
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
        if (!platform_file_size(name, &size))
        {
            return studio_refused(studio, STUDIO_SAY_MACRO_UNKNOWN, name);
        }
    }
    s_macro.play = (size <= MACRO_FILE_MOST) ? (unsigned char *)pixel_cell(size + 1ULL) : EMBED_NULL;
    if (s_macro.play == EMBED_NULL)
    {
        pixel_macro_ended();
        return studio_refused(studio, STUDIO_SAY_MEMORY, EMBED_NULL);
    }
    if (found)
    {
        pixel_copy(s_macro.play, text, size);
    }
    else
    {
        found = platform_file_read(name, s_macro.play, size, &size);
    }
    if (!found || (size == 0ULL))
    {
        pixel_macro_ended();
        return studio_refused(studio, (name != EMBED_NULL) ? STUDIO_SAY_MACRO_UNKNOWN : STUDIO_SAY_MACRO_NONE, name);
    }
    s_macro.size = size;
    s_macro.at = 0ULL;
    s_macro.line = 0u;
    s_macro.times = times;
    if (args->what == PLAYS_STEPS)
    {
        unsigned int steps = 0u;
        for (unsigned long long at = 0ULL; at < size; at = step_read(at, EMBED_NULL))
        {
            steps += 1u;
        }
        s_macro.times = 1;
        s_macro.tutorial.steps = steps;
        step_begun();
    }
    return 1;
}

// The next step of the tutorial, or its end after the last one. A step that still plays runs its other lines at once
static int stepped(const PixelCommandCfg *args)
{
    if (s_macro.tutorial.steps == 0u)
    {
        return studio_refused(args->studio, STUDIO_SAY_TUTORIAL_NONE, EMBED_NULL);
    }
    if (pixel_macro_plays() && (args->what == PLAYS_STEPS))
    {
        s_macro.hurried = 1;
    }
    else if ((args->what == PLAYS_STEPS) && (s_macro.tutorial.step < s_macro.tutorial.steps))
    {
        step_begun();
    }
    else
    {
        pixel_macro_ended();
    }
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
    {"macro-play", 0u, PASSES, played, PLAYS_WHOLE},
    {"tutorial", 1u, PASSES | PIXEL_COMMAND_KEEPS, played, PLAYS_STEPS},
    {"tutorial-next", 0u, PASSES | PIXEL_COMMAND_KEEPS, stepped, PLAYS_STEPS},
    {"tutorial-end", 0u, PASSES | PIXEL_COMMAND_KEEPS, stepped, PLAYS_NONE},
    {"macro-save", 1u, PASSES | PIXEL_COMMAND_KEEPS, filed, 0u},
    {"macro-retain", 1u, PASSES | PIXEL_COMMAND_KEEPS, retained, 0u},
    {"macro-keys", 1u, PASSES | PIXEL_COMMAND_KEEPS, keyed, 0u},
    {"macro-forget", 1u, PASSES | PIXEL_COMMAND_KEEPS, forgotten, 0u},
};

const PixelCommandTable g_pixel_macro_commands = PIXEL_COMMANDS(s_commands);
