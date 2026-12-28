// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// game_sections_test.c: the sections of the inspector of the game editor, with no window and no game. Three rows of an
// object stand under a head, one row stands alone, and two rows of a light stand under a head.
//
// A closed section hides its rows and keeps its head. Its state stays for the next section of its kind
#include "../../../../../ui/reddo/game/game_editor.h"
#include "../../../../../ui/reddo/game/game_hierarchy.h"
#include "../../../../../ui/reddo/reddo.h"
#include "../../check/check.h"

// The sections give no text of reddo, and thus a text is a failure
void reddo_said(const ReddoCfg *args)
{
    check_that(0, args->text);
}

// The sections refuse nothing of reddo, and thus a refusal is a failure. The answer is 1, as main.c gives it
int reddo_refused(const ReddoCfg *args)
{
    check_that(0, args->text);
    return 1;
}

// the sections of the check made again, as a new selection makes them
static void sections_made(void)
{
    EMBED_CALL(reddo_game_sections.cleared, ReddoGameSectionsCfg, .at = 0u);
    EMBED_CALL(reddo_game_sections.added, ReddoGameSectionsCfg, .kind = REDDO_GAME_SECTION_OBJECT, .row = 0u,
               .text = "object hero", .length = 11u);
    EMBED_CALL(reddo_game_sections.added, ReddoGameSectionsCfg, .kind = REDDO_GAME_SECTION_NONE, .row = 3u);
    EMBED_CALL(reddo_game_sections.added, ReddoGameSectionsCfg, .kind = REDDO_GAME_SECTION_LIGHT, .row = 4u,
               .text = "light sun", .length = 9u);
    EMBED_CALL(reddo_game_sections.ended, ReddoGameSectionsCfg, .row = 6u);
}

// the count of the lines on show
static unsigned int lines_seen(void)
{
    return EMBED_CALL(reddo_game_sections.lines, ReddoGameSectionsCfg, .at = 0u);
}

// whether the line at the place `at` is the head `text` of the section `index`
static int head_is(unsigned int at, unsigned int index, const char *text)
{
    ReddoGameSectionLine line;
    return EMBED_CALL(reddo_game_sections.line, ReddoGameSectionsCfg, .at = at, .line_out = &line) &&
           (line.head == 1u) && (line.index == index) &&
           cellul.eq(&(CatenaFinitaCfg){.src = line.text, .other = text, .cap = REDDO_GAME_SECTION_BYTES}) &&
           (line.length == cellul.len(&(CatenaFinitaCfg){.src = text, .cap = REDDO_GAME_SECTION_BYTES}));
}

// whether the line at the place `at` is the row `index`, under a head where `stepped` is 1
static int row_is(unsigned int at, unsigned int index, unsigned int stepped)
{
    ReddoGameSectionLine line;
    return EMBED_CALL(reddo_game_sections.line, ReddoGameSectionsCfg, .at = at, .line_out = &line) &&
           (line.head == 0u) && (line.index == index) && (line.stepped == stepped);
}

// whether the row `row` is on show
static int row_shows(unsigned int row)
{
    return EMBED_CALL(reddo_game_sections.shows, ReddoGameSectionsCfg, .row = row);
}

int program_main(int word_count, char **words)
{
    (void)word_count;
    (void)words;
    ReddoGameSectionLine line;
    sections_made();
    check_that(lines_seen() == 8u, "two heads and six rows are on show");
    check_that(head_is(0u, 0u, "object hero") && row_is(1u, 0u, 1u) && row_is(3u, 2u, 1u),
               "the rows of the object stand under its head");
    check_that(row_is(4u, 3u, 0u), "a row with no kind stands alone");
    check_that(head_is(5u, 2u, "light sun") && row_is(6u, 4u, 1u) && row_is(7u, 5u, 1u),
               "the rows of the light stand under its head");
    check_that(!EMBED_CALL(reddo_game_sections.line, ReddoGameSectionsCfg, .at = 8u, .line_out = &line),
               "no line comes after the last row");
    EMBED_CALL(reddo_game_sections.turned, ReddoGameSectionsCfg, .index = 0u);
    check_that((lines_seen() == 5u) && head_is(0u, 0u, "object hero") && row_is(1u, 3u, 0u) && !row_shows(2u) &&
                   row_shows(3u),
               "a closed section hides its rows and keeps its head");
    sections_made();
    check_that(lines_seen() == 5u, "the next section of a closed kind is closed");
    EMBED_CALL(reddo_game_sections.turned, ReddoGameSectionsCfg, .index = 1u);
    check_that(lines_seen() == 5u, "a row that stands alone does not close");
    EMBED_CALL(reddo_game_sections.turned, ReddoGameSectionsCfg, .index = 2u, .every = 1);
    check_that((lines_seen() == 3u) && !row_shows(0u) && !row_shows(5u), "with every, each section closes");
    EMBED_CALL(reddo_game_sections.turned, ReddoGameSectionsCfg, .index = 0u, .every = 1);
    check_that((lines_seen() == 8u) && row_shows(0u) && row_shows(5u), "with every, each section opens");
    check_that(!row_shows(6u), "a row past the last is not on show");
    EMBED_CALL(reddo_game_sections.cleared, ReddoGameSectionsCfg, .at = 0u);
    check_that((lines_seen() == 0u) && !row_shows(0u), "with no section, no line is on show");
    return check_ended();
}
