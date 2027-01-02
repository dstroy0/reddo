// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// reddo_import_file.c: the import of the files of Import Spine Skeleton (reddo.c). Each is a JSON or a binary of
// Spine at its path from the top of the tree. Each import writes the text of a skeleton (spine.h) beside its file, with
// .skeleton in place of the end of its name. The atlases beside the file cut into the folder of the art. They cut
// before the write, as a skeleton with no folder of images gets the name of that folder.
//
// Each file goes through the record `<name>.import` beside the export (import_record.h). Thus a second import writes
// over the files of the last one. A file that a person changed stays, and the new one goes beside it.
//
// A refusal names the file, the line and the reason, and a refusal of a binary names the byte. A skeleton that does not
// read does not stop the cut of its atlas, and a file does not stop the next one. A note of the import goes to the
// standard error and to the Console in the same form, as the import then goes on.
//
// A binary of a version after 4.3 that does not read gives its place to the JSON of its name beside it. Where the file
// has no place or no size for the head, the box of the setup pose gives both.
//
// Import PSD goes the same way (psd_import.h). Its images come from the layers of the file, and it has no atlas
#include "../../includes/reddo/reddo2d/answer.h"
#include "../../includes/reddo/reddo2d/art.h"
#include "../../includes/reddo/reddo2d/import_record.h"
#include "../../includes/reddo/reddo2d/psd_import.h"
#include "../../includes/reddo/reddo2d/psd_layers.h"
#include "../../includes/reddo/reddo2d/spine.h"
#include "console.h"
#include "formats/psd/psd_read.h"
#include "reddo.h"
#include "reddo_project.h"
#include "reddo_started.h"
#include "skeleton/skeleton_editor_tree.h"
#include "skeleton/skeleton_number.h"
#include "skeleton/skeleton_run.h"
#include "text/messages/messages.h"

// The ends of the names of a binary, of a JSON, of a skeleton and of a record, and the bytes of the first two
static const char s_binary_end[] = ".skel";
static const char s_json_end[] = ".json";
static const char s_skeleton_end[] = ".skeleton";
static const char s_record_end[] = ".import";
#define REDDO_SPINE_END_BYTES 5u
_Static_assert(((EMBED_SIZEOF(s_binary_end) - 1u) == REDDO_SPINE_END_BYTES) &&
                   (EMBED_SIZEOF(s_json_end) == EMBED_SIZEOF(s_binary_end)),
               "the ends of a binary and of a JSON of Spine must have as many bytes");
_Static_assert(PATH_MAX_LEN == REDDO2D_ART_PATH, "a path of reddo must fit a path of the art");

// the name of the importer in a record, and the folder of the art of a file whose head names none
static const char s_kind[] = "spine";
static const char s_psd_kind[] = "psd";
static const char s_images[] = "./images/";

// The bytes of a note at most, but its path and its line
#define REDDO_NOTE_BYTES (ERR_MSG_MAX_LEN - PATH_MAX_LEN - 64u)

// the bytes of a PSD file at most, as one with many layers passes REDDO2D_FILE_BYTES
#define REDDO_PSD_BYTES (1ULL << 30u)

// the texts of an import
#define REDDO_IMPORT_TEXTS 4u

// An import of one file. It holds the path of the file from the top of the tree, and its whole path. Then come the
// folder of the file, from the top of the tree with a slash at its end, and as a whole path. Then come the name of the
// file with no end, and the bytes of the file.
//
// The texts are the skeleton, the notes, the images that the skeleton names, and the refusals of the cut (spine.h).
// Each of them goes into a shadow file (shadow.h).
//
// Then come the folder of the art, and the line and the byte of a refusal. Then come whether the version is after 4.3,
// and whether the head has its place and its size. Then comes the record of the import. Then come the settings of
// an Import PSD, EMBED_NULL for a file of Spine. Last is the path of the PSD file from the folder of the skeleton
typedef struct
{
    char source[PATH_MAX_LEN];
    char whole[PATH_MAX_LEN];
    char beside[PATH_MAX_LEN];
    char folder[PATH_MAX_LEN];
    char name[REDDO2D_CHAIN_BYTES];
    char *bytes;
    unsigned long long size;
    Reddo2dShadow text;
    Reddo2dShadow notes;
    Reddo2dShadow parts;
    Reddo2dShadow errors;
    char images[REDDO2D_CHAIN_BYTES];
    unsigned int line;
    unsigned int byte;
    unsigned int late;
    unsigned int boxed;
    Reddo2dImportRecord record;
    const Reddo2dPsdSettings *psd;
    char named[REDDO2D_CHAIN_BYTES];
} ReddoImport;

// the terminated line `line` of `length` bytes put on the standard output and into the Console as a log
static void reddo_import_log_put(const char *line, embed_word length)
{
    EMBED_CALL(reddo_said, ReddoCfg, .text = line);
    EMBED_CALL(reddo_console.put, ReddoConsoleCfg, .text = line, .length = length, .type = REDDO_CONSOLE_LOG);
}

// the message `message` put as a line of its own, as above
static void reddo_import_message_put(const MessageCfg *message)
{
    char shown[ERR_MSG_MAX_LEN];
    VerbaLinea line = mmgr_line_over(shown, EMBED_SIZEOF(shown));
    MessageCfg put = *message;
    put.out = &line;
    command_line_message_put(&put);
    mmgr_line_ch(&line, '\n');
    const embed_word length = mmgr_line_finish(&line);
    reddo_import_log_put(shown, length);
}

