# reddo

reddo makes and plays 2D games. It has an engine of sprites, skeletons, physics and sound, an editor in a window of its
own, and a player.

![A room of a game in the Scene, with its lights and its shadows](docs/images/game_lights.png)

## The engine

reddo2d ([`includes/reddo/reddo2d/`](includes/reddo/reddo2d)) is a sprite engine for 2D games. Two
text files hold a game: one for its art and one for its logic. The two touch only through the names
of the regions of an atlas.

- **The skeleton.** A `.skeleton` file holds the art of one character or one scene: its bones, its
  slots, its skins, its constraints and its animations. Its words are the words of the Spine JSON
  format. [The skeleton](includes/reddo/reddo2d/skeleton_format.md) gives each statement.
- **The game.** A `.game` file holds the logic of one game: its objects, their variables and their
  events. Its words are the words of GameMaker, and its maps are the maps of Tiled.
  [The game](includes/reddo/reddo2d/game_format.md) gives each statement.
- **Physics** ([`includes/reddo/physics/`](includes/reddo/physics)). One fixed step moves the pose of
  a skeleton and the world of a game. The world moves in 16.16 fixed point. Thus the same inputs give
  the same places on each run. A ragdoll is points that joints link, and a joint can have limits.
- **The player** ([`ui/reddo_player/`](ui/reddo_player)),
  the program `reddo_player`, plays a `.game` in a window of its own. It records the inputs of a play,
  and it plays a record again.
- **The web player** ([`includes/reddo/web/`](includes/reddo/web)) plays a skeleton in a browser. It is the same
  engine as a module of WebAssembly, and it draws through WebGL. An export of HTML has it inside.

## The window

reddo ([`ui/reddo/`](ui/reddo)) is the program with a window, for skeletons and for games. It reads and saves the
file itself. It keeps its own undo. **reddo2d** is its editor of skeletons, on the engine of the same name.
[The skeleton editor](ui/reddo/skeleton_editor.md) gives each tool, view and key.

The commands of reddo are in its catalog, [`ui/reddo/commands.json`](ui/reddo/commands.json). Each command runs from the
menu and from its keyboard shortcut. An open window also takes each command from another
program through its door (`ui/reddo/reddo_drive.c`).

The chrome of the window is that of the toolkit in `deps/window`: the lattice, the glass, the bar, the controls
and the claim. The strip down the left holds its tools: Setup, Animate, Dopesheet, Graph and Play. The status bar shows the
state of the editor.

The toolbar under the menus has Play, Pause and Step, as in the Unity editor. Their keys are Ctrl+P,
Ctrl+Shift+P and Ctrl+Alt+P. On a `.game` file, Play runs the game in the editor. Play again
ends it, and the world begins again. On a skeleton, they move its animation.

The middle has the tabs Scene (Ctrl+1) and Game (Ctrl+2). The Scene has the handles. The Game shows the
frame as the player sees it. Play shows the Game and gives it the keys, and the end of the play shows the
Scene again. A press outside the frame takes the keys back to the editor.

On a `.game` file, reddo shows the room as the game draws it. A press selects an instance or a light, and
its handles move it. The Hierarchy at the left shows the room with its layers, its lights and its instances,
and a press on a row selects it. An arrow opens or closes a row, and with Alt each row under it too.

![The example game Stick Fighter in the Scene, with the Hierarchy and the Inspector](docs/images/game_fighters.png)

The Inspector at the right shows a section for each statement of the selection, with its keys. A press on
the head of a section closes or opens it. Enter writes a key into the text.

**File > New Project** (Ctrl+N) makes a skeleton with a root bone, and **Open Project** (Ctrl+O) opens a
skeleton or a game. **Recent** lists the last ten. **Save As** (Ctrl+Shift+S) goes on in another file. A window that closes with unsaved
changes asks first.

The Project stands at the foot, as in the Unity editor, with the folders and the files of the tree. A
double press on a `.game` or a `.skeleton` opens it in a window of reddo. Another file opens in tabvla, where
that is beside reddo or on the PATH.
**Window > Project** (Ctrl+5) shows it.

