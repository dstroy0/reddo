# The look of the dialogs

The line `dialog` in [a `.game` file](game_format.md) gives the windows of the [texts](game_cutscenes.md#texts), the menus
and the numbers a look of your own. It can name sprites, colors and sizes. Each key that it leaves out keeps the look of
reddo.

```text
atlas skin skin.atlas
font latin.pen 11
dialog back skin.back frame skin.frame frame_border 8 cursor skin.cursor pause skin.pause
```

A game has one such line. A sprite that no atlas holds stops the game at the line.

## The sprites

| Key | The sprite |
|---|---|
| `back` | the ground of a window. It stretches over the whole window |
| `tile` | a ground that repeats at its own size. It goes over the `back` |
| `frame` | the edge of a window |
| `cursor` | the mark under the choice that is on, and under the digit that is on |
| `pause` | the mark of a text that waits, at the middle of the foot. It plays its frames, each for 16 steps |

A `frame` and a `cursor` have nine parts. The four corners keep their size, and the four sides stretch between them.
`frame_border` and `cursor_border` give the width of the corners. The middle part of a `cursor` stretches too, and that of
a `frame` does not show, as the ground is there.

These parts are those of a windowskin of RPG Maker. The frame is its square at the top right, with a border of 24.

## The colors

| Key | Value | Default |
|---|---|---|
| `ground_color` | the ground of a window with no `back` and no `tile` | `101a30e0` |
| `edge_color` | the line round a window with no `frame`, and the mark of a text with no `pause` | `d8e0f0ff` |
| `dim_color` | the band of a text with `background dim` | `000000a0` |
| `cursor_color` | the ground of the choice that is on, with no `cursor` | `ffffff50` |
| `text_color` | the letters, where no `{color=...}` gives another color | `ffffffff` |

A color has the form `rrggbbaa`.

## The sizes

| Key | Value | Default |
|---|---|---|
| `lines` | the lines that the window of a text has room for at least, from 1 to 32 | 4 |
| `margin` | the room between a window and the side of the view | 6 |
| `padding` | the room between the side of a window and its letters | 7 |
| `frame_border` | the width of the corners of the `frame` | 8 |
| `cursor_border` | the width of the corners of the `cursor` | 4 |
| `back_margin` | the room between the side of a window and its ground | 0 |
| `back_alpha` | the opacity of the `back` and the `tile`, from 0 to 255 | 255 |

The sizes count in pixels of the view, from 0 to 256.

## Faces

`text "Hello." face <sprite>` shows a sprite at the left of the text, and the letters go at its right. The sprite keeps its
own size. A window grows where its face is higher than its lines.

```text
text "You again?" "I told you to stay away." name "Guard" face faces.guard_angry
```
