# Ledger

**Purpose:** Each measurement in the order of the runs, with the samples, the number, and what it settles.

**Scope:** Runs of the engine and of its imports and exports. A run over files of another program goes over public files,
and a file with the same bytes as one before it goes one time.

## 2026-12-31

### The trip there and back

`harness.py reddo2d <program> <folder>` imports each file, exports its text, and compares the two files byte by byte.

| Files | The same | Settles |
|---|---|---|
| Spine 3.5 | 56 of 56 | proved |
| Spine 3.6 | 57 of 57 | proved |
| Spine 3.7 | 61 of 61 | proved |
| Spine 3.8 | 82 of 82 | proved |
| Spine 4.0 | 68 of 68 | proved |
| Spine 4.1 | 93 of 93 | proved |
| Spine 4.2 | 81 of 81 | proved |
| Spine 4.3 | 131 of 131 | proved |
| Spine 5.0, a beta | 169 of 188 | open: 19 files refuse or differ. The build plan has them as S1 |
| Tiled, XML | 93 of 93 | proved |
| Tiled, JSON | 79 of 79 | proved |
| LDtk | 66 of 66 | proved |
| DragonBones | 136 of 136 | proved |
| Aseprite | 20 of 20 | proved |
| JSON atlases | 112 of 112 | proved |
| Starling atlases | 65 of 65 | proved |
| Cocos2d atlases | 116 of 116 | proved |
| Phaser 4 atlases | 4 of 4 | proved, on a small set |
| BMFont | 490 of 494 | the four others are damaged files, and reddo refuses them |
| Godot, `format=1` | 103 of 103 | proved |
| Godot, `format=2` | 429 of 429 | proved |
| Godot, `format=3` | 1007 of 1007 | proved |
| Godot, `format=4` | 16 of 16 | proved |
| GameMaker, the public projects | 6698 of 6698 | proved |
| GameMaker, its samples | 591 of 591 | proved |
| GameMaker, its tests | 313 of 313 | proved |

### The blanks of Godot

A text of Godot has a statement for each blank that is not that of its ruleset. The count goes over the 1722 files of ten
public projects, copies included.

| Rulesets | Statements `blank` | Settles |
|---|---|---|
| four, with one count of line ends after each section | 2611 | the brackets in the head of a section, and the first section, need rules of their own |
| five, with those rules | 125 | measured. No file of Godot 4 needs such a statement |

### The atlases for a game

`harness.py reddo2d playable <folder>` reads the file and the `.atlas` in Python, apart from the code of reddo. It
compares each region: its box, its offsets, its turn, its origin, its index and its time.

| Files | The same | Regions |
|---|---|---|
| Starling | 65 of 65 | 4107 |
| Phaser 4 | 4 of 4 | 181 |
| Godot, scenes and resources with animations in a project | 24 of 24 | 729 |

### The pose of a skeleton

| What | Result | Settles |
|---|---|---|
| the turns and the angles from known points of the circle, in place of a sine and a root for each | 77 µs to 44 µs for a pose | measured, the code has it |
