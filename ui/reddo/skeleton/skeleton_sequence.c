// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// skeleton_sequence.c: the sequence of an attachment in the properties
#include "skeleton_sequence.h"

#include "../../../includes/reddo/reddo2d/art.h"
#include "../../../includes/reddo/reddo2d/dopesheet.h"
#include "../../../includes/reddo/reddo2d/edit.h"
#include "../../../includes/reddo/reddo2d/skeleton_line.h"
#include "base/arith/arith.h"
#include "platform/platform.h"
#include "skeleton_bits.h"
#include "skeleton_deform.h"
#include "skeleton_number.h"

#include "cellularum_laboro/cellularum_laboro.h"
#include "memoria_operor/memoria_operor.h"
#include "text/messages/messages.h"
#include "verba_scribo/verba_linea.h"

// the bounds of FPS, and the decimals of a number on show
#define SEQUENCE_FPS_LEAST 0.01
#define SEQUENCE_FPS_MOST 1000.0
#define SEQUENCE_PLACES 10000.0
#define SEQUENCE_DIGITS "0123456789"

unsigned int reddo_skeleton_sequence_images(const ReddoSkeletonSequenceCfg *args)
{
    const Reddo2dAttachment *const attachment = args->attachment;
    const int given = (attachment->given & (1u << REDDO2D_ATTACHMENT_SEQUENCE_COUNT)) != 0u;
    // the read holds the count from 1 to REDDO2D_SEQUENCE_IMAGES
    return given ? (unsigned int)attachment->value[REDDO2D_ATTACHMENT_SEQUENCE_COUNT] : 0u;
}

// The values of the attachment `keyer` at the frame on show into the read. They are those of its last key up to there,
// with the index of the image there. With no such key they hold the image of the setup pose
static void sequence_amounts_read(const ReddoSkeletonSequenceCfg *args)
{
    const Reddo2dSkeleton *const skeleton = args->skeleton;
    ReddoSkeletonSequenceRead *const read = args->read_out;
    const unsigned int animation = args->animation;
    const unsigned int first = (animation != REDDO2D_NONE) ? skeleton->animations[animation].first_key : 0u;
    const unsigned int keys = (animation != REDDO2D_NONE) ? skeleton->animations[animation].keys : 0u;
    const Reddo2dAttachment *const attachment = &skeleton->attachments[read->keyer];
    const Reddo2dKey *last = EMBED_NULL;
    for (unsigned int at = first; at < (first + keys); at += 1u)
    {
        const Reddo2dKey *const key = &skeleton->keys[at];
        const unsigned int frame =
            EMBED_CALL(reddo2d_dopesheet_rate.placed, Reddo2dDopesheetCfg, .seconds = key->time, .fps = skeleton->fps);
        const int own = (key->timeline == REDDO2D_TIMELINE_SEQUENCE) &&
                        (key->target == REDDO2D_SKELETON_PLACE(REDDO2D_SKELETON_SLOT, attachment->slot)) &&
                        (key->skin == attachment->skin) &&
                        EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = key->name, .other = attachment->name,
                                   .cap = REDDO2D_CHAIN_BYTES);
        // the keys of one timeline go by their times
        last = (own && (frame <= args->place)) ? key : last;
        read->keyed = read->keyed || (own && (frame == args->place));
    }
    read->amounts[REDDO2D_SEQUENCE_MODE] = (double)REDDO2D_SEQUENCE_HOLD;
    read->amounts[REDDO2D_SEQUENCE_INDEX] = (double)read->sequence.setup;
    read->amounts[REDDO2D_SEQUENCE_DELAY] = 0.0;
    if (last != EMBED_NULL)
    {
        const double passed = ((double)args->frames / skeleton->fps) - last->time;
        EMBED_CALL(memor.cpy, MemoriaCfg, .dst = read->amounts, .src = last->value,
                   .bytes = EMBED_SIZEOF(read->amounts));
        read->amounts[REDDO2D_SEQUENCE_INDEX] =
            (double)EMBED_CALL(reddo2d_sequence.index, Reddo2dSequenceCfg, .amounts_read = last->value,
                               .passed = (passed > 0.0) ? passed : 0.0, .images = read->sequence.count);
    }
    if (EMBED_CALL(reddo_skeleton_bits.held, ReddoSkeletonBitsCfg, .bits_read = args->changed_read,
                   .words = REDDO_SKELETON_DEFORM_WORDS, .at = read->keyer))
    {
        EMBED_CALL(memor.cpy, MemoriaCfg, .dst = read->amounts, .src = args->changes_read[read->keyer],
                   .bytes = EMBED_SIZEOF(read->amounts));
    }
}

