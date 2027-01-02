// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// skeleton_rules_test.c: the check of the ruleset of a skeleton (rulesets/skeleton.rrs) through the tables that the
// read takes from it (skeleton_rules.c). The check holds the keys of each record with their places and types. It holds
// the words of each table and the default of each value too. Each timeline of the read has its rows in the ruleset
#include "../../../../../../includes/reddo/reddo2d/rules.h"
#include "../../../../../../includes/reddo/reddo2d/skeleton.h"
#include "../../../../../../includes/reddo/reddo2d/skeleton_internal.h"
#include "../../../check/check.h"
#include "platform/platform.h"

static Reddo2dRules s_rules;

// the keys of each record
static const StatementKey s_bone_keys[] = {{"x", REDDO2D_BONE_X, STATEMENT_NUMBER, 0u},
                                           {"y", REDDO2D_BONE_Y, STATEMENT_NUMBER, 0u},
                                           {"rotation", REDDO2D_BONE_ROTATION, STATEMENT_NUMBER, 0u},
                                           {"scaleX", REDDO2D_BONE_SCALE_X, STATEMENT_NUMBER, 0u},
                                           {"scaleY", REDDO2D_BONE_SCALE_Y, STATEMENT_NUMBER, 0u},
                                           {"shearX", REDDO2D_BONE_SHEAR_X, STATEMENT_NUMBER, 0u},
                                           {"shearY", REDDO2D_BONE_SHEAR_Y, STATEMENT_NUMBER, 0u},
                                           {"length", REDDO2D_BONE_LENGTH, STATEMENT_NUMBER, 0u},
                                           {"inherit", REDDO2D_BONE_INHERIT, STATEMENT_WORD, SKELETON_WORDS_INHERIT},
                                           {"transform", REDDO2D_BONE_INHERIT, STATEMENT_WORD, SKELETON_WORDS_INHERIT},
                                           {"skin", REDDO2D_BONE_SKIN, STATEMENT_TRUTH, 0u},
                                           {"color", REDDO2D_BONE_COLOR, STATEMENT_COLOR, 0u},
                                           {"icon", 0u, STATEMENT_NAME, 0u},
                                           {"iconSize", REDDO2D_BONE_ICON_SIZE, STATEMENT_NUMBER, 0u},
                                           {"iconRotation", REDDO2D_BONE_ICON_ROTATION, STATEMENT_NUMBER, 0u},
                                           {"side", REDDO2D_BONE_SIDE, STATEMENT_NUMBER, 0u},
                                           {"front", REDDO2D_BONE_FRONT, STATEMENT_NUMBER, 0u},
                                           {"bar", REDDO2D_BONE_BAR, STATEMENT_TRUTH, 0u},
                                           {"visible", REDDO2D_BONE_VISIBLE, STATEMENT_TRUTH, 0u},
                                           {"name", REDDO2D_BONE_NAME, STATEMENT_TRUTH, 0u},
                                           {"select", REDDO2D_BONE_SELECT, STATEMENT_TRUTH, 0u}};
static const StatementKey s_slot_keys[] = {{"attachment", 0u, STATEMENT_NAME, 0u},
                                           {"color", REDDO2D_SLOT_COLOR, STATEMENT_COLOR, 0u},
                                           {"dark", REDDO2D_SLOT_DARK, STATEMENT_DARK, 0u},
                                           {"blend", REDDO2D_SLOT_BLEND, STATEMENT_WORD, SKELETON_WORDS_BLEND},
                                           {"visible", REDDO2D_SLOT_VISIBLE, STATEMENT_TRUTH, 0u}};
static const StatementKey s_skin_keys[] = {{"bones", 0u, STATEMENT_LIST, 0u},     {"ik", 0u, STATEMENT_LIST, 0u},
                                           {"transform", 0u, STATEMENT_LIST, 0u}, {"path", 0u, STATEMENT_LIST, 0u},
                                           {"physics", 0u, STATEMENT_LIST, 0u},   {"slider", 0u, STATEMENT_LIST, 0u},
                                           {"export", 0u, STATEMENT_TRUTH, 0u}};
static const StatementKey s_ik_keys[] = {{"order", REDDO2D_CONSTRAINT_ORDER, STATEMENT_NUMBER, 0u},
                                         {"skin", REDDO2D_CONSTRAINT_SKIN, STATEMENT_TRUTH, 0u},
                                         {"bones", 0u, STATEMENT_LIST, 0u},
                                         {"target", 0u, STATEMENT_NAME, 0u},
                                         {"mix", REDDO2D_IK_MIX, STATEMENT_NUMBER, 0u},
                                         {"softness", REDDO2D_IK_SOFTNESS, STATEMENT_NUMBER, 0u},
                                         {"bendPositive", REDDO2D_IK_BEND_POSITIVE, STATEMENT_TRUTH, 0u},
                                         {"compress", REDDO2D_IK_COMPRESS, STATEMENT_TRUTH, 0u},
                                         {"stretch", REDDO2D_IK_STRETCH, STATEMENT_TRUTH, 0u},
                                         {"uniform", REDDO2D_IK_UNIFORM, STATEMENT_TRUTH, 0u},
                                         {"scaleY", REDDO2D_IK_SCALE_Y, STATEMENT_WORD, SKELETON_WORDS_SCALE}};
static const StatementKey s_transform_keys[] = {{"order", REDDO2D_CONSTRAINT_ORDER, STATEMENT_NUMBER, 0u},
                                                {"skin", REDDO2D_CONSTRAINT_SKIN, STATEMENT_TRUTH, 0u},
                                                {"bones", 0u, STATEMENT_LIST, 0u},
                                                {"target", 0u, STATEMENT_NAME, 0u},
                                                {"rotation", REDDO2D_TRANSFORM_ROTATION, STATEMENT_NUMBER, 0u},
                                                {"x", REDDO2D_TRANSFORM_X, STATEMENT_NUMBER, 0u},
                                                {"y", REDDO2D_TRANSFORM_Y, STATEMENT_NUMBER, 0u},
                                                {"scaleX", REDDO2D_TRANSFORM_SCALE_X, STATEMENT_NUMBER, 0u},
                                                {"scaleY", REDDO2D_TRANSFORM_SCALE_Y, STATEMENT_NUMBER, 0u},
                                                {"shearY", REDDO2D_TRANSFORM_SHEAR_Y, STATEMENT_NUMBER, 0u},
                                                {"mixRotate", REDDO2D_TRANSFORM_MIX_ROTATE, STATEMENT_NUMBER, 0u},
                                                {"mixX", REDDO2D_TRANSFORM_MIX_X, STATEMENT_NUMBER, 0u},
                                                {"mixY", REDDO2D_TRANSFORM_MIX_Y, STATEMENT_NUMBER, 0u},
                                                {"mixScaleX", REDDO2D_TRANSFORM_MIX_SCALE_X, STATEMENT_NUMBER, 0u},
                                                {"mixScaleY", REDDO2D_TRANSFORM_MIX_SCALE_Y, STATEMENT_NUMBER, 0u},
                                                {"mixShearY", REDDO2D_TRANSFORM_MIX_SHEAR_Y, STATEMENT_NUMBER, 0u},
                                                {"local", REDDO2D_TRANSFORM_LOCAL, STATEMENT_TRUTH, 0u},
                                                {"relative", REDDO2D_TRANSFORM_RELATIVE, STATEMENT_TRUTH, 0u},
                                                {"localTarget", REDDO2D_TRANSFORM_LOCAL_TARGET, STATEMENT_TRUTH, 0u},
                                                {"clamp", REDDO2D_TRANSFORM_CLAMP, STATEMENT_TRUTH, 0u}};
