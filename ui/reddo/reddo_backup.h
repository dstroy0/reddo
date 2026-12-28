// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// reddo_backup.h: the backups of Spine. A copy of the file goes into the folder of the backups just before each save.
// With Automatic backup, the text goes there after some minutes with changes that no save has. The caller has the
// record of the view (reddo_backup.c)
#ifndef REDDO_BACKUP_H
#define REDDO_BACKUP_H
#include "base/callback_cfg/callback_cfg.h"

typedef struct ReddoBackupCfg ReddoBackupCfg;

// the backups of a view: the serial of its text in the last one, and the time of the next one, 0 for none
typedef struct
{
    unsigned long long serial;
    unsigned long long due_ms;
} ReddoBackup;

// The folder of the backups into `folder_out`, PATH_MAX_LEN bytes. It is `reddo/backups` in the folder of reddo. 1, or
// 0 where the system names no such folder or its path is too long
int reddo_backup_folder(const ReddoBackupCfg *args);
// The file at `path` copied into the folder of the backups, as it is before a save. A file that is not there yet has
// no copy. 1, or 0 where the copy does not write
int reddo_backup_copied(const ReddoBackupCfg *args);
// The text of the view `key` of the file `path` written into the folder of the backups where its time came. `minutes`
// is the setting Automatic backup, 0 for off. 1, or 0 where the write fails, which comes again after that time
int reddo_backup_ticked(const ReddoBackupCfg *args);

struct ReddoBackupCfg
{
    ReddoBackup *backup;
    const char *key;
    const char *path;
    unsigned long long now_ms;
    unsigned int minutes;
    char *folder_out;
};

typedef struct
{
    int (*folder)(const ReddoBackupCfg *args);
    int (*copied)(const ReddoBackupCfg *args);
    int (*ticked)(const ReddoBackupCfg *args);
} ReddoBackupNs;
EMBED_TABLE_LAYOUT(ReddoBackupNs, folder, copied, ticked);
EMBED_TABLE_STORAGE ReddoBackupNs reddo_backup EMBED_UNUSED = {
    .folder = reddo_backup_folder,
    .copied = reddo_backup_copied,
    .ticked = reddo_backup_ticked,
};

#endif