void reddo_skeleton_sequence_read(const ReddoSkeletonSequenceCfg *args)
{
    const Reddo2dSkeleton *const skeleton = args->skeleton;
    ReddoSkeletonSequenceRead *const read = args->read_out;
    const unsigned int at = EMBED_CALL(reddo2d_skeleton_line.found, Reddo2dSkeletonLineCfg, .skeleton_read = skeleton,
                                       .kind = REDDO2D_LINE_ATTACHMENT, .line = read->row_line);
    if (at == REDDO2D_NONE)
    {
        return;
    }
    const Reddo2dAttachment *const attachment = &skeleton->attachments[at];
    const double *const value = attachment->value;
    // a region with shapes has no image
    read->found = (attachment->type == REDDO2D_ATTACHMENT_MESH) ||
                  (attachment->type == REDDO2D_ATTACHMENT_LINKEDMESH) ||
                  ((attachment->type == REDDO2D_ATTACHMENT_REGION) && (attachment->shapes == 0u));
    EMBED_CALL(cellul.copy, CatenaFinitaCfg, .dst = read->path, .src = attachment->path, .cap = REDDO2D_CHAIN_BYTES);
    read->sequence.count =
        EMBED_CALL(reddo_skeleton_sequence.images, ReddoSkeletonSequenceCfg, .attachment = attachment);
    read->fps = skeleton->fps;
    if (!read->found || (read->sequence.count == 0u))
    {
        return;
    }
    // the read of the text holds each of them as a whole number of nine digits at most
    read->sequence.start = (unsigned int)value[REDDO2D_ATTACHMENT_SEQUENCE_START];
    read->sequence.digits = (unsigned int)value[REDDO2D_ATTACHMENT_SEQUENCE_DIGITS];
    read->sequence.setup = (unsigned int)value[REDDO2D_ATTACHMENT_SEQUENCE_SETUP];
    const unsigned int keyer =
        EMBED_CALL(reddo_skeleton_deform.keyer, ReddoSkeletonDeformCfg, .skeleton = skeleton, .at = at);
    if ((keyer < skeleton->count.attachments) && (EMBED_CALL(reddo_skeleton_sequence.images, ReddoSkeletonSequenceCfg,
                                                             .attachment = &skeleton->attachments[keyer]) != 0u))
    {
        read->keyer = keyer;
        sequence_amounts_read(args);
    }
}

unsigned int reddo_skeleton_sequence_rows(const ReddoSkeletonSequenceCfg *args)
{
    const ReddoSkeletonSequenceRead *const read = args->read;
    const int setup = !args->animates;
    unsigned int count = 0u;
    for (unsigned int row = 0u; read->found && (row < REDDO_SKELETON_SEQUENCE_ROWS); row += 1u)
    {
        const int played = (row == REDDO_SKELETON_SEQUENCE_MODES) || (row == REDDO_SKELETON_SEQUENCE_REVERSES) ||
                           (row == REDDO_SKELETON_SEQUENCE_FPS);
        const int named = row == REDDO_SKELETON_SEQUENCE_PATH;
        const int shows = (row == REDDO_SKELETON_SEQUENCE_CHECK) || (named && setup) ||
                          (!named && (read->sequence.count != 0u) && !(setup && played) &&
                           (setup || (row <= REDDO_SKELETON_SEQUENCE_RANGE) || (read->keyer != REDDO2D_NONE)));
        args->rows_out[count] = row;
        count += shows ? 1u : 0u;
    }
    return count;
}

// the number of the image `image` of `sequence` onto `line`, with its least digits
static void sequence_number_put(const Reddo2dSequence *sequence, unsigned int image, VerbaLinea *line)
{
    mmgr_line_decimal(line, (embed_u64)sequence->start + image, (sequence->digits == 0u) ? 1u : sequence->digits);
}

