// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// skeleton_field.c: the fields of the skeleton editor that take a typed text
#include "skeleton_field.h"
#include "../../../includes/reddo/window/key.h"
#include "../reddo_word.h"

#include "skeleton_editor.h"

#include "cellularum_laboro/cellularum_laboro.h"
#include "memoria_operor/memoria_operor.h"

// the bytes that a field of the bar takes, those of a frame that can stand between two frames, and those of a number
#define FIELD_DIGITS "0123456789"
#define FIELD_FRAMES "0123456789."
#define FIELD_NUMBERS "0123456789+-*/.,=() abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ"
// the bytes that no text of an event takes, as a quoted word of the grammar has no escape
#define FIELD_UNWORDED "\"\r\n\t"
// the bytes that no name of a thing takes, as a statement ends the name there
#define FIELD_UNNAMED "\"\t\r\n"
// the bytes of the name of a key at most
#define FIELD_KEY 16ULL

ReddoSkeletonFieldOwner reddo_skeleton_field_owner(const ReddoSkeletonFieldCfg *args)
{
    // the first field of each owner, in the order of the fields
    static const ReddoSkeletonFieldOwner s_firsts[] = {
        {REDDO_SKELETON_FIELD_OF_BAR, REDDO_SKELETON_FIELD_FRAME},
        {REDDO_SKELETON_FIELD_OF_VALUE, REDDO_SKELETON_FIELD_VALUES},
        {REDDO_SKELETON_FIELD_OF_LENGTH, REDDO_SKELETON_FIELD_LENGTH},
        {REDDO_SKELETON_FIELD_OF_COLOR, REDDO_SKELETON_FIELD_COLOR},
        {REDDO_SKELETON_FIELD_OF_SPLIT, REDDO_SKELETON_FIELD_SPLIT},
        {REDDO_SKELETON_FIELD_OF_RENAME, REDDO_SKELETON_FIELD_RENAME},
        {REDDO_SKELETON_FIELD_OF_SEARCH, REDDO_SKELETON_FIELD_SEARCH},
        {REDDO_SKELETON_FIELD_OF_REPLACE, REDDO_SKELETON_FIELD_FIND},
        {REDDO_SKELETON_FIELD_OF_TINT, REDDO_SKELETON_FIELD_TINT},
        {REDDO_SKELETON_FIELD_OF_EVENT, REDDO_SKELETON_FIELD_EVENT},
        {REDDO_SKELETON_FIELD_OF_CONSTRAINT, REDDO_SKELETON_FIELD_CONSTRAINT},
        {REDDO_SKELETON_FIELD_OF_GRID, REDDO_SKELETON_FIELD_GRID},
        {REDDO_SKELETON_FIELD_OF_EXPORT, REDDO_SKELETON_FIELD_EXPORT},
        {REDDO_SKELETON_FIELD_OF_SLIDER, REDDO_SKELETON_FIELD_SLIDER},
    };
    ReddoSkeletonFieldOwner found = s_firsts[0];
    for (unsigned int at = 0u; at < (EMBED_SIZEOF(s_firsts) / EMBED_SIZEOF(s_firsts[0])); at += 1u)
    {
        found = (args->field >= s_firsts[at].at) ? s_firsts[at] : found;
    }
    return (ReddoSkeletonFieldOwner){.owner = found.owner, .at = args->field - found.at};
}

int reddo_skeleton_field_worded(const ReddoSkeletonFieldCfg *args)
{
    const ReddoSkeletonFieldOwner own = reddo_skeleton_field_owner(args);
    const int texted = (own.at == REDDO_SKELETON_EVENT_STRING) || (own.at == REDDO_SKELETON_EVENT_AUDIO);
    return (own.owner == REDDO_SKELETON_FIELD_OF_RENAME) || (own.owner == REDDO_SKELETON_FIELD_OF_SEARCH) ||
           (own.owner == REDDO_SKELETON_FIELD_OF_REPLACE) || (own.owner == REDDO_SKELETON_FIELD_OF_EXPORT) ||
           ((own.owner == REDDO_SKELETON_FIELD_OF_EVENT) && texted) ||
           ((own.owner == REDDO_SKELETON_FIELD_OF_CONSTRAINT) && args->paths);
}

