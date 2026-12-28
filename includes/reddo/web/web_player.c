// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// web_player.c: the web player of reddo, a module of WebAssembly. It plays one skeleton in a page.
// The engine is that of the Preview view: the animation state, the physics and the pose bake (state.h, sheet.h).
//
// The script of the page (player.html) calls it in this order:
// 1. player_begun makes the pool.
// 2. player_file takes each file of the page. The path is in the room of player_text, and the script fills the answer.
// 3. player_opened reads the skeleton and its images.
// 4. player_played and player_dressed choose the animation and the skin.
// 5. player_stepped and player_drawn give each frame.
// 6. player_met gives the sounds that the last step met, and the page plays them.
//
// A call from a script has numbers alone, and thus these calls take no struct. An address and a count of bytes fit 32
// bits in the memory of the module
#include "../reddo2d/answer.h"
#include "../reddo2d/sheet.h"
#include "../reddo2d/soundtrack.h"
#include "../reddo2d/state.h"
#include "cellularum_laboro/cellularum_laboro.h"
#include "graphics/raster/raster_smooth.h"
#include "memoria_operor/memoria_operor.h"
#include "platform/platform_pool.h"
#include "web_files.h"

// a call that the script of the page makes, by its own name
#define WEB_EXPORT(name_) __attribute__((export_name(name_)))

// the folder of the skeleton in the table of the files, and the skeleton in it
#define PLAYER_FOLDER "page"
#define PLAYER_SKELETON "page/skeleton"
// the bytes of the pool for the cells that stay, beside the regions of the temporary tier
#define PLAYER_POOL_BYTES (384ULL << 20u)
// the owner of the cells of the player
#define PLAYER_OWNER g_game_owner
// The Smoothing of an image between its pixels, the default of an export. Then come the seconds of a mix from one
// animation to the next, the default of the player of Spine
#define PLAYER_SMOOTHING 8u
#define PLAYER_MIX 0.25
// the poses of an animation that its box takes, and how many times the size of the head the search for the box is
#define PLAYER_BOX_POSES 40u
#define PLAYER_BOX_REACH 4.0f
// the sounds that one step gives the page at most
#define PLAYER_MET 32u

// The player: the sheet, the state with its setup pose and the pose on show, and the physics. Then come the animation
// and the skin, the pinned skins with their count, and the line of a refusal. Then comes the box of the animation, as
// left, top, right and bottom in the world. The sounds of the events follow, and those that the last step met with
// their count. Last is the room for a text to and from the script
typedef struct
{
    Reddo2dSheet sheet;
    Reddo2dState state;
    Reddo2dPose setup;
    Reddo2dPose pose;
    Reddo2dPhysics physics;
    unsigned int opened;
    unsigned int animation;
    unsigned int skin;
    unsigned int pins[REDDO2D_SKINS];
    unsigned int pins_count;
    unsigned int line;
    float box[4];
    Reddo2dSoundBank bank;
    Reddo2dSoundtrackKey met[PLAYER_MET];
    unsigned int met_count;
    char text[WEB_FILE_PATH];
} WebPlayer;
static WebPlayer s_player = {.animation = REDDO2D_NONE, .skin = REDDO2D_NONE};

// each physics constraint at rest from the next pose on
static void player_rested(void)
{
    for (unsigned int at = 0u; at < REDDO2D_CONSTRAINTS; at += 1u)
    {
        Reddo2dPhysicsConstraint *const constraint = &s_player.physics.constraints[at];
        EMBED_CALL(memor.set, MemoriaCfg, .dst = constraint, .val = 0u, .bytes = EMBED_SIZEOF(*constraint));
        constraint->reset = 1u;
    }
}

// the pose of the state put on the pose on show
static void player_posed(void)
{
    EMBED_CALL(reddo2d_state.applied, Reddo2dStateCfg, .state = &s_player.state, .pose_read = &s_player.setup,
               .pose = &s_player.pose, .physics = &s_player.physics);
}

