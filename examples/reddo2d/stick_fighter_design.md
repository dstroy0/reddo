# Stick Fighter, Game Design Document (reddo)

## 1. Game Overview

### 1.1 Concept

Stick Fighter is a fast, deterministic, frame-accurate 2D fight game on reddo's native 2D sprite and software
rasterizer stack. It has minimalist stick-figure fighters, exaggerated limb kinematics, and crunchy impact physics. It
gives the snappy feel of classic early-2000s Flash stick-fighter animations. It has no runtime garbage collection and
no non-deterministic floating-point drift.

### 1.2 Target Platforms

- Desktop (Native): Windows (`Win32`), Linux (`X11` direct protocol), and macOS (`AppKit`) through `reddo`.
- Architectures: `x86-64` and `AArch64`.
- Headless / Replay Verification: `reddo_player` runs the game from the command line. It steps the game frame by
  frame, deterministic, for AI practice and regression tests.

### 1.3 Target Audience

Players who like classic Flash-era stick-figure choreography, native input with zero latency, crisp frame-data
mechanics, and high-skill arcade combat.

## 2. Core Pillars

- Zero-Latency, Deterministic Combat: The game polls input and changes state on fixed integer ticks. It has zero GC
  pauses, and rollback and replay give the same result.
- High-Contrast Vector-to-Sprite Silhouettes: Clean stick-figure silhouettes come from pre-baked glyph and sprite
  atlases and SIMD/SWAR blits. Procedural motion trails accent them.
- Expressive Cancel & Chain Combos: Accessible directional inputs chain smoothly through cancel windows into air
  juggles and finishers.
- Tactile Hit-Stop & Damage-Clipped FX: Frame-accurate hit-freeze, camera offset shake, and local particle bursts
  redraw only the dirty screen regions.

## 3. Gameplay Systems

### 3.1 Player Controls

- Movement:
  - `Left / Right`: Walk
  - `Up`: Jump (the time that the input stays down gives a short hop or a full hop)
  - `Down`: Crouch
  - `Double-Tap Left/Right` or `Dash Macro`: Forward/Back Dash
- Combat & Defense:
  - `Light Attack`: Fast jab / poke
  - `Heavy Attack`: High-damage launcher or knockback blow
  - `Special Attack`: Directional signature move
  - The stick changes each blow. With the stick ahead, a jab is a hook, a heavy is a backfist with a turn and a kick is
    a spin kick. With the stick back, they are an elbow, an overhead with the two fists and an axe kick. With the stick
    down, they are a low punch, the uppercut and a sweep. In the air, they are a flying punch, a flying spin kick and
    the dive kick
  - The kick of two feet comes out of a dash: a spring, a leap and a tuck. Then the two feet go ahead with the body flat
    in the air. The speed of the leap is the push of the blow, and the fighter bounces off
  - Heights: A crouch makes the fighter low. A high blow, such as the hook or the backfist, goes over it. A low punch, a
    sweep, an overhead and an axe kick still meet it
  - Roll: A dodge with the stick ahead or down. No blow meets a fighter that rolls. A punch in the roll comes as a
    rising punch at its end, and a kick comes as a slide
  - `Charge`: A hold of 1.5 seconds makes the charge whole. The release then gives the power of the fighter (4.2). A
    blow ends the charge
  - `Grab`: Close-range throw (beats Guard). A grab also lifts the furniture and the weapons, from the floor or off the
    wall, and the next grab throws them. The arms push a thing for 6 steps with one force. Thus a light thing leaves
    the hands faster than a heavy one
  - Weapons: A bat, a katana and a hammer. A jab or a heavy swings the weapon in the hands. A bar shows its health,
    which each swing that lands wears down. A worn weapon breaks in the hands
  - The depth of the scene: The floor goes 26 pixels into the scene. Player 1 walks in with Z and out with X, and player
    2 has Page Up and Page Down. A pad has the two sticks, pressed: the left goes in and the right goes out. A blow, a
    grab and a push reach only a thing at nearly the same place. Thus a fighter can step past a blow or a ray, or walk
    round the table
  - The power glove: The one power item. It falls into the yard 9 seconds into a round, and the fighter that touches it
    wears it for 15 seconds. The fist goes up and the glove pulls the fighter into the air. The picture then goes out
    from the fist, as that of an old CRT does. White balls fly out and blow up all over the yard. Each blow of a fighter
    that wears the glove is harder
  - The yard: A crate, a table, a chair, a barrel, a vase and two walls. Blows, thrown things, thrown fighters and the
    ray break them. Each new round brings them back
  - `Guard`: Block, up or low
  - `Dodge`: Spot-dodge or roll with a fixed invulnerability (`i-frame`) window

