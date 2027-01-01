// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// studio_record.c: the keys of a MIDI keyboard, of the floating one and of the door as notes of the selected track
// (studio.h). The notes join those that are there, as one change that Undo takes back.
//
// The session ends a take by itself at a stop, at another place and at another track. Thus the studio looks for that
// end
#include "studio.h"

#include "platform/platform_pool.h"

// the bars of the metronome before a record
#define COUNT_BARS 2u

// the keys of `range` into the file of the track on `channel`
static int take_written(Studio *at, const KeyRange *range, embed_u32 channel)
{
    MusicSession *const session = &at->session;
    MusicTake take = {0};
    const embed_u32 own = session->project.track[channel]->channel;
    TakeSong sung;
    unsigned int answer = key_log_read(&session->log, range, &take);
    answer = (answer == TAKE_READ) ? take_sung(&take, &session->song[channel], SYNTH_RATE, range->end,
                                               (own == TRACK_EACH_CHANNEL) ? 0u : own, &sung)
                                   : answer;
    take_ended(&take);
    if (answer == TAKE_UNREAD)
    {
        reddo_shell_said("music.say.no-shadow", EMBED_NULL, 1);
        return 0;
    }
    if (answer != TAKE_READ)
    {
        return studio_answered((answer == TAKE_NO_CELL) ? PROJECT_NO_CELL : PROJECT_SONG);
    }
    const int written = (sung.messages == 0u) || studio_song_changed(at, channel, sung.bytes, sung.length, 0);
    g_platform_guard->buf_release(sung.bytes, g_game_owner);
    if (written)
    {
        char count[STUDIO_NAME];
        VerbaLinea line = mmgr_line_over(count, EMBED_SIZEOF(count));
        mmgr_line_decimal(&line, sung.notes, 1u);
        (void)mmgr_line_finish(&line);
        reddo_shell_said("music.say.recorded", count, 0);
    }
    return written;
}

// whether the selected track has a song that takes keys, or the word that it has none
static int track_takes(const Studio *at)
{
    const unsigned int track = studio_track_of(at, at->channel);
    const int takes = (track != STUDIO_NONE) && (at->track[track].kind == TRACK_INSTRUMENT) &&
                      (at->session.song[at->channel].bytes != EMBED_NULL);
    if (!takes)
    {
        reddo_shell_said("music.say.no-steps", EMBED_NULL, 1);
    }
    return takes;
}

int studio_remembered(Studio *at)
{
    if (!track_takes(at))
    {
        return 0;
    }
    if (!session_remembered(&at->session))
    {
        reddo_shell_said("music.say.no-late", EMBED_NULL, 0);
        return 1;
    }
    return take_written(at, &at->session.late, at->channel);
}

int studio_record_watched(Studio *at)
{
    if (!at->recording || (at->session.records != 0u))
    {
        return 1;
    }
    at->recording = 0;
    reddo_shell()->owed = 1;
    const KeyRange *const take = &at->session.take;
    const int empty = take->to == take->from;
    if (empty)
    {
        reddo_shell_said("music.say.no-take", EMBED_NULL, 0);
    }
    const int written = empty || take_written(at, take, at->record_channel);
    // the keys go away with the take, and while the song goes on they stay
    studio_keys_given(at);
    return written;
}

int studio_recorded(Studio *at)
{
    MusicSession *const session = &at->session;
    if (at->recording)
    {
        (void)session_recorded(session, 0u);
        return studio_record_watched(at);
    }
    if (!track_takes(at))
    {
        return 0;
    }
    if (session->log.open == 0u)
    {
        reddo_shell_said("music.say.no-shadow", EMBED_NULL, 1);
        return 0;
    }
    at->recording = 1;
    at->record_channel = at->channel;
    const int ranged = at->locator[STUDIO_RIGHT] > at->locator[STUDIO_LEFT];
    session_punched(session, (ranged && at->punches[STUDIO_LEFT]) ? at->locator[STUDIO_LEFT] : 0ULL,
                    (ranged && at->punches[STUDIO_RIGHT]) ? at->locator[STUDIO_RIGHT] : 0ULL);
    studio_keys_given(at);
    // a song that goes on already needs no count, as in Cubase
    session_counted(session, (at->counts && (session->rolls == 0u)) ? COUNT_BARS : 0u);
    const embed_u32 rolled = session_rolled(session, 1u);
    at->recording = (rolled == PROJECT_READ) && session_recorded(session, 1u);
    return at->recording || studio_answered((rolled != PROJECT_READ) ? rolled : RENDER_NO_OUTPUT);
}
