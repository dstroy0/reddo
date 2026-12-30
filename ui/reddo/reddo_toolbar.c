// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// reddo_toolbar.c: the toolbar of reddo and the tools of its strip
#include "reddo_parts.h"

// The toolbar of reddo, a row under the titles of the bar. Play, Pause and Step stand at its middle, as in
// the Unity editor. The row is that of the reader's toolbar of tab, and the shape copies its drawing
// (ui/gui/src/reader_bar.c).
//
// Each button runs its command of the menus. Play and Pause are lit while they are on, and a button of no use now shows
// faded. A game plays its world, and a skeleton plays its animation. A pause of a skeleton keeps the way that the
// animation went, and the pause taken off goes on that way

int reddo_toolbar_pressed(const ReddoCfg *args)
{
    const unsigned int at = reddo_toolbar_hit(args->reddo, args->input);
    if ((at == TOOLBAR_BUTTONS) || (args->input->button != BUTTON_LEFT))
    {
        return at < TOOLBAR_BUTTONS;
    }
    if (!EMBED_CALL(reddo_toolbar_off, ReddoReadCfg, .reddo = args->reddo, .text = reddo_toolbar_entry(at)->command))
    {
        (void)EMBED_CALL(reddo_command_run, ReddoCfg, .reddo = args->reddo, .text = reddo_toolbar_entry(at)->command,
                         .asking = 1);
    }
    return 1;
}

void reddo_toolbar_moved(const ReddoCfg *args)
{
    Reddo *const reddo = args->reddo;
    const unsigned int at = (args->input != EMBED_NULL) ? reddo_toolbar_hit(reddo, args->input) : TOOLBAR_BUTTONS;
    const unsigned int left = reddo->toolbar_pointed;
    if (at == left)
    {
        return;
    }
    reddo->toolbar_pointed = at;
    if (left < TOOLBAR_BUTTONS)
    {
        reddo_box_hovered(reddo, reddo_toolbar_button(&reddo->frame, left));
    }
    if (at < TOOLBAR_BUTTONS)
    {
        reddo_box_hovered(reddo, reddo_toolbar_button(&reddo->frame, at));
    }
}

// The Play, the Pause or the Step of the animation of a skeleton. The foot shows in animate mode alone, and thus a play
// puts the editor in that mode
static void toolbar_skeleton_run(Reddo *reddo, unsigned int at)
{
    const unsigned long long now_ms = clock_milliseconds();
    // two commands can come between two frames, and thus the code reads the state of the editor here again
    EMBED_CALL(reddo_skeleton_editor.view, ReddoSkeletonEditorCfg, .key = EMBED_NULL, .shown_out = &reddo->shown);
    const int way = reddo->shown.playing;
    const int held = reddo->paused_way;
    if (at == TOOLBAR_PLAY)
    {
        reddo->paused_way = 0;
        if (held == 0)
        {
            EMBED_CALL(reddo_skeleton_editor.moded, ReddoSkeletonEditorCfg, .mode = REDDO_SKELETON_EDITOR_ANIMATE);
            // a play that goes backward ends as one that goes forward does
            (void)EMBED_CALL(reddo_skeleton_editor.played, ReddoSkeletonEditorCfg,
                             .control = (way < 0) ? REDDO_SKELETON_EDITOR_REVERSE : REDDO_SKELETON_EDITOR_PLAY,
                             .now_ms = now_ms);
        }
    }
    else if (at == TOOLBAR_STEP)
    {
        (void)EMBED_CALL(reddo_skeleton_editor.played, ReddoSkeletonEditorCfg, .control = REDDO_SKELETON_EDITOR_NEXT,
                         .now_ms = now_ms);
        reddo->paused_way = (way != 0) ? way : held;
    }
    else if ((way != 0) || (held != 0))
    {
        const int turned = (way != 0) ? way : held;
        (void)EMBED_CALL(reddo_skeleton_editor.played, ReddoSkeletonEditorCfg,
                         .control = (turned < 0) ? REDDO_SKELETON_EDITOR_REVERSE : REDDO_SKELETON_EDITOR_PLAY,
                         .now_ms = now_ms);
        reddo->paused_way = (way != 0) ? way : 0;
    }
}

int reddo_toolbar_run(const ReddoCfg *args)
{
    const unsigned int at = reddo_toolbar_place(args->text);
    if (at == TOOLBAR_BUTTONS)
    {
        return 0;
    }
    if (!args->reddo->game)
    {
        toolbar_skeleton_run(args->reddo, at);
    }
    else if (at == TOOLBAR_PLAY)
    {
        EMBED_CALL(reddo_game_play.played, ReddoGameEditorCfg, .key = EMBED_NULL);
        EMBED_CALL(gameview_play.turned, GameviewPlayCfg, .name = EMBED_NULL);
    }
    else if (at == TOOLBAR_PAUSE)
    {
        EMBED_CALL(reddo_game_play.paused, ReddoGameEditorCfg, .key = EMBED_NULL);
    }
    else
    {
        EMBED_CALL(reddo_game_play.stepped, ReddoGameEditorCfg, .key = EMBED_NULL);
    }
    return 1;
}

