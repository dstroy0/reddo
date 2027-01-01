// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// studio_layout.c: the read of a layout (studio.h). The build bundles each file of layouts/. The reader of the catalog
// takes its menus, and this file takes the places of the parts
#include "studio.h"

#include "formats/cfg_json/cfg_json.h"
#include "platform/platform_pool.h"
#include "program/bundle/bundled_file.h"

const BundledFile *bundled_music_layouts(void);
unsigned int bundled_music_layouts_count(void);

// the files of the layouts, and the messages with their names
static const char *const s_files[STUDIO_LAYOUTS] = {"cubase", "nuendo", "reaper"};
static const char *const s_names[STUDIO_LAYOUTS] = {"music.layout.cubase", "music.layout.nuendo",
                                                    "music.layout.reaper"};

const char *studio_layout_name(unsigned int which)
{
    return s_names[which];
}

// a read of the members of the object `object` of a layout
typedef struct
{
    const char *text;
    const CfgJsonToken *tokens;
    unsigned int object;
} LayoutRead;

// the whole number of the member `name`, where the layout has it
static void number_read(const LayoutRead *read, const char *name, int *value)
{
    const unsigned int at = cfg_json_member(read->text, read->tokens, read->object, name);
    unsigned long long number = 0ULL;
    if ((at != 0u) && cfg_json_unsigned(read->text, &read->tokens[at], &number) && (number < 10000ULL))
    {
        *value = (int)number;
    }
}

// the string of the member `name` into `out` of STUDIO_NAME bytes
static void name_read(const LayoutRead *read, const char *name, char *out)
{
    const unsigned int at = cfg_json_member(read->text, read->tokens, read->object, name);
    out[0] = '\0';
    if (at != 0u)
    {
        (void)cfg_json_string(read->text, &read->tokens[at], out, STUDIO_NAME);
    }
}

// the buttons of the array `name` into `out`, and their count
static unsigned int buttons_read(const LayoutRead *read, const char *name, StudioButton *out)
{
    const unsigned int list = cfg_json_member(read->text, read->tokens, read->object, name);
    unsigned int count = 0u;
    unsigned int at = list + 1u;
    while ((list != 0u) && (count < read->tokens[list].count) && (count < STUDIO_BUTTONS))
    {
        const LayoutRead button = {read->text, read->tokens, at};
        name_read(&button, "command", out[count].command);
        name_read(&button, "icon", out[count].icon);
        at = read->tokens[at].next;
        count += 1u;
    }
    return count;
}

static void places_read(const LayoutRead *read, StudioLayout *out)
{
    *out = (StudioLayout){.tall = 48, .wide = 260, .most = 600};
    number_read(read, "row", &out->row);
    number_read(read, "foot", &out->foot);
    number_read(read, "master", &out->master);
    number_read(read, "zooms", &out->zooms);
    number_read(read, "tall", &out->tall);
    number_read(read, "wide", &out->wide);
    number_read(read, "most", &out->most);
    number_read(read, "blocks", &out->blocks);
    number_read(read, "octave", &out->octave);
    out->tools = buttons_read(read, "toolbar", out->tool);
    out->transports = buttons_read(read, "transport", out->transport);
    const unsigned int list = cfg_json_member(read->text, read->tokens, read->object, "plays");
    unsigned int at = list + 1u;
    while ((list != 0u) && (out->play_keys < read->tokens[list].count) && (out->play_keys < STUDIO_PLAYS))
    {
        (void)cfg_json_string(read->text, &read->tokens[at], out->plays[out->play_keys], STUDIO_NAME);
        at = read->tokens[at].next;
        out->play_keys += 1u;
    }
}

int studio_layout_read(unsigned int which, StudioLayout *layout_out)
{
    const BundledFile *const files = bundled_music_layouts();
    const unsigned int count = bundled_music_layouts_count();
    unsigned int file = 0u;
    while ((file < count) && !EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = files[file].name, .other = s_files[which],
                                         .cap = STUDIO_NAME))
    {
        file += 1u;
    }
    if (file == count)
    {
        reddo_shell_said("music.layout.unread", s_files[which], 1);
        return 0;
    }
    const char *const text = (const char *)files[file].text;
    const embed_word size = (embed_word)files[file].size;
    const unsigned int bound = cfg_json_tokens_counted(text, size);
    CfgJsonToken *const tokens = (CfgJsonToken *)g_platform_guard->temporary_buf_alloc(
        ((embed_word)bound + 1u) * EMBED_SIZEOF(CfgJsonToken), g_game_owner);
    CfgJsonParse parsed;
    const int whole = (tokens != EMBED_NULL) && (cfg_json_parse_metadata(text, size, tokens, bound + 1u, &parsed) != 0);
    if (whole)
    {
        const LayoutRead read = {text, tokens, 0u};
        places_read(&read, layout_out);
    }
    if (tokens != EMBED_NULL)
    {
        g_platform_guard->buf_release(tokens, g_game_owner);
    }
    char reason[ERR_MSG_MAX_LEN];
    VerbaLinea why = mmgr_line_over(reason, EMBED_SIZEOF(reason));
    const int listed =
        whole && command_line_commands_read(&(CommandsCfg){.err_msg = &why, .text = text, .size = files[file].size});
    (void)mmgr_line_finish(&why);
    if (!listed)
    {
        reddo_shell_said("music.layout.unread", reason, 1);
    }
    return listed;
}