// The refusal `answer` of the file `path` at the line `line`, or at the byte `byte`. A line and a byte of 0 are none.
// The answer is 0
static int reddo_import_refused(Reddo *reddo, const char *path, unsigned int line, unsigned int byte,
                                unsigned int answer)
{
    char shown[ERR_MSG_MAX_LEN];
    VerbaLinea out = mmgr_line_over(shown, EMBED_SIZEOF(shown));
    const char *const reason = EMBED_CALL(reddo2d_answer.reason, Reddo2dAnswerCfg, .answer = answer);
    if (answer == REDDO2D_UNWRITTEN)
    {
        command_line_message_put(&(MessageCfg){.id = "command-line-files.cannot-write",
                                               .out = &out,
                                               .names = (const char *const[]){"file"},
                                               .values = (const char *const[]){path},
                                               .count = 1u});
    }
    else if (byte != 0u)
    {
        command_line_message_put(&(MessageCfg){.id = "reddo.import-spine-byte",
                                               .out = &out,
                                               .names = (const char *const[]){"file", "reason"},
                                               .values = (const char *const[]){path, reason},
                                               .count = 2u,
                                               .number_names = (const char *const[]){"byte"},
                                               .numbers = (const unsigned long long[]){byte},
                                               .number_count = 1u});
    }
    else
    {
        // the form of a checker: the path, the line where it is not 0, and the reason
        mmgr_line_put(&out, path);
        if (line != 0u)
        {
            mmgr_line_ch(&out, ':');
            mmgr_line_decimal(&out, line, 1u);
        }
        mmgr_line_put(&out, ": ");
        mmgr_line_put(&out, reason);
    }
    (void)mmgr_line_finish(&out);
    return EMBED_CALL(reddo_refused, ReddoCfg, .reddo = reddo, .text = shown) == 0;
}

// The note `text` of `length` bytes on the file `path` at the line of the `line_length` digits at `line` shown, and put
// into the Console as a log. A line of 0 names no line. A note past REDDO_NOTE_BYTES ends with three dots
static void reddo_import_note_put(const char *path, const char *line, embed_word line_length, const char *text,
                                  embed_word length)
{
    char shown[ERR_MSG_MAX_LEN];
    VerbaLinea out = mmgr_line_over(shown, EMBED_SIZEOF(shown));
    const embed_bool lined = (line_length != 1u) || (line[0] != '0');
    const embed_bool whole = length <= REDDO_NOTE_BYTES;
    mmgr_line_put(&out, path);
    mmgr_line_put(&out, lined ? ":" : "");
    (void)mmgr_line_put_n(&out, line, lined ? line_length : 0u);
    mmgr_line_put(&out, ": ");
    mmgr_line_put(&out, command_line_message("import.note"));
    mmgr_line_put(&out, ": ");
    (void)mmgr_line_put_n(&out, text, whole ? length : REDDO_NOTE_BYTES);
    mmgr_line_put(&out, whole ? "\n" : "...\n");
    const embed_word shown_length = mmgr_line_finish(&out);
    reddo_import_log_put(shown, shown_length);
}

// The line of `size` bytes at `text` that begins at `at`: its length with no line end
static embed_word reddo_import_line_length(const char *text, embed_word size, embed_word at)
{
    const char *const end = EMBED_CALL(cellul.chr, CatenaFinitaCfg, .src = text + at, .cap = size - at, .byte = '\n');
    // the end lies inside the text, at or after the start of the line
    return (end != EMBED_NULL) ? (embed_word)(end - (text + at)) : (size - at);
}

// Each note of the import on the text `notes` shown for the file `path`, and the text emptied. A note is a line
// `<line>: <text>` (spine.h)
static void reddo_import_notes_put(const char *path, Reddo2dShadow *notes)
{
    // the notes come from the pool, and with no room for their copy this one refusal goes out in place of them
    const char *const bytes = reddo2d_shadow_bytes(notes);
    if (bytes == EMBED_NULL)
    {
        const char *const reason = EMBED_CALL(reddo2d_answer.reason, Reddo2dAnswerCfg, .answer = REDDO2D_NO_CELL);
        reddo_import_note_put(path, "0", 1u, reason,
                              EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = reason, .cap = ERR_MSG_MAX_LEN));
        reddo2d_shadow_reset(notes);
        return;
    }
    // the notes are below REDDO2D_FILE_BYTES, which a size holds
    const embed_word size = (embed_word)reddo2d_shadow_size(notes);
    embed_word at = 0u;
    while (at < size)
    {
        const char *const note = bytes + at;
        const embed_word length = reddo_import_line_length(bytes, size, at);
        const embed_word digits =
            EMBED_CALL(cellul.span, CatenaFinitaCfg, .src = note, .cap = length, .other = "0123456789");
        // each note has a colon and a blank after its line
        const embed_word start = ((digits + 2u) < length) ? (digits + 2u) : length;
        reddo_import_note_put(path, note, digits, note + start, length - start);
        at += length + 1u;
    }
    reddo2d_shadow_reset(notes);
}

