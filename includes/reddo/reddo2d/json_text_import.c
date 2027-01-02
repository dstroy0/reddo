// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// json_text_import.c: a JSON file of a game engine as a text of reddo. The JSON goes into a tree. Each ruleset of the
// program writes that tree again. The file takes the ruleset that gives each byte of it.
//
// An object whose members are those of its record becomes a statement with its keys, and each value that is the default
// stays out. Another object becomes a statement with the word `object`, and its members stay in their order. The export
// of the whole text is the last check
#include "cellularum_laboro/cellularum_laboro.h"
#include "json_text_internal.h"
#include "map_text_internal.h"
#include "memoria_operor/memoria_operor.h"
#include "text/messages/messages.h"

// The bytes of a file that the first look at a ruleset writes. A ruleset that differs in them does not write the rest
#define IMPORT_LOOK 4096ULL

// A read of JSON: its bytes, the place in them, and its tree. `refused` is the first refusal
typedef struct
{
    const char *text;
    unsigned int length;
    unsigned int at;
    unsigned int refused;
    JsonTree *tree;
} JsonRead;

// A write of a text: the tree, its ruleset and the output. `plain` is 1 for a text with no record, and `loose` is 1
// inside a statement with no record. `slashed` is 1 where the file has a backslash before each slash
typedef struct
{
    const JsonTree *tree;
    const Reddo2dRules *rules;
    VerbaLinea *out;
    int plain;
    int loose;
    int slashed;
} JsonImport;

// the place of the next byte that is no blank, and that byte. A file that ends gives 0
static char read_next(JsonRead *read)
{
    // the span lies inside the file, whose length is an unsigned int
    read->at += (unsigned int)EMBED_CALL(cellul.span, CatenaFinitaCfg, .src = read->text + read->at,
                                         .cap = read->length - read->at, .other = " \t\r\n");
    return (read->at < read->length) ? read->text[read->at] : '\0';
}

// The string that begins at the place of `read`, with no quotes and with each escape as it is
static StatementWord read_string(JsonRead *read)
{
    unsigned int at = read->at + 1u;
    int open = 1;
    while (open)
    {
        // the span lies inside the file
        at += (unsigned int)EMBED_CALL(cellul.span_not, CatenaFinitaCfg, .src = read->text + at,
                                       .cap = read->length - at, .other = "\"\\\n");
        const int escape = ((at + 1u) < read->length) && (read->text[at] == '\\');
        open = escape;
        at += escape ? 2u : 0u;
    }
    const int closed = (at < read->length) && (read->text[at] == '"');
    read->refused = closed ? read->refused : REDDO2D_MARKUP;
    const StatementWord word = {read->text + read->at + 1u, closed ? (at - read->at - 1u) : 0u};
    read->at = closed ? (at + 1u) : read->length;
    return word;
}

// The end of the list of numbers that begins at the place of `read`, 0 for a list with another thing in it, or with
// none
static unsigned int read_numbers_end(const JsonRead *read)
{
    const unsigned int from = read->at + 1u;
    // each span lies inside the file
    const unsigned int length =
        (unsigned int)EMBED_CALL(cellul.span, CatenaFinitaCfg, .src = read->text + from, .cap = read->length - from,
                                 .other = JSON_NUMBER_BYTES JSON_BETWEEN);
    const unsigned int blank = (unsigned int)EMBED_CALL(cellul.span, CatenaFinitaCfg, .src = read->text + from,
                                                        .cap = length, .other = JSON_BETWEEN);
    const int closed = ((from + length) < read->length) && (read->text[from + length] == ']');
    return (closed && (blank < length)) ? (from + length) : 0u;
}

// The value at the place of `read` with the name `key` into the tree, `depth` brackets deep
static void read_value(JsonRead *read, StatementWord key, unsigned int depth)
{
    const char first = read_next(read);
    const StatementWord none = {read->text, 0u};
    if (first == '"')
    {
        const StatementWord word = read_string(read);
        (void)json_node_put(read->tree, JSON_STRING, key, word);
        return;
    }
    const unsigned int numbers = (first == '[') ? read_numbers_end(read) : 0u;
    if (numbers != 0u)
    {
        const StatementWord word = {read->text + read->at + 1u, numbers - read->at - 1u};
        (void)json_node_put(read->tree, JSON_NUMBERS, key, word);
        read->at = numbers + 1u;
        return;
    }
    if ((first != '[') && (first != '{'))
    {
        // the span lies inside the file
        const unsigned int length =
            (unsigned int)EMBED_CALL(cellul.span_not, CatenaFinitaCfg, .src = read->text + read->at,
                                     .cap = read->length - read->at, .other = " \t\r\n,:]}[{\"");
        const StatementWord word = {read->text + read->at, length};
        const char byte = (length != 0u) ? word.text[0] : '\0';
        const int known = ((byte >= '0') && (byte <= '9')) || (byte == '-') || json_word_is(word, "true") ||
                          json_word_is(word, "false") || json_word_is(word, "null");
        read->refused = known ? read->refused : REDDO2D_MARKUP;
        (void)json_node_put(read->tree, JSON_VALUE, key, word);
        read->at += length;
        return;
    }
    if (depth == JSON_DEPTH)
    {
        read->refused = REDDO2D_RANGE;
        return;
    }
    const int object = first == '{';
    const unsigned int node = json_node_put(read->tree, object ? JSON_OBJECT : JSON_LIST, key, none);
    unsigned int count = 0u;
    read->at += 1u;
    char next = read_next(read);
    while ((read->refused == REDDO2D_READ) && (next != (object ? '}' : ']')))
    {
        StatementWord name = none;
        if (object)
        {
            read->refused = (next == '"') ? read->refused : REDDO2D_MARKUP;
            name = (next == '"') ? read_string(read) : none;
            const int parted = read_next(read) == ':';
            read->refused = parted ? read->refused : REDDO2D_MARKUP;
            read->at += parted ? 1u : 0u;
        }
        if (read->refused == REDDO2D_READ)
        {
            read_value(read, name, depth + 1u);
        }
        count += 1u;
        const int more = read_next(read) == ',';
        read->at += more ? 1u : 0u;
        next = read_next(read);
        read->refused = (more || (next == (object ? '}' : ']'))) ? read->refused : REDDO2D_MARKUP;
    }
    read->at += (read->refused == REDDO2D_READ) ? 1u : 0u;
    json_node_ended(read->tree, node, count);
}

