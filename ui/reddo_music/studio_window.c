// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// studio_window.c: the studio in the shared window (shell.h). The strip has a button for each layout, and a press
// changes the menus, the keys and the places of the parts at once. The layout stays in the settings for the next start.
//
// A song that goes on needs a frame for each pixel of its line, and at most one in FRAME_MS
#include "studio.h"

#include "../../includes/reddo/window/shell_float.h"
#include "program/command_line/commands.h"
#include "program/command_line/saved_setting.h"
#include "program/machine/reach.h"
#include "text/messages/messages.h"
#include "window/side_menu.h"

// the least time between two frames of a song that goes on, and the time between two looks at the sound
#define FRAME_MS 33ULL
#define MIXER_TALL 250
#define MIXER_LEAST 130
#define MIXER_MOST 900
// the steps of a quarter note in the sequencer, and the percent of a step that a note lasts
#define STEP_SIZE 4u
#define STEP_LENGTH 90u
// the first octave and the velocity of the keyboard
#define PIANO_OCTAVE 4
#define PIANO_VELOCITY 100u
// the strips and the parts of a screen that a notch of the wheel goes
#define WHEEL_STRIPS 2
#define WHEEL_PART 8

#define TOOLS 7u
static const Tool s_tools[TOOLS] = {
    {"music.cubase", "tool_slice", "music.layout.cubase", "layout-cubase", TOOL_TOP, 0, 0},
    {"music.nuendo", "stage", "music.layout.nuendo", "layout-nuendo", TOOL_TOP, 0, 0},
    {"music.reaper", "pipeline", "music.layout.reaper", "layout-reaper", TOOL_TOP, 0, 0},
    {"music.mixer", "slider", "music.part.mixer", "show-mixer", TOOL_FOOTER, 0, 0},
    {"music.sequencer", "grid", "music.part.sequencer", "show-sequencer", TOOL_FOOTER, 0, 0},
    {"music.keyboard", "runs", "music.part.keyboard", "show-keyboard", TOOL_FOOTER, 0, 0},
    {"music.transport", "play", "music.part.transport", "show-transport", TOOL_FOOTER, 0, 0},
};

static int tool_lit(unsigned int tool)
{
    return studio_command_lit(s_tools[tool].command);
}

static int item_off(const CommandLineItem *item)
{
    return studio_command_off(item->command);
}

static int item_checked(const CommandLineItem *item)
{
    return studio_command_lit(item->command);
}

static const char *title_read(void)
{
    static char s_title[PATH_MAX_LEN + LABEL_MAX_LEN];
    const Studio *const at = studio();
    VerbaLinea line = mmgr_line_over(s_title, EMBED_SIZEOF(s_title));
    if (at->path[0] != '\0')
    {
        mmgr_line_put(&line, at->path);
        mmgr_line_put(&line, " - ");
    }
    mmgr_line_put(&line, command_line_message("music.window.name"));
    (void)mmgr_line_finish(&line);
    return s_title;
}

// the layout `which` in place of the one on show
static int laid(Studio *at, unsigned int which)
{
    StudioLayout next;
    at->wanted = STUDIO_LAYOUTS;
    if (!studio_layout_read(which, &next))
    {
        return 0;
    }
    // a key of the computer that is down has another note in the next layout
    studio_keys_up(at, 1);
    at->layout = next;
    at->which = which;
    at->tall = next.tall;
    reddo_shell_remade(next.row);
    reddo_float_owed();
    return 1;
}

// the song and its view at the time `now_ms`, and the time of the next step, or 0
static unsigned long long song_stepped(ReddoShell *shell, unsigned long long now_ms)
{
    Studio *const at = studio();
    if (at->state[0] != '\0')
    {
        reach_held_answer(&(ReachCfg){.done = 1, .text = at->state});
        at->state[0] = '\0';
    }
    studio_picked();
    (void)studio_record_watched(at);
    if (at->wanted < STUDIO_LAYOUTS)
    {
        const unsigned int which = at->wanted;
        if (laid(at, which))
        {
            // a setting is on or not there, and thus each layout has its own one
            for (unsigned int each = 0u; each < STUDIO_LAYOUTS; each += 1u)
            {
                EMBED_CALL(saved_setting.save, SavedSettingCfg, .key = s_tools[each].name,
                           .value = (each == which) ? "true" : EMBED_NULL);
            }
        }
    }
    MusicSession *const session = &at->session;
    if (session->sounds == 0u)
    {
        return 0ULL;
    }
    const embed_u32 rolled = session->rolls;
    const embed_u32 answer = session_watched(session);
    if (answer != PROJECT_READ)
    {
        reddo_shell_said("music.render.no-output", EMBED_NULL, 1);
    }
    const Rect events = at->places.events;
    const embed_u64 place = session_place(session);
    const embed_u64 end = at->from + ((embed_u64)((events.width > 0) ? events.width : 1) * at->zoom);
    if (at->follows && (rolled != 0u) && (at->held == STUDIO_NONE) && ((place < at->from) || (place >= end)))
    {
        // a page on, with a small part of the page before the line
        const embed_u64 before = (end - at->from) / 16ULL;
        at->from = (place > before) ? (place - before) : 0ULL;
        shell->owed = 1;
    }
    // a window that has not shown a song yet has no zoom
    const embed_u64 zoom = (at->zoom != 0ULL) ? at->zoom : 1ULL;
    const int line = events.x + (int)((place - ((place > at->from) ? at->from : place)) / zoom);
    // the line and the time of the transport, which has tenths of a second
    const embed_u32 tenth = (embed_u32)(place * 10ULL / SYNTH_RATE);
    shell->owed = studio_steps_played(at) || (session->rolls != rolled) ||
                  ((rolled != 0u) && ((line != at->cursor) || (tenth != at->tenths))) || shell->owed;
    at->tenths = tenth;
    return (session->sounds != 0u) ? (now_ms + FRAME_MS) : 0ULL;
}

