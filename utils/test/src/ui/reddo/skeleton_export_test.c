// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// skeleton_export_test.c: the check of the rows of the Export dialog, with no editor. Each check finds a row by its
// label, changes it, and reads the settings and the text of the row
#include "../../../../../ui/reddo/reddo.h"
#include "../../../../../ui/reddo/skeleton/skeleton_export.h"
#include "../../check/check.h"
#include "platform/platform.h"

#include "cellularum_laboro/cellularum_laboro.h"

void reddo_said(const ReddoCfg *args)
{
    check_that(0, args->text);
}

int reddo_refused(const ReddoCfg *args)
{
    check_that(0, args->text);
    return 1;
}

static Reddo2dExportSettings s_settings;

static void begun(unsigned int format)
{
    EMBED_CALL(reddo2d_export_settings.begun, Reddo2dExportSettingsCfg, .settings = &s_settings, .format = format);
}

// the place in the table of the row `label` that the settings show, REDDO_SKELETON_EXPORT_ROWS for none
static unsigned int row_of(const char *label)
{
    unsigned int rows[REDDO_SKELETON_EXPORT_ROWS];
    const unsigned int count =
        EMBED_CALL(reddo_skeleton_export.rows, ReddoSkeletonExportCfg, .settings_read = &s_settings, .rows_out = rows);
    for (unsigned int at = 0u; at < count; at += 1u)
    {
        const char *const own = EMBED_CALL(reddo_skeleton_export.label, ReddoSkeletonExportCfg, .at = rows[at]);
        if (EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = own, .other = label, .cap = 64u))
        {
            return rows[at];
        }
    }
    return REDDO_SKELETON_EXPORT_ROWS;
}

static int text_is(const char *label, const char *text)
{
    char own[64];
    EMBED_CALL(reddo_skeleton_export.text, ReddoSkeletonExportCfg, .settings_read = &s_settings, .at = row_of(label),
               .text_out = own, .room = EMBED_SIZEOF(own));
    return EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = own, .other = text, .cap = EMBED_SIZEOF(own)) != 0;
}

static int typed(const char *label, const char *text)
{
    // a text of this check is a few bytes
    const unsigned int length = (unsigned int)EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = text, .cap = 64u);
    return EMBED_CALL(reddo_skeleton_export.typed, ReddoSkeletonExportCfg, .settings = &s_settings, .at = row_of(label),
                      .text = text, .length = length);
}

static void pressed(const char *label)
{
    EMBED_CALL(reddo_skeleton_export.pressed, ReddoSkeletonExportCfg, .settings = &s_settings, .at = row_of(label));
}