// the bytes of the mark of UTF-8 at the start of the `length` bytes at `text`, 0 for none
static unsigned int import_mark(const char *text, unsigned int length)
{
    static const char s_mark[] = "\xef\xbb\xbf";
    const unsigned int bytes = EMBED_SIZEOF(s_mark) - 1u;
    return ((length >= bytes) && (EMBED_CALL(memor.cmp, MemoriaCfg, .src = text, .other = s_mark, .bytes = bytes) == 0))
               ? bytes
               : 0u;
}

// The `length` bytes at `text` into `tree`, with the count of its nodes. The answer is REDDO2D_READ, or a refusal,
// whose place goes into `at`
static unsigned int read_file(const char *text, unsigned int length, JsonTree *tree, unsigned int *at)
{
    JsonRead read = {.text = text, .length = length, .at = import_mark(text, length), .tree = tree};
    const StatementWord none = {text, 0u};
    tree->count = 0u;
    read_value(&read, none, 0u);
    const int whole = read_next(&read) == '\0';
    *at = read.at;
    return (read.refused != REDDO2D_READ) ? read.refused : (whole ? REDDO2D_READ : REDDO2D_MARKUP);
}

// a line of the text at the depth `depth`
static void import_line_begun(const JsonImport *import, unsigned int depth)
{
    for (unsigned int at = 0u; at < depth; at += 1u)
    {
        mmgr_line_put(import->out, "  ");
    }
}

// The string `text` in quotes onto `out`, with the entities and the slashes of the call below
static void import_quoted_put(VerbaLinea *out, StatementWord text, int slashed)
{
    unsigned int at = 0u;
    mmgr_line_ch(out, '"');
    while (at < text.length)
    {
        // the span lies inside the text
        const unsigned int plain = (unsigned int)EMBED_CALL(cellul.span_not, CatenaFinitaCfg, .src = text.text + at,
                                                            .cap = text.length - at, .other = "\\&\"\n\r");
        (void)mmgr_line_put_n(out, text.text + at, plain);
        at += plain;
        // a string of a property list has its quotes, its line ends and its backslashes as they are
        const char byte = (at < text.length) ? text.text[at] : '\0';
        const int raw = (byte == '"') || (byte == '\n') || (byte == '\r');
        const int escape = (byte == '\\') && ((at + 1u) < text.length);
        const int quote = escape && (text.text[at + 1u] == '"');
        const int slash = slashed && escape && (text.text[at + 1u] == '/');
        // each other escape stays as the file has it, with the byte after it
        (void)mmgr_line_put_n(out, text.text + at, (escape && !quote && !slash) ? 2u : 0u);
        mmgr_line_put(out, slash ? "/" : "");
        mmgr_line_put(out, (quote || (byte == '"')) ? "&quot;" : ((byte == '&') ? "&amp;" : ""));
        mmgr_line_put(out, (byte == '\n') ? "&#10;" : ((byte == '\r') ? "&#13;" : ""));
        mmgr_line_put(out, (!escape && !raw && (byte == '\\')) ? "\\" : "");
        at += escape ? 2u : ((at < text.length) ? 1u : 0u);
    }
    mmgr_line_ch(out, '"');
}

// The string `text` as a word. It goes in quotes where it would read as another thing. In quotes, each quote is an
// entity. With `slashed` a slash loses the backslash that Tiled puts before it
static void import_string_put(VerbaLinea *out, StatementWord text, int slashed)
{
    const char first = (text.length != 0u) ? text.text[0] : '\0';
    const int bare = (text.length != 0u) &&
                     (EMBED_CALL(cellul.span_not, CatenaFinitaCfg, .src = text.text, .cap = text.length,
                                 .other = " \t\n\r,()[]{}\":;&\\") == text.length) &&
                     !((first >= '0') && (first <= '9')) && (first != '-') && !json_word_is(text, "true") &&
                     !json_word_is(text, "false") && !json_word_is(text, "null");
    if (bare)
    {
        (void)mmgr_line_put_n(out, text.text, text.length);
        return;
    }
    import_quoted_put(out, text, slashed);
}

static void import_word_put(VerbaLinea *out, StatementWord text)
{
    import_string_put(out, text, 0);
}

// a name as the first word of a statement. A name that the text has for itself goes in quotes
static void import_name_put(VerbaLinea *out, StatementWord name)
{
    const int own = json_word_is(name, JSON_END) || json_word_is(name, JSON_ITEM) || json_word_is(name, JSON_SET);
    mmgr_line_put(out, own ? "\"" : "");
    if (own)
    {
        (void)mmgr_line_put_n(out, name.text, name.length);
    }
    else
    {
        import_word_put(out, name);
    }
    mmgr_line_put(out, own ? "\"" : "");
}

// whether the word `text` is the template `made` with the name `name` and the name of the root
static int import_template_is(const JsonTree *tree, StatementWord text, const char *made, StatementWord name)
{
    unsigned int at = 0u;
    int is = 1;
    const char *from = made;
    // a part between two marks is a step
    while (is && (*from != '\0'))
    {
        const unsigned int plain = (unsigned int)EMBED_CALL(cellul.span_not, CatenaFinitaCfg, .src = from,
                                                            .cap = REDDO2D_RULE_BYTES, .other = "*@");
        const StatementWord mark = (*from == '*') ? name : tree->root_name;
        const StatementWord part = (plain != 0u) ? (StatementWord){from, plain} : mark;
        is = ((text.length - at) >= part.length) &&
             (EMBED_CALL(memor.cmp, MemoriaCfg, .src = text.text + at, .other = part.text, .bytes = part.length) == 0);
        at += is ? part.length : 0u;
        from += (plain != 0u) ? plain : 1u;
    }
    return is && (at == text.length);
}