// the setup pose of the skin of the player, with the origin of the world at 0
static void player_setup(void)
{
    EMBED_CALL(reddo2d_pose.setup, Reddo2dPoseCfg, .skeleton_read = &s_player.sheet.skeleton, .pose = &s_player.setup,
               .skin = s_player.skin, .pins_read = s_player.pins, .pins = s_player.pins_count);
}

// the text `text` put in the room of the script, and its bytes as the answer
static unsigned int player_said(const char *text)
{
    EMBED_CALL(cellul.copy, CatenaFinitaCfg, .dst = s_player.text, .src = text, .cap = WEB_FILE_PATH);
    // a text in the room is under WEB_FILE_PATH bytes
    return (unsigned int)EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = s_player.text, .cap = WEB_FILE_PATH);
}

// 1 where the pool is there
WEB_EXPORT("player_begun") int player_begun(void)
{
    return platform_open(PLAYER_POOL_BYTES);
}

// the room of a text, WEB_FILE_PATH bytes with its end
WEB_EXPORT("player_text") char *player_text(void)
{
    return s_player.text;
}

// The file at the path in the room of the text, of `size` bytes. The answer is the place of its bytes, or 0 for a
// refusal
WEB_EXPORT("player_file") unsigned char *player_file(unsigned int size)
{
    return EMBED_CALL(web_files.added, WebFilesCfg, .path = s_player.text, .size = size, .owner = PLAYER_OWNER);
}

// The skeleton and its images read. The answer is 1, or 0 for a refusal, whose reason goes into the room of the text
WEB_EXPORT("player_opened") int player_opened(void)
{
    unsigned int step = REDDO2D_SHEET_SKELETON;
    const WebFile *const file = EMBED_CALL(web_files.found, WebFilesCfg, .path = PLAYER_SKELETON);
    // the length of a file in the memory of the module fits 32 bits
    const unsigned int answer =
        (file == EMBED_NULL) ? REDDO2D_NAME_UNKNOWN
                             : EMBED_CALL(reddo2d_sheet.pose_begun, Reddo2dSheetCfg, .text = (const char *)file->bytes,
                                          .length = (unsigned int)file->size, .folder = PLAYER_FOLDER, .scale = 1u,
                                          .sheet = &s_player.sheet, .owner = PLAYER_OWNER, .line_out = &s_player.line,
                                          .step_out = &step, .missing = REDDO2D_MISSING_SHOWN);
    if (answer != REDDO2D_READ)
    {
        (void)player_said(EMBED_CALL(reddo2d_answer.reason, Reddo2dAnswerCfg, .answer = answer));
        return 0;
    }
    s_player.opened = 1u;
    // a sound that does not read stays silent, and the skeleton plays
    (void)EMBED_CALL(reddo2d_sound_bank.read, Reddo2dSoundBankCfg, .bank = &s_player.bank,
                     .skeleton_read = &s_player.sheet.skeleton, .folder = PLAYER_FOLDER, .owner = PLAYER_OWNER);
    EMBED_CALL(reddo2d_state.cleared, Reddo2dStateCfg, .state = &s_player.state);
    player_setup();
    player_rested();
    player_posed();
    return 1;
}

// the line of the last refusal, 0 for none
WEB_EXPORT("player_line") unsigned int player_line(void)
{
    return s_player.line;
}

// the count of the animations, and the count of the skins
WEB_EXPORT("player_animations") unsigned int player_animations(void)
{
    return s_player.sheet.skeleton.count.animations;
}

WEB_EXPORT("player_skins") unsigned int player_skins(void)
{
    return s_player.sheet.skeleton.count.skins;
}

// The name of the skeleton, of the animation `at` or of the skin `at` put in the room of the text. The answer is its
// bytes, 0 for a place past the table
WEB_EXPORT("player_name") unsigned int player_name(void)
{
    return player_said(s_player.sheet.skeleton.name);
}

