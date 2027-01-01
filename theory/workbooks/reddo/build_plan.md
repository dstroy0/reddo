# The build plan

**Purpose:** What is open in reddo, in the order of the work. An item leaves this list when the [ledger](ledger.md) has its run.

**Statuses:** those of the [README](README.md). `open` means that nothing of it is there yet.

## Formats of other programs

| Item | What it is | Status |
|---|---|---|
| F1 | a tileset of Tiled as a tileset of GameMaker | open |
| F2 | GIF and APNG files as a sequence of a skeleton | open |
| F3 | OpenRaster and Krita files as images | open |
| F4 | a `.skeleton` out as a file of DragonBones | open |
| F5 | `.world` files of Tiled | open |
| F6 | `animations` of a `.plist` atlas of Cocos2d as animations of the `.atlas` | open |
| F7 | the layers of Godot with a second grid, and those whose tile set is in the scene that a scene inherits | open |
| F8 | the frames of a sprite of Godot with `hframes` and `vframes`, in the `.atlas` | open |
| F9 | `project.godot` and values with a comment inside them | open |
| F10 | DDS and TGA images as the pages of a bitmap font | open |
| F11 | a collection of Defold as a room that a game plays | open |
| F12 | the texts of RPG Maker 2000 and 2003 as readable characters, for a named encoding | open |
| F19 | the commands of the events of RPG Maker in a game, as cutscenes that each game can have. Its parts are C1 to C7 | open |
| F20 | the names of the images of the RTP of RPG Maker 2000 and 2003 in the other languages of the package | open |

## Cutscenes

A cutscene is a list of steps in a `.game` that run one after another. A step is a rule with no event. Thus each action
and each condition of a rule works in a cutscene, and there is one code for both.

| Item | What it is | Status |
|---|---|---|
| C1 | `cutscene`, its start, its waits, its branches, its loops and its calls | open |
| C2 | texts in a window, choices and the input of a number | open |
| C3 | the moves of a character from cell to cell, with its routes | open |
| C4 | fades, tints, flashes and shakes of the screen, and pictures | open |
| C5 | music and the sounds of a place, with their fades | open |
| C6 | the events of RPG Maker as cutscenes, with their pages and what starts them | open |
| C7 | the party, the items, the shops, the battles and the menus that commands open | open |

## Spine

| Item | What it is | Status |
|---|---|---|
| S1 | the shapes, the groups, the scissors and the range constraints of Spine 5.0 in the pose and in the editor | open |
| S2 | the words `info`, `--last-export-settings` and `--clean-all` of the command line, and Selection in the Export dialog | open |

## Speed

| Item | What it is | Status |
|---|---|---|
| V1 | the turns of a chain of bones added as whole numbers, and rounded once at the bone | theory |
| V2 | the values between two keys as whole numbers | theory |

A change of V1 or V2 needs both times and the count of the pixels that differ. It goes in where the time gets better.

## Play

| Item | What it is | Status |
|---|---|---|
| P1 | a game that starts a record of inputs by itself, for a tutorial or an intro. The player plays one from its command line today | open |

## The manual

| Item | What it is | Status |
|---|---|---|
| M1 | longer pages for the import from Spine, the Preview, the commands, `Ghosting`, sounds, events, the Console and the projects | open |
