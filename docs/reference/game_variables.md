# Global variables, texts and arrays

[A `.game` file](game_format.md) has global variables for what the whole game knows. That can be the gold of the player, the
name of a hero, or the members of a party. [An action and a condition](game_events.md#conditions-and-values) name each of them.

## Global variables

`global <name> <value>` gives the game a variable that is of no instance, as GameMaker has them under `global`. It stays
as the game goes to another room. Use it for the gold of the player, for a door that is open, or for how far a story is:

```text
global gold 100
global door_open false
collision.hero.coin global.gold.add(5)
collision.hero.door global.door_open.equal(true) room.goto(cellar)
draw_gui draw_text(global.gold px 8 8)
```

The name has no dot. The value is a number, or a truth. `true` is 1 and `false` is 0.

The number has 64 bits. A whole number keeps each digit up to 4611686018427387903. A number with a fraction, or a
greater one, is a double of IEEE 754. The game thus sets no limit of its own, and a limit is a rule of the game:

```text
global.gold.add(50)
if global.gold.above(9999)
  global.gold.set(9999)
end
```

An action or a condition names the variable as `global.<name>`, and a value can name it in the same way. A variable of an
instance has a smaller range, from -32768 to 32767. Where it takes a global variable past that, it gets the nearest
value of its range.

## Texts

A variable can be a text in quotes, as the name of a hero. `set`, `equal` and `not_equal` take one, and so do the actions
of an [array](#arrays-and-structs). A dialog shows it as `[global.hero]`, and `draw_text` draws it:

```text
global hero "Ann"
draw_gui draw_text(global.hero px 8 8)
cutscene rename
  if global.hero.equal("Ann")
    global.hero.set("Queen Ann")
  end
end
```

A text has `&quot;` for a quote, `&amp;` for the character `&` and `&#10;` for the end of a line. A sum takes a text as 0.
A text and a number are never equal. A text on the screen has 512 characters at most, and a character that the `font`
does not have shows nothing.

## Arrays and structs

`array <name> [<number>]...` gives the game an array with numbers, as the members of a party. The first element has the
index 0:

```text
array party 1 2
cutscene recruit
  if global.party.not_contains(4)
    global.party.push(4)
  end
end
```

`array <name> struct <property>...` gives a pointer array, whose elements are structs. Use it for things that have properties, as the
actors of a game. `struct <array> <index> [<property> <number>]...` gives one of them. A property that the line leaves out
is 0. A property can be a text too. An index with
no struct has no properties, as the index 0 here:

```text
array actors struct name hp mhp level
struct actors 1 name "Ann" hp 450 mhp 450 level 1
struct actors 2 name "Bob" hp 320 mhp 320 level 1
global.actors[1].hp.add(-50)
```

An element is `global.<name>[<index>]`, and a property is `global.<name>[<index>].<property>`. Each takes the actions and
the conditions of a global variable. `global.<name>.length` is the count of the elements, and it is a value or a condition.
The index is a whole number, or it is another reference of `global`. Thus the line below takes 10 from the first member of
the party, and the loop heals each member:

```text
global.actors[global.party[0]].hp.add(-10)

cutscene inn
  global.at.set(0)
  while global.at.below(global.party.length)
    global.actors[global.party[global.at]].hp.set(global.actors[global.party[global.at]].mhp)
    global.at.add(1)
  end
end
```

A reference has 4 indexes inside each other at most. Where an index is past its array, the action does nothing and the
condition fails. An array has no greatest count of its own. All the arrays of a game together have up to 524288 elements
and numbers of structs, and a `push` past that does nothing. A pointer array keeps its structs, and it takes no
`push`, `remove` or `clear`.
