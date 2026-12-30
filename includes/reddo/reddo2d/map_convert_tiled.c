// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// map_convert_tiled.c: the text of a JSON file of Tiled as a map text (map_convert.h). The file is a map, a tileset or
// a template, and the map text has the same root.
//
// The keys come in the order of the TMX writer of Tiled (its class MapWriter). A value that it leaves out stays out
// here too. The names of the members are those of its JSON Map Format. The versions before 1.2 have the properties as
// one object, with their types in another one. They have the tiles of a tileset as an object with a member for each id
#include "cellularum_laboro/cellularum_laboro.h"
#include "map_convert_internal.h"
#include "map_internal.h"
#include "memoria_operor/memoria_operor.h"

// How a member goes into its key: as it is, a truth as 1 or 0, or a color with no `#`
#define TILED_PLAIN 0u
#define TILED_TRUTH 1u
#define TILED_BARE 2u

// A key of a statement: the member that it comes from, its name in the map text, and how the value goes. A value that
// is `none` stays out, and with EMBED_NULL there each value goes in
typedef struct
{
    const char *member;
    const char *key;
    unsigned int kind;
    const char *none;
} TiledKey;

static const TiledKey s_map_keys[] = {{"version", "version", TILED_PLAIN, EMBED_NULL},
                                      {"tiledversion", "tiledversion", TILED_PLAIN, EMBED_NULL},
                                      {"class", "class", TILED_PLAIN, ""},
                                      {"orientation", "orientation", TILED_PLAIN, EMBED_NULL},
                                      {"renderorder", "renderorder", TILED_PLAIN, EMBED_NULL},
                                      {"compressionlevel", "compressionlevel", TILED_PLAIN, "-1"},
                                      {"width", "width", TILED_PLAIN, EMBED_NULL},
                                      {"height", "height", TILED_PLAIN, EMBED_NULL},
                                      {"tilewidth", "tilewidth", TILED_PLAIN, EMBED_NULL},
                                      {"tileheight", "tileheight", TILED_PLAIN, EMBED_NULL},
                                      {"infinite", "infinite", TILED_TRUTH, EMBED_NULL},
                                      {"hexsidelength", "hexsidelength", TILED_PLAIN, EMBED_NULL},
                                      {"staggeraxis", "staggeraxis", TILED_PLAIN, EMBED_NULL},
                                      {"staggerindex", "staggerindex", TILED_PLAIN, EMBED_NULL},
                                      {"skewx", "skewx", TILED_PLAIN, "0"},
                                      {"skewy", "skewy", TILED_PLAIN, "0"},
                                      {"parallaxoriginx", "parallaxoriginx", TILED_PLAIN, EMBED_NULL},
                                      {"parallaxoriginy", "parallaxoriginy", TILED_PLAIN, EMBED_NULL},
                                      {"backgroundcolor", "backgroundcolor", TILED_PLAIN, ""},
                                      {"nextlayerid", "nextlayerid", TILED_PLAIN, EMBED_NULL},
                                      {"nextobjectid", "nextobjectid", TILED_PLAIN, EMBED_NULL}};
static const TiledKey s_tileset_keys[] = {{"version", "version", TILED_PLAIN, EMBED_NULL},
                                          {"tiledversion", "tiledversion", TILED_PLAIN, EMBED_NULL},
                                          {"firstgid", "firstgid", TILED_PLAIN, EMBED_NULL},
                                          {"source", "source", TILED_PLAIN, EMBED_NULL},
                                          {"name", "name", TILED_PLAIN, EMBED_NULL},
                                          {"class", "class", TILED_PLAIN, ""},
                                          {"tilewidth", "tilewidth", TILED_PLAIN, EMBED_NULL},
                                          {"tileheight", "tileheight", TILED_PLAIN, EMBED_NULL},
                                          {"spacing", "spacing", TILED_PLAIN, "0"},
                                          {"margin", "margin", TILED_PLAIN, "0"},
                                          {"tilecount", "tilecount", TILED_PLAIN, EMBED_NULL},
                                          {"columns", "columns", TILED_PLAIN, EMBED_NULL},
                                          {"backgroundcolor", "backgroundcolor", TILED_PLAIN, ""},
                                          {"objectalignment", "objectalignment", TILED_PLAIN, "unspecified"},
                                          {"tilerendersize", "tilerendersize", TILED_PLAIN, "tile"},
                                          {"fillmode", "fillmode", TILED_PLAIN, "stretch"}};
static const TiledKey s_size_keys[] = {{"width", "width", TILED_PLAIN, EMBED_NULL},
                                       {"height", "height", TILED_PLAIN, EMBED_NULL}};
static const TiledKey s_old_size_keys[] = {{"width", "width", TILED_PLAIN, "0"},
                                           {"height", "height", TILED_PLAIN, "0"}};
static const TiledKey s_export_keys[] = {{"target", "target", TILED_PLAIN, EMBED_NULL},
                                         {"format", "format", TILED_PLAIN, EMBED_NULL}};
static const TiledKey s_offset_keys[] = {{"x", "x", TILED_PLAIN, EMBED_NULL}, {"y", "y", TILED_PLAIN, EMBED_NULL}};
static const TiledKey s_grid_keys[] = {{"orientation", "orientation", TILED_PLAIN, EMBED_NULL},
                                       {"width", "width", TILED_PLAIN, EMBED_NULL},
                                       {"height", "height", TILED_PLAIN, EMBED_NULL}};
static const TiledKey s_turn_keys[] = {{"hflip", "hflip", TILED_TRUTH, EMBED_NULL},
                                       {"vflip", "vflip", TILED_TRUTH, EMBED_NULL},
                                       {"rotate", "rotate", TILED_TRUTH, EMBED_NULL},
                                       {"preferuntransformed", "preferuntransformed", TILED_TRUTH, EMBED_NULL}};
