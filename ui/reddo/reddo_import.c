// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// reddo_import.c: Import Spine Skeleton with its picker, the open of a file, and the Help menu
#include "reddo_parts.h"
#include "skeleton/skeleton_number.h"
#include "text/messages/messages.h"

// The commands of the Help menu of reddo. Keyboard Shortcuts opens Preferences at its shortcuts. Report Issue
// opens the page of a new issue in the browser. Show Release Notes opens the notes of this release in the window of
// tab. About puts the name and the version of reddo into the Console

#define REDDO_COMMAND_KEYS "reddo-keys"
#define REDDO_COMMAND_REPORT "report-issue"
#define REDDO_COMMAND_NOTES "show-release-notes"
#define REDDO_COMMAND_ABOUT "about"

// Preferences on show at its shortcuts. Where it is open already, it stays open and shows them
static void help_keys_shown(const ReddoCfg *args)
{
    WindowPreferences *const preferences = &args->reddo->preferences_view.preferences;
    if (!preferences->displayed)
    {
        reddo_preferences_toggled(args);
    }
    preferences->section = WINDOW_PREFERENCES_SHORTCUTS;
    window_preferences_shown(&(WindowPreferencesSizeCfg){.preferences = preferences});
    args->reddo->owed = 1;
}

// The page of a new issue about the window opened in the browser. The person submits it there. 1, or 0 with the reason
// said
static int help_reported(const ReddoCfg *args)
{
    // an address is larger than a frame of the stack takes, and thus it is a cell that this call gives back
    char *const page = (char *)g_platform_guard->temporary_buf_alloc(REPORT_URL, g_view_owner);
    char reason[ERR_MSG_MAX_LEN];
    VerbaLinea why = mmgr_line_over(reason, EMBED_SIZEOF(reason));
    if (page == EMBED_NULL)
    {
        command_line_message_put(&(MessageCfg){.id = "archive-path.not-enough-memory",
                                               .out = &why,
                                               .names = (const char *const[]){"what"},
                                               .values = (const char *const[]){REDDO_COMMAND_REPORT},
                                               .count = 1u});
        (void)mmgr_line_finish(&why);
        return EMBED_CALL(reddo_refused, ReddoCfg, .reddo = args->reddo, .text = reason) == 0;
    }
    const Report report = {"ui", "", "", "", "", "reddo"};
    VerbaLinea address = {page, REPORT_URL, 0ULL};
    EMBED_CALL(report_root_out.page, ReportRootOutCfg, .report = &report, .root = args->reddo->root, .out = &address);
    (void)mmgr_line_finish(&address);
    const int opened = EMBED_CALL(report_err_msg.open_page, ReportErrMsgCfg, .url = page, .err_msg = &why);
    (void)mmgr_line_finish(&why);
    g_platform_guard->buf_release(page, g_view_owner);
    return opened || (EMBED_CALL(reddo_refused, ReddoCfg, .reddo = args->reddo, .text = reason) == 0);
}

// The notes of this release written from the program into the folder of reddo, and opened in the window of tab. 1, or 0
// with the reason said
static int help_noted(const ReddoCfg *args)
{
    char folder[PATH_MAX_LEN];
    char path[PATH_MAX_LEN];
    VerbaLinea line = mmgr_line_over(path, EMBED_SIZEOF(path));
    if (EMBED_CALL(folder_internal.home_folder, FolderCtx, .folder_out = folder))
    {
        mmgr_line_put(&line, folder);
        mmgr_line_put(&line, "/release_notes.md");
    }
    // the bytes of the notes go as characters
    if ((line.at == 0ULL) || (mmgr_line_finish(&line) == 0ULL) ||
        !EMBED_CALL(path_bytes_internal.file_append, PathBytesCtx, .path = path,
                    .bytes = (const char *)bundled_release_notes(), .size = bundled_release_notes_size(), .fresh = 1))
    {
        return EMBED_CALL(reddo_refused, ReddoCfg, .reddo = args->reddo,
                          .text = command_line_message("help.release-notes-not-written")) == 0;
    }
    return EMBED_CALL(reddo_mount_opened, ReddoCfg, .reddo = args->reddo, .text = path);
}

