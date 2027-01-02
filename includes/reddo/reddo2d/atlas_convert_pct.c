// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// atlas_convert_pct.c: the text of a compact atlas of Phaser 4 as the text of a JSON atlas with a texture for each
// page. The conversion of atlas_convert.c then makes the atlas for a game from it.
//
// The reader of Phaser, `PCTDecode.js`, gives what each line means. The images of a block stand in rows, each with the
// padding of its page on all sides. A name can have a folder by its place before a `/`, and an end by its number after
// a `~`. `walk#1-4` is four names, and `walk#01-04` has numbers of two digits.
//
// The images of a page go out together. An alias is the image of its name once more, under each of its other names
#include "atlas_convert_internal.h"
#include "cellularum_laboro/cellularum_laboro.h"
#include "memoria_operor/memoria_operor.h"

// the bytes of a name at most, and the pages and the folders of an atlas at most
#define PCT_NAME 1024u
#define PCT_PAGES 256u
#define PCT_FOLDERS 1024u
// the greatest number of an image in a run
#define PCT_RUN 1.0e6
// the names that one atlas gives at most, a bound for the runs of a damaged file
#define PCT_IMAGES 1000000u

// the numbers of an image, a block or a page, in the order of their keys
#define PCT_X 0u
#define PCT_Y 1u
#define PCT_WIDTH 2u
#define PCT_HEIGHT 3u
#define PCT_SOURCE_WIDTH 4u
#define PCT_SOURCE_HEIGHT 5u
#define PCT_TRIM_X 6u
#define PCT_TRIM_Y 7u
#define PCT_COLUMNS 8u
#define PCT_PADDING 9u
#define PCT_PAGE 10u
#define PCT_NUMBERS 11u

// A page: its image, its size and its padding
typedef struct
{
    StatementWord image;
    double width;
    double height;
    double padding;
} PctPage;

// A walk over the images of the text. `out` takes the images of the page `page`. With EMBED_NULL for `out` the walk
// looks for the image of the name `wanted` and puts it into `found`, whose page goes into `found_page`
typedef struct
{
    const Reddo2dAtlasConvertCfg *args;
    PctPage pages[PCT_PAGES];
    unsigned int pages_count;
    StatementWord folders[PCT_FOLDERS];
    unsigned int folders_count;
    unsigned int line;
} PctAtlas;
typedef struct
{
    const PctAtlas *atlas;
    VerbaLinea *out;
    unsigned int page;
    StatementWord wanted;
    AtlasImage found;
    unsigned int found_page;
    int is_found;
    unsigned int images;
    unsigned int line;
} PctWalk;

// the images of one statement: the image whose name and place change, and the block of its places
typedef struct
{
    AtlasImage image;
    unsigned int page;
    unsigned int columns;
    double across;
    double down;
    double x;
    double y;
    unsigned int count;
} PctImages;

// the bytes of `word` from `at` on that are of `set`, or with `other` those that are not
static unsigned int pct_span(StatementWord word, unsigned int at, const char *set, int other)
{
    const char *const from = word.text + at;
    const embed_word left = word.length - at;
    // the span lies inside the word
    return (unsigned int)(other ? EMBED_CALL(cellul.span_not, CatenaFinitaCfg, .src = from, .cap = left, .other = set)
                                : EMBED_CALL(cellul.span, CatenaFinitaCfg, .src = from, .cap = left, .other = set));
}

static int pct_same(StatementWord one, StatementWord other)
{
    return (one.length == other.length) &&
           (EMBED_CALL(memor.cmp, MemoriaCfg, .src = one.text, .other = other.text, .bytes = one.length) == 0);
}

// The end of an image file by the number after a `~` at the end of `word`, which goes from the word. An empty text is
// none
static const char *pct_end_taken(StatementWord *word)
{
    static const char *const s_ends[] = {"", ".png", ".webp", ".jpg", ".jpeg", ".gif"};
    const int marked = (word->length > 1u) && (word->text[word->length - 2u] == '~') &&
                       (word->text[word->length - 1u] >= '1') && (word->text[word->length - 1u] <= '5');
    // the byte is from 1 to 5
    const unsigned int end = marked ? (unsigned int)(word->text[word->length - 1u] - '0') : 0u;
    word->length -= marked ? 2u : 0u;
    return s_ends[end];
}