static const StatementKey s_path_keys[] = {
    {"order", REDDO2D_CONSTRAINT_ORDER, STATEMENT_NUMBER, 0u},
    {"skin", REDDO2D_CONSTRAINT_SKIN, STATEMENT_TRUTH, 0u},
    {"bones", 0u, STATEMENT_LIST, 0u},
    {"target", 0u, STATEMENT_NAME, 0u},
    {"positionMode", REDDO2D_PATH_POSITION_MODE, STATEMENT_WORD, SKELETON_WORDS_POSITION},
    {"spacingMode", REDDO2D_PATH_SPACING_MODE, STATEMENT_WORD, SKELETON_WORDS_SPACING},
    {"rotateMode", REDDO2D_PATH_ROTATE_MODE, STATEMENT_WORD, SKELETON_WORDS_ROTATE},
    {"rotation", REDDO2D_PATH_ROTATION, STATEMENT_NUMBER, 0u},
    {"position", REDDO2D_PATH_POSITION, STATEMENT_NUMBER, 0u},
    {"spacing", REDDO2D_PATH_SPACING, STATEMENT_NUMBER, 0u},
    {"mixRotate", REDDO2D_PATH_MIX_ROTATE, STATEMENT_NUMBER, 0u},
    {"mixX", REDDO2D_PATH_MIX_X, STATEMENT_NUMBER, 0u},
    {"mixY", REDDO2D_PATH_MIX_Y, STATEMENT_NUMBER, 0u}};
static const StatementKey s_physics_keys[] = {
    {"order", REDDO2D_CONSTRAINT_ORDER, STATEMENT_NUMBER, 0u},
    {"skin", REDDO2D_CONSTRAINT_SKIN, STATEMENT_TRUTH, 0u},
    {"bone", 0u, STATEMENT_LIST, 0u},
    {"x", REDDO2D_PHYSICS_X, STATEMENT_NUMBER, 0u},
    {"y", REDDO2D_PHYSICS_Y, STATEMENT_NUMBER, 0u},
    {"rotate", REDDO2D_PHYSICS_ROTATE, STATEMENT_NUMBER, 0u},
    {"scaleX", REDDO2D_PHYSICS_SCALE_X, STATEMENT_NUMBER, 0u},
    {"shearX", REDDO2D_PHYSICS_SHEAR_X, STATEMENT_NUMBER, 0u},
    {"limit", REDDO2D_PHYSICS_LIMIT, STATEMENT_NUMBER, 0u},
    {"fps", REDDO2D_PHYSICS_FPS, STATEMENT_NUMBER, 0u},
    {"inertia", REDDO2D_PHYSICS_INERTIA, STATEMENT_NUMBER, 0u},
    {"strength", REDDO2D_PHYSICS_STRENGTH, STATEMENT_NUMBER, 0u},
    {"damping", REDDO2D_PHYSICS_DAMPING, STATEMENT_NUMBER, 0u},
    {"mass", REDDO2D_PHYSICS_MASS, STATEMENT_NUMBER, 0u},
    {"wind", REDDO2D_PHYSICS_WIND, STATEMENT_NUMBER, 0u},
    {"gravity", REDDO2D_PHYSICS_GRAVITY, STATEMENT_NUMBER, 0u},
    {"mix", REDDO2D_PHYSICS_MIX, STATEMENT_NUMBER, 0u},
    {"inertiaGlobal", REDDO2D_PHYSICS_INERTIA_GLOBAL, STATEMENT_TRUTH, 0u},
    {"strengthGlobal", REDDO2D_PHYSICS_INERTIA_GLOBAL + 1u, STATEMENT_TRUTH, 0u},
    {"dampingGlobal", REDDO2D_PHYSICS_INERTIA_GLOBAL + 2u, STATEMENT_TRUTH, 0u},
    {"massGlobal", REDDO2D_PHYSICS_INERTIA_GLOBAL + 3u, STATEMENT_TRUTH, 0u},
    {"windGlobal", REDDO2D_PHYSICS_INERTIA_GLOBAL + 4u, STATEMENT_TRUTH, 0u},
    {"gravityGlobal", REDDO2D_PHYSICS_INERTIA_GLOBAL + 5u, STATEMENT_TRUTH, 0u},
    {"mixGlobal", REDDO2D_PHYSICS_INERTIA_GLOBAL + 6u, STATEMENT_TRUTH, 0u},
    {"scaleY", REDDO2D_PHYSICS_SCALE_Y, STATEMENT_WORD, SKELETON_WORDS_SCALE}};
static const StatementKey s_slider_keys[] = {
    {"order", REDDO2D_CONSTRAINT_ORDER, STATEMENT_NUMBER, 0u},
    {"skin", REDDO2D_CONSTRAINT_SKIN, STATEMENT_TRUTH, 0u},
    {"animation", 0u, STATEMENT_NAME, 0u},
    {"bone", 0u, STATEMENT_LIST, 0u},
    {"time", REDDO2D_SLIDER_TIME, STATEMENT_NUMBER, 0u},
    {"mix", REDDO2D_SLIDER_MIX, STATEMENT_NUMBER, 0u},
    {"loop", REDDO2D_SLIDER_LOOP, STATEMENT_TRUTH, 0u},
    {"additive", REDDO2D_SLIDER_ADDITIVE, STATEMENT_TRUTH, 0u},
    {"local", REDDO2D_SLIDER_LOCAL, STATEMENT_TRUTH, 0u},
    {"property", REDDO2D_SLIDER_PROPERTY, STATEMENT_WORD, SKELETON_WORDS_PROPERTY},
    {"from", REDDO2D_SLIDER_FROM, STATEMENT_NUMBER, 0u},
    {"to", REDDO2D_SLIDER_TO, STATEMENT_NUMBER, 0u},
    {"scale", REDDO2D_SLIDER_SCALE, STATEMENT_NUMBER, 0u},
    {"max", REDDO2D_SLIDER_MAX, STATEMENT_NUMBER, 0u}};
static const StatementKey s_event_keys[] = {
    {"int", REDDO2D_EVENT_INT, STATEMENT_NUMBER, 0u},       {"float", REDDO2D_EVENT_FLOAT, STATEMENT_NUMBER, 0u},
    {"volume", REDDO2D_EVENT_VOLUME, STATEMENT_NUMBER, 0u}, {"balance", REDDO2D_EVENT_BALANCE, STATEMENT_NUMBER, 0u},
    {"string", REDDO2D_EVENT_STRING, STATEMENT_TEXT, 0u},   {"audio", REDDO2D_EVENT_AUDIO, STATEMENT_TEXT, 0u}};