// Each refusal of the cut shown, a line each. `answer` is the first one, at the file `path` and the line `line`. It
// goes alone where the text of the refusals does not read, or holds none
static void reddo_import_errors_put(Reddo *reddo, ReddoImport *import, const char *path, unsigned int line,
                                    unsigned int answer)
{
    const char *const bytes = reddo2d_shadow_bytes(&import->errors);
    // the refusals are below REDDO2D_FILE_BYTES, which a size holds
    const embed_word size = (bytes != EMBED_NULL) ? (embed_word)reddo2d_shadow_size(&import->errors) : 0u;
    if (size == 0u)
    {
        (void)reddo_import_refused(reddo, (path[0] != '\0') ? path : import->source, line, 0u, answer);
    }
    embed_word at = 0u;
    while (at < size)
    {
        char shown[ERR_MSG_MAX_LEN];
        VerbaLinea out = mmgr_line_over(shown, EMBED_SIZEOF(shown));
        const embed_word length = reddo_import_line_length(bytes, size, at);
        // a path, a line and a reason are far below ERR_MSG_MAX_LEN bytes
        (void)mmgr_line_put_n(&out, bytes + at, length);
        (void)mmgr_line_finish(&out);
        (void)EMBED_CALL(reddo_refused, ReddoCfg, .reddo = reddo, .text = shown);
        at += length + 1u;
    }
}

// The file at the whole path of `import`, a JSON or a binary, imported into its texts. The file goes once into a
// temporary cell at its size, as the bake reads a file (reddo_bake.c). That cell stays, as the record takes its digest.
// The answer is that of the import, or REDDO2D_UNREAD, REDDO2D_TOO_LARGE or REDDO2D_NO_CELL where the file does not
// read. The import then has no bytes
static unsigned int reddo_import_read(ReddoImport *import)
{
    unsigned long long size = 0ULL;
    // a file that does not read has no line and no byte, and a binary before it can have one
    import->line = 0u;
    import->byte = 0u;
    const unsigned long long most = (import->psd != EMBED_NULL) ? REDDO_PSD_BYTES : REDDO2D_FILE_BYTES;
    unsigned int answer = !platform_file_size(import->whole, &size) ? REDDO2D_UNREAD
                          : (size >= most)                          ? REDDO2D_TOO_LARGE
                                                                    : REDDO2D_READ;
    // a file below its bound has a size that an embed_word holds
    import->bytes = (answer == REDDO2D_READ)
                        ? (char *)g_platform_guard->temporary_buf_alloc((embed_word)size + 1u, g_reddo_owner)
                        : EMBED_NULL;
    if (import->bytes == EMBED_NULL)
    {
        return (answer == REDDO2D_READ) ? REDDO2D_NO_CELL : answer;
    }
    if (!platform_file_read(import->whole, import->bytes, size, &import->size))
    {
        g_platform_guard->buf_release(import->bytes, g_reddo_owner);
        import->bytes = EMBED_NULL;
        return REDDO2D_UNREAD;
    }
    if (import->psd != EMBED_NULL)
    {
        // the layers of a PSD go through the record, which begins after this read
        return REDDO2D_READ;
    }
    // the text is below REDDO2D_FILE_BYTES, which an unsigned int holds
    return EMBED_CALL(reddo2d_spine.imported, Reddo2dSpineCfg, .text = import->bytes,
                      .length = (unsigned int)import->size, .name = import->name, .text_out = &import->text,
                      .owner = g_skeleton_owner, .line_out = &import->line, .byte_out = &import->byte,
                      .images_out = import->images, .notes_out = &import->notes, .parts = &import->parts,
                      .late_out = &import->late, .boxed_out = &import->boxed);
}

// The file of `import` imported as reddo_import_read gives it, and its notes shown. A binary of a version after 4.3
// that does not read takes the JSON of its name beside it, where that file is there. A note then names the reason and
// the JSON. The paths of `import` become those of that JSON
static unsigned int reddo_import_found(ReddoImport *import)
{
    unsigned int answer = reddo_import_read(import);
    const embed_word length = EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = import->source, .cap = PATH_MAX_LEN);
    const embed_word whole = EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = import->whole, .cap = PATH_MAX_LEN);
    if ((answer != REDDO2D_READ) && (import->late != 0u) && (length > REDDO_SPINE_END_BYTES) &&
        EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = import->source + length - REDDO_SPINE_END_BYTES,
                   .other = s_binary_end, .cap = EMBED_SIZEOF(s_binary_end)))
    {
        char binary[PATH_MAX_LEN];
        char json[PATH_MAX_LEN];
        unsigned long long size = 0ULL;
        // each path ends in the 5 bytes of a binary, and a JSON has as many in their place
        EMBED_CALL(memor.cpy, MemoriaCfg, .dst = binary, .src = import->source, .bytes = length + 1u);
        EMBED_CALL(memor.cpy, MemoriaCfg, .dst = json, .src = import->whole, .bytes = whole + 1u);
        EMBED_CALL(memor.cpy, MemoriaCfg, .dst = json + whole - REDDO_SPINE_END_BYTES, .src = s_json_end,
                   .bytes = REDDO_SPINE_END_BYTES);
        if (platform_file_size(json, &size))
        {
            EMBED_CALL(memor.cpy, MemoriaCfg, .dst = import->whole, .src = json, .bytes = whole + 1u);
            EMBED_CALL(memor.cpy, MemoriaCfg, .dst = import->source + length - REDDO_SPINE_END_BYTES, .src = s_json_end,
                       .bytes = REDDO_SPINE_END_BYTES);
            char instead[ERR_MSG_MAX_LEN];
            VerbaLinea line = mmgr_line_over(instead, EMBED_SIZEOF(instead));
            const char *const reason = EMBED_CALL(reddo2d_answer.reason, Reddo2dAnswerCfg, .answer = answer);
            command_line_message_put(&(MessageCfg){.id = "reddo.import-instead",
                                                   .out = &line,
                                                   .names = (const char *const[]){"reason", "file"},
                                                   .values = (const char *const[]){reason, import->source},
                                                   .count = 2u});
            reddo_import_note_put(binary, "0", 1u, instead, mmgr_line_finish(&line));
            reddo2d_shadow_cut(&import->notes, 0ULL);
            // the read of a version gave these bytes, and thus they are there
            g_platform_guard->buf_release(import->bytes, g_reddo_owner);
            answer = reddo_import_read(import);
        }
    }
    reddo_import_notes_put(import->source, &import->notes);
    return answer;
}