// The object at `at` as one word, for a member whose object has a name and a path. The answer is 1 with the word in
// `word`, or 0 for an object of another form
static int import_reference(const JsonImport *import, unsigned int at, JsonWord *word)
{
    const JsonNode *const nodes = import->tree->nodes;
    const Reddo2dRule *const rule = nodes[at].rule;
    if ((nodes[at].kind != JSON_OBJECT) || (nodes[at].count != 2u) || (nodes[at + 1u].kind != JSON_STRING) ||
        (nodes[at + 2u].kind != JSON_STRING) || !json_word_is(nodes[at + 1u].key, "name") ||
        !json_word_is(nodes[at + 2u].key, "path"))
    {
        return 0;
    }
    const StatementWord name = nodes[at + 1u].text;
    const StatementWord path = nodes[at + 2u].text;
    if (rule->kind == REDDO2D_JSON_REFERENCE)
    {
        *word = (JsonWord){JSON_STRING, name};
        return import_template_is(import->tree, path, rule->from, name);
    }
    // the name of a folder is the last part of its path
    const char *const slash =
        EMBED_CALL(cellul.chr_last, CatenaFinitaCfg, .src = path.text, .cap = path.length, .byte = '/');
    const unsigned int first = (slash != EMBED_NULL) ? (unsigned int)((slash - path.text) + 1) : 0u;
    const char *const point =
        EMBED_CALL(cellul.chr_last, CatenaFinitaCfg, .src = path.text + first, .cap = path.length - first, .byte = '.');
    const unsigned int end = (point != EMBED_NULL) ? (unsigned int)(point - path.text) : path.length;
    *word = (JsonWord){JSON_STRING, path};
    return ((end - first) == name.length) &&
           (EMBED_CALL(memor.cmp, MemoriaCfg, .src = path.text + first, .other = name.text, .bytes = name.length) == 0);
}

// The node at `at` as one word of a statement. The answer is 1 with the word in `word`, or 0 for a node that needs a
// body
static int import_word(const JsonImport *import, unsigned int at, JsonWord *word)
{
    const JsonNode *const node = &import->tree->nodes[at];
    const Reddo2dRule *const rule = import->plain ? EMBED_NULL : node->rule;
    *word = (JsonWord){node->kind, node->text};
    const int referred =
        (rule != EMBED_NULL) && ((rule->kind == REDDO2D_JSON_REFERENCE) || (rule->kind == REDDO2D_JSON_FOLDER));
    if (referred && (node->kind == JSON_OBJECT) && (node->count != 0u))
    {
        return import_reference(import, at, word);
    }
    if (node->kind == JSON_NUMBERS)
    {
        const int rows =
            (rule != EMBED_NULL) && ((rule->kind == REDDO2D_JSON_ROWS) || (rule->kind == REDDO2D_JSON_PACKED));
        return !rows && (json_numbers_counted(node->text) <= JSON_WORD_NUMBERS);
    }
    return ((node->kind != JSON_OBJECT) && (node->kind != JSON_LIST)) || (node->count == 0u);
}

// the word `word` onto the text
static void import_value_put(const JsonImport *import, JsonWord word)
{
    unsigned int at = 0u;
    switch (word.kind)
    {
    case JSON_STRING:
        import_string_put(import->out, word.text, import->slashed);
        return;
    case JSON_OBJECT:
        mmgr_line_put(import->out, "{}");
        return;
    case JSON_LIST:
        mmgr_line_put(import->out, "[]");
        return;
    case JSON_NUMBERS:
        mmgr_line_ch(import->out, '[');
        for (StatementWord number = json_number_next(word.text, &at); number.length != 0u;)
        {
            (void)mmgr_line_put_n(import->out, number.text, number.length);
            number = json_number_next(word.text, &at);
            mmgr_line_put(import->out, (number.length != 0u) ? "," : "");
        }
        mmgr_line_ch(import->out, ']');
        return;
    default:
        (void)mmgr_line_put_n(import->out, word.text.text, word.text.length);
        return;
    }
}

// Whether the word `word` of the member `rule` is what the export takes where the text has no such key. `object` is the
// object that holds the member
static int import_default_is(const JsonImport *import, const Reddo2dRule *rule, unsigned int object, JsonWord word)
{
    // a member that can be away is there only where the text has it
    if (rule->given != 0u)
    {
        return 0;
    }
    if (rule->mapped != 0u)
    {
        // the value of another member
        const unsigned int other = json_child(import->tree, object, rule->from);
        const JsonNode *const node = (other != REDDO2D_NONE) ? &import->tree->nodes[other] : EMBED_NULL;
        return (node != EMBED_NULL) && (node->kind == word.kind) && (node->text.length == word.text.length) &&
               (EMBED_CALL(memor.cmp, MemoriaCfg, .src = node->text.text, .other = word.text.text,
                           .bytes = word.text.length) == 0);
    }
    if (rule->defaulted == 0u)
    {
        return 0;
    }
    const JsonWord fallback = json_word_default(rule);
    if (word.kind != fallback.kind)
    {
        return 0;
    }
    if (word.kind == JSON_STRING)
    {
        const unsigned int name = json_child(import->tree, object, "name");
        const StatementWord none = {"", 0u};
        return import_template_is(import->tree, word.text, rule->fallback_word,
                                  (name != REDDO2D_NONE) ? import->tree->nodes[name].text : none);
    }
    return (word.kind == JSON_LIST) || (word.kind == JSON_OBJECT) || json_word_is(word.text, rule->fallback_word);
}

static void import_plain_put(const JsonImport *import, unsigned int at, StatementWord name, unsigned int depth);
static void import_ruled_put(const JsonImport *import, unsigned int at, unsigned int depth);
static void import_ordered_put(const JsonImport *import, unsigned int at, unsigned int depth);

// Whether the object at `at` goes into the text by its record
static int import_ruled(const JsonImport *import, unsigned int at)
{
    return !import->plain && (import->tree->nodes[at].fits != 0u);
}

// Whether each item of the list at `at` has a record that the export finds again. The member names that record, or the
// record has a type and is in that member. An item that does not fit its record goes by the name of it, with the
// members that it has
static int import_items_ruled(const JsonImport *import, unsigned int at)
{
    const JsonNode *const nodes = import->tree->nodes;
    const Reddo2dRule *const rule = nodes[at].rule;
    int ruled =
        !import->plain && (rule != EMBED_NULL) && (rule->kind == REDDO2D_JSON_LIST) && (nodes[at].kind == JSON_LIST);
    for (unsigned int child = at + 1u; ruled && (child < nodes[at].next); child = nodes[child].next)
    {
        ruled = (nodes[child].record != EMBED_NULL) && (json_ordered(import->rules) ? (nodes[child].fits != 0u) : 1) &&
                ((rule->other[0] != '\0') || (EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = nodes[child].record->other,
                                                         .other = rule->member, .cap = REDDO2D_RULE_BYTES) != 0));
    }
    return ruled;
}

