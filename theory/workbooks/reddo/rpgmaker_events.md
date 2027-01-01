# The events of RPG Maker

**Purpose:** Each command, trigger and setting of an event of RPG Maker, with what a `.game` has for it. The items C4, C6 and
C7 of the [build plan](build_plan.md) end when no line here is `open`.

**Scope:** The events of MV and MZ. Those of XP, VX and VX Ace have most of the same codes, and 2000 and 2003 have codes of
their own.

**Statuses:** those of the [README](README.md). `built` tells that a `.game` has the action. It does not tell that the
import writes it: that is C6, and it is `open` for each line.

## Sources

| Source | What it settles |
|---|---|
| the official manual of MZ, its pages Map Event Settings, Event Commands and those of each group | what a command does for the person who uses it |
| `rmmz_objects.js`, the script that each game of MZ carries | the order, the numbers and the steps that the manual leaves out |
| 114 files of public projects of MV and MZ, with 778 pages and 5072 commands | how often a game uses each one |

The manual says what a trigger is. The script alone says these things:

- The action button looks at the cell of the player first, for the events below or above the characters.
- It then looks at the cell in front, for the events of the same priority. Over a counter it looks one cell farther.
- A step onto an event starts it where the event is below or above the characters. A closed way starts one of the same
  priority.
- The last page whose conditions hold counts. A condition on a variable holds from its number up. The manual asks for a
  value above it.

## What starts an event

| Trigger | Pages | What a `.game` needs for it | Status |
|---|---|---|---|
| Action Button, 0 | 486 | an event for a walker that uses the thing in front of it | open |
| Player Touch, 1 | 99 | an event for a closed way, and one for the end of a step | open |
| Event Touch, 2 | 22 | the same two, from the side of the other walker | open |
| Autorun, 3 | 73 | `step.<object>` with `cutscene.start` | built |
| Parallel, 4 | 98 | `step.<object>` with a cutscene of each instance | built |

## The settings of a page

| Setting | Pages | In a `.game` | Status |
|---|---|---|---|
| condition on a self switch | 108 | a variable of the instance | built |
| condition on a switch | 64, and 6 with a second one | a global variable | built |
| condition on a variable | 12 | a global variable. A `.game` has `above` and `below`, and no word for "from this number up" | open |
| condition on an actor or an item | 3 | the party, C7 | open |
| movement: Fixed, Random, Approach, Custom | 763, 5, 3, 7 | `move(random)`, `move(toward <object>)` and a cutscene with the route | built |
| speed and frequency | each | `move_speed`, and `wait` between two walks | built |
| walking, stepping, direction fix, through | each | `walk_animation`, `step_animation`, `direction_fix`, `solid` | built |
| priority: below, same, above | 235, 524, 19 | `solid` and `depth` | built |

## The commands

The count is that of the public files. A command with no count is in none of them, and it stays on the list.

### Messages and flow

| Command | Code | Count | In a `.game` | Status |
|---|---|---|---|---|
| Show Text | 101, 401 | 461, 944 | `text`, with a name and a face | built |
| Show Choices | 102, 402, 403, 404 | 38, 82, 0, 38 | `menu` | built |
| Input Number | 103 | 0 | `input_number` | built |
| Select Item | 104 | 0 | the items, C7 | open |
| Show Scrolling Text | 105, 405 | 3, 65 | a text that moves up the screen | open |
| Conditional Branch | 111, 411, 412 | 104, 11, 104 | `if` and `else`. The 104 test a switch 81 times, a variable 9, the side of a character 8 times, the gold 1, an item 3, a script 1, and a self switch 1 | open for the gold, the items and the script |
| Loop, Break Loop | 112, 113, 413 | 2, 2, 2 | `while` and `break` | built |
| Exit Event Processing | 115 | 0 | `exit` | built |
| Common Event | 117 | 0 | `cutscene.call` | built |
| Label, Jump to Label | 118, 119 | 1, 1 | `label` and `goto` | built |
| Comment | 108, 408 | 46, 0 | a comment of the text | built |

### Game progression

| Command | Code | Count | In a `.game` | Status |
|---|---|---|---|---|
| Control Switches | 121 | 75 | `set` of a global variable, for each one of a range | built |
| Control Variables | 122 | 26 | `set` and `add` of a global variable. The 26 are 12 sets and 14 sums, 24 of a constant and 2 of a random number | open for divide, modulo and the random number |
| Control Self Switch | 123 | 119 | `set` of a variable of the instance. It must outlast the room | open |
| Control Timer | 124 | 0 | a timer on the screen | open |

### Movement and characters

