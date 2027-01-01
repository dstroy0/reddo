# reddo

[![reddo](https://github.com/dstroy0/reddo/actions/workflows/reddo.yml/badge.svg?branch=main)](https://github.com/dstroy0/reddo/actions/workflows/reddo.yml)
[![sonarcloud](https://github.com/dstroy0/reddo/actions/workflows/sonarcloud.yml/badge.svg?branch=main)](https://github.com/dstroy0/reddo/actions/workflows/sonarcloud.yml)
[![codeql](https://github.com/dstroy0/reddo/actions/workflows/codeql.yml/badge.svg?branch=main)](https://github.com/dstroy0/reddo/actions/workflows/codeql.yml)
[![bounds](https://github.com/dstroy0/reddo/actions/workflows/bounds.yml/badge.svg?branch=main)](https://github.com/dstroy0/reddo/actions/workflows/bounds.yml)
[![docs](https://github.com/dstroy0/reddo/actions/workflows/docs.yml/badge.svg?branch=main)](https://github.com/dstroy0/reddo/actions/workflows/docs.yml)
[![Quality gate](https://sonarcloud.io/api/project_badges/measure?project=dstroy0_reddo&metric=alert_status)](https://sonarcloud.io/summary/new_code?id=dstroy0_reddo)
[![Coverage](https://sonarcloud.io/api/project_badges/measure?project=dstroy0_reddo&metric=coverage)](https://sonarcloud.io/summary/new_code?id=dstroy0_reddo)

reddo makes and plays 2D games. It has an engine of sprites, skeletons, physics and sound, an editor in a window of its
own, and a player.

![A room of a game in the Scene, with its lights and its shadows](docs/images/game_lights.png)

## Platforms

| System | Processor | Window |
|---|---|---|
| Windows | x86-64 | Win32 |
| Linux | x86-64 and ARM64, such as a Raspberry Pi 5 | X11 or Wayland |
| macOS | ARM64, Apple silicon | Cocoa |
| Web, for the web player alone | each one | a browser with WebGL, and WebAssembly with SIMD |

The editor, the player and the command line work on the first three. Each change of the code builds and runs its checks on
the four pairs of system and processor. A Mac with an Intel processor has no such check. On Linux the programs are static
and need no C library.

## The engine

reddo2d ([`includes/reddo/reddo2d/`](includes/reddo/reddo2d)) is a sprite engine for 2D games. Two
text files hold a game: one for its art and one for its logic. The two touch only through the names
of the regions of an atlas.

- **The skeleton.** A `.skeleton` file holds the art of one character or one scene: its bones, its
  slots, its skins, its constraints and its animations. Its words are the words of the Spine JSON
  format. [The skeleton](docs/reference/skeleton_format.md) gives each statement.
- **The game.** A `.game` file holds the logic of one game: its objects, their variables and their
  events. Its words are the words of GameMaker, and its maps are the maps of Tiled
  ([the game](docs/reference/game_format.md), with [arrays](docs/reference/game_variables.md#arrays-and-structs) for a
  party). A cutscene is a list of steps with waits between them,
  for [a story or a tutorial](docs/game/cutscenes.md). It talks with the player through texts, menus and numbers, and a replay throws [its dice](docs/game/events.md#recipes) again.
  It moves characters [from cell to cell](docs/game/walks.md), where they talk, open doors and
  [go to the next room](docs/reference/game_format.md#from-room-to-room), and it fades and tints [the screen](docs/reference/game_screen.md).
- **Physics** ([`includes/reddo/physics/`](includes/reddo/physics)). One fixed step moves the pose of
  a skeleton and the world of a game. The world moves in 16.16 fixed point. Thus the same inputs give
  the same places on each run. A ragdoll is points that joints link, and a joint can have limits.
- **The player** ([`ui/reddo_player/`](ui/reddo_player)),
  the program `reddo_player`, plays a `.game` in a window of its own. It records the inputs of a play,
  and it plays a record again.
- **The pixel studio** ([`ui/reddo_pixel/`](ui/reddo_pixel)), the program `rpx`, draws sprites with layers, frames,
  palettes and tilemaps. Its commands and keys have the names of Aseprite. It runs in a window, from the command line
  and from macros. [The pixel studio](docs/pixel/index.md) shows how to use it, and [Magic in a game](docs/pixel/magic_in_a_game.md)
  shows how to put your own person in the magic of its examples.
- **reddo sonus** ([`ui/reddo_music/`](ui/reddo_music)), the music studio and the program `rson`, plays a MIDI file into a WAV file.
  Its window has the layouts and the keys of Cubase, Nuendo and REAPER, with a keyboard that floats.
  It mixes a project with instruments, recordings, groups, sends and effects too, into a file or on your speakers. A MIDI keyboard plays it. Its sound module takes the messages of a Roland SC-55, and its sounds are your own recordings.
  [reddo sonus](docs/music/index.md) shows how to use it.
- **One file for a game.** `reddo package demo.game demo.exe` makes one program of the player, the game and each file that
  it plays with. It has the finished pages of each skeleton and the pixels of
  each image, in tiles that unpack on each processor.
  [One file for a game](docs/game/package.md) gives the word and the format.
- **The web player** ([`includes/reddo/web/`](includes/reddo/web)) plays a skeleton in a browser. It is the same
  engine as a module of WebAssembly, and it draws through WebGL. An export of HTML has it inside.

## Texts and version control

Each file that you make in reddo is a text of lines. That goes for the game, the skeletons, the sprites and the atlases,
and for the imports from other programs. An edit in the window changes the lines of that edit and no others. Git shows a
new key of an animation as one line, and it merges the work of two persons on one character.

Recorded play is a text too. `reddo_player demo.game --record fight.replay` writes a line for each input, and you can edit
those lines. The macros of the pixel studio have a line for each stroke. Thus the macros that you make to choreograph a
fight or to show a tutorial go into version control as code does. A review shows which press or which stroke moved.
[Version control](docs/game/version_control.md) gives examples.

## The window

reddo ([`ui/reddo/`](ui/reddo)) is the program with a window, for skeletons and for games. It has a Scene, a Hierarchy, an
Inspector, a Project and a Console, as the Unity editor has them. Play runs the game in the window. A press on an image in
the Scene selects its instance, and the gizmos move, turn and scale it.

![The example game Stick Fighter in the Scene, with the Hierarchy and the Inspector](docs/images/game_fighters.png)

A `.skeleton` file opens in **reddo2d**, the editor of skeletons, which works as the editor of Spine 4.3 does.

![A skeleton in setup mode, with a bone selected](docs/images/skeleton_setup.png)

- **Setup.** Bones, slots, regions, meshes with weights, paths, clips, skins, and the constraints IK, transform, path,
  physics and slider.
- **Animate.** The Dopesheet, the Graph, Auto Key, `Ghosting` and a Preview with tracks.
- **Look.** Rulers, name tags, colors in names, a list of problems with a Fix button, and the metrics of the skeleton.
- **Import.** Spine JSON and binary of the versions 3.5 to 5.0, and PSD files. A skeleton that you do not change goes
  [back to Spine bit for bit](docs/skeleton/spine_import.md#the-trip-back).
- **Maps.** TMX, TSX and TX files of Tiled go into [a map text](docs/reference/map_format.md), and back bit for bit. Its
  JSON files do too, and each form can go out as the other one.
- **Sprites.** Files of Aseprite go into [a sprite text](docs/reference/sprite_format.md), and back bit for bit.
- **GameMaker and LDtk.** Rooms, tilesets, sprites and levels go into [a text](docs/reference/engine_format.md), and back
  bit for bit. Levels and rooms go out as maps of Tiled, and a game reads them. Rooms and levels come back from
  Tiled with each byte that they had, or with what changed there. A map that begins in Tiled
  becomes a new room of GameMaker or a new project of LDtk.
- **DragonBones.** Skeletons with their animations and their images become
  [skeletons of reddo](docs/reference/dragonbones_format.md). The files go back bit for bit.
- **Atlases.** reddo reads the atlases of TexturePacker (JSON), Starling (XML), Cocos2d (`.plist`) and Phaser 4
  (`.pct`), and the sprite sheets of Aseprite. They go into [a text](docs/reference/atlas_format.md), and back bit for
  bit. The import also writes an atlas that a game plays from, with the animations of the file. A game draws the images
  that a packer turned upright.
- **Bitmap fonts.** The `.fnt` fonts of BMFont, as text, XML and binary, go into
  [a text](docs/reference/font_format.md), and back bit for bit. A game draws its texts with them, in their colors.
- **Godot.** Scenes (`.tscn`) and resources (`.tres`) of Godot 2, 3 and 4 go into
  [a text](docs/reference/godot_format.md), and back bit for bit. A game plays the animations of their sprites,
  those of an `AnimationPlayer` included, and the tile maps of Godot 3 and 4.
- **Defold.** Atlases, tile sources, collections, game objects and GUIs go into
  [a text](docs/reference/defold_format.md), and back bit for bit. The data of a component, a text inside a string in
  Defold, has lines of its own there. A game plays the atlases, the tile sources and the tile maps.
- **RPG Maker.** The maps, the tilesets and the database of RPG Maker MV and MZ go into
  [a text](docs/reference/rpgmaker_format.md), and back bit for bit. Each row of tiles has its own line there, and
  each command of an event has its own statement. So do
  the binary files of [RPG Maker XP, VX and VX Ace](docs/reference/rpgmaker_ruby.md), with the lines of their scripts,
  and those of [RPG Maker 2000 and 2003](docs/reference/rpgmaker_lcf.md). A game
  plays the maps of each of these versions, with their autotiles, their water and their passages. The tiles of XP draw in
  front of a character or behind it, by its row.
- **Ren'Py.** Scripts go into [a text](docs/reference/renpy_format.md), and back bit for bit. A game plays the images and
  the simple animations that a script names.
- **Moving images.** A GIF, an animated PNG or a file of Aseprite becomes
  [an animation of a game](docs/game/moving_images.md) with one command.
- **Images.** PNG, JPEG and WebP files, in the skeletons, the games and the web player.
- **Export.** Spine JSON and binary, and PNG, JPEG, WebP and PSD images. Moving images are GIF, APNG and WebP, and videos
  are AVI, MOV and WebM with an alpha and sound. AV1 gives the smallest files, in a WebM or an MP4, and
  MPEG-4 suits older players. The sound of an AVI can be AC-3. An HTML page plays the skeleton itself.
- **Pack.** A folder of images onto the PNG, JPG or WebP pages of a [texture atlas](docs/skeleton/texture_packer.md), and
  an atlas back into its images.

![A path with its knots and handles, and six bones that follow it](docs/images/path_edit.png)

![An animation in the Dopesheet, with `Ghosting` round the frame on show](docs/images/skeleton_dopesheet.png)

![The same animation in the Graph](docs/images/skeleton_graph.png)

## The command line

reddo works with no window too, for a build script:

| Word | Work |
|---|---|
| `reddo export` | the data, the images or the video of a skeleton, or of each skeleton in a folder |
| `reddo pack`, `reddo unpack` | a folder of images into an atlas, and an atlas back into its images |
| `reddo import` | a skeleton from each JSON, binary or PSD file |
| `reddo clean` | Clean Up of the animations of a skeleton file |
| `reddo bake` | the sheets of a skeleton or of a game |

[The command line](docs/reference/command_line.md) gives each option. An open window takes each command of the menus from
[another program](docs/window/door.md).

## Examples

| File | What it shows |
|---|---|
| [`examples/tutorial/robot.skeleton`](examples/tutorial/robot.skeleton) | the first skeleton of the manual |
| [`examples/tutorial/flag.skeleton`](examples/tutorial/flag.skeleton) | a mesh with weights, two skins and springs |
| [`examples/tutorial/snake.skeleton`](examples/tutorial/snake.skeleton) | bones on a path, an attachment key and an event |
| [`examples/tutorial/first.game`](examples/tutorial/first.game) | the first game of the manual |
| [`examples/tutorial/space.game`](examples/tutorial/space.game) | a [whole game, step by step](docs/game/space_game.md): a score, lives, an end and a new start |
| [`examples/tutorial/room.game`](examples/tutorial/room.game) | a room of Tiled with walls, lights and sounds |
| [`examples/door/reddo_door.py`](examples/door/reddo_door.py) | a script that gives commands to an [open window](docs/window/door.md) |
| [`examples/door/scene_to_music.py`](examples/door/scene_to_music.py) | a script that plays an animation and a [song](docs/music/index.md) together |
| [`examples/reddo2d/demo.game`](examples/reddo2d/demo.game) | Stick Fighter, a fight game with ragdolls. [Its keys and its six fighters](docs/game/stick_fighter.md) |
| [`examples/art`](examples/art) | wizards, familiars, beams, animals and plants drawn with the pixel studio, and [a game](examples/art/wizard_duel/duel.game) with them |

![Wizard's Watch, a game with art of the pixel studio](examples/art/wizard_duel/wizards_watch.gif)

![The intro of Stick Fighter: a chase through the rooms of a house](docs/images/fight_intro.png)

![Stick Fighter in the player: a cut in the floor blows up under a fighter](docs/images/fight_ray.png)

![The powers of the six fighters](docs/images/fight_powers.png)

## The manual

The manual is in [`docs/`](docs/index.md), and on the web at <https://dstroy0.github.io/reddo/>.

- [Install and build](docs/start/install.md), [your first skeleton](docs/start/first_skeleton.md) and
  [your first game](docs/start/first_game.md)
- [From Spine, Unity, GameMaker or Tiled](docs/start/coming_from.md)
- [The window](docs/window/index.md), [games](docs/game/index.md) and [skeletons](docs/skeleton/index.md)
- [Hotkeys and commands](docs/reference/hotkeys.md)

## Build

[Install and build](docs/start/install.md) gives what the build needs.

```sh
git clone --recurse-submodules https://github.com/dstroy0/reddo.git
ui/reddo/build.sh                                               # reddo, into build/cli/<target>/
ui/reddo_player/build.sh                                        # reddo_player, into build/cli/<target>/
ui/reddo_pixel/build.sh                                         # rpx, into build/cli/<target>/
ui/reddo_music/build.sh                                         # rson, into build/cli/<target>/
build/cli/<target>/reddo examples/reddo2d/raze.skeleton         # a skeleton in the editor
build/cli/<target>/reddo_player examples/reddo2d/demo.game      # the demo game
build/cli/<target>/reddo package examples/reddo2d/demo.game stick_fighter    # the demo game as one program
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
python utils/test/harness.py reddo2d pixel     # the sprites and the tools of the pixel studio
python utils/test/harness.py reddo2d studio    # the pixel studio, whose macros draw the art of the demo
python utils/test/harness.py reddo2d studio window   # its window, driven on the display
python utils/test/harness.py reddo2d audio     # the sound
python utils/test/harness.py reddo2d music     # the music studio
python utils/test/harness.py reddo2d music window    # its window, driven on the display
python utils/test/harness.py reddo2d web       # the web player, which needs node
```

The names of checks after a command run those checks alone. The variable `REDDO_SANITIZE` with `address` or `undefined`
builds the checks with that sanitizer.

`python utils/test/harness.py window look <file>` opens a file in reddo, does presses and keys there, and writes a picture
of the window. The pictures of the manual come from it.

## Licensing

Reddo is free to use under the AGPL, always. A game for consumers takes the AGPL with the game exception, and can keep its own code closed. A game with loot boxes, gambling or predatory engagement tactics does not get the exception. The exception reaches no other use. The commercial contract and the educator's license each bind the signer to each condition of use. [Licensing](docs/licensing.md) says which one governs a use.

**Author:** dstroy0 (Douglas Quigg) <dquigg123@gmail.com>
