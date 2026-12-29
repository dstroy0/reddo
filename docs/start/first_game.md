# Your first game

In this game a robot walks, jumps and takes coins. The files are in `examples/tutorial/`. A `.game` file is a text, as a
skeleton is, and reddo reads it again at each change.

## The head

```text
game first
view 320 180
speed 60
atlas robot robot.skeleton
atlas coin coin.skeleton
font ../reddo2d/latin.pen 12
```

- `view` is the size of the picture in pixels. The window shows it at the largest whole scale that fits.
- `speed` is the count of the steps in a second.
- `atlas` gives the art a name. A skeleton bakes as the game starts, and each of its animations is then a sprite.
- `font` is the font of the texts.

## The objects

```text
object player sprite_index robot.robot.idle gravity 0.4
variable player coins 0
object gold sprite_index coin.coin.spin
```

An object is a kind of thing. A sprite is the name of the atlas, the name of the skeleton and the name of the animation.
`gravity` adds to the speed down in each step. `variable` gives each `player` a number of its own. The name of an object
is not the name of an atlas.

## The instances

```text
instance player 60 150
instance gold 140 130
instance gold 200 90
instance gold 260 130
```

An instance is one thing in the room, at its place. The room starts at the top left, and y goes down.

## The events

```text
key.D.down player.x.add(px 2)
key.A.down player.x.add(px -2)
key.W.pressed player.y.above(149) player.vspeed.set(-7)
step.player self.y.above(150) self.y.set(150)
collision.player.gold self.coins.add(1)
collision.player.gold other.destroy
draw_gui draw_text(player.coins px 8 8)
key.Escape.pressed game.end
```

Each line is an event, then its conditions, then one action.

- `key.D.down` runs in each step while the key is down, and `pressed` runs once.
- `player.y.above(149)` is a condition: the robot jumps only from the ground.
- `step.player` holds the robot on the line at 150. `self` is the instance of the event.
- In a collision, `other` is the coin.
- `draw_gui` draws over the picture, and it changes nothing in the game.

## Play it

```sh
reddo examples/tutorial/first.game
```

Press Play in the toolbar, or Ctrl+P. The tab Game shows the picture and takes the keys. Press Ctrl+P again to end it.

Drag a coin in the Scene to a new place. The line of its `instance` takes the new numbers, and the next Play has them.

The player plays the same file with no editor:

```sh
reddo_player examples/tutorial/first.game
```

It reads the game again each time you save it.

## Next

- [A whole game, step by step](../game/space_game.md) has a score, lives, an end and a new start.
- [Objects and instances](../game/objects.md) and [events and actions](../game/events.md) give the parts of a game.
- [Maps](../game/maps.md) puts the robot into a map of Tiled, with walls that stop it.
- [Lights](../game/lights.md) and [sounds](../game/sounds.md) come after that.
- [The game format](../reference/game_format.md) gives each statement.