WEB_EXPORT("player_animation_name") unsigned int player_animation_name(unsigned int at)
{
    return (at < player_animations()) ? player_said(s_player.sheet.skeleton.animations[at].name) : 0u;
}

WEB_EXPORT("player_skin_name") unsigned int player_skin_name(unsigned int at)
{
    return (at < player_skins()) ? player_said(s_player.sheet.skeleton.skins[at].name) : 0u;
}

// 1 where the export takes the animation `at`, or the skin `at`
WEB_EXPORT("player_animation_exported") unsigned int player_animation_exported(unsigned int at)
{
    return (at < player_animations()) ? s_player.sheet.skeleton.animations[at].exported : 0u;
}

WEB_EXPORT("player_skin_exported") unsigned int player_skin_exported(unsigned int at)
{
    return (at < player_skins()) ? s_player.sheet.skeleton.skins[at].exported : 0u;
}

// The skin `at` pinned under the ones before it, for the next call of player_dressed
WEB_EXPORT("player_pinned") void player_pinned(unsigned int at)
{
    if ((at < player_skins()) && (s_player.pins_count < REDDO2D_SKINS))
    {
        s_player.pins[s_player.pins_count] = at;
        s_player.pins_count += 1u;
    }
}

// The skin `at` put on, or the default skin alone for a place past the table
WEB_EXPORT("player_dressed") void player_dressed(unsigned int at)
{
    s_player.skin = (at < player_skins()) ? at : REDDO2D_NONE;
    if (s_player.opened != 0u)
    {
        player_setup();
        player_posed();
    }
}

// The animation `at` played in a loop. The one before it mixes out where `mixes` is 1. The answer is its seconds
WEB_EXPORT("player_played") double player_played(unsigned int at, unsigned int mixes)
{
    if ((s_player.opened == 0u) || (at >= player_animations()))
    {
        return 0.0;
    }
    s_player.animation = at;
    if (mixes == 0u)
    {
        EMBED_CALL(reddo2d_state.cleared, Reddo2dStateCfg, .state = &s_player.state);
        player_rested();
    }
    (void)EMBED_CALL(reddo2d_state.set, Reddo2dStateCfg, .state = &s_player.state,
                     .skeleton_read = &s_player.sheet.skeleton, .animation = at, .loop = 1u,
                     .mix_duration = (mixes != 0u) ? PLAYER_MIX : 0.0);
    player_posed();
    return s_player.sheet.skeleton.animations[at].duration;
}

// the entry that plays, or EMBED_NULL where no animation plays
static Reddo2dTrackEntry *player_entry(void)
{
    Reddo2dStateTrack *const track = &s_player.state.tracks[0];
    return (track->count != 0u) ? &track->entries[track->count - 1u].play : EMBED_NULL;
}

// The state moved on by `seconds`, and its pose. The sounds of the event keys from the time before the step up to the
// time after it are those that the step met
WEB_EXPORT("player_stepped") void player_stepped(double seconds)
{
    s_player.met_count = 0u;
    if (s_player.opened == 0u)
    {
        return;
    }
    const Reddo2dTrackEntry *entry = player_entry();
    const double from = (entry != EMBED_NULL) ? (entry->start + entry->track_time) : 0.0;
    EMBED_CALL(reddo2d_state.stepped, Reddo2dStateCfg, .state = &s_player.state, .delta = seconds);
    entry = player_entry();
    if (entry != EMBED_NULL)
    {
        s_player.met_count =
            EMBED_CALL(reddo2d_soundtrack.met, Reddo2dSoundtrackCfg, .skeleton_read = &s_player.sheet.skeleton,
                       .bank_read = &s_player.bank, .animation = entry->animation, .from = from,
                       .to = entry->start + entry->track_time, .keys_out = s_player.met, .count = PLAYER_MET);
    }
    player_posed();
}

