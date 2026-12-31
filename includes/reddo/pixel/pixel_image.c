// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// pixel_image.c: the images of the pixel studio, their cells and their counts of references
#include "pixel.h"

#include "cellularum_laboro/cellularum_laboro.h"
#include "codecs/zip/zip.h"
#include "memoria_operor/memoria_operor.h"

// the sides of a part of an image that takes a cell of its own size, a quarter of a block at the most
#define PART_SMALL 32

// a table with no record takes a cell too, so that EMBED_NULL always says that the pool is full
static unsigned long long cell_bytes(unsigned long long bytes)
{
    return (bytes + 15ULL) & ~7ULL;
}

static void *cell_cleared(void *cell, unsigned long long bytes)
{
    if (cell != EMBED_NULL)
    {
        EMBED_CALL(memor.set, MemoriaCfg, .dst = cell, .val = 0u, .bytes = bytes);
    }
    return cell;
}

// The blocks that went back. The pool takes a hole again only after its gap is full, and then it walks each cell. A
// stroke gives as many blocks back as it takes, and thus the studio keeps them for the next one. A worker that fills a
// band takes and gives them too. It takes the whole list with one exchange, and no two threads then have the same block
typedef struct
{
    embed_atomic_uptr spare;
} BlockCtx;

static BlockCtx s_blocks = {EMBED_ATOMIC_INIT(0u)};

static PixelBlock *spares_taken(void)
{
    // Explicit casts carry a pointer through the integer of the atomic word, and so in the calls below
    return (PixelBlock *)(embed_address)EMBED_CALL(embed_atomic_uptr_exchange, EmbedAtomicUptrExchangeCfg,
                                                   &s_blocks.spare, 0u);
}

// the list from `first` to `last` put before the spare blocks
static void spares_put(PixelBlock *first, PixelBlock *last)
{
    embed_atomic_uptr_value had = EMBED_ATOMIC_LOAD(&s_blocks.spare);
    embed_bool put = EMBED_FALSE;
    while (put == EMBED_FALSE)
    {
        // a swap that fails reads the list again into `had`
        last->next = (PixelBlock *)(embed_address)had;
        put = EMBED_CALL(embed_atomic_uptr_swap_if, EmbedAtomicUptrSwapIfCfg, &s_blocks.spare, &had,
                         (embed_atomic_uptr_value)(embed_address)first);
    }
}

// one spare block, or EMBED_NULL
static PixelBlock *spare_taken(void)
{
    PixelBlock *const first = spares_taken();
    PixelBlock *rest = (first != EMBED_NULL) ? first->next : EMBED_NULL;
    while (rest != EMBED_NULL)
    {
        embed_atomic_uptr_value none = 0u;
        if (EMBED_CALL(embed_atomic_uptr_swap_if, EmbedAtomicUptrSwapIfCfg, &s_blocks.spare, &none,
                       (embed_atomic_uptr_value)(embed_address)rest) != EMBED_FALSE)
        {
            return first;
        }
        // a worker gave blocks back since, and those few go before the rest
        PixelBlock *const more = spares_taken();
        PixelBlock *last = more;
        while ((last != EMBED_NULL) && (last->next != EMBED_NULL))
        {
            last = last->next;
        }
        if (last != EMBED_NULL)
        {
            last->next = rest;
            rest = more;
        }
    }
    return first;
}

int pixel_spares_released(void)
{
    PixelBlock *at = spares_taken();
    const int some = at != EMBED_NULL;
    while (at != EMBED_NULL)
    {
        PixelBlock *const next = at->next;
        g_platform_guard->buf_release(at, PIXEL_OWNER);
        at = next;
    }
    return some;
}

// A cell of the persistent tier. A pool with no room gets the spare blocks back first
static void *cell_taken(unsigned long long bytes)
{
    void *const cell = g_platform_guard->persistent_buf_alloc(bytes, PIXEL_OWNER);
    return ((cell != EMBED_NULL) || !pixel_spares_released())
               ? cell
               : g_platform_guard->persistent_buf_alloc(bytes, PIXEL_OWNER);
}

// A cell of the temporary tier. The largest region of that tier has a fixed size, and the canvas of a large sprite can
// pass it. Such work takes a persistent cell, which goes back the same way
static void *work_taken(unsigned long long bytes)
{
    void *const cell = g_platform_guard->temporary_buf_alloc(bytes, PIXEL_OWNER);
    return (cell != EMBED_NULL) ? cell : cell_taken(bytes);
}

void *pixel_cell(unsigned long long bytes)
{
    const unsigned long long whole = cell_bytes(bytes);
    return cell_cleared(cell_taken(whole), whole);
}

void *pixel_work(unsigned long long bytes)
{
    const unsigned long long whole = cell_bytes(bytes);
    return cell_cleared(work_taken(whole), whole);
}

void pixel_cell_free(void *cell)
{
    if (cell != EMBED_NULL)
    {
        g_platform_guard->buf_release(cell, PIXEL_OWNER);
    }
}

void pixel_copy(void *to, const void *from, unsigned long long bytes)
{
    if (bytes != 0ULL)
    {
        EMBED_CALL(memor.cpy, MemoriaCfg, .dst = to, .src = from, .bytes = bytes);
    }
}

void pixel_name_put(char *to, unsigned int room, const char *from)
{
    (void)EMBED_CALL(cellul.copy, CatenaFinitaCfg, .dst = to, .src = from, .cap = room);
}