static const TiledKey s_image_keys[] = {{"image", "source", TILED_PLAIN, EMBED_NULL},
                                        {"transparentcolor", "trans", TILED_BARE, ""},
                                        {"imagewidth", "width", TILED_PLAIN, "0"},
                                        {"imageheight", "height", TILED_PLAIN, "0"}};
static const TiledKey s_tile_keys[] = {
    {"id", "id", TILED_PLAIN, EMBED_NULL},         {"x", "x", TILED_PLAIN, EMBED_NULL},
    {"y", "y", TILED_PLAIN, EMBED_NULL},           {"width", "width", TILED_PLAIN, EMBED_NULL},
    {"height", "height", TILED_PLAIN, EMBED_NULL}, {"type", "type", TILED_PLAIN, ""},
    {"class", "class", TILED_PLAIN, ""},           {"probability", "probability", TILED_PLAIN, "1"}};
static const TiledKey s_frame_keys[] = {{"tileid", "tileid", TILED_PLAIN, EMBED_NULL},
                                        {"duration", "duration", TILED_PLAIN, EMBED_NULL}};
static const TiledKey s_terrain_keys[] = {{"name", "name", TILED_PLAIN, EMBED_NULL},
                                          {"tile", "tile", TILED_PLAIN, EMBED_NULL}};
static const TiledKey s_wangset_keys[] = {{"name", "name", TILED_PLAIN, EMBED_NULL},
                                          {"class", "class", TILED_PLAIN, ""},
                                          {"type", "type", TILED_PLAIN, EMBED_NULL},
                                          {"tile", "tile", TILED_PLAIN, EMBED_NULL}};
static const TiledKey s_wangcolor_keys[] = {{"name", "name", TILED_PLAIN, EMBED_NULL},
                                            {"class", "class", TILED_PLAIN, ""},
                                            {"color", "color", TILED_PLAIN, EMBED_NULL},
                                            {"tile", "tile", TILED_PLAIN, EMBED_NULL},
                                            {"probability", "probability", TILED_PLAIN, EMBED_NULL}};
static const TiledKey s_wangtile_keys[] = {{"tileid", "tileid", TILED_PLAIN, EMBED_NULL},
                                           {"hflip", "hflip", TILED_TRUTH, "false"},
                                           {"vflip", "vflip", TILED_TRUTH, "false"},
                                           {"dflip", "dflip", TILED_TRUTH, "false"}};
static const TiledKey s_group_keys[] = {{"color", "color", TILED_PLAIN, ""},
                                        {"draworder", "draworder", TILED_PLAIN, "topdown"}};
static const TiledKey s_layer_keys[] = {{"id", "id", TILED_PLAIN, "0"},
                                        {"name", "name", TILED_PLAIN, ""},
                                        {"class", "class", TILED_PLAIN, ""},
                                        {"x", "x", TILED_PLAIN, "0"},
                                        {"y", "y", TILED_PLAIN, "0"}};
static const TiledKey s_shown_keys[] = {
    {"visible", "visible", TILED_TRUTH, "true"},     {"locked", "locked", TILED_TRUTH, "false"},
    {"opacity", "opacity", TILED_PLAIN, "1"},        {"tintcolor", "tintcolor", TILED_PLAIN, ""},
    {"offsetx", "offsetx", TILED_PLAIN, EMBED_NULL}, {"offsety", "offsety", TILED_PLAIN, EMBED_NULL},
    {"parallaxx", "parallaxx", TILED_PLAIN, "1"},    {"parallaxy", "parallaxy", TILED_PLAIN, "1"},
    {"mode", "mode", TILED_PLAIN, "normal"}};
static const TiledKey s_repeat_keys[] = {{"repeatx", "repeatx", TILED_TRUTH, "false"},
                                         {"repeaty", "repeaty", TILED_TRUTH, "false"}};
static const TiledKey s_data_keys[] = {{"encoding", "encoding", TILED_PLAIN, EMBED_NULL},
                                       {"compression", "compression", TILED_PLAIN, ""}};
static const TiledKey s_chunk_keys[] = {{"x", "x", TILED_PLAIN, EMBED_NULL},
                                        {"y", "y", TILED_PLAIN, EMBED_NULL},
                                        {"width", "width", TILED_PLAIN, EMBED_NULL},
                                        {"height", "height", TILED_PLAIN, EMBED_NULL}};
// The numbers of an object of a template that are 0 are values of its own, and those of another object stay out
static const TiledKey s_object_keys[] = {
    {"id", "id", TILED_PLAIN, EMBED_NULL},      {"template", "template", TILED_PLAIN, EMBED_NULL},
    {"name", "name", TILED_PLAIN, ""},          {"type", "type", TILED_PLAIN, ""},
    {"class", "class", TILED_PLAIN, ""},        {"gid", "gid", TILED_PLAIN, EMBED_NULL},
    {"x", "x", TILED_PLAIN, EMBED_NULL},        {"y", "y", TILED_PLAIN, EMBED_NULL},
    {"width", "width", TILED_PLAIN, "0"},       {"height", "height", TILED_PLAIN, "0"},
    {"rotation", "rotation", TILED_PLAIN, "0"}, {"opacity", "opacity", TILED_PLAIN, "1"},
    {"visible", "visible", TILED_TRUTH, "true"}};
static const TiledKey s_text_keys[] = {{"fontfamily", "fontfamily", TILED_PLAIN, "sans-serif"},
                                       {"pixelsize", "pixelsize", TILED_PLAIN, "16"},
                                       {"wrap", "wrap", TILED_TRUTH, "false"},
                                       {"color", "color", TILED_PLAIN, "#000000"},
                                       {"bold", "bold", TILED_TRUTH, "false"},
                                       {"italic", "italic", TILED_TRUTH, "false"},
                                       {"underline", "underline", TILED_TRUTH, "false"},
                                       {"strikeout", "strikeout", TILED_TRUTH, "false"},
                                       {"kerning", "kerning", TILED_TRUTH, "true"},
                                       {"halign", "halign", TILED_PLAIN, "left"},
                                       {"valign", "valign", TILED_PLAIN, "top"}};
