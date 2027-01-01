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
| Defold | 1809 of 1809 | proved |
| RPG Maker MV and MZ | 203 of 203 | proved. No text has a statement `blank` |
| RPG Maker XP, VX and VX Ace | 248 of 248 | proved. Each of the 2385 packed scripts has its lines, copies included, and no setting of zlib is unknown. 60 of them are of VX |
| RPG Maker 2000 and 2003 | 169 of 169 | proved. Most of them are the test games of EasyRPG |
| Ren'Py | 916 of 916 | proved, on Ren'Py itself and on 13 public games |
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
| Godot, scenes and resources with animations or grids of frames in a project | 62 of 62 | 1592 |
| Defold, atlases and tile sources in a project with their images | 134 of 134 | 2098 |
| Defold, tile maps in a project with their image | 5 of 5 | 2959 cells, each with the corners of its tile |
| RPG Maker MV and MZ, maps in a project with their images | 93 of 93 | the picture, the passage and the events of each cell, with the shapes of the script of the project |
| RPG Maker XP and VX Ace, maps in a project with their images | 53 of 53 | 39 of XP and 14 of VX Ace, each cell as above, with the shapes of the sources of mkxp. Each tile of XP with a priority sorts at the row that mkxp gives it. The 48 shapes of a table and its edge are those of mkxp |
| RPG Maker 2000 and 2003, maps in a project with their chipset | 160 of 160 | 157 of the test games of EasyRPG and 3 of a game, each cell as above, with the shapes of the source of EasyRPG |
| RPG Maker VX, maps in a project with their images | 33 of 33 | one game with 89 edges of tables, whose other 22 maps have no tile. Its shadows go by the rule of the manual of VX |
| RPG Maker 2000 to VX Ace, the same maps with their images in a run-time package | 246 of 246 | each map and image is that of the project with its own images, byte for byte. The package is a copy of those images, as no RTP is in the public files |
| Godot 3 and 4, scenes with tiles in a project | 41 of 41 | 23608 cells and 449 tiles, each at its place with its pixels. 12 of the scenes have no map, as they have no cell or their layers stay out |
| Ren'Py, scripts with images that are there | 5 of 5 | 39. None of them has an animation, which the test program covers |

### The frames of moving images

`harness.py reddo2d frames <folder>` puts each region of the `.atlas` back into its whole image. It compares each pixel with
the frames that the suite gives, and for an animated PNG with a reader in Python.

| Files | The same | Settles |
|---|---|---|
| the GIF test suite of pygif | 72 of 75, with 119 frames | the others are a file with no image and two with a side of 65535 pixels, which reddo refuses |
| the animated PNG files of the web platform tests | 35 of 35, with 201 frames | proved |

The suite found a fault of the reader: a GIF with LZW codes that begin at more than 9 bits gave wrong pixels. The reader takes
them up to the 12 bits of the format.

### The pose of a skeleton

| What | Result | Settles |
|---|---|---|
| the turns and the angles from known points of the circle, in place of a sine and a root for each | 77 µs to 44 µs for a pose | measured, the code has it |

### The music of a game

`harness.py reddo2d sounds` writes a game of 60 s with one steady tone of 440 Hz and gives the time of each change. The
player ran it on a Raspberry Pi with Linux. The output went through PipeWire into a record of 48000 samples in a second,
with 32 bits for each. It is one run, and no person listened to it.

| What | Result | Settles |
|---|---|---|
| the ends of the loop, one each 0.25 s, in five steady parts from 4 to 7 s long | the phase is 0.00000 turns off a straight line, and no sample leaves the sine by more than 0.0002 | measured, no jump |
| four changes of the volume over 2 s, with a new gain each 32 samples | 0.00001 at most off a straight line, and the same 0.0002 from sample to sample | measured, no step shows in the wave |
| the levels | 0.4000, 0.2000, 0.4000, and 0.4000 for the jingle, as the game asks | measured |
| a jingle that pauses the music | no silence at its start. At its end 238 samples are below 0.0002, where the music fades in from nothing | measured, no hole |
| a second sound at half its pitch | a steady sum of 0.554. A sample leaves the wave by 0.0007 at most, against 0.00002 elsewhere | measured. The cause is not known. It can be the straight line between two samples |
| the time of each change | within 11 ms of the time that the harness gives | measured |
| the work of the processor | 0.26 s in 60.5 s, which is 0.4 % of one core | measured. The mixer is not what loads the Pi in `demo.game`, which took 65 % |