// The count of the sounds of the skeleton. The frames of the sound `at` come next, and the place of their samples. A
// frame has a sample of 16 bits for the left and one for the right, at player_sound_rate frames a second. A sound that
// does not read has no frame
WEB_EXPORT("player_sounds") unsigned int player_sounds(void)
{
    return s_player.bank.count;
}

WEB_EXPORT("player_sound_rate") unsigned int player_sound_rate(void)
{
    return AUDIO_RATE;
}

WEB_EXPORT("player_sound_frames") unsigned int player_sound_frames(unsigned int at)
{
    return ((at < s_player.bank.count) && (s_player.bank.answer[at] == REDDO2D_READ)) ? s_player.bank.sounds[at].count
                                                                                      : 0u;
}

WEB_EXPORT("player_sound") const embed_i16 *player_sound(unsigned int at)
{
    return (player_sound_frames(at) != 0u) ? s_player.bank.sounds[at].frames : EMBED_NULL;
}

// The count of the sounds that the last step met. The sound `at` of them comes next, then its volume and its balance
WEB_EXPORT("player_met") unsigned int player_met(void)
{
    return s_player.met_count;
}

WEB_EXPORT("player_met_sound") unsigned int player_met_sound(unsigned int at)
{
    return s_player.met[at % PLAYER_MET].sound;
}

WEB_EXPORT("player_met_volume") float player_met_volume(unsigned int at)
{
    return s_player.met[at % PLAYER_MET].volume;
}

WEB_EXPORT("player_met_balance") float player_met_balance(unsigned int at)
{
    return s_player.met[at % PLAYER_MET].balance;
}

// the time of the animation on show, in seconds from its begin
WEB_EXPORT("player_time") double player_time(void)
{
    const Reddo2dTrackEntry *const entry = player_entry();
    const double duration = (entry != EMBED_NULL) ? s_player.sheet.skeleton.animations[entry->animation].duration : 0.0;
    const double ahead = (entry != EMBED_NULL) ? (entry->start + entry->track_time) : 0.0;
    return (duration > 0.0) ? (ahead - (duration * arith_floor(ahead / duration))) : 0.0;
}

// The animation put at the time `seconds` from its begin, with no mix and with its physics at rest
WEB_EXPORT("player_sought") void player_sought(double seconds)
{
    if (s_player.animation == REDDO2D_NONE)
    {
        return;
    }
    s_player.met_count = 0u;
    (void)player_played(s_player.animation, 0u);
    Reddo2dTrackEntry *const entry = player_entry();
    if (entry != EMBED_NULL)
    {
        entry->start = 0.0;
        entry->track_time = seconds;
        entry->last = seconds;
        player_posed();
    }
}