// ---- the plain images ----

static PixelPlain *plain_made(unsigned int width, unsigned int height, void *(*taken)(unsigned long long bytes))
{
    if ((width == 0u) || (height == 0u) || (width > PIXEL_SIDE) || (height > (PIXEL_SIDE * 64u)))
    {
        return EMBED_NULL;
    }
    PixelPlain *const plain =
        (PixelPlain *)taken(EMBED_SIZEOF(PixelPlain) + ((unsigned long long)width * height * EMBED_SIZEOF(embed_u32)));
    if (plain != EMBED_NULL)
    {
        plain->width = width;
        plain->height = height;
    }
    return plain;
}

PixelPlain *pixel_plain_work(unsigned int width, unsigned int height)
{
    return plain_made(width, height, pixel_work);
}

PixelPlain *pixel_plain_kept(unsigned int width, unsigned int height)
{
    return plain_made(width, height, pixel_cell);
}

PixelImage *pixel_plain_filed(const PixelPlain *plain, embed_u32 empty)
{
    PixelImage *const made = (plain != EMBED_NULL) ? pixel_image_made(plain->width, plain->height, empty) : EMBED_NULL;
    for (unsigned int y = 0u; (made != EMBED_NULL) && (y < plain->height); y += 1u)
    {
        pixel_image_row_put(made, 0u, y, plain->width, plain->pixels + ((embed_word)y * plain->width));
    }
    return pixel_image_whole(made);
}

PixelPlain *pixel_plain_of(const PixelImage *image)
{
    PixelPlain *const plain = pixel_plain_work(image->width, image->height);
    for (unsigned int y = 0u; (plain != EMBED_NULL) && (y < image->height); y += 1u)
    {
        pixel_image_row_read(image, 0u, y, image->width, plain->pixels + ((embed_word)y * image->width));
    }
    return plain;
}

// ---- the blocks of an image ----

static void words_filled(embed_u32 *words, embed_word count, embed_u32 word)
{
    for (embed_word at = 0u; at < count; at += 1u)
    {
        words[at] = word;
    }
}

static embed_word block_words(const PixelImage *image)
{
    return (embed_word)image->stride * image->tall;
}

static unsigned int block_at(const PixelImage *image, unsigned int x, unsigned int y)
{
    return (((y + image->top) >> PIXEL_BLOCK_SHIFT) * image->columns) + ((x + image->left) >> PIXEL_BLOCK_SHIFT);
}

static embed_word block_place(const PixelImage *image, unsigned int x, unsigned int y)
{
    return ((embed_word)((y + image->top) & PIXEL_BLOCK_MASK) * image->stride) + ((x + image->left) & PIXEL_BLOCK_MASK);
}

static void block_free(PixelBlock *block)
{
    if (block == EMBED_NULL)
    {
        return;
    }
    block->refs -= 1u;
    if ((block->refs == 0u) && (block->whole != 0u))
    {
        spares_put(block, block);
    }
    else if (block->refs == 0u)
    {
        g_platform_guard->buf_release(block, PIXEL_OWNER);
    }
}

// The block at `at` of the image, which no other image has from here on. An empty place gets a block of its empty word.
// With no cell the image fails, and the answer is EMBED_NULL
static PixelBlock *block_own(PixelImage *image, unsigned int at)
{
    PixelBlock *const held = image->block[at];
    if ((held != EMBED_NULL) && (held->refs == 1u))
    {
        return held;
    }
    const embed_word count = block_words(image);
    const embed_word bytes = EMBED_SIZEOF(PixelBlock) + (count * EMBED_SIZEOF(embed_u32));
    const unsigned int whole = (count == ((embed_word)PIXEL_BLOCK * PIXEL_BLOCK)) ? 1u : 0u;
    PixelBlock *const spare = (whole != 0u) ? spare_taken() : EMBED_NULL;
    PixelBlock *const made = (spare != EMBED_NULL) ? spare : (PixelBlock *)cell_taken(bytes);
    if (made == EMBED_NULL)
    {
        image->failed = 1u;
        return EMBED_NULL;
    }
    made->refs = 1u;
    made->whole = whole;
    if (held != EMBED_NULL)
    {
        pixel_copy(made->words, held->words, count * EMBED_SIZEOF(embed_u32));
        block_free(held);
    }
    else
    {
        words_filled(made->words, count, image->empty);
    }
    image->block[at] = made;
    return made;
}

// ---- the images ----

typedef struct
{
    unsigned int left;
    unsigned int top;
} BlockGrid;

// 1 for an image whose blocks are whole, so that another image can have them too
static int grid_whole(const PixelImage *image)
{
    return (image->stride == PIXEL_BLOCK) && (image->tall == PIXEL_BLOCK);
}