// The whole name of `word` with the number `digits` after it, into `name` of PCT_NAME bytes. `end` is the end of an
// image file for a name with none of its own. The answer is its length, or 0 for a name past its bound or with no such
// folder
static unsigned int pct_name_made(const PctAtlas *atlas, StatementWord word, StatementWord digits, const char *end,
                                  char *name)
{
    StatementWord own = word;
    // a run has its number after the word, and the word then has no end of its own
    const char *const last = (digits.length == 0u) ? pct_end_taken(&own) : "";
    const unsigned int folder = pct_span(own, 0u, "0123456789", 0);
    const int held = (folder != 0u) && (folder < own.length) && (own.text[folder] == '/');
    double place = 0.0;
    VerbaLinea line = mmgr_line_over(name, PCT_NAME);
    if (held)
    {
        if ((statement_number((StatementWord){own.text, folder}, &place) != REDDO2D_READ) ||
            (place >= (double)atlas->folders_count))
        {
            return 0u;
        }
        // the place is below the count of the folders
        const StatementWord *const in = &atlas->folders[(unsigned int)place];
        (void)mmgr_line_put_n(&line, in->text, in->length);
        mmgr_line_put(&line, (in->length != 0u) ? "/" : "");
        own = (StatementWord){own.text + folder + 1u, own.length - folder - 1u};
    }
    (void)mmgr_line_put_n(&line, own.text, own.length);
    (void)mmgr_line_put_n(&line, digits.text, digits.length);
    mmgr_line_put(&line, (last[0] != '\0') ? last : end);
    // the name is below PCT_NAME, its bound
    const unsigned int length = (unsigned int)statement_put_bytes(&line);
    return (mmgr_line_finish(&line) != 0u) ? length : 0u;
}

// The next image of `images` under the name `word` with the number `digits`. The answer is REDDO2D_READ, or a refusal
static unsigned int pct_image_put(PctWalk *walk, PctImages *images, StatementWord word, StatementWord digits,
                                  const char *end)
{
    char name[PCT_NAME];
    const unsigned int length = pct_name_made(walk->atlas, word, digits, end, name);
    AtlasImage image = images->image;
    image.name = (StatementWord){name, length};
    image.x = images->x + ((double)(images->count % images->columns) * images->across);
    image.y = images->y + ((double)(images->count / images->columns) * images->down);
    images->count += 1u;
    walk->images += 1u;
    if ((length == 0u) || (walk->images > PCT_IMAGES))
    {
        return (length == 0u) ? REDDO2D_NAME_UNKNOWN : REDDO2D_TABLE_FULL;
    }
    if (walk->out == EMBED_NULL)
    {
        // a later image of one name takes the place of the one before it
        if (pct_same(image.name, walk->wanted))
        {
            walk->found = image;
            walk->found.name = walk->wanted;
            walk->found_page = images->page;
            walk->is_found = 1;
        }
        return REDDO2D_READ;
    }
    return (images->page == walk->page) ? atlas_image_put(walk->out, &image) : REDDO2D_READ;
}

