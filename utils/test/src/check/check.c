// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// check.c: the checks of reddo. Each check prints its line on the output, and their count comes last
#include "check.h"

#include "base/pool/pool.h"
#include "embed_types.h"
#include "text/text.h"

static unsigned long long s_checks;
static unsigned long long s_failed;

// a line written to the output
static void check_line(const VerbaLinea *line)
{
    EMBED_CALL(query_errors_internal.terminal_write, QueryErrorsCtx, .errors = 0, .text = line->out,
               .length = mmgr_line_ok(line) ? line->at : 0ULL);
}

// ORIOR_CELLS_OWNERS set: the pool's report and MMgr's owner table written, each owner's bytes now and its peak
static void check_owners_reported(void)
{
    char requested[8];
    if (!EMBED_CALL(query_name_value_internal.environment_read, QueryNameValueCtx, .name = "ORIOR_CELLS_OWNERS",
                    .value_out = requested, .capacity = EMBED_SIZEOF(requested)))
    {
        return;
    }
    static char s_owners[256ULL * 1024ULL];
    VerbaLinea owners = {s_owners, EMBED_SIZEOF(s_owners), 0ULL};
    mmgr_line_put(&owners, "cells pool ");
    pool_usage_write(&owners);
    mmgr_line_ch(&owners, '\n');
    // Where the persistent tier ends and where the temporary tier's top is now. The gap between them is what a take
    // from either tier can still get
    const SeriesCellularum *const record = platform_pool_series();
    mmgr_line_put(&owners, "cells ends ");
    mmgr_line_decimal(&owners, (unsigned long long)mmgr_series_cellularum_persistent_end(record), 1u);
    mmgr_line_ch(&owners, ' ');
    mmgr_line_decimal(&owners, (unsigned long long)mmgr_series_cellularum_temporary_top(record), 1u);
    mmgr_line_ch(&owners, '\n');
    mmgr_line_put(&owners, "cells owners ");
    pool_owners_write(&owners);
    mmgr_line_ch(&owners, '\n');
    check_line(&owners);
}

// the pool's high-water marks as the last check left them, and the rise, in bytes, that names a check as one that
// raised them
static unsigned long long s_persistent_hw;
static unsigned long long s_temporary_hw;
#define CHECK_RISE_BYTES (4ULL * 1024ULL * 1024ULL)

// The pool's high-water marks written after a check that raised either by CHECK_RISE_BYTES or more. It names the
// check to look at for a run near the pool's ceiling
static void check_rise_reported(void)
{
    unsigned long long pool = 0ULL;
    unsigned long long persistent = 0ULL;
    unsigned long long temporary = 0ULL;
    pool_report(&pool, &persistent, &temporary);
    if ((persistent < s_persistent_hw + CHECK_RISE_BYTES) && (temporary < s_temporary_hw + CHECK_RISE_BYTES))
    {
        return;
    }
    s_persistent_hw = persistent;
    s_temporary_hw = temporary;
    char text[128];
    VerbaLinea line = {text, EMBED_SIZEOF(text), 0ULL};
    mmgr_line_put(&line, "  cells rose to ");
    pool_usage_write(&line);
    mmgr_line_put(&line, " by this check\n");
    check_line(&line);
}

void check_that(int passed, const char *what)
{
    char text[4096];
    VerbaLinea line = {text, EMBED_SIZEOF(text), 0ULL};
    mmgr_line_put(&line, passed ? "  ok   " : "  FAIL ");
    mmgr_line_put(&line, what);
    mmgr_line_ch(&line, '\n');
    check_line(&line);
    check_rise_reported();
    // the table at the first failure, where a pool that filled still is as it filled
    if (!passed && (s_failed == 0ULL))
    {
        check_owners_reported();
    }
    s_checks += 1ULL;
    s_failed += passed ? 0ULL : 1ULL;
}

void check_text(const char *text, unsigned long long size, const char *required, const char *what)
{
    const int matches = (cellul.len(&(CatenaFinitaCfg){.src = required, .cap = POOL_BYTES}) == size) &&
                        (memor.cmp(&(MemoriaCfg){.src = text, .other = required, .bytes = size}) == 0);
    check_that(matches, what);
    if (!matches)
    {
        static char s_received[1u << 16u];
        VerbaLinea line = {s_received, EMBED_SIZEOF(s_received), 0ULL};
        mmgr_line_put(&line, "    came: ");
        mmgr_line_put_n(&line, text, size);
        mmgr_line_put(&line, "\n    wanted: ");
        mmgr_line_put(&line, required);
        mmgr_line_ch(&line, '\n');
        check_line(&line);
    }
}

void check_folder(const char *name, char *full)
{
    if (!EMBED_CALL(query_capacity_path_internal.path_full, QueryCapacityPathCtx, .path = name, .full = full,
                    .capacity = PATH_MAX_LEN))
    {
        memor.cpy(&(MemoriaCfg){
            .dst = full, .src = name, .bytes = cellul.len(&(CatenaFinitaCfg){.src = name, .cap = POOL_BYTES}) + 1u});
    }
    (void)EMBED_CALL(query_path_seconds_internal.remove, QueryPathSecondsCtx, .path = full);
    (void)EMBED_CALL(query_folder_context_internal.folder_init, QueryFolderContextCtx, .folder = full);
}

int check_ended(void)
{
    char text[128];
    VerbaLinea line = {text, EMBED_SIZEOF(text), 0ULL};
    mmgr_line_decimal(&line, s_checks, 1u);
    mmgr_line_put(&line, " checks, ");
    mmgr_line_decimal(&line, s_failed, 1u);
    mmgr_line_put(&line, " failed, cells ");
    pool_usage_write(&line);
    mmgr_line_ch(&line, '\n');
    check_line(&line);
    check_owners_reported();
    return (s_failed > 0ULL) ? 1 : 0;
}
