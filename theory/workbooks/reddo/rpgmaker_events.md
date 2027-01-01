# The events of RPG Maker

**Purpose:** Each command, trigger and setting of an event of RPG Maker, with what a `.game` has for it. The items C4, C6 and
C7 of the [build plan](build_plan.md) end when no line here is `open`.

**Scope:** The events of MV and MZ. Those of XP, VX and VX Ace have most of the same codes, and 2000 and 2003 have codes of
their own.

**Statuses:** those of the [README](README.md). `built` tells that a `.game` has the action and that
the ruleset writes it. No line goes back into its command yet. That is C6, and it is `open` for each line.

## Sources

| Source | What it settles |
|---|---|
| the official manual of MZ, its pages Map Event Settings, Event Commands and those of each group | what a command does for the person who uses it |
| the script reference of MZ by the maker of RPG Maker, version 1.0.0, a table of five parts | each of the 118 codes of an event with each of its parameters. Also 523 calls and values of the game data that a script uses, each with what it means, and the members of the database |
| the plugin specifications of MV, a page of the manual | how a plugin names its parameters and takes its commands |
| ECMA-262, the standard of JavaScript, the edition of 2025 | the words, the operators and the statements of a script |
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
| Action Button, 0 | 486 | `interact.<object>.<other>`, with the order `interact` on a key. It looks at the three cells in the order of the script | built |
| Player Touch, 1 | 99 | `bump.<object>.<other>` for a closed way, `arrive.<object>.<other>` for the end of a step, and `interact` | built |
| Event Touch, 2 | 22 | `bump` from the side of the other walker, and the three above | built |
| Autorun, 3 | 73 | `step.<object>` with `cutscene.start` | built |
| Parallel, 4 | 98 | `step.<object>` with a cutscene of each instance | built |

## The settings of a page

| Setting | Pages | In a `.game` | Status |
|---|---|---|---|
| condition on a self switch | 108 | the global variable of that switch | built |
| condition on a switch | 64, and 6 with a second one | a global variable | built |
| condition on a variable | 12 | `at_least` of a global variable | built |
| condition on an item | 0 | `global.items[<n>].held` | built |
| condition on an actor | 0 | `global.party.not_contains(<n>)` | built |
| movement: Fixed, Random, Approach, Custom | 763, 5, 3, 7 | `move(random)`, `move(toward <object>)` and a cutscene with the route | built |
| speed and frequency | each | `move_speed`, and `wait` between two walks | built |
| walking, stepping, direction fix, through | each | `walk_animation`, `step_animation`, `direction_fix`, `solid` | built |
| priority: below, same, above | 235, 524, 19 | `solid` and `depth` | built |

## The commands

The count is that of the public files. A command with no count is in none of them, and it stays on the list.

### Messages and flow