static const StatementKey s_head_keys[] = {{"x", SKELETON_HEAD_X, STATEMENT_NUMBER, 0u},
                                           {"y", SKELETON_HEAD_Y, STATEMENT_NUMBER, 0u},
                                           {"fps", SKELETON_HEAD_FPS, STATEMENT_NUMBER, 0u},
                                           {"referenceScale", SKELETON_HEAD_REFERENCE_SCALE, STATEMENT_NUMBER, 0u},
                                           {"imagesEnabled", SKELETON_HEAD_IMAGES_ENABLED, STATEMENT_TRUTH, 0u},
                                           {"audioEnabled", SKELETON_HEAD_AUDIO_ENABLED, STATEMENT_TRUTH, 0u},
                                           {"blendAmounts", SKELETON_HEAD_BLEND_AMOUNTS, STATEMENT_TRUTH, 0u},
                                           {"images", SKELETON_HEAD_IMAGES, STATEMENT_TEXT, 0u},
                                           {"audio", SKELETON_HEAD_AUDIO, STATEMENT_TEXT, 0u},
                                           {"hash", SKELETON_HEAD_HASH, STATEMENT_TEXT, 0u},
                                           {"spine", SKELETON_HEAD_SPINE, STATEMENT_TEXT, 0u}};
static const StatementKey s_layout_keys[] = {{"columns", SKELETON_LAYOUT_COLUMNS, STATEMENT_NUMBER, 0u},
                                             {"members", 1u, STATEMENT_NUMBER, 0u}};
static const StatementKey s_animation_keys[] = {{"start", SKELETON_SEQUENCE_START, STATEMENT_NUMBER, 0u},
                                                {"layered", SKELETON_SEQUENCE_LAYERED, STATEMENT_TRUTH, 0u},
                                                {"export", SKELETON_SEQUENCE_EXPORT, STATEMENT_TRUTH, 0u},
                                                {"additive", SKELETON_SEQUENCE_ADDITIVE, STATEMENT_TRUTH, 0u},
                                                {"yaw", SKELETON_SEQUENCE_YAW, STATEMENT_NUMBER, 0u}};
static const double s_head_defaults[SKELETON_HEAD_VALUES] = {0.0, 0.0, 30.0, 100.0, 1.0, 0.0, 1.0};
static const double s_animation_defaults[SKELETON_SEQUENCE_VALUES] = {0.0, 0.0, 1.0, 0.0, 0.0};
// the first word of the line of each record
static const char *const s_statements[SKELETON_RULES] = {
    "bone",       "slot",        "ik",         "transform",  "path",       "physics",    "slider",     "event",
    "event",      "skin",        "tag",        "shape",      "attachment", "attachment", "attachment", "attachment",
    "attachment", "attachment",  "attachment", "attachment", "psd",        "skeleton",   "size",       "layout",
    "animation",  "placeholder", "strings",    "end",        "time",       "order",      "color"};
// the lists of each type of an attachment, as bits of the SKELETON_LIST_*
static const unsigned int s_lists[REDDO2D_ATTACHMENT_PLACEHOLDER] = {0u, 0x30u, 0u, 0x30u, 0x37u, 0u, 0x38u};
static const StatementKey s_tag_keys[] = {{"from", 0u, STATEMENT_NUMBER, 0u},
                                          {"to", 1u, STATEMENT_NUMBER, 0u},
                                          {"direction", 2u, STATEMENT_WORD, SKELETON_WORDS_DIRECTION}};

// the keys of the sequence of an attachment, and their count
#define SKELETON_SEQUENCE_KEYS                                                                                         \
    {"count", REDDO2D_ATTACHMENT_SEQUENCE_COUNT, STATEMENT_NUMBER, 0u},                                                \
        {"start", REDDO2D_ATTACHMENT_SEQUENCE_START, STATEMENT_NUMBER, 0u},                                            \
        {"digits", REDDO2D_ATTACHMENT_SEQUENCE_DIGITS, STATEMENT_NUMBER, 0u},                                          \
        {"setup", REDDO2D_ATTACHMENT_SEQUENCE_SETUP, STATEMENT_NUMBER, 0u}
// the key of `Export`, which each type of attachment has
#define SKELETON_EXPORT_KEY {"export", REDDO2D_ATTACHMENT_EXPORT, STATEMENT_TRUTH, 0u}
// the keys of each type of attachment, and of a shape
static const StatementKey s_region_keys[] = {{"name", REDDO2D_LINKED_NAME, STATEMENT_TEXT, 0u},
                                             {"path", 0u, STATEMENT_NAME, 0u},
                                             {"x", REDDO2D_ATTACHMENT_X, STATEMENT_NUMBER, 0u},
                                             {"y", REDDO2D_ATTACHMENT_Y, STATEMENT_NUMBER, 0u},
                                             {"rotation", REDDO2D_ATTACHMENT_ROTATION, STATEMENT_NUMBER, 0u},
                                             {"scaleX", REDDO2D_ATTACHMENT_SCALE_X, STATEMENT_NUMBER, 0u},
                                             {"scaleY", REDDO2D_ATTACHMENT_SCALE_Y, STATEMENT_NUMBER, 0u},
                                             {"width", REDDO2D_ATTACHMENT_WIDTH, STATEMENT_NUMBER, 0u},
                                             {"height", REDDO2D_ATTACHMENT_HEIGHT, STATEMENT_NUMBER, 0u},
                                             {"color", REDDO2D_ATTACHMENT_COLOR, STATEMENT_COLOR, 0u},
                                             SKELETON_EXPORT_KEY,
                                             SKELETON_SEQUENCE_KEYS};
static const StatementKey s_point_keys[] = {{"x", REDDO2D_ATTACHMENT_X, STATEMENT_NUMBER, 0u},
                                            {"y", REDDO2D_ATTACHMENT_Y, STATEMENT_NUMBER, 0u},
                                            {"rotation", REDDO2D_ATTACHMENT_ROTATION, STATEMENT_NUMBER, 0u},
                                            {"color", REDDO2D_ATTACHMENT_COLOR, STATEMENT_COLOR, 0u},
                                            SKELETON_EXPORT_KEY};
static const StatementKey s_clipping_keys[] = {{"end", 0u, STATEMENT_NAME, 0u},
                                               {"color", REDDO2D_ATTACHMENT_COLOR, STATEMENT_COLOR, 0u},
                                               SKELETON_EXPORT_KEY,
                                               {"inverse", REDDO2D_ATTACHMENT_INVERSE, STATEMENT_TRUTH, 0u},
                                               {"convex", REDDO2D_ATTACHMENT_CONVEX, STATEMENT_TRUTH, 0u},
                                               {"unweighted", REDDO2D_ATTACHMENT_UNWEIGHTED, STATEMENT_NUMBER, 0u}};