double reddo_skeleton_sequence_fps(const ReddoSkeletonSequenceCfg *args)
{
    const ReddoSkeletonSequenceRead *const read = args->read;
    const double delay = read->amounts[REDDO2D_SEQUENCE_DELAY];
    return (delay > 0.0) ? (1.0 / delay) : read->fps;
}

void reddo_skeleton_sequence_text(const ReddoSkeletonSequenceCfg *args)
{
    const ReddoSkeletonSequenceRead *const read = args->read;
    const unsigned int row = args->row;
    char *const text = args->text_out;
    VerbaLinea line = mmgr_line_over(text, REDDO_SKELETON_FIELD_BYTES);
    if (row == REDDO_SKELETON_SEQUENCE_FPS)
    {
        // a count of frames in a second is far inside the range of a float
        EMBED_CALL(reddo_skeleton_number.put, ReddoSkeletonNumberCfg,
                   .number = (float)reddo_skeleton_sequence_fps(args), .places = SEQUENCE_PLACES, .text_out = text);
        return;
    }
    if (row == REDDO_SKELETON_SEQUENCE_RANGE)
    {
        sequence_number_put(&read->sequence, 0u, &line);
        mmgr_line_ch(&line, '-');
        sequence_number_put(&read->sequence, read->sequence.count - 1u, &line);
    }
    if (row == REDDO_SKELETON_SEQUENCE_FRAME)
    {
        // an index is a whole number under twice REDDO2D_SEQUENCE_IMAGES
        const unsigned int index = (unsigned int)read->amounts[REDDO2D_SEQUENCE_INDEX];
        mmgr_line_decimal(&line, args->animates ? index : read->sequence.setup, 1u);
    }
    (void)mmgr_line_finish(&line);
}

double reddo_skeleton_sequence_number(const ReddoSkeletonSequenceCfg *args)
{
    const ReddoSkeletonSequenceRead *const read = args->read;
    const double frame = args->animates ? read->amounts[REDDO2D_SEQUENCE_INDEX] : (double)read->sequence.setup;
    return (args->row == REDDO_SKELETON_SEQUENCE_FPS) ? reddo_skeleton_sequence_fps(args) : frame;
}

double reddo_skeleton_sequence_ended(const ReddoSkeletonSequenceCfg *args)
{
    const int rate = args->row == REDDO_SKELETON_SEQUENCE_FPS;
    const double least = rate ? SEQUENCE_FPS_LEAST : 0.0;
    const double most = rate ? SEQUENCE_FPS_MOST : (double)(args->read->sequence.count - 1u);
    const double over = (args->number > least) ? args->number : least;
    const double kept = (over < most) ? over : most;
    // a frame is under REDDO2D_SEQUENCE_IMAGES, far inside the places of a double
    return rate ? kept : (double)arith_round_whole(kept);
}

int reddo_skeleton_sequence_ranged(const ReddoSkeletonSequenceCfg *args)
{
    const Reddo2dSequence *const held = &args->read->sequence;
    const char *const text = args->text;
    const unsigned long long length = args->length;
    const unsigned long long dash =
        EMBED_CALL(cellul.span_not, CatenaFinitaCfg, .src = text, .cap = length, .other = "-");
    const int alone = dash == length;
    unsigned int first = 0u;
    unsigned int last = 0u;
    if (!EMBED_CALL(reddo_skeleton_number.counted, ReddoSkeletonNumberCfg, .text = text, .length = dash,
                    .count_out = &first) ||
        !EMBED_CALL(reddo_skeleton_number.counted, ReddoSkeletonNumberCfg, .text = alone ? text : (text + dash + 1ULL),
                    .length = alone ? length : (length - dash - 1ULL), .count_out = &last) ||
        (last > REDDO2D_SEQUENCE_START) || (last < first) || ((last - first) >= REDDO2D_SEQUENCE_IMAGES))
    {
        return 0;
    }
    const unsigned int count = last - first + 1u;
    // the first number has nine digits at most
    const unsigned int digits = ((dash > 1ULL) && (text[0] == '0')) ? (unsigned int)dash : 0u;
    *args->sequence_out = (Reddo2dSequence){
        .count = count, .start = first, .digits = digits, .setup = (held->setup < count) ? held->setup : (count - 1u)};
    return (count != held->count) || (first != held->start) || (digits != held->digits);
}