`demo.game` on the same Pi has 3130 samples past the top of 16 bits in one minute, 65 ms in all. Its volumes were too high
where hits come together. The next table has the fix.

### The volume of the examples

`game_volume_test` plays each game by itself for a minute, with no key and no device. It mixes the sounds at a quarter of their
strength and counts the frames whose sum goes past 16 bits. Then it mixes the same sounds 64 more times, with each step up to one
step late by chance, as a real clock has them.

| Game | Volume in the line of each sound | Steps at even times | Steps at 64 other times | Settles |
|---|---|---|---|---|
| `demo.game`, 103 sounds | 1 | 3316 frames past the top, a peak of 238 % | not measured | measured, too loud |
| | 0.4 | 0 frames, a peak of 95 % | 69 frames, a peak of 116 % | refuted. Two recordings on a Raspberry Pi had 36 samples at the top and none |
| | 0.33 | 0 frames | 0 frames, a peak of 96 % | measured |
| `duel.game`, 17 sounds | 1 | 5 frames, a peak of 109 % | not measured | measured, too loud |
| | 0.8 | 0 frames, a peak of 87 % | 6 frames, a peak of 108 % | refuted |
| | 0.7 | 0 frames | 0 frames, a peak of 94 % | measured |

One run with even steps is not enough to choose a volume. The sum of two sounds depends on the moment that each one starts. A fight
with more hits at once than this minute has can still go higher.

### The events of RPG Maker

A count over 114 files of public projects of MV and MZ found 778 pages and 5072 commands.
[The table of the events](rpgmaker_events.md) has the count of each command.

| What | Result | Settles |
|---|---|---|
| Action Button among the triggers | 486 of 778 | it comes first in the work |
| commands of a script or a plugin | 11 and 112, with 50 lines that go on | open. The script reference has the meaning of each call, and rules can thus give each one its action |
| conditions on a self switch, among all conditions | 108 of 193 | a variable of an instance must outlast its room |

### The events as a game

`harness.py reddo2d events <folder>` puts each map of MV and MZ with its common events through the ruleset. The lines must be
a game that reads. The run does not play them.

| State of the ruleset | Maps that read | Lines | Notes |
|---|---|---|---|
| blocks from `begin` to `end` | 95 of 96 | 25620 | 745 |
| a menu takes its cancel as the script does | 96 of 96 | 25619 | 745 |
| the marks of a text and the calls of a script by regular expressions | 96 of 96 | 25642 | 745 |
| the colors of a text, and the calls of the script reference | 96 of 96 | 25864 | 518 |
| the commands of plugins as steps of a cutscene | 96 of 96 | 26078 | 308 |
| each statement of a script that is no call goes into the `.supp` | 96 of 96 | 26078 | 295 |
| the gold, the things, the timer, the word of the money, and the image of a tile | 96 of 96 | 26445 | 70 |
| the party as an array | 96 of 96 | 26468 | 61 |
| the actors and the classes as arrays | 96 of 96 | 28193 | 54 |
| a text as the value of a variable, and the names of the actors | 96 of 96 | 28472 | 53 |
| the items, the weapons, the armors and the states as arrays, and the equipment | 96 of 96 | 39066 | 53 |

Each note is a thing that the import loses. Of the 53, the colors by a number are 14, the balloons 11 and the battles 5.

### The feet of the fighters

`demo_test` takes the way across of the ball of the foot that stands, and the way of the body, in each step on the floor.

| Movement | Body, pixels a step | Foot that stands, pixels a step |
|---|---|---|
| the run of the intro | 3.55 | 0.58 |
| the run ahead in the fight | 1.26 | 0.21 |
| the walk back in the fight | 0.86 | 0.19 |

The animation `stride` has its feet in one place, and a body that goes across in it slides at its whole speed. An animation
that ends gives way to `idle`, and a run longer than the animation then goes on in `idle`. The variable `runs` keeps the run.
