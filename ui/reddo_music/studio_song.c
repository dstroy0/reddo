// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// studio_song.c: the changes of the MIDI files of a project (studio.h). A change is a new version of the whole file.
// The history has the version before each change, and thus Undo gives it to the session and keeps the one that goes.
//
// The file on the disk changes at a save alone
#include "studio.h"

#include "cellularum_laboro/cellularum_laboro.h"
#include "memoria_operor/memoria_operor.h"
#include "platform/platform.h"
#include "platform/platform_pool.h"

static void version_ended(StudioPast *past)
{
    if (past->bytes != EMBED_NULL)
    {
        g_platform_guard->buf_release(past->bytes, g_game_owner);
    }
    *past = (StudioPast){0};
}

void studio_history_ended(Studio *at)
{
    for (unsigned int each = 0u; each < at->history.count; each += 1u)
    {
        version_ended(&at->history.past[each]);
    }
    at->history.count = 0u;
    at->history.done = 0u;
    at->warned = 0;
}

// the file that `channel` plays now, as a version in a cell of its own. `bytes` is EMBED_NULL where the pool has no
// room
static StudioPast version_now(const Studio *at, embed_u32 channel)
{
    const MidiSong *const song = &at->session.song[channel];
    void *const bytes = g_platform_guard->persistent_buf_alloc((embed_word)song->length + 1u, g_game_owner);
    if (bytes != EMBED_NULL)
    {
        EMBED_CALL(memor.cpy, MemoriaCfg, .dst = bytes, .src = song->bytes, .bytes = song->length);
    }
    return (StudioPast){.channel = channel, .length = song->length, .bytes = bytes};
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
    StudioPast past = {0};
    if (!joins)
    {
        past = version_now(at, channel);
        if (past.bytes == EMBED_NULL)
        {
            return studio_answered(PROJECT_NO_CELL);
        }
    }
    if (!version_given(at, channel, bytes, length))
    {
        version_ended(&past);
        return 0;
    }
    if (joins)
    {
        return 1;
    }
    while (history->count > history->done)
    {
        history->count -= 1u;
        version_ended(&history->past[history->count]);
    }
    if (history->count == STUDIO_PASTS)
    {
        version_ended(&history->past[0]);
        history->count -= 1u;
        EMBED_CALL(memor.move_down, MemoriaCfg, .dst = &history->past[0], .src = &history->past[1],
                   .bytes = (embed_word)history->count * EMBED_SIZEOF(StudioPast));
    }
    history->past[history->count] = past;
    history->count += 1u;
    history->done = history->count;
    return 1;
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
    StudioPast now = version_now(at, past->channel);
    if (now.bytes == EMBED_NULL)
    {
        return studio_answered(PROJECT_NO_CELL);
    }
    if (!version_given(at, past->channel, past->bytes, past->length))
    {
        version_ended(&now);
        return 0;
    }
    at->channel = past->channel;
    studio_keys_given(at);
    version_ended(past);
    *past = now;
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
