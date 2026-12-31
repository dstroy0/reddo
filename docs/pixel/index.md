# The pixel studio

`rpx` draws sprites: layers, frames, tags, slices, palettes and tilemaps. Its commands, its menus and its keys
have the names of Aseprite. It runs from the command line and from macros. It has no window yet.

```sh
ui/reddo_pixel/build.sh
rpx hero.rpx --run flip-horizontal --run save
rpx --run new-sprite 32 32 --run foreground-color ff8800 --run use-tool 4 4 20 12 --run save-as hero
```

A file comes first, and each `--run` gives one command with its words. The commands run in their order. The first one that
fails stops the program with its reason and the answer 1.
[Commands of the pixel studio](../reference/pixel_commands.md) has each command.

## Files

| The studio reads and writes | What the file keeps |
|---|---|
| `.rpx` | the whole sprite, with its layers and its tags. This is the format of the studio |
| `.aseprite`, `.ase`, `.sprite` | the whole sprite too |
| `.gif`, `.apng`, `.fli`, `.flc` | each frame as one picture, with its time |
| `.png`, `.webp`, `.bmp`, `.tga`, `.pcx`, `.qoi`, `.ico`, `.jpg` | one picture |

A name with no end gets `.rpx`. The text in a `.rpx` file is [the sprite text](../reference/sprite_format.md) of reddo, and
thus a difference of two versions shows what changed.

`save-copy-as` writes such a file and leaves the sprite with its own. `export-sprite-sheet` puts the frames into one
image, and a second name gets the data of each frame.

## Macros

A macro is a text with one line for each step. `--macro` plays it.

```text
; a red square with a line round it
new-sprite 16 16
foreground-color ff0000
filled-rectangle
use-tool 4 4 11 11
foreground-color 000000
key Shift+O
```

| Line | What it does |
|---|---|
| `<command> [word]...` | runs a command, as `--run` does |
| `key <keys>` | presses keys, such as `key Ctrl+Z` |
| `text <text>` | types a text |
| `; <text>` | nothing. It is a note for a person |

`use-tool` draws with the tool that is active. Its numbers are the places that the pointer goes through, in pixels of the
sprite. The frames count from 1. The places of the layers count from 0, the layer at the bottom.

`macro-record` starts a record and ends it. Then `macro-play` plays the record, and `macro-save` writes it to a file.
`macro-retain` keeps it under a name, and `macro-keys` gives that name its keys.

## Examples

The folder `examples/pixel` has macros that draw the art of Stick Fighter again, pixel for pixel.

| Macro | What it shows |
|---|---|
| `head.macro` | symmetry, the contour tool and the paint bucket |
| `outline.macro` | two layers, a merge and the filter Outline |
| `faces.macro` | two frames with their times and a tag |
| `shapes.macro` | the ellipse, the line, the filled rectangle and an undo |
| `fist.macro` | Replace Color on a file |
| `turns.macro` | the clipboard, the turns of the canvas and the history |
| `tiles.macro` | a picture as a tilemap and back |

`python utils/test/harness.py reddo2d studio` plays each of them, and compares each pixel with the art.
