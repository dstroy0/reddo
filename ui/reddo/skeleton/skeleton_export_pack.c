// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// skeleton_export_pack.c: the rows of the Pack Settings dialog, in the order of the texture packer of Spine. They are
// the regions, the padding, the pages, the hints for the program that loads the atlas, the output and the options. JPG
// quality shows for JPG pages alone, and Bleed shows with no Premultiply alpha
#include "skeleton_export_internal.h"

#include "../../../includes/reddo/reddo2d/pack_rects.h"
#include "../../../includes/reddo/reddo2d/png_write.h"

#define PACK_ROW_CHECK(label_, member_) {.label = (label_), .place = EXPORT_AT(packer.member_)}
#define PACK_ROW_NUMBER(label_, member_, least_, most_)                                                                \
    {.label = (label_),                                                                                                \
     .form = REDDO_SKELETON_EXPORT_NUMBER,                                                                             \
     .place = EXPORT_AT(packer.member_),                                                                               \
     .least = (least_),                                                                                                \
     .most = (most_),                                                                                                  \
     .whole = 1u}
#define PACK_ROW_CHOICE(label_, member_, ...)                                                                          \
    {                                                                                                                  \
        .label = (label_), .form = REDDO_SKELETON_EXPORT_CHOICE, .place = EXPORT_AT(packer.member_), .words = {        \
            __VA_ARGS__                                                                                                \
        }                                                                                                              \
    }
#define PACK_FILTERS                                                                                                   \
    "skeleton.export-word.nearest", "skeleton.export-word.linear", "skeleton.export-word.mipmap",                      \
        "skeleton.export-word.mipmapnearestnearest", "skeleton.export-word.mipmaplinearnearest",                       \
        "skeleton.export-word.mipmapnearestlinear", "skeleton.export-word.mipmaplinearlinear"
#define PACK_WRAPS                                                                                                     \
    "skeleton.export-word.clamptoedge", "skeleton.export-word.repeat", "skeleton.export-word.mirroredrepeat"