#define TILED_KEYS(keys_) (keys_), (unsigned int)(EMBED_SIZEOF(keys_) / EMBED_SIZEOF((keys_)[0]))

// The value of the member `key` of the object at `at`, empty for none. A tile of an early file has no record, and thus
// the name of the member finds it and not its key
static StatementWord tiled_text(const Convert *convert, unsigned int at, const char *key)
{
    const unsigned int child = json_child(convert->tree, at, key);
    return (child != REDDO2D_NONE) ? convert->tree->nodes[child].text : (StatementWord){"", 0u};
}

// that value as a count, 0 for one that is none
static unsigned int tiled_count(const Convert *convert, unsigned int at, const char *key)
{
    double number = 0.0;
    const int read = statement_number(tiled_text(convert, at, key), &number) == REDDO2D_READ;
    // the comparisons come first, and thus the cast holds the number
    return (read && (number >= 0.0) && (number <= 65535.0)) ? (unsigned int)number : 0u;
}

static void tiled_depth(const Convert *convert, unsigned int depth)
{
    for (unsigned int at = 0u; at < depth; at += 1u)
    {
        mmgr_line_put(convert->out, "  ");
    }
}

// the start of the statement `word` at the depth `depth`
static void tiled_begun(const Convert *convert, unsigned int depth, const char *word)
{
    tiled_depth(convert, depth);
    mmgr_line_put(convert->out, word);
}

// the end of the body at the depth `depth`
static void tiled_ended(const Convert *convert, unsigned int depth)
{
    tiled_begun(convert, depth, "end\n");
}

// The value of the node `node` after the key `key`. A string goes in quotes, with the entities of XML
static void tiled_value(const Convert *convert, const char *key, StatementWord value, int string)
{
    mmgr_line_ch(convert->out, ' ');
    mmgr_line_put(convert->out, key);
    mmgr_line_put(convert->out, string ? " \"" : " ");
    if (string)
    {
        map_carry_json_shown(convert->out, value);
    }
    else
    {
        (void)mmgr_line_put_n(convert->out, value.text, value.length);
    }
    mmgr_line_put(convert->out, string ? "\"" : "");
}

// The members of the object at `at` that `keys` names, as the keys of its statement. With `each` a value that is that
// of none goes in too
static void tiled_keys(const Convert *convert, unsigned int at, const TiledKey *keys, unsigned int count, int each)
{
    static const StatementWord s_truths[] = {{"0", 1u}, {"1", 1u}};
    for (unsigned int which = 0u; which < count; which += 1u)
    {
        const TiledKey *const key = &keys[which];
        const unsigned int child = json_child(convert->tree, at, key->member);
        const JsonNode *const node = (child != REDDO2D_NONE) ? &convert->tree->nodes[child] : EMBED_NULL;
        const int single = (node != EMBED_NULL) && ((node->kind == JSON_VALUE) || (node->kind == JSON_STRING)) &&
                           !((node->kind == JSON_VALUE) && json_word_is(node->text, "null"));
        if (!single || (!each && (key->none != EMBED_NULL) && json_word_is(node->text, key->none)))
        {
            continue;
        }
        StatementWord value = node->text;
        if (key->kind == TILED_TRUTH)
        {
            value = s_truths[(json_word_is(value, "true") || json_word_is(value, "1")) ? 1u : 0u];
        }
        const unsigned int bare =
            ((key->kind == TILED_BARE) && (value.length != 0u) && (value.text[0] == '#')) ? 1u : 0u;
        tiled_value(convert, key->key, (StatementWord){value.text + bare, value.length - bare},
                    (node->kind == JSON_STRING) && (key->kind != TILED_TRUTH));
    }
}

// a statement with its keys and no body
static void tiled_statement(const Convert *convert, unsigned int at, unsigned int depth, const char *word,
                            const TiledKey *keys, unsigned int count)
{
    tiled_begun(convert, depth, word);
    tiled_keys(convert, at, keys, count, 0);
    mmgr_line_ch(convert->out, '\n');
}

// the member `key` of the object at `at` that has children, REDDO2D_NONE for another one
static unsigned int tiled_filled(const Convert *convert, unsigned int at, const char *key)
{
    const unsigned int child = (at != REDDO2D_NONE) ? json_child(convert->tree, at, key) : REDDO2D_NONE;
    return ((child != REDDO2D_NONE) && (convert->tree->nodes[child].next > (child + 1u))) ? child : REDDO2D_NONE;
}

// The lines of the string `text` of a JSON file as statements `line`
static void tiled_lines(const Convert *convert, StatementWord text, unsigned int depth)
{
    unsigned int from = 0u;
    unsigned int at = 0u;
    int more = 1;
    while (more)
    {
        // the span lies inside the text. An escape is two bytes, and that of a line end ends the line
        at += (unsigned int)EMBED_CALL(cellul.span_not, CatenaFinitaCfg, .src = text.text + at, .cap = text.length - at,
                                       .other = "\\");
        const int ends = at >= text.length;
        const int line_end = !ends && ((at + 1u) < text.length) && (text.text[at + 1u] == 'n');
        if (ends || line_end)
        {
            tiled_begun(convert, depth, "line \"");
            map_carry_json_shown(convert->out, (StatementWord){text.text + from, (ends ? text.length : at) - from});
            mmgr_line_put(convert->out, "\"\n");
            from = at + 2u;
        }
        more = !ends;
        at += ends ? 0u : 2u;
    }
}

// whether the string `text` of a JSON file has a line end
static int tiled_lined(StatementWord text)
{
    static const char s_end[] = "\\n";
    return EMBED_CALL(cellul.has, CatenaFinitaCfg, .src = text.text, .cap = text.length, .other = s_end,
                      .other_len = 2u, .other_cap = 2u) != 0;
}