// The paths of the import of the file `path` from the top of the tree of `reddo`. The end of the name begins at its
// last dot, and a name with no dot has none. 1, or 0 where one of them does not fit
static int reddo_import_paths_laid(const Reddo *reddo, const char *path, ReddoImport *import)
{
    const embed_word length = EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = path, .cap = PATH_MAX_LEN);
    const embed_word start =
        length - EMBED_CALL(cellul.span_not_last, CatenaFinitaCfg, .src = path, .cap = length, .other = "/\\");
    const char *const dot =
        EMBED_CALL(cellul.chr_last, CatenaFinitaCfg, .src = path + start, .cap = length - start, .byte = '.');
    // the dot lies inside the name
    const embed_word end = ((dot != EMBED_NULL) && (dot > (path + start))) ? (embed_word)(dot - path) : length;
    VerbaLinea source = mmgr_line_over(import->source, EMBED_SIZEOF(import->source));
    VerbaLinea beside = mmgr_line_over(import->beside, EMBED_SIZEOF(import->beside));
    VerbaLinea name = mmgr_line_over(import->name, EMBED_SIZEOF(import->name));
    mmgr_line_put(&source, path);
    (void)mmgr_line_put_n(&beside, path, start);
    (void)mmgr_line_put_n(&name, path + start, end - start);
    (void)mmgr_line_finish(&beside);
    if ((mmgr_line_finish(&source) == 0u) || (mmgr_line_finish(&name) == 0u) || !mmgr_line_ok(&beside))
    {
        return 0;
    }
    EMBED_CALL(root_internal.full, JupyterRootCtx, .root = reddo->root, .relative = path, .joined = import->whole);
    const embed_word whole = EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = import->whole, .cap = PATH_MAX_LEN);
    const embed_word named =
        EMBED_CALL(cellul.span_not_last, CatenaFinitaCfg, .src = import->whole, .cap = whole, .other = "/\\");
    // the whole path has the slash of the top of the tree before its name
    const embed_word folder = ((named + 1u) < whole) ? (whole - named - 1u) : 0u;
    EMBED_CALL(memor.cpy, MemoriaCfg, .dst = import->folder, .src = import->whole, .bytes = folder);
    import->folder[folder] = '\0';
    return folder != 0u;
}

// the path `file` of the folder of the import, with `end` after it, from the folder `folder`, into `out` of
// PATH_MAX_LEN bytes. 1, or 0 where it does not fit
static int reddo_import_joined(char *out, const char *folder, const char *parting, const char *file, const char *end)
{
    VerbaLinea line = mmgr_line_over(out, PATH_MAX_LEN);
    mmgr_line_put(&line, folder);
    mmgr_line_put(&line, parting);
    mmgr_line_put(&line, file);
    mmgr_line_put(&line, end);
    return mmgr_line_finish(&line) != 0u;
}

// The atlases beside the file of the import cut, and their notes and refusals shown. A skeleton that does not read,
// where `read` is 0, names no images, and thus the cut takes no list of them. The count of the images that the cut put
// goes into `images`. 1, or 0 with each reason shown
static int reddo_import_cut(Reddo *reddo, ReddoImport *import, int read, unsigned int *images)
{
    char refused[REDDO2D_ART_PATH] = {'\0'};
    unsigned int line = 0u;
    unsigned int written = 0u;
    unsigned int kept = 0u;
    const char *const folder = (read || (import->images[0] != '\0')) ? import->images : s_images;
    const unsigned int answer = EMBED_CALL(reddo2d_spine.cut, Reddo2dSpineCfg, .path = import->whole, .images = folder,
                                           .text_out = read ? &import->text : EMBED_NULL, .notes_out = &import->notes,
                                           .parts = read ? &import->parts : EMBED_NULL, .owner = g_skeleton_owner,
                                           .line_out = &line, .path_out = refused, .errors_out = &import->errors,
                                           .record = &import->record, .written_out = &written, .kept_out = &kept);
    reddo_import_notes_put(import->source, &import->notes);
    if (answer != REDDO2D_READ)
    {
        reddo_import_errors_put(reddo, import, refused, line, answer);
    }
    *images = written + kept;
    if (*images != 0u)
    {
        reddo_import_message_put(&(MessageCfg){.id = "reddo.import-spine-images",
                                               .number_names = (const char *const[]){"written", "kept"},
                                               .numbers = (const unsigned long long[]){written, kept},
                                               .number_count = 2u});
    }
    return answer == REDDO2D_READ;
}

