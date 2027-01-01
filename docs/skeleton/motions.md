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
| `duelist.skeleton` | one picture, with the motions of the way through the room |

## The motions

| Group | Motions | What they move |
|---|---|---|
| the body | `stand`, `walk`, `run`, `sneak`, `crouch`, `sit`, `get_up`, `jump`, `tumble`, `stagger` | the legs, the trunk, the arms and the head |
| the way | `hop`, `pushed`, `thrown`, `rolled`, `dashed`, `walked`, `floats`, `circles` | `root` and `root.spin` alone |
| the arms | `wave`, `point`, `hands_up`, `flail`, `flex`, `clap`, `hold_head`, `hold_chest`, `on_hips` | the arms alone. `wave` and `point` move the right arm |
| what adds | `breathe`, `sway`, `nod`, `shake` | a small change of the pose under them |
| the face | `face_happy`, `face_angry`, `face_scared`, `face_dizzy`, `face_pain`, `face_asleep`, `face_glad`, `face_sad` | the eyes and the mouth |
| the color | `color_fire`, `color_ice`, `color_storm`, `color_poison`, `color_blood`, `color_void`, `color_light`, `color_stone` | the tint of the body |

A motion of the body stays in its place. The way of `jump` is in `hop`, that of `tumble` is in `thrown`, and that of `walk` is in
`walked`. Thus a game that moves the character itself leaves the way out.

## Play many at one time

**In the Preview.** Put one motion on each track: a motion of the body on track 0, and the others over it. Turn Additive on for a motion
that adds. [The Preview](preview.md) has 15 tracks. A runtime of Spine plays the export in the same way, with `setAnimation` on each track.
The export is `reddo export stick.skeleton <folder> json+pack`, as the shapes of the limbs become images in it.

**In the file.** A `slider` plays an animation in the pose, and an animation can give many sliders their time. Such an animation is one
animation for a game and for an export. This is how the mixes play:

```text
slider mix_run animation run loop true mix 0
slider mix_wave animation wave loop true mix 0
slider mix_shake animation shake additive true loop true mix 0
animation mix_run_and_wave
time 0
slider mix_run.mix(1)
slider mix_run.time(0)
slider mix_wave.mix(1)
slider mix_wave.time(0)
time 2.24
slider mix_run.time(2.24)
slider mix_wave.time(2.24)
end
```

The sliders apply in their order, and the last one wins. Thus the body comes first, and what adds comes last. `motion_rig.py mixes` writes
the sliders and the animations from its list `MIXES`.

## Give the motions to another character

The names of the bones are the contract. A character with these bones takes each motion:

```text
root                                    the place on the ground
root.spin                               the middle of the body, for a turn in the air
root.spin.hips                          the hips
root.spin.hips.trunk                    the trunk, which points up
root.spin.hips.trunk.head               the head, with .face in it
root.spin.hips.trunk.arm_left           the upper arm, with .fore in it. arm_right is the same
root.spin.hips.leg_left                 the thigh, with .shin in it. leg_right is the same
```

Copy the `bone` lines of `stick.skeleton`, and put your own slots and attachments on them. Then merge the motions:

```sh
reddo import stick.skeleton --merge my_character.skeleton
```

`--animation <name>` picks one motion, and a command can have many of them.

- The values of a key go from the setup pose. Thus a character with longer arms or legs keeps its own lengths.
- The faces need the slots `.face.eyes` and `.face.mouth`, with attachments of the same names.
- The colors need the slots `.fill` of each limb.
- A merge refuses a motion with a bone or a slot that the character does not have. Pick the others with `--animation`.

**One picture** can take the way through the room, as `duelist.skeleton` does. It has the bones `root` and `root.spin` alone, with the
picture on `root.spin`. Then `thrown` throws the picture head over heels.

## An effect of the magic as a layer

The sheets of [the magic](../pixel/magic_in_a_game.md) go on the same bones. `motion_rig.py effect` puts the images behind the character
and in front of it on the bone `root`, as an animation with a [`sequence`](../reference/skeleton_attachments.md). Thus the effect goes where
the character goes, and it does not turn with him. `mix_thrown_in_fire` of `person_mixes.skeleton` is a tumble, a throw, a face and an aura
at one time.

## Write them again

`utils/maint/repotools/art/motions.sh` writes all the files and their GIFs. The motions are in `motion_rig.py`, each as a pose of the stick
figure at a time.