static void rows_checked(void)
{
    begun(REDDO2D_FORMAT_JSON);
    check_that((row_of("Extension") != REDDO_SKELETON_EXPORT_ROWS) &&
                   (row_of("Pretty print") != REDDO_SKELETON_EXPORT_ROWS) &&
                   (row_of("Pack") != REDDO_SKELETON_EXPORT_ROWS) && (row_of("FPS") == REDDO_SKELETON_EXPORT_ROWS),
               "the JSON format shows its own rows");
    begun(REDDO2D_FORMAT_BINARY);
    check_that((row_of("Pretty print") == REDDO_SKELETON_EXPORT_ROWS) && text_is("Extension", ".skel"),
               "a binary has no Pretty print");
    begun(REDDO2D_FORMAT_MOV);
    check_that(row_of("Quality") == REDDO_SKELETON_EXPORT_ROWS, "a video of PNG frames has no Quality");
    pressed("Encoding");
    check_that(text_is("Encoding", "JPEG") && text_is("Quality", "90"), "a video of JPEG frames has Quality");
    begun(REDDO2D_FORMAT_MOV);
    pressed("Encoding");
    pressed("Encoding");
    check_that(text_is("Encoding", "PRORES") && text_is("Quality", "90") &&
                   (row_of("Transparent") != REDDO_SKELETON_EXPORT_ROWS) &&
                   (row_of("Forever") != REDDO_SKELETON_EXPORT_ROWS) &&
                   (row_of("Compression") == REDDO_SKELETON_EXPORT_ROWS),
               "a MOV can have frames of ProRes, with a quality, an alpha and Forever");
    pressed("Encoding");
    check_that(text_is("Encoding", "MPEG4") && text_is("Quality", "90") &&
                   (row_of("Transparent") == REDDO_SKELETON_EXPORT_ROWS) &&
                   (row_of("Background") != REDDO_SKELETON_EXPORT_ROWS) &&
                   (row_of("Compression") == REDDO_SKELETON_EXPORT_ROWS),
               "a MOV can have frames of MPEG-4, with a quality and a background, and no alpha");
    pressed("Encoding");
    check_that(text_is("Encoding", "RAW"), "the first encoding follows the last one");
    begun(REDDO2D_FORMAT_AVI);
    pressed("Encoding");
    pressed("Encoding");
    check_that(text_is("Encoding", "MPEG4") && text_is("Quality", "90"), "an AVI has MPEG-4 and no ProRes");
    check_that(text_is("Audio encoding", "PCM"), "the sound of an AVI is PCM at first");
    pressed("Audio encoding");
    check_that(text_is("Audio encoding", "AC3"), "an AVI can have its sound as AC-3");
    pressed("Include audio");
    check_that(row_of("Audio encoding") == REDDO_SKELETON_EXPORT_ROWS, "an AVI with no sound has no encoding of it");
    begun(REDDO2D_FORMAT_MOV);
    check_that((row_of("Include audio") != REDDO_SKELETON_EXPORT_ROWS) &&
                   (row_of("Audio encoding") == REDDO_SKELETON_EXPORT_ROWS),
               "a MOV has a sound with no choice of its encoding");
    begun(REDDO2D_FORMAT_WEBM);
    check_that(text_is("Encoding", "VP8") && (row_of("Forever") == REDDO_SKELETON_EXPORT_ROWS) &&
                   (row_of("Transparent") != REDDO_SKELETON_EXPORT_ROWS) &&
                   (row_of("Include audio") != REDDO_SKELETON_EXPORT_ROWS) && text_is("Quality", "90") &&
                   text_is("Compression", "4"),
               "a WebM has a quality, an effort, an alpha and a sound, and VP8 at first");
    pressed("Encoding");
    check_that(text_is("Encoding", "AV1") && (row_of("Transparent") == REDDO_SKELETON_EXPORT_ROWS) &&
                   (row_of("Background") != REDDO_SKELETON_EXPORT_ROWS) && text_is("Quality", "90"),
               "a WebM of AV1 has a background and no alpha");
    pressed("Encoding");
    check_that(text_is("Encoding", "VP8"), "VP8 follows AV1");
    pressed("Export type");
    check_that(text_is("Export type", "Current pose") && (row_of("FPS") == REDDO_SKELETON_EXPORT_ROWS) &&
                   (row_of("Bones") != REDDO_SKELETON_EXPORT_ROWS),
               "the current pose has no rows of an animation");
}

// the place in the table of the row `label` of the texture packer, REDDO_SKELETON_EXPORT_ROWS for none
static unsigned int pack_row_of(const char *label)
{
    unsigned int rows[REDDO_SKELETON_EXPORT_SHOWN];
    const unsigned int count = EMBED_CALL(reddo_skeleton_export.rows, ReddoSkeletonExportCfg,
                                          .settings_read = &s_settings, .packer = 1, .rows_out = rows);
    for (unsigned int at = 0u; at < count; at += 1u)
    {
        const char *const own = EMBED_CALL(reddo_skeleton_export.label, ReddoSkeletonExportCfg, .at = rows[at]);
        if (EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = own, .other = label, .cap = NAME_MAX_LEN))
        {
            return rows[at];
        }
    }
    return REDDO_SKELETON_EXPORT_ROWS;
}

// the text `text` typed into the row `label` of the texture packer, and 1 where the row then shows `after`
static int pack_typed(const char *label, const char *text, const char *after)
{
    const unsigned int at = pack_row_of(label);
    char shown[NAME_MAX_LEN];
    // a text of the check is a few bytes
    const unsigned int length = (unsigned int)EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = text, .cap = NAME_MAX_LEN);
    (void)EMBED_CALL(reddo_skeleton_export.typed, ReddoSkeletonExportCfg, .settings = &s_settings, .at = at,
                     .text = text, .length = length);
    EMBED_CALL(reddo_skeleton_export.text, ReddoSkeletonExportCfg, .settings_read = &s_settings, .at = at,
               .text_out = shown, .room = EMBED_SIZEOF(shown));
    return EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = shown, .other = after, .cap = NAME_MAX_LEN) != 0;
}