int reddo_skeleton_sequence_path(const ReddoSkeletonSequenceCfg *args)
{
    const ReddoSkeletonSequenceRead *const read = args->read;
    VerbaLinea line = mmgr_line_over(args->text_out, REDDO2D_CHAIN_BYTES);
    mmgr_line_put(&line, read->path);
    sequence_number_put(&read->sequence, read->sequence.setup, &line);
    return mmgr_line_finish(&line) != 0u;
}

void reddo_skeleton_sequence_amounts(const ReddoSkeletonSequenceCfg *args)
{
    double *const amounts = args->amounts_out;
    EMBED_CALL(memor.cpy, MemoriaCfg, .dst = amounts, .src = args->read->amounts,
               .bytes = EMBED_SIZEOF(args->read->amounts));
    amounts[args->row] = args->number;
    const int plays = amounts[REDDO2D_SEQUENCE_MODE] != (double)REDDO2D_SEQUENCE_HOLD;
    amounts[REDDO2D_SEQUENCE_DELAY] =
        (plays && (amounts[REDDO2D_SEQUENCE_DELAY] <= 0.0)) ? (1.0 / args->read->fps) : amounts[REDDO2D_SEQUENCE_DELAY];
}

// The bytes of `path` before the digits at its end, and those digits into `digits`. The walk jumps from run to run
static unsigned int sequence_stem(const char *path, unsigned int *digits)
{
    const embed_word length = EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = path, .cap = REDDO2D_CHAIN_BYTES);
    embed_word at = 0u;
    embed_word run = 0u;
    while (at < length)
    {
        at += run;
        at += EMBED_CALL(cellul.span_not, CatenaFinitaCfg, .src = path + at, .cap = length - at,
                         .other = SEQUENCE_DIGITS);
        run = EMBED_CALL(cellul.span, CatenaFinitaCfg, .src = path + at, .cap = length - at, .other = SEQUENCE_DIGITS);
        if ((at + run) == length)
        {
            break;
        }
    }
    // a path is under REDDO2D_CHAIN_BYTES bytes
    *digits = (unsigned int)run;
    return (unsigned int)(length - run);
}

// The sequence that the art of `skeleton` has for the attachment `attachment` into the write. Its path takes a number
// as it is, or in place of the digits at its end. The image of those digits stays on show. 1, or 0 where the art has
// no such image
static int sequence_found(const Reddo2dSkeleton *skeleton, const Reddo2dAttachment *attachment,
                          ReddoSkeletonSequenceWrite *write)
{
    unsigned int digits = 0u;
    const unsigned int stem = sequence_stem(attachment->path, &digits);
    if (EMBED_CALL(reddo2d_art.sequence, Reddo2dArtCfg, .folder = write->folder, .images = skeleton->images,
                   .name = attachment->path, .sequence_out = &write->sequence,
                   .owner = write->run.owner) == REDDO2D_READ)
    {
        return 1;
    }
    if ((digits == 0u) || (digits > REDDO2D_SEQUENCE_DIGITS) || (stem == 0u))
    {
        return 0;
    }
    EMBED_CALL(memor.cpy, MemoriaCfg, .dst = write->found, .src = attachment->path, .bytes = stem);
    write->found[stem] = '\0';
    write->path = write->found;
    if (EMBED_CALL(reddo2d_art.sequence, Reddo2dArtCfg, .folder = write->folder, .images = skeleton->images,
                   .name = write->found, .sequence_out = &write->sequence, .owner = write->run.owner) != REDDO2D_READ)
    {
        return 0;
    }
    // the digits are nine at most, and they fit an unsigned int
    const unsigned int number = (unsigned int)EMBED_CALL(
        cellul.to_ulong_in, TransfiguroCfg, .src = attachment->path + stem, .end = EMBED_NULL, .base = 10u);
    const unsigned int place = number - write->sequence.start;
    write->sequence.setup = ((number >= write->sequence.start) && (place < write->sequence.count)) ? place : 0u;
    return 1;
}

