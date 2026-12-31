// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// pixel_command.c: the one run of the commands of the pixel studio, the read of their words, and the texts of what the
// session says
#include "pixel_command.h"

#include "../../includes/reddo/reddo2d/statement.h"
#include "cellularum_laboro/cellularum_laboro.h"
#include "pixel_macro.h"
#include "text/messages/messages.h"
#include "window/pointer_words.h"

static const PixelCommandTable *const s_tables[] = {
    &g_pixel_file_commands,   &g_pixel_edit_commands,   &g_pixel_layer_commands, &g_pixel_frame_commands,
    &g_pixel_select_commands, &g_pixel_color_commands,  &g_pixel_tool_commands,  &g_pixel_view_commands,
    &g_pixel_macro_commands,  &g_pixel_window_commands, &g_pixel_brush_commands,
};

const PixelCommand *pixel_command_at(unsigned int place)
{
    unsigned int rest = place;
    for (unsigned int at = 0u; at < (EMBED_SIZEOF(s_tables) / EMBED_SIZEOF(s_tables[0])); at += 1u)
    {
        if (rest < s_tables[at]->count)
        {
            return &s_tables[at]->command[rest];
        }
        rest -= s_tables[at]->count;
    }
    return EMBED_NULL;
}

unsigned int pixel_command_place(const char *name)
{
    unsigned int place = 0u;
    for (const PixelCommand *command = pixel_command_at(0u); command != EMBED_NULL; command = pixel_command_at(place))
    {
        if (EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = command->name, .other = name, .cap = LABEL_MAX_LEN))
        {
            break;
        }
        place += 1u;
    }
    return place;
}

void pixel_work_ended(Studio *studio)
{
    if (studio->stroke.active != 0u)
    {
        studio_stroke_ended(studio);
        pixel_macro_stroke(studio);
    }
    pixel_macro_float(studio);
    studio_float_landed(studio);
}

void pixel_work_dropped(Studio *studio)
{
    pixel_macro_dropped(studio);
    studio_stroke_dropped(studio);
    studio_float_dropped(studio);
}

int pixel_command_disabled(const Studio *studio, const char *name)
{
    const PixelCommand *const command = pixel_command_at(pixel_command_place(name));
    if (command == EMBED_NULL)
    {
        return 1;
    }
    const PixelSprite *const sprite = (studio_doc(studio) != EMBED_NULL) ? studio_sprite(studio) : EMBED_NULL;
    if (sprite == EMBED_NULL)
    {
        return (command->flags & PIXEL_COMMAND_FREE) == 0u;
    }
    const int selected =
        (studio->floating.active != 0u) || ((sprite->mask != EMBED_NULL) && studio_tool_selects(studio->tool));
    return ((command->flags & PIXEL_COMMAND_SELECTED) != 0u) && !selected;
}

int pixel_command_run(const PixelCommandCfg *args)
{
    Studio *const studio = args->studio;
    PixelCommandCfg run = *args;
    run.place = pixel_command_place(args->name);
    const PixelCommand *const command = pixel_command_at(run.place);
    if (command == EMBED_NULL)
    {
        return REACH_NONE;
    }
    run.what = command->what;
    studio->failed = 0u;
    studio->said = STUDIO_NONE;
    if (((command->flags & PIXEL_COMMAND_FREE) == 0u) && (studio_doc(studio) == EMBED_NULL))
    {
        return studio_refused(studio, STUDIO_SAY_SPRITE_NONE, EMBED_NULL);
    }
    if (args->count < command->least)
    {
        return studio_refused(studio, STUDIO_SAY_WORDS, args->name);
    }
    if ((command->flags & PIXEL_COMMAND_KEEPS) == 0u)
    {
        pixel_work_ended(studio);
    }
    const StudioDoc *const doc = studio_doc(studio);
    const unsigned int state = (doc != EMBED_NULL) ? doc->at : 0u;
    const int done = command->run(&run) && (studio->failed == 0u);
    if (!done && (studio->failed == 0u))
    {
        // the command named no word of its own as the wrong one, and thus the words as a whole do not fit
        (void)studio_refused(studio, STUDIO_SAY_WORDS, args->name);
    }
    // a refusal leaves no state behind that its command began
    if (!done && (doc != EMBED_NULL) && (studio_doc(studio) == doc) && (doc->at > state))
    {
        studio_dropped(studio, state + 1u);
    }
    studio_settled(studio);
    if (done && ((command->flags & PIXEL_COMMAND_PASSES) == 0u))
    {
        pixel_macro_recorded(studio, &(PixelMacroLine){.text = args->name, .words = args->words, .count = args->count});
    }
    return done ? 1 : 0;
}

// ---- the words ----

int pixel_word_number(const PixelCommandCfg *args, unsigned int at, int fallback)
{
    if (at >= args->count)
    {
        return fallback;
    }
    int number = 0;
    const int below = args->words[at][0] == '-';
    if (!pointer_words_number(args->words[at] + below, &number))
    {
        (void)studio_refused(args->studio, STUDIO_SAY_NUMBER, args->words[at]);
        return fallback;
    }
    return below ? -number : number;
}

