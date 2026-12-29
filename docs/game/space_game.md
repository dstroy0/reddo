# A whole game, step by step

This page makes a small space game: rocks fall, a ship shoots them, and the game ends after three crashes. It has a score,
sounds, a start and a new start. The files are `examples/tutorial/space.game` and `examples/tutorial/space.skeleton`.

![The space game: a ship, two rocks, the burst of a hit, the score and the lives](../images/game_space.png)

[Your first game](../start/first_game.md) comes before this page. It says what an object, an instance and an event are.

## 1. The art

One skeleton holds all the art, and each thing is an animation of it: `fly`, `tumble`, `shot` and `burst`. The game names a
sprite by its atlas, its skeleton and its animation.

```text
atlas art space.skeleton
object ship sprite_index art.space.fly
object shot sprite_index art.space.shot vspeed -6
object rock sprite_index art.space.tumble vspeed 1.2
object burst sprite_index art.space.burst
```

A `vspeed` on the object gives each new instance its speed. A shot goes up from its first step, and no event moves it.

## 2. A director

Some numbers belong to the game and to no thing in the picture: the score, and the time to the next rock. An object with
no sprite holds them. It draws nothing, and it stays through the whole game.

```text
object director
variable director score 0
variable director gap 60
instance director 40 0
```

## 3. The ship

The key sets the place, and a condition keeps the ship in the picture.

```text
key.A.down ship.x.above(12) ship.x.add(px -3)
key.D.down ship.x.below(308) ship.x.add(px 3)
```

## 4. The shot

A place from the ship needs an event of the ship. Thus the key sets an alarm, and the alarm makes the shot in the next step.

```text
sound shoot ../reddo2d/sounds/swing.wav
key.Space.pressed ship.alarm.0.set(1)
alarm.0.ship instance.create(shot relative px 0 -14)
alarm.0.ship audio_play_sound(shoot)
outside_view.shot self.destroy
```

The last line takes a shot away as it leaves the picture. Without it, each shot goes on for ever, and the instances fill
the room.

## 5. The rocks

The director goes across the room, 97 pixels for each rock, and it comes back at the right edge. The rocks then fall at
places that do not look alike.

```text
create.director self.alarm.0.set(self.gap)
alarm.0.director self.x.add(97)
alarm.0.director self.x.above(305) self.x.add(-290)
alarm.0.director ship.number.above(0) instance.create(rock relative px 0 -10)
alarm.0.director self.gap.above(18) self.gap.add(-1)
alarm.0.director self.alarm.0.set(self.gap)
```

- `ship.number.above(0)` lets a rock fall only while a ship is there.
- `gap` is the steps between two rocks. It goes from 60 down to 18, and the game gets harder.
- The last line sets the alarm again.

A rock near an edge drifts to the middle:

```text
create.rock self.x.above(200) self.hspeed.set(-0.6)
create.rock self.x.below(120) self.hspeed.set(0.6)
outside_view.rock self.y.above(190) self.destroy
```

A new rock is above the picture, and thus it is outside the view too. The condition `self.y.above(190)` keeps it.

## 6. A hit

```text
sound crash ../reddo2d/sounds/impact.wav
collision.shot.rock instance.create(burst contact)
collision.shot.rock audio_play_sound(crash)
collision.shot.rock director.score.add(10)
collision.shot.rock other.destroy
collision.shot.rock self.destroy
animation_end.burst self.destroy
```

`contact` is the place where the two touch. The burst plays its animation once, and its end takes it away.

## 7. A crash

Two rocks can touch the ship one after the other. After a crash the ship is safe for 90 steps, a second and a half, and it
is pale as long.

```text
variable ship lives 3
variable ship safe 0
collision.ship.rock self.safe.equal(0) self.lives.add(-1)
collision.ship.rock self.safe.equal(0) self.safe.set(90)
collision.ship.rock instance.create(burst contact)
collision.ship.rock other.destroy
step.ship self.safe.above(0) self.safe.add(-1)
step.ship self.safe.above(0) self.image_alpha.set(0.4)
step.ship self.safe.equal(0) self.image_alpha.set(1)
```

The order of the first two lines matters. A line that sets `safe` before the life goes would keep each life.

## 8. The end and a new start

An object with no sprite is also a mark: while an `over` is there, the game is over.

```text
sound end ../reddo2d/sounds/knockout.wav
object over
step.ship self.lives.below(1) self.destroy
destroy.ship instance.create(over px 0 0)
destroy.ship audio_play_sound(end)
key.Enter.pressed ship.number.equal(0) director.score.set(0)
key.Enter.pressed over.destroy
key.Enter.pressed ship.number.equal(0) director.gap.set(60)
key.Enter.pressed ship.number.equal(0) instance.create(ship px 160 156)
```

The line that makes the ship is the last one. After it, the number of the ships is 1, and the other lines would not run.
The same lines start the first game, as the room has no ship at the start.

## 9. The texts

```text
font ../reddo2d/latin.pen 12
draw_gui draw_text(SCORE px 8 6)
draw_gui draw_text(director.score px 50 6)
draw_gui draw_text(LIVES px 262 6)
draw_gui ship.number.above(0) draw_text(ship.lives px 302 6)
draw_gui ship.number.equal(0) draw_text(0 px 302 6)
draw_gui over.number.above(0) draw_text(GAME px 122 64)
draw_gui over.number.above(0) draw_text(OVER px 164 64)
draw_gui ship.number.equal(0) draw_text(PRESS px 118 88)
draw_gui ship.number.equal(0) draw_text(ENTER px 164 88)
```

A text is one word, and thus GAME OVER is two texts. `ship.lives` has no value while no ship is there, and the line under
it then draws the 0.

## 10. Play it, and change it

Open `examples/tutorial/space.game` in reddo and press Play. Press on the picture first, so that the game takes the keys.

Change the numbers and play again:

| Change | What you feel |
|---|---|
| `vspeed 1.2` of the rock | how much time a player has |
| `gap.above(18)` | how hard the game gets |
| `safe.set(90)` | how much a crash costs |
| `vspeed -6` of the shot | how far ahead a player must aim |

Then add to it: a second kind of rock that needs two hits, [a map](maps.md) behind the ship, or [a light](lights.md) on each
burst.