// the keys of the object at `at` by its record, with those of each flat object in it
static void import_keys_put(const JsonImport *import, unsigned int at)
{
    const JsonNode *const nodes = import->tree->nodes;
    for (unsigned int child = at + 1u; child < nodes[at].next; child = nodes[child].next)
    {
        const Reddo2dRule *const rule = nodes[child].rule;
        JsonWord word;
        if (rule->kind == REDDO2D_JSON_FLAT)
        {
            import_keys_put(import, child);
            continue;
        }
        if (!import_word(import, child, &word) || import_default_is(import, rule, at, word))
        {
            continue;
        }
        mmgr_line_ch(import->out, ' ');
        mmgr_line_put(import->out, rule->key);
        mmgr_line_ch(import->out, ' ');
        import_value_put(import, word);
    }
}

// the numbers at `at` as rows of the text, each run of a packed list as its numbers
static void import_rows_put(const JsonImport *import, unsigned int at, unsigned int depth)
{
    const JsonNode *const nodes = import->tree->nodes;
    const Reddo2dRule *const rule = nodes[at].rule;
    const StatementWord text = nodes[at].text;
    const int packed = (rule != EMBED_NULL) && (rule->kind == REDDO2D_JSON_PACKED) && !import->loose;
    unsigned int columns = 0u;
    // the count of a row is a member of the object that holds the list, before it or after it
    unsigned int holder = (at != 0u) ? (at - 1u) : 0u;
    while ((holder > 0u) && (nodes[holder].next <= at))
    {
        holder -= 1u;
    }
    const unsigned int own =
        ((rule != EMBED_NULL) && (rule->from[0] != '\0')) ? json_child(import->tree, holder, rule->from) : REDDO2D_NONE;
    double wide = 0.0;
    if ((own != REDDO2D_NONE) && (nodes[own].kind == JSON_VALUE) &&
        (statement_number(nodes[own].text, &wide) == REDDO2D_READ) && (wide >= 1.0) && (wide <= 65535.0))
    {
        // the comparison comes first, and thus the cast holds the count
        columns = (unsigned int)wide;
    }
    for (unsigned int back = at; (rule != EMBED_NULL) && (rule->from[0] != '\0') && (columns == 0u) && (back > 0u);
         back -= 1u)
    {
        double number = 0.0;
        const JsonNode *const other = &nodes[back - 1u];
        const int is = json_word_is(other->key, rule->from) && (other->kind == JSON_VALUE) &&
                       (statement_number(other->text, &number) == REDDO2D_READ) && (number >= 1.0) &&
                       (number <= 65535.0);
        // the comparison comes first, and thus the cast holds the count
        columns = is ? (unsigned int)number : columns;
    }
    columns = (columns != 0u) ? columns : JSON_ROW;
    unsigned int place = 0u;
    unsigned int column = 0u;
    unsigned int plain = 0u;
    for (StatementWord number = json_number_next(text, &place); number.length != 0u;
         number = json_number_next(text, &place))
    {
        unsigned int times = 1u;
        double count = 0.0;
        if (packed && (plain == 0u))
        {
            // a count below 0 is a run of the number after it
            const int read = statement_number(number, &count) == REDDO2D_READ;
            const int run = read && (count < 0.0) && (count >= -(double)REDDO2D_FILE_BYTES);
            const int some = read && (count > 0.0) && (count <= (double)REDDO2D_FILE_BYTES);
            // the comparisons come first, and thus each cast holds the count
            plain = some ? (unsigned int)count : 0u;
            times = run ? (unsigned int)-count : 0u;
            number = run ? json_number_next(text, &place) : number;
        }
        else
        {
            plain -= packed ? 1u : 0u;
        }
        for (unsigned int each = 0u; (each < times) && mmgr_line_ok(import->out); each += 1u)
        {
            if (column == 0u)
            {
                import_line_begun(import, depth);
            }
            mmgr_line_put(import->out, (column != 0u) ? " " : "");
            (void)mmgr_line_put_n(import->out, number.text, number.length);
            column = ((column + 1u) == columns) ? 0u : (column + 1u);
            mmgr_line_put(import->out, (column == 0u) ? "\n" : "");
        }
    }
    mmgr_line_put(import->out, (column != 0u) ? "\n" : "");
}

// Whether the object at `at`, which goes by its record, has a member that needs a body
static int import_bodied(const JsonImport *import, unsigned int at)
{
    const JsonNode *const nodes = import->tree->nodes;
    int bodied = 0;
    for (unsigned int child = at + 1u; !bodied && (child < nodes[at].next); child = nodes[child].next)
    {
        JsonWord word;
        bodied = (nodes[child].rule->kind == REDDO2D_JSON_FLAT) ? import_bodied(import, child)
                                                                : !import_word(import, child, &word);
    }
    return bodied;
}

// Whether the member at `child` is an object with named items, each of which fits its record
static int import_items_named(const JsonImport *import, unsigned int child)
{
    const JsonNode *const nodes = import->tree->nodes;
    int named = !import->plain && json_named(import->rules, nodes[child].rule) && (nodes[child].kind == JSON_OBJECT) &&
                (nodes[child].count != 0u);
    for (unsigned int item = child + 1u; named && (item < nodes[child].next); item = nodes[item].next)
    {
        named = nodes[item].fits != 0u;
    }
    return named;
}