static const StatementKey s_mesh_keys[] = {{"name", REDDO2D_LINKED_NAME, STATEMENT_TEXT, 0u},
                                           {"path", 0u, STATEMENT_NAME, 0u},
                                           {"rotation", REDDO2D_ATTACHMENT_ROTATION, STATEMENT_NUMBER, 0u},
                                           {"scaleX", REDDO2D_ATTACHMENT_SCALE_X, STATEMENT_NUMBER, 0u},
                                           {"scaleY", REDDO2D_ATTACHMENT_SCALE_Y, STATEMENT_NUMBER, 0u},
                                           {"width", REDDO2D_ATTACHMENT_WIDTH, STATEMENT_NUMBER, 0u},
                                           {"height", REDDO2D_ATTACHMENT_HEIGHT, STATEMENT_NUMBER, 0u},
                                           {"color", REDDO2D_ATTACHMENT_COLOR, STATEMENT_COLOR, 0u},
                                           {"hull", REDDO2D_ATTACHMENT_HULL, STATEMENT_NUMBER, 0u},
                                           {"wireframe", REDDO2D_ATTACHMENT_WIREFRAME, STATEMENT_TRUTH, 0u},
                                           {"unweighted", REDDO2D_ATTACHMENT_UNWEIGHTED, STATEMENT_NUMBER, 0u},
                                           SKELETON_EXPORT_KEY,
                                           SKELETON_SEQUENCE_KEYS};
static const StatementKey s_linked_keys[] = {{"name", REDDO2D_LINKED_NAME, STATEMENT_TEXT, 0u},
                                             {"path", 0u, STATEMENT_NAME, 0u},
                                             {"parent", REDDO2D_LINKED_PARENT, STATEMENT_TEXT, 0u},
                                             {"skin", REDDO2D_LINKED_SKIN, STATEMENT_TEXT, 0u},
                                             {"slot", REDDO2D_LINKED_SLOT, STATEMENT_TEXT, 0u},
                                             {"timelines", REDDO2D_ATTACHMENT_TIMELINES, STATEMENT_TRUTH, 0u},
                                             {"width", REDDO2D_ATTACHMENT_WIDTH, STATEMENT_NUMBER, 0u},
                                             {"height", REDDO2D_ATTACHMENT_HEIGHT, STATEMENT_NUMBER, 0u},
                                             {"color", REDDO2D_ATTACHMENT_COLOR, STATEMENT_COLOR, 0u},
                                             SKELETON_EXPORT_KEY,
                                             SKELETON_SEQUENCE_KEYS};
static const StatementKey s_route_keys[] = {{"closed", REDDO2D_ATTACHMENT_CLOSED, STATEMENT_TRUTH, 0u},
                                            {"constantSpeed", REDDO2D_ATTACHMENT_CONSTANT_SPEED, STATEMENT_TRUTH, 0u},
                                            {"color", REDDO2D_ATTACHMENT_COLOR, STATEMENT_COLOR, 0u},
                                            SKELETON_EXPORT_KEY,
                                            {"unweighted", REDDO2D_ATTACHMENT_UNWEIGHTED, STATEMENT_NUMBER, 0u}};
static const StatementKey s_shape_keys[] = {{"color", 0u, STATEMENT_COLOR, 0u}, {"stroke", 1u, STATEMENT_NUMBER, 0u}};
static const StatementKey s_box_keys[] = {{"color", REDDO2D_ATTACHMENT_COLOR, STATEMENT_COLOR, 0u},
                                          SKELETON_EXPORT_KEY,
                                          {"unweighted", REDDO2D_ATTACHMENT_UNWEIGHTED, STATEMENT_NUMBER, 0u}};

// the words of each table, in the order of their codes
static const char *const s_inherit[] = {"normal", "onlyTranslation", "noRotationOrReflection", "noScale",
                                        "noScaleOrReflection"};
static const char *const s_blend[] = {"normal", "additive", "multiply", "screen"};
static const char *const s_position[] = {"fixed", "percent"};
static const char *const s_spacing[] = {"length", "fixed", "percent", "proportional"};
static const char *const s_rotate[] = {"tangent", "chain", "chainScale"};
static const char *const s_type[] = {"region", "boundingbox", "point", "clipping", "mesh", "linkedmesh", "path"};
static const char *const s_shape[] = {"line", "quad", "cubic", "dot", "rect", "circle", "ellipse", "path"};
static const char *const s_direction[] = {"forward", "reverse", "pingpong"};
static const char *const s_curve[] = {"linear", "stepped", "bezier"};
static const char *const s_sequence[] = {"hold",        "once",        "loop",           "pingpong",
                                         "onceReverse", "loopReverse", "pingpongReverse"};
static const char *const s_property[] = {"rotate", "x", "y", "scaleX", "scaleY", "shearY"};
static const char *const s_scale[] = {"none", "uniform", "volume"};
static const char *const s_unit[] = {"none", "deg", "rad", "px", "s", "ms", "percent"};
static const char *const s_timeline[] = {
    "rotate", "translate", "translatex", "translatey", "scale",    "scalex",  "scaley", "shear", "shearx",
    "sheary", "inherit",   "attachment", "rgba",       "rgb",      "alpha",   "rgba2",  "rgb2",  "draworder",
    "mix",    "position",  "spacing",    "inertia",    "strength", "damping", "mass",   "wind",  "gravity",
    "reset",  "time",      "deform",     "sequence",   "event",    "folder"};
static const char *const s_record[] = {"bone",  "slot",  "ik",     "transform", "path",        "physics",    "slider",
                                       "event", "keyed", "skin",   "tag",       "paint",       "attachment", "psd",
                                       "head",  "size",  "layout", "animation", "placeholder", "strings",    "end",
                                       "time",  "order", "color",  "timelines", "units"};
static const char *const s_list[] = {"uvs", "triangles", "edges", "lengths", "bind", "vertices"};
static const char *const s_order[] = {"bone",    "slot",   "ik",         "transform", "path",
                                      "physics", "slider", "attachment", "deform",    "timeline"};
static const char *const s_word[] = {"curve", "default", "share", "automatic", "separate", "root"};