static void packer_checked(void)
{
    begun(REDDO2D_FORMAT_JSON);
    check_that(row_of("Pack Settings") == REDDO_SKELETON_EXPORT_ROWS, "with no Pack, the dialog has no Pack Settings");
    pressed("Pack");
    check_that((row_of("Pack Settings") != REDDO_SKELETON_EXPORT_ROWS) &&
                   (row_of("Pack source") != REDDO_SKELETON_EXPORT_ROWS) &&
                   (row_of("Pack target") != REDDO_SKELETON_EXPORT_ROWS),
               "with Pack, the dialog has the source, the target and Pack Settings");
    check_that((pack_row_of("Rotation") != REDDO_SKELETON_EXPORT_ROWS) &&
                   (pack_row_of("JPG quality") == REDDO_SKELETON_EXPORT_ROWS) &&
                   (pack_row_of("Bleed") == REDDO_SKELETON_EXPORT_ROWS),
               "the packer shows the rows that its other settings need");
    s_settings.packer.output_format = REDDO2D_PACK_JPG;
    s_settings.packer.premultiply = 0u;
    check_that((pack_row_of("JPG quality") != REDDO_SKELETON_EXPORT_ROWS) &&
                   (pack_row_of("Bleed") != REDDO_SKELETON_EXPORT_ROWS),
               "a JPG has its quality, and straight colors have Bleed");
    s_settings.packer.output_format = REDDO2D_PACK_WEBP;
    check_that((pack_row_of("WEBP quality") != REDDO_SKELETON_EXPORT_ROWS) &&
                   (pack_row_of("JPG quality") == REDDO_SKELETON_EXPORT_ROWS) &&
                   (s_settings.packer.webp_quality == 1.0) && pack_typed("WEBP quality", "0.8", "0.8"),
               "a WEBP has its own quality, which starts with no loss");
    check_that(pack_typed("Max width", "99999", "16384") && pack_typed("Padding X", "4", "4") &&
                   (s_settings.packer.most[0] == 16384.0) && (s_settings.packer.padding[0] == 4.0),
               "a number of the packer stays in its range");
    check_that(pack_typed("Max width", "2^9", "16384") && pack_typed("Max width", "(512+512)*2", "2048") &&
                   pack_typed("Max width", "value/2", "1024") && pack_typed("Max width", "+=24", "1048") &&
                   pack_typed("Max width", "-=24", "1024") && pack_typed("Max width", "*16", "16384"),
               "a number of the packer takes math in the order of its operations");
    check_that(pack_typed("Scale", "1, 0.5 ,0.25", "1, 0.5, 0.25") && (s_settings.packer.scales_count == 3u) &&
                   pack_typed("Scale", "1, wide", "1, 0.5, 0.25") && pack_typed("Scale", "", "1, 0.5, 0.25") &&
                   pack_typed("Scale", "2", "2") && (s_settings.packer.scales_count == 1u),
               "a list of numbers takes each number, and a word changes nothing");
    check_that(pack_typed("Suffix", ",-half", ", -half") && (s_settings.packer.suffixes_count == 2u) &&
                   (s_settings.packer.suffixes[0][0] == '\0') && pack_typed("Suffix", "", ""),
               "a list of texts can have an empty text");
}

