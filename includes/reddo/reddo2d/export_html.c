// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// export_html.c: the export of HTML, one page that plays the skeleton in a browser. The page needs no server and no
// other file. The program bundles the page with its script, and the engine as a module of WebAssembly
// (includes/reddo/web/web_parts.sh). The export puts the module, the text of the skeleton, its images and the settings
// into the page, each byte of them in base64.
//
// An image that no attachment shows stays out of the page. So does a sound that no exported animation plays. A file has
// the path that the engine asks for in the page. Thus the art reads there as it reads from a disk (web_files.h)
#include "cellularum_laboro/cellularum_laboro.h"
#include "codecs/base64/base64.h"
#include "export_internal.h"
#include "export_sink.h"
#include "media_files.h"
#include "memoria_operor/memoria_operor.h"
#include "platform/platform.h"
#include "platform/platform_pool.h"
#include "soundtrack.h"

// the most bytes of a page
#define HTML_BYTES (1ULL << 30u)
// The bytes that one step of base64 takes, a whole count of its groups of three. Then come those that it gives
#define HTML_STEP 196608u
#define HTML_STEP_OUT ((HTML_STEP / 3u) * 4u)
// the place of the parts in the page, and the folder and the file of the skeleton in it (web_player.c)
#define HTML_MARK "<!--parts-->"
#define HTML_FOLDER "page/"
#define HTML_SKELETON "page/skeleton"
#define HTML_SVG ".svg"
// the bytes of a path of a file of the page, with its end
#define HTML_PATH 256u
// the bytes of a color in CSS, `#rrggbb` and its end
#define HTML_COLOR 8u

// A page as the export makes it: its call, its text, and the room for one step of base64. Then comes the answer, which
// is that of the first refusal
typedef struct
{
    const Reddo2dExportCfg *args;
    PlatformText text;
    unsigned char *room;
    unsigned int answer;
} HtmlPage;

static embed_word html_length(const char *text, embed_word most)
{
    return EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = text, .cap = most);
}

// the terminated text `text` put on the page as it is
static void html_put(HtmlPage *page, const char *text)
{
    mmgr_line_put(&page->text.line, text);
}

// the `size` bytes at `bytes` put on the page in base64. The pads come after the last group alone
static void html_coded(HtmlPage *page, const void *bytes, embed_word size)
{
    const unsigned char *const from = (const unsigned char *)bytes;
    embed_word step = 0u;
    for (embed_word at = 0u; at < size; at += step)
    {
        step = ((size - at) < HTML_STEP) ? (size - at) : HTML_STEP;
        const long long coded = base64_encode(
            &(EngineBytesRequest){.in = from + at, .in_bytes = step, .out = page->room, .out_capacity = HTML_STEP_OUT});
        // the room holds the most that a step gives, and the count is not below 0
        (void)mmgr_line_put_n(&page->text.line, (const char *)page->room, (coded > 0) ? (embed_word)coded : 0u);
    }
}

// a line of a part: the name `name` and the `size` bytes at `bytes`
static void html_pair(HtmlPage *page, const char *name, const void *bytes, embed_word size)
{
    html_coded(page, name, html_length(name, REDDO2D_ART_PATH));
    html_put(page, " ");
    html_coded(page, bytes, size);
    html_put(page, "\n");
}

// The begin and the end of the part `name`
static void html_part_begun(HtmlPage *page, const char *name)
{
    html_put(page, "<script type=\"text/plain\" id=\"");
    html_put(page, name);
    html_put(page, "\">\n");
}

static void html_part_ended(HtmlPage *page)
{
    html_put(page, "</script>\n");
}