| Command | Code | Count | In a `.game` | Status |
|---|---|---|---|---|
| Show Text | 101, 401 | 461, 944 | `text`, with a name and a face. Its marks have [a table of their own](#the-marks-of-a-text) | built |
| Show Choices | 102, 402, 403, 404 | 38, 82, 0, 38 | `menu` | built |
| Input Number | 103 | 0 | `input_number` | built |
| Select Item | 104 | 0 | the items, C7 | open |
| Show Scrolling Text | 105, 405 | 3, 65 | a text that moves up the screen | open |
| Conditional Branch | 111, 411, 412 | 104, 11, 104 | `if` and `else`. The 104 test a switch 81 times, a variable 9, the side of a character 8 times, the gold 1, an item 3, a script 1, and a self switch 1 | built for a switch, a variable, a self switch and a side. Built for the timer, the gold and the things too. A script goes by its rules |
| Loop, Break Loop | 112, 113, 413 | 2, 2, 2 | `while` and `break` | built |
| Exit Event Processing | 115 | 0 | `exit` | built |
| Common Event | 117 | 0 | `cutscene.call` | built |
| Label, Jump to Label | 118, 119 | 1, 1 | `label` and `goto` | built |
| Comment | 108, 408 | 46, 0 | a comment of the text | built |

### Game progression

| Command | Code | Count | In a `.game` | Status |
|---|---|---|---|---|
| Control Switches | 121 | 75 | `set` of a global variable, for each one of a range | built |
| Control Variables | 122 | 26 | `set`, `add`, `multiply`, `divide`, `modulo`, `floor` and `random` of a global variable. The 26 are 12 sets and 14 sums, 24 of a constant and 2 of a random number | built for numbers, variables and characters. Built for the gold, the things, the timer and the number of the map too. Open for the actors, the enemies and the other counts |
| Control Self Switch | 123 | 119 | `set` of a global variable, one for each event and letter. Thus it outlasts the room | built |
| Control Timer | 124 | 0 | `global.timer`, which goes down by one in each step while it runs | built. Open for its place on the screen |

### Movement and characters

| Command | Code | Count | In a `.game` | Status |
|---|---|---|---|---|
| Transfer Player | 201 | 159 | a player with `persistent true`, a `set` of its `x` and `y`, a `turn`, and then `room.goto`. The fade is `screen.fade_out` and `screen.fade_in` | built |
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
| Play SE, Stop SE | 250, 251 | 223, 0 | `audio_play_sound` and `sounds.stop` | built |
| Play Movie | 261 | 0 | a video in a game | open |

### The map, the party, battles and the system

| Command | Code | Count | In a `.game` | Status |
|---|---|---|---|---|
| Change Map Name Display, Tileset, Battle Background, Parallax, Get Location Info | 281 to 285 | 0 | the map of a room that changes | open |
| Change Gold, Items, Weapons, Armors | 125 to 128 | 37, 51, 16, 24 | `global.gold`, and `held` of `items`, `weapons` and `armors`, as `global.items[7].held` | built |
| Change Party Member | 129 | 0 | `global.party`, an array with the numbers of the actors. `actor_start` starts an actor again | built |
| Battle BGM, Victory ME, Save, Menu, Encounter, Formation, Window Color, Defeat ME, Vehicle BGM | 132 to 140 | 2 of Menu, 0 of the others | C7, and C4 for the color of a window | open |
| Battle Processing, If Win, If Escape, If Lose | 301, 601 to 604 | 5, 2, 1, 2, 2 | C7 | open |
| Shop Processing, Name Input Processing | 302, 303 | 0, 2 | C7 | open |
| HP, MP, State, Recover All, EXP, Level, Parameter, Skill, Class, TP | 311 to 318, 321, 326 | 0 | `global.who`, `global.amount` and `global.which`, and then the `global.task` of `actors_each` | built. Open for the text of a new level |
| Name, Nickname, Profile | 320, 324, 325 | 0 | a text as the property of `actors` | built |
| Equipment | 319 | 0 | `actor_equip`, which trades with `held` of the party | built |
| Images | 322 | 0 | texts of `actors` | built. Open for the sprite of the player |
| the commands of an enemy and of a battle | 331 to 342 | 0 | C7 | open |
| Open Menu, Open Save, Game Over, Return to Title | 351 to 354 | 1 of Game Over, 0 of the others | C7 | open |
| Script | 355, 655 | 11, 46 | [the rules for a script](#scripts-and-plugins) | open |
| Plugin Command | 356, 357, 657 | 108, 4, 4 | `plugin` | built. Open for 657 |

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
| a script | 45 | 1 | [the rules for a script](#scripts-and-plugins) | open |

## The marks of a text

The count is that of the maps and the common events.

| Mark | Count | In a `.game` | Status |
|---|---|---|---|
| `\V[n]` | 1 | `[global.v<n>]` | built |
| `\C[#rrggbb]`, of a plugin | 112 | `{color=#rrggbb}` | built |
| `\C[0]` | 115 | `{/color}` | built |
| `\C[n]` and `\C` with no number | 14 | a color by its number, from the image of the window | open |
| `\.`, the one with a bar, `\!`, `\>`, `\<`, `\^` | 5 each of `\>` and `\<` | `{w=0.25}`, `{w=1}`, `{w}`, `{cps=0}`, `{/cps}`, `{nw}` | built |
| `\G` | 20 | the `currencyUnit` of `System.json` | built |
| `\N[n]`, `\P[n]` | 1, 0 | `[global.actors[n].name]`, and `[global.actors[global.party[n-1]].name]` | built. Open for a color inside a name |
| `\I[n]`, `\{`, `\}`, `\$`, `\FS[n]`, `\PX[n]`, `\PY[n]` | 0 | an icon, the size of the letters, the window of the gold, and a place | open |

## The ruleset of the events

`rpgmaker_event.rrs` gives each command its lines of a `.game`. A command is a `record`, and each `row` names one of its
parameters. The lines between `begin` and `end` go out with the values in the place of those names. A `begin` with a name
and a value is a block for the commands that have that value.

A name of a row takes the place of each same word in a line, a verb too. The row `blend` changed the verb `blend`, and the
row `random` changed the verb `random`. Thus a name of a row must not be a word of the `.game` that the lines use.

A game with no map has cells of 16 pixels. A check that plays an event with no map puts it 16 pixels from the player.

| Check | Result |
| --- | --- |
| `rpgmaker_event_test` | 65 checks, 0 failed |
| `rpgmaker_js_test` | 80 checks, 0 failed |
| `rules_test` | 46 checks, 0 failed |
| `harness.py reddo2d events` over the public projects | 96 of 96 maps are a game that reads, with 39066 lines and 53 notes |

That command reads each map with the common events of its project. It does not play them. A note is a thing that the
import loses, and thus each note is open work. The import is whole when it gives no note.

Each command must be an action that a game runs, with all of its parameters. The rules must read the lines back into the
same command, byte for byte. The rules go one way now, and that is open work too.

The command of a plugin in MV is one text, with a blank between the command and its arguments. In MZ it has the file of the
plugin, the name of the command, the name that the editor shows, and its arguments by name. Each is a step `plugin` of a
cutscene, and the cutscene `plugin.<command>` of the game answers it. The manual settles what a plugin can have, and thus the
import does not need the code of the plugin.

The function `setupChoices` of the script gives three rules for a menu:

- A cancel number past the last choice is a cancel that takes no choice. `Map007` of the project crystal has one.
- A menu can close with a cancel when it has no commands for it.
- A menu with no place goes to the right.

A text goes through regular expressions of the ruleset. `record text at "<expression>"` is a part of a text, and a row has the
number of a group. The first record that matches gives its lines. `deps/export/includes/text/regexp` does the match.

## The party, its things and its numbers

The decisions for C7:

- The gold and the things have no highest count. The script of MZ stops at 99999999 and at 99. Neither goes below 0 there, and
  neither does here.
- The party is an array. Each group of things with properties, as the actors, is a pointer array. The world has one table
  for the items of all arrays. The numbers of the structs are first in it and never move, and an array that grows moves the
  elements of the arrays after it (`world_array.c`).
- A number is a union of 64 bits, as a number of RPG Maker has 64 bits. It holds a whole number or a double, and a second
  word says which. A whole number keeps each digit to 2^62. A fraction gives the same bits as the script of MZ, as 0.1
  plus 0.2 does. A global variable thus has no end of its range (`number.c`).

The actors come from `Classes.json` and `Actors.json` (`rpgmaker_actor.c`):

| Array | What it has |
|---|---|
| `actors` | the level, the class, the points, the eight parameters, and what an event adds to each parameter |
| `actor_starts` | the level, the greatest level and the class of the project |
| `class_levels` | the parameters and the experience of each level, at 100 times the class plus the level |
| `classes`, `lessons` | what each class learns, and at which level |
| `actor_exps` | the experience of an actor in each class |
| `actor_states`, `actor_skills` | 1000 times the actor plus the state, and 10000 times the actor plus the skill |
| `items`, `weapons`, `armors`, `states` | each member of the record as a property. `held` is the count of the party |
| `traits`, `effects` | groups of keys with their values. A struct has those from `traits_first` up to `traits_past` |
| `actor_equips` | what an actor wears, at 100 times the actor plus the place |

The cutscenes that change an actor are the records `part` of the ruleset. Each follows a function of `rmmz_objects.js`, as
`changeHp`, `addState`, `refresh`, `changeExp`, `changeClass` and `setup`. The traits with the codes 14, 21, 43, 51, 52,
54 and 55 work. The others are in `traits`, and the battles need them. That is open.

Two differences from the script are open:

- The script multiplies the rates of the states in the order of their priority, and the game in the order in which they came.
- A game with no `slots` of its project gives each actor 5 places.

An event can have the image of a tile. It is the region `tiles.<tileset>_<tile>` of an atlas, which the import of a project
must make. That is open, as it is for the characters.

## The JavaScript

`rpgmaker_plugin_js.rrs` has each call of a script in the format of the script of MZ, with its lines of a `.game`. A name of a
row stands for a value on both sides, and thus one record goes both ways.

The format has one blank after a comma and at each side of an operator. A call ends with a semicolon, and the next call is on
a line of its own. An author can write another format. Each place that is not in the format is a code of a `.supp` file: its
place, its token and the length of its run.

A statement with no record goes into the `.supp` too, as `statement <line> "<text>"`. The line is that of the format. The
`.game` has the actions alone. A call inside of an `if` stays with its block, as the game must not run it alone. So does a
call after a `return`.

Each script comes back byte for byte from its lines and its `.supp`, and the import checks that for each one. The 11 scripts
of the public maps are statements alone. The statements do not run in a game.

The script reference has 523 calls and values. A record of the ruleset is there for 43 of them:

| Class | Rows | With a record |
|---|---|---|
| `Game_Switches`, `Game_Variables` | 4 | 4 |
| `Game_Screen`, `Game_Picture` | 41 | 9 |
| `Game_CharacterBase`, `Game_Character`, `Game_Event`, `Game_Player`, `Game_Follower`, `Game_Vehicle` | 114 | 16 |
| `Game_System`, `Game_Temp`, `Game_Timer`, `Game_Message`, `Game_SelfSwitches` | 83 | 5 |
| `Game_Map` | 58 | 0 |
| `Game_Party`, `Game_Actor`, `Game_BattlerBase`, `Game_Battler`, `Game_Unit` | 203 | 9 |
| `Game_Enemy`, `Game_Troop` | 20 | 0 |

The rest of the last two lines needs the actors and the battles of C7.

## What is open in the ruleset

A mark of a text can have two forms that do the same, as `\c[0]` and `\C[0]`. The way back needs the form of the file, and
thus the line of the game must have it. That is open.

Two more parts are open. The project import does not call the events yet. The import has the whole file in memory, and a file
past 1 MiB must go through the pages of `deps/export/includes/text/file_paging`.

## Scripts and plugins

A script of an event is a short text of JavaScript. It works on the game data that the script reference names. Thus a ruleset
can give each call its action of a `.game`, as the rulesets of the formats give each member its word.

| Part | What it does | Where its truth comes from | Status |
|---|---|---|---|
| the reader of a script | finds the calls of a script by the records of `rpgmaker_plugin_js.rrs`, and each other statement | the script reference | built, both ways |
| the rules of the calls | give each call its action, as `$gameVariables.setValue(3, 5)` gives `global.v3.set(5)`, and the action its call | the 523 rows of the script reference, with what each call does in the script of MZ | 43 rows, both ways, with 49 records for a script and 24 for a question. The rest is open |
| the rules of the commands | give each event code its actions, with its parameters in their places | the 118 rows of the event codes | built for the lines above that are `built` |
| a command of a plugin | a step `plugin` of a cutscene, with each of its parts | the plugin specifications, and the codes 356 and 357 of the script reference | built. Open for the code 657, the lines of the arguments that the editor shows |
| `rpgmaker_plugin_js.rrs` | the head of a plugin with its parameters, the tags of a note, and the commands as JavaScript, both ways | the plugin specifications | open |

The public projects have 11 scripts, one condition and one step of a route with a script. They read and set variables, play music
by name, ask for the place of the player and move it, and keep objects of their own. Two projects call commands of plugins,
and neither has the files of its plugins among the public ones.

A call with no rule stops nothing. The import tells its file, its event and its text, and the event goes on without it.

## The numbers of the script

The manual gives these settings as words. The script of MZ gives their numbers, at 60 steps in a second:

| What | Its number | In a `.game` |
|---|---|---|
| a speed from 1 to 6 | 2 to the power of the speed, over 256, in cells for each step. Thus the speed 4 takes 16 steps for a cell, and the speed 3 takes 32 | `move_speed`, in pixels for each step |
| the dash of the player | one speed more | the same |
| a frequency from 1 to 5 | 30 times (5 less the frequency) steps between two walks: 120, 90, 60, 30 and 0 | `wait` |
| the movement Random | of six equal chances, two walk to a side by chance, three walk forward, and one does not walk | `random(0 5)` of a variable, with an `if` for each |
| the movement Approach | with the player less than 20 cells away, four of six walk to the player, one walks by chance and one forward. Farther away it walks by chance | the same |
| a frame of a walk | three times (9 less the speed) steps where the character stands, and two thirds of that while it walks | `image_speed` |
| the frames of a walk | three pictures in the order 1, 2, 3, 2 | four frames of a sprite |
| a character on the map | 6 pixels higher than its cell, and one whose file name begins with `!` is not | the origin of the sprite |

Two rules go with each event of the first three triggers. It turns to the player as it starts, and it turns back as it ends.
One event runs at a time, and the events of the trigger Parallel run beside it.