### 3.2 Combat Mechanics

- Box Collision (AABB): Pure integer tests of the hitbox (`attack`) against the hurtbox (`body`). No floating-point
  epsilon drift.
- Frame Data: Exact integer tick counts control each move: `startup`, `active`, `recovery`, `hit_stop` (freeze frames),
  and `cancel_window`.
- Fixed-Point Knockback: Knockback vectors use `16.16` fixed-point math, and the weight of the move scales them:
  - Light attacks: Low impulse, fast recovery.
  - Heavy attacks: High horizontal knockback or vertical launch.
  - Specials: Wall-bounce, ground-bounce, or multi-hit carry.
- Throws of the Body: The hits have the look of the Flash fight films such as Xiao Xiao 3.
  - A jab bends the fighter, which stays on its feet.
  - Each heavier hit makes the body limp and throws it across the stage. It folds about the hit, slams into the wall,
    comes back and crumples on the floor.
  - Each hit stops both fighters at the contact, and a harder hit stops them longer. A jab takes 3 steps, a cross, a
    kick or a dive 7, and each other blow 10. The last hit of a round takes 18. The body shakes, its head and its
    chest bend back into an arc, and then it flies.
  - The fighter that struck keeps its pose for 4 steps more, as the body leaves it.
  - The body turns back as it flies, more after a harder throw, and lands on its back.
  - A body that flies into a wall stays on it for 7 steps with its arms and legs thrown out, and then it drops.
  - A fighter that throws a body into a wall close behind it slides back, and the body has room to fall.
  - The way up starts from the way that the body lies: a sit-up from the back, or a push-up from the front.
  - Each blow has a windup, a fast strike and a slow return. The feet stay planted, and the spine bends.
  - A foot on the floor is flat, or stands on its ball with the heel up. Each knee bends forward.
  - The foot has a bone for its toes. The heel goes up, and the toes stay flat on the floor and bend at the ball of the
    foot.
  - A fighter runs toward the way that it faces, and it walks back. The foot on the floor stays where it stands, and the
    body goes past it. In the intro each fighter runs, and the speed of its animation comes from its speed.
  - The walk swings each leg by its own weight, as the walk of the warriors does.
    `utils/maint/repotools/art/fighter_moves.py` writes the walk, the two runs and the toes into `raze.skeleton`.
  - The hit that ends a round throws the body harder than the same hit before it.
- Combo & Juggle System:
  - Chains of normals (`Light → Light → Heavy → Special`).
  - Jump-cancels on launchers (`Crouch Heavy → Jump → Air Chain`).
  - Gravity scales up with each hit of an air juggle, to prevent infinite loops.

## 4. Characters

### 4.1 Base Fighter: Raze

A balanced all-rounder with rushdown tools. Its design teaches the core space between fighters and cancel timings.

- Light Punch: 6-frame startup jab; chains into itself.
- Heavy Punch: Straight cross with a lunge and strong horizontal knockback.
- Kick: Mid-range horizontal poke; good to punish a whiff.
- Uppercut (`Down + Heavy`): Anti-air that rises, and the primary juggle launcher.
- Air Kick (`Air + Down + Heavy`): Steep downward dive-kick that causes ground-bounce on counter-hit.
- Special (`Forward + Special`): High-speed dash strike that leaves a multi-frame afterimage trail.
- Grab: Collar throw with a step forward and a hard knockdown.

### 4.2 The Six Fighters

The fighters share the moves of Raze, and each has colors, hair, a face and a power of its own. A key changes the
fighter in the stance, and a card shows the name and the story. The two players never have the same fighter.

