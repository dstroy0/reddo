// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// pixel_word.c: the bytes of files as whole machine words, and the paths of the files. A file is little endian. The
// jobs of the studio run on the workers of one ring
#include "pixel.h"

#include "base/job_ring/job_workers.h"
#include "cellularum_laboro/cellularum_laboro.h"
#include "endian/endian.h"
#include "verba_scribo/verba_linea.h"

// the most bytes of a text that a measure walks
#define WORD_TEXT_MOST (1ULL << 24u)

embed_u64 pixel_load(const void *bytes, unsigned long long at)
{
    return EMBED_CALL(parva_extremitas.rd, EndianCfg, .src = (const embed_u8 *)bytes + at, .width = MMGR_ENDIAN_64);
}

void pixel_store(void *bytes, unsigned long long at, embed_u64 word)
{
    (void)EMBED_CALL(parva_extremitas.wr, EndianCfg, .dst = (embed_u8 *)bytes + at, .val = word,
                     .width = MMGR_ENDIAN_64);
}

embed_u64 pixel_number_at(const void *bytes, unsigned long long length, unsigned long long at, unsigned int width)
{
    return (at < length) ? (pixel_load(bytes, at) & (~0ULL >> (64u - (8u * width)))) : 0ULL;
}

embed_u32 pixel_turned_at(const void *bytes, unsigned long long at)
{
    // the cast holds the 4 bytes that the read takes
    return (embed_u32)EMBED_CALL(magna_extremitas.rd, EndianCfg, .src = (const embed_u8 *)bytes + at,
                                 .width = MMGR_ENDIAN_32);
}

void pixel_turned_store(void *bytes, unsigned long long at, embed_u32 number)
{
    (void)EMBED_CALL(magna_extremitas.wr, EndianCfg, .dst = (embed_u8 *)bytes + at, .val = number,
                     .width = MMGR_ENDIAN_32);
}

unsigned long long pixel_length(const char *text)
{
    return EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = text, .cap = WORD_TEXT_MOST);
}

void pixel_lanes_widened(embed_u32 *to, const void *from, embed_word count)
{
    for (embed_word at = 0u; at < count; at += 8u)
    {
        embed_u64 lanes = pixel_load(from, at);
        const embed_word end = ((count - at) < 8u) ? count : (at + 8u);
        for (embed_word put = at; put < end; put += 1u)
        {
            to[put] = (embed_u32)(lanes & 0xffULL);
            lanes >>= 8u;
        }
    }
}

void pixel_lanes_narrowed(void *to, const embed_u32 *from, embed_word count)
{
    for (embed_word at = 0u; at < count; at += 8u)
    {
        embed_u64 lanes = 0ULL;
        const embed_word end = ((count - at) < 8u) ? count : (at + 8u);
        for (embed_word read = at; read < end; read += 1u)
        {
            lanes |= (embed_u64)(from[read] & 0xffu) << (8u * (read - at));
        }
        pixel_store(to, at, lanes);
    }
}

void pixel_bits_widened(embed_u32 *to, const void *from, unsigned int depth, embed_word count)
{
    const embed_word each = 64u / depth;
    for (embed_word at = 0u; at < count; at += each)
    {
        // the first pixel is in the high bits of the first byte
        embed_u64 bits = EMBED_CALL(magna_extremitas.rd, EndianCfg, .src = (const embed_u8 *)from + (8u * (at / each)),
                                    .width = MMGR_ENDIAN_64);
        const embed_word end = ((count - at) < each) ? count : (at + each);
        for (embed_word put = at; put < end; put += 1u)
        {
            to[put] = (embed_u32)(bits >> (64u - depth));
            bits <<= depth;
        }
    }
}

void pixel_rgb_widened(embed_u32 *to, const void *from, embed_word count)
{
    for (embed_word at = 0u; at < count; at += 1u)
    {
        const embed_u32 color = (embed_u32)pixel_load(from, 3ULL * at);
        to[at] = FORMATS_RGB(color & 0xffu, (color >> 8u) & 0xffu, (color >> 16u) & 0xffu);
    }
}

void pixel_words_narrowed(void *to, const embed_u32 *from, embed_word count)
{
    for (embed_word at = 0u; at < count; at += 2u)
    {
        const embed_u64 second = ((at + 1u) < count) ? from[at + 1u] : 0u;
        pixel_store(to, 4ULL * at, (second << 32u) | from[at]);
    }
}