int reddo_help_run(const ReddoCfg *args)
{
    const char *const name = args->text;
    if (EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = name, .other = REDDO_COMMAND_KEYS, .cap = LABEL_MAX_LEN))
    {
        help_keys_shown(args);
        return 1;
    }
    if (EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = name, .other = REDDO_COMMAND_REPORT, .cap = LABEL_MAX_LEN))
    {
        return help_reported(args);
    }
    if (EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = name, .other = REDDO_COMMAND_NOTES, .cap = LABEL_MAX_LEN))
    {
        return help_noted(args);
    }
    if (!EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = name, .other = REDDO_COMMAND_ABOUT, .cap = LABEL_MAX_LEN))
    {
        return REACH_NONE;
    }
    // the name and the version of reddo
    char about[LABEL_MAX_LEN];
    VerbaLinea line = mmgr_line_over(about, EMBED_SIZEOF(about));
    command_line_message_put(&(MessageCfg){.id = "about.version",
                                           .out = &line,
                                           .names = (const char *const[]){"version"},
                                           .values = (const char *const[]){VERSION},
                                           .count = 1u});
    const embed_word length = mmgr_line_finish(&line);
    EMBED_CALL(reddo_console.put, ReddoConsoleCfg, .text = about, .length = length, .type = REDDO_CONSOLE_LOG);
    EMBED_CALL(reddo_view_panels.footed, ReddoViewPanelsCfg, .at = REDDO_FOOT_CONSOLE);
    return 1;
}

// Import Spine Skeleton, the command `import-spine <json|skel>...` of reddo. Each word is the path of the
// JSON or the binary of a skeleton of Spine, from the top of the tree. The files import in the order of the words
// (reddo_import_file.c). Then reddo starts on the first skeleton that went, as tab starts it (ui/gui/src/window.c).
//
// A person who chooses the command with no path chooses the file in the picker of the system. The picker is a job on a
// worker, and the window answers while it is open.
//
// Here too is the open of a file from the tree, in an reddo of its own or in the window of tab

// A command that imports: its name in the menus, the message of its words, and its call
typedef struct
{
    const char *command;
    const char *usage;
    int (*ran)(const ReddoCfg *args);
} ReddoImports;

static const ReddoImports s_imports[] = {{"import-spine", "reddo.import-spine-usage", reddo_import_files},
                                         {"import-psd", "reddo.import-psd-usage", reddo_import_psds}};
#define REDDO_IMPORTS (EMBED_SIZEOF(s_imports) / EMBED_SIZEOF(s_imports[0]))

// the import with the command `command`, EMBED_NULL for another command
static const ReddoImports *reddo_import_named(const char *command)
{
    const ReddoImports *found = EMBED_NULL;
    for (unsigned int at = 0u; at < REDDO_IMPORTS; at += 1u)
    {
        found =
            EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = command, .other = s_imports[at].command, .cap = LABEL_MAX_LEN)
                ? &s_imports[at]
                : found;
    }
    return found;
}

// The one picker of the program: the command that takes the path, and what the picker picks, PICK_*. Then come the path
// that the person chose, and whether the person chose one. Last come whether the window waits for the picker, and the
// ticket of its job. The window reads the path after that ticket ends
typedef struct
{
    const char *command;
    unsigned int type;
    char path[PATH_MAX_LEN];
    int chosen;
    int open;
    embed_u32 ticket;
} ReddoPick;

static ReddoPick s_pick;

