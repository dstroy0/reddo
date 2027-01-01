# Events and actions

A line of a game has an event, then conditions, then one action:

```text
collision.player.gold self.coins.below(99) self.coins.add(1)
```

The action runs where each condition holds. A line has 4 conditions at most. For two actions, write two lines. They run in
the order of the file, and a later line sees what an earlier one changed.

## The events that you use most

| You want | Event |
|---|---|
| something at the start | `create`, or `create.<object>` for each new instance |
| something in each step | `step.<object>` |
| something later | `alarm.<n>.<object>`, after `self.alarm.<n>.set(s 2)` |
| a key | `key.<key>.pressed`, `.down` or `.released` |
| a button of a pad | `pad.<button>.pressed`, or `pad.0.<button>.pressed` for the first pad |
| two things that touch | `collision.<object>.<other>` |
| a [walker](walks.md#talk-doors-and-stairs) that talks, walks into a thing or steps onto it | `interact.<object>.<other>`, `bump` or `arrive` |
| the end of an animation | `animation_end.<object>` |
| a thing out of the picture | `outside_view.<object>` |
| a tile under a thing | `tile.<object>.<flag>` |

[Events and actions of a game](../reference/game_events.md) has all of them.

## self and other

`self` is the instance of the event, and `other` is the instance that it touches. The name of an object reaches
each instance of that object. As a value, `player.x` is that of the first `player`.

```text
step.enemy self.x.below(player.x) self.x.add(1)
step.enemy self.x.above(player.x) self.x.add(-1)
```

Each enemy now goes toward the player.

## Recipes

Each of these lines is from `examples/tutorial/room.game`, or it uses the same names.

**Walk to the two sides, and look that way.**

```text
key.D.down player.x.add(px 2)
key.D.pressed player.image_xscale.set(1)
key.A.down player.x.add(px -2)
key.A.pressed player.image_xscale.set(-1)
```

**Jump from the ground alone.** A solid tile stops the fall, and the speed down is then 0.

```text
key.W.pressed player.vspeed.equal(0) player.vspeed.set(-7)
```

**Throw dice.** Each press gives a number from 1 to 6, and a 5 or a 6 hits.

```text
key.Space.pressed global.dice.random(1 6)
key.Space.pressed global.dice.at_least(5) global.hits.add(1)
```

**Play an animation once, then go back.**

```text
key.E.pressed player.sprite_index.set(robot.robot.wave)
animation_end.player self.sprite_index.set(robot.robot.idle)
```

**Go one way for a time, then the other way.** The alarm sets itself again.

```text
variable guard walk -1
create.guard self.alarm.0.set(s 1.5)
step.guard self.x.add(self.walk)
alarm.0.guard self.walk.multiply(-1)
alarm.0.guard self.image_xscale.multiply(-1)
alarm.0.guard self.alarm.0.set(s 1.5)
```

**Take a thing while a key is down.** The key keeps a mark in a variable, and the collision reads it.

```text
variable player take 0
key.E.pressed player.take.set(1)
key.E.released player.take.set(0)
collision.player.box self.take.equal(1) other.parent.set(self)
```

**Shoot.** The new instance comes at a place from the player, and it goes the way that the player looks. A `relative`
place needs an event of an instance, and thus the key sets an alarm.

```text
object shot sprite_index coin.coin.spin
key.F.pressed player.alarm.1.set(1)
alarm.1.player instance.create(shot relative px 14 -30)
create.shot self.image_xscale.above(0) self.hspeed.set(5)
create.shot self.image_xscale.below(0) self.hspeed.set(-5)
outside_view.shot self.destroy
```

**Do something as the last coin goes.** `number` is the count of the instances.

```text
step gold.number.equal(0) room.goto(hall)
```

## Where a line does not read

The Scene shows the line and the reason in place of the room, and the last line of the window shows them too. The usual
causes are these:

- Two actions stand on one line.
- `self` stands in an event of the whole game, as `step` with no object.
- An object has the name of an atlas, a map or a sound.
- A sprite has no name of its skeleton in it.
