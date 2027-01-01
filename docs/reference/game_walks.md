# Walks from cell to cell

An instance can walk over a map one cell at a time, as the characters of an RPG do. Four actions of
[a `.game` file](game_format.md) give it its orders. They work in a rule, and a [cutscene](game_cutscenes.md) waits for
them.

```text
object hero solid true sprite_index hero.walk.down
key.Right.down hero.move(right)
key.Left.down hero.move(left)
```

## The actions

| Action | What it does |
|---|---|
| `<who>.move(<direction> [<cells>] [skip])` | goes that many cells, from 1 to 32767. With no count it goes 1 cell |
| `<who>.move(toward <object> [<cells>] [skip])` | goes toward the first instance of the object, and looks for it again at each cell |
| `<who>.move(away <object> [<cells>] [skip])` | goes away from it |
| `<who>.turn(<direction>)` | turns, and stays in its cell |
| `<who>.turn(toward <object>)`, `turn(away <object>)` | turns to the object, or away from it |
| `<who>.jump(<across> <down>)` | jumps over that many whole cells, each from -100 to 100. `jump(0 0)` jumps in its place |
| `<who>.interact` | uses what is in its cell or in front of it: [the meetings](#the-meetings) |

The `<who>` is `self`, `other` in an event with two objects, or an object, as in [each action](game_events.md).

| Direction | `move` | `turn` | Meaning |
|---|---|---|---|
| `down`, `left`, `right`, `up` | yes | yes | that side |
| `down_left`, `down_right`, `up_left`, `up_right` | yes | no | across a corner |
| `forward` | yes | no | the way that the walker faces |
| `backward` | yes | yes | a move goes back and keeps the `facing`, and a turn goes half round |
| `random` | yes | yes | one of the four sides by chance, again at each cell |
| `right_90`, `left_90`, `either_90` | no | yes | a quarter to the right, to the left, or to one of the two by chance |

A walker that still has an order takes no other `move` and no `jump`. Thus a key that stays down goes from cell to cell.
It can turn at any time. Each play has other numbers of chance, and a replay keeps those of its record.

## The cells

A cell has the size of a tile of the map, and it is 16 by 16 pixels in a game with no map. The `x` and the `y` of an
instance say which cell it is in. Put the origin of its sprite inside the cell, and put the instance at a place that
fits. A move adds one cell to its place.

These things close the way of a walker:

| What | Whom it stops |
|---|---|
| the end of the map | each walker |
| a tile with the flag `solid` | a walker with `solid true` |
| a tile with `no_down`, `no_left`, `no_right` or `no_up` | a walker with `solid true` that goes through that side, in or out |
| another instance with `solid true` in the cell, or on its way to it | a walker with `solid true` |

The [maps of RPG Maker](rpgmaker_format.md#the-flags-of-a-cell) have these flags. In Tiled, give a tile the bool.

A way across a corner is open where the walker can go round it on one of the two sides.

A walker turns to a closed way and waits there. It goes on when the way opens. With `skip`, the closed cell counts, and
the walker goes on with the next one. A walk toward an object tries its second side where a wall is on the first one. It
ends where the two are in one cell, and where the object has no instance.

The cells stop a walker, and its mask does not. Thus the head of a tall sprite can lie over a wall. The mask counts again
when something else moves the instance, as its `hspeed` or an `x.add` does.

## The meetings

A walk brings a walker to other instances. Three events tell of that. In each of them `self` is the walker, and `other` is
the instance that it meets:

```text
interact.hero.villager other.turn(toward hero)
interact.hero.villager cutscene.start(greeting)
bump.hero.door cutscene.start(door_opens)
arrive.hero.stairs room.goto(cellar)
```

| Event | When it runs |
|---|---|
| `bump.<object>.<other>` | the way of the walker is closed, and the other is in the cell there. It runs in each step where the walker tries, and once for a `move` with `skip` |
| `arrive.<object>.<other>` | the walker ends a cell of its walk, or its jump, in the cell of the other. A walker that stands does not arrive |
| `interact.<object>.<other>` | the walker has the order `interact`, and the other is where the order looks |

The order `interact` looks in three places, one after another. It ends at the first one where the conditions of a line
hold:

1. the cell of the walker;
2. the cell in front of it, the way that it faces;
3. one cell farther, where the cell in front has a tile with the flag `counter`.

A walker between two cells keeps the order, and uses the next cell where it ends. A key gives the order:

```text
key.Z.pressed hero.interact
```

An instance counts as in the cell that it goes to. Its mask does not count, and `solid` does not either. Thus a door in a
wall has a `bump`, and a mat on the ground has an `arrive`. A way across a corner has no `bump`. For two instances whose
masks touch, use [`collision`](game_events.md#events).

The meetings of a step come after its walks, in the order of the instances.

## The sprites

A walker takes the sprite of the side that it looks to. Name the four sprites with the ends `.down`, `.left`, `.right` and `.up`:

```text
object hero solid true sprite_index hero.walk.down
```

A turn to the left then shows `hero.walk.left`. A new `sprite_index` takes that side too. A sprite with no such end stays
as it is, and so does one whose partner is not there.

The frames go on while the instance walks. The first frame shows while it stands and while it jumps. An instance that
never walked and never turned plays its frames as before.

## The variables

| Variable | Value | Start |
|---|---|---|
| `facing` | `down`, `left`, `right` or `up`, which are 0 to 3 | -1, until its first turn |
| `move_speed` | the pixels of a step. 0 takes 16 steps for the width of a cell | 0 |
| `moving` | a truth: the instance still has an order. A write does not change it | `false` |
| `solid` | a truth, at first that of the object | the object |
| `direction_fix` | a truth: a move and a turn keep the `facing` | `false` |
| `walk_animation` | a truth: the frames go on while it walks | `true` |
| `step_animation` | a truth: the frames go on while it stands | `false` |

Rules and cutscenes set them and ask for them, as in `hero.facing.equal(up)`.

## The jump

A jump goes straight to its cell, and nothing on its way stops it. A farther jump is higher and takes longer: 2 steps for
each cell, and 12 more. The height goes into the `z` of the instance, which comes back to its first value.

## In a cutscene

A `move` and a `jump` hold their cutscene until each instance that they name ends its order. A route is one line after
another:

```text
cutscene round guard
  while
    self.move(right 4)
    self.turn(down)
    wait(s 1)
    self.move(left 4)
  end
end
```

A walker that already has an order ends it first. A way that stays closed holds the cutscene, and `skip` prevents that.

A `set` of `x` or `y` puts a walker at that place, and the walker does not go back to the cell of its walk. Its order goes on
from there.

The walks go on after the cutscenes of a step, and before the instances move by their speeds.
