// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// reddo_project.h: the folders and the files of the project of reddo as rows. The rows are the entries of the top
// folder, folders first and then by name. The entries of an open folder come after it, one step deeper
// (reddo_project.c)
#ifndef REDDO_PROJECT_H
#define REDDO_PROJECT_H
#include "base/system_calls/command_line_base.h"
#include "embed_dispatch_layout.h"

typedef struct ReddoProjectCfg ReddoProjectCfg;

// the most folders that are open at one time
#define REDDO_PROJECT_OPEN 256u

// A row. It holds the path from the top folder, the place of the name in it, and the depth. Then it holds whether the
// row is a folder, and whether the folder is open
typedef struct
{
    char path[PATH_MAX_LEN];
    unsigned int name_at;
    unsigned int depth;
    int dir;
    int open;
} ReddoProjectRow;

// the folder `root` as the top folder of the project, with every other folder closed
void reddo_project_begun(const ReddoProjectCfg *args);
// the count of the rows
unsigned int reddo_project_rows(const ReddoProjectCfg *args);
// the row `at` into `row_out`. 1, or 0 past the rows
int reddo_project_row(const ReddoProjectCfg *args);
// The folder at `path` opens where `open` is 1, and closes where it is 0. 1, or 0 where REDDO_PROJECT_OPEN folders are
// open
int reddo_project_opened(const ReddoProjectCfg *args);
// the next read of a row lists the folders again, as another program can change them
void reddo_project_stale(const ReddoProjectCfg *args);
// each cell of the rows goes back
void reddo_project_ended(const ReddoProjectCfg *args);

struct ReddoProjectCfg
{
    const char *root;
    const char *path;
    unsigned int at;
    int open;
    ReddoProjectRow *row_out;
};

typedef struct
{
    void (*begun)(const ReddoProjectCfg *args);
    unsigned int (*rows)(const ReddoProjectCfg *args);
    int (*row)(const ReddoProjectCfg *args);
    int (*opened)(const ReddoProjectCfg *args);
    void (*stale)(const ReddoProjectCfg *args);
    void (*ended)(const ReddoProjectCfg *args);
} ReddoProjectNs;
EMBED_TABLE_LAYOUT(ReddoProjectNs, begun, rows, row, opened, stale, ended);
EMBED_TABLE_STORAGE ReddoProjectNs reddo_project EMBED_UNUSED = {
    .begun = reddo_project_begun,
    .rows = reddo_project_rows,
    .row = reddo_project_row,
    .opened = reddo_project_opened,
    .stale = reddo_project_stale,
    .ended = reddo_project_ended,
};

#endif