Color pixel_word_color_read(const PixelCommandCfg *args, unsigned int at, Color fallback)
{
    if (at >= args->count)
    {
        return fallback;
    }
    // a word is shorter than the bound of the read
    const StatementWord word = {
        args->words[at],
        (unsigned int)EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = args->words[at], .cap = LABEL_MAX_LEN)};
    double value = 0.0;
    const unsigned int digits = (word.length == 8u) ? 8u : 6u;
    if (statement_color(word, digits, &value) != REDDO2D_READ)
    {
        (void)studio_refused(args->studio, STUDIO_SAY_COLOR, args->words[at]);
        return fallback;
    }
    // a color of 8 digits fits 32 bits, with its alpha last
    const embed_u32 read = (embed_u32)value;
    return (digits == 8u) ? ((read >> 8u) | (read << 24u)) : (0xff000000u | read);
}

int pixel_words_good(const PixelCommandCfg *args)
{
    return args->studio->failed == 0u;
}

PixelSprite *pixel_command_edit(const PixelCommandCfg *args)
{
    return studio_edit(args->studio, STUDIO_EDIT_RUN + args->place);
}

// ---- the texts ----

// the messages of what the session says, in the order of STUDIO_SAY_*
static const char *const s_says[STUDIO_SAYS] = {
    "studio.say.memory",
    "studio.say.docs-full",
    "studio.say.undo-none",
    "studio.say.redo-none",
    "studio.say.undo",
    "studio.say.redo",
    "studio.say.layer-none",
    "studio.say.layer-group",
    "studio.say.layer-hidden",
    "studio.say.layer-locked",
    "studio.say.layer-empty",
    "studio.say.cel-empty",
    "studio.say.copy-none",
    "studio.say.clipboard-empty",
    "studio.say.sprite-none",
    "studio.say.words",
    "studio.say.number",
    "studio.say.file-unread",
    "studio.say.file-unwritten",
    "studio.say.path-none",
    "studio.say.selection-none",
    "studio.say.layer-unknown",
    "studio.say.layer-type",
    "studio.say.frame-last",
    "studio.say.tag-unknown",
    "studio.say.slice-unknown",
    "studio.say.palette-unknown",
    "studio.say.color",
    "studio.say.saved",
    "studio.say.command-none",
    "studio.say.key-none",
    "macro.recording",
    "macro.recorded",
    "macro.full",
    "macro.none",
    "macro.no-macro-named",
    "macro.busy",
    "studio.say.window-none",
    "studio.say.unsaved",
    "studio.say.brush-none",
    "studio.say.font-unread",
    "studio.say.text-empty",
    "studio.say.loop-set",
    "studio.say.cels-unfit",
    "studio.say.brush-saved",
    "studio.say.brush-empty",
    "studio.say.clear-none",
    "studio.say.tutorial-none",
};

static const char *const s_edits[STUDIO_EDIT_TOOL] = {
    "studio.edit.open",
    "studio.edit.paste",
    "studio.edit.transformation",
    "studio.edit.deselect",
    "studio.edit.selection-change",
    "studio.edit.move-cel",
    "studio.edit.slice-movement",
    "studio.edit.new-slice",
};

void pixel_edit_name_put(char *to, unsigned int room, unsigned int label)
{
    VerbaLinea line = mmgr_line_over(to, room);
    // a tool has a command of its own, whose label is its name
    const PixelCommand *const command = (label < STUDIO_EDIT_RUN)
                                            ? pixel_command_at(pixel_tool_place(label - STUDIO_EDIT_TOOL))
                                            : pixel_command_at(label - STUDIO_EDIT_RUN);
    CommandLineItem item;
    if (label < STUDIO_EDIT_TOOL)
    {
        mmgr_line_put(&line, command_line_message(s_edits[label]));
    }
    else if ((command != EMBED_NULL) && menus_named(&(MenusCfg){.name = command->name, .item = &item}))
    {
        mmgr_line_put(&line, item.label);
    }
    (void)mmgr_line_finish(&line);
}

int pixel_said_put(const Studio *studio, VerbaLinea *out)
{
    if (studio->said >= STUDIO_SAYS)
    {
        return 0;
    }
    const int walked = (studio->said == STUDIO_SAY_UNDO) || (studio->said == STUDIO_SAY_REDO);
    char edit[LABEL_MAX_LEN] = "";
    if (walked)
    {
        pixel_edit_name_put(edit, EMBED_SIZEOF(edit), studio->said_edit);
    }
    command_line_message_put(&(MessageCfg){.id = s_says[studio->said],
                                           .out = out,
                                           .names = (const char *const[]){"edit", "name"},
                                           .values = (const char *const[]){edit, studio->said_name},
                                           .count = 2u});
    return 1;
}