// An image with its table in the persistent tier, or in the temporary tier where `work` is 1. Its blocks can go to an
// image that stays, and thus they are persistent. `grid` is the place of its
// first pixel in its first block, or EMBED_NULL for an image that needs no whole blocks
static PixelImage *image_taken(unsigned int width, unsigned int height, embed_u32 word, unsigned int work,
                               const BlockGrid *grid)
{
    if ((width == 0u) || (height == 0u) || (width > PIXEL_SIDE) || (height > (PIXEL_SIDE * 64u)))
    {
        return EMBED_NULL;
    }
    const unsigned int left = (grid != EMBED_NULL) ? grid->left : 0u;
    const unsigned int top = (grid != EMBED_NULL) ? grid->top : 0u;
    const unsigned int columns = (left + width + PIXEL_BLOCK_MASK) >> PIXEL_BLOCK_SHIFT;
    const unsigned int rows = (top + height + PIXEL_BLOCK_MASK) >> PIXEL_BLOCK_SHIFT;
    const unsigned long long bytes =
        EMBED_SIZEOF(PixelImage) + ((unsigned long long)columns * rows * EMBED_SIZEOF(PixelBlock *));
    PixelImage *const image = (PixelImage *)((work != 0u) ? pixel_work(bytes) : pixel_cell(bytes));
    if (image == EMBED_NULL)
    {
        return EMBED_NULL;
    }
    image->refs = 1u;
    image->width = width;
    image->height = height;
    image->columns = columns;
    image->rows = rows;
    // the blocks of an image below the side of a block have its size
    image->stride = ((grid == EMBED_NULL) && (width < PIXEL_BLOCK)) ? width : PIXEL_BLOCK;
    image->tall = ((grid == EMBED_NULL) && (height < PIXEL_BLOCK)) ? height : PIXEL_BLOCK;
    image->left = left;
    image->top = top;
    image->empty = word;
    return image;
}

PixelImage *pixel_image_made(unsigned int width, unsigned int height, embed_u32 word)
{
    return image_taken(width, height, word, 0u, EMBED_NULL);
}

PixelImage *pixel_image_work(unsigned int width, unsigned int height, embed_u32 word)
{
    return image_taken(width, height, word, 1u, EMBED_NULL);
}

PixelImage *pixel_image_held(PixelImage *image)
{
    if (image != EMBED_NULL)
    {
        image->refs += 1u;
    }
    return image;
}

void pixel_image_cleared(PixelImage *image, embed_u32 word)
{
    const unsigned int blocks = image->columns * image->rows;
    for (unsigned int at = 0u; at < blocks; at += 1u)
    {
        block_free(image->block[at]);
        image->block[at] = EMBED_NULL;
    }
    image->empty = word;
    image->failed = 0u;
}

void pixel_image_free(PixelImage *image)
{
    if (image == EMBED_NULL)
    {
        return;
    }
    image->refs -= 1u;
    if (image->refs == 0u)
    {
        pixel_image_cleared(image, 0u);
        g_platform_guard->buf_release(image, PIXEL_OWNER);
    }
}

PixelImage *pixel_image_whole(PixelImage *image)
{
    if ((image != EMBED_NULL) && (image->failed != 0u))
    {
        pixel_image_free(image);
        return EMBED_NULL;
    }
    return image;
}

unsigned long long pixel_image_bytes(const PixelImage *image)
{
    const unsigned int blocks = image->columns * image->rows;
    unsigned long long words = 0ULL;
    for (unsigned int at = 0u; at < blocks; at += 1u)
    {
        // a block that another image has too costs this one nothing
        const PixelBlock *const block = image->block[at];
        words += ((block != EMBED_NULL) && (block->refs == 1u)) ? block_words(image) : 0u;
    }
    return (words * EMBED_SIZEOF(embed_u32)) + ((unsigned long long)blocks * EMBED_SIZEOF(PixelBlock *));
}

// the copy has the blocks of the image until one of the two changes
static PixelImage *image_shared(const PixelImage *image, unsigned int work)
{
    const BlockGrid grid = {image->left, image->top};
    PixelImage *const made =
        image_taken(image->width, image->height, image->empty, work, grid_whole(image) ? &grid : EMBED_NULL);
    const unsigned int blocks = (made != EMBED_NULL) ? (made->columns * made->rows) : 0u;
    for (unsigned int at = 0u; at < blocks; at += 1u)
    {
        PixelBlock *const block = image->block[at];
        if (block != EMBED_NULL)
        {
            block->refs += 1u;
            made->block[at] = block;
        }
    }
    if ((made != EMBED_NULL) && (image->failed != 0u))
    {
        made->failed = 1u;
    }
    return pixel_image_whole(made);
}

PixelImage *pixel_image_copied(const PixelImage *image)
{
    return image_shared(image, 0u);
}

PixelImage *pixel_image_work_copied(const PixelImage *image)
{
    return image_shared(image, 1u);
}

// ---- the words ----

static int place_inside(const PixelImage *image, int x, int y)
{
    // a side of an image fits an int
    return (x >= 0) && (y >= 0) && (x < (int)image->width) && (y < (int)image->height);
}

embed_u32 pixel_image_at(const PixelImage *image, int x, int y, embed_u32 outside)
{
    if (!place_inside(image, x, y))
    {
        return outside;
    }
    // the place is inside the image, and thus no side is below 0
    const PixelBlock *const block = image->block[block_at(image, (unsigned int)x, (unsigned int)y)];
    return (block != EMBED_NULL) ? block->words[block_place(image, (unsigned int)x, (unsigned int)y)] : image->empty;
}

void pixel_image_put(PixelImage *image, int x, int y, embed_u32 word)
{
    if (!place_inside(image, x, y))
    {
        return;
    }
    const unsigned int at = block_at(image, (unsigned int)x, (unsigned int)y);
    if ((image->block[at] == EMBED_NULL) && (word == image->empty))
    {
        return;
    }
    PixelBlock *const block = block_own(image, at);
    if (block != EMBED_NULL)
    {
        block->words[block_place(image, (unsigned int)x, (unsigned int)y)] = word;
    }
}