// The refusal `answer` of the PSD file of `import` shown, with its layer `layer` where that is not empty. `read` is the
// PSD_READ_* of the file. The answer is 0
static int reddo_import_psd_refused(Reddo *reddo, const ReddoImport *import, unsigned int answer, unsigned int read,
                                    const char *layer)
{
    const char *const own = (read == PSD_READ_DEPTH) ? "reddo.import-psd-depth" : "reddo.import-psd-colors";
    const int depicts = (read == PSD_READ_DEPTH) || (read == PSD_READ_COLORS);
    if (!depicts && (layer[0] == '\0'))
    {
        return reddo_import_refused(reddo, import->source, 0u, 0u, answer);
    }
    char shown[ERR_MSG_MAX_LEN];
    VerbaLinea out = mmgr_line_over(shown, EMBED_SIZEOF(shown));
    command_line_message_put(&(MessageCfg){
        .id = depicts ? own : "reddo.import-psd-layer",
        .out = &out,
        .names = (const char *const[]){"file", "layer", "reason"},
        .values = (const char *const[]){import->source, layer,
                                        EMBED_CALL(reddo2d_answer.reason, Reddo2dAnswerCfg, .answer = answer)},
        .count = depicts ? 1u : 3u});
    (void)mmgr_line_finish(&out);
    return EMBED_CALL(reddo_refused, ReddoCfg, .reddo = reddo, .text = shown) == 0;
}

// An Import PSD as it runs: the import, the answer with its layer and its PSD_READ_*, and the counts of the images
typedef struct
{
    ReddoImport *import;
    unsigned int answer;
    unsigned int read;
    char layer[REDDO2D_CHAIN_BYTES];
    unsigned int written;
    unsigned int kept;
} ReddoImportLayers;

// The import of `layers`, into the skeleton of `into` where that is not EMBED_NULL. Its lines go onto `out`. 1, or 0
// for a refusal
static int reddo_import_layers_made(ReddoImportLayers *layers, const ReddoSkeletonLinesCfg *into, Reddo2dShadow *out)
{
    ReddoImport *const import = layers->import;
    // Explicit cast reads the bytes of the file with no sign
    Reddo2dPsdImportCfg made = {.bytes = (const unsigned char *)import->bytes,
                                .size = import->size,
                                .name = import->name,
                                .images = import->images,
                                .settings_read = import->psd,
                                .source = import->named,
                                .text_out = out,
                                .record = &import->record,
                                .owner = g_skeleton_owner,
                                .read_out = &layers->read,
                                .layer_out = layers->layer,
                                .written_out = &layers->written,
                                .kept_out = &layers->kept};
    if (into != EMBED_NULL)
    {
        made.skeleton_read = into->skeleton_read;
        made.text = into->text;
        made.length = into->length;
        made.places_out = into->places_out;
    }
    layers->answer = reddo2d_psd_import.made(&made);
    return layers->answer == REDDO2D_READ;
}

// the lines of the import at the context for the open skeleton
static int reddo_import_layers_given(const ReddoSkeletonLinesCfg *args)
{
    Reddo2dShadow lines;
    reddo2d_shadow_begun(&lines, g_skeleton_owner);
    const int made = reddo_import_layers_made((ReddoImportLayers *)args->context, args, &lines);
    const char *const bytes = made ? reddo2d_shadow_bytes(&lines) : EMBED_NULL;
    if (bytes != EMBED_NULL)
    {
        // the lines are below REDDO2D_FILE_BYTES, which a size holds
        (void)mmgr_line_put_n(&args->lines_out->line, bytes, (embed_word)reddo2d_shadow_size(&lines));
    }
    reddo2d_shadow_ended(&lines);
    return bytes != EMBED_NULL;
}

// The layers of the PSD file of `import` put as images, and the skeleton into its text or into the open skeleton. The
// count of the images that it put goes into `images`. 1, or 0 with the reason shown
static int reddo_import_layers(Reddo *reddo, ReddoImport *import, unsigned int *images)
{
    ReddoImportLayers layers = {.import = import, .answer = REDDO2D_UNREAD, .read = PSD_READ_WHOLE};
    const int made = (import->psd->into != 0u)
                         ? EMBED_CALL(reddo_skeleton_files.merged, ReddoSkeletonEditorCfg, .key = reddo->view_key,
                                      .lines = reddo_import_layers_given, .context = &layers)
                         : reddo_import_layers_made(&layers, EMBED_NULL, &import->text);
    // lines that the text does not take are a write that did not go
    layers.answer = (!made && (layers.answer == REDDO2D_READ)) ? REDDO2D_UNWRITTEN : layers.answer;
    *images = layers.written + layers.kept;
    if (*images != 0u)
    {
        reddo_import_message_put(&(MessageCfg){.id = "reddo.import-spine-images",
                                               .number_names = (const char *const[]){"written", "kept"},
                                               .numbers = (const unsigned long long[]){layers.written, layers.kept},
                                               .number_count = 2u});
    }
    return made || reddo_import_psd_refused(reddo, import, layers.answer, layers.read, layers.layer);
}

// the path of the images of `skeleton` put into the text at `context`, of REDDO2D_CHAIN_BYTES bytes
static void reddo_import_images_read(const Reddo2dSkeleton *skeleton, void *context)
{
    EMBED_CALL(cellul.copy, CatenaFinitaCfg, .dst = (char *)context, .src = skeleton->images,
               .cap = REDDO2D_CHAIN_BYTES);
}