void reddo_skeleton_sequence_made(const Reddo2dSkeleton *skeleton, void *context)
{
    ReddoSkeletonSequenceWrite *const write = (ReddoSkeletonSequenceWrite *)context;
    const unsigned int at = EMBED_CALL(reddo2d_skeleton_line.found, Reddo2dSkeletonLineCfg, .skeleton_read = skeleton,
                                       .kind = REDDO2D_LINE_ATTACHMENT, .line = write->line);
    if ((at == REDDO2D_NONE) || (write->finds && !sequence_found(skeleton, &skeleton->attachments[at], write)))
    {
        return;
    }
    const Reddo2dEditCfg values = {
        .skeleton_read = skeleton, .attachment = at, .sequence_read = &write->sequence, .value_word = write->path};
    (void)EMBED_CALL(reddo_skeleton_run.edited, ReddoSkeletonRunCfg, .run = &write->run, .way = REDDO2D_PIECES_RENAME,
                     .edit = reddo2d_edit_sequence.put, .values_read = &values);
}

void reddo_skeleton_sequence_posed(const ReddoSkeletonSequenceCfg *args)
{
    const Reddo2dSkeleton *const skeleton = args->pose->skeleton;
    for (unsigned int slot = 0u; slot < skeleton->count.slots; slot += 1u)
    {
        const unsigned int at = args->pose->slots[slot].attachment;
        const unsigned int images = (at < skeleton->count.attachments)
                                        ? EMBED_CALL(reddo_skeleton_sequence.images, ReddoSkeletonSequenceCfg,
                                                     .attachment = &skeleton->attachments[at])
                                        : 0u;
        const unsigned int keyer = (images != 0u) ? EMBED_CALL(reddo_skeleton_deform.keyer, ReddoSkeletonDeformCfg,
                                                               .skeleton = skeleton, .at = at)
                                                  : REDDO2D_NONE;
        if (EMBED_CALL(reddo_skeleton_bits.held, ReddoSkeletonBitsCfg, .bits_read = args->changed_read,
                       .words = REDDO2D_ATTACHMENTS / 64u, .at = keyer))
        {
            args->pose->slots[slot].sequence =
                EMBED_CALL(reddo2d_sequence.image, Reddo2dSequenceCfg, .amounts_read = args->changes_read[keyer],
                           .passed = 0.0, .images = images);
        }
    }
}

_Static_assert(REDDO_SKELETON_SEQUENCE_ROWS <= REDDO_SKELETON_CONSTRAINT_ROWS,
               "skeleton_sequence.c: the rows fit the record on show");

// the modes of each of the two rows, as Spine names them
static const char *const s_sequence_modes[2][REDDO_SKELETON_CONSTRAINT_CHOICES] = {
    {"skeleton.sequence.hold", "skeleton.sequence.once", "skeleton.sequence.loop", "skeleton.sequence.pingpong"},
    {"skeleton.sequence.once-reverse", "skeleton.sequence.loop-reverse", "skeleton.sequence.pingpong-reverse",
     EMBED_NULL}};
_Static_assert((REDDO2D_SEQUENCE_HOLD == 0u) && (REDDO2D_SEQUENCE_PINGPONG == 3u) &&
                   (REDDO2D_SEQUENCE_ONCE_REVERSE == REDDO_SKELETON_CONSTRAINT_CHOICES) &&
                   (REDDO2D_SEQUENCE_PINGPONG_REVERSE == 6u),
               "skeleton_sequence.c: the modes go by the places of their words");

int reddo_skeleton_sequence_locked(const ReddoSkeletonSequenceCfg *args)
{
    const int own = (args->row <= REDDO_SKELETON_SEQUENCE_RANGE) || (args->row == REDDO_SKELETON_SEQUENCE_PATH);
    return !args->setup && (own || !args->keys);
}

