// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// pixel_file_test.c: the check of the files of the pixel studio. First come the ruleset and the palettes. Then a sprite
// goes out in each format and comes in with the same pixels. The file of Aseprite and the sprite text keep the layers,
// the cels, the tags and the slices too
#include "../../../../../../includes/reddo/pixel/pixel.h"
#include "../../../check/check.h"
#include "cellularum_laboro/cellularum_laboro.h"
#include "platform/platform.h"

// the sides of the sprite of the check. An odd width shows a row that a format fills to an even one
#define CHECK_WIDTH 37u
#define CHECK_HEIGHT 23u
#define CHECK_FRAMES 3u

static char s_folder[PATH_MAX_LEN];
static char s_path[PATH_MAX_LEN];

// the path of the file `name` in the folder of the check
static const char *path_of(const char *name)
{
    VerbaLinea line = mmgr_line_over(s_path, PATH_MAX_LEN);
    mmgr_line_put(&line, s_folder);
    mmgr_line_put(&line, "/");
    mmgr_line_put(&line, name);
    (void)mmgr_line_finish(&line);
    return s_path;
}

// An image of runs, of single pixels, and of `colors` colors. `clear` is 1 for pixels with no color in it too
static PixelImage *image_made(unsigned int seed, unsigned int colors, int clear)
{
    PixelImage *const image = pixel_image_made(CHECK_WIDTH, CHECK_HEIGHT, 0u);
    embed_u32 state = 0x9e3779b9u + seed;
    Color last = 0u;
    for (unsigned int at = 0u; at < (CHECK_WIDTH * CHECK_HEIGHT); at += 1u)
    {
        state ^= state << 13u;
        state ^= state >> 17u;
        state ^= state << 5u;
        const embed_u32 place = ((state >> 8u) % colors) * 0x00452a13u;
        const int again = (at != 0u) && ((state & 3u) != 0u);
        const Color fresh = (clear && ((state & 0x70u) == 0u)) ? 0u : (0xff000000u | (place & 0x00ffffffu));
        last = again ? last : fresh;
        pixel_image_put(image, (int)(at % image->width), (int)(at / image->width), last);
    }
    return image;
}

static PixelSprite *sprite_made(unsigned int frames, unsigned int colors, int clear)
{
    PixelSprite *const sprite = pixel_sprite_plain(CHECK_WIDTH, CHECK_HEIGHT, PIXEL_RGB, frames);
    for (unsigned int frame = 0u; frame < frames; frame += 1u)
    {
        pixel_cel_put(sprite, 0u, frame, image_made(frame, colors, clear), 0, 0);
        pixel_duration_put(sprite, frame, 50u + (50u * frame));
    }
    return sprite;
}

// whether the frames of both sprites show the same pixels
static int frames_equal(const PixelSprite *one, const PixelSprite *other)
{
    int equal = (one != EMBED_NULL) && (other != EMBED_NULL) && (one->frames == other->frames);
    for (unsigned int frame = 0u; equal && (frame < one->frames); frame += 1u)
    {
        PixelImage *const first = pixel_flat(one, frame);
        PixelImage *const second = pixel_flat(other, frame);
        equal = pixel_image_equal(first, second);
        pixel_image_free(first);
        pixel_image_free(second);
    }
    return equal;
}

static void rules_checked(void)
{
    check_that((pixel_words(PIXEL_WORDS_END)->count == 23u) && (pixel_words(PIXEL_WORDS_MARK)->count == 3u),
               "the ruleset of the studio reads, with each of its tables");
    check_that((pixel_path_type("a/b.c/walk.ASEPRITE") == PIXEL_TYPE_ASEPRITE) &&
                   (pixel_path_type("walk.jpeg") == PIXEL_TYPE_JPEG) &&
                   (pixel_path_type("walk.flc") == PIXEL_TYPE_FLI) && (pixel_path_type("walk.act") == PIXEL_TYPE_ACT),
               "the end of a name gives the type of the file, in any case");
    check_that((pixel_path_type("a.png/walk") == PIXEL_TYPE_NONE) && (pixel_path_type("walk.pngs") == PIXEL_TYPE_NONE),
               "a name with no end, and one with another end, have no type");
    check_that((pixel_path_stem("a.b/walk.png") == 8ULL) && (pixel_path_name("a.b/walk.png")[0] == 'w'),
               "a path has its name and its stem");
}