// The box of the animation `at` over PLAYER_BOX_POSES of its poses, from the pixels that each of them covers. The
// search draws each pose small, in a frame that is PLAYER_BOX_REACH times the head of the skeleton. The box of the head
// stays where no pose has a pixel. The play on show does not change
WEB_EXPORT("player_boxed") void player_boxed(unsigned int at)
{
    if (s_player.opened == 0u)
    {
        return;
    }
    const Reddo2dSkeleton *const skeleton = &s_player.sheet.skeleton;
    Reddo2dPoseBake *const bake = &s_player.sheet.pose_bake;
    // the head of a skeleton is far inside the range of a float
    const float left = (float)skeleton->x;
    const float top = (float)skeleton->y;
    const float width = (float)skeleton->width;
    const float height = (float)skeleton->height;
    const float scale = 1.0f / PLAYER_BOX_REACH;
    const Reddo2dBakeView view = {.width = bake->frame.width,
                                  .height = bake->frame.height,
                                  .scale = scale,
                                  .x = (width * 0.5f) - ((left + (width * 0.5f)) * scale),
                                  .y = (height * 0.5f) - ((top + (height * 0.5f)) * scale)};
    const int animated = at < player_animations();
    const double duration = animated ? skeleton->animations[at].duration : 0.0;
    const unsigned int poses = (duration > 0.0) ? PLAYER_BOX_POSES : 1u;
    unsigned int edges[4] = {bake->frame.width, bake->frame.height, 0u, 0u};
    for (unsigned int each = 0u; each < poses; each += 1u)
    {
        EMBED_CALL(memor.cpy, MemoriaCfg, .dst = &s_player.pose, .src = &s_player.setup,
                   .bytes = EMBED_SIZEOF(Reddo2dPose));
        if (animated)
        {
            EMBED_CALL(reddo2d_pose.animated, Reddo2dPoseCfg, .pose = &s_player.pose, .animation = at,
                       .time = (duration * (double)each) / (double)PLAYER_BOX_POSES);
        }
        EMBED_CALL(reddo2d_pose.world, Reddo2dPoseCfg, .pose = &s_player.pose);
        unsigned int line = 0u;
        const unsigned int answer = EMBED_CALL(reddo2d_bake.posed, Reddo2dBakeCfg, .pose_bake = bake,
                                               .view_read = &view, .pose_read = &s_player.pose, .refused_out = &line);
        const unsigned int *const box = bake->box;
        if ((answer == REDDO2D_READ) && (box[2] != 0u) && (box[3] != 0u))
        {
            edges[0] = (box[0] < edges[0]) ? box[0] : edges[0];
            edges[1] = (box[1] < edges[1]) ? box[1] : edges[1];
            edges[2] = ((box[0] + box[2]) > edges[2]) ? (box[0] + box[2]) : edges[2];
            edges[3] = ((box[1] + box[3]) > edges[3]) ? (box[1] + box[3]) : edges[3];
        }
    }
    const int covers = edges[2] > edges[0];
    // a side of a frame is far below 2^24, and a float holds it whole
    s_player.box[0] = covers ? (((float)edges[0] - view.x) * PLAYER_BOX_REACH) : left;
    s_player.box[1] = covers ? (((float)edges[1] - view.y) * PLAYER_BOX_REACH) : top;
    s_player.box[2] = covers ? (((float)edges[2] - view.x) * PLAYER_BOX_REACH) : (left + width);
    s_player.box[3] = covers ? (((float)edges[3] - view.y) * PLAYER_BOX_REACH) : (top + height);
    player_posed();
}

// the number `at` of the box: left, top, right and bottom
WEB_EXPORT("player_box") float player_box(unsigned int at)
{
    return s_player.box[at % 4u];
}

// The pose on show drawn into a frame of `width` by `height` pixels. `scale` is the pixels of a unit, and `left` and
// `top` are the place of the origin of the world in the frame. The answer is the place of the pixels, 0 for a refusal.
// Each pixel is blue, green, red and alpha, with its colors multiplied by its alpha
WEB_EXPORT("player_drawn")
const Color *player_drawn(unsigned int width, unsigned int height, float scale, float left, float top)
{
    const Reddo2dBakeView view = {.width = width, .height = height, .scale = scale, .x = left, .y = top};
    const unsigned int answer =
        (s_player.opened == 0u)
            ? REDDO2D_RANGE
            : EMBED_CALL(reddo2d_sheet.viewed, Reddo2dSheetCfg, .sheet = &s_player.sheet, .pose_read = &s_player.pose,
                         .view_read = &view, .smoothing = RASTER_SMOOTHED(PLAYER_SMOOTHING), .owner = PLAYER_OWNER,
                         .line_out = &s_player.line, .missing = REDDO2D_MISSING_SHOWN);
    if (answer != REDDO2D_READ)
    {
        (void)player_said(EMBED_CALL(reddo2d_answer.reason, Reddo2dAnswerCfg, .answer = answer));
        return EMBED_NULL;
    }
    return s_player.sheet.view_bake.frame.pixels;
}