embed_u32 *pixel_image_own_words(PixelImage *image, unsigned int x, unsigned int y, unsigned int *count)
{
    const unsigned int room = PIXEL_BLOCK - ((x + image->left) & PIXEL_BLOCK_MASK);
    const unsigned int rest = image->width - x;
    *count = (room < rest) ? room : rest;
    PixelBlock *const block = block_own(image, block_at(image, x, y));
    return (block != EMBED_NULL) ? (block->words + block_place(image, x, y)) : EMBED_NULL;
}

const embed_u32 *pixel_image_words(const PixelImage *image, unsigned int x, unsigned int y, unsigned int *count)
{
    const unsigned int room = PIXEL_BLOCK - ((x + image->left) & PIXEL_BLOCK_MASK);
    const unsigned int rest = image->width - x;
    *count = (room < rest) ? room : rest;
    const PixelBlock *const block = image->block[block_at(image, x, y)];
    return (block != EMBED_NULL) ? (block->words + block_place(image, x, y)) : EMBED_NULL;
}

void pixel_image_row_read(const PixelImage *image, unsigned int x, unsigned int y, unsigned int count, embed_u32 *to)
{
    for (unsigned int at = 0u; at < count;)
    {
        unsigned int run = 0u;
        const embed_u32 *const words = pixel_image_words(image, x + at, y, &run);
        run = (run < (count - at)) ? run : (count - at);
        if (words != EMBED_NULL)
        {
            pixel_copy(to + at, words, run * EMBED_SIZEOF(embed_u32));
        }
        else
        {
            words_filled(to + at, run, image->empty);
        }
        at += run;
    }
}

void pixel_image_row_put(PixelImage *image, unsigned int x, unsigned int y, unsigned int count, const embed_u32 *from)
{
    for (unsigned int at = 0u; at < count;)
    {
        const unsigned int room = PIXEL_BLOCK - ((x + at + image->left) & PIXEL_BLOCK_MASK);
        const unsigned int run = (room < (count - at)) ? room : (count - at);
        const unsigned int place = block_at(image, x + at, y);
        embed_u32 unlike = (image->block[place] != EMBED_NULL) ? 1u : 0u;
        for (unsigned int word = 0u; (unlike == 0u) && (word < run); word += 1u)
        {
            unlike = from[at + word] ^ image->empty;
        }
        PixelBlock *const block = (unlike != 0u) ? block_own(image, place) : EMBED_NULL;
        if (block != EMBED_NULL)
        {
            pixel_copy(block->words + block_place(image, x + at, y), from + at, run * EMBED_SIZEOF(embed_u32));
        }
        at += run;
    }
}

// ---- the blocks in turn ----

unsigned int pixel_image_blocks(const PixelImage *image)
{
    return image->columns * image->rows;
}

const embed_u32 *pixel_image_block(const PixelImage *image, unsigned int at, Rect *place)
{
    // a side of an image fits an int
    const int left = (int)((at % image->columns) << PIXEL_BLOCK_SHIFT) - (int)image->left;
    const int top = (int)((at / image->columns) << PIXEL_BLOCK_SHIFT) - (int)image->top;
    const Rect whole = {left, top, (int)image->stride, (int)image->tall};
    *place = pixel_rect_met(whole, (Rect){0, 0, (int)image->width, (int)image->height});
    // the first pixel of the place, which is not the first of the block where the image begins inside it
    const embed_word from = ((embed_word)(place->y - top) * image->stride) + (embed_word)(place->x - left);
    return (image->block[at] != EMBED_NULL) ? (image->block[at]->words + from) : EMBED_NULL;
}

const embed_u32 *pixel_image_block_round(const PixelImage *image, int x, int y, Rect *place)
{
    return pixel_image_block(image, block_at(image, (unsigned int)x, (unsigned int)y), place);
}

int pixel_image_empty_run(const PixelImage *image, int x, int y, int reach, int *run)
{
    Rect place;
    const int here = pixel_image_block_round(image, x, y, &place) == EMBED_NULL;
    *run = (place.x + place.width) - x;
    return here && !pixel_image_occupied(image, (Rect){x - reach, y - reach, *run + (2 * reach), 1 + (2 * reach)});
}

int pixel_image_occupied(const PixelImage *image, Rect part)
{
    const Rect met = pixel_rect_met(part, (Rect){0, 0, (int)image->width, (int)image->height});
    if (met.width == 0)
    {
        return 0;
    }
    // the part is inside the image, and thus no place is below 0
    const unsigned int first = block_at(image, (unsigned int)met.x, (unsigned int)met.y);
    const unsigned int last =
        block_at(image, (unsigned int)(met.x + met.width - 1), (unsigned int)(met.y + met.height - 1));
    const unsigned int across = (last % image->columns) - (first % image->columns);
    for (unsigned int row = first; row <= last; row += image->columns)
    {
        for (unsigned int at = row; at <= (row + across); at += 1u)
        {
            if (image->block[at] != EMBED_NULL)
            {
                return 1;
            }
        }
    }
    return 0;
}

// A run over the blocks of an image. Equal pixels often are one block at many places, and a run makes one new block of
// them too. `from` and `beside` are the blocks of the last run, and `made` is the block that it made
typedef struct
{
    const PixelBlock *from;
    const PixelBlock *beside;
    PixelBlock *made;
    embed_u32 empty;
} BlockRun;