static void palettes_checked(void)
{
    check_that(bundled_palettes_count() == PIXEL_PRESET_GRAY, "the program has each palette file");
    PixelSprite *const sprite = sprite_made(1u, 4u, 0);
    int whole = 1;
    for (unsigned int preset = 0u; preset < PIXEL_PRESETS; preset += 1u)
    {
        pixel_preset(sprite, preset);
        whole = whole && (sprite->colors >= 2u);
    }
    check_that(whole, "each preset has colors");
    pixel_preset(sprite, PIXEL_PRESET_DB32);
    check_that((sprite->colors == 32u) && ((sprite->palette[31] & 0x00ffffffu) == 0x008a6f30u),
               "DB32 has its 32 colors");
    static const char *const s_names[] = {"colors.gpl", "colors.pal", "colors.hex", "colors.act"};
    for (unsigned int at = 0u; at < 4u; at += 1u)
    {
        PixelSprite *const other = sprite_made(1u, 4u, 0);
        const int put = pixel_palette_written(sprite, path_of(s_names[at]));
        int same = put && pixel_palette_read(other, path_of(s_names[at])) && (other->colors == sprite->colors);
        for (unsigned int color = 0u; same && (color < sprite->colors); color += 1u)
        {
            same = other->palette[color] == sprite->palette[color];
        }
        check_that(same, s_names[at]);
        pixel_sprite_free(other);
    }
    pixel_sprite_free(sprite);
}

// the formats that keep each pixel, with the frames, the colors and the clear pixels that each one holds
static void formats_checked(void)
{
    static const struct
    {
        const char *name;
        unsigned int frames;
        unsigned int colors;
        int clear;
    } s_formats[] = {
        {"walk.aseprite", CHECK_FRAMES, 4096u, 1},
        {"walk.sprite", CHECK_FRAMES, 4096u, 1},
        {"walk.rpx", CHECK_FRAMES, 4096u, 1},
        {"walk.png", 1u, 4096u, 1},
        {"walk.webp", 1u, 4096u, 1},
        {"walk.gif", CHECK_FRAMES, 24u, 1},
        {"walk.bmp", 1u, 4096u, 1},
        {"walk.tga", 1u, 4096u, 1},
        {"walk.pcx", 1u, 4096u, 0},
        {"walk.qoi", 1u, 4096u, 1},
        {"walk.apng", CHECK_FRAMES, 4096u, 1},
        {"walk.fli", CHECK_FRAMES, 24u, 0},
    };
    for (unsigned int at = 0u; at < (EMBED_SIZEOF(s_formats) / EMBED_SIZEOF(s_formats[0])); at += 1u)
    {
        PixelSprite *const sprite = sprite_made(s_formats[at].frames, s_formats[at].colors, s_formats[at].clear);
        const PixelExport how = {.to = sprite->frames - 1u, .scale = 1u, .layer = PIXEL_NONE, .forever = 1u};
        const int put = pixel_file_written(sprite, path_of(s_formats[at].name), &how);
        PixelSprite *const read = put ? pixel_file_read(path_of(s_formats[at].name)) : EMBED_NULL;
        check_that(put, "the file writes");
        check_that(frames_equal(sprite, read), s_formats[at].name);
        pixel_sprite_free(read);
        pixel_sprite_free(sprite);
    }
}

static void layer_named(PixelSprite *sprite, unsigned int at, const char *name, unsigned int opacity)
{
    PixelLayer layer = pixel_layer(sprite, at);
    pixel_name_put(layer.name, PIXEL_NAME, name);
    layer.opacity = opacity;
    pixel_layer_put(sprite, at, &layer);
}