// The file at the path `disk` put on the page with the path `inside`. A file that does not read is the refusal
// `refusal`
static void html_file_put(HtmlPage *page, const char *disk, const char *inside, unsigned int refusal)
{
    const CellOwner *const owner = page->args->owner;
    unsigned long long size = 0ULL;
    if (!platform_file_size(disk, &size) || (size >= HTML_BYTES))
    {
        page->answer = refusal;
        return;
    }
    // the size is below HTML_BYTES, as checked, and fits a size
    unsigned char *const bytes = g_platform_guard->temporary_buf_alloc((embed_word)size + 1u, owner);
    if (bytes == EMBED_NULL)
    {
        page->answer = REDDO2D_NO_CELL;
        return;
    }
    unsigned long long got = 0ULL;
    if (platform_file_read(disk, bytes, size, &got))
    {
        html_pair(page, inside, bytes, (embed_word)got);
    }
    else
    {
        page->answer = refusal;
    }
    g_platform_guard->buf_release(bytes, owner);
}

// The file `name` of the images `images`, or the SVG file `images` where `name` is empty, put on the page. The path on
// the disk goes from the folder of the skeleton, and the path in the page from the folder of the page
static void html_image_put(HtmlPage *page, const char *images, const char *name)
{
    const Reddo2dExportCfg *const args = page->args;
    const int rooted = EMBED_CALL(reddo2d_art.rooted, Reddo2dArtCfg, .images = images);
    char disk[REDDO2D_ART_PATH];
    char inside[HTML_PATH];
    VerbaLinea from = mmgr_line_over(disk, EMBED_SIZEOF(disk));
    VerbaLinea into = mmgr_line_over(inside, EMBED_SIZEOF(inside));
    mmgr_line_put(&from, rooted ? "" : args->folder);
    mmgr_line_put(&from, rooted ? "" : "/");
    mmgr_line_put(&into, rooted ? "" : HTML_FOLDER);
    VerbaLinea *const lines[2] = {&from, &into};
    for (unsigned int at = 0u; at < 2u; at += 1u)
    {
        mmgr_line_put(lines[at], images);
        mmgr_line_put(lines[at], (name[0] != '\0') ? "/" : "");
        mmgr_line_put(lines[at], name);
    }
    const int fits = (mmgr_line_finish(&from) != 0u) && (mmgr_line_finish(&into) != 0u);
    page->answer = fits ? page->answer : REDDO2D_TEXT_LONG;
    if (fits)
    {
        html_file_put(page, disk, inside, REDDO2D_NAME_UNKNOWN);
    }
}

// The line of the first attachment of `skeleton` that has a bit in `missing`, 0 for none
static unsigned int html_missing_line(const Reddo2dSkeleton *skeleton, const unsigned long long *missing)
{
    unsigned int line = 0u;
    for (unsigned int at = 0u; (line == 0u) && (at < skeleton->count.attachments); at += 1u)
    {
        const int is = ((missing[at / 64u] >> (at % 64u)) & 1ULL) != 0ULL;
        line = is ? skeleton->attachments[at].line : 0u;
    }
    return line;
}