// The member at `child`, which needs a body, as its statements at the depth `depth`
static void import_child_put(const JsonImport *import, unsigned int child, unsigned int depth)
{
    const JsonNode *const nodes = import->tree->nodes;
    const Reddo2dRule *const rule = nodes[child].rule;
    if (import_items_named(import, child))
    {
        // the name of the item goes after that of its record
        for (unsigned int item = child + 1u; item < nodes[child].next; item = nodes[item].next)
        {
            import_line_begun(import, depth);
            mmgr_line_put(import->out, nodes[item].record->name);
            mmgr_line_ch(import->out, ' ');
            import_quoted_put(import->out, nodes[item].key, 0);
            import_ordered_put(import, item, depth);
        }
    }
    else if (import_items_ruled(import, child))
    {
        for (unsigned int item = child + 1u; item < nodes[child].next; item = nodes[item].next)
        {
            const char *const record = nodes[item].record->name;
            if (nodes[item].fits != 0u)
            {
                import_ruled_put(import, item, depth);
                continue;
            }
            // a name of a record is below REDDO2D_RULE_BYTES
            const StatementWord name = {record, (unsigned int)EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = record,
                                                                         .cap = REDDO2D_RULE_BYTES)};
            import_plain_put(import, item, name, depth);
        }
    }
    else if ((rule->kind == REDDO2D_JSON_OBJECT) && import_ruled(import, child))
    {
        import_ruled_put(import, child, depth);
    }
    else
    {
        const StatementWord key = {rule->key, (unsigned int)EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = rule->key,
                                                                       .cap = REDDO2D_RULE_BYTES)};
        import_plain_put(import, child, key, depth);
    }
}

// the members of the object at `at` that need a body, each as a statement at the depth `depth`
static void import_children_put(const JsonImport *import, unsigned int at, unsigned int depth)
{
    const JsonNode *const nodes = import->tree->nodes;
    for (unsigned int child = at + 1u; child < nodes[at].next; child = nodes[child].next)
    {
        const Reddo2dRule *const rule = nodes[child].rule;
        JsonWord word;
        if (rule->kind == REDDO2D_JSON_FLAT)
        {
            import_children_put(import, child, depth);
        }
        else if (!import_word(import, child, &word))
        {
            import_child_put(import, child, depth);
        }
    }
}

// The keys of the members of the object at `at` from the node `child` on, and the node after them. They end at a member
// that needs a body, or at the most of one line. A flat object gives its own keys, and an empty one gives `{}`
static unsigned int import_ordered_keys(const JsonImport *import, unsigned int at, unsigned int child)
{
    const JsonNode *const nodes = import->tree->nodes;
    unsigned int left = JSON_WORDS_PLAIN;
    JsonWord word;
    while ((child < nodes[at].next) && (left != 0u))
    {
        const int flat = (nodes[child].rule->kind == REDDO2D_JSON_FLAT) && (nodes[child].count != 0u);
        if (!flat && !import_word(import, child, &word))
        {
            return child;
        }
        // a flat object has its members after its node, and each of them is one word
        const unsigned int end = nodes[child].next;
        for (unsigned int own = flat ? (child + 1u) : child; own < end; own = nodes[own].next)
        {
            (void)import_word(import, own, &word);
            mmgr_line_ch(import->out, ' ');
            mmgr_line_put(import->out, nodes[own].rule->key);
            mmgr_line_ch(import->out, ' ');
            import_value_put(import, word);
        }
        left -= 1u;
        child = end;
    }
    return child;
}

// The object at `at` after the name of its record, with its members in their order. Each member before the first body
// is a key of the statement, and the others are in the body. A `set` has the keys there
static void import_ordered_put(const JsonImport *import, unsigned int at, unsigned int depth)
{
    const JsonNode *const nodes = import->tree->nodes;
    unsigned int child = import_ordered_keys(import, at, at + 1u);
    const int bodied = child < nodes[at].next;
    mmgr_line_put(import->out, bodied ? " " JSON_BODY "\n" : "\n");
    while (child < nodes[at].next)
    {
        const Reddo2dRule *const rule = nodes[child].rule;
        JsonWord word;
        if (((rule->kind == REDDO2D_JSON_FLAT) && (nodes[child].count != 0u)) || import_word(import, child, &word))
        {
            import_line_begun(import, depth + 1u);
            mmgr_line_put(import->out, JSON_SET);
            child = import_ordered_keys(import, at, child);
            mmgr_line_ch(import->out, '\n');
            continue;
        }
        import_child_put(import, child, depth + 1u);
        child = nodes[child].next;
    }
    if (bodied)
    {
        import_line_begun(import, depth);
        mmgr_line_put(import->out, JSON_END "\n");
    }
}

// the object at `at` as the statement of its record
static void import_ruled_put(const JsonImport *outer, unsigned int at, unsigned int depth)
{
    const JsonImport ruled = {outer->tree, outer->rules, outer->out, outer->plain, 0, outer->slashed};
    const JsonImport *const import = &ruled;
    import_line_begun(import, depth);
    mmgr_line_put(import->out, import->tree->nodes[at].record->name);
    if (json_ordered(import->rules))
    {
        import_ordered_put(import, at, depth);
        return;
    }
    import_keys_put(import, at);
    if (import_bodied(import, at))
    {
        mmgr_line_put(import->out, " " JSON_BODY "\n");
        import_children_put(import, at, depth + 1u);
        import_line_begun(import, depth);
        mmgr_line_put(import->out, JSON_END);
    }
    mmgr_line_ch(import->out, '\n');
}