// The path of the PSD file of `import` from the folder `folder` of the skeleton, for its statement. 1, or 0 with the
// reason shown
static int reddo_import_source_named(Reddo *reddo, ReddoImport *import, const char *folder)
{
    char whole[PATH_MAX_LEN];
    char from[PATH_MAX_LEN];
    char named[REDDO2D_ART_PATH];
    EMBED_CALL(cellul.copy, CatenaFinitaCfg, .dst = whole, .src = import->whole, .cap = EMBED_SIZEOF(whole));
    EMBED_CALL(cellul.copy, CatenaFinitaCfg, .dst = from, .src = folder, .cap = EMBED_SIZEOF(from));
    reddo_path_slashed(whole);
    reddo_path_slashed(from);
    EMBED_CALL(reddo_path_related, ReddoPathCfg, .path = whole, .folder = from, .name_out = named);
    const embed_word length = EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = named, .cap = EMBED_SIZEOF(named));
    if (length >= EMBED_SIZEOF(import->named))
    {
        return reddo_import_refused(reddo, import->source, 0u, 0u, REDDO2D_TEXT_LONG);
    }
    EMBED_CALL(memor.cpy, MemoriaCfg, .dst = import->named, .src = named, .bytes = length + 1u);
    return 1;
}

// The folder of the images of `import`, and the folder of its record. A new skeleton stands beside its file. The images
// for the open skeleton go into the folder that it names, and the record stands beside that skeleton. Where that folder
// is outside of the folder of the skeleton, the record stands in it. 1, or 0 with the reason shown
static int reddo_import_images_placed(Reddo *reddo, ReddoImport *import)
{
    EMBED_CALL(cellul.copy, CatenaFinitaCfg, .dst = import->images, .src = s_images,
               .cap = EMBED_SIZEOF(import->images));
    if (import->psd->into == 0u)
    {
        return reddo_import_source_named(reddo, import, import->folder);
    }
    if (reddo->game)
    {
        return EMBED_CALL(reddo_refused, ReddoCfg, .reddo = reddo,
                          .text = command_line_message("reddo.import-psd-game")) == 0;
    }
    char named[REDDO2D_CHAIN_BYTES] = {'\0'};
    char folder[PATH_MAX_LEN];
    ReddoSkeletonRunUse use = {.use = reddo_import_images_read, .context = named, .owner = g_skeleton_owner};
    (void)EMBED_CALL(reddo_text.whole, ReddoTextCfg, .key = reddo->view_key, .each = reddo_skeleton_run_used,
                     .context = &use);
    if (!use.read ||
        !EMBED_CALL(path_out_type_internal.path_parent, PathOutTypeCtx, .path = reddo->path, .out = folder))
    {
        return EMBED_CALL(reddo_refused, ReddoCfg, .reddo = reddo,
                          .text = command_line_message("reddo.import-psd-unread")) == 0;
    }
    if (reddo_path_ends(named, ".svg"))
    {
        return EMBED_CALL(reddo_refused, ReddoCfg, .reddo = reddo,
                          .text = command_line_message("reddo.import-psd-svg")) == 0;
    }
    reddo_path_slashed(folder);
    reddo_path_slashed(named);
    if (!reddo_import_source_named(reddo, import, folder))
    {
        return 0;
    }
    if (!EMBED_CALL(reddo_path_recorded, ReddoPathCfg, .path = named, .folder = folder, .name_out = import->folder,
                    .images_out = import->images))
    {
        return reddo_import_refused(reddo, import->source, 0u, 0u, REDDO2D_TEXT_LONG);
    }
    // a record in the folder of the images needs that folder
    return (import->images[0] != '\0') || platform_folders_made(import->folder, 0755u) ||
           reddo_import_refused(reddo, import->source, 0u, 0u, REDDO2D_UNWRITTEN);
}

// The text of the skeleton put through the record, and the files named. The path of the skeleton from the top of the
// tree goes into `opened`, PATH_MAX_LEN bytes. It is empty where the text does not go. 1, or 0 with the reason shown
static int reddo_import_put(Reddo *reddo, ReddoImport *import, char *opened)
{
    char file[PATH_MAX_LEN];
    char relative[PATH_MAX_LEN];
    char put[REDDO2D_ART_PATH];
    char other[PATH_MAX_LEN];
    const int fits = reddo_import_joined(file, "", "", import->name, s_skeleton_end) &&
                     reddo_import_joined(relative, import->beside, "", file, "");
    const char *const bytes = fits ? reddo2d_shadow_bytes(&import->text) : EMBED_NULL;
    const unsigned int kept = import->record.kept;
    const unsigned int answer =
        !fits ? REDDO2D_TEXT_LONG
        : (bytes == EMBED_NULL)
            ? REDDO2D_NO_CELL
            : EMBED_CALL(reddo2d_import_record.put, Reddo2dImportRecordCfg, .record = &import->record, .bytes = bytes,
                         .size = reddo2d_shadow_size(&import->text), .path = file, .owner = g_skeleton_owner,
                         .path_out = put);
    if (answer != REDDO2D_READ)
    {
        return reddo_import_refused(reddo, fits ? relative : import->source, 0u, 0u, answer);
    }
    EMBED_CALL(memor.cpy, MemoriaCfg, .dst = opened, .src = relative, .bytes = EMBED_SIZEOF(relative));
    if (import->record.kept == kept)
    {
        reddo_import_message_put(&(MessageCfg){.id = "reddo.import-spine-written",
                                               .names = (const char *const[]){"file"},
                                               .values = (const char *const[]){relative},
                                               .count = 1u});
        return 1;
    }
    // the put wrote that file, and thus its path from the top of the tree fits but for the `.new` in it
    const int named = reddo_import_joined(other, import->beside, "", put, "");
    reddo_import_message_put(&(MessageCfg){.id = "reddo.import-spine-kept",
                                           .names = (const char *const[]){"file", "other"},
                                           .values = (const char *const[]){relative, named ? other : put},
                                           .count = 2u});
    return 1;
}

