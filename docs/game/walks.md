# Characters that walk from cell to cell

In many RPGs and puzzles, a character always stands in a cell of the map. One press goes one cell. reddo
has this as an action, and you do not need to work out the places.

## A hero with four keys

```text
map town town.tmx
atlas hero hero.atlas
object hero solid true sprite_index hero.walk.down

key.Down.down hero.move(down)
key.Left.down hero.move(left)
key.Right.down hero.move(right)
key.Up.down hero.move(up)
```

The hero stops at the tiles with the flag `solid`, at the end of the map and at other solid instances. It always ends in
a cell, also when the key comes up between two cells.

Give the atlas the sprites `walk.down`, `walk.left`, `walk.right` and `walk.up`. The hero takes the one of its way.

`create.hero self.move_speed.set(4)` makes it faster: 4 pixels in each step.

## People who walk about

A cutscene for each villager takes a cell by chance, and then it waits:

```text
object villager solid true sprite_index villager.walk.down

cutscene stroll villager
  while
    self.move(random skip)
    wait(s 1)
  end
end

create.villager cutscene.start(stroll)
```

`skip` lets a villager at a wall try another way.

A dog that runs after the hero has one line in its `while`:

```text
self.move(toward hero skip)
```

## Talk, doors and stairs

`interact` uses what is in front of the hero:

```text
key.Z.pressed greeting.number.equal(0) hero.interact
interact.hero.villager cutscene.start(greeting other)

cutscene greeting villager
  self.turn(toward hero)
  text "Good morning!" name "Villager"
end
```

The villager turns to the hero, and the text comes. With `other`, the scene belongs to the villager, who is its `self`. The
condition keeps the key from a second start while the text is there.

Two more events need no key:

```text
bump.hero.door other.destroy
arrive.hero.stairs room.goto(cellar)
```

The hero walks into the door, and it opens. The hero steps onto the stairs, and the next room comes. An object with
`persistent true` [goes along to that room](../reference/game_format.md#from-room-to-room).

Give the tiles of a shop counter the flag `counter`. The hero then talks over it to the person behind it.

## A scene with a route

A cutscene waits for each walk. Thus the lines are the route:

```text
cutscene arrival
  guard.move(left 3)
  guard.turn(toward hero)
  text "Stop! Who are you?" name "Guard"
  hero.jump(0 0)
  text "Only a traveller." name "Hero"
  guard.move(right 3)
end
```

Hold the keys of the hero while the scene runs, with a condition in each line of a key:

```text
key.Right.down arrival.number.equal(0) hero.move(right)
```

## A door, a ledge and a bridge

- A tile with `no_up` has a closed upper side, as a fence at the edge of a field has. The walker can still come to it from
  the other sides.
- `hero.jump(0 2)` goes over a ledge, whatever is between.
- `hero.solid.set(false)` lets the hero go through walls, as a ghost does.

[Walks from cell to cell](../reference/game_walks.md) has each direction, each variable and each rule.