// What each timeline is: the kind of its owner, the constraints with it as bits, its unit, its values and its curves.
// The mixes have one of each here, and s_mixes has those of each kind of constraint
typedef struct
{
    unsigned int kind;
    unsigned int constraints;
    unsigned int unit;
    unsigned int values;
    unsigned int curves;
} CheckTimeline;
static const CheckTimeline s_timelines[REDDO2D_TIMELINE_EVENT] = {
    {REDDO2D_SKELETON_BONE, 0u, REDDO2D_UNIT_DEG, 1u, 1u},
    {REDDO2D_SKELETON_BONE, 0u, REDDO2D_UNIT_PX, 2u, 2u},
    {REDDO2D_SKELETON_BONE, 0u, REDDO2D_UNIT_PX, 1u, 1u},
    {REDDO2D_SKELETON_BONE, 0u, REDDO2D_UNIT_PX, 1u, 1u},
    {REDDO2D_SKELETON_BONE, 0u, REDDO2D_UNIT_NONE, 2u, 2u},
    {REDDO2D_SKELETON_BONE, 0u, REDDO2D_UNIT_NONE, 1u, 1u},
    {REDDO2D_SKELETON_BONE, 0u, REDDO2D_UNIT_NONE, 1u, 1u},
    {REDDO2D_SKELETON_BONE, 0u, REDDO2D_UNIT_DEG, 2u, 2u},
    {REDDO2D_SKELETON_BONE, 0u, REDDO2D_UNIT_DEG, 1u, 1u},
    {REDDO2D_SKELETON_BONE, 0u, REDDO2D_UNIT_DEG, 1u, 1u},
    {REDDO2D_SKELETON_BONE, 0u, REDDO2D_UNIT_NONE, 1u, 0u},
    {REDDO2D_SKELETON_SLOT, 0u, REDDO2D_UNIT_NONE, 1u, 0u},
    {REDDO2D_SKELETON_SLOT, 0u, REDDO2D_UNIT_NONE, 1u, 4u},
    {REDDO2D_SKELETON_SLOT, 0u, REDDO2D_UNIT_NONE, 1u, 3u},
    {REDDO2D_SKELETON_SLOT, 0u, REDDO2D_UNIT_NONE, 1u, 1u},
    {REDDO2D_SKELETON_SLOT, 0u, REDDO2D_UNIT_NONE, 2u, 7u},
    {REDDO2D_SKELETON_SLOT, 0u, REDDO2D_UNIT_NONE, 2u, 6u},
    {REDDO2D_SKELETON_SLOT, 0u, REDDO2D_UNIT_NONE, 1u, 0u},
    {REDDO2D_SKELETON_CONSTRAINT, 31u, REDDO2D_UNIT_NONE, 1u, 1u},
    {REDDO2D_SKELETON_CONSTRAINT, 4u, REDDO2D_UNIT_NONE, 1u, 1u},
    {REDDO2D_SKELETON_CONSTRAINT, 4u, REDDO2D_UNIT_NONE, 1u, 1u},
    {REDDO2D_SKELETON_CONSTRAINT, 8u, REDDO2D_UNIT_NONE, 1u, 1u},
    {REDDO2D_SKELETON_CONSTRAINT, 8u, REDDO2D_UNIT_NONE, 1u, 1u},
    {REDDO2D_SKELETON_CONSTRAINT, 8u, REDDO2D_UNIT_NONE, 1u, 1u},
    {REDDO2D_SKELETON_CONSTRAINT, 8u, REDDO2D_UNIT_NONE, 1u, 1u},
    {REDDO2D_SKELETON_CONSTRAINT, 8u, REDDO2D_UNIT_NONE, 1u, 1u},
    {REDDO2D_SKELETON_CONSTRAINT, 8u, REDDO2D_UNIT_NONE, 1u, 1u},
    {REDDO2D_SKELETON_CONSTRAINT, 8u, REDDO2D_UNIT_NONE, 0u, 0u},
    {REDDO2D_SKELETON_CONSTRAINT, 16u, REDDO2D_UNIT_NONE, 1u, 1u},
    {REDDO2D_SKELETON_SLOT, 0u, REDDO2D_UNIT_NONE, 3u, 1u},
    {REDDO2D_SKELETON_SLOT, 0u, REDDO2D_UNIT_NONE, 5u, 0u},
};
// the values, the curves and the place of the first value of the mixes of each kind of constraint
static const unsigned int s_mixes[REDDO2D_CONSTRAINT_KINDS][3] = {{5u, 2u, REDDO2D_IK_MIX},
                                                                  {6u, 6u, REDDO2D_TRANSFORM_MIX_ROTATE},
                                                                  {3u, 3u, REDDO2D_PATH_MIX_ROTATE},
                                                                  {1u, 1u, REDDO2D_PHYSICS_MIX},
                                                                  {1u, 1u, REDDO2D_SLIDER_MIX}};

// the values of a record that gives none, by their places
static const double s_bone_defaults[REDDO2D_BONE_VALUES] = {0.0,         0.0, 0.0, 1.0, 1.0, 0.0, 0.0, 0.0, 0.0, 0.0,
                                                            0x989898ffu, 1.0, 0.0, 1.0, 1.0, 0.0, 0.0, 0.0, 0.0};
static const double s_slot_defaults[REDDO2D_SLOT_VALUES] = {0xffffffffu, 0.0, 0.0, 1.0};
static const double s_constraint_defaults[4][REDDO2D_CONSTRAINT_VALUES] = {
    {0.0, 0.0, 1.0, 0.0, 1.0},
    {0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 1.0, 1.0, 1.0, 1.0, 1.0, 1.0},
    {0.0, 0.0, 1.0, 0.0, 0.0, 0.0, 0.0, 0.0, 1.0, 1.0, 1.0},
    {0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 5000.0, 60.0, 1.0, 100.0, 1.0, 1.0, 0.0, 0.0, 1.0}};
static const double s_attachment[REDDO2D_ATTACHMENT_VALUES] = {0.0, 0.0, 0.0, 1.0, 1.0, 0.0, 0.0, 0xffffffffu, 0.0,
                                                               1.0, 0.0, 1.0, 0.0, 0.0, 1.0, 0.0, 0.0,         1.0};
static const double s_event_defaults[REDDO2D_EVENT_VALUES] = {0.0, 0.0, 1.0, 0.0};
// the color of each type of attachment that gives none
static const double s_type_colors[] = {0xffffffffu, 0x60f000ffu, 0xffffffffu, 0xce3a3affu,
                                       0xffffffffu, 0xffffffffu, 0xff7f00ffu, 0xffffffffu};

// the keys of the table `table_` and their count, as two arguments
#define CHECK_KEYS(table_) (table_), (unsigned int)(EMBED_SIZEOF(table_) / EMBED_SIZEOF((table_)[0]))
// the words of the table `table_` and their count
#define CHECK_WORDS(table_) {(table_), (unsigned int)(EMBED_SIZEOF(table_) / EMBED_SIZEOF((table_)[0]))}

// whether the terminated texts are the same
static int same(const char *one, const char *other)
{
    return EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = one, .other = other, .cap = REDDO2D_RULE_BYTES);
}

// the place of the record `name` at `at` of the type `type`
static unsigned int record_of(const char *name, const char *at, const char *type)
{
    return EMBED_CALL(reddo2d_rules.record, Reddo2dRulesCfg, .rules_read = &s_rules, .name = name, .at = at,
                      .type = type);
}

// The keys of the record `record` of the rules are the `count` keys at `expected`, in any order
static void keys_checked(unsigned int record, const StatementKey *expected, unsigned int count, const char *what)
{
    const SkeletonRules *const ruled = skeleton_rules(record);
    int fits = ruled->count == count;
    for (unsigned int at = 0u; fits && (at < count); at += 1u)
    {
        int found = 0;
        for (unsigned int key = 0u; !found && (key < ruled->count); key += 1u)
        {
            const StatementKey *const own = &ruled->keys[key];
            found = same(own->word, expected[at].word) && (own->place == expected[at].place) &&
                    (own->type == expected[at].type) && (own->words == expected[at].words);
        }
        fits = found;
    }
    check_that(fits, what);
}