void pixel_grays_widened(embed_u32 *to, const void *from, embed_word count)
{
    for (embed_word at = 0u; at < count; at += 4u)
    {
        embed_u64 lanes = pixel_load(from, 2ULL * at);
        const embed_word end = ((count - at) < 4u) ? count : (at + 4u);
        for (embed_word put = at; put < end; put += 1u)
        {
            const embed_u32 alpha = (embed_u32)(lanes >> 8u) & 0xffu;
            to[put] = (alpha != 0u) ? ((alpha << 24u) | ((embed_u32)(lanes & 0xffULL) * 0x010101u)) : 0u;
            lanes >>= 16u;
        }
    }
}

void pixel_grays_narrowed(void *to, const embed_u32 *from, embed_word count)
{
    for (embed_word at = 0u; at < count; at += 4u)
    {
        embed_u64 lanes = 0ULL;
        const embed_word end = ((count - at) < 4u) ? count : (at + 4u);
        for (embed_word read = at; read < end; read += 1u)
        {
            const embed_u64 pair = (embed_u64)(RED_OF(from[read]) | (ALPHA_OF(from[read]) << 8u));
            lanes |= pair << (16u * (read - at));
        }
        pixel_store(to, 2ULL * at, lanes);
    }
}

// two colors with the red and the blue of each in the place of the other
static embed_u64 colors_turned(embed_u64 pair)
{
    const embed_u64 low = 0x000000ff000000ffULL;
    return (pair & 0xff00ff00ff00ff00ULL) | ((pair >> 16u) & low) | ((pair & low) << 16u);
}

void pixel_colors_widened(embed_u32 *to, const void *from, embed_word count)
{
    for (embed_word at = 0u; at < count; at += 2u)
    {
        const embed_u64 pair = colors_turned(pixel_load(from, 4ULL * at));
        const embed_u32 first = (embed_u32)pair;
        const embed_u32 second = (embed_u32)(pair >> 32u);
        to[at] = (ALPHA_OF(first) != 0u) ? first : 0u;
        if ((at + 1u) < count)
        {
            to[at + 1u] = (ALPHA_OF(second) != 0u) ? second : 0u;
        }
    }
}

void pixel_colors_narrowed(void *to, const embed_u32 *from, embed_word count)
{
    for (embed_word at = 0u; at < count; at += 2u)
    {
        const embed_u64 second = ((at + 1u) < count) ? from[at + 1u] : 0u;
        pixel_store(to, 4ULL * at, colors_turned((second << 32u) | from[at]));
    }
}

// ---- the bytes of a file that grows ----

void pixel_out_begun(PlatformText *out)
{
    platform_text_begun(out, PIXEL_FILE_MOST, platform_owner_place(PIXEL_OWNER), PLATFORM_TIER_MOVABLE);
}

int pixel_out_filed(PlatformText *out, const char *path)
{
    const unsigned long long size = platform_text_size(out);
    const char *const bytes = mmgr_line_ok(&out->line) ? platform_text_bytes(out) : EMBED_NULL;
    const int written = (bytes != EMBED_NULL) && (platform_file_written(path, bytes, size) != 0);
    platform_text_ended(out);
    return written;
}

void pixel_number_put(PlatformText *out, embed_u64 number, unsigned int width)
{
    char bytes[8];
    pixel_store(bytes, 0ULL, number);
    (void)mmgr_line_put_n(&out->line, bytes, width);
}

int pixel_number_set(PlatformText *out, unsigned long long at, embed_u64 number, unsigned int width)
{
    char bytes[8];
    pixel_store(bytes, 0ULL, number);
    return platform_text_rewritten(out, at, bytes, width);
}

void pixel_zeros_put(PlatformText *out, unsigned int count)
{
    static const char s_zeros[PIXEL_ZEROS_MOST] = {0};
    (void)mmgr_line_put_n(&out->line, s_zeros, count);
}

// ---- the paths ----

// the characters of a path that separate its parts, and the one before the end of a name, in the table of the ruleset
#define PATH_PARTS 0u
#define PATH_END 1u

const char *pixel_path_name(const char *path)
{
    const unsigned long long length = pixel_length(path);
    return path + (length - EMBED_CALL(cellul.span_not_last, CatenaFinitaCfg, .src = path, .cap = length,
                                       .other = pixel_word(PIXEL_WORDS_PATH, PATH_PARTS)));
}

