# The pixel studio

`rpx` draws sprites: layers, frames, tags, slices, palettes and tilemaps. Its commands, its menus and its keys
have the names of Aseprite. It runs in a window, from the command line and from macros.

![The window of rpx with a wizard open: the tools at the left, then the palette, the canvas and the timeline](../images/pixel_studio.png)

```sh
ui/reddo_pixel/build.sh
rpx hero.rpx --run flip-horizontal --run save
rpx --run new-sprite 32 32 --run foreground-color ff8800 --run use-tool 4 4 20 12 --run save-as hero
```

A file comes first, and each `--run` gives one command with its words. The commands run in their order. The first one that
fails stops the program with its reason and the answer 1.
[Commands of the pixel studio](../reference/pixel_commands.md) has each command.

## The window

`rpx hero.rpx` opens the file in a window, and `rpx --window` opens a window with no file. A macro or a `--run` shows no
window without `--window` beside it.

| Part | What it does |
|---|---|
| The menus | each command with its keys |
| The strip at the left | the tools. A click on the tool that is on takes the next tool of its group |
| The row over the canvas | the options of the active tool |
| The palette and the spectrum | the left button gives the foreground color, and the right button the background color |
| The canvas | the active tool draws. The wheel zooms, and Space or the middle button scrolls |
| The timeline | the layers from the top down, and the frames from the left. A click takes a cel |

A selection tool moves the pixels that it selected, and Alt moves a copy of them. The corners scale the pixels, and a
drag outside turns them. Enter puts them down, and Escape gives them up. The arrows move them by one pixel, and Shift
with an arrow by one cell of the grid. With no selection, the arrows go to the other frames and layers.

The text tool asks for a text where you press, and the text then floats as a paste does. The row over the canvas has its
size, its font and its style. A text has whole pixels alone, and Antialias gives it soft edges. `insert-text` does the
same from the command line, and `text-font` takes a `.ttf` file.

Ctrl+P shows the properties of the sprite as numbers that you can change. The first two are the width and the height of a
pixel. `2 1` makes each pixel twice as wide as it is high, as some old machines had them. The files of the studio and of
Aseprite keep them, and the exported images do not use them. An indexed sprite has a third number, the color of the palette
that is transparent. The middle button over a color of the palette sets it too, as `transparent-color 8` does.

Ctrl+B makes a brush of the selected pixels. Alt+1 to Alt+9 and Alt+0 are ten places for brushes. The first press saves
the brush there, and each later press takes it back. A place keeps the shape, the size and the angle of the brush, its
pixels, both colors, the ink and the opacity. The brushes stay when the studio closes. `save-brush 3` puts another brush
in the third place, and `delete-brush 3` empties it.

F4 opens the palette editor in place of the spectrum. A press on a color selects it, and a drag or Shift selects more.
Each slider then sets one part of the selected colors: red, green, blue, hue, saturation, value or alpha. The wheel over a
slider moves it by one. The shading ink and the sort commands take the selected colors too. `select-colors` and
`palette-red` with the others do the same from the command line.

A drag in the timeline selects frames, layers or cels. A drag from the border of the selection moves it, and with Alt or
Ctrl at the release it copies. Cels can go past the last frame, and the studio then adds frames. `move-cels`,
`copy-cels`, `copy-frames` and `copy-layer` do the same from the command line.

F2 makes a tag with the name Loop over the selected frames, and the play then repeats them. A second F2 asks for the
name, the direction and the repeat of the tag. With no selected frames, F2 removes the loop.

F8 shows the picture alone, as large as the window lets it, and F8 or Escape goes back. Ctrl+F hides the panes, and the
tools go on working.

A command that needs words opens a field for them. Its keys do the same: `C` asks for the size of the canvas.

A canvas goes up to 65535 pixels on a side and up to 268,435,456 pixels in a frame, which is 16384 by 16384. An empty
canvas of that size costs no more than a small one. The
studio keeps the pixels in blocks of 64 by 64, and a block with no pixel in it takes no memory. The history has only the
blocks that an edit changed. An export and a save write each pixel of the picture, and thus a very large picture takes
more time and memory there.

The window has a [door](../window/door.md), and thus a program can drive it. A command of the door does the same thing as
the menu, the keys and `--run`. Two more commands give the window its inputs.

| Command | What it does |
|---|---|
| `pixel-pointer to tool pencil` | moves the pointer to a tool or an option |
| `pixel-pointer to item flip-horizontal` | moves it to the next menu or row on the way to a command |
| `pixel-pointer to color 9` | moves it to a color of the palette by its place |
| `pixel-pointer to cel 2,0` | moves it to the cel of frame 2 and layer 0. `cel-border` is its left border |
| `pixel-pointer to pixel 4,7` | moves it to a pixel of the sprite. `--speed 0` moves it at once |
| `pixel-pointer press`, `release`, `click` | presses and releases its button |
| `pixel-input "key Ctrl+Z" "text 20 12"` | presses keys and types a text |

A command waits until the pointer gets to its place and the window took each input before it.

## Preferences

`Preferences` in the menu Edit, or Ctrl+K, opens the window of the settings. It has the zoom of the window, the language,
the opacity, the colors and the theme. `Freeze background lattice` stops the motion behind the panes.

`Keyboard Shortcuts` in the same menu, or Ctrl+Alt+Shift+K, opens it at the list of the commands with their keys. Press
Enter or click on the keys of a command, and then press the new keys. The first command of the menus that has the keys
runs, and thus two commands with the same keys do not both run.

The studio and reddo share these settings. They are in `settings.json` in the folder of reddo.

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

`macro-record` starts a record and ends it. The strokes and the moves of the pointer go into it as `use-tool` and
`transform`. Then `macro-play` plays the record, and `macro-save` writes it to a file.
`macro-retain` keeps it under a name, and `macro-keys` gives that name its keys.

### Tutorials

`tutorial <file>` opens a macro step by step, with a panel at the right of the canvas. **Edit > Macros > Open Tutorial**
does the same. A step is the notes of the macro, the lines of `;`, with the commands after them.

- The panel shows the number of the step, its notes and its commands.
- The commands of a step run one after another, two each second.
- **Next Step** goes on, and **End Tutorial** closes the panel. A press while a step runs ends its waits.

A note is Markdown, and thus a name between backticks has the face and the color of code. Each macro of `examples/pixel` is a tutorial too.
`macro-play` plays the same file with no panel and with no waits.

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
`python utils/test/harness.py reddo2d studio window` plays them in the window. Then it draws with the pointer and the keys,
and it compares each picture with that of the same commands with no window.