// the type of a value that its file does not tell, by its form
static const char *tiled_type(const JsonNode *node)
{
    const int truth = json_word_is(node->text, "true") || json_word_is(node->text, "false");
    const int whole = EMBED_CALL(cellul.span, CatenaFinitaCfg, .src = node->text.text, .cap = node->text.length,
                                 .other = "-0123456789") == node->text.length;
    return (node->kind == JSON_OBJECT)  ? "class"
           : (node->kind != JSON_VALUE) ? "string"
                                        : (truth ? "bool" : (whole ? "int" : "float"));
}

static void tiled_class(const Convert *convert, unsigned int at, unsigned int types, unsigned int depth);

// The property or the item with the value at `value`, after its word. `type` is the word of its type, empty for none,
// and `custom` that of its own type
static void tiled_property(const Convert *convert, unsigned int value, StatementWord type, StatementWord custom,
                           unsigned int depth)
{
    const JsonNode *const nodes = convert->tree->nodes;
    const JsonNode *const node = &nodes[value];
    const StatementWord own = (type.length != 0u) ? type : convert_word(tiled_type(node));
    if (!json_word_is(own, "string"))
    {
        tiled_value(convert, "type", own, 0);
    }
    if (custom.length != 0u)
    {
        tiled_value(convert, "propertytype", custom, 1);
    }
    if (node->kind == JSON_OBJECT)
    {
        mmgr_line_put(convert->out, (node->count != 0u) ? " :\n" : "\n");
        if (node->count != 0u)
        {
            tiled_class(convert, value, REDDO2D_NONE, depth + 1u);
            tiled_ended(convert, depth);
        }
        return;
    }
    if (node->kind == JSON_LIST)
    {
        mmgr_line_put(convert->out, (node->count != 0u) ? " :\n" : "\n");
        for (unsigned int item = value + 1u; item < node->next; item = nodes[item].next)
        {
            const unsigned int inside = json_child(convert->tree, item, "value");
            if ((nodes[item].kind == JSON_OBJECT) && (inside != REDDO2D_NONE))
            {
                tiled_begun(convert, depth + 1u, "item");
                tiled_property(convert, inside, tiled_text(convert, item, "type"),
                               tiled_text(convert, item, "propertytype"), depth + 1u);
            }
        }
        if (node->count != 0u)
        {
            tiled_ended(convert, depth);
        }
        return;
    }
    if ((node->kind == JSON_STRING) && tiled_lined(node->text))
    {
        mmgr_line_put(convert->out, " :\n");
        tiled_lines(convert, node->text, depth + 1u);
        tiled_ended(convert, depth);
        return;
    }
    tiled_value(convert, "value", node->text, node->kind == JSON_STRING);
    mmgr_line_ch(convert->out, '\n');
}

// The members of the object at `at` as properties. `types` is the object with the word of the type of each,
// REDDO2D_NONE for none
static void tiled_class(const Convert *convert, unsigned int at, unsigned int types, unsigned int depth)
{
    const JsonNode *const nodes = convert->tree->nodes;
    const StatementWord none = {"", 0u};
    tiled_begun(convert, depth, "properties :\n");
    for (unsigned int child = at + 1u; child < nodes[at].next; child = nodes[child].next)
    {
        StatementWord type = none;
        for (unsigned int each = (types != REDDO2D_NONE) ? (types + 1u) : 0u;
             (types != REDDO2D_NONE) && (each < nodes[types].next); each = nodes[each].next)
        {
            const int is = (nodes[each].key.length == nodes[child].key.length) &&
                           (EMBED_CALL(memor.cmp, MemoriaCfg, .src = nodes[each].key.text,
                                       .other = nodes[child].key.text, .bytes = nodes[child].key.length) == 0);
            type = is ? nodes[each].text : type;
        }
        tiled_begun(convert, depth + 1u, "property");
        tiled_value(convert, "name", nodes[child].key, 1);
        tiled_property(convert, child, type, none, depth + 1u);
    }
    tiled_ended(convert, depth);
}

// the properties of the object at `at`, with the names `key` and `types` of its members
static void tiled_properties(const Convert *convert, unsigned int at, const char *key, const char *types,
                             unsigned int depth)
{
    const JsonNode *const nodes = convert->tree->nodes;
    const unsigned int list = tiled_filled(convert, at, key);
    if (list == REDDO2D_NONE)
    {
        return;
    }
    if (nodes[list].kind == JSON_OBJECT)
    {
        tiled_class(convert, list, json_child(convert->tree, at, types), depth);
        return;
    }
    tiled_begun(convert, depth, "properties :\n");
    for (unsigned int item = list + 1u; item < nodes[list].next; item = nodes[item].next)
    {
        const unsigned int value = json_child(convert->tree, item, "value");
        if (value != REDDO2D_NONE)
        {
            tiled_begun(convert, depth + 1u, "property");
            tiled_value(convert, "name", tiled_text(convert, item, "name"), 1);
            tiled_property(convert, value, tiled_text(convert, item, "type"), tiled_text(convert, item, "propertytype"),
                           depth + 1u);
        }
    }
    tiled_ended(convert, depth);
}

// the image of the object at `at`, where it has one
static void tiled_image(const Convert *convert, unsigned int at, unsigned int depth)
{
    if (tiled_text(convert, at, "image").length != 0u)
    {
        tiled_statement(convert, at, depth, "image", TILED_KEYS(s_image_keys));
    }
}

