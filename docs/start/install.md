# Install and build

## What you need

- Clang, CMake and Ninja.
- A shell. On Windows the shell of Git runs the scripts.
- For the web player, the target WebAssembly of Clang and `wasm-ld` of LLVM. Where one of them is not there, the build
  goes on, and the program then refuses an export of HTML.

reddo builds on Windows, on Linux and on macOS.

## Build

1. Get the repository with its submodules.
2. Build reddo, the editor.
3. Build reddo_player, which plays a game.

```sh
git clone --recurse-submodules https://github.com/dstroy0/reddo.git
cd reddo
ui/reddo/build.sh
ui/reddo_player/build.sh
```

The programs go into `build/cli/<target>/`, where `<target>` is the name that Clang gives your system. For example, it is
`x86_64-pc-windows-msvc` on Windows.

## The icon on Linux

A taskbar of Linux takes the icon of a window from the entry of its program. This script gives reddo its entry:

```sh
utils/tools/desktop_entry.sh
```

The entry goes into `~/.local/share`, and it starts the reddo of your build. To take it away, add `--remove`.

## Start

```sh
build/cli/<target>/reddo examples/reddo2d/raze.skeleton         # a skeleton in the editor
build/cli/<target>/reddo examples/reddo2d/demo.game             # a game in the editor
build/cli/<target>/reddo_player examples/reddo2d/demo.game      # the same game in the player
build/cli/<target>/reddo --help                                 # the words of the command line
```

The path goes from the top of the tree, the folder where you start reddo. To use a different top, put its path in the
variable `TABVLA_ROOT`.

## The examples

| File | What it shows |
|---|---|
| `examples/tutorial/robot.skeleton` | the skeleton of [your first skeleton](first_skeleton.md) |
| `examples/tutorial/first.game` | the game of [your first game](first_game.md) |
| `examples/tutorial/room.game` | a room of Tiled with walls, a guard, lights and sounds |
| `examples/tutorial/flag.skeleton` | a mesh with weights, two skins, springs and an event |
| `examples/tutorial/snake.skeleton` | six bones on a path, an attachment key and an event |
| `examples/reddo2d/raze.skeleton` | a fighter of strokes and small images, with IK and many animations |
| `examples/reddo2d/demo.game` | Stick Fighter, a fight game for two players with ragdolls |
| `examples/reddo2d/lights.game` | a room with lights, shadows, normal maps and a map of Tiled |

## Next

Make [your first skeleton](first_skeleton.md), then use it in [your first game](first_game.md).