// the words of each table with their codes
static void words_checked(void)
{
    static const StatementWords s_expected[SKELETON_WORDS_TABLES] = {
        CHECK_WORDS(s_inherit), CHECK_WORDS(s_blend),    CHECK_WORDS(s_position), CHECK_WORDS(s_spacing),
        CHECK_WORDS(s_rotate),  CHECK_WORDS(s_type),     CHECK_WORDS(s_shape),    CHECK_WORDS(s_direction),
        CHECK_WORDS(s_curve),   CHECK_WORDS(s_sequence), CHECK_WORDS(s_property), CHECK_WORDS(s_scale),
        CHECK_WORDS(s_unit),    CHECK_WORDS(s_timeline), CHECK_WORDS(s_record),   CHECK_WORDS(s_list),
        CHECK_WORDS(s_order),   CHECK_WORDS(s_word)};
    for (unsigned int table = 0u; table < SKELETON_WORDS_TABLES; table += 1u)
    {
        const StatementWords *const words = &skeleton_words()[table];
        int fits = words->count == s_expected[table].count;
        for (unsigned int at = 0u; fits && (at < words->count); at += 1u)
        {
            fits = same(words->words[at], s_expected[table].words[at]);
        }
        check_that(fits, s_expected[table].words[0]);
    }
}

// the `count` values at `value` are those at `expected`
static void defaults_checked(const double *value, const double *expected, unsigned int count, const char *what)
{
    int fits = 1;
    for (unsigned int at = 0u; at < count; at += 1u)
    {
        fits = fits && (value[at] == expected[at]);
    }
    check_that(fits, what);
}

// the skeleton `text` of `length` bytes read: its answer, with the count of its keys that turn a bone in `turns`
static unsigned int turned(const char *text, unsigned int length, unsigned int *turns)
{
    static double s_cell[8192];
    Reddo2dSkeletonCounts counts;
    Reddo2dSkeleton skeleton;
    unsigned int line = 0u;
    *turns = 0u;
    unsigned int answer =
        EMBED_CALL(reddo2d_skeleton.counted, Reddo2dSkeletonCfg, .text = text, .length = length, .counts_out = &counts);
    if ((answer != REDDO2D_READ) ||
        (EMBED_CALL(reddo2d_skeleton.bytes, Reddo2dSkeletonCfg, .counts = &counts) > EMBED_SIZEOF(s_cell)))
    {
        return REDDO2D_NO_CELL;
    }
    EMBED_CALL(reddo2d_skeleton.laid, Reddo2dSkeletonCfg, .counts = &counts, .cell = s_cell, .skeleton = &skeleton);
    answer = EMBED_CALL(reddo2d_skeleton.read, Reddo2dSkeletonCfg, .text = text, .length = length,
                        .skeleton = &skeleton, .owner = g_view_owner, .line_out = &line);
    for (unsigned int at = 0u; (answer == REDDO2D_READ) && (at < skeleton.count.keys); at += 1u)
    {
        *turns += (skeleton.keys[at].timeline == REDDO2D_TIMELINE_ROTATE) && (skeleton.keys[at].value[0] == 10.0);
    }
    return answer;
}

// the first word of the line of each record, and the lists of each type of an attachment
static void statements_checked(void)
{
    int fits = 1;
    for (unsigned int at = 0u; at < SKELETON_RULES; at += 1u)
    {
        fits = fits && same(skeleton_rules(at)->word, s_statements[at]);
    }
    check_that(fits, "the word of each statement");
    fits = 1;
    for (unsigned int type = 0u; type < REDDO2D_ATTACHMENT_PLACEHOLDER; type += 1u)
    {
        for (unsigned int list = 0u; list < SKELETON_LISTS; list += 1u)
        {
            const char *const word = skeleton_rules(SKELETON_RULES_REGION + type)->list[list];
            const int has = ((s_lists[type] >> list) & 1u) != 0u;
            fits = fits && ((word != EMBED_NULL) == has) && (!has || same(word, s_list[list]));
        }
    }
    check_that(fits, "the lists of each type of an attachment");
    unsigned int color = 0u;
    check_that(skeleton_color_named((StatementWord){"CORAL]", 5u}, &color) && (color == 0xffff7f50u),
               "a color has its name and its bits in the ruleset");
    check_that(!skeleton_color_named((StatementWord){"coral", 5u}, &color) && (color == 0xffff7f50u),
               "a name of no color leaves the color");
    static const char s_line[] = "skeleton a\nbone b\ncolor RED 102030ff\n";
    unsigned int turns = 0u;
    check_that(turned(s_line, (unsigned int)(EMBED_SIZEOF(s_line) - 1u), &turns) == REDDO2D_UNKNOWN,
               "a color is no statement of a skeleton");
    keys_checked(SKELETON_RULES_HEAD, STATEMENT_KEYS(s_head_keys), "the keys of the head");
    keys_checked(SKELETON_RULES_LAYOUT, STATEMENT_KEYS(s_layout_keys), "the keys of a layout");
    keys_checked(SKELETON_RULES_ANIMATION, STATEMENT_KEYS(s_animation_keys), "the keys of an animation");
    defaults_checked(skeleton_rules(SKELETON_RULES_HEAD)->defaults, s_head_defaults, SKELETON_HEAD_VALUES,
                     "the defaults of the head");
    defaults_checked(skeleton_rules(SKELETON_RULES_ANIMATION)->defaults, s_animation_defaults, SKELETON_SEQUENCE_VALUES,
                     "the defaults of an animation");
}