static unsigned long long stepped(ReddoShell *shell, unsigned long long now_ms)
{
    const unsigned long long next = studio_macro_stepped(studio(), now_ms);
    const unsigned long long song = song_stepped(shell, now_ms);
    return ((next == 0ULL) || ((song != 0ULL) && (song < next))) ? song : next;
}

// ---- the inputs ----

// the value of the drag at the place of the pointer
static void held_moved(Studio *at, const Input *input)
{
    MusicSession *const session = &at->session;
    const Rect ruler = at->places.ruler;
    const int scale = reddo_shell()->frame.scale;
    switch (at->held)
    {
    case SPOT_FADER:
        session_turned(session, PLAY_TURN_LEVEL, at->held_at,
                       studio_level(studio_fader_read(at, at->held_rect, input->y + at->held_from)));
        studio_level_noted(at, at->held_at);
        break;
    case SPOT_PAN: {
        const int half = (at->held_rect.width > 1) ? (at->held_rect.width / 2) : 1;
        const int pan = ((input->x - at->held_rect.x - half) * MIX_PAN_RIGHT) / half;
        session_turned(session, PLAY_TURN_PAN, at->held_at,
                       (pan > MIX_PAN_RIGHT) ? MIX_PAN_RIGHT : ((pan < -MIX_PAN_RIGHT) ? -MIX_PAN_RIGHT : pan));
        studio_pan_noted(at, at->held_at);
        break;
    }
    case SPOT_RULER:
    case SPOT_EVENTS: {
        const int away = (input->x > ruler.x) ? (input->x - ruler.x) : 0;
        at->held_place = at->from + ((embed_u64)away * at->zoom);
        // a song that plays jumps at the release alone, as each jump opens the output again
        (void)((session->rolls == 0u) && (session_located(session, at->held_place) == PROJECT_READ));
        break;
    }
    case SPOT_SPLIT: {
        const int tall = at->held_from + (((at->held_y - input->y) * SCALE_ONE) / ((scale > 0) ? scale : SCALE_ONE));
        at->mixer_tall = (tall < MIXER_LEAST) ? MIXER_LEAST : ((tall > MIXER_MOST) ? MIXER_MOST : tall);
        break;
    }
    case SPOT_STEPS:
        studio_steps_moved(at, input);
        break;
    default:
        break;
    }
    reddo_shell()->owed = 1;
}

// the click that sets a control back to its start: a second click, or Ctrl with a click as in Cubase
static int resets(const ReddoShell *shell, const Input *input)
{
    return (shell->clicks > 1u) || ((input->mods & MOD_CONTROL) != 0u);
}

static void track_pressed(Studio *at, embed_u32 channel)
{
    at->channel = channel;
    studio_keys_given(at);
    studio_noted(at, "select-track", &(embed_i64){channel}, 1u);
}

