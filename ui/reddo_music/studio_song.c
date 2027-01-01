// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// studio_song.c: the changes of the MIDI files of a project (studio.h). A change is a new version of the whole file.
// A shadow has the versions before and after each change, and Undo and Redo give them to the session.
//
// The file on the disk changes at a save alone
#include "studio.h"

#include "cellularum_laboro/cellularum_laboro.h"
#include "memoria_operor/memoria_operor.h"
#include "platform/platform.h"
#include "platform/platform_pool.h"

// the folder of the shadows, and their numbers
#define SHADOWS "music"
#define SHADOW_KEYS 0ULL
#define SHADOW_SONGS 1ULL
#define SHADOW_SESSION 2ULL

void studio_shadows_begun(Studio *at)
{
    char path[PATH_MAX_LEN];
    EMBED_CALL(file_paging_shadows_swept, FilePagingNameCfg, .name = SHADOWS);
    if (EMBED_CALL(file_paging_shadow_named, FilePagingNameCfg, .name = SHADOWS, .number = SHADOW_KEYS, .path = path))
    {
        (void)key_log_begun(&at->session.log, path);
    }
    if (EMBED_CALL(file_paging_shadow_named, FilePagingNameCfg, .name = SHADOWS, .number = SHADOW_SONGS, .path = path))
    {
        (void)EMBED_CALL(file_paging_open, FilePagingOpenCfg, .paged = &at->history.shadow, .path = "", .shadow = path,
                         .owner = g_game_owner);
    }
    if (EMBED_CALL(file_paging_shadow_named, FilePagingNameCfg, .name = SHADOWS, .number = SHADOW_SESSION,
                   .path = path))
    {
        studio_session_begun(path);
    }
}

void studio_history_ended(Studio *at)
{
    // the close removes the file, and the next put makes it again
    if (at->history.shadow.owner != EMBED_NULL)
    {
        EMBED_CALL(file_paging_close, FilePagingCfg, .paged = &at->history.shadow);
    }
    at->history.count = 0u;
    at->history.done = 0u;
    at->warned = 0;
}

// the file that `channel` plays now into the shadow, as `version`, where it is not there yet
static int version_kept(Studio *at, embed_u32 channel, StudioVersion *version)
{
    const MidiSong *const song = &at->session.song[channel];
    if (version->known)
    {
        return 1;
    }
    version->length = song->length;
    version->known =
        EMBED_CALL(file_paging_shadow_put, FilePagingShadowCfg, .paged = &at->history.shadow,
                   .text = (const char *)song->bytes, .size = song->length, .at_out = &version->at) == FILE_PAGE_DONE;
    if (!version->known)
    {
        reddo_shell_said("music.say.no-shadow", EMBED_NULL, 1);
    }
    return version->known;
}

// The version in `bytes` for the file of `channel`, in the session and in the view. An output that does not open is a
// refusal of the play alone, and the song is there then
static int version_given(Studio *at, embed_u32 channel, const void *bytes, embed_u32 length)
{
    const void *const old = at->session.song[channel].bytes;
    const embed_u32 answer = session_song_given(&at->session, channel, bytes, length);
    (void)studio_answered(answer);
    if (at->session.song[channel].bytes == old)
    {
        return 0;
    }
    at->steps.known = 0;
    at->warned = 0;
    return studio_notes_read(at, channel) || studio_answered(PROJECT_NO_CELL);
}

int studio_song_changed(Studio *at, embed_u32 channel, const void *bytes, embed_u32 length, int joins)
{
    StudioHistory *const history = &at->history;
    StudioPast past = {.channel = channel};
    if ((!joins && !version_kept(at, channel, &past.before)) || !version_given(at, channel, bytes, length))
    {
        return 0;
    }
    if (joins)
    {
        // the change that it joins has another end now
        if (history->done != 0u)
        {
            history->past[history->done - 1u].after.known = 0;
        }
        return 1;
    }
    history->count = history->done;
    if (history->count == STUDIO_PASTS)
    {
        history->count -= 1u;
        EMBED_CALL(memor.move_down, MemoriaCfg, .dst = &history->past[0], .src = &history->past[1],
                   .bytes = (embed_word)history->count * EMBED_SIZEOF(StudioPast));
    }
    history->past[history->count] = past;
    history->count += 1u;
    history->done = history->count;
    return 1;
}

// `version` out of the shadow into the song of `channel`
static int version_back(Studio *at, embed_u32 channel, const StudioVersion *version)
{
    char *const bytes = g_platform_guard->temporary_buf_alloc((embed_word)version->length + 1u, g_game_owner);
    if (bytes == EMBED_NULL)
    {
        return studio_answered(PROJECT_NO_CELL);
    }
    const int read = EMBED_CALL(file_paging_shadow_read, FilePagingShadowCfg, .paged = &at->history.shadow,
                                .bytes = bytes, .size = version->length, .at = version->at) == FILE_PAGE_DONE;
    if (!read)
    {
        reddo_shell_said("music.say.no-shadow", EMBED_NULL, 1);
    }
    const int given = read && version_given(at, channel, bytes, version->length);
    g_platform_guard->buf_release(bytes, g_game_owner);
    return given;
}

int studio_song_stepped(Studio *at, int back)
{
    StudioHistory *const history = &at->history;
    if (back ? (history->done == 0u) : (history->done == history->count))
    {
        reddo_shell_said(back ? "music.say.no-undo" : "music.say.no-redo", EMBED_NULL, 1);
        return 0;
    }
    StudioPast *const past = &history->past[back ? (history->done - 1u) : history->done];
    if (!version_kept(at, past->channel, back ? &past->after : &past->before) ||
        !version_back(at, past->channel, back ? &past->before : &past->after))
    {
        return 0;
    }
    at->channel = past->channel;
    studio_keys_given(at);
    history->done = back ? (history->done - 1u) : (history->done + 1u);
    return 1;
}

int studio_unsaved(const Studio *at)
{
    unsigned int track = 0u;
    while ((track < at->tracks) && (at->track[track].edited == 0))
    {
        track += 1u;
    }
    return track < at->tracks;
}

int studio_songs_saved(Studio *at)
{
    for (unsigned int each = 0u; each < at->tracks; each += 1u)
    {
        if (at->track[each].edited == 0)
        {
            continue;
        }
        const embed_u32 channel = at->track[each].channel;
        const MidiSong *const song = &at->session.song[channel];
        const char *const path = at->session.project.track[channel]->path;
        if (!platform_file_written(path, song->bytes, song->length))
        {
            reddo_shell_said("music.say.not-saved", path, 1);
            return 0;
        }
        studio_notes_marked(at, channel, 0);
    }
    reddo_shell_said("music.say.saved", at->path, 0);
    return 1;
}