static void values_checked(void)
{
    begun(REDDO2D_FORMAT_GIF);
    const int noned = row_of("None") != REDDO_SKELETON_EXPORT_ROWS;
    pressed("Skins");
    pressed("None");
    check_that(!noned && text_is("Skins", "All") && (s_settings.skin_none == 1u),
               "all skins can go out with the skeleton that has none");
    check_that(text_is("Animations", "Current") && (row_of("Animation") == REDDO_SKELETON_EXPORT_ROWS),
               "the current animation needs no name");
    pressed("Animations");
    check_that(text_is("Animations", "All"), "a choice goes from its last word to its first word");
    pressed("Animations");
    check_that(text_is("Animations", "Single") && typed("Animation", "walk") && text_is("Animation", "walk"),
               "a choice leaves out a word that the dialog does not have, and one animation has its name");

    const int was = s_settings.bones != 0u;
    pressed("Bones");
    check_that((was == 0) && (s_settings.bones == 1u) &&
                   EMBED_CALL(reddo_skeleton_export.checked, ReddoSkeletonExportCfg, .settings_read = &s_settings,
                              .at = row_of("Bones")),
               "a press turns a check");

    check_that(typed("FPS", "29.97") && text_is("FPS", "29.97"), "a number keeps each digit");
    check_that(typed("Colors", "900") && text_is("Colors", "256") && typed("Colors", "31.6") && text_is("Colors", "32"),
               "a number stays in its range, and a whole number rounds");
    check_that(typed("Scale", "200") && typed("Scale", "/4") && text_is("Scale", "50"), "a number takes an act");
    check_that(!typed("Scale", "wide") && text_is("Scale", "50"), "a word is no number");
    const int whole = row_of("Range end") == REDDO_SKELETON_EXPORT_ROWS;
    pressed("Range");
    check_that(whole && text_is("Range start", "0") && text_is("Range end", "-1") && typed("Range end", "-1"),
               "Range shows its two frames, and a range with no end is -1");
    pressed("Range");
    check_that((row_of("Range start") == REDDO_SKELETON_EXPORT_ROWS) && (s_settings.range[0] == -1.0),
               "a second press on Range takes each frame again");
    pressed("Crop");
    check_that((s_settings.crop_size[0] == 100.0) && text_is("Crop X", "-50") && text_is("Crop height", "100"),
               "Crop starts as a square round the origin");
    pressed("Crop");
    check_that((s_settings.crop_size[0] == 0.0) && (row_of("Crop X") == REDDO_SKELETON_EXPORT_ROWS),
               "a second press takes Crop off");
    check_that(text_is("Size", "Scale") && (row_of("Fit width") == REDDO_SKELETON_EXPORT_ROWS),
               "the size of an export is a scale at first");
    pressed("Size");
    check_that(text_is("Size", "Fit") && text_is("Fit width", "512") &&
                   (row_of("Enlarge") != REDDO_SKELETON_EXPORT_ROWS) && (row_of("Scale") == REDDO_SKELETON_EXPORT_ROWS),
               "a size to fit has its sides, Enlarge and Pad in place of the scale");
    pressed("Size");
    check_that(text_is("Color dither", "50") && typed("Color dither", "+25") && (s_settings.color_dither == 0.75) &&
                   text_is("Color dither", "75") && typed("Color dither", "300") && (s_settings.color_dither == 1.0),
               "a dither shows in hundredths");
    check_that(text_is("Quality", "8") && typed("Quality", "40") && text_is("Quality", "10"),
               "the quality of a GIF goes to 10");
    s_settings.msaa = 5.0;
    const int near = text_is("Multisample AA", "4");
    pressed("Multisample AA");
    check_that(near && (s_settings.msaa == 8.0) && text_is("Multisample AA", "8"),
               "a choice of numbers shows the one below its setting, and a press takes the next one");
    pressed("Multisample AA");
    pressed("Multisample AA");
    check_that((s_settings.msaa == 0.0) && text_is("Multisample AA", "None"),
               "the choice goes from its last number to its first one");
    check_that(text_is("Alpha dither type", "Pattern") && text_is("Alpha dither option", "Normal"),
               "the alpha dither has a type and an option");
}

// the place of the row `label` on its slider, and -1 for a row with no slider
static float share_of(const char *label)
{
    return EMBED_CALL(reddo_skeleton_export.share, ReddoSkeletonExportCfg, .settings_read = &s_settings,
                      .at = row_of(label));
}

static void slid(const char *label, float share)
{
    EMBED_CALL(reddo_skeleton_export.slid, ReddoSkeletonExportCfg, .settings = &s_settings, .at = row_of(label),
               .share = share);
}

static void sliders_checked(void)
{
    begun(REDDO2D_FORMAT_GIF);
    slid("Scale", 1.0f);
    const int most = text_is("Scale", "200") && (share_of("Scale") == 1.0f);
    slid("Scale", 0.0f);
    check_that(most && text_is("Scale", "1") && (share_of("Scale") == 0.0f),
               "a slider goes from the least number of its row to the most one of the slider");
    check_that(typed("Scale", "300") && text_is("Scale", "300") && (share_of("Scale") == 1.0f),
               "a number past the slider stands at its end");
    slid("Color dither", 0.5f);
    check_that((s_settings.color_dither == 0.5) && text_is("Color dither", "50"),
               "a slider puts the setting behind the number on show");
    slid("Pause after", 0.25f);
    check_that(text_is("Pause after", "2.5"), "the slider of the seconds goes in tenths");
    pressed("Crop");
    check_that((share_of("Crop X") < 0.0f) && (share_of("Export type") < 0.0f), "a number with no range has no slider");
    EMBED_CALL(reddo_skeleton_export.chose, ReddoSkeletonExportCfg, .settings = &s_settings, .at = row_of("Animations"),
               .word = REDDO2D_EXPORT_SINGLE);
    check_that(text_is("Animations", "Single") &&
                   (EMBED_CALL(reddo_skeleton_export.chosen, ReddoSkeletonExportCfg, .settings_read = &s_settings,
                               .at = row_of("Animations")) == REDDO2D_EXPORT_SINGLE) &&
                   (EMBED_CALL(reddo_skeleton_export.word, ReddoSkeletonExportCfg, .at = row_of("Animations"),
                               .word = REDDO2D_EXPORT_CURRENT) != EMBED_NULL),
               "a choice takes a word at once");
}

