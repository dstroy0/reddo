// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// viewpanels.h: the panels of the views of reddo, in the layout that the Unity editor starts with. The Hierarchy stands
// at the left and the Scene in the middle. The foot stands under both. The Inspector stands at the right, as tall as
// the view.
//
// The foot holds the Project and the Console, and the Animation panel for a skeleton in animate mode, each with its
// tab. The middle holds the Scene, and the Game beside it for a game. One panel of the foot and one of the middle is on
// show. Each other panel has a tab with its name at its head. A drag of the space between two panels sizes the panel
// that the space belongs to. The sizes stay until the program ends, and the program can read and set them
// (viewpanels.c)
#ifndef REDDO_VIEWPANELS_H
#define REDDO_VIEWPANELS_H
#include "window/work.h"

// The panels, and the bit of each in a set of panels
#define REDDO_PANEL_HIERARCHY 0u
#define REDDO_PANEL_INSPECTOR 1u
#define REDDO_PANEL_FOOT 2u
#define REDDO_PANEL_SCENE 3u
#define REDDO_PANELS 4u
#define REDDO_PANEL_BIT(panel_) (1u << (panel_))
// The panels that a drag sizes come first: the width of the Hierarchy and of the Inspector, and the height of the
// foot
#define REDDO_PANEL_SIZED 3u

// The panels that the foot can hold, in the order of their tabs, and the bit of each in a set of panels. The foot shows
// where the set has one of them
#define REDDO_FOOT_PROJECT 0u
#define REDDO_FOOT_CONSOLE 1u
#define REDDO_FOOT_ANIMATION 2u
#define REDDO_FOOTS 3u
#define REDDO_FOOT_BIT(foot_) (1u << (REDDO_PANELS + (foot_)))

// The panels that the middle can hold, in the order of their tabs, and the bit of each in a set of panels. Each set has
// the Scene
#define REDDO_MIDDLE_SCENE 0u
#define REDDO_MIDDLE_GAME 1u
#define REDDO_MIDDLES 2u
#define REDDO_MIDDLE_BIT(middle_) (1u << (REDDO_PANELS + REDDO_FOOTS + (middle_)))

// The sizes in unscaled pixels: the height of the row of a tab, the padding of its name, and the space between two
// panels. Then how far past that space a drag reaches, and the least side of a panel and of the Scene. Then the sizes
// that the panels start with
#define REDDO_PANEL_TAB 24
#define REDDO_PANEL_PAD 10
#define REDDO_PANEL_SPACE 4
#define REDDO_PANEL_REACH 2
#define REDDO_PANEL_LEAST 120
#define REDDO_PANEL_SCENE_LEAST 160
#define REDDO_PANEL_HIERARCHY_WIDTH 240
#define REDDO_PANEL_INSPECTOR_WIDTH 304
#define REDDO_PANEL_FOOT_HEIGHT 224
#define REDDO_PANEL_TEXT_SIZE 12u

// What a hit of a view answers on a space, with the panel that it sizes added. It is past each other number of a view
#define REDDO_PANEL_SPACES 0x7F000000u

// The panels laid out: the row at the head of each, its tab, and the room under that row. Then the space that sizes
// each panel. All of them are empty for a panel that does not show. Then come the tabs of the foot, and the panel that
// is on show there, REDDO_FOOTS for none. Last come the tabs of the middle, and the panel that is on show there
typedef struct
{
    Rect head[REDDO_PANELS];
    Rect tab[REDDO_PANELS];
    Rect body[REDDO_PANELS];
    Rect space[REDDO_PANEL_SIZED];
    Rect foot[REDDO_FOOTS];
    unsigned int foot_on;
    Rect middle[REDDO_MIDDLES];
    unsigned int middle_on;
} ReddoViewPanels;

typedef struct ReddoViewPanelsCfg ReddoViewPanelsCfg;

