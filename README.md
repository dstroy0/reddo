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
  format. [The skeleton](docs/reference/skeleton_format.md) gives each statement.
- **The game.** A `.game` file holds the logic of one game: its objects, their variables and their
  events. Its words are the words of GameMaker, and its maps are the maps of Tiled.
  [The game](docs/reference/game_format.md) gives each statement.
- **Physics** ([`includes/reddo/physics/`](includes/reddo/physics)). One fixed step moves the pose of
  a skeleton and the world of a game. The world moves in 16.16 fixed point. Thus the same inputs give
  the same places on each run. A ragdoll is points that joints link, and a joint can have limits.
- **The player** ([`ui/reddo_player/`](ui/reddo_player)),
  the program `reddo_player`, plays a `.game` in a window of its own. It records the inputs of a play,
  and it plays a record again.
- **The web player** ([`includes/reddo/web/`](includes/reddo/web)) plays a skeleton in a browser. It is the same
  engine as a module of WebAssembly, and it draws through WebGL. An export of HTML has it inside.

## The window

reddo ([`ui/reddo/`](ui/reddo)) is the program with a window, for skeletons and for games. It has a Scene, a Hierarchy, an
Inspector, a Project and a Console, as the Unity editor has them. Play runs the game in the window.

![The example game Stick Fighter in the Scene, with the Hierarchy and the Inspector](docs/images/game_fighters.png)

A `.skeleton` file opens in **reddo2d**, the editor of skeletons, which works as the editor of Spine 4.3 does.

![A skeleton in setup mode, with a bone selected](docs/images/skeleton_setup.png)

- **Setup.** Bones, slots, regions, meshes with weights, paths, clips, skins, and the constraints IK, transform, path,
  physics and slider.
- **Animate.** The Dopesheet, the Graph, Auto Key, `Ghosting` and a Preview with tracks.
- **Import.** Spine JSON and binary of the versions 3.5 to 4.3, and PSD files.
- **Export.** Spine JSON and binary, GIF, APNG, PNG, JPEG, PSD, AVI, MOV, and an HTML page that plays the skeleton.

![An animation in the Dopesheet, with `Ghosting` round the frame on show](docs/images/skeleton_dopesheet.png)

![The same animation in the Graph](docs/images/skeleton_graph.png)

## The manual

The manual is in [`docs/`](docs/index.md), and on the web at <https://dstroy0.github.io/reddo/>.

- [Install and build](docs/start/install.md), [your first skeleton](docs/start/first_skeleton.md) and
  [your first game](docs/start/first_game.md)
- [From Spine, Unity, GameMaker or Tiled](docs/start/coming_from.md)
- [The window](docs/window/index.md), [games](docs/game/index.md) and [skeletons](docs/skeleton/index.md)
- [The command line](docs/reference/command_line.md)

## Build

[Install and build](docs/start/install.md) gives what the build needs.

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