// The block at `at` given to the image as the last run made it. 1, or 0 where its pixels are others
static int block_run_again(PixelImage *image, unsigned int at, const PixelBlock *beside, const BlockRun *last)
{
    if ((last->from == EMBED_NULL) && (last->beside == EMBED_NULL))
    {
        return 0;
    }
    if ((image->block[at] != last->from) || (beside != last->beside))
    {
        return 0;
    }
    if (last->made != EMBED_NULL)
    {
        last->made->refs += 1u;
    }
    block_free(image->block[at]);
    image->block[at] = last->made;
    return 1;
}

// The block at `at` after a run made `block` of `held`. A block that is as before stays the one that the images have,
// and a block of empty pixels goes away. `held` has one reference more than its images, or is EMBED_NULL
static void block_run_ended(PixelImage *image, unsigned int at, PixelBlock *held, const PixelBlock *beside,
                            BlockRun *last)
{
    const PixelBlock *const block = image->block[at];
    const embed_word count = block_words(image);
    embed_u32 occupied = 0u;
    for (embed_word word = 0u; word < count; word += 1u)
    {
        occupied |= block->words[word] ^ last->empty;
    }
    embed_u32 changed = (held != EMBED_NULL) ? 0u : 1u;
    for (embed_word word = 0u; (changed == 0u) && (word < count); word += PIXEL_BLOCK)
    {
        const embed_word end = ((word + PIXEL_BLOCK) < count) ? (word + PIXEL_BLOCK) : count;
        for (embed_word one = word; one < end; one += 1u)
        {
            changed |= block->words[one] ^ held->words[one];
        }
    }
    if (occupied == 0u)
    {
        block_free(image->block[at]);
        image->block[at] = EMBED_NULL;
    }
    else if (changed == 0u)
    {
        block_free(image->block[at]);
        held->refs += 1u;
        image->block[at] = held;
    }
    last->from = held;
    last->beside = beside;
    last->made = image->block[at];
    block_free(held);
}

// the block at `at` for a run to write into, with `held` for block_run_ended, or EMBED_NULL
static PixelBlock *block_run_begun(PixelImage *image, unsigned int at, PixelBlock **held)
{
    *held = image->block[at];
    if (*held != EMBED_NULL)
    {
        (*held)->refs += 1u;
    }
    PixelBlock *const block = block_own(image, at);
    if (block == EMBED_NULL)
    {
        block_free(*held);
    }
    return block;
}

void pixel_image_mapped(PixelImage *image, PixelWordsRun run, void *context)
{
    const unsigned int blocks = pixel_image_blocks(image);
    // the empty pixels change with their one word
    BlockRun last = {.empty = image->empty};
    run(context, &last.empty, 1u);
    for (unsigned int at = 0u; at < blocks; at += 1u)
    {
        if ((image->block[at] == EMBED_NULL) || block_run_again(image, at, EMBED_NULL, &last))
        {
            continue;
        }
        PixelBlock *held = EMBED_NULL;
        PixelBlock *const block = block_run_begun(image, at, &held);
        if (block != EMBED_NULL)
        {
            run(context, block->words, (unsigned int)block_words(image));
            block_run_ended(image, at, held, EMBED_NULL, &last);
        }
    }
    image->empty = last.empty;
}

// 1 where a block of one image has the pixels of the block at the same place of the other
static int grids_same(const PixelImage *one, const PixelImage *other)
{
    return (one->left == other->left) && (one->top == other->top) && (one->stride == other->stride) &&
           (one->tall == other->tall);
}

// the image as work with its pixels in blocks as those of `as`, or EMBED_NULL
static PixelImage *image_regridded(const PixelImage *image, const PixelImage *as)
{
    const BlockGrid grid = {as->left, as->top};
    PixelImage *const made =
        image_taken(image->width, image->height, image->empty, 1u, grid_whole(as) ? &grid : EMBED_NULL);
    if (made != EMBED_NULL)
    {
        pixel_image_laid(made, 0, 0, image);
    }
    return pixel_image_whole(made);
}

void pixel_image_joined(PixelImage *image, const PixelImage *other, PixelWordsJoin run, void *context)
{
    if (!grids_same(image, other))
    {
        PixelImage *const lined = image_regridded(other, image);
        if (lined == EMBED_NULL)
        {
            image->failed = 1u;
            return;
        }
        pixel_image_joined(image, lined, run, context);
        pixel_image_free(lined);
        return;
    }
    const unsigned int blocks = pixel_image_blocks(image);
    embed_u32 rest[PIXEL_BLOCK];
    words_filled(rest, PIXEL_BLOCK, other->empty);
    // the pixels that are empty in both change with one word
    BlockRun last = {.empty = image->empty};
    run(context, &last.empty, rest, 1u);
    for (unsigned int at = 0u; at < blocks; at += 1u)
    {
        const PixelBlock *const beside = other->block[at];
        if (((image->block[at] == EMBED_NULL) && (beside == EMBED_NULL)) || block_run_again(image, at, beside, &last))
        {
            continue;
        }
        PixelBlock *held = EMBED_NULL;
        PixelBlock *const block = block_run_begun(image, at, &held);
        for (unsigned int row = 0u; (block != EMBED_NULL) && (row < image->tall); row += 1u)
        {
            const embed_word from = (embed_word)row * image->stride;
            run(context, block->words + from, (beside != EMBED_NULL) ? (beside->words + from) : rest, image->stride);
        }
        if (block != EMBED_NULL)
        {
            block_run_ended(image, at, held, beside, &last);
        }
    }
    image->empty = last.empty;
}