| Fighter | Hair | Story | Power |
|---|---|---|---|
| Kuro | black spikes | his village burned | a ray from the eyes cuts the floor, and then the cut blows up |
| Sol | blond spikes | his master fell | a sun grows over the hands, and the throw blows it up on the other fighter |
| Blu | blue spikes | a normal childhood | a packed lunch that heals 30 |
| Rot | ginger | do not ask | the floor blows up at the two sides, away from the fighter |
| Rai | long and black | born in a storm | lightning from the hands, and half a charge gives a short one |
| Vert | green spikes | is behind you | a blink to the back of the other fighter, and a backfist |

## 5. Visual & Audio Design

### 5.1 Visual Style & Render Pipeline

- Art Direction: Lean figures with thin edges, a shadow side and quiet colors. Each limb tapers from joint to joint, and
  the head is small and round. The hair and the pose make the silhouette. Each fighter has a suit of one color and a
  scarf of a color far from it. The scarf has two narrow ribbons with forked ends.
- Pixels: The heads, the faces, the hair and the hands are small images in `pixels`, and they move with the bones as the
  limbs do. The face glides over the head toward what the fighter looks at, and the hair goes a little the other way.
  Thus the head seems to turn.
- The hall: An old training hall at dusk, with plaster, dark beams, windows and a floor of boards. The furniture,
  the walls and the weapons have the proportions and the colors of real ones. The upper wall is dark, and thus the
  white texts read well over it.
- Faces: Anime faces that change with each move: a glare, a shout, a smirk, a shock, a pain. A fighter that stands goes
  into a rage with steam from its ears. It then taunts with a troll face, with shades, and with a scream over two low
  fists. The scream then embarrasses it: blue lines of shadow come down over a blank stare, and its lips hang. A guard
  has a poker face.
- Motion: A joint keeps its speed through a key. The hands follow the arms, and the arms follow the chest. The head
  turns against the lean of the body, and thus the eyes stay on the other fighter.
- Charge: An aura of flames grows around the fighter in its own colors, and at the whole charge its hair shines. Kuro
  puts on shades as the floor blows up.
- Words: Each blow gives a burst with its word, such as `POW!`, as a comic does. A wall gives `SPLAT!`, and a guard
  gives `CLANG!`. The burst comes and goes in hard steps, with no fade.
- SIMD/SWAR Blits: Aligned atlas sheets hold the sprite frames and limb segments. Host-width SIMD/SWAR primitives blit
  them.
- Damage-Clipped Dirty Rects: Each frame blits again only the changed regions (fighters, active trails, HUD bars, and
  impact sparks). Thus the idle CPU overhead stays near zero.
- Procedural Effects:
  - Integer-offset camera shake on heavy impacts.
  - Multi-frame alpha-decayed afterimage trails during dashes and specials.
  - Crisp geometric impact sparks on hit/block and optional blood particles with a toggle.

### 5.2 Audio Design

- Low-Latency PCM Mixer: Pre-decoded integer PCM buffers mix directly into the host audio ring buffer.
- Audio Cues: Sharp high-frequency clicks for lights and sub-bass thuds for heavies. Air whooshes follow velocity
  thresholds, and distinct metallic/synthetic chimes mark clashes and specials.

## 6. Game Modes

- Intro: The six fighters chase each other from the street through five rooms to the back yard. Each life is an object of
  its own under `stunt`, and a fall ends one life and starts the next. The object `director` counts the steps, and each
  line of the choreography waits for its step. Thus the same intro plays on each machine.
- Arcade Mode: Classic 8-stage ladder, with AI reaction windows that get faster, and a final boss encounter.
- Versus Mode: Local 1v1 (keyboard split or dual HID controllers), best-of-3 rounds with a count, and instant rematch.
- Practice Mode: Live AABB hitbox/hurtbox overlays, frame-by-frame steps through `reddo_player`, input history tape, dummy
  guard/recovery toggles, and frame-advantage readouts.
- Survival Mode: Single-round gauntlet with no end, with partial health recovery per KO, and enemy aggression that scales
  up.

## 7. Technical Architecture (reddo Integration)