// The import of the file of `import`, whose texts are empty, into its folder. The path of a skeleton that went goes
// into `opened`. 1, or 0 with each reason shown
static int reddo_import_done(Reddo *reddo, ReddoImport *import, char *opened)
{
    const int layered = import->psd != EMBED_NULL;
    const unsigned int answer = layered ? reddo_import_read(import) : reddo_import_found(import);
    const int read = answer == REDDO2D_READ;
    int whole = read;
    if (!read)
    {
        (void)reddo_import_refused(reddo, import->source, import->line, import->byte, answer);
    }
    if (import->bytes == EMBED_NULL)
    {
        // a file that is not there names no atlas
        return 0;
    }
    if (layered && !reddo_import_images_placed(reddo, import))
    {
        return 0;
    }
    char record[PATH_MAX_LEN];
    const int fits = reddo_import_joined(record, import->folder, "/", import->name, s_record_end);
    const unsigned int begun = EMBED_CALL(
        reddo2d_import_record.begun, Reddo2dImportRecordCfg, .record = &import->record, .folder = import->folder,
        .name = import->name, .kind = layered ? s_psd_kind : s_kind, .source = import->source, .bytes = import->bytes,
        .size = import->size, .owner = g_skeleton_owner, .text_place = platform_place_g_skeleton_owner);
    unsigned int files = 0u;
    if (begun == REDDO2D_READ)
    {
        // a text that the box refuses still goes out, and the refusal names its line
        unsigned int line = 0u;
        const unsigned int boxed = (read && !layered && (import->boxed == 0u))
                                       ? EMBED_CALL(reddo2d_spine.boxed, Reddo2dSpineCfg, .text_out = &import->text,
                                                    .owner = g_skeleton_owner, .line_out = &line)
                                       : REDDO2D_READ;
        const int cut =
            layered ? reddo_import_layers(reddo, import, &files) : reddo_import_cut(reddo, import, read, &files);
        // an import into the open skeleton has its text there
        const int own = !layered || (import->psd->into == 0u);
        const int put = read && own && (cut || !layered) && reddo_import_put(reddo, import, opened);
        files += put ? 1u : 0u;
        whole = cut && (put || !own) && (boxed == REDDO2D_READ);
        if (boxed != REDDO2D_READ)
        {
            (void)reddo_import_refused(reddo, put ? opened : import->source, put ? line : 0u, 0u, boxed);
        }
    }
    // an import that wrote no file leaves no record
    const unsigned int ended =
        EMBED_CALL(reddo2d_import_record.ended, Reddo2dImportRecordCfg, .record = &import->record,
                   .path = (fits && (files != 0u)) ? record : EMBED_NULL, .owner = g_skeleton_owner);
    const unsigned int recorded = (begun != REDDO2D_READ) ? begun : ended;
    if (recorded != REDDO2D_READ)
    {
        return reddo_import_refused(reddo, fits ? record : import->source, 0u, 0u, recorded);
    }
    return whole;
}

// The file `path` from the top of the tree imported, a PSD with the settings `psd` where they are not EMBED_NULL. The
// path of a skeleton that went goes into `opened`, which stays empty where none does. 1, or 0 with each reason shown
static int reddo_import_file(Reddo *reddo, const char *path, const Reddo2dPsdSettings *psd, char *opened)
{
    opened[0] = '\0';
    ReddoImport import;
    EMBED_CALL(memor.set, MemoriaCfg, .dst = &import, .val = 0u, .bytes = EMBED_SIZEOF(import));
    import.psd = psd;
    if (!reddo_import_paths_laid(reddo, path, &import))
    {
        return reddo_import_refused(reddo, path, 0u, 0u, REDDO2D_TEXT_LONG);
    }
    Reddo2dShadow *const texts[REDDO_IMPORT_TEXTS] = {&import.text, &import.notes, &import.parts, &import.errors};
    for (unsigned int at = 0u; at < REDDO_IMPORT_TEXTS; at += 1u)
    {
        reddo2d_shadow_begun(texts[at], g_skeleton_owner);
    }
    const int whole = reddo_import_done(reddo, &import, opened);
    for (unsigned int at = REDDO_IMPORT_TEXTS; at > 0u; at -= 1u)
    {
        reddo2d_shadow_ended(texts[at - 1u]);
    }
    if (import.bytes != EMBED_NULL)
    {
        g_platform_guard->buf_release(import.bytes, g_reddo_owner);
    }
    return whole;
}

int reddo_import_alone(Reddo *reddo, const char *path, const Reddo2dPsdSettings *psd)
{
    char opened[PATH_MAX_LEN];
    return reddo_import_file(reddo, path, psd, opened);
}