int pixel_image_equal(const PixelImage *one, const PixelImage *other)
{
    if (one == other)
    {
        return 1;
    }
    if ((one == EMBED_NULL) || (other == EMBED_NULL) || (one->width != other->width) || (one->height != other->height))
    {
        return 0;
    }
    PixelImage *const lined = grids_same(one, other) ? EMBED_NULL : image_regridded(other, one);
    const PixelImage *const beside = (lined != EMBED_NULL) ? lined : other;
    const unsigned int blocks = pixel_image_blocks(one);
    int same = grids_same(one, beside);
    for (unsigned int at = 0u; same && (at < blocks); at += 1u)
    {
        Rect place;
        const embed_u32 *const here = pixel_image_block(one, at, &place);
        const embed_u32 *const there = pixel_image_block(beside, at, &place);
        embed_u32 unlike = 0u;
        for (int y = 0; (here != there) && (unlike == 0u) && (y < place.height); y += 1)
        {
            for (int x = 0; x < place.width; x += 1)
            {
                const embed_word word = ((embed_word)y * one->stride) + (embed_word)x;
                unlike |= ((here != EMBED_NULL) ? here[word] : one->empty) ^
                          ((there != EMBED_NULL) ? there[word] : beside->empty);
            }
        }
        same = (unlike == 0u) && ((here != there) || (here != EMBED_NULL) || (one->empty == beside->empty));
    }
    pixel_image_free(lined);
    return same;
}

unsigned int pixel_image_check(const PixelImage *image)
{
    const unsigned int blocks = pixel_image_blocks(image);
    unsigned int check = 0u;
    for (unsigned int at = 0u; at < blocks; at += 1u)
    {
        const PixelBlock *const block = image->block[at];
        const embed_word count = (block != EMBED_NULL) ? block_words(image) : 0u;
        embed_u32 unlike = 0u;
        for (embed_word word = 0u; word < count; word += 1u)
        {
            unlike |= block->words[word] ^ image->empty;
        }
        if (unlike != 0u)
        {
            // Explicit cast reads the words as bytes, and the other keeps the 32 bits that the checksum has
            const unsigned int words = (unsigned int)zip_crc32((const unsigned char *)block->words,
                                                               (unsigned long long)count * EMBED_SIZEOF(embed_u32));
            // the place of the block turns its checksum, so that two blocks that change places give another whole
            check = ((check << 5u) | (check >> 27u)) ^ (words + (at * 0x9e3779b9u));
        }
    }
    return check;
}

Rect pixel_image_bounds(const PixelImage *image, embed_u32 clear)
{
    Rect box = {0, 0, 0, 0};
    const unsigned int blocks = pixel_image_blocks(image);
    for (unsigned int at = 0u; at < blocks; at += 1u)
    {
        Rect place;
        const embed_u32 *const words = pixel_image_block(image, at, &place);
        if (words == EMBED_NULL)
        {
            box = (image->empty != clear) ? pixel_rect_joined(box, place) : box;
            continue;
        }
        for (int y = 0; y < place.height; y += 1)
        {
            const embed_u32 *const row = words + ((embed_word)y * image->stride);
            int first = 0;
            int last = place.width - 1;
            while ((first <= last) && (row[first] == clear))
            {
                first += 1;
            }
            while ((last > first) && (row[last] == clear))
            {
                last -= 1;
            }
            if (first <= last)
            {
                box = pixel_rect_joined(box, (Rect){place.x + first, place.y + y, last - first + 1, 1});
            }
        }
    }
    return box;
}

void pixel_image_filled(PixelImage *image, Rect part, embed_u32 word)
{
    const Rect met = pixel_rect_met(part, (Rect){0, 0, (int)image->width, (int)image->height});
    if ((met.width == (int)image->width) && (met.height == (int)image->height))
    {
        pixel_image_cleared(image, word);
        return;
    }
    embed_u32 words[PIXEL_BLOCK];
    words_filled(words, PIXEL_BLOCK, word);
    // the blocks inside the part are one block
    PixelBlock *whole = EMBED_NULL;
    const unsigned int blocks = (met.width > 0) ? pixel_image_blocks(image) : 0u;
    // the part is inside the image, and thus no place is below 0
    const unsigned int first =
        (blocks != 0u) ? ((((unsigned int)met.y + image->top) >> PIXEL_BLOCK_SHIFT) * image->columns) : 0u;
    for (unsigned int at = first; at < blocks; at += 1u)
    {
        Rect place;
        (void)pixel_image_block(image, at, &place);
        const Rect piece = pixel_rect_met(place, met);
        if (place.y >= (met.y + met.height))
        {
            break;
        }
        if ((piece.width == (int)PIXEL_BLOCK) && (piece.height == (int)PIXEL_BLOCK))
        {
            block_free(image->block[at]);
            image->block[at] = whole;
            if (word == image->empty)
            {
                continue;
            }
            if (whole != EMBED_NULL)
            {
                whole->refs += 1u;
                continue;
            }
            whole = block_own(image, at);
            if (whole != EMBED_NULL)
            {
                words_filled(whole->words, block_words(image), word);
            }
            continue;
        }
        for (int y = piece.y; y < (piece.y + piece.height); y += 1)
        {
            pixel_image_row_put(image, (unsigned int)piece.x, (unsigned int)y, (unsigned int)piece.width, words);
        }
    }
}