// The node at `at` as the statement `name` with no record. An object has the word `object` and its members in their
// order. A list has the word `list` and an `item` for each of its items
static void import_plain_put(const JsonImport *import, unsigned int at, StatementWord name, unsigned int depth)
{
    static const StatementWord s_item = {JSON_ITEM, EMBED_SIZEOF(JSON_ITEM) - 1u};
    const JsonImport plain = {import->tree, import->rules, import->out, 1, 1, import->slashed};
    // an item with a record of its own goes by it, also in a list with no record
    const JsonImport within = {import->tree, import->rules, import->out, import->plain, 1, import->slashed};
    const JsonNode *const nodes = import->tree->nodes;
    const JsonNode *const node = &nodes[at];
    const int item = name.text == s_item.text;
    JsonWord word;
    import_line_begun(import, depth);
    mmgr_line_put(import->out, item ? JSON_ITEM : "");
    if (!item)
    {
        import_name_put(import->out, name);
    }
    // the rows of a member of a record have a body, also where they are few
    if (import_word(import->loose ? &plain : import, at, &word))
    {
        mmgr_line_ch(import->out, ' ');
        import_value_put(import, word);
        mmgr_line_ch(import->out, '\n');
        return;
    }
    if (node->kind == JSON_NUMBERS)
    {
        mmgr_line_put(import->out, " " JSON_BODY "\n");
        import_rows_put(import, at, depth + 1u);
        import_line_begun(import, depth);
        mmgr_line_put(import->out, JSON_END "\n");
        return;
    }
    const int object = node->kind == JSON_OBJECT;
    mmgr_line_put(import->out, object ? " " JSON_WORD_OBJECT : " " JSON_WORD_LIST);
    unsigned int child = at + 1u;
    // the members before the first body go on the line of the object. An object with too many of them has a body
    unsigned int most = JSON_WORDS_PLAIN;
    while (object && (child < node->next) && (most != 0u) && import_word(&plain, child, &word))
    {
        mmgr_line_ch(import->out, ' ');
        import_word_put(import->out, nodes[child].key);
        mmgr_line_ch(import->out, ' ');
        import_value_put(import, word);
        most -= 1u;
        child = nodes[child].next;
    }
    mmgr_line_put(import->out, (child < node->next) ? " " JSON_BODY "\n" : "\n");
    if (child == node->next)
    {
        return;
    }
    while (child < node->next)
    {
        if (!object || !import_word(&plain, child, &word))
        {
            const int named = !object && import_ruled(import, child) && (nodes[child].rule != EMBED_NULL) &&
                              (nodes[child].rule->other[0] != 0);
            if (named)
            {
                import_ruled_put(import, child, depth + 1u);
            }
            else
            {
                import_plain_put(&within, child, object ? nodes[child].key : s_item, depth + 1u);
            }
            child = nodes[child].next;
            continue;
        }
        import_line_begun(import, depth + 1u);
        mmgr_line_put(import->out, JSON_SET);
        most = JSON_WORDS_PLAIN;
        while ((child < node->next) && (most != 0u) && import_word(&plain, child, &word))
        {
            mmgr_line_ch(import->out, ' ');
            import_word_put(import->out, nodes[child].key);
            mmgr_line_ch(import->out, ' ');
            import_value_put(import, word);
            most -= 1u;
            child = nodes[child].next;
        }
        mmgr_line_ch(import->out, '\n');
    }
    import_line_begun(import, depth);
    mmgr_line_put(import->out, JSON_END "\n");
}

// Whether the tree in the form `form` is the `length` bytes at `text`. A long file goes in two looks, and the first one
// has its first bytes alone
static int import_form_is(const JsonForm *form, const JsonTree *tree, const char *text, unsigned int length)
{
    int same = 1;
    for (unsigned int look = 0u; same && (look < 2u); look += 1u)
    {
        PlatformText made;
        platform_text_begun(&made, REDDO2D_FILE_BYTES, platform_owner_place(form->owner), PLATFORM_TIER_MOVABLE);
        json_tree_put(form, tree, &made, (look == 0u) ? IMPORT_LOOK : 0ULL);
        const char *const bytes = mmgr_line_ok(&made.line) ? platform_text_bytes(&made) : EMBED_NULL;
        const unsigned long long size = platform_text_size(&made);
        const unsigned long long part = (look == 0u) ? ((size < IMPORT_LOOK) ? size : IMPORT_LOOK) : size;
        // the part is below REDDO2D_FILE_BYTES, the bound of the text
        same = (bytes != EMBED_NULL) && (part <= length) && ((look == 0u) || (size == length)) &&
               (EMBED_CALL(memor.cmp, MemoriaCfg, .src = bytes, .other = text, .bytes = (embed_word)part) == 0);
        platform_text_ended(&made);
    }
    return same;
}

// The text of the tree by the ruleset of `form` onto `out`, with no record where `plain` is 1. What its root is goes
// into `root`
static void import_text_put(const JsonForm *form, const JsonTree *tree, PlatformText *out, int plain,
                            StatementWord blanks, unsigned int *root)
{
    static const StatementWord s_asset = {"asset", 5u};
    const int slashed = (form->rules->print[REDDO2D_PRINT_BRACES] != 0.0) && json_brace_slashed(form->variant);
    const JsonImport import = {tree, form->rules, &out->line, plain, plain, slashed};
    static const char *const s_keys[] = {"variant", "lead", "tail", "mark", "crlf"};
    const unsigned int values[] = {form->variant, form->lead, form->tail, form->mark, form->crlf};
    mmgr_line_put(&out->line, JSON_FORMAT " ");
    mmgr_line_put(&out->line, form->rules->name);
    for (unsigned int at = 0u; at < (EMBED_SIZEOF(values) / EMBED_SIZEOF(values[0])); at += 1u)
    {
        if (values[at] != 0u)
        {
            mmgr_line_ch(&out->line, ' ');
            mmgr_line_put(&out->line, s_keys[at]);
            mmgr_line_ch(&out->line, ' ');
            mmgr_line_decimal(&out->line, values[at], 1u);
        }
    }
    mmgr_line_ch(&out->line, '\n');
    (void)mmgr_line_put_n(&out->line, blanks.text, blanks.length);
    const Reddo2dRuleRecord *const record = tree->nodes[0].record;
    *root = json_text_root((record != EMBED_NULL) ? record->name : "");
    if (import_ruled(&import, 0u))
    {
        import_ruled_put(&import, 0u, 0u);
    }
    else
    {
        const StatementWord name = {
            (record != EMBED_NULL) ? record->name : "",
            (record != EMBED_NULL)
                ? (unsigned int)EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = record->name, .cap = REDDO2D_RULE_BYTES)
                : 0u};
        import_plain_put(&import, 0u, (record != EMBED_NULL) ? name : s_asset, 0u);
    }
}