unsigned long long pixel_path_stem(const char *path)
{
    const char *const name = pixel_path_name(path);
    const unsigned long long length = pixel_length(name);
    const unsigned long long end = EMBED_CALL(cellul.span_not_last, CatenaFinitaCfg, .src = name, .cap = length,
                                              .other = pixel_word(PIXEL_WORDS_PATH, PATH_END));
    // a name with no point, and one whose only point is its first character, has no end
    const unsigned long long stem = ((end + 1ULL) < length) ? (length - end - 1ULL) : length;
    return (unsigned long long)(name - path) + stem;
}

unsigned int pixel_path_type(const char *path)
{
    // the type of each end in the table of the ruleset, some types with two ends
    static const unsigned char s_types[] = {
        PIXEL_TYPE_ASEPRITE, PIXEL_TYPE_ASEPRITE, PIXEL_TYPE_SPRITE, PIXEL_TYPE_PNG, PIXEL_TYPE_JPEG,  PIXEL_TYPE_JPEG,
        PIXEL_TYPE_WEBP,     PIXEL_TYPE_GIF,      PIXEL_TYPE_APNG,   PIXEL_TYPE_BMP, PIXEL_TYPE_TGA,   PIXEL_TYPE_PCX,
        PIXEL_TYPE_QOI,      PIXEL_TYPE_FLI,      PIXEL_TYPE_FLI,    PIXEL_TYPE_ICO, PIXEL_TYPE_SVG,   PIXEL_TYPE_CSS,
        PIXEL_TYPE_GPL,      PIXEL_TYPE_PAL,      PIXEL_TYPE_HEX,    PIXEL_TYPE_ACT, PIXEL_TYPE_SPRITE};
    const unsigned long long stem = pixel_path_stem(path);
    const unsigned long long length = pixel_length(path);
    if (stem == length)
    {
        return PIXEL_TYPE_NONE;
    }
    const unsigned int end = pixel_word_code(PIXEL_WORDS_END, path + stem + 1ULL, length - stem - 1ULL);
    return (end < EMBED_SIZEOF(s_types)) ? s_types[end] : PIXEL_TYPE_NONE;
}

// ---- the jobs ----

#define BAND_JOBS_SHIFT 5u
#define BANDS_MOST 8u

// the lines `from` to `to` of one call, with its work and the context of the work
typedef struct
{
    PixelBandRun run;
    void *context;
    unsigned int from;
    unsigned int to;
} Band;

static int band_ran(void *job)
{
    // Explicit cast reads the job as the band that the push gave
    const Band *const band = (const Band *)job;
    band->run(band->context, band->from, band->to);
    return 1;
}

static EmbedTicketRingSlot s_band_jobs[1u << BAND_JOBS_SHIFT];
static JobWorkers s_band_workers = JOB_WORKERS_INIT(band_ran, s_band_jobs, BAND_JOBS_SHIFT);

void pixel_bands_run(PixelBandRun run, void *context, unsigned int lines, unsigned int least)
{
    const unsigned int processors = platform_processors();
    const unsigned int most = (processors < BANDS_MOST) ? processors : BANDS_MOST;
    const unsigned int wanted = lines / ((least != 0u) ? least : 1u);
    const unsigned int asked = (wanted < most) ? wanted : most;
    const embed_u32 helpers = (asked > 1u) ? job_workers_started(&s_band_workers, asked - 1u) : 0u;
    const unsigned int count = (helpers < asked) ? (helpers + 1u) : asked;
    if (count <= 1u)
    {
        run(context, 0u, lines);
        return;
    }
    Band bands[BANDS_MOST];
    embed_u32 ticket[BANDS_MOST];
    for (unsigned int at = 0u; at < count; at += 1u)
    {
        // the product of the lines and a place among the bands widens
        const unsigned int start = (unsigned int)(((unsigned long long)lines * at) / count);
        const unsigned int end = (unsigned int)(((unsigned long long)lines * (at + 1u)) / count);
        // a band begins at a row of blocks, and thus two bands never write the same block
        const unsigned int from = start & ~PIXEL_BLOCK_MASK;
        const unsigned int to = ((at + 1u) < count) ? (end & ~PIXEL_BLOCK_MASK) : lines;
        bands[at] = (Band){run, context, from, to};
        ticket[at] = (at != 0u) ? job_workers_push(&s_band_workers, &bands[at]) : 0u;
    }
    (void)band_ran(&bands[0]);
    for (unsigned int at = 1u; at < count; at += 1u)
    {
        job_workers_waited(&s_band_workers, ticket[at]);
    }
}