// The images that the attachments of the skeleton show, put on the page. An attachment whose image is on no disk is a
// refusal at its line
static void html_images_put(HtmlPage *page)
{
    const Reddo2dExportCfg *const args = page->args;
    const Reddo2dSkeleton *const skeleton = &args->sheet->skeleton;
    const char *const images = skeleton->images;
    const embed_word length = html_length(images, REDDO2D_CHAIN_BYTES);
    const embed_word ends = EMBED_SIZEOF(HTML_SVG) - 1u;
    if (length == 0u)
    {
        return;
    }
    Reddo2dMediaFiles files = {0};
    unsigned long long missing[REDDO2D_ART_WORDS] = {0ULL};
    unsigned long long used[REDDO2D_MEDIA_MOST / 64u] = {0ULL};
    page->answer =
        EMBED_CALL(reddo2d_media_files.read, Reddo2dMediaFilesCfg, .kind = REDDO2D_MEDIA_IMAGES, .folder = args->folder,
                   .path = images, .most = REDDO2D_MEDIA_MOST, .files = &files, .owner = args->owner);
    page->answer = ((page->answer == REDDO2D_READ) && (files.more != 0u)) ? REDDO2D_TABLE_FULL : page->answer;
    if (page->answer == REDDO2D_READ)
    {
        page->answer = EMBED_CALL(reddo2d_art.used, Reddo2dArtCfg, .skeleton_read = skeleton,
                                  .names_read = (const char (*)[REDDO2D_CHAIN_BYTES])files.names, .count = files.count,
                                  .used_out = used, .missing_out = missing, .owner = args->owner);
    }
    *args->line_out = (page->answer == REDDO2D_READ) ? html_missing_line(skeleton, missing) : *args->line_out;
    page->answer = ((page->answer == REDDO2D_READ) && (*args->line_out != 0u)) ? REDDO2D_NAME_UNKNOWN : page->answer;
    const int svg = (length > ends) && EMBED_CALL(cellul.starts, CatenaFinitaCfg, .src = images + length - ends,
                                                  .cap = ends, .other = HTML_SVG, .ci = 1);
    // the groups of an SVG file are its images, and the page takes the file once
    const unsigned int count = svg ? 1u : files.count;
    for (unsigned int at = 0u; (page->answer == REDDO2D_READ) && (at < count); at += 1u)
    {
        if (svg || (((used[at / 64u] >> (at % 64u)) & 1ULL) != 0ULL))
        {
            html_image_put(page, images, svg ? "" : files.names[at]);
        }
    }
    EMBED_CALL(reddo2d_media_files.ended, Reddo2dMediaFilesCfg, .files = &files, .owner = args->owner);
}

// The sounds of the events that a key of an exported animation names, put on the page. Two events with one path have
// one file there. A sound that is on no disk is a refusal at the line of its event
static void html_sounds_put(HtmlPage *page)
{
    const Reddo2dExportCfg *const args = page->args;
    const Reddo2dSkeleton *const skeleton = &args->sheet->skeleton;
    const int rooted = EMBED_CALL(reddo2d_art.rooted, Reddo2dArtCfg, .images = skeleton->audio);
    const embed_word folder = html_length(args->folder, REDDO2D_ART_PATH);
    unsigned long long events[REDDO2D_EVENTS / 64u] = {0ULL};
    for (unsigned int at = 0u; at < skeleton->count.animations; at += 1u)
    {
        if (skeleton->animations[at].exported != 0u)
        {
            EMBED_CALL(reddo2d_soundtrack.events, Reddo2dSoundtrackCfg, .skeleton_read = skeleton, .animation = at,
                       .events_out = events);
        }
    }
    for (unsigned int event = 0u; (page->answer == REDDO2D_READ) && (event < skeleton->count.events); event += 1u)
    {
        const unsigned int *const path = &skeleton->events[event].text[2u * REDDO2D_EVENT_AUDIO];
        const char *const name = skeleton->strings + path[0];
        int put = (path[1] != 0u) && (((events[event / 64u] >> (event % 64u)) & 1ULL) != 0ULL);
        for (unsigned int before = 0u; put && (before < event); before += 1u)
        {
            const unsigned int *const other = &skeleton->events[before].text[2u * REDDO2D_EVENT_AUDIO];
            const int named = ((events[before / 64u] >> (before % 64u)) & 1ULL) != 0ULL;
            put = !named || (other[1] != path[1]) ||
                  (EMBED_CALL(memor.cmp, MemoriaCfg, .src = name, .other = skeleton->strings + other[0],
                              .bytes = path[1]) != 0);
        }
        if (!put)
        {
            continue;
        }
        char disk[REDDO2D_ART_PATH];
        char inside[HTML_PATH];
        page->answer = EMBED_CALL(reddo2d_sound_bank.found, Reddo2dSoundBankCfg, .folder = args->folder,
                                  .audio = skeleton->audio, .name = name, .name_length = path[1], .path_out = disk);
        if (page->answer == REDDO2D_READ)
        {
            // a path in the folder of the skeleton has that folder and a slash at its begin
            VerbaLinea into = mmgr_line_over(inside, EMBED_SIZEOF(inside));
            mmgr_line_put(&into, rooted ? "" : HTML_FOLDER);
            mmgr_line_put(&into, rooted ? disk : (disk + folder + 1u));
            page->answer = (mmgr_line_finish(&into) != 0u) ? REDDO2D_READ : REDDO2D_TEXT_LONG;
        }
        if (page->answer == REDDO2D_READ)
        {
            html_file_put(page, disk, inside, REDDO2D_UNREAD);
        }
        *args->line_out = (page->answer == REDDO2D_READ) ? *args->line_out : skeleton->events[event].line;
    }
}