// a sprite with two layers, a linked cel, a tag and a slice, in the file `name` and back
static void whole_checked(const char *name)
{
    PixelSprite *const sprite = sprite_made(CHECK_FRAMES, 64u, 1);
    int whole = pixel_layers_opened(sprite, 1u, 1u);
    pixel_preset(sprite, PIXEL_PRESET_DB32);
    sprite->palette[7] = 0x80402010u;
    layer_named(sprite, 0u, "ground", 255u);
    layer_named(sprite, 1u, "front \xc3\xa9", 128u);
    pixel_cel_put(sprite, 1u, 1u, image_made(9u, 8u, 1), -3, 5);
    PixelCel put = pixel_cel(sprite, 1u, 1u);
    put.opacity = 200u;
    pixel_cel_changed(sprite, 1u, 1u, &put);
    whole = whole && pixel_tag_added(sprite, 0u, &(PixelTag){.from = 1u, .to = 2u, .direction = 2u, .name = "run"}) &&
            pixel_slice_added(sprite, 0u, &(PixelSlice){.box = {2, 3, 10, 11}, .name = "hat"});
    const PixelExport how = {.to = CHECK_FRAMES - 1u, .scale = 1u, .layer = PIXEL_NONE};
    PixelSprite *const read =
        (whole && pixel_file_written(sprite, path_of(name), &how)) ? pixel_file_read(path_of(name)) : EMBED_NULL;
    check_that(frames_equal(sprite, read), "a sprite with two layers shows the same frames");
    if (read != EMBED_NULL)
    {
        check_that((read->layers == 2u) && (pixel_layer(read, 1).opacity == 128u) &&
                       EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = pixel_layer(read, 1).name,
                                  .other = "front \xc3\xa9", .cap = PIXEL_NAME),
                   "the layers keep their names and their opacity");
        const PixelCel cel = pixel_cel(read, 1u, 1u);
        check_that((cel.image != EMBED_NULL) && (cel.x == -3) && (cel.y == 5) && (cel.opacity == 200u),
                   "a cel keeps its place and its opacity");
        check_that((read->colors == 32u) && (read->palette[7] == 0x80402010u) &&
                       (read->palette[31] == sprite->palette[31]),
                   "the palette keeps its colors and their alpha");
        check_that((pixel_duration(read, 0) == 50u) && (pixel_duration(read, 2) == 150u),
                   "the frames keep their times");
        check_that((read->tags == 1u) && (pixel_tag(read, 0).from == 1u) && (pixel_tag(read, 0).to == 2u) &&
                       (pixel_tag(read, 0).direction == 2u) &&
                       EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = pixel_tag(read, 0).name, .other = "run",
                                  .cap = PIXEL_NAME),
                   "the tag keeps its frames, its direction and its name");
        check_that((read->slices == 1u) && (pixel_slice(read, 0).box.x == 2) &&
                       (pixel_slice(read, 0).box.height == 11) &&
                       EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = pixel_slice(read, 0).name, .other = "hat",
                                  .cap = PIXEL_NAME),
                   "the slice keeps its box and its name");
    }
    pixel_sprite_free(read);
    pixel_sprite_free(sprite);
}

// the text of the file `name` into `out` of `room` bytes with its end: the count of its bytes, 0 where it does not read
static unsigned long long text_of(const char *name, char *out, unsigned long long room)
{
    unsigned long long length = 0ULL;
    const int whole = platform_file_read(path_of(name), out, room - 1ULL, &length);
    out[whole ? length : 0ULL] = '\0';
    return whole ? length : 0ULL;
}

// a picture of two colors as SVG and CSS
static void parts_checked(void)
{
    static char s_text[4096];
    PixelSprite *const sprite = pixel_sprite_plain(3u, 2u, PIXEL_RGB, 1u);
    PixelImage *const image = pixel_image_made(3u, 2u, 0u);
    pixel_image_put(image, 0, 0, 0xff102030u);
    pixel_image_put(image, 1, 0, 0xff102030u);
    pixel_image_put(image, 2, 1, 0x33ffffffu);
    pixel_cel_put(sprite, 0u, 0u, image, 0, 0);
    const PixelExport how = {.scale = 4u, .layer = PIXEL_NONE};
    (void)pixel_file_written(sprite, path_of("dot.svg"), &how);
    unsigned long long length = text_of("dot.svg", s_text, sizeof(s_text));
    check_text(s_text, length,
               "<svg xmlns=\"http://www.w3.org/2000/svg\" version=\"1.1\" width=\"12\" height=\"8\" "
               "shape-rendering=\"crispEdges\">\n"
               "<rect x=\"0\" y=\"0\" width=\"8\" height=\"4\" fill=\"#102030\" fill-opacity=\"1.000\"/>\n"
               "<rect x=\"8\" y=\"4\" width=\"4\" height=\"4\" fill=\"#ffffff\" fill-opacity=\"0.200\"/>\n</svg>\n",
               "a picture goes out as SVG");
    (void)pixel_file_written(sprite, path_of("dot.css"), &how);
    length = text_of("dot.css", s_text, sizeof(s_text));
    check_text(s_text, length,
               ".dot { width: 4px; height: 4px; box-shadow:\n  0px 0px #102030ff,\n  4px 0px #102030ff,\n"
               "  8px 4px #ffffff33,\n  0 0 transparent; }\n",
               "a picture goes out as CSS");
    pixel_sprite_free(sprite);
}

