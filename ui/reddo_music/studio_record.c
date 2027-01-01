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

// The word that a take has no song, after the answer `answer` of take.h
static int take_refused(unsigned int answer)
{
    if (answer == TAKE_UNREAD)
    {
        reddo_shell_said("music.say.no-shadow", EMBED_NULL, 1);
        return 0;
    }
    return studio_answered((answer == TAKE_NO_CELL) ? PROJECT_NO_CELL : PROJECT_SONG);
}

// The keys of `range` into the file of the track on `channel`. In a song that goes around in `cycle`, each pass comes
// after the one before it, and all of them are one change
static int take_written(Studio *at, const KeyRange *range, const MusicCycle *cycle, embed_u32 channel)
{
    MusicSession *const session = &at->session;
    const embed_u32 own = session->project.track[channel]->channel;
    KeyRange part;
    embed_u32 notes = 0u;
    int joins = 0;
    for (embed_u64 pass = 0ULL; key_range_passed(range, cycle, pass, &part); pass += 1ULL)
    {
        MusicTake take = {0};
        TakeSong sung = {0};
        unsigned int answer = key_log_read(&session->log, &part, &take);
        if (answer == TAKE_READ)
        {
            answer = take_sung(&take, &session->song[channel], SYNTH_RATE, part.end - part.back,
                               (own == TRACK_EACH_CHANNEL) ? 0u : own, &sung);
        }
        take_ended(&take);
        if (answer != TAKE_READ)
        {
            return take_refused(answer);
        }
        const int written = (sung.messages == 0u) || studio_song_changed(at, channel, sung.bytes, sung.length, joins);
        g_platform_guard->buf_release(sung.bytes, g_game_owner);
        if (!written)
        {
            return 0;
        }
        joins = joins || (sung.messages != 0u);
        notes += sung.notes;
    }
    char count[STUDIO_NAME];
    VerbaLinea line = mmgr_line_over(count, EMBED_SIZEOF(count));
    mmgr_line_decimal(&line, notes, 1u);
    (void)mmgr_line_finish(&line);
    reddo_shell_said("music.say.recorded", count, 0);
    return 1;
}

int studio_cycled(Studio *at)
{
    const MusicCycle cycle = {.from = at->locator[STUDIO_LEFT], .to = at->locator[STUDIO_RIGHT]};
    return studio_answered(session_cycled(&at->session, at->cycles ? &cycle : &(MusicCycle){0}));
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
    return take_written(at, &at->session.late, &at->session.late_turns, at->channel);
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
    const int written = empty || take_written(at, take, &at->session.take_turns, at->record_channel);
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