// a skeleton whose records give no value, read by the read of today
static void records_checked(void)
{
    static const char s_text[] = "skeleton a\nbone b\nslot b.s\nik i bones b target b\n"
                                 "transform t bones b target b\npath p bones b target b.s\nphysics h bone b\nevent e\n";
    static double s_cell[8192];
    const unsigned int length = (unsigned int)(EMBED_SIZEOF(s_text) - 1u);
    Reddo2dSkeletonCounts counts;
    Reddo2dSkeleton skeleton;
    unsigned int line = 0u;
    const unsigned int counted = EMBED_CALL(reddo2d_skeleton.counted, Reddo2dSkeletonCfg, .text = s_text,
                                            .length = length, .counts_out = &counts);
    const int fits = (counted == REDDO2D_READ) && (EMBED_CALL(reddo2d_skeleton.bytes, Reddo2dSkeletonCfg,
                                                              .counts = &counts) <= EMBED_SIZEOF(s_cell));
    check_that(fits, "the cell of the check holds its skeleton");
    if (!fits)
    {
        return;
    }
    EMBED_CALL(reddo2d_skeleton.laid, Reddo2dSkeletonCfg, .counts = &counts, .cell = s_cell, .skeleton = &skeleton);
    const unsigned int answer = EMBED_CALL(reddo2d_skeleton.read, Reddo2dSkeletonCfg, .text = s_text, .length = length,
                                           .skeleton = &skeleton, .owner = g_view_owner, .line_out = &line);
    check_that(answer == REDDO2D_READ, "the skeleton with no values reads");
    if (answer != REDDO2D_READ)
    {
        return;
    }
    defaults_checked(skeleton.bones[0].value, s_bone_defaults, REDDO2D_BONE_VALUES, "the defaults of a bone");
    defaults_checked(skeleton.slots[0].value, s_slot_defaults, REDDO2D_SLOT_VALUES, "the defaults of a slot");
    for (unsigned int kind = 0u; kind < 4u; kind += 1u)
    {
        defaults_checked(skeleton.constraints[kind].value, s_constraint_defaults[kind], REDDO2D_CONSTRAINT_VALUES,
                         "the defaults of a constraint");
        defaults_checked(skeleton_rules(SKELETON_RULES_IK + kind)->defaults, s_constraint_defaults[kind],
                         REDDO2D_CONSTRAINT_VALUES, "the defaults of a constraint in its rules");
    }
    const unsigned char *const transform = skeleton_rules(SKELETON_RULES_IK + REDDO2D_CONSTRAINT_TRANSFORM)->taken;
    const unsigned char *const path = skeleton_rules(SKELETON_RULES_IK + REDDO2D_CONSTRAINT_PATH)->taken;
    check_that((transform[REDDO2D_TRANSFORM_MIX_Y] == REDDO2D_TRANSFORM_MIX_X) &&
                   (transform[REDDO2D_TRANSFORM_MIX_SCALE_Y] == REDDO2D_TRANSFORM_MIX_SCALE_X) &&
                   (path[REDDO2D_PATH_MIX_Y] == REDDO2D_PATH_MIX_X),
               "a mix of y that the text leaves out takes the mix of x");
    check_that(transform[REDDO2D_TRANSFORM_MIX_X] == REDDO2D_TRANSFORM_MIX_X, "a mix of x takes its own default");
    defaults_checked(skeleton.events[0].value, s_event_defaults, REDDO2D_EVENT_VALUES, "the defaults of an event");
    defaults_checked(skeleton_rules(SKELETON_RULES_ATTACHMENT)->defaults, s_attachment, REDDO2D_ATTACHMENT_VALUES,
                     "the defaults of an attachment");
    for (unsigned int type = 0u; type < REDDO2D_ATTACHMENT_PLACEHOLDER; type += 1u)
    {
        const double color = skeleton_rules(SKELETON_RULES_REGION + type)->defaults[REDDO2D_ATTACHMENT_COLOR];
        check_that(color == s_type_colors[type], "the color of an attachment that gives none");
    }
}

// each timeline of the read in the timelines of a kind of record, and no other timeline
static void timelines_checked(void)
{
    static const char *const s_kinds[] = {"bone", "slot", "ik", "transform", "path", "physics", "slider"};
    int known = 1;
    for (unsigned int timeline = 0u; timeline < REDDO2D_TIMELINE_EVENT; timeline += 1u)
    {
        const char *const verb = EMBED_CALL(reddo2d_skeleton.timeline, Reddo2dSkeletonCfg, .timeline = timeline);
        int found = 0;
        for (unsigned int kind = 0u; kind < (EMBED_SIZEOF(s_kinds) / EMBED_SIZEOF(s_kinds[0])); kind += 1u)
        {
            const unsigned int record = record_of("timelines", s_kinds[kind], EMBED_NULL);
            unsigned int rows = 0u;
            found = found || ((record != REDDO2D_NONE) &&
                              (EMBED_CALL(reddo2d_rules.timeline, Reddo2dRulesCfg, .rules_read = &s_rules,
                                          .record = record, .key = verb, .count_out = &rows) != REDDO2D_NONE));
        }
        known = known && found;
    }
    check_that(known, "each timeline of the read has its rows");
    int fits = 1;
    for (unsigned int timeline = 0u; timeline < REDDO2D_TIMELINE_EVENT; timeline += 1u)
    {
        const CheckTimeline *const own = &s_timelines[timeline];
        const SkeletonTimelineRule *const ruled = skeleton_timeline_ruled(timeline);
        const int mixed = timeline == REDDO2D_TIMELINE_MIX;
        fits = fits && (ruled->kind == own->kind) && (ruled->constraints == own->constraints) &&
               (ruled->unit == own->unit) && same(ruled->word, s_timeline[timeline]) &&
               (mixed || ((ruled->values == own->values) && (ruled->curves == own->curves)));
    }
    check_that(fits, "the owner, the unit, the values and the curves of each timeline");
    fits = 1;
    for (unsigned int kind = 0u; kind < REDDO2D_CONSTRAINT_KINDS; kind += 1u)
    {
        const SkeletonTimelineRule *const mixes = skeleton_constraint_timeline(kind, REDDO2D_TIMELINE_MIX);
        fits = fits && (mixes->values == s_mixes[kind][0]) && (mixes->curves == s_mixes[kind][1]);
        for (unsigned int at = 0u; at < mixes->values; at += 1u)
        {
            const int truth = (kind == REDDO2D_CONSTRAINT_IK) && (at >= 2u);
            fits = fits && (mixes->place[at] == (s_mixes[kind][2] + at)) &&
                   (mixes->type[at] == (truth ? STATEMENT_TRUTH : STATEMENT_NUMBER));
        }
    }
    check_that(fits, "the mixes of each kind of constraint");
}

// the lines of the ruleset that the check changes, and what it puts there
typedef struct
{
    const char *from;
    const char *to;
} CheckChange;
static const CheckChange s_changes[] = {{"row fps fps ", "row rate fps "},
                                        {"record end at end\n", "record end at close\n"},
                                        {"record bone at bone\n", "record bone at joint\n"},
                                        {"record animation at animation\n", "record animation at clip\n"},
                                        {"record time at time\n", "record time at when\n"},
                                        {"row RED RED color ", "row BLOOD BLOOD color "},
                                        {"list vertices vertices\n", "list corners vertices\n"},
                                        {"timeline rotate ", "timeline spin "}};

// the ruleset of a skeleton with each change of the check, in the order of the file, onto `line`: 1, or 0
static int changed_put(VerbaLinea *line)
{
    const BundledFile *found = EMBED_NULL;
    for (unsigned int at = 0u; at < bundled_rulesets_count(); at += 1u)
    {
        found = same(bundled_rulesets()[at].name, "skeleton") ? &bundled_rulesets()[at] : found;
    }
    const char *text = (found != EMBED_NULL) ? (const char *)found->text : "";
    embed_word size = (found != EMBED_NULL) ? (embed_word)found->size : 0u;
    for (unsigned int at = 0u; at < (EMBED_SIZEOF(s_changes) / EMBED_SIZEOF(s_changes[0])); at += 1u)
    {
        const embed_word length = EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = s_changes[at].from, .cap = 64u);
        const char *const place = EMBED_CALL(cellul.find, CatenaFinitaCfg, .src = text, .cap = size,
                                             .other = s_changes[at].from, .other_len = length);
        check_that(place != EMBED_NULL, s_changes[at].from);
        if (place == EMBED_NULL)
        {
            return 0;
        }
        (void)mmgr_line_put_n(line, text, (embed_word)(place - text));
        mmgr_line_put(line, s_changes[at].to);
        size -= (embed_word)(place - text) + length;
        text = place + length;
    }
    return mmgr_line_put_n(line, text, size) != 0u;
}