// The tiles of the member `data` of the object at `at` as rows of its own `width`. The answer is REDDO2D_READ, or a
// refusal of the tiles
static unsigned int tiled_rows(const Convert *convert, unsigned int at, unsigned int coded, unsigned int depth)
{
    const unsigned int data = json_child(convert->tree, at, "data");
    const unsigned int columns = tiled_count(convert, at, "width");
    const unsigned int rows = tiled_count(convert, at, "height");
    if (data == REDDO2D_NONE)
    {
        return REDDO2D_READ;
    }
    const JsonNode *const node = &convert->tree->nodes[data];
    if (node->kind != JSON_STRING)
    {
        unsigned int place = 0u;
        unsigned int column = 0u;
        for (StatementWord number = json_number_next(node->text, &place); number.length != 0u;
             number = json_number_next(node->text, &place))
        {
            tiled_depth(convert, (column == 0u) ? depth : 0u);
            mmgr_line_put(convert->out, (column != 0u) ? " " : "");
            (void)mmgr_line_put_n(convert->out, number.text, number.length);
            column = ((column + 1u) >= columns) ? 0u : (column + 1u);
            mmgr_line_put(convert->out, (column == 0u) ? "\n" : "");
        }
        mmgr_line_put(convert->out, (column != 0u) ? "\n" : "");
        return REDDO2D_READ;
    }
    const unsigned long long places = (unsigned long long)columns * rows;
    if ((places == 0ULL) || (places > REDDO2D_MAP_PLACES))
    {
        return REDDO2D_RANGE;
    }
    unsigned int encoding = 0u;
    unsigned int compression = 0u;
    unsigned int answer = map_data_coded(tiled_text(convert, coded, "encoding"),
                                         tiled_text(convert, coded, "compression"), &encoding, &compression);
    embed_u32 *const gids = (embed_u32 *)g_platform_guard->temporary_buf_alloc(
        (embed_word)(places * EMBED_SIZEOF(embed_u32)), convert->args->owner);
    if (gids == EMBED_NULL)
    {
        return REDDO2D_NO_CELL;
    }
    // the bound above holds the places inside an unsigned int
    answer = (answer == REDDO2D_READ)
                 ? map_gids_read(node->text, encoding, compression, gids, (unsigned int)places, convert->args->owner)
                 : answer;
    for (unsigned int place = 0u; (answer == REDDO2D_READ) && (place < (unsigned int)places); place += 1u)
    {
        const unsigned int column = place % columns;
        tiled_depth(convert, (column == 0u) ? depth : 0u);
        mmgr_line_put(convert->out, (column != 0u) ? " " : "");
        mmgr_line_decimal(convert->out, gids[place], 1u);
        mmgr_line_put(convert->out, ((column + 1u) == columns) ? "\n" : "");
    }
    g_platform_guard->buf_release(gids, convert->args->owner);
    return answer;
}

// the points of the member `key` of the object at `at` as the statement `key`
static void tiled_points(const Convert *convert, unsigned int at, const char *key, unsigned int depth)
{
    const JsonNode *const nodes = convert->tree->nodes;
    const unsigned int list = json_child(convert->tree, at, key);
    if (list == REDDO2D_NONE)
    {
        return;
    }
    tiled_begun(convert, depth, key);
    mmgr_line_put(convert->out, " points \"");
    for (unsigned int point = list + 1u; point < nodes[list].next; point = nodes[point].next)
    {
        const StatementWord x = tiled_text(convert, point, "x");
        const StatementWord y = tiled_text(convert, point, "y");
        mmgr_line_put(convert->out, (point != (list + 1u)) ? " " : "");
        (void)mmgr_line_put_n(convert->out, x.text, x.length);
        mmgr_line_ch(convert->out, ',');
        (void)mmgr_line_put_n(convert->out, y.text, y.length);
    }
    mmgr_line_put(convert->out, "\"\n");
}

// the object at `at` with its properties and its shape
static void tiled_object(const Convert *convert, unsigned int at, unsigned int depth)
{
    static const char *const s_shapes[] = {"ellipse", "capsule", "point"};
    static const char *const s_lists[] = {"polygon", "polyline"};
    const JsonTree *const tree = convert->tree;
    const unsigned int text = json_child(tree, at, "text");
    int body = (tiled_filled(convert, at, "properties") != REDDO2D_NONE) || (text != REDDO2D_NONE);
    for (unsigned int each = 0u; each < 3u; each += 1u)
    {
        body = body || json_word_is(tiled_text(convert, at, s_shapes[each]), "true");
    }
    for (unsigned int each = 0u; each < 2u; each += 1u)
    {
        body = body || (json_child(tree, at, s_lists[each]) != REDDO2D_NONE);
    }
    tiled_begun(convert, depth, "object");
    tiled_keys(convert, at, TILED_KEYS(s_object_keys), json_child(tree, at, "template") != REDDO2D_NONE);
    mmgr_line_put(convert->out, body ? " :\n" : "\n");
    if (!body)
    {
        return;
    }
    tiled_properties(convert, at, "properties", "propertytypes", depth + 1u);
    for (unsigned int each = 0u; each < 2u; each += 1u)
    {
        tiled_points(convert, at, s_lists[each], depth + 1u);
    }
    for (unsigned int each = 0u; each < 3u; each += 1u)
    {
        if (json_word_is(tiled_text(convert, at, s_shapes[each]), "true"))
        {
            tiled_begun(convert, depth + 1u, s_shapes[each]);
            mmgr_line_ch(convert->out, '\n');
        }
    }
    if (text != REDDO2D_NONE)
    {
        const StatementWord words = tiled_text(convert, text, "text");
        tiled_begun(convert, depth + 1u, "text");
        tiled_keys(convert, text, TILED_KEYS(s_text_keys), 0);
        mmgr_line_put(convert->out, (words.length != 0u) ? " :\n" : "\n");
        if (words.length != 0u)
        {
            tiled_lines(convert, words, depth + 2u);
            tiled_ended(convert, depth + 1u);
        }
    }
    tiled_ended(convert, depth);
}