int reddo_import_text(Reddo *reddo, const char *path, PlatformText *text_out)
{
    ReddoImport import;
    EMBED_CALL(memor.set, MemoriaCfg, .dst = &import, .val = 0u, .bytes = EMBED_SIZEOF(import));
    if (!reddo_import_paths_laid(reddo, path, &import))
    {
        return reddo_import_refused(reddo, path, 0u, 0u, REDDO2D_TEXT_LONG);
    }
    Reddo2dShadow *const texts[REDDO_IMPORT_TEXTS] = {&import.text, &import.notes, &import.parts, &import.errors};
    for (unsigned int at = 0u; at < REDDO_IMPORT_TEXTS; at += 1u)
    {
        reddo2d_shadow_begun(texts[at], g_skeleton_owner);
    }
    const unsigned int answer = reddo_import_found(&import);
    const char *const bytes = (answer == REDDO2D_READ) ? reddo2d_shadow_bytes(&import.text) : EMBED_NULL;
    const unsigned int given = ((answer == REDDO2D_READ) && (bytes == EMBED_NULL)) ? REDDO2D_NO_CELL : answer;
    if (bytes != EMBED_NULL)
    {
        // the text is under REDDO2D_FILE_BYTES, which an embed_word holds
        (void)mmgr_line_put_n(&text_out->line, bytes, (embed_word)reddo2d_shadow_size(&import.text));
    }
    for (unsigned int at = REDDO_IMPORT_TEXTS; at > 0u; at -= 1u)
    {
        reddo2d_shadow_ended(texts[at - 1u]);
    }
    if (import.bytes != EMBED_NULL)
    {
        g_platform_guard->buf_release(import.bytes, g_reddo_owner);
    }
    return (given == REDDO2D_READ) || reddo_import_refused(reddo, import.source, import.line, import.byte, given);
}

// The `count` files at `words` imported in their order, and reddo started on the first skeleton that went. 1 where each
// file went, or 0 with each reason shown
static int reddo_import_words(Reddo *reddo, const char *const *words, unsigned int count, const Reddo2dPsdSettings *psd)
{
    char first[PATH_MAX_LEN] = {'\0'};
    char opened[PATH_MAX_LEN];
    int whole = 1;
    for (unsigned int at = 0u; at < count; at += 1u)
    {
        whole = reddo_import_file(reddo, words[at], psd, opened) && whole;
        if (first[0] == '\0')
        {
            EMBED_CALL(memor.cpy, MemoriaCfg, .dst = first, .src = opened,
                       .bytes = EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = opened, .cap = PATH_MAX_LEN) + 1u);
        }
    }
    EMBED_CALL(reddo_project.stale, ReddoProjectCfg, .open = 0);
    return ((first[0] == '\0') || reddo_file_opened(&(ReddoCfg){.text = first})) && whole;
}

int reddo_import_files(const ReddoCfg *args)
{
    return reddo_import_words(args->reddo, args->words, args->count, EMBED_NULL);
}

#define REDDO_IMPORT_ODD 3u
#define REDDO_IMPORT_OPTIONS 7u
unsigned int reddo_import_option(const char *word, const char *value, Reddo2dPsdSettings *settings)
{
    static const char *const s_options[REDDO_IMPORT_OPTIONS] = {"--scale",  "--pad",  "--no-trim", "--hidden",
                                                                "--delete", "--into", "--replace"};
    unsigned int option = 0u;
    while ((option < REDDO_IMPORT_OPTIONS) &&
           !EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = word, .other = s_options[option], .cap = LABEL_MAX_LEN))
    {
        option += 1u;
    }
    if (option >= 2u)
    {
        settings->trim = (option == 2u) ? 0u : settings->trim;
        settings->hidden = (option == 3u) ? 0u : settings->hidden;
        settings->clears = (option == 4u) ? 1u : settings->clears;
        settings->into = (option == 5u) ? 1u : settings->into;
        settings->replace = (option == 6u) ? 1u : settings->replace;
        return (option < REDDO_IMPORT_OPTIONS) ? 1u : 0u;
    }
    char act = '=';
    float number = 0.0f;
    const embed_word length =
        (value != EMBED_NULL) ? EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = value, .cap = LABEL_MAX_LEN) : 0u;
    const float most = (option == 0u) ? REDDO2D_PSD_SCALE_MOST : REDDO2D_PSD_PAD_MOST;
    const float least = (option == 0u) ? REDDO2D_PSD_SCALE_LEAST : 0.0f;
    if ((length == 0u) ||
        !EMBED_CALL(reddo_skeleton_number.read, ReddoSkeletonNumberCfg, .text = value, .length = length,
                    .act_out = &act, .number_out = &number) ||
        (act != '=') || (number < least) || (number > most))
    {
        return REDDO_IMPORT_ODD;
    }
    settings->scale = (option == 0u) ? number : settings->scale;
    // a padding goes from 0 to REDDO2D_PSD_PAD_MOST
    settings->pad = (option == 1u) ? (unsigned int)number : settings->pad;
    return 2u;
}

int reddo_import_psds(const ReddoCfg *args)
{
    Reddo2dPsdSettings settings;
    EMBED_CALL(reddo2d_psd_import.begun, Reddo2dPsdImportCfg, .settings = &settings);
    unsigned int files = 0u;
    while ((files < args->count) && (args->words[files][0] != '-'))
    {
        files += 1u;
    }
    unsigned int at = files;
    unsigned int taken = 1u;
    while ((at < args->count) && (taken != 0u) && (taken != REDDO_IMPORT_ODD))
    {
        const char *const value = ((at + 1u) < args->count) ? args->words[at + 1u] : EMBED_NULL;
        taken = reddo_import_option(args->words[at], value, &settings);
        at += taken;
    }
    if ((files == 0u) || (taken == 0u) || (taken == REDDO_IMPORT_ODD))
    {
        EMBED_CALL(reddo_said, ReddoCfg, .text = command_line_message("reddo.import-psd-usage"));
        EMBED_CALL(reddo_said, ReddoCfg, .text = "\n");
        return 0;
    }
    return reddo_import_words(args->reddo, args->words, files, &settings);
}
