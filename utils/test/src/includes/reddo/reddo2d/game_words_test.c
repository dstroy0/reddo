// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// game_words_test.c: the check of the vocabulary of a game (rulesets/game.rrs) through the tables that the read takes
// from it (game_words.c). The check holds the keys of each statement with their places and types, and each verb with
// its code. Each word of a table reads back as its own number, and the verbs and the keys of a dialog are in their
// order
#include "../../../../../../includes/reddo/reddo2d/game_internal.h"
#include "../../../../../../includes/reddo/reddo2d/world.h"
#include "../../../check/check.h"
#include "cellularum_laboro/cellularum_laboro.h"
#include "memoria_operor/memoria_operor.h"

// the bases of the codes of the verbs, as game_rule.c has them
#define GAME_VERB_ALARM 64u
#define GAME_VERB_LAYER 65u
#define GAME_VERB_SCREEN 69u
#define GAME_VERB_PICTURE 80u
#define GAME_VERB_AUDIO 96u

static const StatementKey s_object_keys[] = {
    {"sprite_index", 0u, STATEMENT_TEXT, 0u},
    {"mask_index", 1u, STATEMENT_TEXT, 0u},
    {"light", 2u, STATEMENT_TEXT, 0u},
    {"caster_layers", 3u, STATEMENT_TEXT, 0u},
    {"rendering_layers", 4u, STATEMENT_TEXT, 0u},
    {"skin", 5u, STATEMENT_TEXT, 0u},
    {"light_x", REDDO2D_OBJECT_LIGHT_X, STATEMENT_NUMBER, 0u},
    {"light_y", REDDO2D_OBJECT_LIGHT_Y, STATEMENT_NUMBER, 0u},
    {"shadow_caster", REDDO2D_OBJECT_SHADOW_CASTER, STATEMENT_WORD, GAME_WORDS_CASTER},
    {"casting_option", REDDO2D_OBJECT_CASTING_OPTION, STATEMENT_WORD, GAME_WORDS_CASTING},
    {"alpha_cutoff", REDDO2D_OBJECT_ALPHA_CUTOFF, STATEMENT_NUMBER, 0u},
    {"trim_edge", REDDO2D_OBJECT_TRIM_EDGE, STATEMENT_NUMBER, 0u},
    {"composite", REDDO2D_OBJECT_COMPOSITE, STATEMENT_NUMBER, 0u},
    {"depth", REDDO2D_OBJECT_DEPTH, STATEMENT_NUMBER, 0u},
    {"visible", REDDO2D_OBJECT_VISIBLE, STATEMENT_TRUTH, 0u},
    {"active_self", REDDO2D_OBJECT_ACTIVE, STATEMENT_TRUTH, 0u},
    {"solid", REDDO2D_OBJECT_SOLID, STATEMENT_TRUTH, 0u},
    {"persistent", REDDO2D_OBJECT_PERSISTENT, STATEMENT_TRUTH, 0u},
    {"image_speed", REDDO2D_OBJECT_IMAGE_SPEED, STATEMENT_NUMBER, 0u},
    {"image_xscale", REDDO2D_OBJECT_IMAGE_XSCALE, STATEMENT_NUMBER, 0u},
    {"image_yscale", REDDO2D_OBJECT_IMAGE_YSCALE, STATEMENT_NUMBER, 0u},
    {"image_angle", REDDO2D_OBJECT_IMAGE_ANGLE, STATEMENT_NUMBER, 0u},
    {"image_alpha", REDDO2D_OBJECT_IMAGE_ALPHA, STATEMENT_NUMBER, 0u},
    {"hspeed", REDDO2D_OBJECT_HSPEED, STATEMENT_NUMBER, 0u},
    {"vspeed", REDDO2D_OBJECT_VSPEED, STATEMENT_NUMBER, 0u},
    {"gravity", REDDO2D_OBJECT_GRAVITY, STATEMENT_NUMBER, 0u},
    {"gravity_direction", REDDO2D_OBJECT_GRAVITY_DIRECTION, STATEMENT_NUMBER, 0u},
    {"friction", REDDO2D_OBJECT_FRICTION, STATEMENT_NUMBER, 0u},
    {"pushbox", REDDO2D_OBJECT_PUSHBOX, STATEMENT_NUMBER, 0u},
    {"root_motion", REDDO2D_OBJECT_ROOT_MOTION, STATEMENT_TRUTH, 0u},
    {"ragdoll", REDDO2D_OBJECT_RAGDOLL, STATEMENT_TRUTH, 0u},
    {"strength", REDDO2D_OBJECT_STRENGTH, STATEMENT_NUMBER, 0u},
    {"damping", REDDO2D_OBJECT_DAMPING, STATEMENT_NUMBER, 0u},
    {"falloff", REDDO2D_OBJECT_FALLOFF, STATEMENT_NUMBER, 0u},
    {"density", REDDO2D_OBJECT_DENSITY, STATEMENT_NUMBER, 0u},
    {"static_friction", REDDO2D_OBJECT_STATIC_FRICTION, STATEMENT_NUMBER, 0u},
    {"dynamic_friction", REDDO2D_OBJECT_DYNAMIC_FRICTION, STATEMENT_NUMBER, 0u},
    {"restitution", REDDO2D_OBJECT_RESTITUTION, STATEMENT_NUMBER, 0u},
    {"slack", REDDO2D_OBJECT_SLACK, STATEMENT_NUMBER, 0u},
    {"tone", REDDO2D_OBJECT_TONE, STATEMENT_NUMBER, 0u},
    {"z", REDDO2D_OBJECT_Z, STATEMENT_NUMBER, 0u},
    {"thickness", REDDO2D_OBJECT_THICKNESS, STATEMENT_NUMBER, 0u},
    {"material", REDDO2D_OBJECT_MATERIAL, STATEMENT_WORD, GAME_WORDS_MATERIAL},
    {"image_blend", REDDO2D_OBJECT_IMAGE_BLEND, STATEMENT_DARK, 0u},
};
static const StatementKey s_instance_keys[] = {
    {"depth", REDDO2D_PLACEMENT_DEPTH, STATEMENT_NUMBER, 0u},
    {"visible", REDDO2D_PLACEMENT_VISIBLE, STATEMENT_TRUTH, 0u},
    {"image_speed", REDDO2D_PLACEMENT_IMAGE_SPEED, STATEMENT_NUMBER, 0u},
    {"image_xscale", REDDO2D_PLACEMENT_IMAGE_XSCALE, STATEMENT_NUMBER, 0u},
    {"image_yscale", REDDO2D_PLACEMENT_IMAGE_YSCALE, STATEMENT_NUMBER, 0u},
    {"image_angle", REDDO2D_PLACEMENT_IMAGE_ANGLE, STATEMENT_NUMBER, 0u},
    {"image_alpha", REDDO2D_PLACEMENT_IMAGE_ALPHA, STATEMENT_NUMBER, 0u},
    {"active_self", REDDO2D_PLACEMENT_ACTIVE, STATEMENT_TRUTH, 0u},
    {"name", 0u, STATEMENT_TEXT, 0u},
    {"parent", 1u, STATEMENT_TEXT, 0u},
};
static const StatementKey s_light_keys[] = {
    {"color", REDDO2D_LIGHT_COLOR, STATEMENT_DARK, 0u},
    {"alpha", REDDO2D_LIGHT_ALPHA, STATEMENT_BOUND, 0u},
    {"intensity", REDDO2D_LIGHT_INTENSITY, STATEMENT_BOUND, 0u},
    {"layers", 0u, STATEMENT_TEXT, 0u},
    {"rendering_layers", 1u, STATEMENT_TEXT, 0u},
    {"blend_style", REDDO2D_LIGHT_BLEND_STYLE, STATEMENT_BOUND, 0u},
    {"order", REDDO2D_LIGHT_ORDER, STATEMENT_BOUND, 0u},
    {"overlap", REDDO2D_LIGHT_OVERLAP, STATEMENT_WORD, GAME_WORDS_OVERLAP},
    {"inner_radius", REDDO2D_LIGHT_INNER_RADIUS, STATEMENT_BOUND, 0u},
    {"outer_radius", REDDO2D_LIGHT_OUTER_RADIUS, STATEMENT_BOUND, 0u},
    {"inner_angle", REDDO2D_LIGHT_INNER_ANGLE, STATEMENT_BOUND, 0u},
    {"outer_angle", REDDO2D_LIGHT_OUTER_ANGLE, STATEMENT_BOUND, 0u},
    {"direction", REDDO2D_LIGHT_DIRECTION, STATEMENT_BOUND, 0u},
    {"falloff", REDDO2D_LIGHT_FALLOFF, STATEMENT_BOUND, 0u},
    {"falloff_strength", REDDO2D_LIGHT_FALLOFF_STRENGTH, STATEMENT_BOUND, 0u},
    {"sprite", 2u, STATEMENT_TEXT, 0u},
    {"cookie", 3u, STATEMENT_TEXT, 0u},
    {"shadows", REDDO2D_LIGHT_SHADOWS, STATEMENT_TRUTH, 0u},
    {"shadow_strength", REDDO2D_LIGHT_SHADOW_STRENGTH, STATEMENT_BOUND, 0u},
    {"shadow_softness", REDDO2D_LIGHT_SHADOW_SOFTNESS, STATEMENT_BOUND, 0u},
    {"shadow_falloff", REDDO2D_LIGHT_SHADOW_FALLOFF, STATEMENT_BOUND, 0u},
    {"shadow_color", REDDO2D_LIGHT_SHADOW_COLOR, STATEMENT_DARK, 0u},
    {"shadow_length", REDDO2D_LIGHT_SHADOW_LENGTH, STATEMENT_BOUND, 0u},
    {"shadow_angle", REDDO2D_LIGHT_SHADOW_ANGLE, STATEMENT_BOUND, 0u},
    {"shadow_side_softness", REDDO2D_LIGHT_SHADOW_SIDE_SOFTNESS, STATEMENT_BOUND, 0u},
    {"shadow_back_softness", REDDO2D_LIGHT_SHADOW_BACK_SOFTNESS, STATEMENT_BOUND, 0u},
    {"shadow_alpha", REDDO2D_LIGHT_SHADOW_ALPHA, STATEMENT_BOUND, 0u},
    {"volume", REDDO2D_LIGHT_VOLUME, STATEMENT_BOUND, 0u},
    {"volume_shadow", REDDO2D_LIGHT_VOLUME_SHADOW, STATEMENT_BOUND, 0u},
    {"volume_color", REDDO2D_LIGHT_VOLUME_COLOR, STATEMENT_DARK, 0u},
    {"normals", REDDO2D_LIGHT_NORMALS, STATEMENT_WORD, GAME_WORDS_NORMALS},
    {"normal_distance", REDDO2D_LIGHT_NORMAL_DISTANCE, STATEMENT_BOUND, 0u},
};
static const StatementKey s_tilemap_keys[] = {
    {"animation_frame_rate", REDDO2D_TILEMAP_ANIMATION_FRAME_RATE, STATEMENT_NUMBER, 0u},
    {"tile_anchor_x", REDDO2D_TILEMAP_TILE_ANCHOR_X, STATEMENT_NUMBER, 0u},
    {"tile_anchor_y", REDDO2D_TILEMAP_TILE_ANCHOR_Y, STATEMENT_NUMBER, 0u},
    {"sort_order", REDDO2D_TILEMAP_SORT_ORDER, STATEMENT_WORD, GAME_WORDS_SORT_ORDER},
    {"material", REDDO2D_TILEMAP_MATERIAL, STATEMENT_WORD, GAME_WORDS_MATERIAL},
    {"rendering_layers", 0u, STATEMENT_TEXT, 0u},
    {"detect_chunk_culling_bounds", REDDO2D_TILEMAP_DETECT_CHUNK_CULLING_BOUNDS, STATEMENT_WORD,
     GAME_WORDS_CHUNK_BOUNDS},
    {"chunk_culling_bounds_x", REDDO2D_TILEMAP_CHUNK_CULLING_BOUNDS_X, STATEMENT_NUMBER, 0u},
    {"chunk_culling_bounds_y", REDDO2D_TILEMAP_CHUNK_CULLING_BOUNDS_Y, STATEMENT_NUMBER, 0u},
    {"mode", REDDO2D_TILEMAP_MODE, STATEMENT_WORD, GAME_WORDS_TILEMAP_MODE},
    {"sort_offset_y", REDDO2D_TILEMAP_SORT_OFFSET_Y, STATEMENT_NUMBER, 0u},
};
static const StatementKey s_dialog_keys[] = {
    {"back", REDDO2D_DIALOG_BACK, STATEMENT_TEXT, 0u},
    {"tile", REDDO2D_DIALOG_TILE, STATEMENT_TEXT, 0u},
    {"frame", REDDO2D_DIALOG_FRAME, STATEMENT_TEXT, 0u},
    {"cursor", REDDO2D_DIALOG_CURSOR, STATEMENT_TEXT, 0u},
    {"pause", REDDO2D_DIALOG_PAUSE, STATEMENT_TEXT, 0u},
    {"ground_color", REDDO2D_DIALOG_COLOR_GROUND, STATEMENT_COLOR, 0u},
    {"edge_color", REDDO2D_DIALOG_COLOR_EDGE, STATEMENT_COLOR, 0u},
    {"dim_color", REDDO2D_DIALOG_COLOR_DIM, STATEMENT_COLOR, 0u},
    {"cursor_color", REDDO2D_DIALOG_COLOR_CURSOR, STATEMENT_COLOR, 0u},
    {"text_color", REDDO2D_DIALOG_COLOR_TEXT, STATEMENT_COLOR, 0u},
    {"lines", REDDO2D_DIALOG_COLORS + REDDO2D_DIALOG_SIZE_LINES, STATEMENT_NUMBER, 0u},
    {"margin", REDDO2D_DIALOG_COLORS + REDDO2D_DIALOG_SIZE_MARGIN, STATEMENT_NUMBER, 0u},
    {"padding", REDDO2D_DIALOG_COLORS + REDDO2D_DIALOG_SIZE_PADDING, STATEMENT_NUMBER, 0u},
    {"frame_border", REDDO2D_DIALOG_COLORS + REDDO2D_DIALOG_SIZE_FRAME, STATEMENT_NUMBER, 0u},
    {"cursor_border", REDDO2D_DIALOG_COLORS + REDDO2D_DIALOG_SIZE_CURSOR, STATEMENT_NUMBER, 0u},
    {"back_margin", REDDO2D_DIALOG_COLORS + REDDO2D_DIALOG_SIZE_BACK, STATEMENT_NUMBER, 0u},
    {"back_alpha", REDDO2D_DIALOG_COLORS + REDDO2D_DIALOG_SIZE_ALPHA, STATEMENT_NUMBER, 0u},
};
static const Reddo2dVerbRow s_verbs[] = {
    {"*.above", REDDO2D_VERB_ABOVE},
    {"*.add", REDDO2D_VERB_ADD},
    {"*.at_least", REDDO2D_VERB_AT_LEAST},
    {"*.at_most", REDDO2D_VERB_AT_MOST},
    {"*.below", REDDO2D_VERB_BELOW},
    {"*.clear", REDDO2D_VERB_CLEAR},
    {"*.contains", REDDO2D_VERB_CONTAINS},
    {"*.divide", REDDO2D_VERB_DIVIDE},
    {"*.equal", REDDO2D_VERB_EQUAL},
    {"*.floor", REDDO2D_VERB_FLOOR},
    {"*.modulo", REDDO2D_VERB_MODULO},
    {"*.multiply", REDDO2D_VERB_MULTIPLY},
    {"*.not_contains", REDDO2D_VERB_NOT_CONTAINS},
    {"*.not_equal", REDDO2D_VERB_NOT_EQUAL},
    {"*.push", REDDO2D_VERB_PUSH},
    {"*.random", REDDO2D_VERB_RANDOM},
    {"*.remove", REDDO2D_VERB_REMOVE},
    {"*.set", REDDO2D_VERB_SET},
    {"alarm.*.set", GAME_VERB_ALARM},
    {"ambience.play", GAME_VERB_AUDIO + (REDDO2D_DECK_AMBIENCE * REDDO2D_AUDIO_KINDS) + REDDO2D_AUDIO_PLAY},
    {"ambience.stop", GAME_VERB_AUDIO + (REDDO2D_DECK_AMBIENCE * REDDO2D_AUDIO_KINDS) + REDDO2D_AUDIO_STOP},
    {"ambience.volume", GAME_VERB_AUDIO + (REDDO2D_DECK_AMBIENCE * REDDO2D_AUDIO_KINDS) + REDDO2D_AUDIO_VOLUME},
    {"audio_play_sound", REDDO2D_VERB_AUDIO_PLAY_SOUND},
    {"cutscene.call", REDDO2D_VERB_CUTSCENE_CALL},
    {"cutscene.start", REDDO2D_VERB_CUTSCENE_START},
    {"cutscene.stop", REDDO2D_VERB_CUTSCENE_STOP},
    {"destroy", REDDO2D_VERB_DESTROY},
    {"draw_healthbar", REDDO2D_VERB_DRAW_HEALTHBAR},
    {"draw_text", REDDO2D_VERB_DRAW_TEXT},
    {"game.end", REDDO2D_VERB_GAME_END},
    {"input_number", REDDO2D_VERB_INPUT_NUMBER},
    {"instance.create", REDDO2D_VERB_INSTANCE_CREATE},
    {"interact", REDDO2D_VERB_INTERACT},
    {"jingle.play", GAME_VERB_AUDIO + (REDDO2D_DECK_JINGLE * REDDO2D_AUDIO_KINDS) + REDDO2D_AUDIO_PLAY},
    {"jingle.stop", GAME_VERB_AUDIO + (REDDO2D_DECK_JINGLE * REDDO2D_AUDIO_KINDS) + REDDO2D_AUDIO_STOP},
    {"jingle.volume", GAME_VERB_AUDIO + (REDDO2D_DECK_JINGLE * REDDO2D_AUDIO_KINDS) + REDDO2D_AUDIO_VOLUME},
    {"jump", REDDO2D_VERB_JUMP},
    {"layer.*.hspeed.add", GAME_VERB_LAYER},
    {"layer.*.hspeed.set", GAME_VERB_LAYER + 1u},
    {"layer.*.vspeed.add", GAME_VERB_LAYER + 2u},
    {"layer.*.vspeed.set", GAME_VERB_LAYER + 3u},
    {"move", REDDO2D_VERB_MOVE},
    {"music.keep", GAME_VERB_AUDIO + (REDDO2D_DECK_MUSIC * REDDO2D_AUDIO_KINDS) + REDDO2D_AUDIO_KEEP},
    {"music.play", GAME_VERB_AUDIO + (REDDO2D_DECK_MUSIC * REDDO2D_AUDIO_KINDS) + REDDO2D_AUDIO_PLAY},
    {"music.resume", GAME_VERB_AUDIO + (REDDO2D_DECK_MUSIC * REDDO2D_AUDIO_KINDS) + REDDO2D_AUDIO_RESUME},
    {"music.stop", GAME_VERB_AUDIO + (REDDO2D_DECK_MUSIC * REDDO2D_AUDIO_KINDS) + REDDO2D_AUDIO_STOP},
    {"music.volume", GAME_VERB_AUDIO + (REDDO2D_DECK_MUSIC * REDDO2D_AUDIO_KINDS) + REDDO2D_AUDIO_VOLUME},
    {"parent.set", REDDO2D_VERB_PARENT_SET},
    {"physics_apply_impulse", REDDO2D_VERB_PHYSICS_APPLY_IMPULSE},
    {"picture.*.blend", GAME_VERB_PICTURE + REDDO2D_PICTURE_BLEND},
    {"picture.*.erase", GAME_VERB_PICTURE + REDDO2D_PICTURE_ERASE},
    {"picture.*.fade", GAME_VERB_PICTURE + REDDO2D_PICTURE_FADE},
    {"picture.*.move", GAME_VERB_PICTURE + REDDO2D_PICTURE_MOVE},
    {"picture.*.origin", GAME_VERB_PICTURE + REDDO2D_PICTURE_ORIGIN},
    {"picture.*.scale", GAME_VERB_PICTURE + REDDO2D_PICTURE_SCALE},
    {"picture.*.show", GAME_VERB_PICTURE + REDDO2D_PICTURE_SHOW},
    {"picture.*.tint", GAME_VERB_PICTURE + REDDO2D_PICTURE_TINT},
    {"picture.*.turn", GAME_VERB_PICTURE + REDDO2D_PICTURE_TURN},
    {"room.goto", REDDO2D_VERB_ROOM_GOTO},
    {"screen.fade_in", GAME_VERB_SCREEN + REDDO2D_SCREEN_FADE_IN},
    {"screen.fade_out", GAME_VERB_SCREEN + REDDO2D_SCREEN_FADE_OUT},
    {"screen.flash", GAME_VERB_SCREEN + REDDO2D_SCREEN_FLASH},
    {"screen.shake", GAME_VERB_SCREEN + REDDO2D_SCREEN_SHAKE},
    {"screen.tint", GAME_VERB_SCREEN + REDDO2D_SCREEN_TINT},
    {"screen.weather", GAME_VERB_SCREEN + REDDO2D_SCREEN_WEATHER},
    {"skeleton_bone_state_set", REDDO2D_VERB_SKELETON_BONE_STATE_SET},
    {"sounds.stop", GAME_VERB_AUDIO + (REDDO2D_DECK_NONE * REDDO2D_AUDIO_KINDS) + REDDO2D_AUDIO_STOP},
    {"turn", REDDO2D_VERB_TURN},
    {"view.follow", REDDO2D_VERB_VIEW_FOLLOW},
    {"view.set", REDDO2D_VERB_VIEW_SET},
    {"view.size.add", REDDO2D_VERB_VIEW_SIZE_ADD},
    {"view.size.set", REDDO2D_VERB_VIEW_SIZE_SET},
    {"wait", REDDO2D_VERB_WAIT}};

