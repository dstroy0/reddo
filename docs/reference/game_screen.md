# The screen of a game

Six actions of [a `.game` file](game_format.md) change the whole picture. They fade it, tint it, flash it, shake it and
give it a weather. They work in a rule and in a [cutscene](game_cutscenes.md). The texts and the bars of the game stay as they are, and so
does the window of a dialog.

```text
cutscene storm
  screen.tint(s -68 -68 0 68 2)
  wait(s 2)
  screen.flash(ms ffffffcc 200)
  screen.shake(s 5 7 0.5)
  audio_play_sound(thunder)
end
```

| Action | What it does |
|---|---|
| `screen.fade_out(<time>)` | the picture goes to black |
| `screen.fade_in(<time>)` | the picture comes back from black |
| `screen.tint(<red> <green> <blue> <gray> [<time>])` | the colors go to a tint, and they stay there |
| `screen.flash(<rrggbbaa> <time>)` | a color covers the picture, and goes away in that time |
| `screen.shake(<power> <speed> <time>)` | the picture swings to the left and to the right |
| `screen.weather(<kind> <power> [<time>])` | `rain`, `storm` or `snow` falls over the room |
| `screen.weather(none [<time>])` | the weather goes away |

## The time

The time is the last value. It is a count of steps, from 0 to 32767. Put `s` or `ms` before the first value for seconds or
milliseconds: `screen.tint(s 68 -34 -34 0 1.5)`. A fade with no time takes 24 steps. A tint and a
weather with no time are there at once.

No action waits for its end. In a cutscene, put a `wait` of the same time after it.

## The tint

`<red>`, `<green>` and `<blue>` go from -255 to 255, and they add to the colors of each pixel. `<gray>` goes from 0 to 255.
It takes the strength out of the colors, and 255 leaves gray alone. The lightness of each pixel stays. These are the
numbers of RPG Maker, and its maps look the same with them:

| Tint | Values |
|---|---|
| none | `0 0 0 0` |
| dark | `-68 -68 -68 0` |
| an old photo | `34 -34 -68 170` |
| evening | `68 -34 -34 0` |
| night | `-68 -68 0 68` |

## The flash

The color has its alpha at the end: `ffffffff` is full white, and `ff000080` is half red. A flash goes over the tint. A
picture that is dark from a fade stays dark under it.

## The shake

The power and the speed go from 1 to 9. The picture swings past two times the power in pixels of the view, and a greater
speed swings faster. After the time it goes back to the middle. The view moves for the draw alone. Thus no rule reads the
shake in `x` or `y`.

## The weather

The power goes from 1 to 9. A greater power has more drops, and it darkens the room a little. A time lets the power grow
or fall slowly: `screen.weather(s rain 7 10)` brings the rain in ten seconds. The drops belong to the room, and they stay
behind as the view moves. Their number, their size and their speed are those of RPG Maker.

## The order

1. The picture of the room, with its lights
2. The tint
3. The weather
4. The [pictures](game_pictures.md)
5. The flash
6. The fade
7. The texts, the bars and the dialogs

The screen stays as it is when the game goes to another room. Thus a fade to black can hide the change:

```text
cutscene enter_house
  screen.fade_out(s 0.5)
  wait(s 0.5)
  room.goto(house)
  wait(1)
  screen.fade_in(s 0.5)
end
```

The Scene of the editor shows the room with no change of the screen, and the Game shows it with them. A replay has the same
screen in each step.
