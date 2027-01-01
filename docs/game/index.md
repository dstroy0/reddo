# Make a game

A `.game` file holds the logic of a game. It names the other files: skeletons and atlases for the art, maps of Tiled,
sounds, and a font. No program code is necessary.

![The example game Stick Fighter](../images/game_fighters.png)

| Part | Statement | Page |
|---|---|---|
| The picture and its speed | `view`, `speed` | [the camera](camera.md) |
| The kinds of things | `object`, `variable` | [objects and instances](objects.md) |
| The things in the room | `instance`, or the objects of a map | [objects and instances](objects.md) |
| What happens | the lines of events | [events and actions](events.md) |
| The rooms | `map`, `tilemap` | [maps](maps.md) |
| The stories and the tutorials | `cutscene` | [cutscenes](cutscenes.md) |
| The mood of the picture | `screen.tint`, `screen.weather` | [the screen](../reference/game_screen.md) |
| The portraits and the titles | `picture.1.show` | [pictures](../reference/game_pictures.md) |
| The characters on a grid | `move`, `turn`, `jump` | [walks from cell to cell](walks.md) |
| The light | `light`, `blend_style` | [lights](lights.md) |
| The sounds and the music | `sound`, `music.play` | [sounds and music](sounds.md) |
| The texts | `font`, `draw_gui` | [texts and bars](texts.md) |
| The bodies | `ragdoll`, `strength`, `density` | [physics and ragdolls](physics.md) |

[Play Stick Fighter](stick_fighter.md) has the keys and the fighters of the demo.
[A whole game, step by step](space_game.md) puts these parts together.
[The game format](../reference/game_format.md) has each statement, each key with its default, and each bound.

## How a step goes

The game goes by steps, 60 in a second at the start. In each step:

1. The game takes the keys and the pads.
2. The alarms count down.
3. The events run, in the order of the file.
4. The cutscenes go on, and then the walks from cell to cell.
5. The instances move by their speeds, and the solid tiles stop them.
6. The ragdolls move, and the instances with a `pushbox` push each other.
7. The view follows its instance.

The window draws as often as the monitor shows a picture. Between two steps it shows the places between them, and thus the
motion is smooth at each `speed`.

## The same play each time

The world keeps each number in fixed point, and no step depends on the clock of the computer. The same inputs thus give the
same game on each computer. [The player](player.md) uses this to record a play and to play it again.