### 7.1 Core Systems

- Memory Model (`MMgr`): All fighter states, hitboxes, particle pools, and replay buffers live inside a single
  pre-allocated, cache-aligned static arena. Zero dynamic heap allocations (`malloc`/`free`) occur during play.
- Split-Brain Execution (`reddo_player` + `reddo`):
  - `reddo_player` owns the deterministic simulation loop, collision solver, state machine, and input ring buffer.
  - `reddo` reads the triple-buffered framebuffer pointer to present frames natively on `Win32`, `X11`, or `AppKit`.
- Deterministic Physics: `16.16` fixed-point position, velocity, and gravity integrators guarantee bit-identical
  outcomes across `x86-64` and `AArch64` for replay verification.

### 7.2 Core Data Structures (C11)

```c
typedef struct {
    int32_t x, y;          /* 16.16 fixed-point world coordinates */
    int32_t vx, vy;        /* 16.16 fixed-point velocity */
    int32_t health;
    uint16_t state;        /* Bitmask: IDLE, WALK, JUMP, ATTACK, HITSTUN, BLOCK */
    uint16_t state_frame;  /* Current tick within active state */
    uint16_t hitstop_rem;  /* Remaining freeze ticks */
    int8_t   facing;       /* +1 right, -1 left */
    uint8_t  current_move;
} Actor;

typedef struct {
    int16_t x_off, y_off;  /* Offset relative to Actor anchor */
    int16_t w, h;
} AABB;

typedef struct {
    uint8_t startup;
    uint8_t active;
    uint8_t recovery;
    uint8_t hitstop;
    uint8_t cancel_start;
    uint8_t cancel_end;
    int16_t damage;
    int32_t kb_x, kb_y;    /* 16.16 fixed-point knockback impulse */
    AABB    hitbox;
} Move;
```

### 7.3 Deterministic Collision & Hit-Stop Loop

```c
if (aabb_overlaps(attacker_world_box, defender_hurtbox)) {
    defender->health -= move->damage;
    defender->vx = move->kb_x * attacker->facing;
    defender->vy = move->kb_y;
    attacker->hitstop_rem = move->hitstop;
    defender->hitstop_rem = move->hitstop;
    dirty_rect_mark_union(attacker_bounds, defender_bounds);
}
```

## 8. Development Roadmap

- Phase 1, Deterministic Core & Prototype: Fixed-point `Actor` kinematics, `MMgr` arena setup, `Raze` basic normals,
  AABB hitboxes, and the damage-clipped render of `reddo`.
- Phase 2, Combat Depth & Lab Tools: Cancel windows, juggle gravity scales, special moves, hit-stop, and Practice Mode
  hitbox/frame-step overlays through `reddo_player`.
- Phase 3, Roster & Modes: More stick fighters with distinct archetypes (zoner, grappler, rushdown), Arcade ladder,
  Survival mode, and deterministic state-machine AI.
- Phase 4, Audio, Replay & Polish: Lock-free PCM audio mixer, compact binary input-replay records (`BLAKE3`
  verified), and cross-platform SIMD/SWAR blit tune-up.

## 9. Risks & Mitigations

- Risk: Input latency across different OS window backends (`Win32`, `X11`, `AppKit`).
  - Mitigation: Poll raw HID/keyboard events directly inside the `reddo_player` tick boundary, before the simulation step.
    Thus the input samples do not depend on the OS compositor vsync.
- Risk: Fast stick limbs are hard to follow by eye during multi-hit combos.
  - Mitigation: Render high-contrast smear frames and motion trails that scale with velocity on active attack ticks.
    Pair them with crisp hit-stop pauses on contact.
- Risk: Infinite corner juggles.
  - Mitigation: Apply cumulative integer gravity scales and knockback decay on each consecutive air hit.

## 10. Summary

Stick Fighter pairs classic Flash-era stick-figure choreography with reddo's deterministic, zero-GC C11 engine. The
visuals stay minimalist, the physics stays fixed-point, and the render stays strictly damage-clipped. Thus the game
delivers instant tactile feedback, rock-solid frame data, and the same performance on each platform.
