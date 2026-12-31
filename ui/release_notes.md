# Release notes

## 0.1.1

On Windows, `reddo_player` of 0.1.0 opened no window for a game with a large view, such as 960 by 540 on a monitor of
1920 by 1080. The game ran out of sight. This release shows it: a window smaller than the view shows the view made
smaller.

New in the imports:

- The files of the editor of Defold go into a text and back bit for bit. A game plays its atlases, its tile sources and
  its tile maps.
- The files of RPG Maker go into a text and back bit for bit: 2000, 2003, XP, VX, VX Ace, MV and MZ. A game plays the
  maps of MV and MZ. The files of VX had no test on a real game, as we found none that is public.
- The scripts of Ren'Py go into a text and back bit for bit, and a game plays their images.

New in the pixel studio:

- A macro opens as a tutorial. A panel beside the canvas has the notes and the commands of each step.
- A long macro over many layers and frames takes much less memory, and a macro has no limit of 1 MB.

The Linux archives are 6 MB in place of 44 MB, as the programs come without their debug tables.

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