// Words that only the ruleset changes: a file with them reads, a write has them, and no code changes for them
static void words_changed(void)
{
    static const char s_file[] = "skeleton a\nrate 12\njoint b\nslot b.s\nskin default\nattachment b.s.h boundingbox\n"
                                 "corners 0 0 8 0 8 8\nclose\nclose\nclip m\nwhen 0\nb.spin(deg 10)\nclose\n";
    static char s_text[65536];
    unsigned int turns = 0u;
    check_that(turned(s_file, (unsigned int)(EMBED_SIZEOF(s_file) - 1u), &turns) != REDDO2D_READ,
               "words that the ruleset does not have are refused");
    VerbaLinea line = mmgr_line_over(s_text, EMBED_SIZEOF(s_text));
    if (!changed_put(&line))
    {
        check_that(0, "the ruleset takes each change");
        return;
    }
    // the text of the check has less than 65536 bytes
    const unsigned int length = (unsigned int)line.at;
    static Reddo2dRules s_more;
    unsigned int answer =
        EMBED_CALL(reddo2d_rules.counted, Reddo2dRulesCfg, .text = s_text, .length = length, .rules = &s_more);
    const embed_word bytes = (embed_word)EMBED_CALL(reddo2d_rules.bytes, Reddo2dRulesCfg, .rules_read = &s_more);
    void *const cell =
        (answer == REDDO2D_READ) ? g_platform_guard->persistent_buf_alloc(bytes, g_view_owner) : EMBED_NULL;
    check_that(cell != EMBED_NULL, "the changed ruleset has its cell");
    if (cell == EMBED_NULL)
    {
        return;
    }
    unsigned int refused = 0u;
    EMBED_CALL(reddo2d_rules.laid, Reddo2dRulesCfg, .rules = &s_more, .cell = cell);
    answer = EMBED_CALL(reddo2d_rules.read, Reddo2dRulesCfg, .text = s_text, .length = length, .rules = &s_more,
                        .line_out = &refused);
    check_that((answer == REDDO2D_READ) && skeleton_rules_laid(&s_more), "the changed ruleset is whole");
    check_that(turned(s_file, (unsigned int)(EMBED_SIZEOF(s_file) - 1u), &turns) == REDDO2D_READ,
               "a file with the word of the ruleset reads");
    check_that(turns == 1u, "the new word turns the bone as the old one does");
    char put[64] = {0};
    VerbaLinea out = mmgr_line_over(put, EMBED_SIZEOF(put));
    skeleton_timeline_put(&out, REDDO2D_TIMELINE_ROTATE);
    (void)mmgr_line_finish(&out);
    check_that(same(put, "spin(deg "), "a write has the new word");
    unsigned int color = 0u;
    check_that(skeleton_color_named((StatementWord){"BLOOD", 5u}, &color) && (color == 0xffff0000u) &&
                   !skeleton_color_named((StatementWord){"RED", 3u}, &color),
               "a color takes its new name");
}

int program_main(int word_count, char **words)
{
    (void)word_count;
    (void)words;
    (void)pool_made(POOL_BYTES);
    void *cell = EMBED_NULL;
    unsigned int line = 0u;
    const unsigned int answer =
        EMBED_CALL(reddo2d_rules.bundled, Reddo2dRulesCfg, .name = "skeleton", .rules = &s_rules, .owner = g_view_owner,
                   .cell_out = &cell, .line_out = &line);
    check_that((answer == REDDO2D_READ) && (line == 0u), "the ruleset of a skeleton reads whole");
    if (answer != REDDO2D_READ)
    {
        return check_ended();
    }
    keys_checked(SKELETON_RULES_BONE, CHECK_KEYS(s_bone_keys), "the keys of a bone");
    keys_checked(SKELETON_RULES_SLOT, CHECK_KEYS(s_slot_keys), "the keys of a slot");
    keys_checked(SKELETON_RULES_SKIN, CHECK_KEYS(s_skin_keys), "the keys of a skin");
    keys_checked(SKELETON_RULES_IK, CHECK_KEYS(s_ik_keys), "the keys of an ik");
    keys_checked(SKELETON_RULES_IK + 1u, CHECK_KEYS(s_transform_keys), "the keys of a transform");
    keys_checked(SKELETON_RULES_IK + 2u, CHECK_KEYS(s_path_keys), "the keys of a path constraint");
    keys_checked(SKELETON_RULES_IK + 3u, CHECK_KEYS(s_physics_keys), "the keys of a physics");
    keys_checked(SKELETON_RULES_IK + REDDO2D_CONSTRAINT_SLIDER, CHECK_KEYS(s_slider_keys), "the keys of a slider");
    keys_checked(SKELETON_RULES_EVENT, CHECK_KEYS(s_event_keys), "the keys of an event");
    // the last key of an event is its audio, which a key in an animation does not take
    keys_checked(SKELETON_RULES_KEYED, s_event_keys, 5u, "the keys of an event in an animation");
    keys_checked(SKELETON_RULES_TAG, CHECK_KEYS(s_tag_keys), "the keys of a tag");
    keys_checked(SKELETON_RULES_PAINT, CHECK_KEYS(s_shape_keys), "the keys of a shape");
    keys_checked(SKELETON_RULES_REGION, CHECK_KEYS(s_region_keys), "the keys of a region");
    keys_checked(SKELETON_RULES_REGION + REDDO2D_ATTACHMENT_BOUNDINGBOX, CHECK_KEYS(s_box_keys),
                 "the keys of a boundingbox");
    keys_checked(SKELETON_RULES_REGION + REDDO2D_ATTACHMENT_POINT, CHECK_KEYS(s_point_keys), "the keys of a point");
    keys_checked(SKELETON_RULES_REGION + REDDO2D_ATTACHMENT_CLIPPING, CHECK_KEYS(s_clipping_keys),
                 "the keys of a clip");
    keys_checked(SKELETON_RULES_REGION + REDDO2D_ATTACHMENT_MESH, CHECK_KEYS(s_mesh_keys), "the keys of a mesh");
    keys_checked(SKELETON_RULES_REGION + REDDO2D_ATTACHMENT_LINKEDMESH, CHECK_KEYS(s_linked_keys),
                 "the keys of a linked mesh, its parent and its skin at their own places");
    keys_checked(SKELETON_RULES_REGION + REDDO2D_ATTACHMENT_PATH, CHECK_KEYS(s_route_keys), "the keys of a path");
    words_checked();
    statements_checked();
    records_checked();
    timelines_checked();
    words_changed();
    g_platform_guard->buf_release(cell, g_view_owner);
    return check_ended();
}