// the sheets: the lines of a JSON of two frames, the names by a template, and the packed picture
static void sheets_checked(void)
{
    static char s_text[32768];
    static char s_image[PATH_MAX_LEN];
    static char s_data[PATH_MAX_LEN];
    PixelSprite *const sprite = sprite_made(CHECK_FRAMES, 64u, 0);
    (void)pixel_tag_added(sprite, 0u, &(PixelTag){.from = 1u, .to = 2u, .name = "run \"fast\""});
    (void)pixel_slice_added(
        sprite, 0u, &(PixelSlice){.box = {1, 2, 3, 4}, .flags = PIXEL_SLICE_PIVOT, .pivot_x = 5, .name = "hat"});
    layer_named(sprite, 0u, "ground", 255u);
    (void)EMBED_CALL(cellul.copy, CatenaFinitaCfg, .dst = s_image, .cap = PATH_MAX_LEN, .src = path_of("sheet.png"));
    (void)EMBED_CALL(cellul.copy, CatenaFinitaCfg, .dst = s_data, .cap = PATH_MAX_LEN, .src = path_of("sheet.json"));
    PixelSheet sheet = {.image = s_image,
                        .data = s_data,
                        .title = "art/walk.aseprite",
                        .array = 1u,
                        .scale = 2u,
                        .border = 1u,
                        .gap = 2u,
                        .tag = 0u,
                        .format = "{title}-{tag}-{tagframe01}-{frame}",
                        .list_layers = 1u,
                        .list_tags = 1u,
                        .list_slices = 1u};
    check_that(pixel_sheet_written(sprite, &sheet), "a sheet writes its picture and its JSON");
    unsigned long long length = text_of("sheet.json", s_text, sizeof(s_text));
    check_text(
        s_text, length,
        "{ \"frames\": [\n   {\n    \"filename\": \"walk-run \\\"fast\\\"-01-1\",\n"
        "    \"frame\": { \"x\": 2, \"y\": 2, \"w\": 74, \"h\": 46 },\n    \"rotated\": false,\n"
        "    \"trimmed\": false,\n    \"spriteSourceSize\": { \"x\": 0, \"y\": 0, \"w\": 74, \"h\": 46 },\n"
        "    \"sourceSize\": { \"w\": 74, \"h\": 46 },\n    \"duration\": 100\n   },\n"
        "   {\n    \"filename\": \"walk-run \\\"fast\\\"-02-2\",\n"
        "    \"frame\": { \"x\": 80, \"y\": 2, \"w\": 74, \"h\": 46 },\n    \"rotated\": false,\n"
        "    \"trimmed\": false,\n    \"spriteSourceSize\": { \"x\": 0, \"y\": 0, \"w\": 74, \"h\": 46 },\n"
        "    \"sourceSize\": { \"w\": 74, \"h\": 46 },\n    \"duration\": 150\n   }\n ],\n"
        " \"meta\": {\n  \"app\": \"https://github.com/dstroy0/reddo\",\n  \"version\": \"1\",\n"
        "  \"image\": \"sheet.png\",\n  \"format\": \"RGBA8888\",\n"
        "  \"size\": { \"w\": 156, \"h\": 50 },\n  \"scale\": \"2\",\n  \"frameTags\": [\n"
        "   { \"name\": \"run \\\"fast\\\"\", \"from\": 1, \"to\": 2, \"direction\": \"forward\" }\n  ],\n"
        "  \"layers\": [\n   { \"name\": \"ground\", \"opacity\": 255, \"blendMode\": \"normal\" }\n  ],\n"
        "  \"slices\": [\n   { \"name\": \"hat\", \"keys\": [{ \"frame\": 0, "
        "\"bounds\": {\"x\": 1, \"y\": 2, \"w\": 3, \"h\": 4 }, \"pivot\": {\"x\": 5, \"y\": 0 } }] }\n  ]\n }\n}\n",
        "the JSON of a sheet has the lines of Aseprite");
    sheet = (PixelSheet){.image = s_image,
                         .data = s_data,
                         .title = "walk.aseprite",
                         .type = PIXEL_SHEET_PACKED,
                         .trim = 1u,
                         .tag = PIXEL_NONE,
                         .split_layers = 1u};
    check_that(pixel_sheet_written(sprite, &sheet), "a packed sheet with its layers apart writes");
    length = text_of("sheet.json", s_text, sizeof(s_text));
    check_that(EMBED_CALL(cellul.has, CatenaFinitaCfg, .src = s_text, .cap = length,
                          .other = "\"walk (ground) 2.aseprite\": {"),
               "the frames of a hash have the names that Aseprite gives them");
    PixelSprite *const read = pixel_file_read(s_image);
    check_that((read != EMBED_NULL) && (read->width >= CHECK_WIDTH), "the picture of the sheet reads");
    pixel_sprite_free(read);
    pixel_sprite_free(sprite);
}