// Whether the export of the text `text` gives the file of `args` again. With `blanks` the lines for the blanks that are
// not the same go there, and they are empty for a file with other words
static int import_trip_is(const Reddo2dJsonTextCfg *args, PlatformText *text, PlatformText *blanks)
{
    const char *const bytes = mmgr_line_ok(&text->line) ? platform_text_bytes(text) : EMBED_NULL;
    if (bytes == EMBED_NULL)
    {
        return 0;
    }
    PlatformText again;
    unsigned int root = 0u;
    unsigned int line = 0u;
    platform_text_begun(&again, REDDO2D_FILE_BYTES, platform_owner_place(args->owner), PLATFORM_TIER_MOVABLE);
    // the text is below REDDO2D_FILE_BYTES, its bound
    const unsigned int answer = EMBED_CALL(
        reddo2d_json_text_exported, Reddo2dJsonTextCfg, .text = bytes, .length = (unsigned int)platform_text_size(text),
        .program = args->program, .text_out = &again, .owner = args->owner, .root_out = &root, .line_out = &line);
    const char *const back = (answer == REDDO2D_READ) ? platform_text_bytes(&again) : EMBED_NULL;
    const int same = (back != EMBED_NULL) && (platform_text_size(&again) == args->length) &&
                     (EMBED_CALL(memor.cmp, MemoriaCfg, .src = back, .other = args->text, .bytes = args->length) == 0);
    if (!same && (blanks != EMBED_NULL) && (back != EMBED_NULL))
    {
        // the text is below REDDO2D_FILE_BYTES, its bound
        const StatementWord made = {back, (unsigned int)platform_text_size(&again)};
        const StatementWord file = {args->text, args->length};
        PlatformText found;
        platform_text_begun(&found, REDDO2D_FILE_BYTES, platform_owner_place(args->owner), PLATFORM_TIER_MOVABLE);
        const int alike = (args->program == REDDO2D_JSON_COCOS)
                              ? map_blanks_found(file, made, &found.line)
                              : json_blanks_found(file, made, JSON_MARKS, &found.line);
        const char *const lines = (alike && mmgr_line_ok(&found.line)) ? platform_text_bytes(&found) : EMBED_NULL;
        if (lines != EMBED_NULL)
        {
            // the text is below REDDO2D_FILE_BYTES, which a size holds
            (void)mmgr_line_put_n(&blanks->line, lines, (embed_word)platform_text_size(&found));
        }
        platform_text_ended(&found);
    }
    platform_text_ended(&again);
    return same;
}

// The text of the tree in the form `form` onto the output of `args`. A text by the records that does not give the file
// again goes with no record, or with the blanks of the file. The ways are in this order: by the records, with no
// record, by the records with the blanks, and with no record and the blanks. The answer is REDDO2D_READ, or a refusal
static unsigned int import_checked_put(const Reddo2dJsonTextCfg *args, const JsonForm *form, const JsonTree *tree)
{
    unsigned int answer = REDDO2D_NO_CELL;
    int same = 0;
    PlatformText blanks[2];
    for (unsigned int at = 0u; at < 2u; at += 1u)
    {
        platform_text_begun(&blanks[at], REDDO2D_FILE_BYTES, platform_owner_place(args->owner), PLATFORM_TIER_MOVABLE);
    }
    for (unsigned int way = 0u; !same && (way < 4u); way += 1u)
    {
        PlatformText text;
        const int plain = (way & 1u) != 0u;
        const int blanked = way >= 2u;
        const char *const lines = blanked ? platform_text_bytes(&blanks[way & 1u]) : EMBED_NULL;
        // the text is below REDDO2D_FILE_BYTES, its bound
        const StatementWord own = {(lines != EMBED_NULL) ? lines : "",
                                   (lines != EMBED_NULL) ? (unsigned int)platform_text_size(&blanks[way & 1u]) : 0u};
        // the last way writes a text in each case
        if (blanked && (own.length == 0u) && !plain)
        {
            continue;
        }
        platform_text_begun(&text, REDDO2D_FILE_BYTES, platform_owner_place(args->owner), PLATFORM_TIER_MOVABLE);
        import_text_put(form, tree, &text, plain, own, args->root_out);
        same = import_trip_is(args, &text, blanked ? EMBED_NULL : &blanks[way & 1u]);
        const char *const bytes = mmgr_line_ok(&text.line) ? platform_text_bytes(&text) : EMBED_NULL;
        if ((same || (way == 3u)) && (bytes != EMBED_NULL))
        {
            // the text is below REDDO2D_FILE_BYTES, which a size holds
            (void)mmgr_line_put_n(&args->text_out->line, bytes, (embed_word)platform_text_size(&text));
            answer = REDDO2D_READ;
        }
        if (same && (plain != 0) && (args->notes_out != EMBED_NULL))
        {
            mmgr_line_put(&args->notes_out->line, "1: ");
            mmgr_line_put(&args->notes_out->line, command_line_message("reddo2d.note.no-record"));
            mmgr_line_ch(&args->notes_out->line, '\n');
        }
        if (same && blanked && (args->notes_out != EMBED_NULL))
        {
            mmgr_line_put(&args->notes_out->line, "1: ");
            mmgr_line_put(&args->notes_out->line, command_line_message("reddo2d.note.blanks-own"));
            mmgr_line_ch(&args->notes_out->line, '\n');
        }
        platform_text_ended(&text);
    }
    platform_text_ended(&blanks[0]);
    platform_text_ended(&blanks[1]);
    if (!same && (args->notes_out != EMBED_NULL))
    {
        mmgr_line_put(&args->notes_out->line, "1: ");
        mmgr_line_put(&args->notes_out->line, command_line_message("reddo2d.note.bytes-differ"));
        mmgr_line_ch(&args->notes_out->line, '\n');
    }
    return answer;
}

// the objects of the tree that have a record and do not fit it, and one for a root with no record
static unsigned int import_misfits(const JsonTree *tree)
{
    unsigned int count = (tree->nodes[0].record == EMBED_NULL) ? 1u : 0u;
    for (unsigned int at = 0u; at < tree->count; at += 1u)
    {
        count += ((tree->nodes[at].record != EMBED_NULL) && (tree->nodes[at].fits == 0u)) ? 1u : 0u;
    }
    return count;
}

// A look at a ruleset for a file. `ruleset` is its place among those of the program, and `variant` is the variant that
// gives each byte of the file. `misfits` counts the objects that do not fit. `same` is 0 where no variant gives those
// bytes
typedef struct
{
    unsigned int ruleset;
    unsigned int variant;
    unsigned int misfits;
    int same;
} JsonLook;

