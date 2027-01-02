# Physics and ragdolls

## Speed, gravity and friction

Each instance has a speed, `hspeed` across and `vspeed` down, or `speed` and `direction`. In each step it moves by its
speed.

```text
object ball sprite_index coin.coin.spin solid true gravity 0.4 friction 0.02
key.B.pressed ball.vspeed.set(-6)
```

`gravity` adds to the speed, and `friction` takes from it. `solid true` stops the instance at the solid tiles.

## Instances that push

`pushbox 24` gives an instance a box, 24 pixels wide. Two instances whose boxes meet push each other apart. This keeps two
fighters from the same place, and it makes no collision event.

On a floor that goes into the scene, give each instance a `z` and a `thickness`. Two instances then push and collide only
where they are near in `z`. Thus a player can walk round a table, and a blow can go past the other fighter.

## Root motion

With `root_motion true`, the animation moves the instance. The feet then stay on the ground in a walk. The point attachments
of the skeleton give the motion, as [the skeleton format](../reference/skeleton_format.md) says.

## Ragdolls

![Two fighters in the Scene, with the bones of their ragdolls and the limits of their joints](../images/game_ragdoll.png)

An object with `ragdoll true` has a body of points that springs toward its animation. A hit bends the body where it lands.

```text
object fighter sprite_index raze.raze.idle ragdoll true strength 0.9 solid true gravity 0.4
collision.fighter.hammer physics_apply_impulse(px 6 -4)
step.fighter self.health.below(1) self.strength.set(0)
```

- `strength` is how firmly the body holds its pose, from 0 to 1. At 0 the body falls limp.
- `damping` 1 stops each limb at its pose. A lower one lets it swing.
- `tone` is how much the limbs of a limp body spring toward the animation. With a low `damping` they whip and rebound.
- `density` gives the mass. The same hit moves a heavy body less.
- `falloff` says how loose the hands and the feet are.

A ragdoll needs a skeleton that plays live. Its regions draw with lines, curves, dots and small images, and a mesh can
bend such an image. Each instance has its own ragdoll. The Scene draws the bones and the limits of the joints with the
gizmos Bones and Joint Limits.

A blow that throws a fighter makes it limp and loose at once. The animation then gives the shape of the flight:

```text
object fighter sprite_index raze.raze.idle ragdoll true restitution 0.2 static_friction 0.6 dynamic_friction 0.3
collision.fighter.hammer self.strength.set(0)
collision.fighter.hammer self.damping.set(0.15)
collision.fighter.hammer self.tone.set(0.1)
collision.fighter.hammer self.sprite_index.set(raze.raze.fall)
collision.fighter.hammer physics_apply_impulse(px 520 -160)
step.fighter self.vspeed.equal(0) self.tone.set(0)
```

The last rule takes the `tone` away on the ground, and the body crumples where it lands. `phy_rotation` then says how it
lies: below 0 on its left side, above 0 on its right side. A rule can start a way up from it, with a small `strength` that
grows.

`examples/reddo2d/demo.game` is a whole fight game with ragdolls. [Ragdolls of a game](../reference/game_ragdolls.md)
gives the model of the body and each key.