// a line of the settings: the setting `name` with the text `value`
static void html_setting_put(HtmlPage *page, const char *name, const char *value)
{
    html_pair(page, name, value, html_length(value, REDDO2D_CHAIN_BYTES));
}

// The settings of the page: the ground where it is not transparent, and the animation, the skin and the pinned skins
// that show first
static void html_settings_put(HtmlPage *page)
{
    const Reddo2dExportCfg *const args = page->args;
    const Reddo2dSkeleton *const skeleton = &args->sheet->skeleton;
    if (args->settings_read->has_background != 0u)
    {
        static const char s_digits[] = "0123456789abcdef";
        char color[HTML_COLOR] = "#";
        for (unsigned int at = 0u; at < 6u; at += 1u)
        {
            color[1u + at] = s_digits[(args->settings_read->background >> (20u - (4u * at))) & 15u];
        }
        html_setting_put(page, "background", color);
    }
    if (args->animation < skeleton->count.animations)
    {
        html_setting_put(page, "animation", skeleton->animations[args->animation].name);
    }
    if (args->skin < skeleton->count.skins)
    {
        html_setting_put(page, "skin", skeleton->skins[args->skin].name);
    }
    for (unsigned int at = 0u; at < args->pins; at += 1u)
    {
        if (args->pins_read[at] < skeleton->count.skins)
        {
            html_setting_put(page, "pin", skeleton->skins[args->pins_read[at]].name);
        }
    }
}

// The path of the page into `path`: `out`, or a file with the name of the skeleton where `out` is a folder. A path with
// no `.html` at its end takes it. 1, or 0 where it does not fit
static int html_path(const Reddo2dExportCfg *args, char *path)
{
    const char *const end =
        EMBED_CALL(reddo2d_export_sink.extension, Reddo2dExportSinkCfg, .settings_read = args->settings_read);
    const embed_word ends = html_length(end, REDDO2D_SETTING_BYTES);
    const embed_word length = html_length(args->out, REDDO2D_ART_PATH);
    const int folder = (length == 0u) || (args->out[length - 1u] == '/') || (args->out[length - 1u] == '\\');
    const int ended = !folder && (length > ends) &&
                      EMBED_CALL(cellul.starts, CatenaFinitaCfg, .src = args->out + length - ends, .cap = ends,
                                 .other = end, .ci = 1);
    VerbaLinea line = mmgr_line_over(path, REDDO2D_ART_PATH);
    mmgr_line_put(&line, args->out);
    mmgr_line_put(&line, folder ? args->sheet->skeleton.name : "");
    mmgr_line_put(&line, ended ? "" : end);
    return mmgr_line_finish(&line) != 0u;
}

// the file `name` of the parts that the program bundles, EMBED_NULL where it has none
static const BundledFile *html_bundled(const char *name)
{
    const BundledFile *const parts = bundled_web_parts();
    const BundledFile *found = EMBED_NULL;
    for (unsigned int at = 0u; (found == EMBED_NULL) && (at < bundled_web_parts_count()); at += 1u)
    {
        found =
            EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = parts[at].name, .other = name, .cap = REDDO2D_SETTING_BYTES)
                ? &parts[at]
                : EMBED_NULL;
    }
    return found;
}