void pixel_image_block_filled(PixelImage *image, Rect place, embed_u32 word, PixelBlockFilled *filled)
{
    const int full = (place.width == (int)PIXEL_BLOCK) && (place.height == (int)PIXEL_BLOCK);
    if (!full || (filled->some == 0))
    {
        pixel_image_filled(image, place, word);
        *filled = full ? (PixelBlockFilled){1, place.x, place.y} : *filled;
        return;
    }
    // the place is inside the image, and thus no side of it is below 0
    const unsigned int to = block_at(image, (unsigned int)place.x, (unsigned int)place.y);
    PixelBlock *const from = image->block[block_at(image, (unsigned int)filled->x, (unsigned int)filled->y)];
    if (from != EMBED_NULL)
    {
        from->refs += 1u;
    }
    block_free(image->block[to]);
    image->block[to] = from;
}

// 1 where the words of the block outside the pixels `met` of its image are all empty. `corner` is the first pixel of
// the block in the image
static int block_plain(const PixelImage *image, const PixelBlock *block, Rect corner, Rect met)
{
    // the overlap is inside the block, and thus no place is below 0
    const embed_word left = (embed_word)(met.x - corner.x);
    const embed_word right = left + (embed_word)met.width;
    embed_u32 unlike = 0u;
    for (int y = 0; (unlike == 0u) && (y < corner.height); y += 1)
    {
        const int inside = ((corner.y + y) >= met.y) && ((corner.y + y) < (met.y + met.height));
        const embed_u32 *const row = block->words + ((embed_word)y * PIXEL_BLOCK);
        const embed_word first = inside ? left : PIXEL_BLOCK;
        for (embed_word x = 0u; x < first; x += 1u)
        {
            unlike |= row[x] ^ image->empty;
        }
        for (embed_word x = inside ? right : PIXEL_BLOCK; x < PIXEL_BLOCK; x += 1u)
        {
            unlike |= row[x] ^ image->empty;
        }
    }
    return unlike == 0u;
}

// The block `at` of `from` given to `to`, which has it at the same place of its grid. The pixels `met` of `from` are
// those inside `to`. 1, or 0 where the words have to go one by one. The words of a block outside its image are empty,
// and thus a block that has others there does not go
static int block_shared(PixelImage *to, int x, int y, const PixelImage *from, unsigned int at, Rect met)
{
    PixelBlock *const block = from->block[at];
    const int side = (int)PIXEL_BLOCK;
    const Rect corner = {(int)((at % from->columns) << PIXEL_BLOCK_SHIFT) - (int)from->left,
                         (int)((at / from->columns) << PIXEL_BLOCK_SHIFT) - (int)from->top, side, side};
    const int across = corner.x + x + (int)to->left;
    const int down = corner.y + y + (int)to->top;
    if (!grid_whole(from) || !grid_whole(to) || (((unsigned int)across & PIXEL_BLOCK_MASK) != 0u) ||
        (((unsigned int)down & PIXEL_BLOCK_MASK) != 0u) || (from->empty != to->empty))
    {
        return 0;
    }
    // the overlap is inside `to`, and thus so is its block
    const unsigned int put = block_at(to, (unsigned int)(met.x + x), (unsigned int)(met.y + y));
    Rect under;
    (void)pixel_image_block(to, put, &under);
    const int covers = (under.width == met.width) && (under.height == met.height);
    // all pixels of the block that `from` has go, and the words outside `from` are empty
    Rect place;
    (void)pixel_image_block(from, at, &place);
    const int whole = (met.width == place.width) && (met.height == place.height);
    if (((to->block[put] != EMBED_NULL) && !covers) || (!whole && !block_plain(from, block, corner, met)))
    {
        return 0;
    }
    block->refs += 1u;
    block_free(to->block[put]);
    to->block[put] = block;
    return 1;
}

void pixel_image_laid(PixelImage *to, int x, int y, const PixelImage *from)
{
    const Rect sides = {-x, -y, (int)to->width, (int)to->height};
    const unsigned int blocks = pixel_image_blocks(from);
    for (unsigned int at = 0u; at < blocks; at += 1u)
    {
        Rect place;
        const embed_u32 *const words = pixel_image_block(from, at, &place);
        const Rect met = pixel_rect_met(place, sides);
        if (words == EMBED_NULL)
        {
            // empty on empty stays, where the place under it is empty too
            const Rect under = {met.x + x, met.y + y, met.width, met.height};
            if ((met.width != 0) && ((from->empty != to->empty) || pixel_image_occupied(to, under)))
            {
                pixel_image_filled(to, under, from->empty);
            }
            continue;
        }
        const int shared = (met.width != 0) && block_shared(to, x, y, from, at, met);
        for (int row = met.y; !shared && (row < (met.y + met.height)); row += 1)
        {
            // the overlap is inside both images, and thus no place is below 0
            pixel_image_row_put(to, (unsigned int)(met.x + x), (unsigned int)(row + y), (unsigned int)met.width,
                                words + ((embed_word)(row - place.y) * from->stride) + (embed_word)(met.x - place.x));
        }
    }
}

void pixel_image_again(PixelImage *to, const PixelImage *from, Rect part)
{
    const unsigned int blocks = pixel_image_blocks(to);
    for (unsigned int at = 0u; at < blocks; at += 1u)
    {
        Rect place;
        (void)pixel_image_block(to, at, &place);
        if ((to->block[at] == from->block[at]) || (pixel_rect_met(place, part).width == 0))
        {
            continue;
        }
        block_free(to->block[at]);
        to->block[at] = from->block[at];
        if (to->block[at] != EMBED_NULL)
        {
            to->block[at]->refs += 1u;
        }
    }
    // a fill of the whole canvas changes the word of the empty pixels, and it is a part of the whole then
    to->empty = from->empty;
}