// 1 where the field takes the hex digits of a color
static int field_hexed(const ReddoSkeletonFieldCfg *args)
{
    const ReddoSkeletonFieldOwner own = reddo_skeleton_field_owner(args);
    return (own.owner == REDDO_SKELETON_FIELD_OF_COLOR) ||
           ((own.owner == REDDO_SKELETON_FIELD_OF_TINT) && (own.at == REDDO_SKELETON_TINT_HEX));
}

int reddo_skeleton_field_steps(const ReddoSkeletonFieldCfg *args)
{
    return (reddo_skeleton_field_owner(args).owner != REDDO_SKELETON_FIELD_OF_BAR) && !field_hexed(args) &&
           !reddo_skeleton_field_worded(args);
}

unsigned int reddo_skeleton_field_put(const ReddoSkeletonFieldCfg *args)
{
    const unsigned int owner = reddo_skeleton_field_owner(args).owner;
    const int worded = reddo_skeleton_field_worded(args);
    const int colored = field_hexed(args);
    // the number of bones of Split and a number of Color have digits alone, as a frame has
    const int valued = (owner != REDDO_SKELETON_FIELD_OF_BAR) && (owner != REDDO_SKELETON_FIELD_OF_SPLIT) &&
                       (owner != REDDO_SKELETON_FIELD_OF_TINT);
    const unsigned int numbers = valued ? (REDDO_SKELETON_MATH_BYTES - 1u) : REDDO_SKELETON_FIELD_DIGITS;
    const unsigned int room = worded ? (REDDO_SKELETON_FIELD_LONG - 1u) : (colored ? args->digits : numbers);
    const char *const whole = (args->field == REDDO_SKELETON_FIELD_FRAME) ? FIELD_FRAMES : FIELD_DIGITS;
    const char *const taken = colored ? REDDO_SKELETON_COLOR_DIGITS : (valued ? FIELD_NUMBERS : whole);
    const char *const refused = (owner == REDDO_SKELETON_FIELD_OF_RENAME) ? FIELD_UNNAMED : FIELD_UNWORDED;
    const unsigned long long fits =
        worded ? EMBED_CALL(cellul.span_not, CatenaFinitaCfg, .src = args->text, .cap = args->length, .other = refused)
               : EMBED_CALL(cellul.span, CatenaFinitaCfg, .src = args->text, .cap = args->length, .other = taken);
    // `kept` is a length of the text of this field, and so it is `room` at most
    if ((fits != args->length) || (args->length > (unsigned long long)(room - args->kept)))
    {
        return REDDO2D_NONE;
    }
    EMBED_CALL(memor.cpy, MemoriaCfg, .dst = args->text_out + args->kept, .src = args->text, .bytes = args->length);
    // the bytes are fewer than REDDO_SKELETON_FIELD_LONG, far inside an unsigned int
    return args->kept + (unsigned int)args->length;
}

unsigned int reddo_skeleton_field_erased(const ReddoSkeletonFieldCfg *args)
{
    if (args->words)
    {
        return reddo_word_erased(args->text, args->kept);
    }
    unsigned int left = args->kept - (unsigned int)(args->kept != 0u);
    // a character of a text has 4 bytes at most, and each byte after its first begins with the bits 10
    for (unsigned int at = 0u; (at < 3u) && (left != 0u); at += 1u)
    {
        // a byte read with no sign
        left -= (unsigned int)(((unsigned char)args->text[left] & 0xC0u) == 0x80u);
    }
    return left;
}

ReddoSkeletonFieldStep reddo_skeleton_field_stepped(const ReddoSkeletonFieldCfg *args)
{
    static const unsigned int s_keys[4] = {REDDO_KEY_UP, REDDO_KEY_DOWN, REDDO_KEY_SHIFT_UP, REDDO_KEY_SHIFT_DOWN};
    ReddoSkeletonFieldStep step = {0.0f, 0};
    for (unsigned int at = 0u; at < 4u; at += 1u)
    {
        if (reddo_key_is(args->text, s_keys[at]))
        {
            step = (ReddoSkeletonFieldStep){.steps = ((at % 2u) == 0u) ? 1.0f : -1.0f, .fine = at >= 2u};
        }
    }
    return step;
}