// The layer at `at`, also a group with the layers in it and the group of objects of a tile. The answer is REDDO2D_READ,
// or a refusal
static unsigned int tiled_layer(const Convert *convert, unsigned int at, unsigned int depth)
{
    const JsonNode *const nodes = convert->tree->nodes;
    const StatementWord type = tiled_text(convert, at, "type");
    const int tiles = json_word_is(type, "tilelayer");
    const int objects = json_word_is(type, "objectgroup");
    const int image = json_word_is(type, "imagelayer");
    const int group = json_word_is(type, "group");
    unsigned int answer = REDDO2D_READ;
    if (!tiles && !objects && !image && !group)
    {
        return REDDO2D_UNKNOWN;
    }
    tiled_begun(convert, depth, tiles ? "layer" : (objects ? "objectgroup" : (image ? "imagelayer" : "group")));
    if (objects)
    {
        tiled_keys(convert, at, TILED_KEYS(s_group_keys), 0);
    }
    tiled_keys(convert, at, TILED_KEYS(s_layer_keys), 0);
    // an early file has a size for a layer of objects or of an image too
    if (!group)
    {
        tiled_keys(convert, at, TILED_KEYS(s_old_size_keys), 0);
    }
    tiled_keys(convert, at, TILED_KEYS(s_shown_keys), 0);
    if (image)
    {
        tiled_keys(convert, at, TILED_KEYS(s_repeat_keys), 0);
    }
    const unsigned int inside = json_child(convert->tree, at, objects ? "objects" : "layers");
    const int body = tiles || image || (tiled_filled(convert, at, "properties") != REDDO2D_NONE) ||
                     ((inside != REDDO2D_NONE) && (nodes[inside].count != 0u));
    mmgr_line_put(convert->out, body ? " :\n" : "\n");
    if (!body)
    {
        return REDDO2D_READ;
    }
    if (image)
    {
        tiled_image(convert, at, depth + 1u);
    }
    tiled_properties(convert, at, "properties", "propertytypes", depth + 1u);
    const unsigned int chunks = json_child(convert->tree, at, "chunks");
    if (tiles && ((json_child(convert->tree, at, "data") != REDDO2D_NONE) || (chunks != REDDO2D_NONE)))
    {
        tiled_begun(convert, depth + 1u, "data");
        tiled_keys(convert, at, TILED_KEYS(s_data_keys), 0);
        mmgr_line_put(convert->out, (tiled_text(convert, at, "encoding").length == 0u) ? " encoding csv" : "");
        mmgr_line_put(convert->out, " :\n");
        answer = tiled_rows(convert, at, at, depth + 2u);
        for (unsigned int chunk = (chunks != REDDO2D_NONE) ? (chunks + 1u) : 0u;
             (answer == REDDO2D_READ) && (chunks != REDDO2D_NONE) && (chunk < nodes[chunks].next);
             chunk = nodes[chunk].next)
        {
            tiled_begun(convert, depth + 2u, "chunk");
            tiled_keys(convert, chunk, TILED_KEYS(s_chunk_keys), 0);
            mmgr_line_put(convert->out, " :\n");
            answer = tiled_rows(convert, chunk, at, depth + 3u);
            tiled_ended(convert, depth + 2u);
        }
        tiled_ended(convert, depth + 1u);
    }
    for (unsigned int child = (inside != REDDO2D_NONE) ? (inside + 1u) : 0u;
         (answer == REDDO2D_READ) && (inside != REDDO2D_NONE) && (child < nodes[inside].next);
         child = nodes[child].next)
    {
        if (objects)
        {
            tiled_object(convert, child, depth + 1u);
        }
        else
        {
            answer = tiled_layer(convert, child, depth + 1u);
        }
    }
    tiled_ended(convert, depth);
    return answer;
}

// the numbers of the member `key` of the object at `at` with a comma between two. With `empty` a number below 0 is
// empty
static void tiled_numbers(const Convert *convert, unsigned int at, const char *member, const char *key, int empty)
{
    const unsigned int child = json_child(convert->tree, at, member);
    unsigned int place = 0u;
    if ((child == REDDO2D_NONE) || (convert->tree->nodes[child].kind != JSON_NUMBERS))
    {
        return;
    }
    mmgr_line_ch(convert->out, ' ');
    mmgr_line_put(convert->out, key);
    mmgr_line_put(convert->out, " \"");
    const StatementWord text = convert->tree->nodes[child].text;
    for (StatementWord number = json_number_next(text, &place); number.length != 0u;)
    {
        (void)mmgr_line_put_n(convert->out, number.text, (empty && (number.text[0] == '-')) ? 0u : number.length);
        number = json_number_next(text, &place);
        mmgr_line_put(convert->out, (number.length != 0u) ? "," : "");
    }
    mmgr_line_ch(convert->out, '"');
}

// The tile at `at` of the tileset at `tileset`, REDDO2D_NONE for one that has properties alone. `id` is the name of its
// member in a file with an object of tiles. That file has the properties of the tiles in the tileset
static unsigned int tiled_tile(const Convert *convert, unsigned int tileset, unsigned int at, StatementWord id,
                               unsigned int depth)
{
    const JsonNode *const nodes = convert->tree->nodes;
    unsigned int answer = REDDO2D_READ;
    tiled_begun(convert, depth, "tile");
    if (id.length != 0u)
    {
        tiled_value(convert, "id", id, 0);
    }
    if (at != REDDO2D_NONE)
    {
        tiled_keys(convert, at, TILED_KEYS(s_tile_keys), 0);
        tiled_numbers(convert, at, "terrain", "terrain", 1);
    }
    mmgr_line_put(convert->out, " :\n");
    const char *const lists[2] = {"tileproperties", "tilepropertytypes"};
    unsigned int found[2] = {REDDO2D_NONE, REDDO2D_NONE};
    for (unsigned int which = 0u; (id.length != 0u) && (which < 2u); which += 1u)
    {
        const unsigned int list = json_child(convert->tree, tileset, lists[which]);
        for (unsigned int child = (list != REDDO2D_NONE) ? (list + 1u) : 0u;
             (list != REDDO2D_NONE) && (child < nodes[list].next); child = nodes[child].next)
        {
            const int is = (nodes[child].key.length == id.length) &&
                           (EMBED_CALL(memor.cmp, MemoriaCfg, .src = nodes[child].key.text, .other = id.text,
                                       .bytes = id.length) == 0);
            found[which] = is ? child : found[which];
        }
    }
    if ((found[0] != REDDO2D_NONE) && (nodes[found[0]].count != 0u))
    {
        tiled_class(convert, found[0], found[1], depth + 1u);
    }
    if (at != REDDO2D_NONE)
    {
        tiled_properties(convert, at, "properties", "propertytypes", depth + 1u);
        tiled_image(convert, at, depth + 1u);
        const unsigned int group = json_child(convert->tree, at, "objectgroup");
        answer = (group != REDDO2D_NONE) ? tiled_layer(convert, group, depth + 1u) : answer;
        const unsigned int frames = tiled_filled(convert, at, "animation");
        if (frames != REDDO2D_NONE)
        {
            tiled_begun(convert, depth + 1u, "animation :\n");
            for (unsigned int frame = frames + 1u; frame < nodes[frames].next; frame = nodes[frame].next)
            {
                tiled_statement(convert, frame, depth + 2u, "frame", TILED_KEYS(s_frame_keys));
            }
            tiled_ended(convert, depth + 1u);
        }
    }
    tiled_ended(convert, depth);
    return answer;
}