// 1 where the row `label` has the note `note`
static int note_is(const char *label, const char *note)
{
    char own[64];
    EMBED_CALL(reddo_skeleton_export.note, ReddoSkeletonExportCfg, .settings_read = &s_settings, .at = row_of(label),
               .text_out = own, .room = EMBED_SIZEOF(own));
    return EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = own, .other = note, .cap = EMBED_SIZEOF(own)) != 0;
}

static void notes_checked(void)
{
    begun(REDDO2D_FORMAT_GIF);
    check_that(note_is("Smoothing", "Bilinear 80%") && typed("Smoothing", "11") && note_is("Smoothing", "Bicubic") &&
                   typed("Smoothing", "0") && note_is("Smoothing", ""),
               "Smoothing has the name of its filter beside it");
    check_that(typed("FPS", "20") && note_is("FPS", "0.05 seconds/frame") && note_is("Pause after", "seconds"),
               "FPS has the seconds of a frame beside it");
    check_that(note_is("Quality", "High (default)") && note_is("Colors", "") && note_is("Bones", ""),
               "a setting with no note has an empty text");
    begun(REDDO2D_FORMAT_PNG);
    check_that(note_is("Compression", "Medium (default)") && typed("Compression", "9") &&
                   note_is("Compression", "Maximum (slowest)"),
               "Compression has its note");
    begun(REDDO2D_FORMAT_PSD);
    check_that(note_is("Encoding", "Fast, small (default)"), "a choice has its note");
    begun(REDDO2D_FORMAT_JPEG);
    check_that(typed("Quality", "70") && note_is("Quality", "Medium"), "the quality of a JPEG has notes of its own");
}

static void colors_checked(void)
{
    begun(REDDO2D_FORMAT_GIF);
    const int clear = row_of("Background") == REDDO_SKELETON_EXPORT_ROWS;
    pressed("Matte");
    const int matted = clear && text_is("Background", "ffffffff") && typed("Background", "102030") &&
                       (s_settings.background == 0xff102030u);
    pressed("Transparent");
    check_that(matted && text_is("Background", "102030ff") && (row_of("Matte") == REDDO_SKELETON_EXPORT_ROWS),
               "a transparent GIF has a color with Matte alone, and another GIF has its Background");
    begun(REDDO2D_FORMAT_PNG);
    check_that((row_of("Background") == REDDO_SKELETON_EXPORT_ROWS) &&
                   EMBED_CALL(reddo_skeleton_export.checked, ReddoSkeletonExportCfg, .settings_read = &s_settings,
                              .at = row_of("Transparent")),
               "an export starts with no background");
    pressed("Transparent");
    check_that((s_settings.has_background == 1u) && text_is("Background", "ffffffff"),
               "a background with no color is white");
    check_that(typed("Background", "ff8000") && (s_settings.has_background == 1u) &&
                   (s_settings.background == 0xffff8000u) && text_is("Background", "ff8000ff"),
               "six digits are a color with no clear part");
    check_that(typed("Background", "ff800040") && (s_settings.background == 0x40ff8000u) &&
                   text_is("Background", "ff800040"),
               "eight digits have the alpha last");
    check_that(!typed("Background", "ff80") && (s_settings.background == 0x40ff8000u), "four digits are no color");
    check_that(typed("Background", "") && (s_settings.has_background == 0u), "an empty text takes the background off");
}

static void formats_checked(void)
{
    const char *const gif =
        EMBED_CALL(reddo_skeleton_export.format, ReddoSkeletonExportCfg, .format = REDDO2D_FORMAT_GIF);
    check_that((gif != EMBED_NULL) && EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = gif, .other = "GIF", .cap = 8u),
               "a format has its name");
    check_that(EMBED_CALL(reddo_skeleton_export.format, ReddoSkeletonExportCfg, .format = REDDO2D_FORMATS) ==
                   EMBED_NULL,
               "a number past the formats has no name");
}

int program_main(int word_count, char **words)
{
    (void)word_count;
    (void)words;
    formats_checked();
    rows_checked();
    values_checked();
    packer_checked();
    sliders_checked();
    notes_checked();
    colors_checked();
    return check_ended();
}