static void pressed(ReddoShell *shell, Studio *at, const Input *input)
{
    const StudioSpot *const found = studio_spot_at(&at->spots, input->x, input->y);
    if ((found == EMBED_NULL) || (input->button != BUTTON_LEFT))
    {
        return;
    }
    const StudioSpot spot = *found;
    MusicSession *const session = &at->session;
    at->held = STUDIO_NONE;
    at->held_at = spot.at;
    at->held_rect = spot.rect;
    at->held_x = input->x;
    at->held_y = input->y;
    at->held_from = 0;
    switch (spot.kind)
    {
    case SPOT_COMMAND:
        (void)studio_command_ran(spot.command, EMBED_NULL, 0u, 1);
        return;
    case SPOT_TRACK:
        track_pressed(at, spot.at);
        return;
    case SPOT_MUTE:
    case SPOT_SOLO: {
        const int mute = spot.kind == SPOT_MUTE;
        const embed_u32 on = mute ? session->channel[spot.at].muted : session->channel[spot.at].soloed;
        session_turned(session, mute ? PLAY_TURN_MUTE : PLAY_TURN_SOLO, spot.at, (on != 0u) ? 0 : 1);
        studio_switch_noted(at, mute ? "mute" : "solo", spot.at, on == 0u);
        return;
    }
    case SPOT_FADER:
    case SPOT_PAN:
        if (resets(shell, input))
        {
            session_turned(session, (spot.kind == SPOT_FADER) ? PLAY_TURN_LEVEL : PLAY_TURN_PAN, spot.at, 0);
            if (spot.kind == SPOT_FADER)
            {
                studio_level_noted(at, spot.at);
            }
            else
            {
                studio_pan_noted(at, spot.at);
            }
            return;
        }
        break;
    case SPOT_EVENTS: {
        const int row = ((input->y - at->places.events.y) + at->down) / reddo_shell_paged(at->tall);
        if ((row >= 0) && ((unsigned int)row < at->tracks))
        {
            track_pressed(at, at->track[row].channel);
        }
        break;
    }
    case SPOT_RULER:
        // Ctrl and Alt with a click are the left and the right locator, as in Cubase
        if ((input->mods & (MOD_CONTROL | MOD_ALT)) != 0u)
        {
            const int ends = (input->mods & MOD_CONTROL) == 0u;
            const embed_u64 place = at->from + ((embed_u64)(input->x - spot.rect.x) * at->zoom);
            at->locator[ends ? STUDIO_RIGHT : STUDIO_LEFT] = place;
            studio_noted(at, ends ? "right-locator-frame" : "left-locator-frame", &(embed_i64){(embed_i64)place}, 1u);
            (void)studio_cycled(at);
            shell->owed = 1;
            return;
        }
        break;
    case SPOT_SPLIT:
        at->held_from = at->mixer_tall;
        break;
    case SPOT_STEPS:
        studio_steps_pressed(at, input);
        break;
    default:
        break;
    }
    at->held = spot.kind;
    shell->holds = 1;
    held_moved(at, input);
}

static void released(ReddoShell *shell, Studio *at)
{
    if ((at->held == SPOT_RULER) || (at->held == SPOT_EVENTS))
    {
        (void)((at->session.rolls != 0u) && session_located(&at->session, at->held_place));
        studio_place_noted(at);
    }
    if (at->held == SPOT_STEPS)
    {
        studio_steps_released(at);
    }
    at->held = STUDIO_NONE;
    shell->holds = 0;
    shell->owed = 1;
}

// The wheel over the mixer goes through its strips. Over the tracks it does what the layout says. It zooms in time in
// REAPER, and it scrolls the tracks in Cubase. With Ctrl it does the other of the two
static void wheeled(Studio *at, const Input *input)
{
    const Rect events = at->places.events;
    if (reddo_shell_holds(at->places.mixer, input->x, input->y))
    {
        if (at->steps.shown)
        {
            studio_steps_wheeled(at, input);
            return;
        }
        const int strips = (int)at->strips + (input->rows * WHEEL_STRIPS);
        at->strips = (strips > 0) ? (unsigned int)strips : 0u;
        return;
    }
    const int control = (input->mods & MOD_CONTROL) != 0u;
    const int shift = (input->mods & MOD_SHIFT) != 0u;
    const int alt = (input->mods & MOD_ALT) != 0u;
    const int zooms = (at->layout.zooms != 0) ? (!control && !alt) : (control && !shift);
    const int talls = (at->layout.zooms != 0) ? (control && !alt) : (control && shift);
    const int across = (at->layout.zooms != 0) ? (alt && !control) : (shift && !control);
    const int notches = (input->rows < 0) ? -1 : 1;
    if (zooms)
    {
        const int x = (input->x > events.x) ? (input->x - events.x) : 0;
        studio_zoomed(at, (notches < 0) ? ((at->zoom * 4ULL) / 5ULL) : (((at->zoom * 5ULL) + 3ULL) / 4ULL), x);
        return;
    }
    if (talls)
    {
        (void)studio_command_ran((notches < 0) ? "zoom-in-tracks" : "zoom-out-tracks", EMBED_NULL, 0u, 0);
        return;
    }
    if (across)
    {
        const embed_u64 step = ((embed_u64)((events.width > 0) ? events.width : 1) * at->zoom) / WHEEL_PART;
        at->from = (notches > 0) ? (at->from + step) : ((at->from > step) ? (at->from - step) : 0ULL);
        return;
    }
    at->down += notches * reddo_shell_paged(at->tall);
}