// The command `command` of the File menu of tab run on the path `path`. The request goes to the other windows of the
// tree, as this thread answers the door of reddo. Where no window of tab is open on the tree, tab starts and runs the
// command itself. 1, or 0 with the reason shown
static int reddo_tab_asked(Reddo *reddo, const char *command, const char *path)
{
    char reason[ERR_MSG_MAX_LEN];
    VerbaLinea why = mmgr_line_over(reason, EMBED_SIZEOF(reason));
    ReachAnswer answer = {0, {'\0'}, 0};
    const char *const words[1u] = {path};
    const int asked = EMBED_CALL(reach_menu.request, ReachMenuCfg, .root = reddo->root, .err_msg = &why, .menu = "file",
                                 .command = command, .request = words, .count = 1u, .answer = &answer, .others = 1);
    (void)mmgr_line_finish(&why);
    const int closed = (asked < 0) || answer.other;
    if (((asked == 1) && (answer.done != 0)) || (closed && reddo_tab_started(reddo->root, command, path)))
    {
        return 1;
    }
    // where tab did not start, the reason is that of this program, and no window gave one
    const char *const cause = closed ? "" : (answer.text[0] != '\0') ? answer.text : reason;
    (void)EMBED_CALL(reddo_refused, ReddoCfg, .reddo = reddo,
                     .text = (cause[0] != '\0') ? cause : command_line_message("window-notice.cannot-open-file"));
    return 0;
}

int reddo_file_opened(const ReddoCfg *args)
{
    Reddo *const reddo = reddo_state();
    if (reddo_path_ends(args->text, ".game") || reddo_path_ends(args->text, ".skeleton"))
    {
        return reddo_import_started(reddo->root, args->text) ||
               (EMBED_CALL(reddo_refused, ReddoCfg, .reddo = reddo,
                           .text = command_line_message("window-notice.cannot-open-file")) == 0);
    }
    return reddo_tab_asked(reddo, "open-file", args->text);
}

int reddo_mount_opened(const ReddoCfg *args)
{
    return reddo_tab_asked(args->reddo, "add-file", args->text);
}

// the picker on its worker
static void reddo_import_picked(void *context)
{
    // Explicit cast reads the context as the picker that the job gave
    ReddoPick *const pick = (ReddoPick *)context;
    pick->chosen = EMBED_CALL(path_capacity_internal.file_pick, PathCapacityCtx, .path_out = pick->path,
                              .capacity_bytes = EMBED_SIZEOF(pick->path), .type = pick->type);
}

// the wake of the window after the picker. No wake comes where reddo ends first
static void reddo_import_woken(void *context)
{
    (void)context;
    reddo_export_woken();
}

static EmbedTicketRingSlot s_pick_jobs[1u << REDDO_JOBS_SHIFT];
static JobWorkers s_pick_workers = JOB_WORKERS_INIT(reddo_job_ran, s_pick_jobs, REDDO_JOBS_SHIFT);
static RingJob s_pick_work = {reddo_import_picked, &s_pick};
static RingJob s_pick_wakes = {reddo_import_woken, EMBED_NULL};

int reddo_pick_asked(Reddo *reddo, const char *command, unsigned int type)
{
    if (s_pick.open)
    {
        return EMBED_CALL(reddo_refused, ReddoCfg, .reddo = reddo,
                          .text = command_line_message("window-runs.system-s-picker-open")) == 0;
    }
    if (job_workers_started(&s_pick_workers, 1u) == 0u)
    {
        return EMBED_CALL(reddo_refused, ReddoCfg, .reddo = reddo,
                          .text = command_line_message("dialog.picker-failed")) == 0;
    }
    s_pick.command = command;
    s_pick.type = type;
    s_pick.ticket = job_workers_push(&s_pick_workers, &s_pick_work);
    (void)job_workers_push(&s_pick_workers, &s_pick_wakes);
    s_pick.open = 1;
    return 1;
}