unsigned int reddo_skeleton_sequence_moded(const ReddoSkeletonSequenceCfg *args)
{
    const int reverses = args->row == REDDO_SKELETON_SEQUENCE_REVERSES;
    const int modes = reverses || (args->row == REDDO_SKELETON_SEQUENCE_MODES);
    const int worded = modes && (args->word < REDDO_SKELETON_CONSTRAINT_CHOICES) &&
                       (s_sequence_modes[reverses ? 1u : 0u][args->word] != EMBED_NULL);
    return worded ? (args->word + (reverses ? REDDO_SKELETON_CONSTRAINT_CHOICES : 0u)) : REDDO2D_NONE;
}

void reddo_skeleton_sequence_shown(const ReddoSkeletonSequenceCfg *args)
{
    // the labels of the rows, and those that stand beside the row before them
    static const char *const s_labels[REDDO_SKELETON_SEQUENCE_ROWS] = {
        "skeleton.sequence.sequence", "", "", "", "skeleton.sequence.fps", "skeleton.sequence.frame",
        "skeleton.sequence.path"};
    static const unsigned int s_types[REDDO_SKELETON_SEQUENCE_ROWS] = {
        REDDO_SKELETON_CONSTRAINT_CHECK, REDDO_SKELETON_CONSTRAINT_NUMBER, REDDO_SKELETON_CONSTRAINT_WORDS,
        REDDO_SKELETON_CONSTRAINT_WORDS, REDDO_SKELETON_CONSTRAINT_NUMBER, REDDO_SKELETON_CONSTRAINT_NUMBER,
        REDDO_SKELETON_CONSTRAINT_NUMBER};
    const ReddoSkeletonSequenceRead *const read = args->read;
    const int animates = args->keys && (read->keyer != REDDO2D_NONE);
    const unsigned int keyed = read->keyed ? REDDO_SKELETON_EDITOR_KEY_KEYED : REDDO_SKELETON_EDITOR_KEY_NONE;
    const unsigned int state =
        EMBED_CALL(reddo_skeleton_bits.held, ReddoSkeletonBitsCfg, .bits_read = args->changed_read,
                   .words = REDDO_SKELETON_DEFORM_WORDS, .at = read->keyer)
            ? REDDO_SKELETON_EDITOR_KEY_CHANGED
            : keyed;
    // the read holds the mode below 7
    const unsigned int mode = (unsigned int)read->amounts[REDDO2D_SEQUENCE_MODE];
    *args->shown_out = (ReddoSkeletonConstraintShown){.rows = args->count};
    for (unsigned int at = 0u; at < args->count; at += 1u)
    {
        const unsigned int row = args->rows_read[at];
        const int worded = s_types[row] == REDDO_SKELETON_CONSTRAINT_WORDS;
        const int reverses = row == REDDO_SKELETON_SEQUENCE_REVERSES;
        const unsigned int first = reverses ? REDDO_SKELETON_CONSTRAINT_CHOICES : 0u;
        // a mode of the other row lights no word
        const unsigned int word = (mode >= first) ? (mode - first) : REDDO_SKELETON_CONSTRAINT_CHOICES;
        args->shown_out->row[at] = (ReddoSkeletonConstraintRow){
            .label = command_line_message(s_labels[row]),
            .type = s_types[row],
            // a path is longer than the text of a number
            .text = (row == REDDO_SKELETON_SEQUENCE_PATH) ? read->path : args->texts_read[at],
            // the pencil opens the file dialog
            .edits = ((row == REDDO_SKELETON_SEQUENCE_PATH) && args->setup) ? 1u : 0u,
            .lit =
                worded ? word : (unsigned int)((row != REDDO_SKELETON_SEQUENCE_PATH) && (read->sequence.count != 0u)),
            .state = ((row == REDDO_SKELETON_SEQUENCE_RANGE) && animates) ? state : REDDO_SKELETON_EDITOR_KEY_OFF,
            .locked = EMBED_CALL(reddo_skeleton_sequence_locked, ReddoSkeletonSequenceCfg, .row = row,
                                 .setup = args->setup, .keys = args->keys),
            .beside =
                (row == REDDO_SKELETON_SEQUENCE_RANGE) || ((row == REDDO_SKELETON_SEQUENCE_FRAME) && (at != 0u) &&
                                                           (args->rows_read[at - 1u] == REDDO_SKELETON_SEQUENCE_FPS)),
            .words = worded ? s_sequence_modes[reverses ? 1u : 0u] : EMBED_NULL};
    }
}