// The page made and written. The sheet holds the skeleton
static void html_page_made(HtmlPage *page, const BundledFile *head, const BundledFile *module)
{
    const Reddo2dExportCfg *const args = page->args;
    // the bytes of the page of the program are a text
    const char *const shell = (const char *)head->text;
    const char *const mark = EMBED_CALL(cellul.find, CatenaFinitaCfg, .src = shell, .cap = head->size,
                                        .other = HTML_MARK, .other_cap = EMBED_SIZEOF(HTML_MARK));
    if (mark == EMBED_NULL)
    {
        page->answer = REDDO2D_WEB_MISSING;
        return;
    }
    // the mark lies inside the page of the program
    const embed_word before = (embed_word)(mark - shell);
    const embed_word after = before + EMBED_SIZEOF(HTML_MARK) - 1u;
    (void)mmgr_line_put_n(&page->text.line, shell, before);
    html_part_begun(page, "module");
    html_coded(page, module->text, module->size);
    html_part_ended(page);
    html_part_begun(page, "files");
    html_pair(page, HTML_SKELETON, args->text, args->length);
    html_images_put(page);
    html_sounds_put(page);
    html_part_ended(page);
    html_part_begun(page, "settings");
    html_settings_put(page);
    html_part_ended(page);
    (void)mmgr_line_put_n(&page->text.line, shell + after, head->size - after);
    char path[REDDO2D_ART_PATH];
    const char *const bytes = platform_text_bytes(&page->text);
    if (page->answer == REDDO2D_READ)
    {
        page->answer = !html_path(args, path)                                                ? REDDO2D_TEXT_LONG
                       : (bytes == EMBED_NULL)                                               ? REDDO2D_NO_CELL
                       : platform_file_written(path, bytes, platform_text_size(&page->text)) ? REDDO2D_READ
                                                                                             : REDDO2D_UNWRITTEN;
    }
}

unsigned int reddo2d_export_html(const Reddo2dExportCfg *args)
{
    const BundledFile *const head = html_bundled("page");
    const BundledFile *const module = html_bundled("module");
    *args->line_out = 0u;
    *args->step_out = REDDO2D_SHEET_SKELETON;
    HtmlPage page = {.args = args, .answer = REDDO2D_READ};
    EMBED_CALL(memor.set, MemoriaCfg, .dst = args->sheet, .val = 0u, .bytes = EMBED_SIZEOF(Reddo2dSheet));
    if ((head == EMBED_NULL) || (module == EMBED_NULL))
    {
        return REDDO2D_WEB_MISSING;
    }
    if (args->text == EMBED_NULL)
    {
        return REDDO2D_UNREAD;
    }
    page.answer = EMBED_CALL(reddo2d_sheet.read, Reddo2dSheetCfg, .text = args->text, .length = args->length,
                             .skeleton_read = args->skeleton_read, .sheet = args->sheet, .owner = args->owner,
                             .line_out = args->line_out, .step_out = args->step_out);
    if (page.answer == REDDO2D_READ)
    {
        page.room = g_platform_guard->temporary_buf_alloc(HTML_STEP_OUT, args->owner);
        page.answer = (page.room != EMBED_NULL) ? REDDO2D_READ : REDDO2D_NO_CELL;
        platform_text_begun(&page.text, HTML_BYTES, platform_owner_place(args->owner), PLATFORM_TIER_MOVABLE);
        if (page.room != EMBED_NULL)
        {
            html_page_made(&page, head, module);
            g_platform_guard->buf_release(page.room, args->owner);
        }
        platform_text_ended(&page.text);
    }
    EMBED_CALL(reddo2d_sheet.ended, Reddo2dSheetCfg, .sheet = args->sheet, .owner = args->owner);
    return page.answer;
}