// The import `command` run with the `count` words at `words`, REDDO_IMPORT_WORDS at most. The first is the whole path
// of the file, and it goes on as its path from the top of the tree. A file outside the tree is a refusal. 1, or 0 with
// the reason shown
#define REDDO_IMPORT_WORDS 10u
static int reddo_import_whole(Reddo *reddo, const char *command, const char *const *words, unsigned int count)
{
    char relative[PATH_MAX_LEN] = {0};
    char whole[PATH_MAX_LEN];
    char top[PATH_MAX_LEN];
    char reason[ERR_MSG_MAX_LEN];
    VerbaLinea why = mmgr_line_over(reason, EMBED_SIZEOF(reason));
    // the picker writes the separators of the system, and the compare of the two paths takes each byte as it is
    const int full = EMBED_CALL(query_capacity_path_internal.path_full, QueryCapacityPathCtx, .path = words[0],
                                .full = whole, .capacity = EMBED_SIZEOF(whole));
    const int topped = EMBED_CALL(query_capacity_path_internal.path_full, QueryCapacityPathCtx, .path = reddo->root,
                                  .full = top, .capacity = EMBED_SIZEOF(top));
    EMBED_CALL(path_root_internal.relative, PathRootCtx, .root = topped ? top : reddo->root,
               .path = full ? whole : words[0], .relative_out = relative);
    // a path that does not fit leaves the text empty
    if ((relative[0] == '\0') || !EMBED_CALL(root_internal.inside, JupyterRootCtx, .root = reddo->root,
                                             .relative = relative, .joined = whole, .err_msg = &why))
    {
        (void)mmgr_line_finish(&why);
        return EMBED_CALL(reddo_refused, ReddoCfg, .reddo = reddo, .text = reason) == 0;
    }
    const char *given[REDDO_IMPORT_WORDS] = {relative};
    for (unsigned int at = 1u; (at < count) && (at < REDDO_IMPORT_WORDS); at += 1u)
    {
        given[at] = words[at];
    }
    return EMBED_CALL(reddo_import_run, ReddoCfg, .reddo = reddo, .text = command, .words = given, .count = count) == 1;
}

int reddo_import_chosen(const char *path, const Reddo2dPsdSettings *settings)
{
    char scale[REDDO_SKELETON_FIELD_BYTES];
    char pad[REDDO_SKELETON_FIELD_BYTES];
    EMBED_CALL(reddo_skeleton_number.put, ReddoSkeletonNumberCfg, .number = settings->scale, .places = 1000000.0,
               .text_out = scale);
    // a padding is far inside a float
    EMBED_CALL(reddo_skeleton_number.put, ReddoSkeletonNumberCfg, .number = (float)settings->pad, .places = 1.0,
               .text_out = pad);
    const char *words[REDDO_IMPORT_WORDS] = {path, "--scale", scale, "--pad", pad};
    unsigned int count = 5u;
    const struct
    {
        const char *word;
        int on;
    } options[5] = {{"--no-trim", settings->trim == 0u},
                    {"--hidden", settings->hidden == 0u},
                    {"--delete", settings->clears != 0u},
                    {"--into", settings->into != 0u},
                    {"--replace", settings->replace != 0u}};
    for (unsigned int at = 0u; at < 5u; at += 1u)
    {
        words[count] = options[at].word;
        count += options[at].on ? 1u : 0u;
    }
    return reddo_import_whole(reddo_state(), "import-psd", words, count);
}

void reddo_import_ticked(const ReddoCfg *args)
{
    if (!s_pick.open || !ticket_order_done(&s_pick_workers.jobs, s_pick.ticket))
    {
        return;
    }
    if (reddo_import_named(s_pick.command) == EMBED_NULL)
    {
        // a command of the files takes the whole path as it is (reddo_files.c)
        const char *const paths[1u] = {s_pick.path};
        s_pick.open = 0;
        if (s_pick.chosen)
        {
            (void)EMBED_CALL(reddo_command_run, ReddoCfg, .reddo = args->reddo, .text = s_pick.command, .words = paths,
                             .count = 1u, .asking = 1);
        }
        return;
    }
    const char *const words[1u] = {s_pick.path};
    s_pick.open = 0;
    if (s_pick.chosen)
    {
        (void)reddo_import_whole(args->reddo, s_pick.command, words, 1u);
    }
}

int reddo_import_run(const ReddoCfg *args)
{
    Reddo *const reddo = args->reddo;
    const ReddoImports *const import = reddo_import_named(args->text);
    if (import == EMBED_NULL)
    {
        return REACH_NONE;
    }
    if ((args->count == 0u) && args->asking)
    {
        return reddo_pick_asked(reddo, import->command, PICK_FILE);
    }
    if (args->count == 0u)
    {
        EMBED_CALL(reddo_said, ReddoCfg, .text = command_line_message(import->usage));
        EMBED_CALL(reddo_said, ReddoCfg, .text = "\n");
        return 0;
    }
    return EMBED_CALL(import->ran, ReddoCfg, .reddo = reddo, .words = args->words, .count = args->count);
}