// The tiles of the tileset at `at`. The answer is REDDO2D_READ, or a refusal
static unsigned int tiled_tiles(const Convert *convert, unsigned int at, unsigned int depth)
{
    const JsonNode *const nodes = convert->tree->nodes;
    const StatementWord none = {"", 0u};
    const unsigned int tiles = tiled_filled(convert, at, "tiles");
    const unsigned int flags = tiled_filled(convert, at, "tileproperties");
    unsigned int answer = REDDO2D_READ;
    for (unsigned int tile = (tiles != REDDO2D_NONE) ? (tiles + 1u) : 0u;
         (answer == REDDO2D_READ) && (tiles != REDDO2D_NONE) && (tile < nodes[tiles].next); tile = nodes[tile].next)
    {
        answer = tiled_tile(convert, at, tile, (nodes[tiles].kind == JSON_OBJECT) ? nodes[tile].key : none, depth);
    }
    for (unsigned int flag = (flags != REDDO2D_NONE) ? (flags + 1u) : 0u;
         (answer == REDDO2D_READ) && (flags != REDDO2D_NONE) && (flag < nodes[flags].next); flag = nodes[flag].next)
    {
        // a tile with a member of its own has its properties there
        int known = 0;
        for (unsigned int tile = (tiles != REDDO2D_NONE) ? (tiles + 1u) : 0u;
             !known && (tiles != REDDO2D_NONE) && (tile < nodes[tiles].next); tile = nodes[tile].next)
        {
            known = (nodes[tile].key.length == nodes[flag].key.length) &&
                    (EMBED_CALL(memor.cmp, MemoriaCfg, .src = nodes[tile].key.text, .other = nodes[flag].key.text,
                                .bytes = nodes[flag].key.length) == 0);
        }
        answer = known ? answer : tiled_tile(convert, at, REDDO2D_NONE, nodes[flag].key, depth);
    }
    return answer;
}

// the wang sets of the tileset at `at`
static void tiled_wangsets(const Convert *convert, unsigned int at, unsigned int depth)
{
    static const char *const s_colors[][2] = {
        {"colors", "wangcolor"}, {"cornercolors", "wangcornercolor"}, {"edgecolors", "wangedgecolor"}};
    const JsonNode *const nodes = convert->tree->nodes;
    const unsigned int sets = tiled_filled(convert, at, "wangsets");
    if (sets == REDDO2D_NONE)
    {
        return;
    }
    tiled_begun(convert, depth, "wangsets :\n");
    for (unsigned int set = sets + 1u; set < nodes[sets].next; set = nodes[set].next)
    {
        tiled_begun(convert, depth + 1u, "wangset");
        tiled_keys(convert, set, TILED_KEYS(s_wangset_keys), 0);
        mmgr_line_put(convert->out, " :\n");
        for (unsigned int which = 0u; which < 3u; which += 1u)
        {
            const unsigned int colors = tiled_filled(convert, set, s_colors[which][0]);
            for (unsigned int color = (colors != REDDO2D_NONE) ? (colors + 1u) : 0u;
                 (colors != REDDO2D_NONE) && (color < nodes[colors].next); color = nodes[color].next)
            {
                const int body = tiled_filled(convert, color, "properties") != REDDO2D_NONE;
                tiled_begun(convert, depth + 2u, s_colors[which][1]);
                tiled_keys(convert, color, TILED_KEYS(s_wangcolor_keys), 0);
                mmgr_line_put(convert->out, body ? " :\n" : "\n");
                tiled_properties(convert, color, "properties", "propertytypes", depth + 3u);
                if (body)
                {
                    tiled_ended(convert, depth + 2u);
                }
            }
        }
        const unsigned int tiles = tiled_filled(convert, set, "wangtiles");
        for (unsigned int tile = (tiles != REDDO2D_NONE) ? (tiles + 1u) : 0u;
             (tiles != REDDO2D_NONE) && (tile < nodes[tiles].next); tile = nodes[tile].next)
        {
            tiled_begun(convert, depth + 2u, "wangtile");
            tiled_keys(convert, tile, TILED_KEYS(s_wangtile_keys), 0);
            tiled_numbers(convert, tile, "wangid", "wangid", 0);
            mmgr_line_ch(convert->out, '\n');
        }
        tiled_properties(convert, set, "properties", "propertytypes", depth + 2u);
        tiled_ended(convert, depth + 1u);
    }
    tiled_ended(convert, depth);
}

// the settings of the editor in the object at `at`
static void tiled_settings(const Convert *convert, unsigned int at, unsigned int depth)
{
    const unsigned int settings = tiled_filled(convert, at, "editorsettings");
    if (settings == REDDO2D_NONE)
    {
        return;
    }
    const unsigned int chunk = json_child(convert->tree, settings, "chunksize");
    const unsigned int file = json_child(convert->tree, settings, "export");
    tiled_begun(convert, depth, "editorsettings :\n");
    if (chunk != REDDO2D_NONE)
    {
        tiled_statement(convert, chunk, depth + 1u, "chunksize", TILED_KEYS(s_size_keys));
    }
    if (file != REDDO2D_NONE)
    {
        tiled_statement(convert, file, depth + 1u, "export", TILED_KEYS(s_export_keys));
    }
    tiled_ended(convert, depth);
}

