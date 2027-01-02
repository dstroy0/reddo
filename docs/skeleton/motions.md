# Motions that go on top of each other

![A person who runs, waves, tumbles and burns, with the motions of a stick figure](../images/skeleton_motions.png)

[`examples/art/motions`](https://github.com/dstroy0/reddo/tree/main/examples/art/motions) has a library of motions. Each motion moves only
what it is about: the body, the way through the room, the arms, the face or the color. Thus many of them play at one time, and each
character with the same bones can take them.

| File | What it has |
|---|---|
| `stick.skeleton` | the stick figure, and each motion on its own |
| `stick_mixes.skeleton` | the same, with animations that play many motions at one time |
| `person.skeleton` | a person with clothes on the same bones, with the motions of the stick figure |
| `person_mixes.skeleton` | the same with the mixes, and with an aura of fire |
| `person_sides.skeleton` | the person from eight sides |
| `warrior_body.skeleton`, `void_knight_body.skeleton` | the joints of the ten warriors and the pose of each one on its sheet, for `reddo rig` |
| `duelist.skeleton` | one picture, with the motions of the way through the room |
| `gifs/raze` | the fighter of the demo with these motions. It has other names, half the size and another setup pose |

## The motions

| Group | Motions | What they move |
|---|---|---|
| the body | `stand`, `walk`, `run`, `sneak`, `crouch`, `sit`, `get_up`, `jump`, `tumble`, `tuck`, `stagger` | the legs, the trunk, the arms and the head |
| the way | `hop`, `pushed`, `thrown`, `rolled`, `dashed`, `walked`, `ran`, `sneaked`, `floats`, `circles` | `root` and `root.spin` alone |
| the arms | `wave`, `point`, `hands_up`, `flail`, `flex`, `clap`, `hold_head`, `hold_chest`, `on_hips` | the arms alone. `wave` and `point` move the right arm |
| what adds | `breathe`, `sway`, `nod`, `shake` | a small change of the pose under them |
| the face | `face_happy`, `face_angry`, `face_scared`, `face_dizzy`, `face_pain`, `face_asleep`, `face_glad`, `face_sad` | the eyes and the mouth |
| the color | `color_fire`, `color_ice`, `color_storm`, `color_poison`, `color_blood`, `color_void`, `color_light`, `color_stone` | the tint of the body |

A motion of the body stays in its place. Its way is a motion of its own:

| Body | Way | Pixels in one turn |
|---|---|---|
| `walk` | `walked` | 66 in 0.9 s |
| `run` | `ran` | 111.11 in 0.56 s |
| `sneak` | `sneaked` | 45.45 in 1.6 s |
| `jump` | `hop` | 46 up in 0.9 s |
| `tumble` | `thrown` | 100 back in 0.56 s, with one turn |
| `tuck` | `rolled` | 110 in 0.7 s, with one turn on the ground |
| `stagger` | `pushed` | 46 back in 0.26 s |

A game that moves the character itself leaves the way out. At the speed of the table, a foot that stands does not slide.

## Play many at one time

**In the Preview.** Put one motion on each track: a motion of the body on track 0, and the others over it. Turn Additive on for a motion
that adds. [The Preview](preview.md) has 15 tracks. A runtime of Spine plays the export in the same way, with `setAnimation` on each track.
The export is `reddo export stick.skeleton <folder> json+pack`, as the shapes of the limbs become images in it.

**In one animation.** `reddo mix` puts an animation into the skeleton that plays the others at one time:

```sh
reddo mix stick.skeleton run_and_wave run wave face_happy --seconds 14
reddo mix stick.skeleton walk_in_fear walk hold_head +shake face_scared
```

Each motion goes over those before it. Thus the body comes first, and what adds comes last, with a `+` before its name. The mix is one
animation for a game, for an export and for the editor. Each motion in it is a
[slider constraint](constraints.md#slider-constraints). Thus a change of `run` changes each mix with it. A skeleton has 64 constraints at
most, and two mixes share a slider where their order lets them.

**One after the other.** `--then` begins the next step of a mix. This one throws the character, he sits, he gets up and he walks back:

```sh
reddo mix stick.skeleton knocked_down tumble thrown +shake face_pain --then sit face_dizzy --seconds 0.7 \
    --then get_up --then walk*2 walked face_angry --blend 0.08
```

| Word | What it does |
|---|---|
| `walk*2` | the motion repeats, and its step is that long |
| `--seconds <n>` | the length of the step that it stands in |
| `--then` | the next step |
| `--blend <n>` | the seconds over which each step takes the place of the one before it |

A motion that ends in another place, as `thrown` and `walked` do, keeps its place for the rest of the mix. The next one goes on from there. Thus
`walk*3 walked` goes three times as far as `walk walked`. A mix can be a part of another mix, and `reddo mix hero.skeleton fight knocked_down*2`
plays it two times.

A mix repeats with no jump where each motion in it goes round a whole number of times. `reddo measure` says the gap of each animation,
and how far a foot slides:

```sh
reddo measure stick_mixes.skeleton run_and_wave
```

## Give the motions to another character

```sh
reddo import stick.skeleton --merge my_character.skeleton
```

`--animation <name>` picks one motion, and a command can have many of them.

**By name.** A character with the names of the bones of `stick.skeleton` takes each motion as it is, the faces and the colors too.

**By what the bones do.** A character with other names takes the motions too, where its limbs have [IK constraints](constraints.md) of two
bones. A mix of 0 is enough, as the constraint then moves nothing. Each bone has an identity from what it can do:

| A bone can | Which ones |
|---|---|
| move what hangs on it | the root, the body that the lowest limbs hang on, and the first bone in the head |
| turn what hangs on it | the first bone from the body up to the upper limbs, and the head |
| reach for a place | the two bones of each IK constraint |

The identity also has the level of the bone on the body, and the place of a limb among those of its level. The name, the length and
the angle do not count. Thus two characters with one plan of the body have the same identities.

A limb does not take the turns of the other limb. It takes the place of the hand or the foot, by the length of the two limbs, and the side
of the bend. Two bones have one pose for that place and that side. Thus a character with shorter legs or with another setup pose does the same
motion, and its feet stand still on the ground. A foot that `stick.skeleton` does not have stays flat.

- The name of a slot means nothing here, and the faces and the colors stay out. The command says how many keys have no such bone.
- A bone between the trunk and an arm, as a bar for the shoulders, changes no identity. Each arm of the bar is the arm that it was.
- A body with a width needs bars. The warriors have one for the shoulders and one for the hips, each with `bar true`, and the limbs are at their ends. An
  arm then swings from its shoulder and not from the neck, and `reddo turn` reads how wide the body is from the bar.
- The head turns on its neck by a bar on its bone: `head.turn.rotate`. Over 0 he looks over his right shoulder. `reddo turn` gives the head the drawing of the
  side that the viewer sees, and the body keeps its own. `look` is such a motion, and it goes over a walk or a stand in a mix.
- An arm can reach out of the plane of its animation. A bar on each of its two bones does that: `arm_left.out.rotate` and `arm_left.fore.out.rotate`. At 0 the
  bone is in the plane, and at 90 it points at the viewer. `reddo turn` then gives the arm its depth in each view. It gives the draw order too, and the back of
  a character thus hides an arm that is before the chest. On another body, two hands that meet still meet, for shoulders of any width.
- A bar goes two ways. `shoulders.rotate` tilts it, and `shoulders.twist.rotate` turns it round the body: over 0, the left side goes to the front. The
  bar `hipline` does the same for the hips. In a walk the two turn against each other, and in a cut the hips go first.
- The limbs of a level go in the order of their bones. Thus the first arm of one is the first arm of the other.
- The motions that add have `additive true`. They give the change of each turn alone.

**One limb.** `--limb <bone>` takes one limb alone. It names the first bone of the limb in the skeleton with the body, and the other skeleton has
that limb alone. Thus an arm can have its motions in a file of its own, and it goes back on a body with them:

```sh
reddo import stick.skeleton --merge arm.skeleton --limb root.spin.hips.trunk.shoulders.arm_right
reddo import arm.skeleton --merge stick.skeleton --limb root.spin.hips.trunk.shoulders.arm_right --replace
```

**One picture** can take the way through the room, as `duelist.skeleton` does. It has the bones `root` and `root.spin` alone, with the
picture on `root.spin`. Then `thrown` throws the picture head over heels.

## One motion from each side

![One walk with a wave, from eight sides](../images/skeleton_sides.png)

`reddo turn` makes a motion again as the view has it from another side. The character thus walks to each side of a room that the game shows from
above, as in an isometric map. You draw the walk one time:

```sh
reddo turn person.skeleton walk wave --pitch 30
```

This gives `walk_0`, `walk_45` and so on up to `walk_315`, and the same for `wave`. At 0 the character looks at the viewer, and at 90 to the
right. `--yaw <degrees>` picks a side, and a command can have many. `--pitch` is how far the view looks down, 0 for none. A new turn takes the
place of the old one.

The skeleton needs a place in the room for each joint. Its motions give two numbers of that place, and these words give the third one:

| Word | Where | What it says |
|---|---|---|
| `yaw 90` | an animation | the side that it was drawn from. 0 is the front, and it is the default |
| `side 11` | a bone | how far it is from its parent to the side of the body, as a shoulder or a hip |
| `front 6` | a bone | how far it is before its parent, as a face before its head. Its slots do not show from behind |
| `bar true` | a bone | it goes to the side of the body, as the line between the shoulders. A bone on it has its place along the bar as its `side` |

They change nothing but the turn. The limbs also need their IK constraints, as above.

**A limb gets short where it points at the viewer.** A head, a hand and a foot keep their size. The part that is nearer draws over the others.

**A part can have three drawings.** The attachment of the setup pose is the front. Those with a name that ends with `_side` or `_back` are the
others, such as `coat`, `coat_side` and `coat_back`. One that ends with `_front` shows from the front alone. The turn shows the nearest one. The drawing of the side looks to the right, and the turn mirrors it for
the left.

**Turn the motions first, then mix them.** The walk here is a drawing from the side, and the wave is one from the front. The two turns go together:

```sh
reddo mix person.skeleton walk_and_wave_45 walk_45 wave_45
```

`person_sides.skeleton` has the walk, the run and the wave from eight sides.

## A character sheet on the bones

![Ten warriors walk, each from eight sides, from their character sheets](../images/skeleton_sheets.png)

`reddo rig` puts a character sheet on the bones of a body. The sheet is a sprite text or a file of Aseprite with the character from the front, from
the side and from behind. Each part has a layer of its own, and the name of the layer begins with its view:

```text
front: cape
front: sleeve
side: sleeve
back: cape
```

The body is a skeleton with the joints alone, such as `warrior_body.skeleton` for the ten [warriors](https://github.com/dstroy0/reddo/tree/main/examples/art/warriors).
These lines make a paladin that walks to each side with a hammer:

```sh
hand=man.spin.hips.trunk.shoulders.arm_left.fore.hand.hold
rpx --macro paladin_character.macro --run save-as paladin_sheet
reddo rig paladin_sheet.rpx warrior_body.skeleton paladin.skeleton --front 140 273 --side 384 273 --back 628 273 --pose paladin --skin weapon \
    --on haft $hand --on "foot of the haft" $hand --on "head of the hammer" $hand --on "point of the hammer" $hand --on "light of the hammer" $hand
reddo import stick.skeleton --merge paladin.skeleton
reddo turn paladin.skeleton walk run wave --pitch 20 --hold paladin man.spin.hips.trunk.shoulders.arm_left --sway 0.25
```

- `--front`, `--side` and `--back` are the places on the sheet of the ground under the character. The side looks to the left.
- `--scale <n>` is the size of the character on the sheet, where the body is larger or smaller.
- A layer along a limb goes on that limb, and a sleeve parts at the elbow by itself. Each other layer goes on the trunk or on the head.
- `--pose <name>` is the pose of the character on the sheet. The body has it as the animations `<name>_front`, `<name>_side` and `<name>_back`. An
  arm that bends on the sheet needs it, or its parts stay on the trunk. `warrior_body.skeleton` has the pose of nine warriors, and
  `void_knight_body.skeleton` that of the tenth.
- `--on <layer> <bone>` puts a layer on a bone whole. Use it for a hammer that a hand holds. The bone `hold` of a hand goes with the hand and stays
  upright. A layer with two such words goes to the nearer bone. The plates of a shoulder go on `cap_left` and `cap_right` in this way. Those are at the ends of
  the bar of the shoulders, and the arm swings under them.
- The layers of one thing become one image. Where a hand is between two of them on the sheet, they become two, as a hand is before its darts and behind its shield.
- `--skin <name>` puts the layers of each `--on` after it into the skin of that name. The weapon is then apart from the character. The skeleton
  shows it with that skin alone, and another weapon can take its place in a skin of its own.
- `--hold <pose> <bone>` of `reddo turn` keeps a limb in the pose of the sheet. The arm with the hammer then goes with the shoulder and does not swing.
  The front, the side and the back of a sheet show one pose. The turn finds the way of each bone that fits all of them, and the arm thus goes round with the body.
  `--sway <part>` lets it keep a part of its swing, from 0 to 1, and the weapon then moves with each step.
- The names of the layers say nothing to the command. The side and the back follow the front, where two layers have one name.

The images go into a folder beside the skeleton, and each one shows from its own side alone. `examples/art/warriors/rigged` has the duelist, the
paladin and the void knight.

**The sides between have drawings too.** A drawing of the front faces the viewer, and a character that goes across at 45 degrees faces its own way.
`reddo rig` thus makes a drawing of each bone for 45, 135, 225 and 315 degrees. Each row of a part is an ellipse: the front gives its width, and the
side gives its depth. The front and the side then give the colors of the half that the view sees.

**A sheet can draw those sides itself.** Layers with `front left: `, `back left: `, `front right: ` and `back right: ` before their names are such views,
and `--front-left <x> <y>` and so on give their places. They take the place of the drawings that the command makes. A sheet with the left ones alone
gives the right ones as their turn.

![The sheet of the void knight, with seven views of the knight, and the sword from five sides with its measures](https://raw.githubusercontent.com/dstroy0/reddo/main/examples/art/warriors/void_knight_character.png)

**A weapon is an atlas.** The sheet above has the sword from five sides: its face, its angle, its edge, its top and its bottom. The bottom shows where the
character faces away and points the sword ahead. One line goes through the long views at the point, the guard, the hand and the end. The measures are in pixels of the sheet.

`void_sword.atlas` has the same views, each with its box and with the
place of the hand as its `pivot`. The unpacker makes an image of each one:

```sh
reddo unpack void_sword.atlas images/void_sword
```

**A weapon is a skeleton too.** `void_sword.skeleton` has one bone, the place of the hand, and its motions play with no body. `sword_roll` shows each long
side, `sword_slash` is a cut, and `sword_spin` goes all the way round.

A motion of a weapon is three turns in the room. The bone turns it on the page. A bar on
that bone turns it out of the page, and over 0 its point comes to the viewer. A bar on that bar rolls it round its long line:

```text
bone hand rotation 90
bone hand.out bar true
bone hand.out.roll bar true
```

`reddo turn` makes the eight views of such a motion. For each one it finds how long the sword is in that view and which of its five drawings shows. A drawing
has its side at the end of its name: `face`, `angle`, `edge`, `top` or `bottom`.

`--onto <bone>` puts the sword on a hand, with its images in a skin of its own and with its eight views. The body does its part of the cut, `cut_step` is the
step of the right foot, and the sword does the last part. A mix plays them:

```sh
reddo turn void_sword.skeleton sword_slash --pitch 20
reddo import void_sword.skeleton --merge void_knight.skeleton --onto man.spin.hips.trunk.shoulders.arm_left.fore.hand.hold
reddo import stick.skeleton --merge void_knight.skeleton --animation cut --animation cut_step
reddo turn void_knight.skeleton cut cut_step --pitch 20
reddo mix void_knight.skeleton slash_90 stand_90 cut_90 cut_step_90 sword_slash_90
```

![The void knight steps and cuts with the sword, from eight sides](https://raw.githubusercontent.com/dstroy0/reddo/main/examples/art/warriors/rigged/void_knight_slash.gif)

The sword goes round a place in the body, in a plane from high at the right to low at the left. From the front it thus gets short as it comes to the viewer.
From the side it goes from over the shoulder to straight ahead. The two arms of `cut` are turns in
the room too, and both hands stay on the handle from each side. An `ik` can also put a hand on a handle, as `void_knight_two_hands` does. The animations of a
mix come before each other constraint, and the `ik` has the pose that they make.

The skin of the sword has the name of its skeleton, `void_sword`. Another weapon has another skin, and the same `cut` goes with it. The skin `weapon` of the
knight has the sword as the sheet draws it in his hand, for a walk.

## Look at a motion on the crash test dummy

![The crash test dummy walks, from eight sides](https://raw.githubusercontent.com/dstroy0/reddo/main/examples/art/dummy/walk.gif)

A stick figure does not show which way a knee looks. The crash test dummy does. Each limb is white on its front and black on its back. The right limbs have
the color red, and the left ones have blue. `examples/art/dummy` has him on the bones, and a motion goes on him as on each other body:

```sh
reddo import stick.skeleton --merge crash_dummy.skeleton --animation stagger --replace
reddo turn crash_dummy.skeleton stagger --pitch 15
```

The feet of `walk`, `run` and `sneak` have keys too. In the walk, the toes are up as the heel comes down, and the heel goes up before the toes. The bone of the foot has
`inherit noRotationOrReflection`, and its turn is thus against the ground. On a body, a foot with no key stays flat.

## What a body can do

A shoulder is a ball in a socket. The arm can go to each way in the room, and the body masks a part of them off. `reddo measure` knows that mask, and it
says each joint that goes past its range, with how far and when:

```text
$ reddo measure fighter.skeleton get_up --joints
get_up: 0.40 s, 94 keys, gap 36.00
  root.spin.hips.leg_left.shin: the knee goes 97 degrees past its range at 0.00 s
```

| Joint | Its range |
|---|---|
| shoulder | out, ahead and up with no limit, 45 degrees across the chest, 60 to the back |
| hip | 130 degrees to the front, 35 to the back, 50 out, 30 across |
| elbow, knee | 150 degrees, an elbow to the front and a knee to the back |
| neck | 100 degrees to each side |
| trunk | the shoulders turn 30 degrees against the hips. It leans 90 to the front, 30 to the back and 35 to a side |

With `--joints`, a joint past its range gives the exit 1, and a build can thus refuse such a motion. The chest counts: with the shoulders turned, an arm
goes further back. An animation with no depth
shows the measure the ways of its own plane alone.

## An effect of the magic as a layer

The sheets of [the magic](../pixel/magic_in_a_game.md) go on the same bones. `person_mixes.skeleton` has the aura of fire as two slots of
the bone `root`: `root.fire_aura_behind` is the first `slot`, and `root.fire_aura_front` is the last one. Each has a region with a
[`sequence`](../reference/skeleton_attachments.md) of 24 images, and the animation `effect_fire_aura` plays the two. Thus the effect goes
where the character goes, and it does not turn with him. The mix `thrown_in_fire` is a tumble, a throw, a face and an aura at one time.

## The GIFs

`motions.export.json` has the settings of the GIFs in `gifs`:

```sh
reddo export stick_mixes.skeleton gifs/stick motions.export.json
```