// The run `word` of names, whose `#` is at `mark`, as the next images. The answer is REDDO2D_READ, or a refusal
static unsigned int pct_run_put(PctWalk *walk, PctImages *images, StatementWord word, unsigned int mark,
                                const char *end)
{
    const StatementWord name = {word.text, mark};
    const StatementWord range = {word.text + mark + 1u, word.length - mark - 1u};
    const unsigned int dash = pct_span(range, 0u, "-", 1);
    const StatementWord from = {range.text, dash};
    const StatementWord to = {range.text + dash + 1u, (dash < range.length) ? (range.length - dash - 1u) : 0u};
    double first = 0.0;
    double last = 0.0;
    unsigned int answer = (dash < range.length) ? statement_number(from, &first) : REDDO2D_NUMBER;
    answer = (answer == REDDO2D_READ) ? statement_number(to, &last) : answer;
    const int held = (answer == REDDO2D_READ) && (first >= 0.0) && (last <= PCT_RUN) && (first <= PCT_RUN);
    if (!held)
    {
        return (answer != REDDO2D_READ) ? answer : REDDO2D_RANGE;
    }
    // a first number with a 0 before it gives the count of the digits of each one
    const unsigned int digits = ((from.length > 1u) && (from.text[0] == '0')) ? from.length : 1u;
    // the bound above holds both numbers inside an unsigned int
    for (unsigned int at = (unsigned int)first; (answer == REDDO2D_READ) && (at <= (unsigned int)last); at += 1u)
    {
        char number[32];
        VerbaLinea line = mmgr_line_over(number, EMBED_SIZEOF(number));
        mmgr_line_decimal(&line, at, (digits < 24u) ? digits : 24u);
        const unsigned int length = (unsigned int)statement_put_bytes(&line);
        (void)mmgr_line_finish(&line);
        answer = pct_image_put(walk, images, name, (StatementWord){number, length}, end);
    }
    return answer;
}

// the names `names` with commas between them as the next images: the answer
static unsigned int pct_names_put(PctWalk *walk, PctImages *images, StatementWord names)
{
    StatementWord line = names;
    const char *const end = pct_end_taken(&line);
    unsigned int answer = REDDO2D_READ;
    unsigned int at = 0u;
    while ((answer == REDDO2D_READ) && (at <= line.length))
    {
        const unsigned int length = pct_span(line, at, ",", 1);
        const StatementWord word = {line.text + at, length};
        const unsigned int mark = pct_span(word, 0u, "#", 1);
        answer = (mark < length) ? pct_run_put(walk, images, word, mark, end)
                                 : pct_image_put(walk, images, word, (StatementWord){"", 0u}, end);
        at += length + 1u;
    }
    return answer;
}

// the numbers of the `count` words `words` into `numbers`, each 0 where the statement has none: the answer
static unsigned int pct_numbers_read(const StatementWord *words, unsigned int count, double *numbers)
{
    static const char *const s_keys[PCT_NUMBERS] = {
        "x", "y", "width", "height", "sourceWidth", "sourceHeight", "trimX", "trimY", "columns", "padding", "page"};
    static const StatementWords s_words = {s_keys, PCT_NUMBERS};
    unsigned int answer = REDDO2D_READ;
    EMBED_CALL(memor.set, MemoriaCfg, .dst = numbers, .val = 0, .bytes = PCT_NUMBERS * EMBED_SIZEOF(double));
    for (unsigned int at = 1u; (answer == REDDO2D_READ) && ((at + 1u) < count); at += 2u)
    {
        unsigned int code = 0u;
        const int number = statement_code(words[at], &s_words, &code) == REDDO2D_READ;
        answer = number ? statement_number(words[at + 1u], &numbers[code]) : REDDO2D_READ;
    }
    return answer;
}

// the value of the key `key` of the `count` words `words`, an empty word for none
static StatementWord pct_key(const StatementWord *words, unsigned int count, const char *key)
{
    StatementWord value = {"", 0u};
    for (unsigned int at = 1u; (at + 1u) < count; at += 2u)
    {
        value = statement_word_is(words[at], key) ? words[at + 1u] : value;
    }
    return value;
}