// The line ends of the file of `args` into `form`: those of its lines, and the count of those before and after the
// root. The mark of UTF-8 goes in too
static void import_ends(const Reddo2dJsonTextCfg *args, JsonForm *form)
{
    const unsigned int mark = import_mark(args->text, args->length);
    const char *const text = args->text + mark;
    const unsigned int length = args->length - mark;
    const char *const end = EMBED_CALL(cellul.chr, CatenaFinitaCfg, .src = text, .cap = length, .byte = 0x0a);
    form->mark = (mark != 0u) ? 1u : 0u;
    form->crlf = ((end != EMBED_NULL) && (end != text) && (end[-1] == 0x0d)) ? 1u : 0u;
    // a line end has one byte or two
    const unsigned int step = 1u + form->crlf;
    form->lead =
        (unsigned int)EMBED_CALL(cellul.span, CatenaFinitaCfg, .src = text, .cap = length, .other = "\r\n") / step;
    while ((form->tail < 8u) && (((form->tail + 1u) * step) < length) &&
           (text[length - 1u - (form->tail * step)] == 0x0a))
    {
        form->tail += 1u;
    }
}

// whether the file of `args` has a slash with no backslash before it
static int import_slash_bare(const Reddo2dJsonTextCfg *args)
{
    unsigned int at = 0u;
    int bare = 0;
    while (!bare && (at < args->length))
    {
        // the span lies inside the file, whose length is an unsigned int
        at += (unsigned int)EMBED_CALL(cellul.span_not, CatenaFinitaCfg, .src = args->text + at,
                                       .cap = args->length - at, .other = "\\/");
        bare = (at < args->length) && (args->text[at] == '/');
        // an escape is two bytes
        at += 2u;
    }
    return bare;
}

// The ruleset at the place `ruleset` of the program on the file of `args`. With `write` the text goes out by it in the
// variant of `look`, and else the look goes into `look`. The answer is REDDO2D_READ, or a refusal
static unsigned int import_ruleset(const Reddo2dJsonTextCfg *args, JsonTree *tree, unsigned int ruleset, int write,
                                   JsonLook *look)
{
    Reddo2dRules rules;
    void *cell = EMBED_NULL;
    unsigned int line = 0u;
    unsigned int answer =
        EMBED_CALL(reddo2d_rules.bundled, Reddo2dRulesCfg, .name = json_text_ruleset(args->program, ruleset),
                   .rules = &rules, .owner = args->owner, .cell_out = &cell, .line_out = &line);
    if (answer != REDDO2D_READ)
    {
        return answer;
    }
    JsonForm form = {.rules = &rules, .owner = args->owner};
    import_ends(args, &form);
    json_tree_ruled(tree, &rules);
    const unsigned int named = json_child(tree, 0u, "name");
    const StatementWord none = {"", 0u};
    tree->root_name = (named != REDDO2D_NONE) ? tree->nodes[named].text : none;
    if (write)
    {
        form.variant = look->variant;
        answer = import_checked_put(args, &form, tree);
    }
    for (unsigned int variant = 0u; !write && !look->same && (variant <= REDDO2D_PRINT_SMALL); variant += 1u)
    {
        form.variant = variant;
        look->same = import_form_is(&form, tree, args->text, args->length);
        look->variant = look->same ? variant : 0u;
    }
    // A file of Tiled that another program wrote can have blanks of its own. Its slashes then tell whose strings it has
    if (!write && !look->same && (rules.print[REDDO2D_PRINT_BRACES] != 0.0) && import_slash_bare(args))
    {
        look->variant = BRACE_TWO;
    }
    look->ruleset = ruleset;
    look->misfits = write ? look->misfits : import_misfits(tree);
    g_platform_guard->buf_release(cell, args->owner);
    return answer;
}

// The file of `args`, whose nodes are in `tree`, by the ruleset that gives each byte of it with the fewest objects that
// do not fit. Where none gives the bytes, the one with the fewest takes the file, with a note. The answer is
// REDDO2D_READ, or a refusal
static unsigned int import_by_rules(const Reddo2dJsonTextCfg *args, JsonTree *tree)
{
    JsonLook best = {.misfits = REDDO2D_NONE};
    unsigned int answer = REDDO2D_READ;
    for (unsigned int at = 0u; (answer == REDDO2D_READ) && (json_text_ruleset(args->program, at) != EMBED_NULL) &&
                               !(best.same && (best.misfits == 0u));
         at += 1u)
    {
        JsonLook look = {0};
        answer = import_ruleset(args, tree, at, 0, &look);
        const int better = (look.same && !best.same) || ((look.same == best.same) && (look.misfits < best.misfits));
        best = better ? look : best;
    }
    return (answer == REDDO2D_READ) ? import_ruleset(args, tree, best.ruleset, 1, &best) : answer;
}

unsigned int reddo2d_json_text_imported(const Reddo2dJsonTextCfg *args)
{
    int taken = 0;
    const unsigned int kept = json_kept_import(args, &taken);
    if (taken)
    {
        *args->line_out = 0u;
        return kept;
    }
    JsonTree tree;
    EMBED_CALL(memor.set, MemoriaCfg, .dst = &tree, .val = 0, .bytes = EMBED_SIZEOF(tree));
    unsigned int at = 0u;
    JsonNode *cell = EMBED_NULL;
    const int listed = args->program == REDDO2D_JSON_COCOS;
    unsigned int answer =
        listed ? json_plist_read(args, &tree, &cell) : read_file(args->text, args->length, &tree, &at);
    if (!listed && (answer == REDDO2D_READ))
    {
        // a node has two bytes of the file at least, and thus the bytes of the nodes fit a size
        cell = (JsonNode *)g_platform_guard->temporary_buf_alloc((embed_word)tree.count * EMBED_SIZEOF(JsonNode),
                                                                 args->owner);
        answer = (cell != EMBED_NULL) ? REDDO2D_READ : REDDO2D_NO_CELL;
    }
    if (answer == REDDO2D_READ)
    {
        tree.nodes = cell;
        tree.room = tree.count;
        if (!listed)
        {
            (void)read_file(args->text, args->length, &tree, &at);
        }
        at = 0u;
        answer = import_by_rules(args, &tree);
    }
    if (cell != EMBED_NULL)
    {
        g_platform_guard->buf_release(cell, args->owner);
    }
    const Reddo2dXml text = {.text = args->text, .length = args->length};
    if (!listed || (answer == REDDO2D_READ))
    {
        *args->line_out =
            (answer != REDDO2D_READ) ? EMBED_CALL(reddo2d_xml.line, Reddo2dXmlCfg, .xml_read = &text, .at = at) : 0u;
    }
    return answer;
}
