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

A `while` with no condition goes on until a `break`, a `goto` or an `exit` leaves it. 64 blocks can be open inside each
other. A step has 4 conditions at most.

A step can ask for more than a rule can. Its condition can name a variable of an object that is not its `self`, as in
`if door.x.below(100)`. The first instance of the object gives the value, and the condition fails where there is none.

## The actions of a cutscene

| Action | Where | Meaning |
|---|---|---|
| `wait(<value>)` | in a cutscene | holds this cutscene for the steps of the game; `s` or `ms` before a time |
| `cutscene.start(<name>)` | in a rule or a cutscene | starts the cutscene beside what runs |
| `cutscene.call(<name>)` | in a cutscene | runs the other cutscene to its end, and then goes on |
| `cutscene.stop(<name>)` | in a rule or a cutscene | ends each run that began with the cutscene |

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
- A `while` with no wait takes 10000 steps in one step of the game at most, and it goes on in the next one. Thus the game
  does not stop.
- 64 cutscenes run at once. A start past that does nothing. A cutscene can call through 99 others.

A replay gives the same runs, as the digest of each step holds them.