// ---- the images made of others ----

static PixelImage *part_taken(const PixelImage *image, Rect part, embed_u32 outside, unsigned int work)
{
    if ((part.width <= 0) || (part.height <= 0) || (image->failed != 0u))
    {
        return EMBED_NULL;
    }
    const Rect met = pixel_rect_met(part, (Rect){0, 0, (int)image->width, (int)image->height});
    const int inside = (met.width == part.width) && (met.height == part.height);
    if (inside && (part.width == (int)image->width) && (part.height == (int)image->height))
    {
        return image_shared(image, work);
    }
    // The blocks of the part stay those of the image. A small part takes a cell of its own size, which costs less than
    // a block. The sides of a part are above 0 here, and the low bits of a place below 0 are those of its block too
    const BlockGrid grid = {(image->left + (unsigned int)part.x) & PIXEL_BLOCK_MASK,
                            (image->top + (unsigned int)part.y) & PIXEL_BLOCK_MASK};
    const int small = (part.width <= PART_SMALL) && (part.height <= PART_SMALL);
    // a part inside the image keeps its empty pixels empty
    PixelImage *const made =
        image_taken((unsigned int)part.width, (unsigned int)part.height, inside ? image->empty : outside, work,
                    (grid_whole(image) && !small) ? &grid : EMBED_NULL);
    if (made != EMBED_NULL)
    {
        pixel_image_laid(made, -part.x, -part.y, image);
    }
    return pixel_image_whole(made);
}

PixelImage *pixel_image_part(const PixelImage *image, Rect part, embed_u32 outside)
{
    return part_taken(image, part, outside, 0u);
}

PixelImage *pixel_image_work_part(const PixelImage *image, Rect part, embed_u32 outside)
{
    return part_taken(image, part, outside, 1u);
}

// The image after `quarters` quarters of a turn clockwise, and then its flips. Each occupied pixel goes to its place
static PixelImage *image_moved(const PixelImage *image, unsigned int quarters, int across, int down)
{
    const int width = (int)image->width;
    const int height = (int)image->height;
    const int sideways = (quarters & 1u) != 0u;
    PixelImage *const made = pixel_image_made(sideways ? image->height : image->width,
                                              sideways ? image->width : image->height, image->empty);
    const unsigned int blocks = (made != EMBED_NULL) ? pixel_image_blocks(image) : 0u;
    for (unsigned int at = 0u; at < blocks; at += 1u)
    {
        Rect place;
        const embed_u32 *const words = pixel_image_block(image, at, &place);
        for (int row = 0; (words != EMBED_NULL) && (row < place.height); row += 1)
        {
            for (int column = 0; column < place.width; column += 1)
            {
                const int x = place.x + column;
                const int y = place.y + row;
                const int turned_x = (quarters == 1u) ? (height - 1 - y) : ((quarters == 3u) ? y : x);
                const int turned_y = (quarters == 1u) ? x : ((quarters == 3u) ? (width - 1 - x) : y);
                pixel_image_put(made, across ? ((int)made->width - 1 - turned_x) : turned_x,
                                down ? ((int)made->height - 1 - turned_y) : turned_y,
                                words[((embed_word)row * image->stride) + (embed_word)column]);
            }
        }
    }
    return pixel_image_whole(made);
}

PixelImage *pixel_image_flipped(const PixelImage *image, int across, int down)
{
    return image_moved(image, 0u, across, down);
}

PixelImage *pixel_image_turned(const PixelImage *image, unsigned int quarters)
{
    const unsigned int turn = quarters & 3u;
    if (turn == 0u)
    {
        return pixel_image_copied(image);
    }
    return (turn == 2u) ? pixel_image_flipped(image, 1, 1) : image_moved(image, turn, 0, 0);
}

Rect pixel_rect_joined(Rect one, Rect other)
{
    if ((one.width <= 0) || (one.height <= 0))
    {
        return other;
    }
    if ((other.width <= 0) || (other.height <= 0))
    {
        return one;
    }
    const int left = (one.x < other.x) ? one.x : other.x;
    const int top = (one.y < other.y) ? one.y : other.y;
    const int one_right = one.x + one.width;
    const int other_right = other.x + other.width;
    const int one_bottom = one.y + one.height;
    const int other_bottom = other.y + other.height;
    return (Rect){left, top, ((one_right > other_right) ? one_right : other_right) - left,
                  ((one_bottom > other_bottom) ? one_bottom : other_bottom) - top};
}

Rect pixel_rect_met(Rect one, Rect other)
{
    const int left = (one.x > other.x) ? one.x : other.x;
    const int top = (one.y > other.y) ? one.y : other.y;
    const int one_right = one.x + one.width;
    const int other_right = other.x + other.width;
    const int one_bottom = one.y + one.height;
    const int other_bottom = other.y + other.height;
    const int right = (one_right < other_right) ? one_right : other_right;
    const int bottom = (one_bottom < other_bottom) ? one_bottom : other_bottom;
    const int empty = (right <= left) || (bottom <= top);
    return empty ? (Rect){0, 0, 0, 0} : (Rect){left, top, right - left, bottom - top};
}