// the panels of the set `shows` laid out in the rectangle of the work into `laid_out`. The Scene always shows
void reddo_view_panels_laid(const ReddoViewPanelsCfg *args);
// the ground, the row, the tab and the name of each panel of `laid` drawn
void reddo_view_panels_draw(const ReddoViewPanelsCfg *args);
// whether the place of the work is on the space that sizes a panel, with that panel into `at_out`
int reddo_view_panels_hit(const ReddoViewPanelsCfg *args);
// a drag of the size of the panel `at` begun, from the place of the work
void reddo_view_panels_held(const ReddoViewPanelsCfg *args);
// The panel of the drag sized to the place of the work, inside its bounds. 1, or 0 where no drag runs
int reddo_view_panels_moved(const ReddoViewPanelsCfg *args);
// the drag ended. 1 where a drag ran, or 0
int reddo_view_panels_released(const ReddoViewPanelsCfg *args);
// The shape of the pointer at the place `x`, `y`, for the panels of the last draw. It is POINTER_RESIZE_EW or
// POINTER_RESIZE_NS on a space and through a drag. It is POINTER_ARROW elsewhere
unsigned int reddo_view_panels_pointed(const ReddoViewPanelsCfg *args);
// The size of the panel `at` in unscaled pixels, and that size set. A set takes no size under the least side
int reddo_view_panels_size(const ReddoViewPanelsCfg *args);
void reddo_view_panels_size_set(const ReddoViewPanelsCfg *args);
// The panel `at` of the foot put on show. While a set of panels does not have it, the foot shows the first that it has
void reddo_view_panels_footed(const ReddoViewPanelsCfg *args);
// The panel `at` of the middle put on show. While a set of panels does not have it, the Scene is on show
void reddo_view_panels_middled(const ReddoViewPanelsCfg *args);
// the panel of the middle that was last put on show, REDDO_MIDDLE_SCENE at the start
unsigned int reddo_view_panels_middle(const ReddoViewPanelsCfg *args);

struct ReddoViewPanelsCfg
{
    const WorkCfg *work;
    unsigned int shows;
    ReddoViewPanels *laid_out;
    const ReddoViewPanels *laid;
    unsigned int at;
    unsigned int *at_out;
    int size;
    int x;
    int y;
};

typedef struct
{
    void (*laid)(const ReddoViewPanelsCfg *args);
    void (*draw)(const ReddoViewPanelsCfg *args);
    int (*hit)(const ReddoViewPanelsCfg *args);
    void (*held)(const ReddoViewPanelsCfg *args);
    int (*moved)(const ReddoViewPanelsCfg *args);
    int (*released)(const ReddoViewPanelsCfg *args);
    unsigned int (*pointed)(const ReddoViewPanelsCfg *args);
    int (*size)(const ReddoViewPanelsCfg *args);
    void (*size_set)(const ReddoViewPanelsCfg *args);
    void (*footed)(const ReddoViewPanelsCfg *args);
    void (*middled)(const ReddoViewPanelsCfg *args);
    unsigned int (*middle)(const ReddoViewPanelsCfg *args);
} ReddoViewPanelsNs;
EMBED_TABLE_LAYOUT(ReddoViewPanelsNs, laid, draw, hit, held, moved, released, pointed, size, size_set, footed, middled,
                   middle);
EMBED_TABLE_STORAGE ReddoViewPanelsNs reddo_view_panels EMBED_UNUSED = {
    .laid = reddo_view_panels_laid,
    .draw = reddo_view_panels_draw,
    .hit = reddo_view_panels_hit,
    .held = reddo_view_panels_held,
    .moved = reddo_view_panels_moved,
    .released = reddo_view_panels_released,
    .pointed = reddo_view_panels_pointed,
    .size = reddo_view_panels_size,
    .size_set = reddo_view_panels_size_set,
    .footed = reddo_view_panels_footed,
    .middled = reddo_view_panels_middled,
    .middle = reddo_view_panels_middle,
};
#endif