// three frames of which the first and the last are equal: a sheet with merged frames has two pictures
static void merge_checked(void)
{
    static char s_image[PATH_MAX_LEN];
    (void)EMBED_CALL(cellul.copy, CatenaFinitaCfg, .dst = s_image, .cap = PATH_MAX_LEN, .src = path_of("merged.png"));
    PixelSprite *const sprite = pixel_sprite_plain(8u, 4u, PIXEL_RGB, 3u);
    pixel_cel_put(sprite, 0u, 0u, pixel_image_made(2u, 2u, 0xff0000ffu), 1, 1);
    pixel_cel_put(sprite, 0u, 1u, pixel_image_made(2u, 2u, 0xff00ff00u), 1, 1);
    pixel_cel_put(sprite, 0u, 2u, pixel_image_made(2u, 2u, 0xff0000ffu), 1, 1);
    const PixelSheet sheet = {.image = s_image, .type = PIXEL_SHEET_STRIP, .merge = 1u, .tag = PIXEL_NONE};
    check_that(pixel_sheet_written(sprite, &sheet), "a sheet with merged frames writes");
    PixelSprite *const read = pixel_file_read(s_image);
    check_that((read != EMBED_NULL) && (read->width == 16u) && (read->height == 4u),
               "two equal frames are one picture");
    PixelImage *const flat = (read != EMBED_NULL) ? pixel_flat(read, 0u) : EMBED_NULL;
    check_that((flat != EMBED_NULL) && (pixel_image_at(flat, 1, 1, 0u) == 0xff0000ffu) &&
                   (pixel_image_at(flat, 9, 1, 0u) == 0xff00ff00u) && (pixel_image_at(flat, 8, 0, 1u) == 0u),
               "each picture is at its place");
    pixel_image_free(flat);
    pixel_sprite_free(read);
    pixel_sprite_free(sprite);
}

// A frame of the longest side goes through the formats that hold it. A longer side, and a frame of too many pixels, make
// no sprite. A format whose field does not hold a side refuses the file
static void sides_checked(void)
{
    static const char *const s_long[] = {"long.aseprite", "long.rpx", "long.png", "long.tga", "long.qoi"};
    PixelSprite *const sprite = pixel_sprite_plain(PIXEL_SIDE, 2u, PIXEL_RGB, 1u);
    PixelImage *const image = pixel_image_made(PIXEL_SIDE, 2u, 0u);
    pixel_image_put(image, 0, 0, 0xff112233u);
    pixel_image_put(image, (int)PIXEL_SIDE - 1, 1, 0xff445566u);
    pixel_cel_put(sprite, 0u, 0u, image, 0, 0);
    const PixelExport how = {.scale = 1u, .layer = PIXEL_NONE};
    for (unsigned int at = 0u; at < (EMBED_SIZEOF(s_long) / EMBED_SIZEOF(s_long[0])); at += 1u)
    {
        PixelSprite *const read =
            pixel_file_written(sprite, path_of(s_long[at]), &how) ? pixel_file_read(path_of(s_long[at])) : EMBED_NULL;
        check_that(frames_equal(sprite, read), s_long[at]);
        pixel_sprite_free(read);
    }
    const PixelExport twice = {.scale = 2u, .layer = PIXEL_NONE};
    check_that(!pixel_file_written(sprite, path_of("long.pcx"), &how), "a PCX has no pitch of 65536");
    check_that(!pixel_file_written(sprite, path_of("twice.tga"), &twice), "a TGA has no side of 131070");
    pixel_sprite_free(sprite);
    check_that(pixel_sides_good(PIXEL_SIDE, 4096u) && pixel_sides_good(16384u, 16384u), "a frame of the most pixels");
    check_that(!pixel_sides_good(PIXEL_SIDE + 1u, 1u) && !pixel_sides_good(1u, PIXEL_SIDE + 1u) &&
                   !pixel_sides_good(16385u, 16384u) && !pixel_sides_good(0u, 1u),
               "a side or a frame past the most");
    check_that(pixel_sprite_made(40000u, 40000u, PIXEL_RGB) == EMBED_NULL, "no sprite of too many pixels");
}

int program_main(int word_count, char **words)
{
    (void)word_count;
    (void)words;
    (void)pool_made(POOL_BYTES);
    check_folder("pixel_files", s_folder);
    rules_checked();
    palettes_checked();
    formats_checked();
    sides_checked();
    whole_checked("whole.aseprite");
    whole_checked("whole.sprite");
    whole_checked("whole.rpx");
    parts_checked();
    sheets_checked();
    merge_checked();
    return check_ended();
}
