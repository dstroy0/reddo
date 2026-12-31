# Version control

Each file that you make in reddo is a text of lines. Git and the other version control systems work with it as they work
with code. You see each change, two persons can work on one file, and an old version comes back whole.

| File | What it holds |
|---|---|
| `.game` | the objects, the events and the rooms of a game |
| `.skeleton` | the bones, the skins and the animations of a character |
| `.atlas` | the regions of the images |
| `.replay` | the inputs of a play, step by step |
| `.rpx` | a sprite of the [pixel studio](../pixel/index.md), with its layers and its frames |
| `.macro` | the steps of a drawing in the pixel studio |
| `.map`, `.tileset`, `.sprite`, `.textureatlas`, `.font`, `.scene` and the other texts of an import | the file of another program |

Images and sounds stay the files that they are.

## A change is a line

A key of an animation is a line, and so is a rule of a game. An edit in the window changes the lines of that edit and no
others. A review then shows the work itself:

```diff
 time 0.333 curve stepped
-hero.arm.left.rotate(deg 20)
+hero.arm.left.rotate(deg 35)
```

Two persons can change two animations of one character. Their changes are at different lines, and a merge takes both. A
save writes the text alone. No file has a time, a number of the build or a path of your machine in it.

## Files of other programs

A binary file of Aseprite or a long line of JSON shows no useful difference in a review. Import it, and put its text beside
it. The text of [a sprite](../reference/sprite_format.md) or of [a room](../reference/engine_format.md) has a line for each
part. An export gives the file back with each of its bytes.

## Recorded play

`reddo_player demo.game --record fight.replay` writes each input of a play as a line. Such a record is a macro of a
game. It has the moves of a fight, the walk through a room for a tutorial, or the steps that show a fault.

```
replay demo
0 key Right pressed
42 key Z pressed
45 key Z released
60 key Right released
```

The number is the step of the game. Change it, and the press comes earlier or later. Add a line, and the play has one
more move. A review shows which press moved, as it shows a line of code:

```diff
-42 key Z pressed
+38 key Z pressed
```

[The player](player.md) plays the record with `--replay`. A game steps the same way on each machine, and the same record
gives the same play.

A record also has the digest of the world after each step. The play stops at the first step whose digest differs, and
thus a record tells you which edit of the rules gave another play. After a change of the inputs by hand, delete the lines
`digest` from that step on. A step with no digest goes on with no check.

## Macros of a drawing

The pixel studio plays [macros](../pixel/index.md#macros) too, with a command on each line. `macro-record` writes one while you
draw, and you can write one by hand. A macro shows a person how a sprite comes to be, stroke by stroke. A review of it
shows which stroke changed:

```diff
 foreground-color f0eee8
-use-tool 3 7 6 7
+use-tool 3 6 6 6
```

## What to keep out

Keep the output of `reddo package`, `reddo export` and `reddo bake` out of the repository, as you keep out a program that a
compiler makes. Each of them comes from the texts again.