| Command | Code | Count | In a `.game` | Status |
|---|---|---|---|---|
| Transfer Player | 201 | 159 | `room.goto`, with a place and a side for the player | open |
| Set Vehicle Location, Get on/off Vehicle | 202, 206 | 0, 0 | vehicles | open |
| Set Event Location | 203 | 0 | `set` of `x` and `y` | built |
| Scroll Map | 204 | 1 | a view that moves over a time | open |
| Set Movement Route | 205, 505 | 197, 800 | `move`, `turn`, `jump`, `wait` and the variables of a walker | built |
| Change Transparency | 211 | 8 | `visible` | built |
| Show Animation | 212 | 3 | an animation of the database over a character | open |
| Show Balloon Icon | 213 | 11 | a balloon over a character | open |
| Erase Event | 214 | 1 | `destroy` | built |
| Change Player Followers, Gather Followers | 216, 217 | 0, 0 | characters that go behind the player | open |

### The screen, pictures, sound and time

| Command | Code | Count | In a `.game` | Status |
|---|---|---|---|---|
| Fadeout, Fadein, Tint, Flash, Shake | 221 to 225 | 12, 9, 3, 14, 14 | `screen.fade_out`, `fade_in`, `tint`, `flash`, `shake` | built |
| Wait | 230 | 21 | `wait` | built |
| Show, Move, Rotate, Tint, Erase Picture | 231 to 235 | 16, 16, 0, 0, 1 | `picture.<n>` with `show`, `move`, `turn`, `tint` and `erase` | built |
| Set Weather Effect | 236 | 23 | `screen.weather` | built |
| Play, Fadeout, Save, Resume BGM | 241 to 244 | 7, 11, 0, 0 | `music.play`, `stop`, `keep` and `resume` | built |
| Play, Fadeout BGS | 245, 246 | 0, 0 | `ambience.play` and `stop` | built |
| Play ME | 249 | 1 | `jingle.play` | built |
| Play SE, Stop SE | 250, 251 | 223, 0 | `audio_play_sound`. Nothing stops a sound that plays | open for Stop SE |
| Play Movie | 261 | 0 | a video in a game | open |

### The map, the party, battles and the system

| Command | Code | Count | In a `.game` | Status |
|---|---|---|---|---|
| Change Map Name Display, Tileset, Battle Background, Parallax, Get Location Info | 281 to 285 | 0 | the map of a room that changes | open |
| Change Gold, Items, Weapons, Armors, Party Member | 125 to 129 | 37, 51, 16, 24, 9 | C7 | open |
| Battle BGM, Victory ME, Save, Menu, Encounter, Formation, Window Color, Defeat ME, Vehicle BGM | 132 to 140 | 2 of Menu, 0 of the others | C7, and C4 for the color of a window | open |
| Battle Processing, If Win, If Escape, If Lose | 301, 601 to 604 | 5, 2, 1, 2, 2 | C7 | open |
| Shop Processing, Name Input Processing | 302, 303 | 0, 2 | C7 | open |
| HP, MP, TP, State, Recover All, EXP, Level, Parameter, Skill, Equipment, Name, Class, Images, Nickname, Profile | 311 to 326 | 3 of MP, 1 of Recover All, 0 of the others | C7 | open |
| the commands of an enemy and of a battle | 331 to 342 | 0 | C7 | open |
| Open Menu, Open Save, Game Over, Return to Title | 351 to 354 | 1 of Game Over, 0 of the others | C7 | open |
| Script | 355, 655 | 11, 46 | the code of a script does not run in reddo. The import must tell of each one, with its text | open |
| Plugin Command | 356, 357, 657 | 108, 4, 4 | the same | open |

## The steps of a route

| Step | Code | Count | In a `.game` | Status |
|---|---|---|---|---|
| a side, a corner, forward, backward | 1 to 8, 12, 13 | 142 of the four sides, 21 of forward | `move` | built |
| at random, toward and away from the player | 9 to 11 | 7 | `move` | built |
| jump | 14 | 29 | `jump` | built |
| wait | 15 | 214 | `wait` | built |
| a turn | 16 to 26 | 237 | `turn` | built |
| a switch on or off | 27, 28 | 0 | `set` of a global variable | built |
| speed, frequency | 29, 30 | 14, 4 | `move_speed`, `wait` | built |
| walking, stepping, direction fix and through, each on and off | 31 to 38 | 7 of 31, 1 of 33, 1 of 34, 85 of 36, 22 of 37 | the variables of a walker | built |
| transparent on and off | 39, 40 | 11, 10 | `visible` | built |
| image, opacity, blend | 41 to 43 | 0 | `sprite_index`, `image_alpha`, and no blend of an instance | open for the blend |
| a sound | 44 | 1 | `audio_play_sound` | built |
| a script | 45 | 1 | as the command Script | open |
