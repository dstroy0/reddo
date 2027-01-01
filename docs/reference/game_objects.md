# Objects of a game

This page has the statement `object` of [a `.game` file](game_format.md), with each of its keys.

`object <chain>` and the keys of the object. The parent of an object is the object of the longest front of its chain,
as GameMaker gives an object its parent. An object comes after its parent. A key that an object leaves out takes the
value of its parent, and of the default where it has no parent.

| Key | Value | Default |
|---|---|---|
| `sprite_index` | a sprite | none |
| `mask_index` | a sprite, whose first frame gives the box of a collision | the sprite |
| `skin` | an atlas of the same skeleton in another skin, which the instance draws in place of its own (Skins) | none |
| `depth` | the order of the draw: a greater depth draws first | 0 |
| `z` | the place into the scene, in pixels (Depth of the scene) | 0 |
| `thickness` | the pixels about `z` inside which two instances meet (Depth of the scene) | 0, all of them |
| `visible` | a truth | `true` |
| `active_self` | a truth: an instance comes active | `true` |
| `solid` | a truth: the solid tiles of the room stop the instance | `false` |
| `persistent` | a truth: the instance goes along [to the next room](game_format.md#from-room-to-room) | `false` |
| `image_speed` | the frames of the sprite that each step moves, times the speed of the sprite | 1 |
| `image_xscale`, `image_yscale` | the scale of the sprite across and down, as GameMaker gives it: 1 is no scale, and a scale below 0 also mirrors the sprite | 1 |
| `image_angle` | the turn of the sprite in degrees, as GameMaker turns: 90 is up | 0 |
| `image_alpha` | the opacity, from 0 to 1 | 1 |
| `image_blend` | the tint of the sprite, 6 hex digits of red, green and blue | `ffffff` |
| `hspeed`, `vspeed` | the speed across and down | 0 |
| `gravity` | the speed that each step adds | 0 |
| `gravity_direction` | the turn of the gravity | 270 |
| `friction` | the speed that each step takes off | 0 |
| `pushbox` | the width of the box that pushes, in pixels, centered on the place of the instance | 0, no push |
| `root_motion` | a truth: the root motion of the sprite moves the instance across | `false` |
| `ragdoll` | a truth: the live limbs of the sprite draw from a ragdoll | `false` |
| `strength` | the part of the gap to the pose that a drive of the ragdoll closes in one step, from 0 to 1 | 0.25 |
| `damping` | the damping of the drives of the ragdoll, a part of the critical damping, from 0 to 1 | 1 |
| `falloff` | the part of the strength that each joint of the ragdoll keeps from the joint above it, from 0 to 1 | 0.5 |
| `density` | the mass of each square pixel of the body, from 0 to 16 | 0.5 |
| `static_friction` | the part of the press of a contact inside which a point of the ragdoll does not slide, from 0 to 1 | 0.8 |
| `dynamic_friction` | the part of the press of a contact that a sliding point loses from its speed, from 0 to 1 | 0.5 |
| `restitution` | the part of the speed of a point into a contact that comes back, from 0 to 1 | 0.1 |
| `slack` | the radians that a joint of the ragdoll bends past the range of the frames of its skeleton, from 0 to pi | 0.26 |
| `tone` | the least strength of the joints of the ragdoll below those on its root, which a limp body keeps, from 0 to 1. A value below 1/64 is 1/64 | 0.015625 |
| `light` | a light that follows the instance (Lights) | none |
| `light_x`, `light_y` | the place of the light from the place of the instance, in pixels | 0 |
| `shadow_caster` | the source of the shape that blocks the light: `none`, `shape_editor`, `sprite_renderer`, `collider_2d` or `sprite_skin` (Lights) | `none` |
| `casting_option` | the shadows of the caster: `self_shadow`, `cast_shadow`, `cast_and_self_shadow` or `none` | `cast_shadow` |
| `caster_layers` | the layers that the caster shadows, `far`, `near`, `instances` and `front`, with a comma and no space between two | all four |
| `alpha_cutoff` | the alpha of the sprite of the caster, from 0 to 1, at and above which the sprite is the renderer of the caster | 0.1 |
| `trim_edge` | the pixels that the shape of the caster goes in before it casts, 0 or more | 0 |
| `composite` | the composite group of the caster, a whole number from 0 to 32767, 0 for no group | 0 |
| `rendering_layers` | the rendering layers of the sprite, each a whole number from 0 to 31, with a comma and no space between two (Lights) | 0 |
| `material` | the material of the sprite: `lit` takes the light of the lights, and `unlit` shows its own colors (Lights) | `lit` |

The mask of an instance takes the two scales and then the turn. The box of a collision goes along the axes, and it holds
each corner of the turned mask. A scale of 0 gives a mask with no area. It touches no other instance, it is over no
tile, and no solid tile stops it.

## Skins

Two objects can share one skeleton and its rules, each in colors of its own. An `atlas` line with `skin` bakes the
skeleton in that skin. The object then names that atlas as its `skin`:

```text
atlas raze raze.skeleton
atlas jin raze.skeleton skin jin
object fighter sprite_index raze.raze.idle
object fighter.p1
object fighter.p2 skin jin
```

The rules give each fighter the sprites of `raze`, and `fighter.p2` draws each of them from `jin`. The skin changes the
draw alone. The masks, the ragdoll, the root motion and the shadows stay those of the sprite. A sprite of another atlas
draws as it is. The two atlases need the same sprites with the same frames, and else the answer is
`REDDO2D_NAME_UNKNOWN`.

## Depth of the scene

A room can have a floor that goes into the scene. `z` is the place of an instance on it: 0 is at the front, and a greater
`z` is farther from the eye. An instance draws higher by its `z`, and so do its light and its shadow. Of two instances of
one `depth`, the one farther away draws first. The motion, the gravity and the solid tiles do not use `z`.

`thickness` says how near two instances must be in `z` to push each other or to have a collision. The way between them
must be less than half of the sum of the two. An instance with no `thickness` meets each other one at any `z`.

A child adds the `z` of its object to that of its parent, and it then goes with its parent. Another instance that comes
from `self` takes the `z` of `self`. In the editor, the boxes and the bones go over the picture. The Move tool stays at
`x` and `y`.

```text
object fighter sprite_index raze.idle z 12 thickness 18
key.Z.down fighter.z.add(px 1)
key.X.down fighter.z.add(px -1)
```

## Pushboxes

A pushbox goes across by its width, and down from the top to the bottom of the mask. Last in each step, after the
motion, the solid tiles and the ragdolls, two instances whose pushboxes overlap move apart across. Each moves by half
of the overlap, less 2/65536 of a pixel that stays. Thus two instances at rest against each other stay still. The
instance at the left goes left. Where the solid tiles stop the half of one instance, the other takes that part too.

Thus an instance that walks into another pushes it at half its speed, as the pushboxes of a fight game push. The
pushbox is apart from the mask, and only the masks give collisions.

## Root motion

Root motion is the move of the root that the frames of a sprite give, as Spine gives it. The `root` of each region
holds the place across of the root at its frame and at the next frame. In each step, after the motion, the frame of
an instance with `root_motion` moves. Then the instance moves across by the change of the root, and the part of a
frame gives a part of that change. A pass of the end of the loop adds the root of the whole loop.

The move takes the `image_xscale` of the instance and then goes along its `image_angle`. A scale below 0 turns the move
round, and an `image_speed` below 0 moves the instance back. The pushes and the solid tiles come after, and they stop
the move as they stop the motion.

## Ragdolls

An object with a `ragdoll` has a body that springs to its pose, folds where a hit lands and falls. The page
[Ragdolls of a game](game_ragdolls.md) tells how each key moves it. The keys are in the table of this page.

## Names

An object name must not begin with a word of the game: `self`, `other`, `instance`, `view`, `room`, `game`, `layer`
or `draw_text`.
