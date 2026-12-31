# Objects and instances

An object is a kind of thing. An instance is one thing of that kind, in the room.

```text
object enemy sprite_index bat.bat.fly gravity 0
variable enemy health 3
instance enemy 200 60
instance enemy 260 60
```

Each instance starts with the values of its object. The keys after an `instance` change them for that one alone:

```text
instance enemy 260 60 image_xscale -1 depth -1
```

## The parent of an object

The name of an object can have dots. The object before the last dot is its parent:

```text
object enemy sprite_index bat.bat.fly
object enemy.boss sprite_index bat.bat.boss
variable enemy health 3
variable enemy.boss health 20
```

`enemy.boss` takes each key and each event of `enemy`. A key of its own wins. Where it has lines of its own for an event, it
runs those lines alone. A collision with `enemy` also finds each `enemy.boss`.

## The sprite

![One sprite five times: plain, turned over, with a tint, half clear, and larger with a turn](../images/game_sprites.png)

`sprite_index` is the picture. The name has the atlas, the skeleton and the animation, with a dot between them.

- `image_speed 0` holds the picture, and 2 plays it at double speed.
- `image_xscale -1` turns it to the other side. This is how a robot looks to the left.
- `image_yscale` and `image_xscale` make it larger or smaller, and `image_angle` turns it, in degrees.
- `image_blend` gives it a tint, and `image_alpha` makes it clear.
- `depth` gives the order: a greater depth draws first, and thus lies behind.
- `z` is the place on a floor that goes into the scene. A greater `z` is farther away, and it draws higher.
- `mask_index` is another sprite for the collisions. A `boundingbox` in the skeleton gives the box.

## Variables

A `variable` is a number that you name. An object has 8 at most, with those of its parents. The world has many of its own,
such as `x`, `vspeed` and `image_index`. [Events and actions](events.md) shows how to change them.

## A child that goes along

An instance can have a parent instance, as a GameObject of Unity does. It then moves, turns and scales with it:

```text
instance tank 100 150 name tank
instance gun 12 -10 parent tank
```

The place of the child goes from its parent. In the play, `parent.set` changes the parent of an instance. Here the player
takes each box that it touches along:

```text
collision.player.box other.parent.set(self)
```

## Off and on

`active_self false` turns an instance off with each instance below it. It does not draw, it touches nothing and
it runs no event. Its values stay. `player.active_self.set(1)` turns it on again.
