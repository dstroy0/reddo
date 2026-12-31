# Release notes

## 0.1.0

The first release of reddo. Each archive has three programs.

- `reddo` is the editor of skeletons and games, with a command line.
- `reddo_player` plays a game in a window of its own.
- `rpx` is the pixel studio. It draws sprites with layers, frames, palettes and tilemaps.

reddo reads and writes the files of Spine, Tiled, LDtk, GameMaker, Godot, DragonBones and Aseprite. It also takes the
atlases of the common packers and the fonts of BMFont. A GIF or an animated PNG becomes an animation of a game with one
import. The manual is at <https://dstroy0.github.io/reddo/>.

The archives are for Windows on x86-64, Linux on x86-64 and ARM64, and macOS on Apple silicon. On Linux the programs need
no C library.

The programs have no signature of Microsoft or Apple. Windows and macOS can warn at the first start.

The pixel studio does not have each part of Aseprite yet. It does not run scripts of Lua. It also has no
color profiles, and a pen draws without its pressure.