// The images of the statement `block` or `sprite` of the `count` words `words` on the page `page`: the answer
static unsigned int pct_images_put(PctWalk *walk, const StatementWord *words, unsigned int count, unsigned int page)
{
    double numbers[PCT_NUMBERS];
    const int block = statement_word_is(words[0], "block");
    unsigned int answer = pct_numbers_read(words, count, numbers);
    answer = ((answer == REDDO2D_READ) && (page >= walk->atlas->pages_count)) ? REDDO2D_NAME_UNKNOWN : answer;
    answer =
        ((answer == REDDO2D_READ) && block && !((numbers[PCT_COLUMNS] >= 1.0) && (numbers[PCT_COLUMNS] <= PCT_RUN)))
            ? REDDO2D_RANGE
            : answer;
    if (answer != REDDO2D_READ)
    {
        return answer;
    }
    const double padding = block ? walk->atlas->pages[page].padding : 0.0;
    const int trimmed =
        block ? (numbers[PCT_SOURCE_WIDTH] > 0.0) : statement_word_is(pct_key(words, count, "trimmed"), "true");
    PctImages images = {.page = page,
                        // the range above holds the columns inside an unsigned int
                        .columns = block ? (unsigned int)numbers[PCT_COLUMNS] : 1u,
                        .across = numbers[PCT_WIDTH] + (2.0 * padding),
                        .down = numbers[PCT_HEIGHT] + (2.0 * padding),
                        .x = numbers[PCT_X] + padding,
                        .y = numbers[PCT_Y] + padding};
    images.image = (AtlasImage){.width = numbers[PCT_WIDTH],
                                .height = numbers[PCT_HEIGHT],
                                .left = trimmed ? numbers[PCT_TRIM_X] : 0.0,
                                .top = trimmed ? numbers[PCT_TRIM_Y] : 0.0,
                                .wide = trimmed ? numbers[PCT_SOURCE_WIDTH] : numbers[PCT_WIDTH],
                                .tall = trimmed ? numbers[PCT_SOURCE_HEIGHT] : numbers[PCT_HEIGHT],
                                .turned = statement_word_is(pct_key(words, count, "rotated"), "true")};
    return block ? pct_names_put(walk, &images, pct_key(words, count, "names"))
                 : pct_image_put(walk, &images, pct_key(words, count, "name"), (StatementWord){"", 0u}, "");
}

static unsigned int pct_walked(PctWalk *walk, unsigned int length);

// The alias of the `count` words `words`, whose line begins at `at`: the image of its name under each other name. A
// name of no image before it gives none, as in Phaser. The answer is REDDO2D_READ, or a refusal
static unsigned int pct_alias_put(PctWalk *walk, const StatementWord *words, unsigned int count, unsigned int at)
{
    char name[PCT_NAME];
    const unsigned int length =
        pct_name_made(walk->atlas, pct_key(words, count, "of"), (StatementWord){"", 0u}, "", name);
    PctWalk look = {.atlas = walk->atlas, .wanted = {name, length}};
    unsigned int answer = (length != 0u) ? pct_walked(&look, at) : REDDO2D_NAME_UNKNOWN;
    if ((answer != REDDO2D_READ) || !look.is_found)
    {
        return answer;
    }
    PctImages images = {
        .image = look.found, .page = look.found_page, .columns = 1u, .x = look.found.x, .y = look.found.y};
    return pct_names_put(walk, &images, pct_key(words, count, "names"));
}

// Each image of the first `length` bytes of the text. The answer is REDDO2D_READ, or a refusal at the line of `walk`
static unsigned int pct_walked(PctWalk *walk, unsigned int length)
{
    const char *const text = walk->atlas->args->text;
    unsigned int answer = REDDO2D_READ;
    unsigned int page = 0u;
    unsigned int at = 0u;
    walk->line = 0u;
    while ((answer == REDDO2D_READ) && (at < length))
    {
        StatementWord words[REDDO2D_WORDS];
        unsigned int count = 0u;
        const StatementLine line = statement_line(text, length, at);
        at = line.next;
        walk->line += 1u;
        answer = statement_words_split(line.text, line.length, words, &count);
        if ((answer != REDDO2D_READ) || (count == 0u))
        {
            continue;
        }
        if (statement_word_is(words[0], "use"))
        {
            double number = 0.0;
            answer = statement_number(pct_key(words, count, "page"), &number);
            // a page past the bound is none of the atlas
            page = ((number >= 0.0) && (number < (double)PCT_PAGES)) ? (unsigned int)number : PCT_PAGES;
        }
        else if (statement_word_is(words[0], "block") || statement_word_is(words[0], "sprite"))
        {
            answer = pct_images_put(walk, words, count, page);
        }
        else if (statement_word_is(words[0], "alias"))
        {
            answer = pct_alias_put(walk, words, count, line.at);
        }
    }
    return answer;
}

