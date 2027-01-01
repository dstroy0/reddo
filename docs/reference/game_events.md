# Events and actions of a game

This page has each event, each condition and each action of [a `.game` file](game_format.md).

## Events

An event is a line: the chain of the event, then its conditions, then its action. The action runs where each condition
holds. The lines of one event run in the order of the file, as the actions of a GameMaker event do.

| Event | When it runs |
|---|---|
| `create` | once, when the game starts |
| `create.<object>` | when an instance of the object comes |
| `destroy.<object>` | when an instance of the object goes |
| `step` | once in each step |
| `step.<object>` | in each step, for each instance of the object |
| `alarm.<n>.<object>` | when the alarm `<n>` of an instance, from 0 to 7, comes to 0 |
| `collision.<object>.<other>` | in each step, for each instance of the object whose mask touches the mask of an instance of the other |
| `key.<key>.pressed`, `.released`, `.down` | in the step where the key goes down, in the step where it comes up, and in each step while it is down |
| `pad.<button>.pressed`, `.released`, `.down` | the same for a button of any pad |
| `pad.<n>.<button>.pressed`, `.released`, `.down` | the same for a button of the pad `<n>` alone, from 0 to 7 |
| `animation_end.<object>` | when the sprite of an instance passes its last frame |
| `outside_room.<object>` | in each step where the mask of an instance is all outside the room |
| `outside_view.<object>` | in each step where the mask of an instance is all outside the view |
| `tile.<object>.<flag>` | in each step where the mask of an instance is over a tile of the room with the flag |
| `bump.<object>.<other>` | when an instance of the other stands where a [walker](game_walks.md#the-meetings) wants to go, and the way is closed |
| `arrive.<object>.<other>` | when a walker ends a cell of its walk in the cell of an instance of the other |
| `interact.<object>.<other>` | when a walker has the order `interact`, with an instance of the other in its cell or in front of it |
| `draw_gui` | once in each frame of the window, over the view |
| `draw_gui.<object>` | in each frame, for each visible instance of the object |

An event of an object runs for each instance of the object and of each object that has it as a parent. An object with
lines of its own for an event runs those lines alone, as GameMaker gives an object the events of its parent. A
collision looks for the nearest of the object and its parents with lines for the other object or its parents. It runs
the lines for the nearest of the other object and its parents.

A key is the name of a key as the window gives it: `Left`, `A`, `Space` or `Shift`. A pad has
its number in the order that the pads join, from 0. A button has its name in the mapping of SDL: `a`,
`b`, `x`, `y`, `back`, `guide`, `start`, `leftstick`, `rightstick`, `leftshoulder`, `rightshoulder`, `lefttrigger`,
`righttrigger`, `dpup`, `dpdown`, `dpleft` or `dpright`.

## Who an action moves

`self` is the instance of the event. `other` is the instance that the masks of a collision touch. In an event of an
object, the name of the object is `self`, and in a collision the name of the other object is `other`.

In `create`, `step`, `key` and `pad`, a line whose action names an object runs for each instance of the object, as
`self`. Another object in an action moves each instance of that object. A condition names `self`, `other`, or the
count of the instances of an object.

## Conditions and values

An action or a condition is a chain: who it moves, a dot, the verb, and the values in brackets.

| Verb | Meaning |
|---|---|
| `<variable>.set(<value>)` | the variable takes the value |
| `<variable>.add(<value>)` | the value adds to the variable |
| `<variable>.multiply(<value>)` | the variable takes its product with the value, which has no unit |
| `<variable>.divide(<value>)` | the variable divides by the value, and it keeps a fraction. A value of 0 changes nothing |
| `<variable>.modulo(<value>)` | the variable takes the rest of that division, with its own sign. A value of 0 changes nothing |
| `<variable>.floor` | the variable goes down to a whole number: 3.75 to 3, and -3.25 to -4 |
| `<variable>.random(<low> <high>)` | the variable takes a whole number by chance, from `low` to `high`, with both of them. Each instance gets a number of its own |
| `alarm.<n>.set(<steps>)` | the alarm counts down from the steps; `s` or `ms` before a time |
| `destroy` | the instance goes |
| `move(<direction> [<cells>])`, `turn(<direction>)`, `jump(<across> <down>)` | the instance [walks from cell to cell](game_walks.md) |
| `interact` | the walker uses [what is in front of it](game_walks.md#the-meetings) |
| `parent.set(<who>)` | the instance gets a parent, and it stays at its place in the room |
| `parent.set(<who> local)` | the instance gets a parent, and it keeps its values inside its parent |
| `<variable>.below(<value>)`, `.above`, `.equal` | a condition: the variable is below, above or equal to the value |
| `<variable>.at_least(<value>)`, `.at_most`, `.not_equal` | a condition: the variable is the value or above it, the value or below it, or another one |
| `global.<array>.push(<value>)` | the value becomes the last element of the [array](game_variables.md#arrays-and-structs) |
| `global.<array>.remove(<value>)` | each element with that value goes, and those after it move up |
| `global.<array>.clear` | each element goes |
| `global.<array>.contains(<value>)`, `.not_contains` | a condition: the array has the value, or it does not |
| `number.below(<value>)` and the other conditions | a condition of an object: the count of its active instances. For a [cutscene](game_cutscenes.md), the count of its runs |

The variables that the world keeps are `x`, `y`, `hspeed`, `vspeed`, `speed`, `direction`, `gravity`,
`gravity_direction`, `friction`, `image_index`, `image_speed`, `image_xscale`, `image_yscale`, `image_alpha`, `depth`,
`visible`, `sprite_index`, `mask_index`, `strength`, `damping`, `phy_mass`, `phy_rotation`, `phy_angular_velocity`,
`image_angle`, `local_x`, `local_y`, `local_xscale`, `local_yscale`, `local_angle`, `active_self`, `tone`, `z` and
`solid`. A [walk from cell to cell](game_walks.md) has `facing`, `move_speed`, `moving`, `direction_fix`,
`walk_animation` and `step_animation`. `sprite_index` and `mask_index` take a sprite, and they take `set` alone. A `strength`, a `damping` or a `tone`
stays from 0 to 1. A place or a speed can have `px` before it, and a turn can have `deg` or `rad` before it.

Each play has other numbers of chance. A [replay](game_format.md#the-run) keeps those of its record.

A scale and an `image_angle` keep the value that a rule writes. An `add` that takes an `image_angle` past 32767 or below
-32768 takes whole turns off, and thus the turn stays the same.

The variables from `local_x` to `local_angle` are the place, the scales and the turn of a child inside its parent. An
instance with no parent has its values of the room in them.

The `<who>` of `parent.set` is `none`, `self`, `other` in a collision, or an object, whose first instance is the parent.
`none` takes the instance out of its parent. A parent that is the instance itself, or that is below it, changes nothing.
Where the object has no instance, the action does nothing.

An action that names an object acts on its active instances alone. An action that writes `active_self` acts on each
instance of the object, active or not, as `instance_activate_object` of GameMaker does. The variable reads the value
of the instance itself, and not that of the instances above it.

`phy_mass` is the mass of the body, and a write does not change it. `phy_rotation` is the angle of the body in
degrees, and `phy_angular_velocity` is its spin in degrees for each second.

A value can be a variable, in place of a number:

| Value | Meaning |
|---|---|
| `self.<variable>` | the variable of the instance of the event |
| `other.<variable>` | the variable of the other instance of a collision |
| `<object>.<variable>` | the variable of the first instance of the object, in the order of the instances |
| `global.<name>` | the [global variable](game_variables.md#global-variables) of the game |
| `global.<array>[<index>]`, `global.<array>[<index>].<property>` | the element of the [array](game_variables.md#arrays-and-structs), or the property of its struct |
| `global.<array>.length` | the count of the elements of the array |

A value from a variable has no unit before it, and it is the variable as the world keeps it. `number`, `sprite_index`
and `mask_index` are no value. The value comes once as the line runs, before the action moves any instance. Where the
object has no instance, the action does nothing and the condition fails.

## Actions that name no instance

These actions name no instance.

| Action | Meaning |
|---|---|
| `instance.create(<object> px <x> <y>)` | an instance of the object comes at the place |
| `instance.create(<object> relative px <x> <y>)` | an instance comes at the place from `self`, by its scales and then its turn |
| `instance.create(<object> child px <x> <y>)` | an instance comes as a child of `self`, at the place inside `self` |
| `instance.create(<object> bone <bone>)` | an instance comes at the end of the limb of the `ik` of `self` whose target is the bone |
| `instance.create(<object> contact)` | in a collision, an instance comes at the middle of the overlap of the masks |
| `view.follow(<object>)` | the view follows the first instance of the object |
| `view.set(px <x> <y>)` | the view moves its top left corner to the place |
| `view.size.set(px <width> <height>)` | the view takes the size, each side from 1 to 4096 |
| `view.size.add(px <width> <height>)` | each side of the view changes by its number, from -4096 to 4096, and stays from 1 to 4096 |
| `layer.<layer>.hspeed.set(<speed>)`, `.add` | the layer of the room moves across by the speed in each step |
| `layer.<layer>.vspeed.set(<speed>)`, `.add` | the layer of the room moves down by the speed in each step |
| `physics_apply_impulse(px <x> <y>)` | `self` takes the impulse across and down, at the place of `other` |
| `physics_apply_impulse(<value> <value>)` | the same, with each value a number or a variable |
| `skeleton_bone_state_set(<bone> [relative] px <x> <y>)` | the limb of the `ik` whose target is the bone reaches the place for one step |
| `room.goto(<map>)` | the game goes to the room of the map |
| `screen.fade_out`, `screen.fade_in`, `screen.tint`, `screen.flash`, `screen.shake`, `screen.weather` | changes of [the whole screen](game_screen.md) |
| `picture.<n>.show`, and `.move`, `.scale`, `.fade`, `.tint`, `.turn`, `.origin`, `.blend`, `.erase` | a [picture over the room](game_pictures.md) |
| `audio_play_sound(<sound> [<volume> [<pitch> [<balance>]]])` | the sound plays once from its start |
| `music.play(<sound>)`, `ambience.play(<sound>)`, `jingle.play(<sound>)`, and `.volume`, `.stop`, `.keep`, `.resume` | the [music and the sounds of a place](game_format.md#sounds) |
| `cutscene.start(<cutscene> [other])` | the [cutscene](game_cutscenes.md) starts, with `self` as its `self`, or with `other` |
| `cutscene.stop(<cutscene>)` | each run of the cutscene ends |
| `wait`, `cutscene.call`, `input_number` | actions of [a cutscene](game_cutscenes.md) alone |
| `game.end` | the game ends |
| `draw_text(<value> px <x> <y>)` | the value draws with its top left at the place in the view |
| `draw_healthbar(<amount> px <x1> <y1> <x2> <y2>)` | a bar of the amount, from 0 to 100, draws between the corners |

A relative place needs an event with an instance. The place takes the `image_xscale` and the `image_yscale` of `self`,
and then it turns by the `image_angle` of `self`. Where the `image_xscale` is -1, the place across goes the other way.
The new instance takes both scales and the turn of `self` before its create event runs.

A child also needs an event with an instance. The scales and the turn of its object are its local values. An instance
that goes gets no child, as the child would go with it.

A place at a bone also needs an event with an instance. The end of the limb is the fist of an arm or the foot of a leg.
It is where the ragdoll was at the end of the step before. An instance with no ragdoll, or with no `ik` of that target,
puts the new instance at its own place.

A place at the contact needs a collision. Masks that do not overlap put it at the middle of the gap between them. Each
of these two places gives the new instance both scales and the turn of `self`, as a relative place does.

An impulse needs an event with an instance, and it does nothing to an instance with no ragdoll. In a collision, the
speed across goes the way that `other` faces, and the points within 12 pixels of `other` take all of it. The other
points take a quarter. Thus a hit turns the body over from the part that it touches first. Outside a collision,
each point takes all of it.

The first size of the view is that of the statement `view`. A change of the size keeps the top left corner of the view
at its place. A view that follows an instance keeps the instance in its middle. The size stays as the game goes to
another room.

A layer is a layer of the map of the room, by its name in the map. Each layer of a room is at its place and still as
the room begins. An action whose layer the room does not hold moves nothing, as a line can name a layer of another
room.