The Console stands beside it. Each file that reddo cannot read adds a row with the
file, the line and the reason. The same row again raises its count, and Clear takes all rows out. For a
skeleton in animate mode, the foot has the tab Animation too. **Window > Console** (Ctrl+Shift+C) shows it.

The menu Help opens the keyboard shortcuts, the page of a new issue and the release notes. Its About puts the
version of reddo into the Console.

The menus GameObject and Component are those of the Unity editor. GameObject puts a new instance at the
middle of the view: an empty one, or one with a freeform, a sprite or a spot light. Its Global Light 2D adds
a global light. Component adds a Light 2D, a Shadow Caster 2D or a Composite Shadow Caster 2D to the object
of the selected instance. One undo takes each back.

The command `reddo-batching` of the menu Window shows the light batches of the frame in place of the keys. A batch is a
run of layers with the same lamps and the same casters. A press on a lamp shows its tiles and its edges.

The command `reddo-profiler` of the menu Window shows the 2D profiler in place of the keys, and the game plays. Each row
gives the last value and the greatest value. The first rows are the times of the frame, its physics, its
gather, and the planes, field, color and volume of its light. The next rows count the lamps, the edges and
the commands. The last rows count the sprites, the atlases, the tilemaps, and the normal, light and shadow
textures. A press on a row puts it into the chart at the foot of the frame.

### The skeleton editor

A `.skeleton` file opens in reddo2d, which works as the editor of Spine 4.3 does. Setup mode makes the skeleton, and
animate mode makes its animations. [The skeleton editor](ui/reddo/skeleton_editor.md) gives all of it.

![A skeleton in setup mode, with a bone selected](docs/images/skeleton_setup.png)

- **Bones and slots.** The tools Rotate, Translate, Scale, Shear, Pose and Create work in the viewport, with number
  fields beside them. The Hierarchy has the bones, the slots, the skins, the constraints and the draw order.
- **Attachments.** Regions, meshes, linked meshes, paths, `boundingbox`, clips and points. A mesh takes weights from a
  brush, and Trace makes its hull from its image.
- **Constraints.** IK, transform, path, physics and slider.
- **Animation.** The Dopesheet and the Graph hold the keys and their curves. Auto Key sets a key at each change.
- **Views.** Preview plays tracks with their mixes. `Ghosting` shows the poses round the frame on show, with their images
  or their bones. Color has a picker for the slots, the attachments and the bones. Metrics counts what the skeleton costs in a game, and Problems lists its faults.
- **Images.** The images of a skeleton are PNG files, JPEG files or the groups of an SVG file. A PSD file imports as a skeleton, and it can import again after a change. The texture packer writes an
  atlas, and it unpacks one.

![An animation in the Dopesheet, with `Ghosting` round the frame on show](docs/images/skeleton_dopesheet.png)

![The same animation in the Graph](docs/images/skeleton_graph.png)

### Spine import

reddo imports Spine skeleton data from its JSON export (`.json`) or its binary export (`.skel`), versions
3.5 to 4.3. Run **Assets > Import Spine Skeleton** (Ctrl+Alt+I), or `reddo import` at the command line.
A file that does not import does not stop the next one. For each file, the import:

1. Converts the bones, slots, skins, constraints, attachments and animations to a `.skeleton` file
   beside the export, with the same base name.