void reddo_toolbar_drawn(const ReddoCfg *args)
{
    Reddo *const reddo = args->reddo;
    const WindowFrame *const frame = &reddo->frame;
    const Palette *const palette = reddo->palette;
    // a play that another control starts ends the pause, and so does the setup mode
    reddo->paused_way =
        ((reddo->shown.playing != 0) || (reddo->shown.mode != REDDO_SKELETON_EDITOR_ANIMATE)) ? 0 : reddo->paused_way;
    const unsigned int radius =
        (unsigned int)EMBED_CALL(window_frame_pixels.scale, FramePixelsCfg, .pixels = 4, .scale = frame->scale);
    const unsigned int icon_side = (unsigned int)EMBED_CALL(window_frame_pixels.scale, FramePixelsCfg,
                                                            .pixels = REDDO_TOOLBAR_ICON, .scale = frame->scale);
    for (unsigned int at = 0u; at < TOOLBAR_BUTTONS; at += 1u)
    {
        const Rect button = reddo_toolbar_button(frame, at);
        const int off =
            EMBED_CALL(reddo_toolbar_off, ReddoReadCfg, .reddo = reddo, .text = reddo_toolbar_entry(at)->command);
        const int lit = reddo_toolbar_lit(reddo, at);
        const int pointed = !off && (reddo->toolbar_pointed == at);
        if (lit || pointed)
        {
            // no corner's bit rounds all four
            EMBED_CALL(raster_rect_color.round, RasterRectColorCfg, .raster = reddo->raster, .rect = button,
                       .radius = radius, .color = lit ? palette->signal : palette->top_menu_title_hover, .corners = 0u);
        }
        const RasterMask *const mask_bits =
            EMBED_CALL(window_icons.icon, IconsCfg, .name = reddo_toolbar_entry(at)->icon, .size = icon_side,
                       .stroke = ICON_STROKE * (float)icon_side / ICON_UNITS);
        if (mask_bits != EMBED_NULL)
        {
            const Color drawn = lit ? palette->well : (pointed ? palette->top_menu_bright : palette->top_menu_text);
            // the icon's side is far inside what an int represents
            EMBED_CALL(raster_xy_color.mask_bits, RasterXYColorCfg, .raster = reddo->raster, .mask_bits = mask_bits,
                       .x = button.x + ((button.width - (int)icon_side) / 2),
                       .y = button.y + ((button.height - (int)icon_side) / 2), .color = off ? palette->text_3 : drawn,
                       .clip = button);
        }
    }
}

// The tools of the strip of reddo (reddo.c draws the strip). Each tool runs its command of the
// menus, as a key or the door runs it. The strip holds the tools of the editor that takes the file.
//
// For a skeleton, Setup and Animate set the mode of the editor, and the tool of the mode is lit. Dopesheet and Graph
// set the view at the foot, and the tool of that view is lit. Play starts and stops the play, and its tool is lit while
// the animation plays. Preview and Weights open and close the two floating panes of the editor. Preferences, at the
// foot of the strip, opens and closes the window of Preferences. The tool of each is lit while it is open.
//
// For a game, one tool opens and closes the light batches of the frame, and one the 2D profiler. Preferences is at the
// foot of the strip there too. Each is lit while its own is open

void reddo_tool_used(const ReddoCfg *args)
{
    if (args->at == (args->reddo->game ? REDDO_GAME_TOOL_PREFERENCES : REDDO_TOOL_PREFERENCES))
    {
        reddo_preferences_toggled(args);
    }
    else if (!args->reddo->game)
    {
        reddo_tools_skeleton_used(args->at);
    }
    else if (args->at == REDDO_GAME_TOOL_BATCHING)
    {
        EMBED_CALL(reddo_game_editor.batched, ReddoGameEditorCfg, .key = EMBED_NULL);
    }
    else if (args->at == REDDO_GAME_TOOL_PROFILER)
    {
        EMBED_CALL(reddo_game_editor.profiled, ReddoGameEditorCfg, .key = EMBED_NULL);
    }
}

void reddo_tools_lit(const ReddoCfg *args)
{
    SideMenu *const strip = &args->reddo->chrome.side_menu;
    const ReddoToolsLit lit = reddo_tools_lit_of(args->reddo);
    strip->panes->collapsed = 0;
    strip->panes->displayed = lit.displayed;
    strip->panes->foot = lit.foot;
    strip->panes->right = lit.right;
    strip->window_lit = lit.window_lit;
}