// whether the statement `statement` has the `count` keys at `keys`, each with its place, its type and its words
static int keys_hold(unsigned int statement, const StatementKey *keys, unsigned int count)
{
    unsigned int found = 0u;
    const StatementKey *const read = game_keys(statement, &found);
    int holds = found == count;
    for (unsigned int at = 0u; holds && (at < count); at += 1u)
    {
        holds = statement_word_is(game_word(read[at].word), keys[at].word) && (read[at].place == keys[at].place) &&
                (read[at].type == keys[at].type) && (read[at].words == keys[at].words);
    }
    return holds;
}
#define HOLDS(statement_, keys_)                                                                                       \
    keys_hold((statement_), (keys_), (unsigned int)(EMBED_SIZEOF(keys_) / EMBED_SIZEOF((keys_)[0])))

int program_main(int word_count, char **words)
{
    (void)word_count;
    (void)words;
    (void)pool_made(1u << 26u);
    check_that(game_words_ready(), "the vocabulary of a game reads whole, with the count of words of each table");
    int own = 1;
    for (unsigned int table = 0u; table < GAME_WORDS; table += 1u)
    {
        const StatementWords *const read = game_words(table);
        for (unsigned int at = 0u; own && (at < read->count); at += 1u)
        {
            unsigned int code = REDDO2D_NONE;
            own = (statement_code(game_word(read->words[at]), read, &code) == REDDO2D_READ) && (code == at);
        }
    }
    check_that(own, "each word of a table reads back as its own number");
    check_that(HOLDS(GAME_STATEMENT_OBJECT, s_object_keys), "the keys of an object have their places and types");
    check_that(HOLDS(GAME_STATEMENT_INSTANCE, s_instance_keys), "the keys of an instance have their places and types");
    check_that(HOLDS(GAME_STATEMENT_LIGHT, s_light_keys), "the keys of a light have their places and types");
    check_that(HOLDS(GAME_STATEMENT_TILEMAP, s_tilemap_keys), "the keys of a tilemap have their places and types");
    check_that(HOLDS(GAME_STATEMENT_DIALOG, s_dialog_keys), "the keys of a dialog have their places and types");
    const RulesRecord *const object = game_record(GAME_STATEMENT_OBJECT);
    check_that((object->defaults[REDDO2D_OBJECT_GRAVITY_DIRECTION] == 270.0) &&
                   (object->defaults[REDDO2D_OBJECT_STATIC_FRICTION] == 0.8) &&
                   (object->defaults[REDDO2D_OBJECT_CASTING_OPTION] == (double)REDDO2D_CASTING_CAST) &&
                   (object->defaults[REDDO2D_OBJECT_IMAGE_BLEND] == 16777215.0),
               "the defaults of an object are at the places of their values");
    check_that((object->limits[REDDO2D_OBJECT_DENSITY].most == (double)REDDO2D_DENSITY_MOST) &&
                   (object->limits[REDDO2D_OBJECT_COMPOSITE].most == (double)REDDO2D_COMPOSITE_MOST) &&
                   (object->limits[REDDO2D_OBJECT_COMPOSITE].whole == 1u),
               "the limits of an object are those that the code has room for");
    const RulesRecord *const light = game_record(GAME_STATEMENT_LIGHT);
    check_that((light->defaults[REDDO2D_LIGHT_OUTER_RADIUS] == 100.0) &&
                   (light->defaults[REDDO2D_LIGHT_NORMAL_DISTANCE] == 300.0) &&
                   (light->limits[REDDO2D_LIGHT_BLEND_STYLE].most == (double)(REDDO2D_STYLES - 1u)),
               "a light has the values of a new light of Unity");
    check_that((light->limits[REDDO2D_LIGHT_OUTER_RADIUS].least == 0.0) &&
                   (light->limits[REDDO2D_LIGHT_OUTER_ANGLE].least == 0.0) &&
                   (light->limits[REDDO2D_LIGHT_INNER_ANGLE].most == 360.0) &&
                   (light->limits[REDDO2D_LIGHT_ORDER].whole == 1u),
               "the limits of a light are those that its draw keeps a variable to");
    const RulesRecord *const tilemap = game_record(GAME_STATEMENT_TILEMAP);
    check_that(tilemap->defaults[REDDO2D_TILEMAP_SORT_ORDER] == (double)REDDO2D_SORT_TOP_LEFT,
               "a tilemap draws from its top left");
    const RulesRecord *const view = game_record(GAME_STATEMENT_VIEW);
    check_that((view->count == 0u) && (view->placed_count == 2u) &&
                   statement_word_is(game_word(view->placed[1]), "height") &&
                   (view->placed_limits[1].most == (double)REDDO2D_VIEW_MOST),
               "a view has its width and its height by their place, and no key");
    const Reddo2dVerbRow *const verbs = game_verbs();
    int coded = (EMBED_SIZEOF(s_verbs) / EMBED_SIZEOF(s_verbs[0])) == GAME_VERBS;
    for (unsigned int at = 0u; coded && (at < GAME_VERBS); at += 1u)
    {
        coded = (EMBED_CALL(memor.cmp, MemoriaCfg, .src = &verbs[at], .other = &s_verbs[at],
                            .bytes = EMBED_SIZEOF(s_verbs[at])) == 0);
    }
    check_that(coded, "each verb has its code");
    check_that(EMBED_CALL(reddo2d_chain.verbs_sorted, Reddo2dChainCfg, .verbs = verbs, .verbs_count = GAME_VERBS),
               "the verbs are in the order of their bytes");
    int ordered = 1;
    for (unsigned int key = 1u; key < REDDO2D_DIALOG_KEYS; key += 1u)
    {
        ordered = ordered && (EMBED_CALL(memor.cmp, MemoriaCfg, .src = game_dialog_key(key - 1u),
                                         .other = game_dialog_key(key), .bytes = REDDO2D_CHAIN_BYTES) < 0);
    }
    check_that(ordered, "the keys of a dialog are in the order of their bytes");
    check_that(!game_word_is(game_word("speed"), GAME_WORDS_OPTION, GAME_OPTION_PX) &&
                   game_word_is(game_word("px"), GAME_WORDS_OPTION, GAME_OPTION_PX) &&
                   (game_word_at(GAME_WORDS_OPTION, GAME_OPTIONS)[0] == 0),
               "a word is the one at its number alone, and a number past the table has no word");
    return check_ended();
}