static unsigned int shape_read(const Studio *at, const Input *input)
{
    const StudioSpot *const spot = studio_spot_at(&at->spots, input->x, input->y);
    if (spot == EMBED_NULL)
    {
        return POINTER_ARROW;
    }
    return (spot->kind == SPOT_SPLIT) ? POINTER_RESIZE_NS
                                      : ((spot->kind == SPOT_COMMAND) ? POINTER_HAND : POINTER_ARROW);
}

static void input_given(ReddoShell *shell, const Input *input)
{
    Studio *const at = studio();
    switch (input->type)
    {
    case INPUT_MOVED:
        if (shell->holds)
        {
            held_moved(at, input);
        }
        shell->shape = shape_read(at, input);
        break;
    case INPUT_DOWN:
        pressed(shell, at, input);
        break;
    case INPUT_UP:
        released(shell, at);
        break;
    case INPUT_WHEEL:
        if (at->session.read != 0u)
        {
            wheeled(at, input);
            shell->owed = 1;
        }
        break;
    case INPUT_KEY_PRESSED:
    case INPUT_KEY_RELEASED: {
        const int down = input->type == INPUT_KEY_PRESSED;
        const embed_u32 key = at->piano.shown ? studio_piano_key(at, input->name) : STUDIO_NONE;
        if ((key != STUDIO_NONE) && !(down && (input->repeat != 0)) && ((input->mods & (MOD_CONTROL | MOD_ALT)) == 0u))
        {
            studio_struck(at, key, down);
        }
        break;
    }
    case INPUT_BLUR:
        // A window with no focus gets no release of a key. The keyboard takes the focus at a press, and that key stays
        studio_keys_up(at, 0);
        break;
    default:
        break;
    }
}

// A key that plays a note runs no command. In the layout of Cubase the keyboard keeps each letter and each digit
static int key_kept(ReddoShell *shell, const Input *input)
{
    (void)shell;
    const Studio *const at = studio();
    if (!at->piano.shown)
    {
        return 0;
    }
    const int letter = EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = input->name, .cap = STUDIO_NAME) == 1ULL;
    return (studio_piano_key(at, input->name) != STUDIO_NONE) || ((at->layout.blocks != 0) && letter);
}

static const ReddoShellHooks s_hooks = {
    .name = "music.window.name",
    .tools = s_tools,
    .tools_count = TOOLS,
    .command = studio_command_ran,
    .disabled = item_off,
    .checked = item_checked,
    .lit = tool_lit,
    .title = title_read,
    .drawn = studio_drawn,
    .stepped = stepped,
    .input = input_given,
    .before = key_kept,
    .leaves = studio_leaves,
};

// the layout of the settings, or the first one
static unsigned int layout_saved(void)
{
    unsigned int which = 0u;
    while ((which < STUDIO_LAYOUTS) && !EMBED_CALL(saved_setting.on, SavedSettingCfg, .key = s_tools[which].name))
    {
        which += 1u;
    }
    return (which < STUDIO_LAYOUTS) ? which : STUDIO_CUBASE;
}

int studio_window_ran(void)
{
    Studio *const at = studio();
    at->mixer_shown = 1;
    at->mixer_tall = MIXER_TALL;
    at->transport_shown = 1;
    at->follows = 1;
    at->zoom = (at->zoom != 0ULL) ? at->zoom : SYNTH_RATE / 100ULL;
    at->held = STUDIO_NONE;
    at->steps = (StudioSteps){.struck = STUDIO_NONE, .size = STEP_SIZE, .length = STEP_LENGTH, .fits = 1};
    at->piano = (StudioPiano){.octave = PIANO_OCTAVE, .velocity = PIANO_VELOCITY, .pointed = STUDIO_NONE};
    if (at->session.time.tempos == 0u)
    {
        at->session.time.tempos = tempos_read(EMBED_NULL, at->session.time.tempo);
        at->session.time.meters = meters_read(EMBED_NULL, at->session.time.meter);
    }
    session_clicked(&at->session, EMBED_CALL(saved_setting.on, SavedSettingCfg, .key = STUDIO_CLICKS_KEY) ? 1u : 0u);
    at->counts = EMBED_CALL(saved_setting.on, SavedSettingCfg, .key = STUDIO_COUNTS_KEY) != 0;
    studio_shadows_begun(at);
    if (at->session.read != 0u)
    {
        // a project of the command line opened before the shadows
        studio_session_noted(at, 0);
    }
    const int ran = laid(at, layout_saved()) && reddo_shell_ran(&s_hooks);
    session_ended(&at->session);
    studio_tracks_ended(at);
    studio_steps_ended(at);
    studio_history_ended(at);
    studio_session_ended();
    key_log_ended(&at->session.log);
    return ran;
}
