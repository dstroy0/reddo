# Pictures over the room

A picture shows a sprite over the room, at a place of the window and not of the room. Use it for a portrait, a title, a
map in the hand of the player, or a whole painted scene. A rule and a [cutscene](game_cutscenes.md) can show one.

```text
atlas art art.atlas

cutscene title
  picture.1.show(art.castle 0 0)
  picture.1.fade(0)
  picture.1.fade(s 1 2)
  wait(s 2)
  picture.2.show(art.logo 240 -40)
  picture.2.origin(center)
  picture.2.move(s 240 80 1 ease_out)
end
```

A game has the pictures 1 to 1000. A picture with a greater number goes over one with a smaller number.

## The actions

| Action | What it does |
|---|---|
| `picture.<n>.show(<sprite> <x> <y>)` | shows the first frame of the sprite, at its own size and with its own colors |
| `picture.<n>.move(<x> <y> [<time>] [<ease>])` | goes to the place |
| `picture.<n>.scale(<xscale> <yscale> [<time>] [<ease>])` | goes to the scale, from -256 to 256. A scale below 0 mirrors |
| `picture.<n>.fade(<alpha> [<time>] [<ease>])` | goes to the opacity, from 0 to 1 |
| `picture.<n>.tint(<red> <green> <blue> <gray> [<time>] [<ease>])` | goes to the tint, with the numbers of [the screen](game_screen.md#the-tint) |
| `picture.<n>.turn(<degrees>)` | turns by that in each step, from -360 to 360. 0 stops it at its angle |
| `picture.<n>.origin(<origin>)` | says which point of the picture stands at its place |
| `picture.<n>.blend(<blend>)` | says how its colors go over the ones under it |
| `picture.<n>.erase` | takes the picture away |

A `show` begins each value again. An action of a picture that is not there does nothing. The `<sprite>` is a sprite of
pixels. A sprite whose skeleton has strokes and plays
live shows no picture.

## Places

The place counts in pixels of the view, from its top left. It stays there as the view moves. A variable can give each of
its two numbers, as in `picture.1.show(art.arrow global.mark_x global.mark_y)`.

| Origin | The point |
|---|---|
| `top_left` | the top left of the pixels. A `show` begins with it |
| `center` | the middle of the pixels |
| `sprite` | the origin of the sprite, which is its pivot |

A scale and a turn go about the origin. A turn above 0 goes against the clock, as `image_angle` does.

## Times and eases

With no time, the change is there at once. A time is a count of steps, and `s` or `ms` before the first value makes it
seconds or milliseconds. The place, the scale, the opacity and the tint each have their own time. Thus a picture can move
and fade at once. Another `move` begins at the place where the picture is.

| Ease | The change |
|---|---|
| `linear` | has one speed. This is the ease with no word |
| `ease_in` | begins slowly |
| `ease_out` | ends slowly |
| `ease_in_out` | begins and ends slowly |

No action waits for its end. Put a `wait` after it.

## Blends

`normal` covers what is under it. `additive` adds its light, as a fire does. `multiply` darkens, as a shadow does. `screen`
brightens, and it does not pass white.

## The order

The pictures go over the room, its tint and its weather. The flash and the fade of the screen go over the pictures, and
the texts and the dialogs go over all of them. The pictures stay when the game goes to another room.

These are the pictures of the events of RPG Maker, with its eases and its blends.
