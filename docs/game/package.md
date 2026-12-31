# One file for a game

`reddo package` makes one file of a game and of all that it plays with. The file is a program that a person starts, or a
pack that `reddo_player` opens.

```sh
reddo package demo.game demo.exe
reddo package demo.game demo.pack
```

A person needs no other file and installs nothing.

## Make a program

1. Build `reddo` and `reddo_player`. The two stand in one folder.
2. Play the game with `reddo_player demo.game`, and see that it does what you want.
3. Run `reddo package demo.game demo.exe`. On Linux and macOS the name has no `.exe`.
4. Start `demo.exe`. Move it to another folder first, to see that it needs no other file.

The program is a copy of the player with the pack behind it. On Windows it opens no console window. It takes the options
of the player: `demo.exe --record fight.replay`.

`reddo package` plays no game to the end. It loads the game as the player does, and it takes each file that the load
opens. Thus a file that the game does not name stays out. A game that does not load gives its line and its reason, and
the word makes no file.

| Option | What it does |
|---|---|
| `--player <program>` | takes that player in place of the one beside `reddo` |
| `--scales <n>[,<n>]...` | puts the pictures of those scales of the window into the pack |

## Make a program for another system

The pack is the same on each system, and the player is not. Build `reddo_player` on the other system, or take it from
there, and give its path:

```sh
reddo package demo.game demo --player linux/reddo_player
```

A program of macOS has a signature, and a program with other bytes behind it cannot have one. For a player of macOS,
`reddo package` thus makes two files: `demo`, a copy of the player, and `demo.pack`. Keep the two in one folder. Then sign
`demo`, as macOS asks for each program.

## Scales

A window shows the game at a whole scale of its view. A skeleton with pictures bakes at that scale, and an SVG paints at
it. That work takes most of the time that a game needs to start. A pack has the result, and the player reads it.

With no `--scales`, the pack has the scale 1, and those of three monitors: 1920 by 1080, 2560 by 1440 and 3840 by 2160
pixels. For each monitor it has the scale of the window as it opens, of the window at its largest, and of the whole
screen. At another scale the game plays the same. The player then bakes from the
source files, which the pack has too.

Fewer scales make a smaller file. `--scales 1,4` has two.

## What is in a pack

| Part | What the pack has |
|---|---|
| a skeleton | its atlas and its pages, finished, at each scale. The `.skeleton` and its images too, for the other scales |
| an SVG image | its pixels at each scale, and the `.svg` |
| a PNG image of the game | its pixels, and not the `.png` |
| a map, a sound, the font with the images of a bitmap font, the `.game` | the file |

The pixels have their colors multiplied by their alpha, as the draw takes them.

A pack keeps your source files. A person who knows this format can read them. Do not put a file into a game that no other
person may see.

## The format

The file is a list of entries. An entry is a file, a table or an image. Its bytes lie in blocks:

- A block of an image is a tile of 64 by 64 pixels. A tile at the right or at the bottom can be smaller.
- A block of a file or a table is 64 KiB. The last one can be smaller.

Each block packs alone, as one block of LZ4. A block of one color has that color in its head and no bytes. A block that
LZ4 does not make smaller stays as it is. Thus the player unpacks the blocks of a large image on each processor at the
same time. A damaged block does not change the others.

| Head of a block, 32 bytes | Bytes |
|---|---|
| the place of its packed bytes, from the start of the pack | 8 |
| the count of its packed bytes | 4 |
| the CRC-32 of its packed bytes | 4 |
| the count of its whole bytes | 4 |
| the color of a block of one color | 4 |
| the tile across, and the tile down | 2 and 2 |
| the codec: 0 for the bytes as they are, 1 for one color, 2 for LZ4 | 4 |

The entries come after the blocks, in the order of their names, 64 bytes each. The names come after the entries. The last
64 bytes of the file are the end of the pack, and they give the place of the rest. Thus a pack can stand behind a program.
Each number has its least significant byte first.

A pack has a version. A player of another version does not open it, and you make the pack again.

## When something is wrong

| What you see | What to do |
|---|---|
| `... is no program` | build `reddo_player` beside `reddo`, or give a player with `--player` |
| `... is a file with no game in it` | the name of the package is that of another file. Give another name |
| `... is past its range`, with the path of an image or a sound | the game names the file from the root of a drive. Name it from the folder of the game |
| `demo.pack: a file does not read` | the file is damaged, or its version is not that of the player. Make it again |