// The tileset at `at`. The answer is REDDO2D_READ, or a refusal
static unsigned int tiled_tileset(const Convert *convert, unsigned int at, unsigned int depth)
{
    const JsonNode *const nodes = convert->tree->nodes;
    const unsigned int offset = json_child(convert->tree, at, "tileoffset");
    const unsigned int grid = json_child(convert->tree, at, "grid");
    const unsigned int turns = json_child(convert->tree, at, "transformations");
    const unsigned int terrains = tiled_filled(convert, at, "terrains");
    tiled_begun(convert, depth, "tileset");
    tiled_keys(convert, at, TILED_KEYS(s_tileset_keys), 0);
    if (json_child(convert->tree, at, "source") != REDDO2D_NONE)
    {
        mmgr_line_ch(convert->out, '\n');
        return REDDO2D_READ;
    }
    mmgr_line_put(convert->out, " :\n");
    tiled_settings(convert, at, depth + 1u);
    if (offset != REDDO2D_NONE)
    {
        tiled_statement(convert, offset, depth + 1u, "tileoffset", TILED_KEYS(s_offset_keys));
    }
    if (grid != REDDO2D_NONE)
    {
        tiled_statement(convert, grid, depth + 1u, "grid", TILED_KEYS(s_grid_keys));
    }
    if (turns != REDDO2D_NONE)
    {
        tiled_statement(convert, turns, depth + 1u, "transformations", TILED_KEYS(s_turn_keys));
    }
    tiled_properties(convert, at, "properties", "propertytypes", depth + 1u);
    tiled_image(convert, at, depth + 1u);
    if (terrains != REDDO2D_NONE)
    {
        tiled_begun(convert, depth + 1u, "terraintypes :\n");
        for (unsigned int terrain = terrains + 1u; terrain < nodes[terrains].next; terrain = nodes[terrain].next)
        {
            const int body = tiled_filled(convert, terrain, "properties") != REDDO2D_NONE;
            tiled_begun(convert, depth + 2u, "terrain");
            tiled_keys(convert, terrain, TILED_KEYS(s_terrain_keys), 0);
            mmgr_line_put(convert->out, body ? " :\n" : "\n");
            tiled_properties(convert, terrain, "properties", "propertytypes", depth + 3u);
            if (body)
            {
                tiled_ended(convert, depth + 2u);
            }
        }
        tiled_ended(convert, depth + 1u);
    }
    const unsigned int answer = tiled_tiles(convert, at, depth + 1u);
    tiled_wangsets(convert, at, depth + 1u);
    tiled_ended(convert, depth);
    return answer;
}

// a note for each member that the ruleset does not have, as the map text has no key for it
static void tiled_unknown_noted(const Convert *convert)
{
    const JsonNode *const nodes = convert->tree->nodes;
    for (unsigned int at = 0u; at < convert->tree->count; at += 1u)
    {
        // an early file has an object in the place of a list, and its members have names of their own
        const int listed = (nodes[at].key.length != 0u) && (nodes[at].rule != EMBED_NULL) &&
                           (nodes[at].rule->kind == REDDO2D_JSON_LIST);
        for (unsigned int child = at + 1u; !listed && (nodes[at].record != EMBED_NULL) && (child < nodes[at].next);
             child = nodes[child].next)
        {
            if (nodes[child].rule == EMBED_NULL)
            {
                convert_noted(convert, nodes[child].key, "Tiled has no such member, and it stays out");
            }
        }
    }
}

unsigned int convert_tiled_put(Convert *convert)
{
    const JsonNode *const nodes = convert->tree->nodes;
    const Reddo2dRuleRecord *const record = nodes[0].record;
    const StatementWord name = (record != EMBED_NULL) ? convert_word(record->name) : convert_word("");
    const unsigned int sets = tiled_filled(convert, 0u, "tilesets");
    const unsigned int layers = tiled_filled(convert, 0u, "layers");
    unsigned int answer = REDDO2D_READ;
    tiled_unknown_noted(convert);
    if (json_word_is(name, "tileset"))
    {
        return tiled_tileset(convert, 0u, 0u);
    }
    if (json_word_is(name, "template"))
    {
        const unsigned int set = json_child(convert->tree, 0u, "tileset");
        const unsigned int object = json_child(convert->tree, 0u, "object");
        mmgr_line_put(convert->out, "template :\n");
        answer = (set != REDDO2D_NONE) ? tiled_tileset(convert, set, 1u) : answer;
        if (object != REDDO2D_NONE)
        {
            tiled_object(convert, object, 1u);
        }
        tiled_ended(convert, 0u);
        return answer;
    }
    if (!json_word_is(name, "map"))
    {
        return REDDO2D_UNKNOWN;
    }
    mmgr_line_put(convert->out, "map");
    tiled_keys(convert, 0u, TILED_KEYS(s_map_keys), 0);
    mmgr_line_put(convert->out, " :\n");
    tiled_settings(convert, 0u, 1u);
    tiled_properties(convert, 0u, "properties", "propertytypes", 1u);
    for (unsigned int set = (sets != REDDO2D_NONE) ? (sets + 1u) : 0u;
         (answer == REDDO2D_READ) && (sets != REDDO2D_NONE) && (set < nodes[sets].next); set = nodes[set].next)
    {
        answer = tiled_tileset(convert, set, 1u);
    }
    for (unsigned int layer = (layers != REDDO2D_NONE) ? (layers + 1u) : 0u;
         (answer == REDDO2D_READ) && (layers != REDDO2D_NONE) && (layer < nodes[layers].next);
         layer = nodes[layer].next)
    {
        answer = tiled_layer(convert, layer, 1u);
    }
    tiled_ended(convert, 0u);
    return ((answer == REDDO2D_READ) && !mmgr_line_ok(convert->out)) ? REDDO2D_TOO_LARGE : answer;
}
