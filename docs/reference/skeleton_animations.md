# Animations of a skeleton

This page has the statement `animation` of [a `.skeleton` file](skeleton_format.md), with each kind of key.

An animation block begins with `animation` and its name, and ends with `end`. A `time` statement gives the time in
seconds of the keys after it. A time comes after the time before it.

`animation <name> start <seconds>` gives the time where a play of the animation starts, 0 where it is absent. The
physics comes to rest there. The bake and the preview start there, then go to the end and from 0 back to the start.
A play in a game can give a start of its own. A start past the last key is a refusal.

Two keys of one timeline can have one time, as in some exports of Spine. The one of the later line holds from that time
on.

`animation <name> layered true` says that the animation goes on top of other animations, as the checkbox `Layered` of Spine says it. Its
default is false. It changes no pose. Clean Up then keeps the first key of each timeline, as that key can hide the value of
an animation under it.

`animation <name> additive true` says that the animation adds the change of its keys to the pose under it, as a tremble does. Its default is
false. `reddo mix` then adds it with no `+`, and a merge onto other bones gives the change of its turns alone.

`animation <name> yaw <degrees>` gives the side that the animation shows, 0 for the front of the character and 90 for its side. It is for
[the turn of a motion](../skeleton/motions.md#one-motion-from-each-side) alone, and it changes no pose.

`animation <name> export false` keeps the animation out of an export of data, and out of an export of all animations as
images. The property `Export` of a skin, of an attachment and of an animation turns this key in the editor.

`time <seconds> curve <curve>` gives the curve from each key at that time to the next key of its timeline. The curve
is `linear`, `stepped`, or `bezier cx1 cy1 cx2 cy2`. The four numbers of a bezier go from 0 to 1 across the time and
the value of the step. A time with no curve is linear.

A key can give a curve of its own after its brackets, as the JSON of Spine 4 gives it. The curve of its own comes
before the curve of its `time`:

```
root.translate(px 0 0) curve bezier 0.1 0 0.2 4 0.1 0 0.3 8
root.rotate(deg 0) curve stepped
```

A bezier of its own has four numbers for each curve of the key: cx1, cy1, cx2 and cy2. Each cx is a time in seconds
inside the step. Each cy is a value in the unit of its curve. A key has a curve for each value that changes from key
to key:

| Timeline | Curves |
|---|---|
| `rotate`, `translatex`, `translatey`, `scalex`, `scaley`, `shearx`, `sheary`, `alpha` | 1 |
| `translate`, `scale`, `shear` | 2, x then y |
| `rgba` | 4, red, green, blue and alpha, each from 0 to 1 |
| `rgb` | 3 |
| `rgba2` | 7, the four of the color then the three of the dark color |
| `rgb2` | 6 |
| `mix` | 2 for an ik (the mix and the softness), 6 for a transform, 3 for a path, 1 for a physics constraint or a slider |
| `position`, `spacing`, the values of a physics constraint, and the `time` of a slider | 1 |
| `deform` | 1, from 0 at the key to 1 at the next key |

`share` and four numbers can follow a bezier of a key. They are the curve as parts of the step, as a JSON of Spine before
4.0 has it. The pose takes the handles. An export to such a version takes the parts, as long as they give the handles.

A key of `rotate` can have the angle of the file as a second number in its brackets. A version of Spine before 4.0
turns the shorter way, and its angle can be whole rounds away from the first one. The export to such a version takes
the second one, as long as whole rounds part the two.

```
root.rotate(10 -350) curve bezier 1.25 10 1.75 -20 share 0.25 0 0.75 1
```

The states of the handles of a key come last, as Spine names them, each at most once and in this order:

| State | Meaning |
|---|---|
| `automatic` | The handles take their angle from the values of the keys before and after the key. A drag of a handle ends it. |
| `separate` | A drag of one handle of the key leaves the other handle of the key where it is. Without it, the other handle turns to stay in line. |

```
root.rotate(deg 0) curve bezier 0.25 0 0.75 90 automatic
root.translate(px 0 0) separate
```

The handles of a key are its handle out, in its own curve, and its handle in, in the curve of the key before it. The
states change the edits of the Graph, and the pose and the bake do not read them.

`attachment`, `draworder`, `inherit`, `sequence`, `reset` and an event have no curve. A curve or a state on one of them is a
refusal for the count of words. So are a bezier with the wrong count of numbers and the states in another order.

A move of a key in the Dopesheet takes the handles with it, and so does a new value of the key. Each handle keeps its
place in the step and its height from its key, as Spine keeps them.

A key is a chain: the name of a bone, a `slot` or a constraint, a dot, the timeline, and the values in brackets. The
values of a bone go from its setup pose, as Spine gives them. A turn, a place and a shear add to the setup pose, and a
scale multiplies it. A timeline holds the setup pose before its first key.

Where two constraints of different kinds have one name, a key of one gives its kind first. The kind can stand before
the name of each other constraint too. A timeline that one of the two kinds has, such as `wind`, needs no kind.

```
transform sway.mix(0.5)
physics sway.mix(0.25)
```

A physics constraint with a key such as `windGlobal true` has that value global. A key with the word `physics`, the
timeline and no name then goes to each constraint with that value global, as in Spine. `physics reset` brings each
physics constraint to rest.

```
physics wind(-15)
physics reset
```

| Of | Timeline | Values |
|---|---|---|
| a bone | `rotate` | `deg` or `rad` and the turn |
| a bone | `translate`, `scale`, `shear` | x and y; `px` before the place, and `deg` before the shear |
| a bone | `translatex`, `translatey`, `scalex`, `scaley`, `shearx`, `sheary` | one value |
| a bone | `inherit` | a word of `inherit` |
| a `slot` | `attachment` | the name of an attachment, or none |
| a `slot` | `rgba`, `rgb`, `alpha` | a color, a color of 6 digits, or a number from 0 to 1 |
| a `slot` | `rgba2`, `rgb2` | a color and a dark color |
| a `slot` | `draworder` | the places that the `slot` moves in the draw order |
| a `slot` | `deform` | the name of an attachment with vertices, `skin` with its skin, and `offset` with the place of the first value that moves |
| a `slot` | `sequence` | the name of an attachment, `skin` with its skin, a mode, the place of an image, and the seconds of each image |
| an `ik` | `mix` | mix, softness, bendPositive, compress and stretch |
| a `transform` | `mix` | mixRotate, mixX, mixY, mixScaleX, mixScaleY and mixShearY |
| a `path` | `position`, `spacing` | one value |
| a `path` | `mix` | mixRotate, mixX and mixY |
| a `physics` | `inertia`, `strength`, `damping`, `mass`, `wind`, `gravity`, `mix` | one value |
| a `physics` | `reset` | none |
| a `slider` | `time`, `mix` | one value |

A key of `deform` moves the mesh, the path, the `boundingbox` or the clip of one skin, as in Spine. `skin` is `default` where it is absent, and it
comes before `offset`. A linked mesh with `timelines true` moves with the keys of its parent, and one with
`timelines false` moves with keys of its own.

The lines of `vertices` after a key of `deform` give its values, as Spine gives them. Each value adds to x or y of a
vertex of the mesh, from the place of `offset`, 0 where it is absent. For a mesh with weights, each value adds to x or y
of a weight. The values that a key does not give add 0.

A key of `sequence` plays the images of the sequence of its attachment, as in Spine. It starts at the image of the key,
0 where the key gives none. A linked mesh with `timelines true` plays with the keys of its parent. Before the first key,
the attachment shows the image of its `setup`.

```
root.body.sequence(walk loop 0 0.1)
root.body.sequence(walk skin red hold 3)
```

| Mode | The images |
|---|---|
| `hold` | the image of the key |
| `once` | to the last image, where they stay |
| `loop` | to the last image, then again from the first |
| `pingpong` | to the last image, then back to the first, and again |
| `onceReverse`, `loopReverse`, `pingpongReverse` | the same, from the last image to the first |

`draworder` with the names of slots after it is a key of a folder of the draw order, as in Spine 4.3. It names each
`slot` of the folder once, and the first one draws behind the others.

```
draworder root.hair/back root.hair/side root.hair/front
```

The key moves the slots that it names, and each other `slot` keeps its place. The keys with the same slots are one
timeline. They go after the keys of the whole draw order, and a larger folder goes before a folder in it. Such a key has
no curve.

`event <name>` in an animation is a key of the event at that time. It takes the keys `int`, `float`, `string`, `volume`
and `balance`, and each key that it leaves out takes the value of the event.

## The order of the names

An export puts the records of an animation in the order of their names, as Spine does. An export of Spine can have
another order, and its skeleton then has lines of `order` at the start of the animation:

```
animation walk
order bone root.hip root.hip.head root.hip.arm
time 0
root.hip.rotate(deg 10)
end
```

The word after `order` is the kind of the names: `bone`, `slot`, `ik`, `transform`, `path`, `physics`, `slider`,
or one of the next three. `attachment` has the slots of the keys of attachments, and `deform` has the attachments of one
`slot`. `timeline` has the timelines of a bone or a `slot`.

The names of the lines go first, and the others follow them. A name with no key changes nothing. The lines change no
pose.