2. Unpacks the texture atlas into one PNG per region, in the images folder that the skeleton data
   names. The atlas is the `.atlas` file with the base name of the export, else the one `.atlas` file
   in its folder. Rotated regions turn back, stripped whitespace comes back as transparent pixels,
   and pages with premultiplied alpha convert to straight alpha. A region or a page that does not
   unpack does not stop the others, and each gives its own error.

   With more `.atlas` files, each gives the regions that the skeleton uses. A page with straight
   alpha goes before one with premultiplied alpha. Where the export names no images folder, the PNGs
   go into `images/` beside it, and the skeleton names that folder. The same goes for a folder on a
   drive, such as `C:/art/`.

   Each PNG stays in the images folder. A `..` in the name of a region, a drive or a `\` becomes its
   percent escape, such as `%2e%2e`.
3. Writes a digest of each file into `<name>.import` beside the export.

Then reddo opens the first new skeleton.

A second import writes over the files of the first one. A file that you changed stays, and the new
file goes beside it, such as `hero.new.skeleton` or `arm.new.png`. A skeleton that no import wrote
stays in the same way. A PNG that no import wrote stays, with no new file beside it. An images folder
outside the folder of the export has no digests, and each PNG that is already there stays.

Spine is y-up, and a positive rotation is counterclockwise. reddo2d is y-down, and a positive
rotation is clockwise. Thus the import negates each y, each rotation and each shear, and it flips the
bend direction of each IK constraint. It drops data that only the Spine editor uses, such as the
edges of a mesh. A value that the skeleton format cannot hold stops the import of that skeleton, with
the file and the reason. The error gives the line of a JSON export, or the byte of a binary export.
The atlas unpacks all the same.

### Export

**File > Export** (Ctrl+E) writes the skeleton in one of these formats:

| Kind | Formats |
|---|---|
| Data | Spine JSON for the versions 3.5 to 4.3, and Spine binary, each with or without a texture atlas |
| Image | GIF, PNG, APNG, PSD and JPEG |
| Video | AVI and MOV, with sound |
| Web | HTML, one page that plays the skeleton |

An image or a video can have a title text: the name of the animation, at the top of each frame.

The HTML page needs no server and no other file. It has a timeline, the speed, the animations, the skins, the sound
and the full screen. The page holds the text of the skeleton, its images and its sounds, and thus a reader of the page
can take them.

The command line exports too: `reddo export hero.skeleton out/ html`. `--set fps=12` changes one
setting, and the variable `REDDO_ARGS` holds arguments for each run. `reddo import *.json` makes a skeleton of each file, and
`--merge hero.skeleton` puts their animations into one skeleton. [The skeleton
editor](ui/reddo/skeleton_editor.md) gives each setting.

## Build

reddo needs Clang, CMake, Ninja and a shell. On Windows the shell of Git runs the scripts.

The web player also needs the target WebAssembly of Clang, and `wasm-ld` of LLVM. The build goes on where one of them is
not there, and the program then refuses an export of HTML.

```sh
git clone --recurse-submodules https://github.com/dstroy0/reddo.git
ui/reddo/build.sh                                               # reddo, into build/cli/<target>/
ui/reddo_player/build.sh                                        # reddo_player, into build/cli/<target>/
build/cli/<target>/reddo examples/reddo2d/raze.skeleton         # a skeleton in the editor
build/cli/<target>/reddo_player examples/reddo2d/demo.game      # the demo game
```

The folders under `deps/` are submodules:

- [export](https://github.com/dstroy0/export) has the calls into the system, the text, the codecs and the formats of files.
- [window](https://github.com/dstroy0/window) has the toolkit of the window.
- [MMgr](https://github.com/dstroy0/MMgr) manages the memory.
- [embedded_types](https://github.com/dstroy0/embedded_types) has the types of each width.

## Tests

```sh
python utils/test/harness.py reddo2d check     # the engine
python utils/test/harness.py reddo2d reddo     # the main program and its editor
python utils/test/harness.py reddo2d physics   # the physics
python utils/test/harness.py reddo2d audio     # the sound
python utils/test/harness.py reddo2d web       # the web player, which needs node
```

The names of checks after a command run those checks alone.

## Licensing

Reddo is free to use under the AGPL, always. A game for consumers takes the AGPL with the game exception, and can keep its own code closed. A game with loot boxes, gambling or predatory engagement tactics does not get the exception. The exception reaches no other use. The commercial contract and the educator's license each bind the signer to each condition of use. [Licensing](docs/licensing.md) says which one governs a use.

**Author:** dstroy0 (Douglas Quigg) <dquigg123@gmail.com>
