# Cutscenes of a game

A cutscene is a list of steps in [a `.game` file](game_format.md) that run one after another, over time. It opens a door
and waits, lets a person walk in, and then goes on. A rule runs in one step of the game. A cutscene can take as long as
you want.

```text
global door_open false

cutscene open_door
  if global.door_open.equal(true)
    exit
  end
  audio_play_sound(creak)
  door.image_speed.set(1)
  wait(s 1)
  global.door_open.set(true)
  door.destroy
end

key.E.pressed cutscene.start(open_door)
```

## The statement

`cutscene <name> [<object>]` opens a cutscene, and each line after it is a step. The `end` with no open block closes it.
Blank lines and comments have no step. A cutscene with no `end` stops the game at its own line.

With an `<object>`, the cutscene has a `self`. That is the instance that starts it, one of that object or of an object
that has it as a parent. A cutscene with no object has no `self`. Its lines that name an object then run for each
instance of the object, as in `step`.

## The steps

| Step | What it does |
|---|---|
| `[<condition>]... <action>` | runs the action where each condition holds, as [a rule](game_events.md) does |
| `if <condition>...` | goes on with the next step where each condition holds, and else at its `else` or its `end` |
| `else` | begins the steps for an `if` that does not hold |
| `while [<condition>]...` | runs the steps to its `end` again and again, as long as each condition holds |
| `break` | leaves the innermost `while` |
| `end` | closes the innermost `if` or `while`, or the cutscene |
| `label <name>` | names a place in the cutscene |
| `goto <name>` | goes on at that label of the same cutscene |
| `exit` | ends this cutscene |
| `text "<line>"...` | shows a text and waits for the player |
| `menu`, `choice "<text>"`, `cancel` | asks for a choice, and runs the steps of that choice |
| `plugin "<command>" ["<argument>"]...` | gives [the command of a plugin](#commands-of-plugins) to the cutscene that answers it |

A `while` with no condition goes on until a `break`, a `goto` or an `exit` leaves it. 64 blocks can be open inside each
other. A step has 4 conditions at most.

A step can ask for more than a rule can. Its condition can name a variable of an object that is not its `self`, as in
`if door.x.below(100)`. The first instance of the object gives the value, and the condition fails where there is none.

## Commands of plugins

A game of RPG Maker gives orders to its plugins. Each of them is a step `plugin` here, with its words in quotes:

```text
cutscene lamp_room
  plugin "Flashlight" "on" "8" "12"
  wait(s 1)
end

cutscene plugin.Flashlight
  screen.tint(-68 -68 0 68 60)
end
```

The cutscene with the name `plugin.` and the command answers it. Its steps run, and then the cutscene goes on after the
command. A command with no such cutscene does nothing, and it stays in the game.

A command of RPG Maker MZ has more parts. Its arguments are pairs of a name and a value. `of` gives the file of the plugin,
and `title` gives the name that the editor of RPG Maker shows:

```text
plugin "StartEnd" "key" "start" of "SRPG_core_MZ" title "Start the battle"
```

## Texts

`text` has one line or more, each in double quotes, and then its keys:

```text
text "Good evening." "You have [global.gold] gold." name "Innkeeper" position top
```

| Key | Value | Default |
|---|---|---|
| `name` | who talks, in a small window on the edge of the text | no name |
| `position` | the place of the window: `bottom`, `middle` or `top` | `bottom` |
| `face` | a sprite at the left of the text | no face |
| `background` | `window` for a window, `dim` for a dark band, `none` for the letters alone | `window` |

The characters come one after another. A press shows the rest of them, and the next press goes on. A line that is wider
than the window breaks at a blank. The window has room for 4 lines, and it grows with a longer text. The texts of a step
have 511 bytes at most. They use the `font` of the game, and a game with no `font` line can show none.

The line `dialog` gives the windows [another look](game_dialog_look.md).

A text holds marks, which have the words of Ren'Py:

| Mark | What it does |
|---|---|
| `[global.<name>]` | the value of a [global variable](game_variables.md#global-variables), an element or a property, as in `[global.actors[1].name]` |
| `{color=#rrggbb}`, `{/color}` | gives the letters up to its end another color. A bitmap font keeps the colors of its image |
| `{w}` | waits for a press |
| `{w=<seconds>}` | waits that long |
| `{cps=<number>}`, `{/cps}` | shows that many characters in a second, and 0 shows them at once. A text has 60 |
| `{nw}` | goes on at the end of the text with no press |
| `[[`, `{{` | a bracket and a brace |
| `&quot;`, `&amp;` | a quote, and the character `&` |

## Menus

A `menu` asks the player for one of its choices. Each `choice` has its text and then its steps, and the `end` closes the
menu:

```text
text "Stay the night?"
menu
  choice "Yes, for 100 gold"
    global.gold.add(-100)
  choice "No"
    exit
  cancel
    goto again
end
```

The first `choice` comes right after the `menu`. The steps of the choice run, and then the cutscene goes on after the
`end`. `cancel` is the last branch, for a player who leaves the menu. Without it the player has to choose. The text of a
choice has the same marks as a text.

`menu position <place>` puts the box at the `left`, in the `middle` or at the `right`. A menu with no place is at the
right. A text right
before a menu stays open with it, and it needs no press.

## Numbers

`input_number(global.<name> <digits>)` lets the player set a number of 1 to 8 digits, as for a lock or a count. It begins
at the value of the variable, and the number goes into the variable. A text right before it stays open with it.

## The keys of a dialog

| Key | Button of a pad | What it does |
|---|---|---|
| `Enter` or `Space` | `a` | goes on, or takes the choice or the number |
| `Escape` | `b` | goes on, or leaves a menu that has a `cancel` |
| `Up`, `Down` | `dpup`, `dpdown` | the next choice, or the next value of a digit |
| `Left`, `Right` | `dpleft`, `dpright` | the next digit |

The rules of the game get the same keys. Hold them while the cutscene runs, as `<cutscene>.number` shows below.

One dialog is open at a time. A second cutscene with a text waits at it until the first dialog closes. The dialog of a run
closes with the run.

## The actions of a cutscene

| Action | Where | Meaning |
|---|---|---|
| `wait(<value>)` | in a cutscene | holds this cutscene for the steps of the game; `s` or `ms` before a time |
| `cutscene.start(<name>)` | in a rule or a cutscene | starts the cutscene beside what runs |
| `cutscene.start(<name> other)` | in an event with two objects | starts it with the `other` of the event as its `self` |
| `cutscene.call(<name>)` | in a cutscene | runs the other cutscene to its end, and then goes on |
| `cutscene.stop(<name>)` | in a rule or a cutscene | ends each run that began with the cutscene |
| `input_number(global.<name> <digits>)` | in a cutscene | asks the player for a number |
| `<who>.move(...)`, `<who>.jump(...)` | in a rule or a cutscene | a [walk from cell to cell](game_walks.md), and a cutscene waits for its end |

The value of a `wait` can be a variable, as in `wait(global.pause)`. A wait of 0 or less holds nothing.

A call gives its `self` to the cutscene that it calls. A cutscene with an object starts only from a rule or a cutscene
whose `self` is of that object. Another line that names it stops the game at the start.

`<cutscene>.number` is the count of the runs that began with a cutscene, and `below`, `above` and `equal` ask for it. Use
it to hold the player while a cutscene runs:

```text
key.Right.down open_door.number.equal(0) hero.x.add(2)
```

## How a run goes

- A run goes on in each step of the game, after the events of `step` and before the instances move.
- It takes its steps until it waits or ends. Steps with no wait between them all run in the same step of the game.
- The runs go in the order of their starts. A run that starts during a step of the game goes on in that same step.
- A start of a cutscene that already runs for the same `self` does nothing.
- A run ends with its `self`. It stays where it is while its `self` is not active.
- A run with no `self` goes on in the next room, after `room.goto`. The room changes at the end of the step of the game.
  Thus put a `wait(1)` after it, before you name an instance of the new room.
- A `while` with no wait takes 100000 steps in one step of the game at most, and it goes on in the next one. Thus the game
  does not stop.
- 64 cutscenes run at once. A start past that does nothing. A cutscene can call through 99 others.

A replay gives the same runs, as the digest of each step holds them.