// the pages and the folders of the text into `atlas`: the answer, with the line of a refusal in `atlas`
static unsigned int pct_pages_read(PctAtlas *atlas)
{
    const Reddo2dAtlasConvertCfg *const args = atlas->args;
    unsigned int answer = REDDO2D_READ;
    unsigned int at = 0u;
    while ((answer == REDDO2D_READ) && (at < args->length))
    {
        StatementWord words[REDDO2D_WORDS];
        unsigned int count = 0u;
        const StatementLine line = statement_line(args->text, args->length, at);
        at = line.next;
        atlas->line += 1u;
        answer = statement_words_split(line.text, line.length, words, &count);
        if ((answer != REDDO2D_READ) || (count == 0u))
        {
            continue;
        }
        if (statement_word_is(words[0], "page"))
        {
            double numbers[PCT_NUMBERS];
            answer = pct_numbers_read(words, count, numbers);
            answer = ((answer == REDDO2D_READ) && (atlas->pages_count == PCT_PAGES)) ? REDDO2D_TABLE_FULL : answer;
            if (answer == REDDO2D_READ)
            {
                atlas->pages[atlas->pages_count] = (PctPage){.image = pct_key(words, count, "image"),
                                                             .width = numbers[PCT_WIDTH],
                                                             .height = numbers[PCT_HEIGHT],
                                                             .padding = numbers[PCT_PADDING]};
                atlas->pages_count += 1u;
            }
        }
        else if (statement_word_is(words[0], "folder"))
        {
            answer = (atlas->folders_count == PCT_FOLDERS) ? REDDO2D_TABLE_FULL : REDDO2D_READ;
            if (answer == REDDO2D_READ)
            {
                atlas->folders[atlas->folders_count] = pct_key(words, count, "name");
                atlas->folders_count += 1u;
            }
        }
    }
    return answer;
}

unsigned int reddo2d_atlas_pct_converted(const Reddo2dAtlasConvertCfg *args)
{
    Reddo2dShadow text;
    PctAtlas *const atlas = (PctAtlas *)g_platform_guard->temporary_buf_alloc(EMBED_SIZEOF(PctAtlas), args->owner);
    if (atlas == EMBED_NULL)
    {
        return REDDO2D_NO_CELL;
    }
    EMBED_CALL(memor.set, MemoriaCfg, .dst = atlas, .val = 0, .bytes = EMBED_SIZEOF(*atlas));
    atlas->args = args;
    unsigned int answer = pct_pages_read(atlas);
    unsigned int line = atlas->line;
    atlas_images_begun(args, &text);
    if ((answer == REDDO2D_READ) && (atlas->pages_count == 0u))
    {
        // an image of an atlas with no page is a refusal, and this walk gives its line
        PctWalk walk = {.atlas = atlas};
        answer = pct_walked(&walk, args->length);
        line = walk.line;
    }
    for (unsigned int page = 0u; (answer == REDDO2D_READ) && (page < atlas->pages_count); page += 1u)
    {
        PctWalk walk = {.atlas = atlas, .out = &text.line, .page = page};
        const PctPage *const own = &atlas->pages[page];
        answer = atlas_texture_begun(&text.line, own->image, own->width, own->height);
        answer = (answer == REDDO2D_READ) ? pct_walked(&walk, args->length) : answer;
        line = walk.line;
        mmgr_line_put(&text.line, "  end\n");
    }
    const unsigned int refused = (answer != REDDO2D_READ) ? line : 0u;
    *args->line_out = refused;
    answer = atlas_images_ended(args, &text, answer);
    g_platform_guard->buf_release(atlas, args->owner);
    return answer;
}