static const ExportRow s_pack_rows[] = {
    PACK_ROW_CHECK("skeleton.export-row.strip-whitespace-x", strip_x),
    PACK_ROW_CHECK("skeleton.export-row.strip-whitespace-y", strip_y),
    PACK_ROW_CHECK("skeleton.export-row.rotation", rotation),
    PACK_ROW_CHECK("skeleton.export-row.alias", alias),
    PACK_ROW_CHECK("skeleton.export-row.ignore-blank-images", ignore_blank),
    PACK_ROW_NUMBER("skeleton.export-row.alpha-threshold", alpha_threshold, 0.0, 255.0),
    PACK_ROW_NUMBER("skeleton.export-row.padding-x", padding[0], 0.0, REDDO2D_PACK_PADDING_MOST),
    PACK_ROW_NUMBER("skeleton.export-row.padding-y", padding[1], 0.0, REDDO2D_PACK_PADDING_MOST),
    PACK_ROW_CHECK("skeleton.export-row.edge-padding", edge_padding),
    PACK_ROW_CHECK("skeleton.export-row.duplicate-padding", duplicate_padding),
    PACK_ROW_NUMBER("skeleton.export-row.min-width", least[0], 1.0, REDDO2D_PNG_SIDE),
    PACK_ROW_NUMBER("skeleton.export-row.min-height", least[1], 1.0, REDDO2D_PNG_SIDE),
    PACK_ROW_NUMBER("skeleton.export-row.max-width", most[0], 1.0, REDDO2D_PNG_SIDE),
    PACK_ROW_NUMBER("skeleton.export-row.max-height", most[1], 1.0, REDDO2D_PNG_SIDE),
    PACK_ROW_CHECK("skeleton.export-row.power-of-two", power_of_two),
    PACK_ROW_CHECK("skeleton.export-row.divisible-by-4", multiple_of_four),
    PACK_ROW_CHECK("skeleton.export-row.square", square),
    PACK_ROW_CHOICE("skeleton.export-row.filter-min", filters[0], PACK_FILTERS),
    PACK_ROW_CHOICE("skeleton.export-row.filter-mag", filters[1], PACK_FILTERS),
    PACK_ROW_CHOICE("skeleton.export-row.wrap-x", wraps[0], PACK_WRAPS),
    PACK_ROW_CHOICE("skeleton.export-row.wrap-y", wraps[1], PACK_WRAPS),
    PACK_ROW_CHOICE("skeleton.export-row.format", pixel_format, "skeleton.export-word.rgba8888",
                    "skeleton.export-word.rgba4444", "skeleton.export-word.rgb888", "skeleton.export-word.rgb565",
                    "skeleton.export-word.alpha", "skeleton.export-word.luminancealpha",
                    "skeleton.export-word.intensity"),
    PACK_ROW_CHOICE("skeleton.export-row.output-format", output_format, "skeleton.export-word.png",
                    "skeleton.export-word.jpg", "skeleton.export-word.webp"),
    {.label = "skeleton.export-row.jpg-quality",
     .form = REDDO_SKELETON_EXPORT_NUMBER,
     .place = EXPORT_AT(packer.jpeg_quality),
     .when = EXPORT_AT(packer.output_format),
     .when_is = REDDO2D_PACK_JPG,
     .most = 1.0},
    {.label = "skeleton.export-row.webp-quality",
     .form = REDDO_SKELETON_EXPORT_NUMBER,
     .place = EXPORT_AT(packer.webp_quality),
     .when = EXPORT_AT(packer.output_format),
     .when_is = REDDO2D_PACK_WEBP,
     .most = 1.0},
    PACK_ROW_CHOICE("skeleton.export-row.packing", packing, "skeleton.export-word.rectangles",
                    "skeleton.export-word.polygons", "skeleton.export-word.grid"),
    PACK_ROW_CHECK("skeleton.export-row.premultiply-alpha", premultiply),
    {.label = "skeleton.export-row.bleed",
     .place = EXPORT_AT(packer.bleed),
     .when = EXPORT_AT(packer.premultiply),
     .when_is = 0u},
    {.label = "skeleton.export-row.scale",
     .form = REDDO_SKELETON_EXPORT_NUMBERS,
     .place = EXPORT_AT(packer.scales),
     .least = 0.01,
     .most = 100.0,
     .count_place = EXPORT_AT(packer.scales_count)},
    {.label = "skeleton.export-row.suffix",
     .form = REDDO_SKELETON_EXPORT_TEXTS,
     .place = EXPORT_AT(packer.suffixes),
     .count_place = EXPORT_AT(packer.suffixes_count)},
    PACK_ROW_CHOICE("skeleton.export-row.resample", resamplings[0], "skeleton.export-word.auto",
                    "skeleton.export-word.nearest", "skeleton.export-word.bilinear", "skeleton.export-word.bicubic"),
    {.label = "skeleton.export-row.atlas-extension",
     .form = REDDO_SKELETON_EXPORT_TEXT,
     .place = EXPORT_AT(packer.atlas_extension),
     .room = REDDO2D_SETTING_BYTES},
    PACK_ROW_CHECK("skeleton.export-row.combine-subdirectories", combine_folders),
    PACK_ROW_CHECK("skeleton.export-row.flatten-paths", flatten_paths),
    PACK_ROW_CHECK("skeleton.export-row.indexes", use_indexes),
    PACK_ROW_CHECK("skeleton.export-row.legacy-output", legacy),
    PACK_ROW_CHECK("skeleton.export-row.debug", debug),
    PACK_ROW_CHECK("skeleton.export-row.auto-scale", auto_scale),
    PACK_ROW_CHECK("skeleton.export-row.fast", fast),
    PACK_ROW_CHECK("skeleton.export-row.pretty-print", pretty),
    {.label = "skeleton.export-row.current-project", .formats = 1u, .place = EXPORT_AT(packer.current_project)},
};
#define PACK_TABLE_ROWS ((unsigned int)(EMBED_SIZEOF(s_pack_rows) / EMBED_SIZEOF(s_pack_rows[0])))
_Static_assert((REDDO_SKELETON_EXPORT_SHOWN + PACK_TABLE_ROWS) <= REDDO_SKELETON_EXPORT_ROWS,
               "skeleton_export_pack.c: the rows pass REDDO_SKELETON_EXPORT_ROWS");

const ExportRow *skeleton_export_pack_row(unsigned int at)
{
    return &s_pack_rows[(at < PACK_TABLE_ROWS) ? at : 0u];
}

unsigned int skeleton_export_pack_rows(void)
{
    return PACK_TABLE_ROWS;
}
